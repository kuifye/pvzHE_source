"""Host checks for Snowwood data and original IceFire conversion."""
import shutil,subprocess,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[3]
class SnowwoodTest(unittest.TestCase):
 def test_projectile_conversion(self):
  cc=shutil.which('cc')
  if not cc:self.skipTest('host C compiler unavailable')
  with tempfile.TemporaryDirectory() as td:
   root=Path(td);source=root/'probe.c';source.write_text('#include <assert.h>\n#include <string.h>\n#include "battle_projectile_change.h"\n#include "orig/td_plant.h"\nconst TowerDefensePlantRow *pb_row_of(int t) {return t>0 && t<=TD_PLANT_COUNT ? &TD_PLANTS[t-1]:0;}\nstatic int plant(const char*n){for(int i=0;i<TD_PLANT_COUNT;i++)if(!strcmp(TD_PLANTS[i].saveName,n))return i+1;return 0;}\nstatic int projectile(const char*n){for(int i=0;i<TD_PROJECTILE_COUNT;i++)if(!strcmp(TD_PROJECTILES[i].name,n))return i;return 0;}\nint main(void){\n int s=plant("PlantSnowwood"),p=projectile("Pea"),ice=projectile("SnowPea"),fire=projectile("FirePea"),target=projectile("IceFirePea");\n assert(s && p && ice && fire && target);\n assert(TD_PLANTS[s-1].cost==225 && TD_PLANTS[s-1].hitpoints==300);\n assert(battle_projectile_change_ptype(s,p)==target);\n assert(battle_projectile_change_ptype(s,ice)==target);\n assert(battle_projectile_change_ptype(s,fire)==target);\n return 0;\n}\n')
   paths=[ROOT/'native/src'/p for p in ('','battle','animation','gameplay','rendering','audio','zen')]
   cmd=[cc,'-std=c11','-ffunction-sections','-fdata-sections']+['-I'+str(p) for p in paths]
   cmd += [str(source),str(ROOT/'native/src/battle/battle_projectile_change.c'),'-Wl,--gc-sections','-lm','-o',str(root/'probe')]
   subprocess.run(cmd,check=True);subprocess.run([str(root/'probe')],check=True)
if __name__=='__main__':unittest.main()
