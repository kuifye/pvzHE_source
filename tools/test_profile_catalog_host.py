#!/usr/bin/env python3
"""Build + run profile.c in a temporary host filesystem; no PSV runtime needed.

Usage: python tools/test_profile_catalog_host.py
Works with a system C compiler (cc/gcc/clang) and creates no project saves.
"""
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
compiler = next((shutil.which(name) for name in ("cc", "gcc", "clang")
                 if shutil.which(name)), None)
if compiler is None:
    raise SystemExit("No host C compiler found; deferred, not a passing test")

with tempfile.TemporaryDirectory(prefix="pvzh-profile-probe-") as work:
    data = Path(work) / "save"
    data.mkdir()
    binary = Path(work) / "profile_probe"
    command = [
        compiler, "-std=c11", "-Wall", "-Wextra", "-Werror",
        "-DPROFILE_ROOT=" + json.dumps(str(data)),
        "-I", str(root / "native" / "src"),
        str(root / "native" / "src" / "profile.c"),
        str(root / "tools" / "profile_catalog_host_probe.c"),
        "-o", str(binary)
    ]
    subprocess.run(command, check=True)
    subprocess.run([str(binary)], check=True)
