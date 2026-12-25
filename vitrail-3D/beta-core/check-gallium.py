#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check metadata-only Gallium adapter tests against a configured Mesa 25.2.0 build."""
import argparse
import json
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

p = argparse.ArgumentParser()
p.add_argument("mesa_build", help="configured, built Mesa 25.2.0 Meson directory")
a = p.parse_args()
build = Path(a.mesa_build).resolve(strict=True)
code = Path(__file__).resolve().parent
commands = json.loads((build / "compile_commands.json").read_text())
entry = next(x for x in commands if "src/gallium/" in x.get("file", "") and x["file"].endswith(".c"))
argv = entry.get("arguments") or shlex.split(entry["command"])
# Only inherited include paths and preprocessor definitions; no arbitrary
# commands, plugin loading or output paths from compile_commands.
flags = [x for x in argv[1:] if x.startswith(("-I", "-D"))
         and not x.startswith(("-DVIDEO_", "-DHAVE_VITRAIL", "-DNDEBUG"))]
gallium = build / "src/gallium/auxiliary/libgallium.a"
util = build / "src/util/libmesa_util.a"
if not gallium.is_file() or not util.is_file():
    p.error("build the Gallium auxiliary and Mesa utility archives first")
with tempfile.TemporaryDirectory(prefix="vitrail-gallium-") as tmp:
    for name in ("sampler_state", "texture_binding"):
        exe = Path(tmp) / name
        cmd = [os.environ.get("CC", "cc"), "-std=c11", "-Wall", "-Wextra",
               "-Wno-unused-parameter", "-Wno-sign-compare", "-I" + str(code)]
        cmd += flags + [str(code / ("vitrail_" + name + ".c")),
                        str(code / ("tests/test_" + name + ".c"))]
        if name == "texture_binding":
            cmd += [str(gallium), str(util), "-lpthread", "-lz", "-ldl", "-lstdc++"]
        cmd += ["-lm", "-o", str(exe)]
        subprocess.run(cmd, cwd=build, check=True)
        subprocess.run([str(exe)], check=True)
