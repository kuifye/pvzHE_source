#ifndef BATTLE_UMBRELLA_H
#define BATTLE_UMBRELLA_H
#include <string.h>
#include "battle_internal.h"
#include "battle_common.h"
/* Shared area protection; projectile reflection remains each plant's own ability. */
/* v304：名单缺 PlantCoffeeleaf（咖啡伞）—— 它和伞叶/坚果保护伞/叶子高坚果
 * 在反编译里挂的是**同一个** BlockComponent（TowerDefensePlantCoffeeleaf.cs
 * :52 取 BlockComponent、:57 SetCheckRectangleSize(grid*4)），只是 .res 没
 * 把 blockType 显式写出来（只有 Nutleaf 写了 ["General","Jump"]），而移植版
 * 的伞判定是名字白名单、不读 blockType，于是漏登记就等于挡不住蹦极。
 * 注意这份名单同时管「抛射弹落地」与「BOSS 导弹」（battle.c:1847/1949），
 * 咖啡伞一起挡是对的 —— 原作同一个 BlockComponent 也管 IProjectileZone。 */
static inline int battle_umbrella_name(const char *name){
    if(!name)return 0;
    static const char *names[]={"PlantUmbrellaleaf","PlantNutleaf","PlantStarleaf","PlantSealeaf","PlantTallnutUmbrella","PlantUmbrellaTorch","PlantCoffeeleaf"};
    for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);i++)if(!strcmp(name,names[i]))return 1;
    return 0;
}
static inline Plant *battle_umbrella_cover(Game *w,int row,int col){
    if(!w || row<0 || row>=w->rows || col<0 || col>=COLS)return NULL;
    for(int r=row-1;r<=row+1;r++)for(int c=col-1;c<=col+1;c++){
        if(r<0 || r>=w->rows || c<0 || c>=COLS)continue;
        for(int sl=0;sl<TD_SLOT_COUNT;sl++){
            Plant *p=&w->plants[r][c][sl];
            if(!p->used || p->hp<=0 || p->asleep || p->hypno_sleep)continue;
            const TowerDefensePlantRow *d=pdef(p->type);
            if(d && battle_umbrella_name(d->saveName))return p;
        }
    }
    return NULL;
}
/* v305：挡下东西时播一次 Block（原作 BlockComponent.OnBlock ->
 * SetAnimation("Block", loop=false)）。贴图见 plant_block_catalog.h。
 * 只在不播别的动作时挂，避免把伞叶的开火 / 受伤动作顶掉。 */
static inline void battle_umbrella_block_anim(Plant *p){
    if(!p || !p->used || p->visual_action.kind)return;
    p->visual_action.kind=PLANT_VISUAL_BLOCK;
    p->visual_action.elapsed=0.0f;
}
/* Umbrella timers occupy the action slot used by squash plants. */
static inline void battle_umbrella_reflect_tick(Game *w, float dt){
    for(int r=0;r<w->rows;r++)for(int c=0;c<COLS;c++)for(int sl=0;sl<TD_SLOT_COUNT;sl++){
        Plant *p=&w->plants[r][c][sl];
        if(!p->used || p->umbrella_reflect_t==0.0f)continue;
        const TowerDefensePlantRow *d=pdef(p->type);
        if(!d || !battle_umbrella_name(d->saveName))continue;
        if(p->umbrella_reflect_t>0.0f){
            p->umbrella_reflect_t-=dt;
            if(p->umbrella_reflect_t<=0.000001f)
                p->umbrella_reflect_t -= 11.0f / 22.0f - 0.05f;
        }else{
            p->umbrella_reflect_t+=dt;
            if(p->umbrella_reflect_t>=0.0f)p->umbrella_reflect_t=0.0f;
        }
    }
}
#endif
