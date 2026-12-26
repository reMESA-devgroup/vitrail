#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Validate the isolated FIRE #3 RGB framebuffer, not a GPU driver."""
import argparse
import gzip
import hashlib
from pathlib import Path
import struct
import sys

W, H = 1280, 800
EXPECTED = W * H * 4
ARCHIVED = "4f761a2045e858912ae915e75f9c88e6186934dbfa04303adf91633d65931109"

def read_pixels(path):
    opening = gzip.open if path.suffix == ".gz" else open
    with opening(path, "rb") as stream:
        data = stream.read(EXPECTED + 1)
    if len(data) != EXPECTED:
        raise ValueError(f"expected {EXPECTED} bytes, found {len(data)}")
    return data

def verify(data, archived):
    digest = hashlib.sha256(data).hexdigest()
    if archived and digest != ARCHIVED:
        raise ValueError("historical RGBA hash mismatch")
    inside = outside = covered = mismatches = invalid = 0
    minx, miny, maxx, maxy = W, H, -1, -1
    for i, rgba in enumerate(struct.iter_unpack("4B", data)):
        x, y = i % W, i // W
        gx, by = 2 * (x - 320) + 1, 2 * (y - 200) + 1
        red = 512000 - 400 * gx - 640 * by
        if any(rgba):
            covered += 1
            minx, miny = min(minx, x), min(miny, y)
            maxx, maxy = max(maxx, x), max(maxy, y)
            if rgba[3] != 255 or not (320 <= x < 960 and 200 <= y < 600) or red < 0:
                invalid += 1
        inner = gx > 4 and by > 4 and red > 3000
        outer = gx < -4 or by < -4 or red < -3000
        if not inner and not outer:
            continue
        inside += inner
        outside += outer
        expected = ((red * 255 + 256000) // 512000,
                    (gx * 255 + 640) // 1280,
                    (by * 255 + 400) // 800, 255) if inner else (0, 0, 0, 0)
        mismatches += sum(abs(a - b) > 1 for a, b in zip(rgba, expected))
    print(f"RGBA SHA256 {digest}")
    print(f"interior={inside} exterior={outside} nonzero={covered} "
          f"mismatches={mismatches} invalid_coverage={invalid}")
    print(f"bounds={minx},{miny}..{maxx},{maxy}")
    ok = (inside == 124425 and outside == 892375 and covered == 128000
          and mismatches == 0 and invalid == 0
          and (minx, miny, maxx, maxy) == (320, 200, 958, 599))
    print("PASS" if ok else "FAIL")
    return 0 if ok else 1

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("readback", type=Path)
    p.add_argument("--archived", action="store_true", help="require historical raw SHA256")
    a = p.parse_args()
    try:
        return verify(read_pixels(a.readback), a.archived)
    except (OSError, ValueError) as err:
        print(f"FAIL: {err}", file=sys.stderr)
        return 1

if __name__ == "__main__":
    sys.exit(main())
