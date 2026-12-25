#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Render the curated operation catalog, Markdown and machine-readable atlas.
The numerical examples are analytical unless the separate evidence field says
otherwise. A source reference is an implementation anchor, not hardware proof.
"""
import argparse
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REPO = ROOT.parent
CATALOG = ROOT / "docs/assets/hardware/catalog.json"
DETAILS = ROOT / "tools/operation-details.json"
INTRO = ROOT / "tools/operation-introductions.json"
BRANCH = "https://github.com/reMESA-devgroup/vitrail/blob/vitrail-ng/"

def source(ref):
    kind, _, resource = ref.partition(":")
    path, _, symbol = resource.partition("#")
    if kind == "repo":
        p = REPO / path
        if not p.is_file():
            raise ValueError("Source anchor missing: " + path)
        if symbol and symbol not in p.read_text(errors="replace"):
            raise ValueError("Source identifier missing: " + resource)
        text = path + (" · " + symbol if symbol else "")
        return {"kind": "published-source", "path": path, "symbol": symbol, 
                "href": BRANCH + path, "label": text}
    if kind == "doc":
        if not (ROOT / "docs" / path).is_file():
            raise ValueError("Chapter anchor missing: " + path)
        return {"kind": "architecture-reference", "path": path, "symbol": "",
                "href": path, "label": path}
    raise ValueError("Unknown reference type: " + ref)

def apply(catalog):
    details = json.loads(DETAILS.read_text())
    ops = catalog["operations"]
    if set(details) != set(ops):
        raise ValueError("Operation detail IDs differ from catalog")
    for identity, d in details.items():
        for key in ("management", "example", "verification", "ref"):
            if not d.get(key):
                raise ValueError(f"{identity}: missing {key}")
        o = ops[identity]
        anchor = source(d["ref"])
        o.update(management=d["management"], worked_example=d["example"],
                 failure=d["verification"], reference=anchor,
                 source_family=("Published source anchor: " if anchor["kind"] == "published-source"
                                else "Architecture chapter (not a claimed native implementation): ")
                               + anchor["label"])
    catalog["methodology"] = "operation-methodology.md"
    return catalog

def render(catalog):
    ops = catalog["operations"]
    intros = json.loads(INTRO.read_text())
    for group_id, group in catalog["groups"].items():
        intro = intros[group_id]
        lines = [intro.rstrip(), "",
                 f'[Primary domain reference]({group["source"]}) · '
                 f'[Domain implementation background]({group["doc"]}) · '
                 '[Evidence and source methodology](operation-methodology.md) · '
                 '[Interactive hardware atlas](assets/hardware/index.html)', ""]
        for identity in group["ops"]:
            o = ops[identity]
            a = o["reference"]
            label = "Published source" if a["kind"] == "published-source" else "Architecture reference"
            lines.extend([f'<a id="op-{identity}"></a>', f'## {o["title"]}',
                f'**Operation ID:** `{identity}` · **Units:** ' + " → ".join(o["units"]), "",
                o["management"], "",
                f'**{label}:** [{a["label"]}]({a["href"]}).', "",
                f'**Worked example:** {o["worked_example"]}', "",
                f'**Verification strategy:** {o["failure"]}', "",
                f'**Evidence scope:** {o["evidence"]}.', ""])
            if o["api"]:
                lines.extend(["**Related API entries:** " + ", ".join("`"+x+"`" for x in o["api"]) +
                              ". See the [core API index](api-reference.md).", ""])
        (ROOT / "docs" / ("ops-" + group_id + ".md")).write_text("\n".join(lines), encoding="utf-8")
    api_path = ROOT / "docs/api-reference.md"
    api_text = api_path.read_text()
    # Existing heading slugs remain; add stable explicit operation anchors.
    for a in catalog["api"]:
        o = ops[a["op"]]
        pattern = rf"(\| `{re.escape(a['name'])}` \|[^\n]*\]\(ops-{re.escape(o['group'])}\.md)(?:#op-[a-z0-9-]+)?(\))"
        api_text = re.sub(pattern, rf"\1#op-{o['id']}\2", api_text)
    api_path.write_text(api_text, encoding="utf-8")
    CATALOG.write_text(json.dumps(catalog, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")

def main():
    argparse.ArgumentParser(description=__doc__).parse_args()
    catalog = apply(json.loads(CATALOG.read_text(encoding="utf-8")))
    render(catalog)
    print(f"Curated {len(catalog['operations'])} operation-specific records")

if __name__ == "__main__":
    main()

