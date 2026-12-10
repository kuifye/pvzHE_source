# Tooling maintenance

**DO NOT re-run the legacy plant-table generators** (project rule, 2026-11-07)

`tools/gen_all_plants.py` and `tools/gen_original_plants.py` were retired to
`tools/_deprecated/` and hard-disabled. Re-running them rewrites the marker
blocks in `native/src/orig/td_plant.h` and `td_plant_unlocks.h`, silently
overwriting all hand-corrected plant data (e.g. QueenSunFlower fireInterval
3.0 -> 0, v116/v117 projectile indices). Those headers are now hand-maintained
production source. `catalog.json` still lists stale "usage" strings for them;
do not follow them. See `tools/_deprecated/README.md`.


- Read README.md in this directory before changing tool entry points.
- Add implementations under pvztool/, not as new root-level fix/version scripts.
- Root Python compatibility wrappers alias their implementation module; preserve shared global overrides used by existing callers until callers are migrated.
- Production resource conversion must not patch handwritten C source. Keep generated header destinations explicit.
- Do not replay archive/legacy_scripts as a build process. Research probes are run only when explicitly selected.
- Preserve reverse-engineering sources and uncertainty. Static imports/text references are incomplete evidence of runtime use.
- Keep source/output paths configurable. An isolated sample must not overwrite existing output or source/resource directories.
- After layout changes, regenerate catalog.json with python tools/pvz.py inventory, and verify migration.json hashes for byte-preserved moves. It was regenerated on 2026-11-05 21:40 (306 python files / 99 root scripts); keep it in sync after any further tool-entry changes.
- Validate affected entry points on the applicable host; resource conversion tests require local game data and must be distinguished from game/PSV visual validation.
- Do not hand-copy counts, line totals, asset totals or VPK/SFO values into any md. Run `PYTHONPATH=tools python3 -m pvztool.status_snapshot`; the canonical numbers live in docs/现状数据-自动采集.md, the qualitative state in docs/功能实现状态矩阵.md, and the summary in PVZ-PSV-02-当前情况.md §0.
- Zombie sprite index tables are position-coupled to TD_ZOMBIE_DEFS[type]. Never reorder, append or fully rebake them in a production conversion. Non-rebuildable v76/v77 variants live in handle_bake/zombie_handmade/; keep MANIFEST.json sha256 in sync and run `pvztool.animation.zombie_handmade check` after any asset change.
- docs/ and docs-开发日志/ are dated historical snapshots. Do not rewrite them to match current status; point readers to the three canonical documents above instead.
