"""Host A/B: production lob trajectory and live ID vs the old slot order."""
import os, pathlib, subprocess as sp, tempfile, sys
R=pathlib.Path(__file__).resolve().parents[2]; B=R/'native/src/battle'
def body(source):
    p=source.index('static void setup_catapult_lob(')
    return source[p:source.index('\n}',p)+2]
curr=body((B/'battle_plants.c').read_text())
base=body(sp.check_output(['git','show','7b27f630e04201b0cb725eb6e91d76f5f4bb2682:native/src/battle/battle_plants.c'],cwd=R,text=True)).replace('setup_catapult_lob','old_lob',1)
src=r'''
#include <assert.h>
#include <math.h>
#include "battle_catapult_rows.h"
#include "portal_route.h"
#include "battle_entities.h"
#include "battle_projectiles.h"
#include "battle_projectile_policy.h"
Game g;
int battle_grid_cols(void){return 9;}
const TowerDefenseLevelConfig *g_level;
float CAM_X,CAM_Y,GRID_X=248,GRID_Y=75,CELL_W=80,CELL_H=98;
typedef struct {Game *world; CatapultRows *lob_rows;} BattlePlantsContext;
''' + base + '\n' +curr + r'''
static void compare(BattlePlantsContext *ctx,int r,int dir) {
    Bullet old={0},now={0};old.x=now.x=cell_cx(3);old.dir=now.dir=dir;
    old_lob(ctx,&old,r,3,5.0f);setup_catapult_lob(ctx,&now,r,3,5.0f);
    assert(!memcmp(&old,&now,sizeof now));
}
int main(void) {
    CatapultRows rows={0}; BattlePlantsContext ctx={&g,&rows};g.rows=5;
    for(int i=0;i<ZOMBIE_COUNT;++i){
        Zombie*z=&g.zombies[i];z->used=i%3!=0;z->row=i%5;
        z->x=cell_cx(i%8);z->generation=i+1;z->hypno=i%7==0;
        z->air=i%11==0;z->dying=i%13==0;
    }
    for(int step=0;step<80;++step){
        for(int r=0;r<5;++r){compare(&ctx,r,1);compare(&ctx,r,-1);}
        int j=step*23%ZOMBIE_COUNT;Zombie *z=&g.zombies[j];
        switch(step%4){
            case 0:battle_zombie_row_index_moved(z->row,2);z->row=2;break;
            case 1:z->used=0;break;
            case 2:z->used=1;z->row=step%5;z->generation=++g.zombie_sequence;break;
            case 3:z->hypno=!z->hypno;z->dying=!z->dying;break;
        }
    }
    g.portal_count=1;g.portals[0]=(PortalPair){.active=1,.hittable=1,.row1=2,.col1=5,.row2=4,.col2=2};
    for(int r=0;r<5;++r){compare(&ctx,r,1);compare(&ctx,r,-1);}
    memset(g.zombies,0,sizeof g.zombies);
    g.zombies[119]=(Zombie){.used=1,.row=3,.x=cell_cx(4),.generation=600};
    ++g.zombie_sequence;
    Bullet p={.dir=1,.x=cell_cx(3)};
    setup_catapult_lob(&ctx,&p,1,3,5);
    assert(p.has_target && p.target_id.generation==600);
    compare(&ctx,1,1);
    g.portal_count=0;
    p=(Bullet){.dir=1,.x=cell_cx(3)};setup_catapult_lob(&ctx,&p,1,3,5);assert(!p.has_target);
    battle_zombie_row_index_moved(3,1);g.zombies[119].row=1;
    g.zombies[3]=g.zombies[119];g.zombies[3].generation=++g.zombie_sequence;
    p=(Bullet){.dir=1,.x=cell_cx(3)};setup_catapult_lob(&ctx,&p,1,3,5);
    assert(p.has_target && p.target_id.slot_plus_one==4);
    compare(&ctx,1,1);
    return 0;
}
'''
with tempfile.TemporaryDirectory() as t:
    p=pathlib.Path(t)/'probe.c';p.write_text(src)
    inc=[R/'native/pc/perf/platform/include',R/'native/src']+[R/'native/src'/d for d in ('battle','animation','rendering','gameplay','scenes','audio','debug','platform','zen')]
    exe=p.with_suffix('')
    sp.run([os.getenv('CC','cc'),'-std=gnu11','-O1','-ffunction-sections','-fdata-sections',*['-I'+str(v) for v in inc],str(p),*[str(B/f) for f in ['battle_zombie_row_index.c','battle_entities.c','battle_projectile_policy.c']],'-Wl,-dead_strip' if sys.platform=='darwin' else '-Wl,--gc-sections','-lm','-o',str(exe)],check=True)
    sp.run([str(exe)],check=True)
print('PASS 812 whole-bullet A/B checks plus explicit portal, tie and empty-row expectations')
