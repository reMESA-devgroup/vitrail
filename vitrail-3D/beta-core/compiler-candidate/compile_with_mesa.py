#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the original candidate helper and its smoke fixture against Mesa NIR.
This compiles objects only: it neither links nor executes a GPU program.
Use a trusted Mesa build directory whose generated NIR headers already exist.
"""
import argparse
import json
from pathlib import Path
import shlex
import subprocess


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("build", type=Path, help="trusted Mesa build dir with compile_commands.json")
    p.add_argument("output", type=Path, help="directory for output objects")
    a = p.parse_args()
    build = a.build.resolve()
    entries = json.loads((build / "compile_commands.json").read_text())
    entry = next(e for e in entries if e["file"].endswith("/nir_lower_vars_to_ssa.c"))
    args = shlex.split(entry["command"])
    common = []
    skip_next = False
    for arg in args:
        if skip_next:
            skip_next = False
            continue
        if arg in ("-o", "-MQ", "-MF", "-MT"):
            skip_next = True
            continue
        if arg in ("-MD", "-MMD") or arg == entry["file"]:
            continue
        common.append(arg)
    output = a.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    here = Path(__file__).resolve().parent
    for name in ("vitrail_nir_candidate", "smoke_candidate"):
        dest = output / (name + ".o")
        subprocess.run(common + ["-Werror=implicit-function-declaration",
                        "-Werror=incompatible-pointer-types",
                        "-o", str(dest), str(here / (name + ".c"))],
                       cwd=entry["directory"], check=True)
        print("Compiled", dest)


if __name__ == "__main__":
    main()
