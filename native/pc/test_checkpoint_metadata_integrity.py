#!/usr/bin/env python3
"""V7 checkpoint integrity source contracts; V5 suite has been superseded.

V6 adds a full-header checksum, verified load/query, .bak recovery and a
deletion tombstone. Run the existing C11 recovery host probe separately;
this file is a lightweight source audit, NOT a C11 runtime test.
"""
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
src=(ROOT/"native/src/battle/battle_checkpoint.c").read_text(encoding="utf-8")
test=(ROOT/"tools/host_probe/check_save_checkpoint_recovery.py").read_text(encoding="utf-8")

def span(start,end):
    i=src.index(start)
    return src[i:src.index(end,i+len(start))]

assert "#define CKPT_VERSION   7u" in src
assert "h->version >= 6u" in src
assert "offsetof(CkptHeader, checksum)" in src
assert "ck_hash(sum, (const unsigned char *)h + off" in src
check=span("static int ck_header_valid(", "static int ck_read_verified(")
assert "h->game_size != (uint32_t)sizeof(Game)" in check
assert "h->stored_blocks > h->nblocks" in check
assert "h->version != 4u" in check and "h->version != 5u" in check and "h->version != 6u" in check
read=span("static int ck_read_verified(","static int ck_tombstone_status(")
assert "ck_header_valid(" in read
assert "ck_header_hash(" in read
assert "fgetc(f) != EOF" in read
assert "map" in read and "checksum" in read
assert "ck_tombstone_status() != 0" in src
assert "ck_tombstone_create()" in src
assert "if (!s_checkpoint_verified) return;" in src
assert "s_failed_retry_frames" in src
assert "check_save_checkpoint_recovery.py" in test or "CKPT_VERSION" in test
print("Develop V7 metadata/full-hash/tombstone/verified-load source contracts: PASS")
