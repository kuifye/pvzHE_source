"""Verify GPU synchronization precedes every batched texture release."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from pvztool.paths import ROOT

PROBE = r"""
#include <assert.h>
#include "texture_retire.h"
struct vita2d_texture { int n; };
static int waits, frees, allowed;
void vita2d_wait_rendering_done(void) { ++waits; allowed=1; }
void vita2d_free_texture(vita2d_texture *t) { assert(t && allowed); ++frees; }
int main(void) {
    struct vita2d_texture t[32];
    for (int i=0;i<7;i++) assert(texture_retire(&t[i],10));
    texture_retire_finish_frame(); assert(waits==0 && frees==0);
    assert(texture_retire_pending_bytes()==70);
    assert(texture_retire(&t[7],10));
    texture_retire_finish_frame(); assert(waits==1 && frees==8);
    assert(texture_retire_pending_bytes()==0);
    allowed=0;
    assert(texture_retire(&t[8],4u*1024u*1024u));
    texture_retire_finish_frame(); assert(waits==2 && frees==9);
    allowed=0;
    assert(texture_retire(&t[9],10));
    for (int i=0;i<29;i++) texture_retire_finish_frame();
    assert(waits==2 && frees==9);
    texture_retire_finish_frame(); assert(waits==3 && frees==10);
    allowed=0;
    assert(texture_retire(&t[10],10));
    texture_retire_flush(); assert(waits==4 && frees==11);
    return 0;
}
"""
class RetireTests(unittest.TestCase):
    @unittest.skipUnless(shutil.which(os.environ.get('CC','cc')), 'C compiler unavailable')
    def test_gpu_wait_and_thresholds(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp)
            (p/'vita2d.h').write_text('typedef struct vita2d_texture vita2d_texture;\nvoid vita2d_wait_rendering_done(void);\nvoid vita2d_free_texture(vita2d_texture *);\n')
            (p/'probe.c').write_text(PROBE)
            subprocess.run([os.environ.get('CC','cc'),'-std=c11','-Wall','-Werror','-I',str(p),'-I',str(ROOT/'native/src/animation'),str(p/'probe.c'),str(ROOT/'native/src/animation/texture_retire.c'),'-o',str(p/'probe')],check=True)
            subprocess.run([str(p/'probe')],check=True)
