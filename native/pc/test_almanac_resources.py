from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
incs=['-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src'),'-I'+str(R/'native/generated/animate')]+['-I'+str(R/'native/src'/x) for x in ['battle','animation','scenes','rendering','gameplay','platform','audio','debug','zen']]
with tempfile.TemporaryDirectory() as td:
 d=Path(td);(d/'resources.c').write_text('''#include <assert.h>
#include <stdlib.h>
#include "scene_almanac.c"
static unsigned attempts[ALM_RESOURCE_COUNT],fail_mask;static int frees,waits,prewarms;
vita2d_texture *asset_load_png(const char*p){for(int i=0;i<ALM_RESOURCE_COUNT;i++)if(!strcmp(alm_resources[i].path,p)){attempts[i]++;if(fail_mask&(1u<<i))return NULL;return (vita2d_texture*)malloc(1);}assert(0);return NULL;}
void vita2d_free_texture(vita2d_texture*t){assert(t);frees++;free(t);}
vita2d_texture *shared_texture_acquire(const char *path,int variant){assert(variant==SHARED_TEXTURE_COLOR);return asset_load_png(path);}
void shared_texture_release(vita2d_texture **slot){vita2d_free_texture(*slot);*slot=NULL;}
void vita2d_wait_rendering_done(void){waits++;}
void render_plant_card_prewarm(void){prewarms++;}
static int sparse, encounter;
int app_plant_unlocked(const char*n){return !sparse || !strcmp(n,"PlantSunFlower") || !strcmp(n,"PlantSunflowerPea");}
int almanac_zombie_seen(const char*n){return encounter && !strcmp(n,"ZombieNormal");}
int app_plant_unlock_rank(const char*n){(void)n;return 0;}
int vita2d_texture_get_width(const vita2d_texture*t){(void)t;return 100;}
int vita2d_texture_get_height(const vita2d_texture*t){(void)t;return 100;}
void vita2d_draw_texture_scale(const vita2d_texture*t,float x,float y,float sx,float sy){(void)t;(void)x;(void)y;(void)sx;(void)sy;assert(0);}
static void drain(void){for(int i=0;i<40;i++)almanac_load_next();}
int main(void){
 almanac_enter();set_view(2);assert(total()==0 && !known(focus));page_move(1);assert(offset==0);
 encounter=1;set_view(2);assert(total()==1 && !strcmp(zombie_at(0)->name,"ZombieNormal"));
 sparse=1;set_view(1);assert(total()==2);assert(strcmp(plant_at(0)->saveName,plant_at(1)->saveName));
 page_move(1);assert(offset==0 && focus==0);sparse=0;
 set_view(2);drain();assert(ground&&zombie_panel&&window&&zombie_thumbs&&bg[2]);assert(!plant_panel);assert(attempts[ALM_GROUND]==1&&alm_resources[ALM_GROUND].state==ALM_LOADED);
 for(int i=0;i<20;i++){focus=i%zcount();drain();}for(int i=0;i<ALM_RESOURCE_COUNT;i++)assert(attempts[i]<=1);
 almanac_leave();assert(waits==1&&ground&&!zombie_thumbs);almanac_release_shell();assert(waits==2);for(int i=0;i<ALM_RESOURCE_COUNT;i++)assert(alm_resources[i].state==ALM_UNREQUESTED&&!*alm_resources[i].texture);
 almanac_enter();set_view(1);drain();assert(ground&&plant_panel&&prewarms==1);unsigned grass_attempts=attempts[ALM_GROUND];set_view(2);drain();assert(ground&&attempts[ALM_GROUND]==grass_attempts);
 almanac_leave();almanac_release_shell();memset(attempts,0,sizeof(attempts));fail_mask=(1u<<ALM_GROUND)|(1u<<ALM_ZOMBIE_THUMBS)|(1u<<ALM_ZOMBIE_BG);
 almanac_enter();set_view(2);drain();assert(!ground&&!zombie_thumbs&&!bg[2]&&zombie_panel&&window);assert(alm_resources[ALM_GROUND].state==ALM_FAILED&&alm_resources[ALM_ZOMBIE_THUMBS].state==ALM_FAILED);
 drain();for(int i=0;i<ALM_RESOURCE_COUNT;i++)assert(attempts[i]<=1);tex(NULL,0,0,100,100);
 almanac_leave();fail_mask=0;almanac_enter();set_view(2);drain();assert(ground&&zombie_thumbs&&bg[2]);assert(attempts[ALM_GROUND]==2);almanac_leave();assert(frees>0);
 puts("PASS direct zombie entry, plant-then-zombie reuse, reentry, rapid focus changes, terminal missing/OOM states, null texture safety and retry after leave");}
''')
 subprocess.run(['gcc','-std=gnu11','-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer','-ffunction-sections','-fdata-sections',*incs,str(d/'resources.c'),'-Wl,--gc-sections','-lm','-o',str(d/'resources')],check=True)
 subprocess.run([str(d/'resources')],check=True)
 src=(R/'native/src/scenes/scene_almanac.c').read_text();draw=src[src.index('void almanac_draw'):]
 ground=draw.index('tex(ground,625,view==1?ALM_PLANT_GROUND_Y:98.0f,240,182)')
 zombie=draw.index('draw_zombie_sprite(zd,ALM_ZOMBIE_ART_CX');panel=draw.index('tex(view==1?plant_panel:zombie_panel')
 assert ground<zombie<panel
 print('PASS original ground positions and ground -> zombie -> panel submission order unchanged')
