#!/usr/bin/env python3
"""Restore the exact published Mesa atlas JSON from its compressed copy."""
import gzip
import hashlib
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1] / "docs" / "assets" / "atlas"
compressed = root / "mesa-public.json.gz"
data = gzip.decompress(compressed.read_bytes())
expected = "fb5da96bec2f0e1d7ec931a34295b50f6367ac13b902466ba537552a3a91c3a6"
if hashlib.sha256(data).hexdigest() != expected:
    raise SystemExit("Atlas integrity check failed")
graph = json.loads(data)
if len(graph["nodes"]) != 70462 or len(graph["edges"]) != 104862:
    raise SystemExit("Atlas graph size mismatch")
output = root / "mesa-public.json"
if output.exists() and output.read_bytes() != data:
    raise SystemExit("Existing atlas differs; refusing to overwrite")
output.write_bytes(data)
print(f"Restored {len(graph['nodes'])} nodes and {len(graph['edges'])} edges")
