#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Inspect and validate the published Vitrail DDK operation catalog."""
import argparse
import gzip
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / "docs"
ATLAS = DOCS / "assets" / "atlas" / "mesa-public.json.gz"
CATALOG = DOCS / "assets" / "hardware" / "catalog.json"

def check(catalog):
    groups, ops, units, api = (catalog[k] for k in ("groups", "operations", "units", "api"))
    expected = {"operations": 122, "units": 22, "groups": 9, "gl": 551, "gles2": 142, "unique": 571}
    def require(condition, message):
        if not condition:
            raise SystemExit(message)
    require(catalog["counts"] == expected, "Catalog counts differ from the documented release")
    require(len(ops) == expected["operations"] and len(groups) == expected["groups"]
            and len(units) == expected["units"], "Group/operation/unit count mismatch")
    require(len(api) == expected["unique"] and len({a["name"] for a in api}) == len(api),
            "Non-unique API records")
    require(sum(any(v.startswith("GL ") for v in a["versions"]) for a in api) == expected["gl"],
            "Desktop API count mismatch")
    require(sum("GLES 2.0" in a["versions"] for a in api) == expected["gles2"],
            "GLES2 API count mismatch")
    for key, op in ops.items():
        require(key == op["id"] and op["group"] in groups, f"Invalid operation: {key}")
        require(key in groups[op["group"]]["ops"], f"Missing reverse group link: {key}")
        require(all(u in units for u in op["units"]), f"Unresolved functional unit: {key}")
        require((DOCS / op["doc"]).is_file(), f"Missing operation chapter: {key}")
        require(all(op.get(k) for k in ("management", "evidence", "failure", "source_family", "worked_example", "reference")),
                f"Incomplete operation record: {key}")
    require(catalog.get("methodology") == "operation-methodology.md" and
            (DOCS / catalog["methodology"]).is_file(), "Missing evidence methodology")
    require(len({o["management"] for o in ops.values()}) == len(ops), "Repeated operation explanations")
    require(len({o["worked_example"] for o in ops.values()}) == len(ops), "Repeated worked examples")
    require(len({o["failure"] for o in ops.values()}) == len(ops), "Repeated verification strategy")
    for key, op in ops.items():
        a = op["reference"]
        if a["kind"] == "published-source":
            source = ROOT.parent / a["path"]
            require(source.is_file(), f"Missing source anchor: {key}")
            require(not a["symbol"] or a["symbol"] in source.read_text(errors="replace"),
                    f"Missing source symbol: {key}")
        else:
            require(a["kind"] == "architecture-reference" and
                    (DOCS / a["path"]).is_file(), f"Invalid architecture reference: {key}")
        chapter = DOCS / f"ops-{op['group']}.md"
        require(f'id="op-{key}"' in chapter.read_text(), f"Missing stable operation anchor: {key}")
    for key, group in groups.items():
        require(all(o in ops and ops[o]["group"] == key for o in group["ops"]),
                f"Invalid group membership: {key}")
    for a in api:
        require(a["op"] in ops and bool(a["signature"]), f"Invalid API record: {a['name']}")
    raw = gzip.decompress(ATLAS.read_bytes())
    require(hashlib.sha256(raw).hexdigest() ==
            "fb5da96bec2f0e1d7ec931a34295b50f6367ac13b902466ba537552a3a91c3a6",
            "Mesa atlas JSON integrity mismatch")
    graph = json.loads(raw)
    n, e = len(graph["nodes"]), len(graph["edges"])
    require((n,e)==(70462,104862), "Mesa atlas graph size mismatch")
    require(all(0 <= a < n and 0 <= b < n for a,b,_ in graph["edges"]),
            "Mesa atlas has an unresolved relationship")
    print(f"PASS {len(ops)} operations, {len(units)} units, {len(api)} APIs; {n} nodes, {e} edges")
    print("122 unique explanations, examples, verification plans and validated source anchors. Catalog integrity only, not physical hardware validation.")

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("name", nargs="?", help="Exact OpenGL API name, operation ID or hardware unit")
    p.add_argument("--check", action="store_true", help="Check all catalog relationships and atlas identity")
    p.add_argument("--json", action="store_true", help="Return structured data")
    args = p.parse_args()
    catalog = json.loads(CATALOG.read_text(encoding="utf-8"))
    if args.check:
        check(catalog)
        if not args.name:
            return
    if not args.name:
        p.error("provide a name or --check")
    ops = catalog["operations"]
    a = next((a for a in catalog["api"] if a["name"] == args.name), None)
    if a:
        result = {"api": a, "operation": ops[a["op"]]}
    elif args.name in ops:
        result = {"operation": ops[args.name]}
    elif args.name in catalog["units"]:
        result = {"unit": catalog["units"][args.name],
                  "operations": [o["id"] for o in ops.values() if args.name in o["units"]]}
    else:
        p.error("unknown name; use a case-sensitive API, operation ID or unit")
    if args.json:
        print(json.dumps(result, indent=2, ensure_ascii=False))
    else:
        if "api" in result:
            print(result["api"]["signature"])
        if "operation" in result:
            o = result["operation"]
            for k in ("title", "id", "units", "management", "worked_example", "source_family", "evidence", "failure", "doc"):
                value = o[k]
                print(f"{k}: {', '.join(value) if isinstance(value,list) else value}")
        else:
            print(result["unit"]["title"])
            print(result["unit"]["description"])
            print("operations:", ", ".join(result["operations"]))
        print("Evidence is scoped; this is not a hardware or API-support claim.")

if __name__ == "__main__":
    main()
