"""Check the actual row ordering code against the original iteration."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from pvztool.paths import ROOT

PROBE=r"""
#include <assert.h>
#include <stdlib.h>
#include "battle_render_order.h"
int main(void) {
    static Zombie zombies[ZOMBIE_COUNT]; int actual[ZOMBIE_COUNT], expected[ZOMBIE_COUNT];
    srand(12345);
    for(int trial=0;trial<1000;++trial) {
        for(int i=0;i<ZOMBIE_COUNT;++i) { zombies[i].used=(rand()%4)!=0; zombies[i].row=rand()%(MAX_ROWS+4)-2; }
        int n=0, row_count=trial%2 ? 5 : 6;
        for(int row=0;row<row_count;++row) for(int i=0;i<ZOMBIE_COUNT;++i)
            if(zombies[i].used && zombies[i].row==row) expected[n++]=i;
        int got=battle_zombie_draw_order(zombies,row_count,actual); assert(got==n);
        for(int i=0;i<n;++i) assert(actual[i]==expected[i]);
    }
    return 0;
}
"""
class DrawOrderTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which(os.environ.get('CC','cc')), 'C compiler unavailable')
    def test_same_order_as_old_row_scan(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp); (p/'probe.c').write_text(PROBE)
            # Isolate the ordering algorithm from platform/game headers while
            # compiling the exact implementation used by battle_render.c.
            # battle_render_order.c now also defines the plant draw-layer table.
            # Reuse the production slot constants without pulling in the entire game.
            internal = (ROOT/'native/src/battle/battle_internal.h').read_text(encoding='utf-8')
            slots = ''.join(line + '\n' for line in internal.splitlines()
                            if line.startswith('#define TD_SLOT_'))
            (p/'battle_render_order.h').write_text(
                slots + '#define MAX_ROWS 8\n#define ZOMBIE_COUNT 128\n'
                'typedef struct { int used, row; } Zombie;\n'
                'int battle_zombie_draw_order(const Zombie *,int,int *);\n', encoding='utf-8')
            (p/'order.c').write_text((ROOT/'native/src/battle/battle_render_order.c').read_text())
            subprocess.run([os.environ.get('CC','cc'),'-std=c11','-O1','-I',str(p),str(p/'probe.c'),str(p/'order.c'),'-o',str(p/'probe')],check=True,capture_output=True)
            subprocess.run([str(p/'probe')],check=True)
