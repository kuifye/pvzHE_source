"""Seven through sixteen card hit areas share their drawing geometry."""
import shutil,subprocess,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[3]
class SlotLayoutTest(unittest.TestCase):
 def test_card_geometry(self):
  cc=shutil.which('cc')
  if not cc:self.skipTest('host C compiler unavailable')
  with tempfile.TemporaryDirectory() as td:
   d=Path(td);src=d/'probe.c';src.write_text('#include <assert.h>\n#include "battle_render.h"\nstatic Game world;\nint main(void){\n for(int n=1;n<=16;n++){\n  world.seed_count=n;float h=battle_card_height(&world);\n  assert(battle_card_width(&world)==104.0f && battle_card_x(&world,1)==4.0f);\n  assert(h>0 && battle_card_y(&world,n)+h<=516.1f);\n  for(int i=1;i<=n;i++){\n   float y=battle_card_y(&world,i);\n   assert(battle_card_hit(&world,i,10,y+h*.5f));\n   assert(!battle_card_hit(&world,i,110,y+h*.5f));\n   if(i<n)assert(y+h<=battle_card_y(&world,i+1));\n  }\n }\n world.conveyor_active=1;world.seeds[1].belt_x=301.0f;\n assert(battle_card_width(&world)==50.0f && battle_card_x(&world,1)==301.0f);\n assert(battle_card_y(&world,1)==4.0f && battle_card_hit(&world,1,310,10));\n return 0;\n}\n')
   paths=[ROOT/'native/src'/p for p in ('','battle','animation','gameplay')]
   subprocess.run([cc,'-std=c11']+['-I'+str(p) for p in paths]+[str(src),'-o',str(d/'probe')],check=True)
   subprocess.run([str(d/'probe')],check=True)
if __name__=='__main__':unittest.main()
