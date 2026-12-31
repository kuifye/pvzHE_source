#!/usr/bin/env python3
"""Storage recovery smoke tests. Run from any cwd; never touch real Vita saves.

  python3 tools/host_probe/check_save_checkpoint_recovery.py

The C probe compiles the actual save_record.h and runs in a disposable directory.
Checkpoint checks are structural guards only: VitaSDK and live gameplay are still required.
"""
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
RECORD = ROOT / "native/src/save_record.h"
CHECKPOINT = ROOT / "native/src/battle/battle_checkpoint.c"
text = CHECKPOINT.read_text(encoding="utf-8")
record = RECORD.read_text(encoding="utf-8")

with tempfile.TemporaryDirectory(prefix="pvzh_save_recovery_") as root:
    binary = Path(root) / "record_probe"
    subprocess.run(
        [
            "cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-pedantic",
            "-I", str(ROOT / "native/src"),
            str(ROOT / "tools/host_probe/save_record_recovery_probe.c"),
            "-o", str(binary),
        ], check=True
    )
    subprocess.run([str(binary), root], check=True)

def function_body(name: str) -> str:
    match = re.search(r"\b" + re.escape(name) + r"\s*\([^;]*?\)\s*\{", text, re.S)
    assert match, name
    start = match.end()
    depth = 1
    for idx in range(start, len(text)):
        if text[idx] == "{":
            depth += 1
        elif text[idx] == "}":
            depth -= 1
            if depth == 0:
                return text[start:idx]
    raise AssertionError("unterminated function: " + name)

validate = function_body("ck_read_verified")
query = function_body("battle_checkpoint_query")
load = function_body("battle_checkpoint_load")
save = function_body("battle_checkpoint_save")
clear = function_body("battle_checkpoint_clear")
tick = function_body("battle_checkpoint_tick")
mark = function_body("battle_checkpoint_mark_saved")
header = function_body("ck_header_hash")
assert re.search(r"#define\s+CKPT_VERSION\s+\d+u", text)
assert "h->version >= 6u" in header
assert "sizeof(*h) - off" in header
assert "map[b] != 0 && map[b] != 1" in validate
assert "fgetc(f) != EOF || ferror(f)" in validate
assert "stored != h.stored_blocks || sum != h.checksum" in validate
assert "ck_read_available(level_index, &h, NULL)" in query
assert load.index("ck_read_available") < load.index("memcpy(&g, bytes")
assert "battle_set_seeds(h.seeds, h.seed_count)" in load
assert "ck_read_verified(tmp, s_index, NULL, NULL)" in save
assert "rename(path, backup)" in save
assert "rename(tmp, path)" in save
assert "rename(backup, path)" in save
assert "remove(backup)" in clear
assert "if (!s_checkpoint_verified) return;" in mark
assert "CKPT_RETRY_FRAME_INTERVAL" in tick
assert "if (battle_checkpoint_save(0))" in tick
assert "if(ok&&n)memcpy(data,candidate,n);" in record
print("PASS checkpoint source ordering/validation guards (not executable Game integration)")
