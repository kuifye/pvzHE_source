from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
incs=["-I"+str(R/"native/pc/perf/platform/include")]+["-I"+str(p) for p in (R/"native/src").iterdir() if p.is_dir()]
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/"plants.c";p.write_text(r'''#include <assert.h>
#include <math.h>
#include <string.h>
#include "plant_behavior.h"
#include "orig/td_plant.h"
static int type(const char *s){for(int i=0;i<TD_PLANT_COUNT;++i)if(!strcmp(TD_PLANTS[i].saveName,s))return i+1;assert(0);return 0;}
int main(void){PbMelee sea,land;assert(pb_melee(type("PlantFumeSeaShroom"),&sea));assert(pb_melee(type("PlantFumeShroom"),&land));
 assert(sea.fume && sea.forward==4 && sea.damage==20 && fabsf(sea.interval-2)<.001f);
 assert(land.fume && land.forward==1 && land.damage==20 && fabsf(land.interval-2)<.001f);
 int n=0;const char *const *bases=pb_upgrade_bases(type("PlantKabbageTail"),&n);assert(n==3);
 assert(!strcmp(bases[0],"PlantLilyPad")&&!strcmp(bases[1],"PlantSunPad")&&!strcmp(bases[2],"PlantPeaLilyPad"));
 bases=pb_upgrade_bases(type("PlantTwinKabbage"),&n);assert(n==1&&!strcmp(bases[0],"PlantKabbageTail"));return 0;
}''');out=Path(d)/"plants"
 subprocess.run(["gcc","-std=gnu11","-O1","-ffunction-sections","-fdata-sections",*incs,"-I"+str(R/"native/src"),"-I"+str(R/"native/src/gameplay"),str(p),str(R/"native/src/gameplay/plant_behavior.c"),"-Wl,--gc-sections","-lm","-o",str(out)],check=True)
 subprocess.run([str(out)],check=True)
print("PASS concurrent plant integration: real FumeSea range mode/penetration/damage/interval, unchanged FumeShroom, KabbageTail lily requirements and Twin chain")
