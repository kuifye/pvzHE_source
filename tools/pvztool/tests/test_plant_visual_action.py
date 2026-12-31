"""Host tests for event-aligned plant action preparation."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from pvztool.paths import ROOT

PROBE = r"""
#include <assert.h>
#include <math.h>
#include "plant_visual_action.h"
int main(void) {
    PlantVisualAction s={0};
    plant_visual_prepare(&s,"PlantPeaShooterSingle",PLANT_VISUAL_FIRE,0.5f);
    assert(s.kind==0);
    plant_visual_prepare(&s,"PlantPeaShooterSingle",PLANT_VISUAL_FIRE,1.0f/3.0f);
    assert(s.kind==PLANT_VISUAL_FIRE && fabsf(s.elapsed)<0.0001f);
    plant_visual_cancel_pending(&s,"PlantPeaShooterSingle",PLANT_VISUAL_FIRE);
    assert(s.kind==0);
    plant_visual_prepare(&s,"PlantPeaShooterSingle",PLANT_VISUAL_FIRE,0.2f);
    assert(s.kind==PLANT_VISUAL_FIRE && fabsf(s.elapsed-(1.0f/3.0f-0.2f))<0.0001f);
    plant_visual_cancel_pending(&s,"PlantPeaShooterSingle",PLANT_VISUAL_FIRE);
    assert(s.kind==PLANT_VISUAL_FIRE);
    plant_visual_advance(&s,"PlantPeaShooterSingle",1.0f,0);assert(s.kind==0);
    plant_visual_prepare(&s,"PlantGloompult",PLANT_VISUAL_ATTACK,10.0f/9.0f);
    assert(s.kind==PLANT_VISUAL_ATTACK && fabsf(s.elapsed)<0.0001f);
    plant_visual_advance(&s,"PlantGloompult",10.0f/9.0f,0);
    assert(fabsf(s.elapsed-10.0f/9.0f)<0.0001f);
    float idle=0;
    s=(PlantVisualAction){PLANT_VISUAL_FIRE,0.25f};
    plant_visual_cancel_pending(&s,"PlantFireSnowPea",PLANT_VISUAL_FIRE);
    assert(s.kind==PLANT_VISUAL_FIRE);
    plant_visual_advance(&s,"PlantFireSnowPea",1.0f,&idle);
    assert(s.kind==0 && fabsf(idle-8.0f/12.0f)<0.0001f);
    /* v376 豌豆向日葵：事件帧 12 仍在 elapsed=0.5，18 帧 (=0.75s) 收尾，
     * 待机相位对到 Idle 第 17 帧 (17 / (12*1.25))。 */
    idle=0;
    s=(PlantVisualAction){PLANT_VISUAL_FIRE,0.5f};
    plant_visual_advance(&s,"PlantSunflowerPea",0.24f,&idle);
    assert(s.kind==PLANT_VISUAL_FIRE);
    plant_visual_advance(&s,"PlantSunflowerPea",0.02f,&idle);
    assert(s.kind==0 && fabsf(idle-17.0f/15.0f)<0.0001f);
    s=(PlantVisualAction){0};
    plant_visual_prepare(&s,"PlantSunflower",PLANT_VISUAL_FIRE,0);
    assert(s.kind==0);
    return 0;
}
"""

class PlantAction(unittest.TestCase):
    @unittest.skipUnless(shutil.which(os.environ.get('CC','cc')), 'C compiler unavailable')
    def test_windup_event_cancellation_and_completion(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp); (p/'probe.c').write_text(PROBE)
            subprocess.run([os.environ.get('CC','cc'),'-std=c11','-Wall','-Werror',
                '-I',str(ROOT/'native/src/animation'),str(p/'probe.c'),
                str(ROOT/'native/src/animation/plant_visual_action.c'),'-lm','-o',str(p/'probe')],
                check=True,capture_output=True)
            subprocess.run([str(p/'probe')],check=True,capture_output=True)

if __name__=='__main__':unittest.main()
