import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from pvztool.paths import ROOT

PROBE=r"""
#include <assert.h>
#include "sprite_draw_stats.h"
struct vita2d_texture { int id; };
int main(void) {
    struct vita2d_texture a,b; SpriteDrawStats s;
    sprite_draw_stats_begin_frame();
    sprite_draw_stats_record(&a,0); sprite_draw_stats_record(&a,0);
    sprite_draw_stats_record(&b,1); sprite_draw_stats_record(0,0);
    sprite_draw_stats_snapshot(&s);
    assert(s.zombie_draws==2 && s.plant_draws==1 && s.texture_switches==2);
    sprite_draw_stats_begin_frame(); sprite_draw_stats_record(&b,0);
    sprite_draw_stats_snapshot(&s); assert(s.zombie_draws==3 && s.texture_switches==3);
    return 0;
}
"""
class SpriteDrawStatsTest(unittest.TestCase):
    @unittest.skipUnless(shutil.which(os.environ.get('CC','cc')), 'C compiler unavailable')
    def test_counts_across_frame_boundaries(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);(p/'vita2d.h').write_text('typedef struct vita2d_texture vita2d_texture;\n')
            (p/'probe.c').write_text(PROBE)
            subprocess.run([os.environ.get('CC','cc'),'-std=c11','-Wall','-Werror','-I',str(p),'-I',str(ROOT/'native/src/animation'),str(p/'probe.c'),str(ROOT/'native/src/animation/sprite_draw_stats.c'),'-o',str(p/'probe')],check=True)
            subprocess.run([str(p/'probe')],check=True)
