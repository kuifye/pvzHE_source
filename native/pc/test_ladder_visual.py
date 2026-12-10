#!/usr/bin/env python3
"""Pure C11 host regression for the actual ladder traversal math and wiring.

Run: python3 native/pc/test_ladder_visual.py
No VitaSDK or GitHub Actions. A PSV build is still needed to validate pixels.
"""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
render = (root / "native/src/battle/battle_render.c").read_text(encoding="utf-8")
contact = (root / "native/src/battle/battle_zombie_contact_special.c").read_text(encoding="utf-8")
targeting = (root / "native/src/battle/battle_zombie_melee_target.c").read_text(encoding="utf-8")
assert '#include "battle_ladder_visual.h"' in render
assert "lift += zombie_placed_ladder_lift(w, z, r);" in render
assert "battle_ladder_visual_fraction(distance, width)" in render
assert "p->used || p->floating || !p->ladder" in render
assert "const float direction = moving_right ? -1.0f : 1.0f" in render
assert "zombie_ladder_placed(z);" in contact
assert "z->x -= S(CELL_W);" not in contact
assert "if (q->ladder) continue;" in targeting

src = r"""
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "battle_ladder_visual.h"
static int near(float x,float y){return fabsf(x-y)<0.00001f;}
int main(void) {
    const float w = 80.0f;
    assert(near(battle_ladder_visual_fraction(100.0f,w),0.0f));
    assert(near(battle_ladder_visual_fraction(0.85f*w,w),0.0f));
    assert(near(battle_ladder_visual_fraction(0.15f*w,w),1.0f));
    assert(near(battle_ladder_visual_fraction(0.0f,w),1.0f));
    assert(near(battle_ladder_visual_fraction(-0.15f*w,w),1.0f));
    assert(near(battle_ladder_visual_fraction(-0.85f*w,w),0.0f));
    assert(near(battle_ladder_visual_fraction(-100.0f,w),0.0f));
    assert(near(battle_ladder_visual_fraction(0.0f,0.0f),0.0f));
    float prev = 0.0f;
    for (int i=0; i<=1400; ++i) {
        float distance=(0.85f - 1.70f * (float)i/1400.0f)*w;
        float y=battle_ladder_visual_fraction(distance,w);
        assert(y >= -0.00001f && y <= 1.00001f);
        assert(fabsf(y-prev)<0.005f);
        if(i<=576) assert(y+0.00001f>=prev); /* ascending to the crest */
        if(i>=824) assert(y<=prev+0.00001f); /* descending after crest */
        prev=y;
    }
    /* Move right by negating signed distance: same path for hypno. */
    for (int i=-85; i<=85; i+=5) {
        float left=battle_ladder_visual_fraction((float)i/100*w,w);
        float right=battle_ladder_visual_fraction(-(float)i/100*w,w);
        assert(near(left,right)); /* symmetric, no directional drift */
    }
    puts("PASS smooth grounded ladder ascent/crest/descent in both directions");
    return 0;
}
"""
with tempfile.TemporaryDirectory() as d:
    path = Path(d) / "ladder_visual.c"
    path.write_text(src, encoding="utf-8")
    exe=Path(d)/"ladder_visual"
    cc=shlex.split(os.environ.get("CC","cc"))
    subprocess.run(cc+["-std=c11","-Wall","-Wextra","-Werror",
                       "-I",str(root/"native/src/battle"),str(path),
                       "-o",str(exe),"-lm"],check=True)
    subprocess.run([str(exe)],check=True)
print("PASS ladder visual integration contracts")
