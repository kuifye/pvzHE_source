#!/usr/bin/env python3
"""Source-only Alpha gates. No game assets, sibling checkout or VitaSDK required."""
from pathlib import Path
import os, subprocess, sys
R = Path(__file__).resolve().parents[2]
env = dict(os.environ, PYTHONPATH=str(R / "tools"))
checks = ["runtime_budget", "cache_budget", "cache_policy", "decoded_page_cache",
          "workset_policy", "workset_report", "workset_compare", "zombie_page_lookup",
          "perf_identity", "chomper_giant", "shark_submerged", "review_baking", "highland_wall", "snorkel_behavior", "package_prebaked_pages", "alpha_plant_integration", "plant_continuity"]
commands = [[sys.executable, "tools/check_develop_integration.py"],
            [sys.executable, "tools/check_v245_challenge_balance.py"],
            [sys.executable, "-m", "unittest", "pvztool.tests.test_visual_masks", "pvztool.tests.test_release_audit", "pvztool.tests.test_handmade_derivatives", "pvztool.tests.test_grass_capture"]]
commands += [[sys.executable, f"native/pc/test_{name}.py"] for name in checks]
for command in commands:
    print("CHECK " + " ".join(command[1:]), flush=True)
    subprocess.run(command, cwd=R, env=env, check=True)
print("PASS Alpha source-only baseline; no device performance claim")
