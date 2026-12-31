#!/usr/bin/env python3
"""Host regression of the ACTUAL zvs_slot() source in zombie_sprite.c.

Only type definitions are mocked: we extract and compile the production
slot invalidation function verbatim, so a future change to it affects this
test without duplicating any transition logic. No VitaSDK or assets needed.
"""
from __future__ import annotations

import os
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "native/src/animation/zombie_sprite.c"
HEADER = ROOT / "native/src/animation"

def function(src: str, signature: str) -> str:
    start = src.find(signature)
    if start < 0:
        raise AssertionError(f"production function missing: {signature}")
    brace = src.find("{", start)
    if brace < 0:
        raise AssertionError("production function body missing")
    depth = 0
    for i in range(brace, len(src)):
        if src[i] == "{":
            depth += 1
        elif src[i] == "}":
            depth -= 1
            if depth == 0:
                return src[start:i + 1]
    raise AssertionError("unbalanced zvs_slot()")

def main() -> None:
    source = SRC.read_text(encoding="utf-8")
    production = function(source, "static ZVState *zvs_slot(")
    # Use a real helper header, so both invalidation and the key policy are
    # identical to production. Only the irrelevant struct fields are elided.
    mocks = r"""
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define PNG_PAGE_PENDING 0
#define PNG_PAGE_RESIDENT 1
#define PNG_PAGE_ABSENT 2
#include "zombie_pose_atomic.h"
#define ZVS_TOTAL 640
typedef struct {
    int valid;
} ZHold;
typedef struct {
    const void *entity;
    uint64_t identity;
    int type, valid;
    ZHold last_drawn;
} ZVState;
static ZVState g_zvs_states[ZVS_TOTAL];
"""
    tests = r"""
int main(void) {
    int entities[320] = {0};
    for (int i = 0; i < 300; ++i) {
        uint64_t generation = (uint64_t)i+1;
        int type=i%17;
        ZVState *s=zvs_slot(&entities[i],i,generation,type);
        assert(s && s->identity==generation && s->type==type);
        s->valid=1;
        s->last_drawn.valid=1;
    }
    for (int i=0;i<300;i++) {
        uint64_t generation=(uint64_t)i+1;
        int type=i%17;
        ZVState *s=zvs_slot(&entities[i],i,generation,type);
        assert(s->valid && s->last_drawn.valid);
        /* Slot reused: BOTH histories must be invalidated. */
        s=zvs_slot(&entities[i],i,generation+10000,type);
        assert(!s->valid && !s->last_drawn.valid);
        assert(s->identity==generation+10000 && s->type==type);
        s->valid=1; s->last_drawn.valid=1;
        /* Transform in-place: generation unchanged, type differs. */
        s=zvs_slot(&entities[i],i,generation+10000,type+50);
        assert(!s->valid && !s->last_drawn.valid);
        assert(s->type==type+50);
        /* Special-strip-only history is still eligible for invalidation. */
        s->last_drawn.valid=1;
        s=zvs_slot(&entities[i],i,generation+20000,type+50);
        assert(!s->valid && !s->last_drawn.valid);
    }
    /* Preview slots live in an independent range with the same policy. */
    ZVState *p=zvs_slot(&entities[300],320,7,99);
    assert(p && p->type==99);
    p->last_drawn.valid=1;
    p=zvs_slot(&entities[300],320,8,99);
    assert(!p->last_drawn.valid && p->identity==8);
    assert(!zvs_slot(NULL,4,1,2));
    assert(!zvs_slot(&entities[0],-1,1,2));
    assert(!zvs_slot(&entities[0],640,1,2));
    puts("T08 actual zvs_slot generation/type invalidation PASS");
    return 0;
}
"""
    with tempfile.TemporaryDirectory(prefix="pvzh_t08_slot_") as td:
        program = Path(td) / "probe.c"
        exe = Path(td) / "probe"
        program.write_text(mocks + "\n" + production + "\n" + tests,
                           encoding="utf-8")
        cmd = [os.environ.get("CC", "cc"), "-std=c11", "-O2",
               "-Wall", "-Wextra", "-Werror", "-pedantic",
               "-I", str(HEADER), str(program), "-o", str(exe)]
        subprocess.run(cmd, check=True)
        subprocess.run([str(exe)], check=True)

if __name__ == "__main__":
    main()
