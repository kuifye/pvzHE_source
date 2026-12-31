"""Host regression for vehicle throw events and airborne projectile survival."""
from pathlib import Path
import subprocess,tempfile,json,re
from PIL import Image
from pvztool.paths import ROOT

def main():
 src=(ROOT/'native/src/battle/battle_zombies.c').read_text()
 fn=src[src.index('static int zombie_try_vehicle_fire('):src.index('static void zombie_try_fire(')]
 physics=(ROOT/'native/src/battle/battle.c').read_text()
 physics=physics[physics.index('        int landing = 0;',physics.index('static void battle_zombie_bullets_update')):physics.index('        int row = b->lob ? b->target_row : b->row;',physics.index('static void battle_zombie_bullets_update'))]
 c=r'''
#include <assert.h>
#include <stdio.h>
#include <math.h>
#include "zombie_fire_policy.h"
#define COLS 9
#define S(x) (x)
typedef struct {int fire_id,vehicle_wait,dying,butter,vehicle_firing,fire_ammo,hypno,eating,attacking,type;float freeze,seal_t,rise_t,fire_cd,x,vehicle_t,vehicle_target,anim;} Zombie;
typedef struct {int target;} Game;
typedef struct {Game *world;} BattleZombiesContext;
static int shots,sounds;
static float cell_cx(int c){return 100.0f+80.0f*c;}
static int zombie_vehicle_target(Game *w,const Zombie *z,float *x){(void)z;*x=100;return w->target;}
static int zombie_sprite_vehicle_fire_info(int type,int *n,float *fps,int *ev){(void)type;*n=32;*fps=12;*ev=17;return 1;}
static void zombie_vehicle_release(BattleZombiesContext *ctx,Zombie *z,const ZombieFireDef *d){(void)ctx;(void)z;shots+=d->burst;}
static void audio_sfx_play(const char *name){(void)name;sounds++;}
FUNCTION
#define PROJECTILE_GRAVITY 700.0f
typedef struct {int used,lob;float x,y,vx,vy,target_y,speed,dir;} TestBullet;
static int battle_projectile_outside_bounds(void *b,void *p){(void)b;(void)p;return 0;}
static void test_lob(void){
 TestBullet ball={1,1,700,100,-180,-500,250,0,-1},*b=&ball;
 struct {struct {float left,right;} bounds;} pw={{-100,1100}};
 float dt=1.0f/120.0f;int above=0,landed=0;
 for(int tick=0;tick<600 && b->used;tick++){
  if(b->y<0)above=1;
PHYSICS
  if(landing){landed=1;break;}
 }
 assert(above && landed && b->used);
 puts("PASS lob survives off-screen apex; damage path reached only on landing");
}
int main(void){
 test_lob();
 Game w={1};BattleZombiesContext ctx={&w};
 Zombie z={0};z.fire_id=zombie_fire_index("ZombieCatapult")+1;z.fire_ammo=1;z.x=700;
 assert(zombie_try_vehicle_fire(&ctx,&z,1.0f)==1 && shots==0 && z.vehicle_firing);
 float t=z.vehicle_t;z.freeze=1;zombie_try_vehicle_fire(&ctx,&z,0.2f);assert(z.vehicle_t==t);z.freeze=0;
 assert(zombie_try_vehicle_fire(&ctx,&z,0.5f)==1 && shots==1 && z.fire_ammo==0 && z.vehicle_firing);
 w.target=0; /* loss of the locked plant must not cancel recovery or duplicate the shot */
 assert(zombie_try_vehicle_fire(&ctx,&z,1.3f)==1 && !z.vehicle_firing && shots==1);
 assert(zombie_try_vehicle_fire(&ctx,&z,0.1f)==0 && !z.vehicle_wait);
 w.target=1;z.fire_id=zombie_fire_index("ZombieCatapow")+1;z.fire_ammo=1;z.fire_cd=0;
 zombie_try_vehicle_fire(&ctx,&z,3.0f);assert(shots==5 && z.fire_ammo==0 && !z.vehicle_firing);
 assert(zombie_try_vehicle_fire(&ctx,&z,0.1f)==0 && shots==5);
 z.fire_ammo=1;z.fire_cd=0;z.x=900;assert(zombie_try_vehicle_fire(&ctx,&z,1.0f)==0 && shots==5);
 z.x=700;w.target=0;assert(zombie_try_vehicle_fire(&ctx,&z,1.0f)==0 && shots==5);
 puts("PASS event synchronization, freeze/resume, final-round recovery, complete final volley, entry boundary, target loss");
}
'''.replace('FUNCTION',fn).replace('PHYSICS',physics)
 with tempfile.TemporaryDirectory(prefix='pvz-vehicle-test-') as td:
  p=Path(td);(p/'test.c').write_text(c)
  subprocess.run(['gcc','-std=gnu11','-I'+str(ROOT/'native/src/battle'),str(p/'test.c'),'-o',str(p/'test')],check=True)
  subprocess.run([str(p/'test')],check=True)
 h=(ROOT/'native/src/animation/zombie_vehicle_clips.h').read_text()
 for file,n in re.findall(r'\{ "([^"]+\.png)", (\d+),',h):
  n=int(n);p=ROOT/'native/assets/game'/file;im=Image.open(p).convert('RGBA');fw=im.width//n;assert im.width==fw*n
  for part,start in enumerate(range(0,n,4)):
   page=Image.open(p.with_name(p.stem+f'__part{part:03d}.png')).convert('RGBA')
   assert max(page.size)<=2048 and page.tobytes()==im.crop((start*fw,0,min(n,start+4)*fw,im.height)).tobytes()
  name=p.parent.name;m=json.loads((ROOT/'work/anime_out'/name/'manifest.json').read_text());assert (fw,im.height)==(m['cell_w'],m['cell_h'])
 print('PASS original frame geometry and lossless runtime pages')
if __name__=='__main__':main()
