/* 吞墓碑：清除->掉落->自身消失->埋雷者种成熟雷，顺序保持原状。 */
#include "battle_plant_grave.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_world.h"
#include "battle_actions.h"
#include "battle_plant_life.h"
#include "battle_loot.h"
#include "audio_sfx.h"
#include "plant_visual_action.h"
#include "plant_behavior.h"
#include "loot_table.h"
#include <string.h>

/* ---- 组件：B. 清墓碑 GravebusterComponent ----
 * v74 落地墓碑格，v90 起真正清除本格墓碑（此前只是 5s 占位消失）。 */
/* v201：墓碑埋雷者吃完墓碑，原地留一株「已经出土」的阳光土豆雷。
 *
 * 落位复用 battle_actions_plant_forced()（加农炮落点、关卡预置植物同一条
 * 路径），拿到实体后把上膛倒计时清零并置 armed：
 *   battle_render.c 的土豆雷分支只在 !armed 时画嫩芽/出土过程，
 *   armed=1 + arm_timer=0 就是成熟可引爆的状态。玩家不用再等 15 秒。
 *
 * 调用点在 plant_destroy() **之后** —— plant_forced 会检查同槽是否已占用，
 * 埋雷者自己还占着 GROUND 槽时是种不进去的。 */
static void grave_leave_armed_sunmine(Game *w, int r, int c) {
    int type = pb_type_of_name("PlantSunMine");
    if (type <= 0) return;
    if (!battle_actions_plant_forced(w, type, r, c)) return;
    int slot = pb_slot_of(type);
    if (slot < 0 || slot >= TD_SLOT_COUNT) slot = TD_SLOT_GROUND;
    Plant *m = &w->plants[r][c][slot];
    if (!m->used) return;
    m->arm_timer = 0.0f;
    m->armed = 1;
    m->visual_time = 0.0f;
}

int battle_plant_grave_try(Game *world, const BattlePlantEffects *effects, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)d;
/* ---- B. 清墓碑（GravebusterComponent）----
 * 原作 GravebusterComponent.cs:22  consumeDuration = 5.0
 *      requireGravestoneTarget = true：必须种在墓碑格上才进入清理状态。
 * battle_actions.c 的墓碑格种植拦截已对 pb_is_gravebuster 放行，
 * 所以能走到这里的吞噬者脚下就是墓碑；到点清掉墓碑并自身消失，
 * 留下可种植的空地（与原作一致）。 */
if (pb_is_gravebuster(p->type)) {
    if (!battle_world_grave_at(world, r, c)) {
        p->act_timer = 0.0f;   /* 没有目标就不吃，也不白白耗掉自己 */
        return 1;
    }
    if (!p->act_done) {
        const PlantActionProfile *land_profile =
            plant_visual_profile(pdef(p->type)->saveName, PLANT_VISUAL_ATTACK);
        if (land_profile) {
            p->visual_action.kind = PLANT_VISUAL_ATTACK;
            p->visual_action.elapsed = 0.0f;
        }
        p->act_done = 1;
    }
    p->act_timer += dt;
    if (p->act_timer >= 5.0f) {
        audio_sfx_play("GraveBusterChomp");   /* v97 GravebusterComponent.consumeAudio */
        battle_world_clear_grave(world, r, c);
        /* v201：所有墓碑吞噬类（墓碑吞噬者 / 埋雷者 / 爆破者 / 宝藏吞噬者）
         * 吃掉墓碑后必爆一枚银币或金币。概率与面值全在
         * gameplay/loot_table.c 的 LOOT_TABLE_GRAVE_EATEN，调概率不用改这里。 */
        battle_loot_drop(world, &LOOT_TABLE_GRAVE_EATEN,
                         cell_cx(c), cell_bottom(r) - S(18.0f),
                         effects->rnd());
        /* v394：墓碑爆破者（原作 TowerDefensePlantGravebomber.GravebusterOver）：
         * 吃完墓碑先 ExplodeComponent.Explode()（樱桃爆炸云 + ExplodeHurt 伤害），
         * 再把 3x3 邻域的墓碑全部 Destroy()（含本格，battle_world_clear_grave
         * 幂等）。爆炸走 battle_plants_explode 公共通道（与伪装樱桃
         * disg_cherry_burst 同款）；原作 ExplodeDefinition 用
         * CherryBombExplosion 粒子、形状约 240x294px（~3x3 格），伤害值
         * .res 抓不到，按樱桃档 1800 近似，range 1.0 -> (int) 截断 3x3 窗口。 */
        if (!strcmp(pdef(p->type)->saveName, "PlantGravebomber")) {
            PbExplode ex;
            memset(&ex, 0, sizeof ex);
            ex.method = PB_EXP_RANGE;
            ex.rangeX = 1.0f;
            ex.rangeY = 1.0f;
            ex.hurt   = 1800.0f;
            audio_sfx_play(audio_sfx_explode_for(pdef(p->type)->saveName, 0));
            battle_plants_explode_visual(world, &ex, r, c, "PlantCherryBomb");
            battle_plants_explode(world, effects, &ex, r, c, 0);
            for (int dr = -1; dr <= 1; ++dr)
                for (int dc = -1; dc <= 1; ++dc)
                    battle_world_clear_grave(world, r + dr, c + dc);
        }
        /* v201：埋雷者额外在原地留一株已出土的阳光土豆雷。
         * 先记标记、先销毁自己，再落位 —— 见 grave_leave_armed_sunmine() 注释。 */
        int is_grave_mine = !strcmp(pdef(p->type)->saveName, "PlantGraveMine");
        plant_destroy(world, p, PLANT_DIE_TIMEOUT, NULL);
        if (is_grave_mine) grave_leave_armed_sunmine(world, r, c);
    }
    return 1;
}
    return 0;
}

