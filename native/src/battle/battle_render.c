#include "almanac_progress.h"
#include "boss_projectile_policy.h"
#include "asset_path.h"
#include "achievements.h"
/* Battle presentation extracted without changing draw order or animation rules. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <vita2d.h>
#include "battle_render.h"
#include "battle_render_assets.h"
#include "battle_field_stripe.h"
#include "battle_render_background.h"
#include "zombie_visual_decision.h"
#include "battle_render_night.h"
#include "battle_cold_aura.h"
#include "battle_plant_auras.h"
#include "rendering/spike_magic_art.h"
#include "battle_slot.h"
#include "battle_render_order.h"
#include "boss_meter.h"
#include "battle_level_override.h"  /* v212：HUD 波数走覆盖入口（轻量头） */
#include "app.h"    /* v277：draw_ui 的 app_level_has_boss() 声明在 app.h；原先漏 include，-Werror 下直接编译失败 */
#include "battle_geometry.h"
#include "battle_night_light.h"
#include "battle_night_rules.h"
#include "gameplay/plant_element.h"
#include "battle_hit_flash.h"  /* 受击闪亮：与铲子高光共用加法混合 */
#include "battle_shadow.h"     /* v170 角色脚底阴影：高度衰减 + 逐株缩放表 */
#include "plant_anchor_catalog.h"  /* v161 根茎锚点 + 出膛点合成表 */
#include "battle_mount_lift.h"    /* v228 底座挂载抬高：立绘与出膛共用判定 */
#include "battle_ladder_visual.h"  /* Smooth ascent/crest/descent over placed ladders */
#include "battle_plants.h"   /* v91 battle_cannon_ready() 装填指示（inline，无链接依赖） */
#include "orig/td_zombie.h"  /* v166：罐内僵尸立绘要 TD_ZOMBIE_DEF_COUNT 判边界 */
#include "battle_projectiles.h"
#include "render.h"
#include "plant_tint.h"   /* v229：卡面 / 虚影 / 战场球共用同一份染色判定 */
#include "plant_card.h"   /* v82：卡面统一走 PLANT_CARD_ART（原作图鉴卡） */
#include "grave_art.h"    /* v84：占格障碍走原作图集 + 钻出动画 */
#include "coin_art.h"     /* v121：掉落钱币走原版 PvZ1 分件贴图 */
#include "coin_hud.h"     /* v133：胜利推车飞向钱袋的终点 (554,524) */
#include "rise_dirt.h"    /* v86：伴舞破土口的原作尘土动画帧 */
#include "zombie_head_art.h"  /* v87：植物头僵尸死亡时摘头 */
#include "debug_cheat.h"
#include "plant_behavior.h"
#include "sprite_draw_stats.h"
#include "sprite_quad.h" /* T11 sealed ice-tile scope */   /* v278：sprite_draw_stats_record/hold 的声明；新增调用原先漏 include，-Werror 下编译失败 */
#include "zombie_sprite.h"
#include "battle_zombie_aquatic.h"
#include "zombie_ash.h"      /* v199 爆炸致死 ashScene 一次性动画 */
#include "plant_sprite.h"
#include "png_sprite_cache.h"
#include "boss_classic.h"
#include "portal_art_catalog.h"  /* v162：传送门用原作 AdobeAnimate 烘焙帧条 */
#include "vase_art_catalog.h"    /* v165：砸罐子的罐子与锤子帧条 */
#include "battle_vase.h"         /* v165：罐子池 / 锤子动画状态 */
#include "battle_hammer.h"       /* v167：锤僵尸的锤子位置与挥锤进度 */
#include "battle_izm.h"          /* v193：我是僵尸的脑子 / 分界列口径 */
#include "orig/td_izm_art.h"     /* v196：IZM 全部美术由 pck 导出，尺寸/路径单一口径 */
#include "orig/td_gravestone.h"   /* v81：墓碑/符文石/宝箱外观类别 TD_GRAVE_LOOK_* */
#include "zombie_crater_art.h"  /* v190: zombie crater atlas cell layout */
#include "battle_common.h"
#include "zombie_pogo.h"
#include "battle_actions.h"   /* v143 铲子指向哪株植物 */
#include "battle_tutorial.h"  /* v224：1-5 戴夫铲子教程叠加层 */
#include "battle_garlic.h"
#include "battle_burn.h"     /* v94 火豌豆挂身火焰 / 红热染色 */
#include "battle_ice.h"      /* v95 冰减速染色 / 命中碎雪 / 冰壳 */
#include "battle_fog.h"      /* v204 战场迷雾：逐格 cel + tint（原版 DrawFog） */
#include "battle_melon_splat.h" /* v103 西瓜碎裂粒子（12 颗 37px 全向） */
#include "battle_map.h"      /* 背景/草坪由地图模块统一管理 */
#include "battle_entry_preview.h"
#include "zombie_sprite.h"

void battle_request_entry_pages(const TowerDefenseLevelConfig *level) {
    int types[BATTLE_ENTRY_PREVIEW_MAX], weights[BATTLE_ENTRY_PREVIEW_MAX];
    int count = battle_entry_roster(level, types, weights, BATTLE_ENTRY_PREVIEW_MAX);
    for (int i = 0; i < count; ++i) zombie_sprite_request_preview(types[i]);
}
#include "gameplay/lookstar_rules.h"  /* v159：观星格提示虚影 */

/* v159：半透明植物虚影的 alpha。原作 LookStarManager.previewOpacity 默认 0.5，
 * 移植版沿用 v134 种植前 PreviewSprite 的 155/255，让两种提示看起来完全一致。 */
#define PLANT_PREVIEW_TINT RGBA8(255, 255, 255, 155)

/* v171：立体投影的染色 —— 纯黑 + 低 alpha（贴图自身的逐像素 alpha 会再乘一层，
 * 所以边缘自然软）。浓度改这里就能整体加深/变淡，不用重导贴图。 */
#define CHAR_SHADOW_SIL_TINT RGBA8(0, 0, 0, CHAR_SHADOW_SIL_ALPHA)

/* v156：完整视觉状态表按僵尸池槽位一一对应，池扩容时两者必须同步。 */
_Static_assert(ZOMBIE_SPRITE_STATE_SLOTS >= ZOMBIE_COUNT,
               "zombie visual-state table must cover every zombie pool slot");

#define PROJ_VIS_SCALE 1.0f

/* v209：小猫向日葵（PlantCatFlower）身边那颗「萤火虫阳光」（Bullet.mote）。
 * 维护者 2026-11-11：贴图比原来小一半，并且要有一层「轻微辉光」。
 *   CAT_MOTE_ART_SCALE  只作用于 mote 的绘制高度，同图元的真正阳光 / 阳光
 *                       弹（Sun projectile 还有别的使用点）一律不变。
 *   CAT_MOTE_GLOW_SCALE 辉光半径相对**缩小后**高度的比例；三层同心圆按
 *                       1.00 / 0.66 / 0.40 递减半径、递增 alpha，模拟径向
 *                       衰减（vita2d 固定管线没有 fragment shader）。 */
#define CAT_MOTE_ART_SCALE   0.50f
#define CAT_MOTE_GLOW_SCALE  1.65f
/* v296：阳光孢子（SunSpore）走自己的 45x43 图元，比小阳光 27x26 大，
 * 这里把绘制高度再收一档，让观感尺寸仍在萤火虫那一圈（略大 15%）。
 * 游走 / 呼吸闪烁 / 三层辉光 / 追击等效果参数一律复用，不另写一套。 */
#define SUN_SPORE_ART_SCALE  0.70f

/* v213：西瓜坚果（PlantMelonnut）投出的西瓜弹。它与西瓜投手共用 Melon
 * 图元（TD_PROJECTILES 第 20 项），图集不能改，所以按**单发**缩 50%：
 * fire_bullet_proj() 给这株的弹置 Bullet.half_art，这里只缩绘制高度。 */
#define MELONNUT_ART_SCALE   0.50f

/* v312：钻石种子（PlantDiamondseed）打出的 CoinDiamond 图元是 45x45，
 * 按 PROJ_VIS_SCALE 原样画出来接近豌豆的两倍大。用户口径「把钻石贴图
 * 改小一点」，这里只收绘制高度，图集切片与碰撞半径都不动；
 * CoinGold 等其它币种共用同一张 proj_atlas，不受影响。 */
#define DIAMOND_ART_SCALE    0.70f

/* v314：精灵孢子弹（PuffShroomElfPuff）的出膛放大。
 * 原作 ProjectilePuffShroomElfPuff.Refresh() 用 0.25 秒把 transformPoint.Scale
 * 从 0 补到 1，所以刚喷出来是一个小点、飞出去才长满；移植侧原来满尺寸凭空
 * 出现，36 发一起炸时看着像「一圈现成的子弹凭空冒出来」。
 * 时间不改 Bullet 布局：这一发由 battle_plants.c 的 elf_release_spores()
 * 固定按 life = 2.0s 发射（见该函数 `v.life = 2.0f`），而
 * battle_projectile_timer_expired() 每帧从 life 里扣 dt，所以
 * **飞行时间 = ELF_SPORE_LIFE - b->life**，等价于一个 age 字段。
 * 只对这一种弹生效（按弹种名判定），别的弹种一个像素都不动。 */
#define ELF_SPORE_GROW_SEC  0.25f
#define ELF_SPORE_LIFE      2.0f   /* 必须与 elf_release_spores() 的 v.life 一致 */

/* ===== V173：核弹菇爆炸演出 ============================================
 * 原作 DoomShroomExplosion.scn 不是「一张动画」，而是 6 组 GPUParticles2D
 * （Stem / Base / Top / Top2 / Top3 / Top4）加一个 Doom Sprite2D；三张 PNG
 * 是**单个粒子**的贴图，整朵云靠多实例拼接：
 *   Base 471x85 = 3 帧 x 157x85 —— 碗状云边由小到大扩散，三帧**连续播放**
 *                （早期实现把整条 471 当一张画，才出现「三个碗并排」）
 *   Stem 136x229 紫色柱
 *   Top  147x157 单个云团；原作 4 个 Top 发射器叠成云顶团簇
 *   坑洞        由 draw_craters() 在地面层画（explosion_visual 已 AddACrater）
 *   Doom.png    「轰隆!!」漫画拟声字（200x200）
 *   HypnoDoom.png「魅惑!」属于毁灭诱惑菇 HypnoDoomShroom（kind 23），
 *                不是毁灭菇的变体，两者别混用。
 *
 * 屏幕级演出的真值在 ExplodeComponent.cs:466-472：
 *   screenColorBlinkUse = true
 *     → ViewManager.FullScreenColorBlink(Colors.DarkSlateBlue #483D8B,
 *        screenColorBlinkDuration=0.5, screenColorBlinkRise=false)
 *       rise=false 的曲线是「瞬间压到峰值，再线性降到 0」。
 *   cameraShakeUse = true
 *     → CameraShake(force=5, interval=0.05, time=4)
 *       首步 dir*force，之后每步 -offset/2，共 4 步（0.20s）。
 * 5 株毁灭菇的 ExplodeDefinition.res 全部显式写了 screenColorBlinkUse=True；
 * 颜色/时长/rise 未覆写，故取 C# 默认值。
 *
 * 置 0 整体退回 v166 的「三层静态贴图 + 无屏幕特效」。
 * ====================================================================== */
#ifndef DOOM_SHOW_ENABLE
#define DOOM_SHOW_ENABLE 1
#endif

#define DOOM_FLASH_SEC      0.5f    /* screenColorBlinkDuration */
/* v191（用户 2026-11-10）：全屏紫色再明显 30%。原 0.62 → 0.806。 */
#define DOOM_FLASH_PEAK     0.806f  /* 原版 color.A=1.0；移植版按「加深」观感衰减 */
#define DOOM_FLASH_R          72
#define DOOM_FLASH_G          61
#define DOOM_FLASH_B         139

#define DOOM_BASE_FRAME_SEC 0.085f  /* Base 3 帧连续播放，0.255s 播完 */
#define DOOM_BASE_SCALE     1.45f
#define DOOM_STEM_SCALE     0.60f
#define DOOM_TXT_SEC        1.05f
#define DOOM_TXT_POP_SEC    0.10f
#define DOOM_SHAKE_FORCE    6.0f    /* cameraShakeForce；v191 由 5 提到 6（用户要求震得更明显一点） */
#define DOOM_SHAKE_STEP_SEC 0.05f   /* cameraShakeInterval */
#define DOOM_SHAKE_STEPS    4       /* cameraShakeTime */

/* ---- v191 寒冰菇类：全屏冰蓝闪烁（与毁灭菇紫闪同款，只换色相）----------
 * 时长 / 浓度峰值 / 震屏参数全部沿用毁灭菇那一套，保证两族植物分量一致；
 * 色相取偏青的深蓝，观感是「整个画面瞬间压暗并泛冰蓝」，与紫色区分明显。
 * 触发点在 battle_plants.c::cold_screen_flash(ctx, scale)，四处：寒冰菇类
 * 植物本体（1.0）/ 冰壳·寒冰炸弹亡语（1.0）/ 寒光土豆雷（1.0）/
 * 寒冰炮落点（0.5，炮击太频繁，只闪一半）。scale 只压染色，不压震屏。 */
#define COLD_FLASH_PEAK     0.806f
#define COLD_FLASH_R          38
#define COLD_FLASH_G          94
#define COLD_FLASH_B         164

static const TowerDefenseLevelConfig *boss_preview_art_level;

/* Fixed draw art is owned by battle_render_assets; draw calls are read-only. */
void battle_render_prepare_resources(const TowerDefenseLevelConfig *level) {
    battle_render_assets_prepare(&g);
    if (level && battle_bowling_stripe_column(level->name))
        battle_render_assets_prewarm_one(BART_IZM_STRIPE);
    if (boss_preview_art_level != level) {
        boss_preview_art_level = level;
        if (app_level_has_boss(level)) {
            battle_render_assets_prewarm_one(BART_BOSS_FALLBACK);
            battle_render_assets_prewarm_one(BART_BOSS_DAVE_FALLBACK);
        }
    }
    battle_render_background_prepare(level);
}

/* User-provided card frame; load once and tint only the frame, not the art. */
static vita2d_texture *battle_card_slot_texture(void) {
    return battle_render_assets_get(BART_CARD_SLOT);
}
/* v275：卡槽底图（BattleCardSlot.png，白 tint、alpha 190）。
 * 植物卡一直是这张，IZM 的僵尸卡以前是手画的深绿矩形，两边不是一套；
 * 现在两种卡都走这里，同色同透明。
 * fallback 是贴图缺失时的兜底色（不改变原有配色口径）。 */
static void draw_battle_card_slot_bg(float x,float y,float w,float h,
                                     unsigned int fallback) {
    vita2d_texture *frame=battle_card_slot_texture();
    if(frame) {
        float fw=(float)vita2d_texture_get_width(frame);
        float fh=(float)vita2d_texture_get_height(frame);
        if(fw>0.0f && fh>0.0f) {
            vita2d_draw_texture_tint_part_scale(frame,x,y,0,0,fw,fh,
                w/fw,h/fh,RGBA8(255,255,255,190));
            return;
        }
    }
    vita2d_draw_rectangle(x,y,w,h,fallback);
    vita2d_draw_rectangle(x,y,w,2,RGBA8(20,24,18,255));
}
static vita2d_texture *battle_sun_bar_texture(void) {
    return battle_render_assets_get(BART_SUN_BAR);
}
/* v115：原作种子卡框 PacketNormal.png（选卡界面用的那张）。传送带卡与
 * 卡片雨掉落卡共用 —— 之前这两处只把 64x64 图鉴卡面（对后补的 59 株来说
 * 就是一张透明底立绘）直接贴上去，没有卡框，看着不像「一张卡」。 */
static vita2d_texture *battle_packet_frame_texture(void) {
    return battle_render_assets_get(BART_PACKET_FRAME);
}
/* v??：传送带底图（用户 2026-11-09）。钉在屏幕最上方、左距 399，水平拉伸覆盖整条卡道。 */
static vita2d_texture *battle_conveyor_belt_texture(void) {
    return battle_render_assets_get(BART_CONVEYOR_BELT);
}
/* v166 手动炮的瞄准准星。
 *
 * 原作（CursorObject.cs:202 CURSOR_TYPE_COBCANNON_TARGET）在瞄准态直接把
 * IMAGE_COBCANNON_TARGET 画在鼠标位置（DrawImageCel 的 -11,7 是让准星中心
 * 对齐光标的偏移）。用户 2026-11-09 要求把这个光标做出来。
 *
 * PSV 没有自由鼠标：手柄是格光标、触屏是手指所在格，所以准星吸附到**格
 * 中心行**（不是像素）；落点换算 battle_plants_cannon_fire() 用的也是
 * cell_cx/cell_shot_y，两者同源，不会出现「看着在 A 格、实际打 B 格」。
 *
 * 影子（CobCannon_target_shadow）是同一轮廓的半透明黑剪影：准星本体悬在
 * 格子上方一点、影子贴地，两者一起看才读得出「准星指向哪一格地面」。
 * 两张图都由 tools/bake_cannon_target.py 从 pck 烘焙，走 pick/ 目录。 */
static vita2d_texture *battle_cannon_mark_texture(int shadow) {
    return battle_render_assets_get(shadow ? BART_CANNON_SHADOW : BART_CANNON_MARK);
}

/* v170：准星锚在**像素落点**（与格子解耦，点哪标哪）。影子与本体完全重叠，
 * 只往下偏 2px —— 用户口径「先把两者完全重叠，然后 shadow 往下 2px 就行了」。 */
static void draw_cannon_target(float ax, float ay) {
    vita2d_texture *mark   = battle_cannon_mark_texture(0);
    vita2d_texture *shadow = battle_cannon_mark_texture(1);
    vita2d_texture *ref    = mark ? mark : shadow;
    if (!ref) return;
    float w = S((float)vita2d_texture_get_width(ref));
    float h = S((float)vita2d_texture_get_height(ref));
    if (w <= 0.0f || h <= 0.0f) return;
    float dx = ax - w * 0.5f;
    float dy = ay - h * 0.5f;
    if (shadow) {
        float sw = (float)vita2d_texture_get_width(shadow);
        float sh = (float)vita2d_texture_get_height(shadow);
        if (sw > 0.0f && sh > 0.0f)
            vita2d_draw_texture_scale(shadow, dx, dy + S(2.0f), w / sw, h / sh);
    }
    if (mark) {
        float mw = (float)vita2d_texture_get_width(mark);
        float mh = (float)vita2d_texture_get_height(mark);
        if (mw > 0.0f && mh > 0.0f)
            vita2d_draw_texture_scale(mark, dx, dy, w / mw, h / mh);
    }
}

/* 在 (x,y,w,h) 里画一张完整卡：先铺卡框，再把 64x64 图鉴卡面等比嵌进上部，
 * 下方留出原作的名字 / 费用条。内缩比例照选卡界面（50x62 卡框 + 44x44 卡面），
 * 所以传送带 50x40、雨卡 60x60 都能直接复用，不需要各自硬编码坐标。 */
static void draw_plant_packet_card(int type,float x,float y,float w,float h) {
    vita2d_texture *frame=battle_packet_frame_texture();
    if(frame) {
        float fw=(float)vita2d_texture_get_width(frame),fh=(float)vita2d_texture_get_height(frame);
        if (fw>0.0f && fh>0.0f) {
            /* v???：保持卡框原始长宽比，等比 fit 进 (w,h) 并居中，
             * 杜绝 (w/fw, h/fh) 非等比拉伸把背景图压扁。 */
            float scale = (w/fw < h/fh) ? (w/fw) : (h/fh);
            float dw = fw*scale, dh = fh*scale;
            vita2d_draw_texture_scale(frame, x + (w-dw)*0.5f, y + (h-dh)*0.5f, scale, scale);
        } else {
            vita2d_draw_texture_scale(frame,x,y,w/fw,h/fh);
        }
    } else {
        /* 贴图没加载出来也保持「一张卡」的样子，绝不退化成裸立绘。 */
        vita2d_draw_rectangle(x,y,w,h,RGBA8(238,232,205,255));
        vita2d_draw_rectangle(x,y+h*0.82f,w,h*0.18f,RGBA8(120,170,80,255));
    }
    float art=w*0.88f;
    if(art>h*0.71f)art=h*0.71f;
    float ax=x+(w-art)*0.5f, ay=y+h*0.08f;
    const char *name=(type>0 && type<=TD_PLANT_COUNT)?TD_PLANTS[type-1].saveName:NULL;
    /* 后补的 6 株没有图鉴卡面时，plant_card 会画原作空卡框 PacketNormal。 */
    if(!name || !draw_original_plant_card(name,ax,ay,art))
        plant_card_draw_type(type,ax,ay,art,art);
}
/* Use the original bundled game font; outline makes the price legible over
 * both the translucent slot and conveyor cards. */
/* v305：抽成可换色 / 可换字号的版本 —— 爆发替换来的蘑菇用绿色价格，
 * 旁边再补一个更小的「(-15)」，让玩家一眼看出这张卡降价了。 */
static void draw_card_cost_ex(float x,float y,const char *text,
                              unsigned int color,float size) {
    const unsigned int black=RGBA8(0,0,0,255);
    draw_text(x-1,y,size,black,text);
    draw_text(x+1,y,size,black,text);
    draw_text(x,y-1,size,black,text);
    draw_text(x,y+1,size,black,text);
    draw_text(x,y,size,color,text);
}
static void draw_card_cost(float x,float y,const char *text) {
    draw_card_cost_ex(x,y,text,RGBA8(255,255,255,255),15.0f/7.0f);
}

/* v196「我是僵尸」原作美术：三张图全部由 tools/export_izm_art.py 从 pck
 * 解码（Brain / SunBrain / Stripe），渲染层一个像素都不自己画。
 * 懒加载：缺图时静默跳过；build.sh 出包前会检查并重导，实机不会缺。 */
enum { IZM_TEX_BRAIN, IZM_TEX_SUNBRAIN, IZM_TEX_STRIPE, IZM_TEX_COUNT };
static vita2d_texture *izm_art(int k) {
    if (k < 0 || k >= IZM_TEX_COUNT) return NULL;
    return battle_render_assets_get((BattleRenderArtId)(BART_IZM_BRAIN + k));
}
/* 以中心点 (cx,cy) 为锚，按高度 h 等比缩放绘制一张原作贴图。 */
static void izm_draw_icon(vita2d_texture *t, float cx, float cy, float h) {
    if (!t || h <= 0.0f) return;
    float th = (float)vita2d_texture_get_height(t);
    if (th <= 0.0f) return;
    float s = h / th;
    float w = (float)vita2d_texture_get_width(t) * s;
    vita2d_draw_texture_scale(t, cx - w * 0.5f, cy - h * 0.5f, s, s);
}

/* v197 解谜 shader（PuzzleShaderComponent.cs + ShaderEffectComponent.cs +
 * ShaderTowerDefenseCharacter.gdshader）：IZM 关卡里每株植物都被置
 * shaderParameter="puzzle" → EFFECT_PUZZLE(1<<6) → fragment 里
 *     const vec4 puzzleColor = vec4(0.81, 0.74, 0.5, 1.0);
 *     COLOR *= puzzleColor;
 * 也就是整株乘一层米黄/做旧色，**不是**普通植物那样原色渲染。
 * vita2d 没有 fragment shader，用等价的逐通道乘法 tint 复现；常量来自
 * battle_izm.h，避免把 0.81/0.74/0.5 抄成两份。 */
#define IZM_PUZZLE_TINT RGBA8(IZM_PUZZLE_R, IZM_PUZZLE_G, IZM_PUZZLE_B, 255)

/* 合成两个乘法 tint：shader 作用于最终 COLOR，所以辉光层 / 受击加光层
 * 也必须带同一层染色，否则解谜植物一被打就洗回原色。 */
static unsigned int tint_mul(unsigned int a, unsigned int b) {
    int ar=(int)(a & 255u),         ag=(int)((a >> 8) & 255u);
    int ab=(int)((a >> 16) & 255u), aa=(int)((a >> 24) & 255u);
    int br=(int)(b & 255u),         bg=(int)((b >> 8) & 255u);
    int bb=(int)((b >> 16) & 255u), ba=(int)((b >> 24) & 255u);
    return RGBA8(ar*br/255, ag*bg/255, ab*bb/255, aa*ba/255);
}

/* 与 izm_draw_icon 同锚点但带 tint：BrainSun 掉落物要跟普通阳光一样做
 * pop-in / 淡出 / 拾取飞行时的亮度变化，缺了 tint 会一直全亮。 */
static void izm_draw_icon_tint(vita2d_texture *t, float cx, float cy,
                               float h, unsigned int tint) {
    if (!t || h <= 0.0f) return;
    float th = (float)vita2d_texture_get_height(t);
    if (th <= 0.0f) return;
    float s = h / th;
    float tw = (float)vita2d_texture_get_width(t);
    vita2d_draw_texture_tint_part_scale(t, cx - tw * s * 0.5f, cy - h * 0.5f,
            0.0f, 0.0f, tw, th, s, s, tint);
}

static const TowerDefenseLevelConfig *flag_level;
static const TowerDefenseLevelWaveManagerConfig *flag_manager;
static uint64_t flag_bits;
static int flag_total,flag_step;

void battle_render_progress_track(float x, float y, float scale, float progress) {
    vita2d_texture *meter = battle_render_assets_get(BART_FLAG_METER);
    if (!meter) return;
    float fill = 143.0f * fminf(1.0f, fmaxf(0.0f, progress));
    vita2d_draw_texture_part_scale(meter, x, y, 0, 0, 158, 27, scale, scale);
    if (fill > 0)
        vita2d_draw_texture_part_scale(meter, x + (151.0f-fill)*scale, y,
                                      151.0f-fill, 27, fill, 27, scale, scale);
}

static int battle_ui_shows_sun(const Game *world) {
    /* Default conveyors hide the balance and costs. */
    return !world->conveyor_active || !world->conveyor.config ||
           strcmp(world->conveyor.config->type, "Default") != 0;
}

static void draw_seed_cards(const Game *world, int show_sun) {
    char buf[32];
    /* 传送带底图：钉在屏幕最上方、左距 399，按原生分辨率 1:1 绘制（不水平拉伸）。 */
    if (world->conveyor_active) {
        vita2d_texture *belt = battle_conveyor_belt_texture();
        if (belt) {
            vita2d_draw_texture_scale(belt, CONVEYOR_BELT_DRAW_X, 0.0f, 1.0f, 1.0f);
        }
    }

    /* 种子卡（布局常量 CARD_* 见 battle_render.h，与触摸命中共用一套） */
    /* Keep right-edge clipping for effects; new cards spawn fully inside the
     * belt at reveal_x - card_width. The background is not clipped. */
    int belt_reveal = world->conveyor_active;
    if (belt_reveal) vita2d_set_clip_rectangle(0.0f, 0.0f, CONVEYOR_BELT_REVEAL_X, 544.0f);
    for (int i = 1; i <= world->seed_count; i++) {
        const Seed *sd = &world->seeds[i];
        float x=battle_card_x(world,i), y=battle_card_y(world,i);
        float card_w=battle_card_width(world), card_h=battle_card_height(world);
        /* v305 爆发演出：卡槽轻微左右振动（±2px，0.35s 内线性衰减）。 */
        if (world->insp_shake_t > 0.0f) {
            float k = world->insp_shake_t / INSP_SHAKE_SEC;
            x += S(2.0f) * k * sinf((INSP_SHAKE_SEC - world->insp_shake_t) * 60.0f);
        }
        /* v305 换卡演出：新卡从左侧滑入（旧卡在循环末尾画成向左飞出）。 */
        if (world->insp_swap_t > 0.0f && i == world->insp_swap_slot) {
            float t = 1.0f - world->insp_swap_t / INSP_SWAP_SEC;
            x -= (1.0f - t) * (card_w + 8.0f);
        }
        int affordable = (world->sun >= (float)sd->cost) && (sd->cd <= 0);
        if (sd->zombie_type > 0) {
            /* v129：魅惑僵尸卡没有植物卡贴图，直接画僵尸立绘。
             * v275：底换成和植物卡同一张卡槽矩形（原来是自己画的深绿块），
             * 立绘位置/尺寸不动。 */
            draw_battle_card_slot_bg(x,y,card_w,card_h,RGBA8(58,74,46,255));
            zombie_sprite_set_preview(i, ZVS_TAG_BATTLE_SEED);
            draw_zombie_sprite(sd->zombie_type-1, x+card_w*0.5f, y+2.0f,
                               card_h-4.0f, ZS_WALK, 0, 0.0f, 1, 1.0f, 0, 1, 0);
            zombie_sprite_set_entity(NULL, -1, 0);
        } else if(world->conveyor_active) {
            /* v115：整张「卡框 + 卡面」，和选卡界面同一套 PacketNormal，
             * 不再是纯色底上贴一张立绘。雨卡也走同一个绘制函数。 */
            draw_plant_packet_card(sd->plant_type,x,y,card_w,card_h);
        } else {
            /* v275：卡槽底图统一走 draw_battle_card_slot_bg()，与僵尸卡同一份。 */
            draw_battle_card_slot_bg(x,y,card_w,card_h,
                affordable?RGBA8(58,74,46,255):RGBA8(38,40,34,255));
            {
                const TowerDefensePlantRow *cd = pdef(sd->plant_type);
                float size=card_w<70.0f?34.0f:(card_h<50.0f?card_h-4.0f:46.0f);
                float art_x=card_w<70.0f?x+(card_w-size)*0.5f:x+4.0f;
                float art_y=card_w<70.0f?y+card_h-2.0f-size:y+1.0f;
                /* v289：模仿者卡面改用 HSL 去饱和绘制（保明度/色相、只降纯度），
                 * 与图鉴/选卡界面「灰色植物卡」同一套 sprite_desaturate 算法；
                 * 不再用半透明灰矩形罩整张卡（那会像「阳光不足」压暗，分不清）。
                 * 缺图时退回 plant_card 原作空卡框兜底，别留白。 */
                if (sd->imitater) {
                    if(!draw_original_plant_card_gray(cd->saveName,art_x,art_y,size))
                        plant_card_draw_type(sd->plant_type,art_x,art_y,size,size);
                } else {
                    if(!draw_original_plant_card(cd->saveName,art_x,art_y,size))
                        plant_card_draw_type(sd->plant_type,art_x,art_y,size,size);
                }
            }
        }
        /* v114 阳光不足 / 冷却中：整张卡压灰，两种卡都一样。
         * 覆盖在卡面之上（模仿卡灰之上再叠一层，效果更暗更明确）。 */
        if (!affordable)
            vita2d_draw_rectangle(x,y,card_w,card_h,RGBA8(70,74,70,170));

        if(show_sun) {
            sprintf(buf, "%d", sd->cost);
            float cost_x, cost_y;
            if(card_w>=70.0f) {
                cost_x=x+62.0f; cost_y=y+(card_h<40.0f?card_h-20.0f:22.0f);
            } else {
                cost_x=x+(card_w-text_width(buf,15.0f/7.0f))*0.5f; cost_y=y+card_h-17.0f;
            }
            if (sd->insp_cut > 0) {
                /* v305：绿色黑描边价格 + 小号 (-15)，直观表示「本关降价」。 */
                const unsigned int green=RGBA8(120,255,120,255);
                char cut[16]; sprintf(cut,"(-%d)",sd->insp_cut);
                draw_card_cost_ex(cost_x,cost_y,buf,green,15.0f/7.0f);
                draw_card_cost_ex(cost_x,cost_y+13.0f,cut,green,11.0f/7.0f);
            } else draw_card_cost(cost_x,cost_y,buf);
        }

        /* 冷却遮罩 */
        if (sd->cd > 0) {
            float ratio=sd->cd_max>0.0f?sd->cd/sd->cd_max:1.0f;
            if(ratio>1.0f)ratio=1.0f;
            vita2d_draw_rectangle(x,y,card_w,card_h*ratio,RGBA8(0, 0, 0, 150));
        }
        /* 23:6x：只有手里真拿着这张卡才高亮。selected 只是「上次停在哪」，
         * 种下后焦点已交出，这里就不该再亮着（原作 ClearCursor 后无选中框）。 */
        if (world->card_focus && !world->selected_packet && i - 1 == world->selected) {
            vita2d_draw_rectangle(x,y,3,card_h,RGBA8(255,230,60,255));
            vita2d_draw_rectangle(x+card_w-3,y,3,card_h,RGBA8(255,230,60,255));
            vita2d_draw_rectangle(x,y,card_w,3,RGBA8(255, 230, 60, 255));
            vita2d_draw_rectangle(x,y+card_h-3,card_w,3,RGBA8(255, 230, 60, 255));
        }
        /* v305 换卡演出：旧卡（灵感菇）同时向左飞出，与新卡从左飞入交错，
         * 形成「一张卡被顶掉、另一张补上」的滑动替换。 */
        if (world->insp_swap_t > 0.0f && i == world->insp_swap_slot &&
            world->insp_swap_type > 0) {
            float t = 1.0f - world->insp_swap_t / INSP_SWAP_SEC;
            float ox = battle_card_x(world,i) - t * (card_w + 8.0f);
            float oy = battle_card_y(world,i);
            draw_battle_card_slot_bg(ox,oy,card_w,card_h,RGBA8(58,74,46,255));
            draw_plant_packet_card(world->insp_swap_type,ox,oy,card_w,card_h);
        }
    }
    /* vita2d 没有 unset：把裁剪矩形复位成整屏（960x540，右下角取 open 边界 959/539）。 */
    if (belt_reveal) vita2d_set_clip_rectangle(0, 0, 959, 539);   /* 取消帷幕裁剪，后续 UI / 草坪实体不被裁 */
}

static void draw_ui(const Game *world, const TowerDefenseLevelConfig *level) {
    int show_sun = battle_ui_shows_sun(world);
    char buf[32];
    if(show_sun) {
        Sprite *sunsp = spr(S_SUN);
        float frame_x=world->conveyor_active?4.0f:112.0f;
        vita2d_texture *sun_bar=battle_sun_bar_texture();
        if(sun_bar)vita2d_draw_texture_scale(sun_bar,frame_x,0,
            174.0f/(float)vita2d_texture_get_width(sun_bar),46.0f/(float)vita2d_texture_get_height(sun_bar));
        /* v114 阳光图标放大 70%（原 47.97 → 81.55），仍以卡槽中心为锚点，
         * 与拾取阳光的飞行目标 battle_sun_icon_cx/cy 严格一致。
         * v196：IZM 里这个账户装的是「脑子」，原作掉落物是 BrainSun
         * （DropItemRegistry.cs:110 注册 "SunBrain"），阳光图标换成
         * 原作 SunBrain 动画首帧，位置/尺寸与阳光图标完全一致。 */
        float icon_h = 47.97f * 1.7f;
        if (world->izm_mode) {
            izm_draw_icon(izm_art(IZM_TEX_SUNBRAIN),
                          sun_icon_cx(world->conveyor_active), SUN_BAR_ICON_CY, icon_h);
        } else if (sunsp && sunsp->tex) {
            draw_sprite_center(sunsp, sun_icon_cx(world->conveyor_active), SUN_BAR_ICON_CY - icon_h * 0.5f, icon_h, 0);
        }
        sprintf(buf, "%d", (int)world->sun);
        draw_impact_number(frame_x+111.0f,10.0f,25,RGBA8(0,0,0,255),buf,1);
    }

    if (!world->conveyor_active) draw_seed_cards(world, show_sun);

    /* 铲子按钮（v33）：点一下拿起铲子，再点植物挖掉。
     * 激活时橙色高亮，与光标/提示条同色系。
     * v197：IZM 玩家扮演僵尸方、没有铲子（battle_actions_dig 已拦截），
     * 按钮连画都不画，免得点了没反应。 */
    /* v226：铲子改成 1-4 通关奖励（原作第 4 关才给），没拿到之前按钮连画都不画，
     * 免得玩家在 1-1~1-3 点一个点不出东西的图标。 */
    if (!world->izm_mode && world->shovel_owned) {
        int on = world->shovel;
        vita2d_texture *shovel = battle_render_assets_get(BART_SHOVEL);
        if(shovel)vita2d_draw_texture_scale(shovel,SHOVEL_BTN_X,SHOVEL_BTN_Y,
            (float)SHOVEL_BTN_W/vita2d_texture_get_width(shovel),
            (float)SHOVEL_BTN_H/vita2d_texture_get_height(shovel));
        if(on)vita2d_draw_rectangle(SHOVEL_BTN_X,SHOVEL_BTN_Y,SHOVEL_BTN_W,2,RGBA8(255,150,40,255));
    }

    /* v118：持久金币改由全局钱袋 HUD（rendering/coin_hud.c）在收入时显示，
     * 这里不再常驻一行裸文本，避免与钱袋里的 $千分位数字打架。 */

    /* v196：我是僵尸没有波次。右上角第一行用原作 Brain.png 逐行排脑子
     * （吃掉的行留空位），不再画自造的文字进度条；第二行沿用「僵尸 N」。
     * 余额在左上角阳光栏显示，那里在 IZM 下已换成原作 BrainSun 图标。 */
    if (world->izm_mode) {
        vita2d_texture *brain = izm_art(IZM_TEX_BRAIN);
        int total = world->izm_brain_total;
        if (total > MAX_ROWS) total = MAX_ROWS;
        if (brain && total > 0) {
            float ih = 22.0f;
            float s = ih / (float)vita2d_texture_get_height(brain);
            float iw = (float)vita2d_texture_get_width(brain) * s;
            for (int r = 0; r < total; ++r) {
                float x = 950.0f - (float)(total - r) * (iw + 3.0f);
                if (world->izm_brain_mask & (1u << r))
                    vita2d_draw_texture_scale(brain, x, 3.0f, s, s);
            }
        }
    } else {
        /* 原版 FlagMeter 两帧、旗杆/旗/僵尸头三帧；横向进度右往左。 */
        vita2d_texture *parts = battle_render_assets_get(BART_FLAG_METER_PARTS);
        vita2d_texture *label = battle_render_assets_get(BART_FLAG_METER_LEVEL);
        const TowerDefenseLevelWaveManagerConfig *wm=level_wave_manager(level);
        int total=wm?wm->waveCount:0, current=world->wave_idx;
        float progress=total>0?(float)current/(float)total:0.0f;
        /* Planned boss encounters use health from the outset. Also recognize
         * bosses spawned dynamically, independent of chapter or map names. */
        static const TowerDefenseLevelConfig *meter_level;
        static const Game *meter_world;
        static float meter_time;
        static int planned_boss,boss_seen;
        if(meter_level!=level || meter_world!=world || world->t<meter_time || world->t==0){
            meter_level=level;meter_world=world;boss_seen=0;
            planned_boss=app_level_has_boss(level);
        }
        meter_time=world->t;
        float boss_hp=0,boss_max=0;
        for(int i=0;i<ZOMBIE_COUNT;i++){
            const Zombie *z=&world->zombies[i];
            if(!z->used || z->hypno || z->type<0 || z->type>=TD_ZOMBIE_DEF_COUNT ||
               !boss_meter_is_boss(TD_ZOMBIE_DEFS[z->type].name))continue;
            boss_seen=1;
            if(z->max_hp>0){
                boss_max+=z->max_hp;
                if(!z->dying && z->hp>0)boss_hp+=z->hp>z->max_hp?z->max_hp:z->hp;
            }
        }
        int boss_meter=planned_boss || boss_seen;
        if(boss_meter)progress=boss_max>0?boss_meter_health(boss_hp,boss_max):
            (boss_seen || world->state==ST_WIN ? 0.0f:1.0f);
        if(progress<0)progress=0;if(progress>1)progress=1;
        /* v257（用户 2026-11-13）：波次旗标进度条（FlagMeter）从右上角移到右下角。
         * 几何：158x27 原图 × sc 0.9 = 142.2 宽；mx=808 让右边缘落在 950
         * （与右上角「僵尸 N」同一右对齐线），my=510 让条带底边落在 534、
         * 距屏幕底 544 留 10px，小旗最高点约 506，整块 y ∈ [506,534]。
         * 横向避开了底部钱袋横幅（x 524~682，见 coin_hud.h 的 COIN_HUD_LEFT）。
         * 只动原点，旗标帧号 / 升落动画 / level progress 标签的算法全部保持原样。 */
        float mx=808.0f,my=510.0f,sc=0.9f;
        battle_render_progress_track(mx,my,sc,progress);
        if(!boss_meter && parts && total>0){
            if(flag_level!=level || flag_manager!=wm || flag_total!=total || flag_step!=(int)wm->flagWaveInterval){
                flag_level=level;flag_manager=wm;flag_total=total;flag_step=(int)wm->flagWaveInterval;
                flag_bits=0;
                for(int i=0;i<total && i<64;i++)
                    if(battle_wave_is_huge(wm,i))flag_bits|=UINT64_C(1)<<i;
            }
            for(int wave=1;wave<=total;wave++){
                if(wave<=64 ? !(flag_bits & (UINT64_C(1)<<(wave-1))) : !battle_wave_is_huge(wm,wave-1))continue;
                float x=mx+(148.0f-135.0f*(float)wave/(float)total)*sc;
                vita2d_draw_texture_part_scale(parts,x,my-4*sc,25,0,25,25,sc,sc);
                vita2d_draw_texture_part_scale(parts,x,my-(current>=wave?17.0f:3.0f)*sc,50,0,25,25,sc,sc);
            }
            vita2d_draw_texture_part_scale(parts,mx+(138.0f-135.0f*progress)*sc,my-3*sc,0,0,25,25,sc,sc);
        }
        if(boss_meter){
            char health[64];
            if(!boss_seen && world->state!=ST_WIN)snprintf(health,sizeof(health),"僵王血量 · 待登场");
            else snprintf(health,sizeof(health),"僵王血量 %d%%",(int)ceilf(progress*100.0f));
            draw_text_right(950,486,1.7f,RGBA8(255,215,155,255),health);
        } else if(label)vita2d_draw_texture_scale(label,mx+38*sc,my+14*sc,sc,sc);
    }
}

/* 场地背景 / 草坪层：背景图与「是否叠 sod」的判定已统一收口到地图模块
 * battle_map（见 battle_map.c / battle_map.h）。渲染层只调用
 * battle_map_background_sprite() / battle_map_uses_sod()，不在此 parse 关卡名。 */

/* Background texture transitions and draw moved to battle_render_background.c. */

static void draw_sod(const Game *world, const TowerDefenseLevelConfig *level, int is_empty) {
    /* 草坪：只有裸地前院（FrontlawnEmpty）需要叠加草皮带。
     *
     * 原作三种草坪形态（TowerDefenseMapFrontlawnEmpty.tscn 的三个 Sprite2D）：
     *   1 行：FrontlawnSod1Row  pos=(240.5, 265.5) region=(0,0,770,126)
     *         -> 盖第 3 行
     *   3 行：FrontlawnSod3Row  pos=(235, 150)     region=(0,0,771,354)
     *         -> 盖第 2~4 行
     *   5 行：FrontlawnSod5Row  pos=(230.25, 50.25)
     *         region=(230, 50.5, 777.5, 535)  【贴图是 Frontlawn.jpg】
     *         -> 盖第 1~5 行
     *
     * ⚠️ 5 行不能用 sod1+sod3+sod1 拼：两张图上下各带透明渐隐边，
     *    硬拼会在 y=117~145 与 y=470~480 留下两道透明缝
     *    （旧 sod5.png 771x606 就是这么拼的，草地下会漏出泥地）。
     *    正确做法是从完整草地背景裁 region，见 tools 里生成脚本。
     *
     * 行数由关卡的 lineMask 决定：1 行=0x04，3 行=0x0E，5 行=0x1F
     * （170 关实测分布：0x1F 167 关 / 0x0E 2 关 / 0x04 1 关）。 */
    if (is_empty) {
        /* 连续行区间（原作的三种形态都是连续的） */
        int first = -1, last = -1;
        for (int r = 0; r < ROWS; r++) {
            if (line_ok(level, r)) {
                if (first < 0) first = r;
                last = r;
            }
        }

        Sprite *sod = NULL;
        float sod_x = 0.0f, sod_y = 0.0f, sod_w = 0.0f, sod_h = 0.0f;
        if (first >= 0) {
            if (first == 2 && last == 2) {
                /* 1 行：只留第 3 行 */
                sod = spr(S_SOD);
                sod_x = 240.5f; sod_y = 265.5f; sod_w = 770.0f; sod_h = 126.0f;
            } else if (first == 1 && last == 3) {
                /* 3 行：第 2~4 行 */
                sod = spr(S_SOD3);
                sod_x = 235.0f; sod_y = 150.0f; sod_w = 771.0f; sod_h = 354.0f;
            } else if (first == 0 && last == 4) {
                /* 5 行：全开。贴图是从 Frontlawn.jpg 裁的
                 * region(230, 50.5, 777.5, 535)，尺寸按裁切结果给，
                 * 不能再用「126+354+126」那种拼接尺寸。 */
                sod = spr(S_SOD5);
                sod_x = 230.0f; sod_y = 50.0f;
                sod_w = 778.0f; sod_h = 535.0f;
            } else {
                /* 非标准组合（少见）：逐行铺 1 行图 */
                sod = spr(S_SOD);
            }
        }

        if (sod && sod->tex) {
            if (sod_w > 0.0f) {
                /* 原作：整幅按 1:1 世界像素绘制，位置即 tscn 里的 pos */
                vita2d_draw_texture_part_scale(sod->tex,
                        W2SX(sod_x), W2SY(sod_y),
                        0.0f, 0.0f, sod_w, sod_h,
                        WORLD_SCALE, WORLD_SCALE);
            } else {
                /* 兜底：非标准行组合时逐行铺 */
                for (int r = first; r <= last; r++) {
                    float sx = W2SX(GRID_X - 20.0f);
                    float sw = W2SX(GRID_X + (float)COLS * CELL_W + 20.0f) - sx;
                    float sy = W2SY(GRID_Y + (float)r * CELL_H - 14.0f);
                    float sh = S(CELL_H + 28.0f);
                    vita2d_draw_texture_part_scale(sod->tex, sx, sy,
                            0.0f, 0.0f, (float)sod->w, (float)sod->h,
                            sw / (float)sod->w, sh / (float)sod->h);
                }
            }
        }
    }


}

/* v278：三张推车贴图的构图不一样，绘制高度不能统一写 S(58)。
 *
 * mower.png 78x64，主体铺满整张图，按 S(58)=52.6 屏幕像素高画出来宽 64.1 —— 这是基准。
 *
 * roof_cleaner.png 320x240（银色旋转刷盘，横向）：主体填满整图，
 *   要横向占位同样是 64 就得矮一点，整图高 = 64 * 240/320 = 48px，
 *   反算成 S() 口径是 47.96 / 0.90667 ≈ 52.9。
 *
 * pool_cleaner.png 300x418（蓝车 + 顶部白色吸管，竖高）：吸管占掉整图高的 52.6%，
 *   车体（蓝箱 + 四轮）只占下面 198/418 = 47.4%、宽 242/300 = 80.7%。
 *   要车体仍是 64 x 52.6，整图就得 111px 高、79.7 宽，反算 S() 口径 ≈ 122.4。
 *
 * 这两个数都是「让车体和割草机同宽」反推出来的，换素材必须重算。
 * 车型对应关系别搞反：商店图标 icon_roofcleaner 是银色刷盘、icon_poolcleaner 是蓝车。 */
#define ROOF_CLEANER_H 52.9f
#define POOL_CLEANER_H 122.4f

/* v280：泳池 / 屋顶推车整体缩到原来的一半多一点。
 * 维护者口径：「乘 0.45 左右，也就是原图是缩小后的 2.1 倍左右」。
 *   · 0.45  → 原图 / 缩小后 = 1/0.45 = 2.22 倍
 *   · 0.476 → 正好 2.10 倍（想严格按 2.1 就改这一行）
 * 这两张原作高清立绘按上面「车体与割草机同宽」的基准画出来偏大，
 * 缩完比陆地割草机小一半（池车车体 28.9 宽、割草机 64.1），
 * 是维护者要的观感：清洁车只是行尾的备用道具，不该喧宾夺主。
 *
 * 只乘高度 h：draw_sprite_center 内部按 h/图高 等比，宽度自动跟随；
 * 底边仍贴 cell_bottom（屋顶还叠 roof_dy_x 的坡高），所以缩的是车体本身、
 * 不会离地也不会顶穿格子。陆地割草机 S_MOWER 不受影响。 */
#define CLEANER_ART_SCALE 0.45f

/* v280 追加（维护者两轮：「屋顶推车可以大33%」→「再大10%」）：屋顶车单独放大。
 * 它和池车不一样 —— 320x240 那张整图就是银色刷盘本身、没有多余透明留白，
 * 按 0.45 收完只有 21.6px 高，比池车车体（23.7 高）还小一圈，看着过小。
 * 倍率按口语逐次叠乘，别合并成一个神秘数字：
 *   1.33（第一轮 +33%）× 1.10（第二轮再 +10%）= 1.463
 *   → ROOF_CLEANER_SCALE = 0.45 × 1.463 = 0.6584，
 *     整图 31.6 高 × 42.1 宽（割草机 64.1 宽的 1/1.52，池车车体的 1.46 倍）。
 * 想再微调就往这条链上继续乘，别动 CLEANER_ART_SCALE（池车吃的是它）。 */
#define ROOF_CLEANER_SCALE (CLEANER_ART_SCALE * 1.33f * 1.10f)

static void draw_mower_row(const Game *world, int r) {
    if (!world->mower_alive[r] && !world->mower_running[r]) return;
    /* 三种推车各是独立模块：陆地 S_MOWER / 泳池 S_POOL_CLEANER / 屋顶 S_ROOF_CLEANER */
    int spr_id = S_MOWER;
    float h  = S(58.0f);
    float gy = cell_bottom(r) - h;
    if (world->mower_type[r] == MOWER_POOL) {
        spr_id = S_POOL_CLEANER;
        h  = S(POOL_CLEANER_H * CLEANER_ART_SCALE);
        gy = cell_bottom(r) - h;
    } else if (world->mower_type[r] == MOWER_ROOF) {
        /* v277：屋顶有斜坡（左低右高、col>=5 平坦），推车底边要跟着当前 x 处的
         * 地面走，不能像前院那样写死 cell_bottom。roof_dy_x 内部按列线性插值，
         * 非屋顶恒 0 —— 另两种推车的绘制结果与改动前逐像素一致。
         * v278：屋顶车是银色刷盘，整图基本就是车体，高度只比割草机矮几像素；
         * 底边仍严格贴在 row 地面上（roof_dy_x 给的斜坡高度）。
         * v280：缩放走 ROOF_CLEANER_SCALE（= 0.45 * 1.33 * 1.10），比池车大一档。 */
        spr_id = S_ROOF_CLEANER;
        h  = S(ROOF_CLEANER_H * ROOF_CLEANER_SCALE);
        gy = cell_bottom(r) + S(roof_dy_x(world, world->mower_x[r])) - h;
    }
    draw_sprite_center(spr(spr_id), world->mower_x[r], gy, h, 0);
}

/* v196 我是僵尸：地面层画「原作分界线条纹 + 每行原作脑子」。
 * 逆向依据：
 *   TowerDefenseBattleFeatureBrain.BrainInit()/CreateBrain(line) —— 按 lineUse
 *     在 GetMapCellPlantPos(new Vector2I(0,line)) 每行放一个脑子；
 *     v276：它会**被啃**（battle_izm.c 的 izm_eat_brain，2.8s，啃时闪白），
 *     啃完才 DestroySet 移除，所以这里只画 izm_brain_mask 里还亮着的行。
 *   TowerDefenseMap.UseStripe(row) —— 把 12x252 的 Stripe.png 竖在
 *     GetMapCellPos(new Vector2I(row+1,1)).X - 10，即第 row+1 列左缘。
 * 两张图都由 tools/export_izm_art.py 从 pck 解码；不再用矩形堆椭圆、
 * 不再画虚线、不再写自造提示文字。 */
static void draw_field_stripe(const Game *world, int column) {
    int rows = world->rows;
    if (rows > MAX_ROWS) rows = MAX_ROWS;
    if (rows <= 0 || column <= 0 || column >= world->cols) return;

    vita2d_texture *stripe = izm_art(IZM_TEX_STRIPE);
    if (stripe) {
        float line_x = W2SX(GRID_X + (float)column * CELL_W) - S(10.0f);
        float y0 = cell_bottom(0) - S(CELL_H);
        float y1 = cell_bottom(rows - 1);
        float tw = (float)vita2d_texture_get_width(stripe);
        float th = (float)vita2d_texture_get_height(stripe);
        if (tw > 0.0f && th > 0.0f && y1 > y0)
            vita2d_draw_texture_scale(stripe, line_x, y0,
                                      S((float)IZM_ART_STRIPE_W) / tw,
                                      (y1 - y0) / th);
    }
}

static void draw_izm_field(const Game *world) {
    if (!world->izm_mode) return;
    int rows = world->rows;
    if (rows > MAX_ROWS) rows = MAX_ROWS;
    if (rows <= 0) return;
    draw_field_stripe(world, world->izm_stripe);

    vita2d_texture *brain = izm_art(IZM_TEX_BRAIN);
    if (brain) {
        /* v276：中心 x 改由 izm_brain_cx() 统一给（与「僵尸够不够得着」同源），
         * 并且每行在受击时叠一层白 —— 原作 AnimateChewEffect() 每次咬合把
         * mTransparentCounter 顶到 25，UpdateBrain 逐 tick 衰减，
         * DrawIZombieBrain 用叠加模式再画一遍 IMAGE_BRAIN（alpha = 计 * 3）。 */
        float cx = izm_brain_cx();
        float h = S((float)IZM_ART_BRAIN_H);
        for (int r = 0; r < rows; ++r) {
            if (!(world->izm_brain_mask & (1u << r))) continue;
            float cy = cell_cy(r) + S(60.0f);
            izm_draw_icon(brain, cx, cy, h);
            float f = world->izm_brain_flash[r];
            if (f > 0.0f) {
                float k = f / IZM_BRAIN_FLASH_SEC;
                if (k > 1.0f) k = 1.0f;
                int a = (int)(k * 110.0f);   /* 原作最高 25*3=75，这里略加强一点才看得见 */
                if (a > 0) izm_draw_icon_tint(brain, cx, cy, h, RGBA8(255, 255, 255, a));
            }
        }
    }
}

/* v215：逐株「整体下移」修正（**屏幕像素**，正 = 下移）。
 * 维护者 2026-11-11：「把向日葵女王和她的影子都向下调整 14 像素。」
 * 只改底边锚点 fy，不动 canvas_h / pad / 底座抬高 / 成长与睡眠缩放 ——
 * 那些是「把烘焙画布对回格子」的补偿链，混进来会连带改尺寸。
 * 影子那侧同步改了 battle_shadow.h 的 plant_shadow_extra_dy
 * （QueenSunFlower -10 -> +4），两边各下移 14，相对关系不变。
 * v297：章鱼忧郁菇（PlantSquidGloomShroom）同样下移 10 屏幕像素，
 * 影子侧 battle_shadow.h 同步 +10，保持相对脚的位置不变。 */
static float plant_visual_extra_dy(const char *save_name) {
    if (!save_name) return 0.0f;
    struct { const char *key; float dy; } TABLE[] = {
        { "QueenSunFlower", 14.0f },   /* 向日葵女王 */
        { "PlantSquidGloomShroom", 10.0f }, /* v297：章鱼忧郁菇下移 10 屏幕像素 */
        { "PlantMedicPot", 10.0f },   /* v349b：治愈花盆下移 10 屏幕像素（原贴图偏上、看着浮空） */
        { "PlantIceTallnut", 4.0f },  /* v371：高冰果下移 4 屏幕像素（影子同步） */
    };
    for (unsigned i = 0; i < sizeof(TABLE)/sizeof(TABLE[0]); ++i)
        if (strstr(save_name, TABLE[i].key)) return TABLE[i].dy;
    return 0.0f;
}

/* v140：战场植物与种植预览**共用**的绘制锚点。
 * 以前预览自己复制了一份简化版（只取 canvas_h / pad / dx），漏了
 * pb_floating_offset、grid_plant_cx(c,span)、未上膛土豆雷 0.72、成长 /
 * 睡眠 / 唤醒缩放、格上已有莲叶或花盆时的底座抬高、split 壳下移 6 ——
 * 松手那一帧会明显跳一下。抽成单一函数后两边不可能再漂移。 */
/* The board and free-standing battle sprites use the same art scale/offset. */
static float plant_base_visual_x(const char *name, const PlantVisualSize *vs, int span) {
    float dx = vs ? vs->dx : 0.0f;
#if PLANT_ROOT_ANCHOR_ENABLE
    const PlantAnchor *anchor = plant_anchor_of(name);
    if (anchor && span == 1) dx += anchor->anchor_dx;
#endif
    return S(dx);
}

static void draw_field_plant_shadow(Sprite *shadow, const char *name, float x, float ground);

int battle_render_field_plant(const char *name, float x, float ground_y,
                              float time, int attacking, float attack_time) {
    const PlantVisualSize *vs = plant_visual_size(name);
    float height = S(vs ? vs->world_h : 70.0f);
    draw_field_plant_shadow(spr(S_CHAR_SHADOW), name, x, ground_y);
    x += plant_base_visual_x(name, vs, 1);
    float ground = ground_y + S(vs ? vs->pad : 0.0f) - S(5.0f);
    if (plant_sprite_draw(name, x, ground, height, time, attacking, attack_time)) return 1;
    int type = pb_type_of_name(name);
    if (type <= 0) return 0;
    const TowerDefensePlantRow *pd = pdef(type);
    if (pd->aw <= 0 || pd->ah <= 0 || !spr(S_PLANTS_ATLAS)->tex) return 0;
    draw_plant_at_tint_stretch(pd->ax, pd->ay, pd->aw, pd->ah,
                               x, ground, height, 1.0f, 0xFFFFFFFFu);
    return 1;
}

static void plant_visual_pose(const Game *world, const Plant *p, int r, int c,
                              int split_pass, float *out_px, float *out_fy,
                              float *out_ph, float *out_vh) {
    const TowerDefensePlantRow *pd=pdef(p->type);
    const PlantVisualSize *vs=plant_visual_size(pd->saveName);
    float vh=vs ? vs->world_h : 70.0f;
    float fy=cell_bottom(r)-S(pb_floating_offset(p->type))
             +S(roof_dy_col(world,c)+terrain_dy_cell(r,c))+S(vs ? vs->pad : 0.0f);
    int span=pb_plant_col_span(p->type);
    /* v282：高台格用独立网格，水平也要跟着走（平地 terrain_dx_cell = 0）。 */
    float px=grid_plant_cx(c,span)+plant_base_visual_x(pd->saveName,vs,span)+S(terrain_dx_cell(r,c));
    float ph=S(vs ? vs->canvas_h : 70.0f);
    /* ---- 保龄球自转（v124）----
     * 保龄球已经不在 plants 里（游离球），这里不再有保龄球分支：
     * 滚动中的球由 draw_bowling_plants() 单独一趟绘制。
     * 这一小段只保留 p->squash_phase 的跃起演出。 */
    if (p->squash_phase == 3) {
        /* v308 蹦极窝瓜：空投下落。z = 600 世界单位高处，按 (1 - k^2) 收敛
         * 到地面（越落越快）；落地瞬间玩法层切 phase 4，这里不再位移。 */
        float k = p->squash_elapsed / BUNGI_SQUASH_FALL_SEC;
        if (k < 0.0f) k = 0.0f;
        if (k > 1.0f) k = 1.0f;
        fy -= S(600.0f) * (1.0f - k * k);
    } else if (p->squash_phase == 4) {
        /* v308 蹦极窝瓜：砸完被绳子拉回天上，按 k^2 上抬，升满即离场。
         * 与玩法侧 bungi_squash_update() 的 BUNGI_SQUASH_RISE_SEC 同源。 */
        float k = p->squash_elapsed / BUNGI_SQUASH_RISE_SEC;
        if (k < 0.0f) k = 0.0f;
        if (k > 1.0f) k = 1.0f;
        fy -= S(600.0f) * (k * k);
    } else if (p->squash_phase) {
        float t=p->squash_elapsed, progress=0.0f, lift=0.0f;
        if(p->squash_phase==2) progress=1.0f;
        else if(t>1.05f) {
            progress=(t-1.05f)/0.4f; if(progress>1.0f) progress=1.0f;
            lift=progress;
            if(t>1.57f) { lift=1.0f-(t-1.57f)/0.1f; if(lift<0.0f)lift=0.0f; }
        }
        /* 目标已是屏幕坐标。只移动校正后格心到目标的差，保留自身美术锚点；
         * 跨台沿时落在目标所在坡面，而非沿用起跳格的台面高度。 */
        px+=(p->squash_target_x-terrain_cell_cx(r,c))*progress;
        if (progress > 0.0f && terrain_is_dave_highland())
            fy+=S(terrain_dy_x(r,p->squash_target_x)-terrain_dy_cell(r,c))*progress;
        fy-=S(120.0f)*lift;
    }
    /* V162D：补烘了 Ready（埋在土里那 1 帧）的土豆雷改用原版状态页，
     * 不再把整株缩到 0.72 冒充「还没长出来」—— 缩放会把土堆、底边
     * 和接触判定框一起带偏。没有补烘页的地雷保持旧口径，不会崩。
     * PLANT_STATE_ENABLE=0 时 plant_state_duration() 恒为 0，这个条件恒真，
     * 于是自动回到 V162C 的 0.72 近似，不用再设第二处开关。 */
    if (pb_is_potato_mine(p->type) && !p->armed &&
        plant_state_duration(pd->saveName, PLANT_STATE_MINE_READY) <= 0.0f) {
        ph*=0.72f; vh*=0.72f;
    }
    /* v99 成长体型（GrowUpComponent.ApplyGrowthScale）：
     * 原作成长到点后把 transformPoint.Scale 用 1s 补间到 growUpSize
     * （Default 1.25 / PlantSunShroomO 用的 Large 1.5）。
     * v137：烘焙帧按长大后尺寸，运行时已归一化 —— 小时候 1/growUpSize、
     * 长大后 1.0（见 battle_plants.h），这里只负责乘系数。底边 fy 不动、
     * 只放大高度，视觉上就是「从地里往上长高」，与节点缩放锚点一致。
     * 不成长的植物 gs 恒为 1.0，不产生额外开销。
     * 注意必须放在土豆雷 0.72 之后：两者是相乘关系（未上膛的成长土豆雷
     * 既该小一号、也该吃到成长倍率）。 */
    float gs = battle_plant_grow_scale(p);
    if (gs != 1.0f) { ph *= gs; vh *= gs; }
    /* v128 睡姿 / 唤醒补间。原作睡眠时切 sleepAnimeClip（闭眼低头），
     * 移植版没烘焙 sleep 帧，用轻微纵向压缩近似；唤醒瞬间按
     * SleepComponent.PlayWakeTween 的三段系数回弹，底边始终不动。 */
    if (p->asleep) { ph *= 0.94f; vh *= 0.94f; }
    float ws = battle_plant_wake_scale(p);
    if (ws != 1.0f) { ph *= ws; vh *= ws; }
    /* v104 底座挂载抬高：种在莲叶/花盆等底座上的植物整体上移一个挂载高度。
     * 对齐原作 SlotComponent：抬高量属于「底座的配置」，由 occupant 的
     * groundHeight 承载，渲染层统一消费；这里只在算底边锚点时读取一次，
     * 不在各个 draw 分支里各写一份偏移。
     * 底座自身（LILYPAD/POT 槽）不抬；漂浮类(AIR) 的 floating_offset 是
     * 「悬空高度」，与底座挂载高度是两份独立偏移，种在底座上时要叠加。
     * 主位(GROUND)/水生(WATER)/南瓜壳(SURROUND)/漂浮(AIR) 都跟着底座抬。
     *
     * v228：判定抽到 battle_mount_lift.h::plant_mount_lift_at()，与
     * battle_plants.c 的所有出膛点共用。以前只有立绘读这一项，子弹
     * 仍从 cell_shot_y 起算，站在花盆上就会「从脚下开火」。 */
    fy -= S(plant_mount_lift_at(world, r, c, p->slot));
    if (p->slot != TD_SLOT_POT && r >= 0 && r < GRID_MAX_ROWS && c >= 0 && c < GRID_MAX_COLS) {
        const Plant *pot = &world->plants[r][c][TD_SLOT_POT];
        if (pot->used && pb_is_water_pot(pot->type)) fy += 10.0f;
    }
    if (split_pass>=0) {
        /* Lower both halves together so the shell sits around the root. */
        fy += S(6.0f);
    }
    /* v215：逐株整体下移（屏幕像素），排在所有补偿之后、缩放之前，
     * 这样本体与影子的位移是同一个数。 */
    fy += plant_visual_extra_dy(pd->saveName);
    *out_px=px; *out_fy=fy; *out_ph=ph; *out_vh=vh;
}

/* ---- v143 铲子悬停高亮 ------------------------------------------------
 * 原作 ShovelManager.cs:361 ProcessShovelPick()：光标所在格取出会被铲掉的
 * 那株角色，SetToolHighlight(plant, ToolHighlightStrength=0.5f)；
 * ShaderEffectComponent.cs:517 ApplyBrightness() 把它变成
 *   SetRenderColorMultiplier(new Color(1+0.5, 1+0.5, 1+0.5, 1))
 * —— 乘在植物自己的精灵像素上，不是往格子里盖一块半透明矩形。
 *
 * vita2d 的 tint 是 0..1 乘法，没法把像素直接乘到 1.5 倍。这里用等价的
 * 「同一张精灵再画一遍、加法混合 0.5 倍」：dst = 精灵 + 0.5×精灵 = 1.5×，
 * 且只在精灵自身有颜色的像素上生效 —— 烘焙分页 PNG 的透明像素 RGB 全 0
 * （已核对 plants_anim），所以格子空白处不会亮。不新增任何矩形遮罩。 */
#define SHOVEL_HI_LEVEL 128.0f  /* 0.5x 加光 = 原作 1.5x */
#define SHOVEL_HI_TINT RGBA8(128, 128, 128, 255)

/* 三种「同一张精灵再画一遍 + 加法混合」的高光共用一张灰阶表：
 *   铲子悬停   常亮 128/255 = 0.50x（ShovelManager.cs:361 / Glove.cs:280）
 *   手动开炮   呼吸 26..104/255（见下方 cannon_glow_level）
 *   受击闪亮   0..HIT_FLASH_PEAK*255 ≈ 0..107（battle_hit_flash.h）
 * 同一株每帧只加一层，取**较亮**的那个而不是把三层叠起来 —— 否则被铲子
 * 指到又正好挨打的植物会亮到 2x 以上，反而看不清轮廓。
 * 灰阶值只走 RGB，alpha 恒 255，和 v143 注释里的混合口径一致。 */
static unsigned int gray_add_tint(float level) {
    if (level <= 0.0f) return 0;
    unsigned int v = (unsigned int)(level + 0.5f);
    if (v > 255u) v = 255u;
    return RGBA8(v, v, v, 255);
}

/* 受击闪亮：原版 Zombie.cpp:6032 的 aGrayness=counter*10、杂交版
 * HurtComponent.cs:229 White(0.5,0,0.2) 都做成线性淡出，这里同曲线。 */
static float hit_flash_level(float t) {
    return hit_flash_strength(t) * 255.0f;
}

/* ---- v162 手动开炮「待发射」呼吸高光 --------------------------------
 * 口径（用户 2026-11-09）：手动开炮类植物装填完成、随时能点地开炮时，
 * 复用上面铲子高亮那套「同一张精灵再画一遍 + 加法混合」的做法，做一个
 * 轻微、忽明忽暗的提示 —— 不是硬开关式的闪，是渐亮→渐暗的曲线。
 *
 * 亮度相位由 Plant::cannon_glow_t 提供（battle_plants.c 的
 * comp_cannon_update 只在「装填满 + 未冻结」时累加），所以：
 *   · 刚装填完成那一帧相位为 0（这一帧不加光），随后 0.35s smoothstep
 *     淡入到曲线的 0.10x 起点；起点本身又在 1-cos 的零点上，所以是淡入
 *     而不是「啪一下亮起来」；
 *   · 开炮后 act_timer 归零 -> 相位清零 -> 高光熄灭，等下一轮装填。
 * 亮度上限刻意低于铲子高亮（0.41x vs 0.5x）：这是常驻提示，不该抢戏。 */
#define CANNON_GLOW_PERIOD 1.6f   /* 一次完整呼吸的秒数（原作无此参数，取舒适值） */
#define CANNON_GLOW_FADE   0.35f  /* 就绪后 0.35s smoothstep 淡入，抹平「从无到下限」的台阶 */
/* 加光灰阶 = 加法混合的倍率（和 SHOVEL_HI_TINT 的 128 同一套口径：
 * 26/255≈0.10x ~ 104/255≈0.41x）。alpha 恒为 255，倍率只走 RGB —— 这样
 * 无论 vita2d 的加法混合按 ONE/ONE 还是 SRC_ALPHA/ONE 解释都成立。 */
#define CANNON_GLOW_MIN   26.0f   /* 0.10x：最暗时也不熄灭，始终看得出「有提示」 */
#define CANNON_GLOW_MAX  104.0f   /* 0.41x：最亮时明显，但仍弱于铲子高亮 */

/* 返回加光灰阶 0..255（不是 tint），好和受击闪亮 / 铲子高光比大小。
 * 数值与 v162 完全一致，只是把最后的 RGBA8 打包推迟到 gray_add_tint()。 */
/* 前向声明：draw_plant_additive 在定义前就要调它（它定义在文件更下方）。 */
static int draw_plant_layer(const TowerDefensePlantRow *pd, const Plant *p,
                            float px, float fy, float ph, int split_pass,
                            int fleft, unsigned int tint,
                            int state, float state_time);

/* ---- v167 产阳光前导辉光（用户 2026-11-09）----------------------------
 * 口径：阳光植物（produceInterval>0）在真正吐阳光前的 SUN_GLOW_LEAD 秒内，
 * 复用「铲子高光」那套「同一张精灵再画一遍 + 加法混合」的做法，但做成
 * 「更黄更亮 + 光从植物左上角照下来 + 外边缘辉光」的预产提示：
 *   · 本体加光：暖黄、峰值高于铲子高光（185 vs 128）；
 *   · 外边缘光晕：精灵放大 1.22x、暖黄加法混合，画在植物本体下面，让
 *     silhouette 外缘渗出一圈黄光（不是盖一块矩形）；
 *   · 左上打光：暖黄精灵副本向左上偏移几像素，贴着本体再盖一层，使左上
 *     边缘比右下更亮，像「光从植物左上角照下来」。
 * 相位由 Plant::sun_glow_t 提供（battle_plants.c::plant_update_sun 在出阳光前
 * 的 SUN_GLOW_LEAD 秒从 0 爬到 1，出阳光那一帧恰好满），所以是「先亮、再出」。 */
#define SUN_GLOW_BODY  185.0f   /* 本体加光峰值（0.73x，> 铲子 0.5x） */
#define SUN_GLOW_HALO  130.0f   /* 外边缘光晕峰值（柔，不抢戏） */
#define SUN_GLOW_DIR   110.0f   /* 左上打光偏移副本峰值 */
#define SUN_GLOW_DX     3.0f    /* 左上打光水平偏移（像素，左为负） */
#define SUN_GLOW_DY     3.0f    /* 左上打光垂直偏移（像素，上为负） */

/* 暖黄加光：和 gray_add_tint 同一套加法混合口径，但偏金黄
 * （R 满、G 八成、B 三成），用于产阳光前导辉光。 */
static unsigned int warm_add_tint(float level) {
    if (level <= 0.0f) return 0;
    unsigned int v = (unsigned int)(level + 0.5f);
    if (v > 255u) v = 255u;
    return RGBA8(v, (unsigned int)(v * 0.82f), (unsigned int)(v * 0.30f), 255);
}

/* ---- v219 深寒 / 减速的整帧乘色与蓝色辉光（用户 2026-11-11）-----------
 * 推导见 battle_ice.h 的 COLD_MULT_* 注释：「蓝色正片叠底 + 透明度 a」等价于
 * R/G 各乘 (1-a)、B 通道保持 1.0 的逐通道乘色，vita2d 的 tint 正好能做，
 * 不需要 fragment shader。mix <= 0 返回不染色的 0xFFFFFFFF，可以直接喂给
 * tint_mul()，与解谜关的 puzzle 乘色叠加时不必再判空。 */
static unsigned int cold_mult_tint(float mix) {
    if (mix <= 0.0f) return 0xFFFFFFFFu;
    if (mix > 1.0f) mix = 1.0f;
    unsigned int k = (unsigned int)(255.0f * (1.0f - mix) + 0.5f);
    return RGBA8(k, k, 255, 255);
}

/* 冰蓝加光：和 warm_add_tint 同一套加法混合口径（alpha 恒 255、倍率只走
 * RGB），但压在蓝端（R 二成 / G 四成 / B 满），用于强减速的外缘辉光。 */
static unsigned int cold_add_tint(float level) {
    if (level <= 0.0f) return 0;
    unsigned int v = (unsigned int)(level + 0.5f);
    if (v > 255u) v = 255u;
    return RGBA8((unsigned int)((float)v * 0.20f),
                 (unsigned int)((float)v * 0.42f), v, 255);
}

/* 植物当前的减速档位（0 = 没被冻）。强减速与弱减速互斥：
 * battle_plants.c::plant_update_timers 只在 cold_t 归零后才开始递减
 * cold_weak_t，所以两段同时 >0 时以强为准。 */
static float plant_cold_mix(const Plant *p) {
    if (!p) return 0.0f;
    float combat = p->cold_t > 0.0f ? COLD_MULT_STRONG :
        p->cold_weak_t > 0.0f ? COLD_MULT_WEAK : 0.0f;
    float frost = p->night_frost_t == NIGHT_FROST_FROZEN ? 0.65f :
        p->night_frost_t > 0.0f ? 0.65f * (1.0f - p->night_frost_t / NIGHT_FROST_SEC) : 0.0f;
    return fmaxf(fmaxf(combat, frost), 0.65f * p->local_frost_t / COLD_AURA_SEC);
}

/* 产阳光前导辉光相位（0..1，已 smoothstep 缓动）。
 * v190：抽出纯数值版本，僵尸侧（Zombie::sun_glow_t）复用同一条曲线。 */
static float sun_glow_phase_value(float u) {
    if (u <= 0.0f) return 0.0f;
    if (u > 1.0f) u = 1.0f;
    return u * u * (3.0f - 2.0f * u);
}
static float sun_glow_phase(const Plant *p) {
    return sun_glow_phase_value(p ? p->sun_glow_t : 0.0f);
}

/* 通用「加法混合再画一遍精灵」：以植物中心为锚做缩放/位移后，按 tint 加法
 * 叠一层。scale=1、ox=oy=0 即与铲子高光同一张孪生；放大/偏移即外缘光晕/打光。 */
static void draw_plant_additive(const TowerDefensePlantRow *pd, const Plant *p,
                                float px, float fy, float ph, int split_pass,
                                int fleft, int state, float state_time,
                                unsigned int tint, float scale, float ox, float oy) {
    if (!tint) return;
    float h  = ph * scale;
    float by = fy + (ph - h) * 0.5f + oy;   /* 以植物中心为锚放大/位移 */
    float bx = px + ox;
    vita2d_set_blend_mode_add(1);
    if (!draw_plant_layer(pd, p, bx, by, h, split_pass, fleft, tint, state, state_time)
        && split_pass < 0)
        draw_plant_at_tint_stretch(pd->ax, pd->ay, pd->aw, pd->ah, bx, by, h, 1.0f, tint);
    vita2d_set_blend_mode_add(0);
}

static float cannon_glow_level(const Plant *p) {
    float t = p ? p->cannon_glow_t : 0.0f;
    if (t <= 0.0f) return 0.0f;             /* 0 = 这一帧不加光 */
    /* 起手淡入：就绪那一帧相位是 0、曲线也在最低点，直接给 0.10x 会是一小格
     * 台阶；乘上 0.35s 的 smoothstep 淡入后，第一眼是从 0 慢慢爬上来的，
     * 且淡入结束处斜率为 0，不会在 FADE 那一刻留下一个折角。 */
    float u = t < CANNON_GLOW_FADE ? t / CANNON_GLOW_FADE : 1.0f;
    float fade = u * u * (3.0f - 2.0f * u);
    float ph = t / CANNON_GLOW_PERIOD;
    ph -= floorf(ph);
    /* 1-cos 曲线：t=0 亮度最低、半周期最亮、整周期回到最低，两端斜率为 0，
     * 所以视觉上是「慢慢亮起来 -> 慢慢暗下去」，没有硬切换。 */
    float k = 0.5f - 0.5f * cosf(ph * 6.28318531f);
    float a = (CANNON_GLOW_MIN + (CANNON_GLOW_MAX - CANNON_GLOW_MIN) * k) * fade;
    if (a < 0.0f) a = 0.0f;
    if (a > 255.0f) a = 255.0f;
    return a;
}

static const Plant *shovel_highlight_plant(const Game *w) {
	if (!w || !w->shovel || w->state != ST_PLAY) return NULL;
	int r = -1, c = -1;
	if (w->pointer_valid) {
		/* 鼠标 / 手指当前指向的格子；指针在草坪外（顶栏、卡槽）时不高亮任何植物。 */
		if (!grid_cell_at_screen(w, w->pointer_x, w->pointer_y, &r, &c)) return NULL;
	} else {
		/* PSV 没有悬空指针：纯手柄或手指刚抬起时停在手柄光标格，
		 * 这就是 Vita 上「铲子选中了哪一株」的常驻提示。 */
		r = w->cursor_row; c = w->cursor_col;
		if (r < 0 || r >= w->rows || c < 0 || c >= COLS) return NULL;
	}
	/* 与 battle_actions_dig() 共用同一份查询：高亮的植物和真正铲掉的
	 * 植物永远一致（含两格植物的右半格）。 */
	return battle_actions_shovel_plant_at(w, r, c);
}

/* V162D：把玩法状态翻译成「待机替代页」。原版 anime 里大炮/土豆雷各有
 * 三段剪辑，移植版只烘了 Idle；这里按计时器选回 Rest / Charge / Ready / Rise。
 * 判据与玩法同源（battle_cannon_ready / arm_timer），不另造一份状态。 */
static void plant_render_state(const Game *world, const Plant *p, int r, int c,
                               int slot, int *out_state, float *out_time) {
    *out_state = PLANT_STATE_IDLE;
    *out_time = 0.0f;
#if !PLANT_STATE_ENABLE
    /* 总开关关闭：恒 IDLE。plant_visual_pose() 里 plant_state_duration()<=0
     * 的判据会同时恢复未上膛土豆雷的 0.72 缩放近似，不需要第二处开关。 */
    (void)world; (void)p; (void)r; (void)c; (void)slot;
    return;
#else
    const char *name = pdef(p->type)->saveName;
    if (p->imitater_target > 0) {
        const float morph_start = IMITATER_TRANSFORM_SEC - IMITATER_MORPH_SEC;
        if (p->imitater_timer >= morph_start &&
            plant_state_duration(name, PLANT_STATE_IMITATER_MORPH) > 0.0f) {
            *out_state = PLANT_STATE_IMITATER_MORPH;
            *out_time = p->imitater_timer - morph_start;
        }
        return;
    }
    /* v256 胆小菇：scared_state != 0 期间基底换成 ScaredIdle 循环页
     * （PLANT_STATE_SCAREDY_HIDE）。两段一次性过渡 Scared / Grow 走
     * p->visual_action（PLANT_VISUAL_SCARED / _SCARED_RISE），绘制时动作
     * 优先级高于状态页，所以这里同时负责「过渡中」与「已经趴好」两种画面：
     *   · down 阶段：动作页盖住状态页
     *   · 趴好之后：动作归零，露出状态页循环
     *   · 起身阶段：Grow 动作页盖住状态页，播完 state 归零回 Idle
     * state_time 传 scared_t（进入当前阶段的累计秒数），循环页按它算帧号，
     * 因此趴下与起身之间不会跳相。没烘出该页时 duration 为 0，直接跳过，
     * 退回原来的 Idle 表现（不会画成灰块）。 */
    if (p->scared_state != 0 &&
        plant_state_duration(name, PLANT_STATE_SCAREDY_HIDE) > 0.0f) {
        *out_state = PLANT_STATE_SCAREDY_HIDE;
        *out_time = p->scared_t;
        return;
    }
    /* v193c：三叶大嘴花咀嚼期（原作 ChomperComponent 的 chomper.chew 状态：
     * Chew 循环播，然后才进 Swallow）。state_time 传「已嚼秒数」，
     * 循环状态页按它算帧号，切回 Idle 时不会跳相。
     * v215：咀嚼时长改成 14 秒后这里的基数仍是 30，只是让循环相位差几帧 ——
     * Chew 页是 loop（plant_state_catalog.h 末位 1），不进「播完」分支，
     * 所以不影响表现；要精确对齐相位得把时长导出给渲染层，暂不做。 */
    if (p->chew_timer > 0.0f &&
        plant_state_duration(name, PLANT_STATE_CHOMPER_CHEW) > 0.0f) {
        *out_state = PLANT_STATE_CHOMPER_CHEW;
        *out_time = 30.0f - p->chew_timer;   /* = chewTime(30) - 剩余 */
        return;
    }
    /* v284：坚果受伤分阶（原作 DamagePoint Damage1/Damage2）。
     * 维护者 2026-11-14：「坚果受伤会变模样，提示你这个坚果少血了」。
     * 原作不是换动画，而是把身体那个 media 换成裂纹图；烘焙期已经按
     * 同一条 Idle 时间线换好图（plant_damage_catalog.h），这里只负责按
     * hp/max_hp 选页。放在一次性动作（FIRE/ATTACK）判定之前：坚果没有
     * 开火动作，受伤页就是它的待机基底；同时必须在 imitater 之后，
     * 变身等待期仍播模仿茄子。
     * state_time 传 visual_time，让受伤页跟着待机时钟一起呼吸，
     * 而不是冻在首帧。 */
    /* v301：血量比例改走 battle_plant_visual_hp_ratio() —— 坚果护卫的
     * 「血量」是外面那圈 4000 点盾牌（guard_hp），只有盾碎了才轮到本体，
     * 直接用 p->hp / p->max_hp 会让它从种下到爆盾一直是满血页。 */
    if (p->max_hp > 0.0f) {
        int dmg = plant_damage_state(name, battle_plant_visual_hp_ratio(p));
        if (dmg > 0) {
            *out_state = dmg;
            *out_time = p->visual_time;
            return;
        }
    }
    if (pb_is_cannon(p->type)) {
        /* 装填满 + 未冻结 = Idle（炮膛里有炮弹），与「点下去真能开炮」
         * 的判定完全一致；冻结中的炮也按空膛显示，不假装已装填。 */
        if (slot >= 0 && battle_cannon_ready(world, r, c, slot)) return;
        float charge = plant_state_duration(name, PLANT_STATE_CANNON_CHARGE);
        if (charge <= 0.0f) return;      /* 没补页的炮保持 v161 画面 */
        float left = pb_cannon_reload(p->type) - p->act_timer;
        if (left <= charge) {
            *out_state = PLANT_STATE_CANNON_CHARGE;
            *out_time = charge - left;  /* 0 -> Charge 首帧，到点正好播完 */
        } else {
            *out_state = PLANT_STATE_CANNON_REST;
        }
        return;
    }
    if (pb_is_potato_mine(p->type) && !p->armed) {
        float rise = plant_state_duration(name, PLANT_STATE_MINE_RISE);
        if (rise <= 0.0f) return;
        if (p->arm_timer <= rise) {
            /* 上膛倒计时的最后一段播 Rise，归零那一帧正好切到成熟 Idle，
             * 与 PotatoComponent 的 Ready -> Rise -> Idle 顺序一致。 */
            *out_state = PLANT_STATE_MINE_RISE;
            *out_time = rise - p->arm_timer;
        } else {
            *out_state = PLANT_STATE_MINE_READY;
        }
    }
#endif
}

/* 画一层植物精灵。split_pass >= 0 = 南瓜壳的后/前半（0 后 1 前），
 * < 0 = 整株。返回值只有一种含义：0 = 这株没有烘焙页，调用方退回图集；
 * 分体页缺失仍返回 1 —— 南瓜壳没有图集区域，回退只会画出空白。 */
static int draw_plant_layer(const TowerDefensePlantRow *pd, const Plant *p,
                            float px, float fy, float ph, int split_pass,
                            int fleft, unsigned int tint,
                            int state, float state_time) {
    plant_sprite_bind_instance(p);
    if (split_pass >= 0) {
        (void)plant_sprite_draw_split_facing(pd->saveName,px,fy,ph,p->visual_time,
            p->visual_action.kind,p->visual_action.elapsed,p->imitater_gray,
            split_pass,fleft,tint);
        plant_sprite_bind_instance(NULL);return 1;
    }
    int action = p->visual_action.kind;
    float action_time = p->visual_action.elapsed;
    if (!action && !state && battle_cactus_is_raised(&g, p)) {
        const PlantActionProfile *up = plant_visual_profile(pd->saveName, PLANT_VISUAL_FIRE_UP);
        if (up && up->fps > 0.0f) { action = PLANT_VISUAL_FIRE_UP; action_time = (float)(up->frames - 1) / up->fps; }
    }
    int drawn=plant_sprite_draw_ex_facing_state(pd->saveName,px,fy,ph,p->visual_time,
        action,action_time,p->imitater_gray,fleft,tint,state,state_time);
    plant_sprite_bind_instance(NULL);return drawn;
}

/* ---- v324：缠绕灯草攻击时的「藤蔓叠层」 -------------------------------
 * 用户 2026-11-22：「缠绕灯草攻击时，自己本体会消失，很奇怪」。
 * 根因在素材本身：plants_anim/PlanternTanglekelp/Grab.png 的 5 帧只烘出
 * 藤蔓（140x88 画布、和 Idle 同尺寸），没有灯座本体 —— 原作里这根藤是
 * 叠在本体 Sprite 之上的**另一层**，Grab 页不是「整株外观」。移植版没有
 * 分层精灵，动作页是整帧替换，于是攻击的这 0.4 秒里整株只剩几根藤，
 * 看起来就是自己消失了。
 * 这里在动作页之前补画一遍待机本体：同一 pose、同一锚点、同一 tint，
 * 叠完就是原作那张「灯座 + 伸出去的藤」。只对这一株生效，别的植物仍旧
 * 单遍整帧替换，开销与画面都不变。
 * 取舍：加光层（铲子高光 / 受击闪亮）仍按动作页走，这 0.4 秒里高光落在
 * 藤上而不是本体 —— 两遍都加光会让整株亮两次、亮度翻倍，更不像原作。 */
static void draw_plant_idle_body(const TowerDefensePlantRow *pd, const Plant *p,
                                 float px, float fy, float ph, int fleft,
                                 unsigned int tint) {
    plant_sprite_bind_instance(p);
    (void)plant_sprite_draw_ex_facing_state(pd->saveName, px, fy, ph, p->visual_time,
                                           0, 0.0f, p->imitater_gray, fleft, tint,
                                           PLANT_STATE_IDLE, 0.0f);
    plant_sprite_bind_instance(NULL);
}

/* ---- v313：压扁残影的画面快照 ------------------------------------------
 * 维护者 2026-11-15：「不能是立绘，应该改成当前帧动画。直接被压扁就行，
 * 也不要加颜色遮罩」。
 *
 * 以前 draw_squashes() 拿 pdef(type)->ax/ay/aw/ah 画图集立绘（1440x1728 的
 * 静态卡片图），再乘一层 (150,130,110) 暗土色 —— 压扁的饼和这株植物死前
 * 的样子完全是两张画。现在改成：死亡那一刻把「正在播的那一帧」整份参数
 * 抓下来，之后由 plant_sprite_draw_squashed() 用同一帧重画并纵向压扁。
 *
 * 抓的是这份参数而不是直接存贴图：分页 PNG 是异步解码的（png_sprite_page_ex
 * 没就绪时返回 NULL），存指针会在下一帧变成野指针；存参数则每次绘制都走
 * 同一条查页路径，与正常植物绘制逐像素一致。
 *
 * ⚠️ 调用时机：必须赶在 plant_destroy() 之前。used 归零后槽位被清空，
 *    这里读到的全是 0，画出来就是空气。
 * 判定 slot 时扫一遍本格：place→叫魂的调用点大多只握着 Plant*，没有槽号。 */
void battle_squash_capture(const Game *world, const Plant *p, PlantSquashSnap *out) {
    if (!world || !p || !out) return;
    memset(out, 0, sizeof(*out));
    /* 格位以「数组下标」为权威来源，不信任 p->row/col：旧落位路径里有
     * 不写这两个字段的（见 battle_plant_life.c::plant_cell_locate 的注释），
     * 读字段会落到 (0,0) —— 饼画到左上角去。这里一次性扫全表找地址，
     * 只在「被碾/被砸」这一瞬间执行，开销可以忽略。 */
    int r = -1, c = -1, slot = -1;
    for (int rr = 0; rr < world->rows && slot < 0; ++rr)
        for (int cc = 0; cc < COLS && slot < 0; ++cc)
            for (int sl = 0; sl < TD_SLOT_COUNT; ++sl)
                if (&world->plants[rr][cc][sl] == p) { r = rr; c = cc; slot = sl; break; }
    if (slot < 0) { r = p->row; c = p->col; }   /* 不在数组里（极限情况）：信字段 */
    if (r < 0 || r >= world->rows || c < 0 || c >= COLS) return;
    float px, fy, ph, vh;
    plant_visual_pose(world, p, r, c, -1, &px, &fy, &ph, &vh);
    /* 与 draw_plant_visual() 同一个 -5 屏幕像素：多画一层就错位 5px，
     * 饼会浮在土面上方。 */
    fy -= S(5.0f);
    int state = PLANT_STATE_IDLE;
    float state_time = 0.0f;
    plant_render_state(world, p, r, c, slot, &state, &state_time);
    int action = p->visual_action.kind;
    float action_time = p->visual_action.elapsed;
    /* 仙人掌族打高台时 Idle 直接换成抬臂末帧 —— 与 draw_plant_layer()
     * 同一判据，否则被碾的仙人掌会瞬间把炮口放下来。 */
    if (!action && !state && battle_cactus_is_raised(world, p)) {
        const PlantActionProfile *up =
            plant_visual_profile(pdef(p->type)->saveName, PLANT_VISUAL_FIRE_UP);
        if (up && up->fps > 0.0f) {
            action = PLANT_VISUAL_FIRE_UP;
            action_time = (float)(up->frames - 1) / up->fps;
        }
    }
    out->x = px; out->fy = fy; out->h = ph;
    out->time = p->visual_time;
    out->state = state; out->state_time = state_time;
    out->action = action; out->action_time = action_time;
    out->gray = p->imitater_gray; out->facing = p->facing_left;
}

void battle_squash_submit(Game *w, int type, int row, const PlantSquashSnap *snap) {
    if (!w || !snap || snap->h <= 0.0f) return;
    for (int i = 0; i < SQUASH_POOL_MAX; ++i) {
        SquashVisual *s = &w->squashes[i];
        if (s->h > 0.0f) continue;
        s->x = snap->x; s->h = snap->h; s->age = 0.0f; s->row = row;
        s->is_plant = 1; s->type = type; s->charmed = 0;
        s->snap = *snap;
        return;
    }
}

void battle_squash_push_plant(Game *w, const Plant *p) {
    if (!w || !p) return;
    PlantSquashSnap snap;
    battle_squash_capture(w, p, &snap);
    battle_squash_submit(w, p->type, p->row, &snap);
}

/* v303 全息激光坚果的整行光束。
 *
 * 原作 WallnutQX 的 Shooting 剪辑里，激光是两条横跨 4609px 的图层（整行光柱），
 * 烘成逐帧 PNG 既进不了 PSVita 纹理池（单帧就 4609x403），也没必要 ——
 * 它的形状与亮度在整段演出里几乎不变。所以：
 *   · 逐帧动画只烘身体（发射器开合 / 眼睛），见 plant_wide_canvas.h；
 *   · 光柱由这里程序化补：三层叠加（外晕 / 中层 / 白核）+ 枪口亮点。
 * 触发只看 Plant.holo_beam_t（近战真正结算那一帧置 0.32 秒），不依赖动画帧号。 */
static void draw_laser_beam(float x0, float y, float len, float alpha) {
    /* v306：改成「从 x0 朝右画 len」。v303 收到的是光柱**右端**、起点
     * 固定写 0，于是整条光柱落在植物左侧（身后），而伤害是往右结算的，
     * 玩家看到「激光往身后射、前面的僵尸却在掉血」。 */
    if (alpha <= 0.0f || len <= 0.0f) return;
    if (alpha > 1.0f) alpha = 1.0f;
    unsigned int a_out = (unsigned int)(70.0f * alpha);
    unsigned int a_mid = (unsigned int)(140.0f * alpha);
    unsigned int a_core = (unsigned int)(235.0f * alpha);
    vita2d_set_blend_mode_add(1);
    vita2d_draw_rectangle(x0, y - 9.0f, len, 18.0f, RGBA8(60, 200, 255, a_out));
    vita2d_draw_rectangle(x0, y - 4.0f, len, 8.0f, RGBA8(140, 235, 255, a_mid));
    vita2d_draw_rectangle(x0, y - 1.5f, len, 3.0f, RGBA8(255, 255, 255, a_core));
    vita2d_set_blend_mode_add(0);
}

static void draw_water_line(float cx, float water_y, float anim_t);

static void draw_rising_flame(float x, float base, float height, float phase) {
    Sprite *flame = spr(S_FIRE_SPLAT);
    if (!flame || !flame->tex || flame->frames <= 0) return;
    int frame = (int)(fmodf(phase, 1.0f) * (flame->frames - 1));
    draw_sprite_frame(flame, frame, x + height * 0.02f,
                      base - height * 0.35f, height);
}

static void draw_plant_visual(const Game *world, const Plant *p, int r, int c,
                              int split_pass, int slot, const Plant *highlight) {
    const TowerDefensePlantRow *pd=pdef(p->type);
    /* v197：IZM 关里所有植物都吃解谜 shader 的 puzzleColor 乘法（见文件头），
     * 不是普通植物那样原色渲染。非 IZM 关保持 0xFFFFFFFF，逐像素不变。 */
    unsigned int puzzle = world->izm_mode ? (unsigned int)IZM_PUZZLE_TINT
                                          : 0xFFFFFFFFu;
    /* v219：深寒 / 冷冻的整帧乘色（弱 20% / 强 30% 蓝色正片叠底，见
     * battle_ice.h 的 COLD_MULT_*）。它和解谜关的 puzzle 都是「作用在最终
     * COLOR 上的乘法」，所以直接相乘，精灵仍然只画一遍、不额外开一层。 */
    float cold_mix = plant_cold_mix(p);
    unsigned int body_tint = cold_mix > 0.0f
                           ? tint_mul(puzzle, cold_mult_tint(cold_mix))
                           : puzzle;
    float px, fy, ph, vh;
    /* v382 禁忌咖啡豆 BuffTabooBean：整帧乘深灰 TABOO_BEAN_COLOR
     * (0.359,0.359,0.359)，最后 5 秒闪烁（原作 shader 参数 blink）。
     * 闪烁做成可见性开关（约 3Hz）：隐去帧整株不画，露出帧照常带灰。 */
    if (p->taboo_t > 0.0f) {
        if (p->taboo_t <= PLANT_TABOO_BLINK_SEC &&
            fmodf(p->taboo_t * 6.0f, 1.0f) < 0.5f)
            return;
        int tv = (int)(PLANT_TABOO_TINT_R * 255.0f + 0.5f);
        body_tint = tint_mul(body_tint, RGBA8(tv, tv, tv, 255));
    }
    plant_visual_pose(world, p, r, c, split_pass, &px, &fy, &ph, &vh);
    fy -= S(5.0f);
    /* v163：朝向由 Plant 的一位决定，默认 0 = 朝右，与本改动前逐像素相同。 */
    int fleft = p->facing_left;
    int state = PLANT_STATE_IDLE;
    float state_time = 0.0f;
    if (split_pass < 0) plant_render_state(world, p, r, c, slot, &state, &state_time);
    /* v219：强减速再补一圈极弱的蓝色辉光 —— 与产阳光辉光同一套做法：
     * 同一帧、同一 pose、放大 COLD_GLOW_SCALE、加法混合，且画在本体**之前**，
     * 所以只有 silhouette 外缘那一条会露出来。split_pass>=0（南瓜壳前后半）
     * 时由整株那一遍负责，壳层不重复加光。 */
    if (cold_mix >= COLD_MULT_STRONG && split_pass < 0) {
        draw_plant_additive(pd, p, px, fy, ph, -1, fleft, state, state_time,
                            tint_mul(cold_add_tint(COLD_GLOW_LEVEL), puzzle),
                            COLD_GLOW_SCALE, 0.0f, 0.0f);
    }
    if (split_pass < 0 && !world->izm_mode &&
        (p->cold_weak_t > 0.0f || battle_plant_has_cold_aura(pd->saveName)) &&
        cold_mix < COLD_MULT_STRONG)
        draw_plant_additive(pd, p, px, fy, ph, -1, fleft, state, state_time,
                            tint_mul(RGBA8(16, 70, 155, 138), puzzle),
                            1.16f, 0.0f, 0.0f);
    if (split_pass < 0 && p->root_t > 0.0f)
        draw_plant_additive(pd, p, px, fy, ph, -1, fleft, state, state_time,
                            tint_mul(RGBA8(105, 47, 155, 120), puzzle),
                            1.12f, 0.0f, 0.0f);
    /* v167：产阳光前导辉光 —— 外边缘光晕。画在植物本体下面（先画），精灵放大
     * 1.22x、暖黄加法混合，让 silhouette 外缘渗出一圈黄光；以中心为锚，四周均匀。
     * IZM 下不会走到这里（battle_plants.c 不推进 sun_timer），但仍乘 puzzle，
     * 免得万一有残留相位时颜色不一致。 */
    if (split_pass < 0 && !world->izm_mode && battle_is_dave_chapter_six(g_level) &&
        plant_is_fire_element(pd->saveName))
        draw_plant_additive(pd, p, px, fy, ph, -1, fleft, state, state_time,
                            RGBA8(82, 20, 5, 130), 1.12f, 0.0f, 0.0f);
    float sg = sun_glow_phase(p);
    if (sg > 0.0f && split_pass < 0) {
        draw_plant_additive(pd, p, px, fy, ph, -1, fleft, state, state_time,
                            tint_mul(warm_add_tint(SUN_GLOW_HALO * sg), puzzle),
                            1.22f, 0.0f, 0.0f);
    }
    /* v324 缠绕灯草：动作页只有藤蔓，先把待机本体垫在下面（见上一条注释）。 */
    if (split_pass < 0 && p->visual_action.kind &&
        !strcmp(pd->saveName, "PlantPlanternTanglekelp"))
        draw_plant_idle_body(pd, p, px, fy, ph, fleft, body_tint);
    if (!draw_plant_layer(pd, p, px, fy, ph, split_pass, fleft, body_tint,
                          state, state_time) && split_pass < 0) {
        draw_plant_at_tint_stretch(pd->ax,pd->ay,pd->aw,pd->ah,
                                   px,fy,S(vh),1.0f,body_tint);
    }
    if (split_pass < 0 && !strcmp(pd->saveName,"PlantSunPad")) {
        for (int j = 0; j < 3; ++j)
            draw_rising_flame(px + S((j - 1) * 15.0f), fy - S(9.0f),
                              S(j == 1 ? 42.0f : 31.0f), world->t * 1.3f + j * 0.32f);
    }
    if (split_pass < 0 && (p->night_frost_t == NIGHT_FROST_FROZEN ||
                          p->local_frost_t >= COLD_AURA_SEC)) {
        /* 冰壳贴在种植格底部，避免受植物贴图的画布偏移影响。 */
        float root_x = grid_plant_cx(c, grid_span(p)) + S(terrain_dx_cell(r, c));
        float root_y = cell_bottom(r) + S(roof_dy_col(world, c) + terrain_dy_cell(r, c));
        Sprite *ice = spr(S_ICETRAP);
        if (ice && ice->tex) {
            float height = ph * 0.26f;
            draw_sprite_frame(ice, 0, root_x, root_y - height * 0.5f, height);
        }
        if (battle_map_cell_is_water(g_level, r, c))
            draw_water_line(root_x - WATERLINE_DX, root_y, world->t);
    }
    /* v306 全息激光坚果：命中那一帧起 0.32 秒的光柱。
     * 起点 = 植株中心（px 是格心），方向朝右，长度 = WALLNUTQX_REACH_PX，
     * 与 melee_in_range() 的 forward==3 判定同源，光柱末端正好是伤害边界。 */
    if (split_pass < 0 && p->holo_beam_t > 0.0f &&
        !strcmp(pd->saveName, "PlantWallnutQX"))
        draw_laser_beam(px, fy - ph * 0.55f, S(WALLNUTQX_REACH_PX),
                        p->holo_beam_t / 0.32f);
    /* 这一帧给这株加不加光、加多少：铲子高亮 / 大炮呼吸 / 受击闪亮 / 产阳光辉光
     * 四者取最亮的一层（gray_add_tint / warm_add_tint 注释有口径），不互相叠加。
     * 受击那层由 plant_apply_damage() 置位，和上面几层共用同一个 pose、
     * 同一张精灵页，所以「亮起来」不会有任何位置偏移。 */
    float add_level = 0.0f;
    int add_warm = 0;   /* 主导加光是暖黄（产阳光辉光）还是中性灰（铲子/大炮/受击） */
    if (p == highlight) {
        add_level = SHOVEL_HI_LEVEL;            /* 铲子高光：中性灰 */
    } else if (slot >= 0 && world->state == ST_PLAY &&
               battle_cannon_ready(world, r, c, slot)) {
        /* 与开炮判定同源：闪着的炮就是点下去真能开炮的炮。 */
        add_level = cannon_glow_level(p);       /* 大炮呼吸：中性灰 */
    }
    float flash = hit_flash_level(p->hit_flash_t);
    if (flash > add_level) { add_level = flash; add_warm = 0; }
    /* v167：产阳光前导辉光 —— 本体加光比铲子高光更黄更亮（暖黄、峰值更高）。 */
    float sun_body = sg > 0.0f ? (SUN_GLOW_BODY * sg) : 0.0f;
    if (sun_body > add_level) { add_level = sun_body; add_warm = 1; }
    unsigned int add_tint = add_warm ? warm_add_tint(add_level) : gray_add_tint(add_level);
    if (add_tint) {
        /* 只给这一株加光：复用同一个 pose、同一张精灵页、同一个 tint 孪生，
         * 位置 / 缩放 / 当前动画帧逐像素一致，不会「亮得偏移」。
         * v197：加光层同样要乘 puzzle，否则受击的解谜植物会亮回原色。 */
        unsigned int add_puzzle = tint_mul(add_tint, puzzle);
        vita2d_set_blend_mode_add(1);
        if (!draw_plant_layer(pd, p, px, fy, ph, split_pass, fleft, add_puzzle,
                              state, state_time) && split_pass < 0) {
            draw_plant_at_tint_stretch(pd->ax,pd->ay,pd->aw,pd->ah,
                                       px,fy,S(vh),1.0f,add_puzzle);
        }
        vita2d_set_blend_mode_add(0);
    }
    /* v167：产阳光前导辉光 —— 左上打光。把暖黄精灵副本向左上偏移几像素，
     * 贴着本体再盖一层，让左上边缘比右下更亮，像「光从植物左上角照下来」。 */
    if (sg > 0.0f && split_pass < 0) {
        draw_plant_additive(pd, p, px, fy, ph, -1, fleft, state, state_time,
                            tint_mul(warm_add_tint(SUN_GLOW_DIR * sg), puzzle),
                            1.0f, -SUN_GLOW_DX, -SUN_GLOW_DY);
    }
}

/* v162：只画一行的 split 壳层。以前 draw_split_plants() 自己遍历全部行，
 * 却被放在 slot 层次循环内部调用，等于「所有行的普通植物都画完之后，
 * 再把所有行的 split 壳层画一遍」，上一行的前壳会盖住下一行的植物。 */
static void draw_split_plants_row(const Game *world, int foreground,
                                  const Plant *highlight, int row) {
    for (int c=0;c<COLS;++c)
        for (int sl=0;sl<TD_SLOT_COUNT;++sl) {
            const Plant *p=&world->plants[row][c][sl];
            if (p->used && plant_sprite_is_split(pdef(p->type)->saveName))
                draw_plant_visual(world,p,row,c,foreground,sl,highlight);
        }
}

static void draw_placed_ladders(const Game *world, int r) {
    vita2d_texture *ladder=battle_render_assets_get(BART_PLACED_LADDER);
    for(int c=0;c<COLS;c++){
        int placed=0;for(int sl=0;sl<TD_SLOT_COUNT;sl++)if(world->plants[r][c][sl].used&&world->plants[r][c][sl].ladder){placed=1;break;}
        if(!placed)continue;
        if(!ladder)continue;
        float h=S(95.0f),scale=h/vita2d_texture_get_height(ladder);
        float x=terrain_cell_cx(r,c),y=cell_bottom(r)+S(roof_dy_col(world,c)+terrain_dy_cell(r,c));
        vita2d_draw_texture_scale(ladder,x-vita2d_texture_get_width(ladder)*scale*0.5f,y-h,scale,scale);
    }
}

/* 每行内部保留同格植物槽位和分层壳的覆盖顺序。 */
static void draw_plants(const Game *world, const Plant *highlight, int r) {
    for (int layer=0;layer<TD_SLOT_COUNT;++layer) {
        int sl=BAT_PLANT_DRAW_LAYER[layer];
        for (int c=0;c<COLS;++c) {
            const Plant *p=&world->plants[r][c][sl];
            /* v315：盛水陶盆里的莲叶 —— 这一格必须「先盆、后莲叶」。
             * 全局层次表把莲叶钉在最底层（水面里的莲叶确实该压在所有
             * 植物下面），可盆高 73 世界单位、水面约 43，莲叶浮上来
             * 之后仍被后画的盆身整块盖住，看起来像没种进去。
             * 莲叶层先把盆垫上，轮到花盆层再跳过这一格。 */
            int pot_under_pad =
                (sl==TD_SLOT_POT || sl==TD_SLOT_LILYPAD) &&
                pb_pot_under_pad(world->plants[r][c][TD_SLOT_POT].used
                                     ? world->plants[r][c][TD_SLOT_POT].type : 0,
                                 world->plants[r][c][TD_SLOT_LILYPAD].used
                                     ? world->plants[r][c][TD_SLOT_LILYPAD].type : 0);
            if (sl==TD_SLOT_POT && pot_under_pad) continue;   /* 已随莲叶一起画过 */
            if (sl==TD_SLOT_LILYPAD && pot_under_pad)
                draw_plant_visual(world,&world->plants[r][c][TD_SLOT_POT],r,c,-1,TD_SLOT_POT,highlight);
            if (!p->used ||
                plant_sprite_is_split(pdef(p->type)->saveName) ||
                (p->squash_phase && (p->squash_phase==2 || p->squash_elapsed>=0.75f))) continue;
            draw_plant_visual(world,p,r,c,-1,sl,highlight);
        }
        if (sl==TD_SLOT_POT) draw_split_plants_row(world,0,highlight,r);
        if (sl==TD_SLOT_GROUND) draw_split_plants_row(world,1,highlight,r);
    }
}

static void draw_plant_health_row(const Game *world, int r) {
    if (!cheat_show_hp_bars()) return;
    for (int c = 0; c < COLS; c++) {
        for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
            const Plant *p = &world->plants[r][c][sl];
            if (!p->used || p->hp >= p->max_hp) continue;
            float w = 50.0f * (p->hp / p->max_hp);
            /* 血条高度跟着植物原生尺寸走：矮株保持原来的 102，高株
             * （高坚果 120、豌豆炮 129）抬到植株上沿，避免压在身体里。 */
            const PlantVisualSize *bvs = plant_visual_size(pdef(p->type)->saveName);
            /* v99：长大后的植株更高，血条要跟着抬到新的上沿（+8 的间距
             * 本身不参与缩放）。 */
            float up = (bvs ? bvs->world_h : 70.0f) * battle_plant_grow_scale(p) + 8.0f;
            if (up < 102.0f) up = 102.0f;
            float hy = cell_bottom(r) - S(up) + S(roof_dy_col(world, c)+terrain_dy_cell(r,c));
            /* 血条跟着两格植物的中心走，别留在本体格看起来像半截血条 */
            float hx = grid_plant_cx(c, pb_plant_col_span(p->type)) - 25.0f
                       + S(terrain_dx_cell(r, c));
            vita2d_draw_rectangle(hx, hy, 50, 4, RGBA8(30, 30, 30, 180));
            vita2d_draw_rectangle(hx, hy, w, 4, RGBA8(90, 220, 90, 255));
        }
    }
}

/* v124：保龄球变体 -> 同族普通坚果（贴图回退）。
 * 13 株保龄球里只有 PlantWallnutBowling / PlantBowlingEasterEgg 在 pck 里有
 * 独立待机动画，其余 11 株没有 —— 原作里它们本来就是「同一个球换命中特效」，
 * 画面上就是对应坚果在滚。这里按同族普通坚果回退，避免球滚成一团空白。 */
/* v211：保龄球变体在 pck 里没有独立待机页（13 株里只有
 * PlantWallnutBowling / PlantBowlingEasterEgg 有），滚动时借同族普通植物的
 * 立绘。`draw_bowling_plants` / 虚影 / 影子三处共用这一张表，避免三处各写一份。
 *
 * v212：表里多一列体积系数，来源是原版的做法 —— 三种保龄球全部复用
 * REANIM_WALLNUT（Lawn/Plant.cpp:33/89/90），区别只有两点：
 *   · 爆炸坚果：`mColorOverride = Color(255,64,64)`（Plant.cpp:395）→ 红染，
 *     由 bowling_tint() 负责，不占体积；
 *   · 巨型坚果：`aScaleX = aScaleY = 2.0f`（Plant.cpp:3404）→ 2 倍大。
 * 所以巨型坚果也是坚果立绘 ×2，而不是另借窝瓜（窝瓜是绿色西葫芦，
 * 只是「压扁」这个行为相似，外观与原版不符）。
 * out_scale 为 NULL 时忽略。 */
static const char *bowling_idle_fallback(const char *name, float *out_scale) {
    static const struct { const char *bowl, *fallback; float scale; } MAP[] = {
        { "PlantFirenutBowling",              "PlantFirenut",    1.0f },
        { "PlantIcenutBowling",               "PlantIcenut",     1.0f },
        { "PlantVIPNutBowling",               "PlantVIPNut",     1.0f },
        { "PlantMelonnutBowling",             "PlantMelonnut",   1.0f },
        { "PlantMagnetnutBowling",            "PlantMagnetnut",  1.0f },
        { "PlantJalaNutBowling",              "PlantJalaNut",    1.0f },
        { "PlantWallnutHoleBowling",          "PlantWallnutHole", 1.0f },
        { "PlantWallnutSquashBowling",        "PlantWallnut",    2.0f },  /* v212：原版巨型坚果 = 坚果 ×2 */
        { "PlantWallnutZBowling",             "PlantWallnutZ",   1.0f },
        { "PlantBowlingWallnutShooterNormal", "PlantWallnut",    1.0f },
        { "PlantBowlingWallnutShooterBoom",   "PlantWallnut",    1.0f },
    };
    for (unsigned i = 0; i < sizeof(MAP)/sizeof(MAP[0]); ++i) {
        if (!strcmp(name, MAP[i].bowl)) {
            if (out_scale) *out_scale = MAP[i].scale;
            return MAP[i].fallback;
        }
    }
    if (out_scale) *out_scale = 1.0f;
    return NULL;
}

/* v212：保龄球的「独立外观」在原版里不存在 —— 三种球全部复用
 * REANIM_WALLNUT（原版 Lawn/Plant.cpp:33/89/90），爆炸坚果只靠
 * `aBodyReanim->mColorOverride = Color(255,64,64)`（Plant.cpp:395）
 * 染成红色，巨型坚果只靠血量更高（4000 → 12000，Plant.cpp:401）。
 * 所以这里也不需要新贴图：沿用坚果待机页，按 saveName 给爆炸球上红。
 * 0xFFFFFFFF = 原样输出，与 v211 之前逐像素一致。
 * v229：判定本体搬到 rendering/plant_tint.h，卡面（render.c / plant_card.c）
 * 与种植虚影也查同一张表；这里保留函数名，只做一次转发，避免三处各写
 * 一份 `255,64,64` 以后改色时漂移。 */
static unsigned int bowling_tint(const char *save_name) {
    return plant_tint_for(save_name);
}

/* 游离实体使用它的地面锚点，飞行高度不会改变遮挡。 */
static int render_row_at_ground(const Game *world, float x, float y) {
    y -= S(roof_dy_x(world, x));
    for (int r = 0; r + 1 < world->rows; ++r) {
        float a = cell_bottom(r) + S(terrain_dy_x(r, x));
        float b = cell_bottom(r + 1) + S(terrain_dy_x(r + 1, x));
        if (y < (a + b) * 0.5f) return r;
    }
    return world->rows - 1;
}

static void draw_bowling_plants(const Game *world, int row) {
    for (int i = 0; i < BOWLING_POOL_MAX; ++i) {
        const BowlingBall *b = &world->balls[i];
        if (!b->used || render_row_at_ground(world, b->x, b->y) != row) continue;
        const TowerDefensePlantRow *pd = pdef(b->type);
        const PlantVisualSize *vs = plant_visual_size(pd->saveName);
        /* 染色的判定基准是「这颗球是哪种」，不是「借了谁的待机页」。 */
        unsigned int tint = bowling_tint(pd->saveName);
        if (plant_sprite_draw_rotated(pd->saveName, b->x, b->y,
                                      S(vs ? vs->world_h : 70.0f), b->spin, tint))
            continue;
        float fb_scale = 1.0f;
        const char *fb = bowling_idle_fallback(pd->saveName, &fb_scale);
        if (!fb) continue;
        const PlantVisualSize *fvs = plant_visual_size(fb);
        /* v212：巨型坚果按原版 aScale=2.0 放大（见回退表注释）。 */
        plant_sprite_draw_rotated(fb, b->x, b->y,
                                  S((fvs ? fvs->world_h : 70.0f) * fb_scale), b->spin, tint);
    }
}

static void draw_projectile_shadows(const Game *world) {
    /* 抛射弹的地面影子（v30）
     * 原作弹丸的 shadowSprite.Scale = 1 - z/600：影子钉在地面落点上，
     * 弹体越高影子越小，落点提前量一眼可读。这里 z = target_y - y
     * （弹体离地高度，屏幕像素），换算回原作世界单位后同样除以 600。
     * 只画 lob 弹（投手 / 加农炮 / 黄油），直线弹贴着地面飞不用影子。
     * 影子在僵尸之前画，保证被僵尸挡住时也不穿帮。 */
    for (int i = 0; i < BULLET_COUNT; i++) {
        const Bullet *b = &world->bullets[i];
        if (!b->used || !b->lob) continue;
        if (b->cannon_arc) {
            /* v170：手动炮弹专用影子 —— 上升段钉在**炮口行**地面、下坠段钉在
             * **落点**地面；悬停段在屏外不画。影子随离地高度缩小（同原作）。 */
            if (b->cannon_arc_phase == 1) continue;   /* 屏外悬停，无影子 */
            float ground = (b->cannon_arc_phase >= 2) ? b->target_y
                                                      : cell_bottom(b->row);
            float cz = ground - b->y;
            if (cz < 0.0f) cz = 0.0f;
            float csc = 1.0f - cz / S(600.0f);
            if (csc < 0.35f) csc = 0.35f;
            Sprite *csh = spr(S_SHADOW);
            if (!csh || !csh->tex) continue;
            float chgt = S(30.0f) * csc * PROJ_VIS_SCALE;
            draw_sprite_center(csh, b->x, ground - chgt * 0.5f, chgt, 0);
            continue;
        }
        float z = b->target_y - b->y;
        if (z < 0.0f) z = 0.0f;
        float sc = 1.0f - z / S(600.0f);
        if (sc < 0.25f) sc = 0.25f;          /* 弧顶也别彻底消失 */
        Sprite *sh = spr(S_SHADOW);
        if (!sh || !sh->tex) continue;
        float hgt = S(26.0f) * sc * PROJ_VIS_SCALE;
        /* 2026-11-05 修复「忧郁菇投手攻击时多出一颗被压扁的子弹，急速飞到落点」：
         * 旧代码调 draw_proj_at(0, 0, sh->w, sh->h, ...)，但 draw_proj_at 内部
         * 硬编码取 S_PROJ_ATLAS（proj_atlas.png）作纹理，只是把 (0,0,96,48)
         * 当成一块图元切片画出来 —— 那块恰好是绿色豌豆 + 蓝色寒冰豌豆，
         * 被按 96x48 的 2:1 比例压扁，位置 (b->x, b->target_y) 贴着地面
         * 随弹水平飞到落点，看上去就是「除了投掷物之外还有一颗压扁子弹」。
         * 忧郁菇投手最显眼是因为它的 Gloom 云弹与绿色豌豆对比强烈；
         * 实际上所有 lob 弹（西瓜/卷心菜/玉米加农炮）都受影响。
         * 原作 TowerDefensePlantGloompult.Attack() 只生成一个 Groom 落点效果，
         * 不发射第二颗弹，抛射完全由 FireComponent 负责。
         * 影子必须画 shadow.png 自己的纹理（96x48 软边椭圆）。 */
        draw_sprite_center(sh, b->x, b->target_y - hgt * 0.5f, hgt, 0);
    }


}

static float zombie_render_height(const Zombie *z, const TowerDefenseZombieDef *zd) {
    /* 贴图高度按体型分档（引擎只有一套僵尸走路图，
     * 靠大小区分巨人/小鬼/车类，至少不会看起来一模一样）：
     * v58 起数值与 ART2WORLD=1.0 的现实尺寸对齐 —— 普通僵尸
     * 美术站立 166 世界单位，巨人 258，小鬼 93，车类贴地 140。 */
    float bh = 166.0f;
    if (zd->physique >= TD_ZP_HUGE)        bh = 258.0f;
    else if (zd->physique == TD_ZP_VEHICLE) bh = 140.0f;
    else if (zd->physique == TD_ZP_SMALL)   bh = 100.0f;
    float h = S(bh);
    /* 有独立贴图的僵尸用「艺术像素 × 统一系数」算出来的高度：
     * 体型只有 4 档，光按档位会把幽灵僵尸和天使僵尸画成一样高。
     * 没贴图的（folder=NULL）仍走上面对 physique 的兜底值。 */
    float hz = zombie_sprite_world_h(z->type);
    /* Edgar II 不再沿用普通僵王机器人的 858 单位站立高度。 */
    if (!strcmp(zd->name,"ZombieBossEdgarII")) hz=228.96f*0.8f*1.2f;
    if (hz > 0.0f) h = S(hz);
    /* v88：被巨人砸扁的僵尸压成一张饼（原版 Squish），高度只剩 22%。 */
    if (z->squashed) h *= 0.22f;

    return h;
}

/* v170：这一格僵尸**站地**的那条线（不受 air / bungi / 弹飞 / 跳砸影响）。
 * 阴影要钉在这里，而不是僵尸当前被抬高后的 foot —— 原版
 * Zombie::DrawShadow() 用 aDrawPos.mImageOffsetY + mBodyY（地面脚线），
 * 杂交版 ShadowComponent 用 followHeight ? 逻辑脚线 : saveShadowPosition，
 * 两者都是「影子留在原地」。foot 本身 = 这条线 - lift，所以把 lift 拆出来后
 * 两个用途共用同一套行 / 屋顶 / 大蒜换行插值，不会出现影子跟本体错行。 */
static float zombie_ground_line(const Game *w, const Zombie *z, int r) {
    int base_row = (z->garlic.phase == GARLIC_PHASE_CHANGE) ? z->garlic.from_row : r;
    float g = cell_bottom(base_row) + S(roof_dy_x(w, z->x)+terrain_dy_x(base_row,z->x));
    if (z->boss_action==2 && !strcmp(zdef(z)->name,"ZombieBossEdgarII")) {
        int to=(int)z->boss_ty;
        if (to>=0 && to<w->rows) {
            float k=z->boss_t/0.75f;
            if(k<0)k=0; else if(k>1)k=1;
            g+=(cell_bottom(to)-cell_bottom(base_row)+S(terrain_dy_x(to,z->x)-terrain_dy_x(base_row,z->x)))*k;
        }
    }
    if (z->garlic.phase == GARLIC_PHASE_CHANGE) {
        float p = garlic_progress(&z->garlic);
        g += (cell_bottom(z->garlic.move_row) - cell_bottom(z->garlic.from_row) +
              S(terrain_dy_x(z->garlic.move_row,z->x)-terrain_dy_x(z->garlic.from_row,z->x))) * p;
    }
    return g;
}

/* The placed ladder is a traversable plant attachment, not a collision
 * teleport. Contact acquisition already skips every planted body with
 * ladder=1. All grounded walkers need the same visible traversal height,
 * including the ladder placer after releasing its carried armor.
 *
 * Derive height from world X rather than an entity timer: a chilled/frozen
 * zombie stays at the correct altitude, and slot reuse needs no resets.
 * Sample at most five nearby columns; adjacent ladder ramps never stack.
 * Return a SCREEN-space lift, separate from the roof/highland ground line.
 */
static float zombie_placed_ladder_lift(const Game *w, const Zombie *z, int row) {
    if (!w || !z || row < 0 || row >= w->rows ||
        z->dying || z->squashed || z->air || z->in_pool ||
        z->rise_t > 0.0f || z->launch_t > 0.0f || z->blowing ||
        z->imp_fly || z->balloon_pop_t > 0.0f ||
        (z->zbh & TD_ZBF_BUNGEE) ||
        (z->zbh & TD_ZBF_DIGGER && z->dig == 1) ||
        (z->zbh & TD_ZBF_POLE && z->pole_state == 2) ||
        (z->zbh & TD_ZBF_POGO && z->pogo) ||
        zdef(z)->physique >= TD_ZP_VEHICLE) return 0.0f;

    const int moving_right = z->hypno || (z->dig_reversed && z->dig == 2);
    const float direction = moving_right ? -1.0f : 1.0f;
    const float width = S(CELL_W);
    const int column = terrain_zombie_col(row, z->x);
    float highest = 0.0f;
    for (int c = column - 2; c <= column + 2; ++c) {
        if (c < 0 || c >= COLS) continue;
        float distance = (z->x - terrain_cell_cx(row, c)) * direction;
        float fraction = battle_ladder_visual_fraction(distance, width);
        if (fraction <= 0.0f) continue;
        for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
            const Plant *p = &w->plants[row][c][sl];
            if (!p->used || p->floating || !p->ladder) continue;
            /* Tall defensive plants need a higher crest; an outer shell
             * also supports a ladder, but only the planted cell owns it. */
            float crest = S(pb_plant_height(p->type) >= 3 ? 70.0f : 54.0f);
            float lift = crest * fraction;
            if (lift > highest) highest = lift;
        }
    }
    return highest;
}

static float zombie_render_foot(const Game *w, const Zombie *z, int r) {
    /* 空中单位整体抬高：气球僵尸飞在植物这一层之上，
     * 玩家一眼能看出「这个得用打得到空中的植物」。
     * 气球被打爆（z->air = 0）后自然落回地面高度。 */
    /* v323：白天鹅的 Fly 条自带 70px 离地（cell 340 里 Walk 脚底 273、
     * Fly 脚底 203），这类角色不能再叠下面这 54px 通用抬升，否则抬两次。 */
    float lift = (z->air && !zombie_sprite_has_swan_flight(z->type))
                 ? S(54.0f) : 0.0f;
    /* v150：气球僵尸的离地量。两处特判：
     *  · 死亡：Death 条是地面锚的，挂着 54 会让尸体悬在半空；
     *  · 破裂：Pop 条头两帧的身体还在飞行高度，之后才落体。若落地当帧就
     *    把 lift 清零，会先看到「整个人瞬移贴地」再炸气球。所以按 Pop 的
     *    前 0.17s（≈4 帧 @24fps）把 lift 从 54 平滑降到 0。 */
    if (zombie_sprite_has_balloon_flight(z->type)) {
        if (z->dying) lift = 0.0f;
        else if (z->balloon_pop_t > 0.0f) {
            float sec = zombie_sprite_balloon_pop_sec(z->type);
            if (sec <= 0.0f) sec = ZOMBIE_BALLOON_POP_SEC;
            float p = 1.0f - z->balloon_pop_t / sec;
            float fade = sec < 0.17f ? sec : 0.17f;   /* 短 Pop（杰克逊 2 帧）按整段收 */
            float k = p / fade;
            if (k < 0.0f) k = 0.0f;
            if (k > 1.0f) k = 1.0f;
            lift += S(54.0f) * (1.0f - k);
        }
    }
    /* v75 蹦极：bungi_z 是相对地面的高度（世界单位，600 = 屏外上方）。
     * 复用同一个 lift —— 下降时从画面上方落进目标格、抓完原路升回，
     * 不必改 draw_zombie_body 的坐标语义，血条/碎片也自动跟着走。 */
    if (z->zbh & TD_ZBF_BUNGEE) lift += S(z->bungi_z);
    /* v337：蹦极空投的 payload。drop_z 与载体的 bungi_z 同口径，
     * 落地即归零，所以血条/影子/碎片都自动跟着走。 */
    if (z->drop_z > 0.0f) lift += S(z->drop_z);
    /* v191：泳池。pool_sink 是「下沉的世界单位」（原版
     * HEIGHT_IN_TO_POOL 的 -40*mScaleZombie），方向与 lift 相反，
     * 所以这里减 —— 血条、冰壳、断肢都跟着一起沉。 */
    if (battle_zombie_touches_water(z)) {
        if (zombie_is_dolphi_sn(z) && !z->dolphin && !z->dying) {
            /* DolphiSN SwimWalk / SwimEat are already cropped at the
             * surface. Keep pool_sink for gameplay and water clipping. */
        } else if (zombie_is_snorkel(z) && !z->dying) {
            float k = fminf(1.0f, fmaxf(0.0f, z->pool_sink / 40.0f));
            lift -= zombie_sprite_snorkel_water_offset(z->type, zombie_render_height(z, zdef(z))) * k;
        } else {
            lift -= S(z->pool_sink);
        }
    }
    /* Dolphin vaults are part of the aquatic animation, not powered flight. */
    if (!battle_zombie_above_water(z)) lift += S(z->dolphin_hi);
    /* Ladder crossing is a continuous walk-height curve (not the former
     * one-cell placement teleport). Shadows remain on zombie_ground_line. */
    lift += zombie_placed_ladder_lift(w, z, r);
    /* v225：被巨人抛出去的小鬼（世界单位）。落地后 imp_fly_z 归零，
     * 与海豚跃起同一口径 —— 血条、阴影、断肢都跟着一起动。 */
    lift += S(z->imp_fly_z);
    if(z->zbh&TD_ZBF_POGO)lift+=S(zombie_pogo_lift(z));
    /* v125 窝瓜僵尸跳砸：sq_lift 已经是屏幕像素（S() 在逻辑侧换过），
     * 直接叠进脚线即可，血条/阴影/碎片都跟着抬起。 */
    lift += z->sq_lift;
    /* 弹飞小上抛（v36）：原作 Hit() 里 ySpeed=-200 配默认重力 980
     * （YBCreate/CoinCreate 的 _gravity 默认值同源），
     * 跳起峰值 200²/(2*980)≈20.4 世界单位、0.408 秒落地，
     * 之后 1.6 秒贴地滑行。给个 h = 200t - 490t² 的小弧线，
     * 配合 Cubic Out 的横移才是「弹」的感觉。 */
    if (z->launch_t > 0.0f) {
        float tt = 1.0f - z->launch_t / 2.0f;
        float hh = 200.0f * tt - 490.0f * tt * tt;
        if (hh > 0.0f) lift += S(hh);
    }
    /* v82 大蒜换行：逻辑行在 CHANGE 段起点已改成 move_row，但**视觉脚线**
     * 必须从 from_row 平滑插值到 move_row（原作 Tween 的是 logicalGlobalPosition.Y，
     * 不是 gridPos）。ease-in-out 对应 changeLineEase=EASE_IN_OUT / TRANS_LINEAR。
     * 屋顶斜坡仍按当前 x 取，跨行不会把斜坡算丢。
     * v170：行 / 屋顶 / 换行插值统一收进 zombie_ground_line()，
     * 阴影层复用同一结果，这里只减去抬升量。 */
    return zombie_ground_line(w, z, r) - lift;
}

/* ---- v170 角色脚底阴影 -------------------------------------------------
 * 用户 2026-11-09：僵尸有阴影贴图，植物也有（已确认）；两张都是
 * 「指示实际站地位置」的地面层，不该跟着身体飞起来。
 *
 * 整套逻辑集中画在植物 / 僵尸之前的一趟地面层里（draw_character_shadows）：
 *   · 植物：取自己的绘制锚点 (px, fy)，按原版 Plant::DrawShadow() 的逐株
 *     aScale 缩放；莲叶 / 三叶草 / 玉米炮等原版就没有影子的直接跳过。
 *   · 僵尸：脚线用 zombie_ground_line()（地面），当前 foot 与它的差就是
 *     离地量；再套 ShadowComponent 的 1 - z/900 缩小。所以气球僵尸飘在
 *     半空时地面上仍有一圈小影子，蹦极升到 600 世界单位时影子收到 ≈0.33，
 *     一落地又恢复原大小 —— 这正是原作里「影子告诉你在哪一行」的效果。
 * 贴图是 pck 原图的 S_CHAR_SHADOW（86x36，alpha 峰值 128），不染色：
 * 白天/夜晚换 PLANTSHADOW2 那套在本工程里背景已烘焙好明暗，再压一层
 * 反而脏。 */
static void draw_char_shadow(Sprite *sh, float cx, float ground, float scale, float stretch) {
    if (!sh || !sh->tex || scale <= 0.0f) return;
    float hs = S(CHAR_SHADOW_TEX_H) * scale;
    /* v171：中心压在脚线上（原版 TodDrawImageCenterScaledF 的中心锚点），
     * 不是把底边顶上脚线 —— 后者会让整张椭圆浮在小腿后面，看着不合脚。 */
    float cy = char_shadow_center_y(ground, hs);
    float hsrc = (float)(sh->h > 0 ? sh->h : CHAR_SHADOW_TEX_H);
    float wsrc = (float)(sh->w > 0 ? sh->w : CHAR_SHADOW_TEX_W);
    float y_scale = hs / hsrc;
    float x_scale = y_scale * stretch;
    float x = cx - wsrc * y_scale * stretch * 0.5f;
    float y = cy - hs * 0.5f;
    vita2d_draw_texture_scale(sh->tex, x, y, x_scale, y_scale);

}

/* v171：立体投影（剪影）。用本体同一帧、同一 pose 再画一遍，纯黑 + 纵向
 * 压扁；底边锚点由 zombie_sprite 的 foot_y 挤压自然保证（压扁只动 sy，
 * 脚线仍落在 foot 上），所以这里直接传脚线，不做任何额外偏移。
 *
 * 必须 no-commit：这一遍只是「复读」上一/本帧的视觉状态，不能反过来成为
 * 状态表的提交来源（见 zombie_sprite.h 的 zombie_sprite_set_no_commit）。
 * 调用方负责先把 entity/slot/generation 绑好。 */
static void draw_zombie_silhouette(int type, float cx, float foot, float h,
                                   int st, int var, float anim_t,
                                   int armor_alive, float armor_ratio,
                                   int arm_off, int facing_right, int imp_thrown) {
    if (!CHAR_SHADOW_SIL || h <= 0.0f) return;
    float hs = h * CHAR_SHADOW_SIL_SQUASH;
    zombie_sprite_set_tint(CHAR_SHADOW_SIL_TINT);
    zombie_sprite_set_squash(1.0f, CHAR_SHADOW_SIL_SQUASH);
    zombie_sprite_set_visual(0);
    zombie_sprite_set_no_commit(1);
    if (!draw_zombie_sprite(type, cx, foot - h, h, st, var, anim_t, armor_alive,
                            armor_ratio, arm_off, facing_right, imp_thrown)) {
        /* 没有专属贴图的僵尸退回共享图：同样按压缩后的高度画。 */
        Sprite *s = spr(S_ZOMBIE);
        if (s && s->tex && s->h) {
            float fw = (float)s->w / (float)(s->frames > 0 ? s->frames : 1);
            float w = fw * (hs / (float)s->h);
            draw_sprite_tint(s, cx - w * 0.5f, foot - hs, hs, 0, CHAR_SHADOW_SIL_TINT);
        }
    }
    zombie_sprite_set_no_commit(0);
    zombie_sprite_set_tint(0xFFFFFFFFu);
    zombie_sprite_set_squash(1.0f, 1.0f);
}

/* The shadow and body passes share the read-only visual decision. */

/* v173：植物影子的锚点 = **根茎**，不是内容包围盒中心。
 *
 * plant_visual_pose() 的 px 是「精灵内容中心」；v161 起它多吃了一项
 * anchor_dx，作用正是把根茎挪回格子中心（见 plant_anchor_catalog.h），
 * 所以这里把那一项**减回去**就是根茎的 x。
 * 用「减 px」而不是重算 grid_plant_cx + dx，是为了跟 pose 里的 dx / 两格
 * 居中 / 未来的 pose 改动永远保持一致 —— 只抵消锚点修正这一层。
 * PLANT_ROOT_ANCHOR_ENABLE=0 时 pose 没加过这一项，就不减。 */
static void draw_field_plant_shadow(Sprite *shadow, const char *name, float x, float ground) {
    float scale = plant_shadow_scale(name);
    if (!shadow || !shadow->tex || scale <= 0.0f) return;
    draw_char_shadow(shadow, x, ground + CHAR_SHADOW_PLANT_DY + plant_shadow_extra_dy(name),
                     scale, plant_shadow_stretch(name));
}

static void draw_plant_shadows(const Game *world) {
    Sprite *sh = spr(S_CHAR_SHADOW);
    if (!sh || !sh->tex) return;
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
                const Plant *p = &world->plants[r][c][sl];
                if (!p->used) continue;
                /* 空中砸下来的窝瓜（squash_phase 尾段）由 battle_render_draw
                 * 单独一趟画在僵尸之上，本体已经不在地面；它的落点影子在
                 * 起跳前就已画过，这里跳过，免得同一格出现两圈。 */
                if (p->squash_phase &&
                    (p->squash_phase == 2 || p->squash_elapsed >= 0.75f)) continue;
                /* v176：影子是「站地点」，不是「内容底边」。
                 * 旧实现跟着 plant_visual_pose() 的 fx/fy 走，而
                 *   fy = cell_bottom + pad   （pad = 画布底部空白）
                 *   px = 格心 + dx + anchor_dx
                 * 这两个都是「把内容对回烘焙画布」的补偿，量级从 0 到 90+
                 * 不等，于是每株植物偏的量都不一样（按 544/600 折算成屏幕像素）：
                 *   花盆 pad=0、dx=0         -> 影子偏高约 14px
                 *   睡莲 pad=12              -> 偏高约 3px
                 *   卷心菜投手 pad=4、dx=-2.5 -> 偏高约 10px，且 x 偏左 2px
                 *   雪漂 pad=146、dx=25       -> 影子偏低约 117px、偏右 23px
                 * 影子只表示「这格站在哪」—— 统一用格底中心，再叠
                 * CHAR_SHADOW_PLANT_DY（屏幕像素，见 battle_shadow.h）。
                 * 所有植物落在同一条基线。 */
                float sx = grid_plant_cx(c, pb_plant_col_span(p->type))
                           + S(terrain_dx_cell(r, c));
                float sy = cell_bottom(r) + S(roof_dy_col(world, c)+terrain_dy_cell(r,c));
                /* v190：底部有拖尾装饰的株（火焰/尾巴）脚比画布底高，
                 * 影子要跟着脚走，否则会露到格子下沿之外。 */
                draw_field_plant_shadow(sh, pdef(p->type)->saveName, sx, sy);
            }
        }
    }
}

/* v211：保龄球影子。
 * 球种下就离开 plants 槽位进了 world->balls[]（见 BowlingBall 注释），
 * draw_plant_shadows() 那两层「行 × 列 × 槽」循环扫不到它们 —— 用户看到的
 * 就是「滚着的坚果底下一片空白，别的植物都有影子」。这里在同一趟地面层里
 * 补一遍：
 *   · 横向锚点直接用球自己的 x（球会跨格滚，不能按格心算）；
 *   · 纵向用球的底边锚点 y，球永远贴地、不存在高度衰减；
 *   · 缩放 / 拉伸走 bowling_idle_fallback() 的同族普通坚果，与
 *     draw_bowling_plants() 借美术的那条回退链同一口径（保龄球变体本身
 *     没登记在 battle_shadow 的缩放表里，直接用 saveName 查会一律落到
 *     默认 1.0，火焰 / 冰冻这些大坚果的影子就显得偏小）。 */
static void draw_bowling_shadows(const Game *world) {
    Sprite *sh = spr(S_CHAR_SHADOW);
    if (!sh || !sh->tex) return;
    for (int i = 0; i < BOWLING_POOL_MAX; ++i) {
        const BowlingBall *b = &world->balls[i];
        if (!b->used) continue;
        const char *name = pdef(b->type)->saveName;
        if (!name) continue;
        float fb_scale = 1.0f;
        const char *fb = bowling_idle_fallback(name, &fb_scale);
        const char *key = fb ? fb : name;
        float scale = plant_shadow_scale(key) * fb_scale;   /* v212：巨型坚果影子同步放大 */
        if (scale <= 0.0f) continue;
        draw_char_shadow(sh, b->x, b->y + CHAR_SHADOW_PLANT_DY,
                         scale, plant_shadow_stretch(key));
    }
}

static float zombie_pool_overlay_dx(const Zombie *z) {
    /* DolphiSN now aligns its own visible body to the entity anchor. */
    return battle_zombie_touches_water(z) && zombie_is_snorkel(z) ? -40.0f : 0.0f;
}

static void draw_zombie_shadows(const Game *world) {
    Sprite *sh = spr(S_CHAR_SHADOW);
    if (!sh || !sh->tex) return;
    /* 隐形食脑者关：本体都不画，影子自然也不能把位置漏出去。 */
    if (level_is_invisible_zombie(g_level)) return;
    /* v173：立体剪影已关（CHAR_SHADOW_SIL=0）。关掉时连「数一遍场上僵尸」
     * 都省掉 —— 常量 0 会被编译器折叠成 int sil = 0，整段不再进入热路径。 */
#if CHAR_SHADOW_SIL
    int alive = 0;
    for (int i = 0; i < ZOMBIE_COUNT; ++i)
        if (world->zombies[i].used && !world->zombies[i].squashed) ++alive;
    int sil = alive <= CHAR_SHADOW_SIL_MAX;
#else
    int sil = 0;
#endif
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        const Zombie *z = &world->zombies[i];
        if (!z->used) continue;
        if (z->squashed) continue;             /* 压扁的尸体贴在地上，影子被盖住 */
        if (z->rise_t > 0.0f) continue;        /* 还在土里，影子先冒出来会穿帮 */
        /* v199：灰烬动画阶段本体已销毁，只剩一地灰，不该再留一块脚底影子。
         * 第 ① 段黑剪影时本体还在，影子保留。 */
        if (z->ash_die && z->ash_t >= ASH_BLACK_SEC) continue;
        if ((z->zbh & TD_ZBF_DIGGER) && z->dig == 1) continue;  /* 完全钻在地下 */
        float foot   = zombie_render_foot(world, z, z->row);
        float ground = zombie_ground_line(world, z, z->row);
        /* 屏幕像素 -> 世界单位：S() 是 544/600 的等比缩放。 */
        float alt = (ground - foot) / WORLD_SCALE;
        float k = char_shadow_altitude_scale(alt);
        if (k <= 0.0f) continue;
        float h = zombie_render_height(z, zdef(z));
        if (z->visual_scale > 0.0f) h *= z->visual_scale;
        /* 以普通僵尸（166 世界单位）为 1x：小僵尸 0.5x、巨人 ~1.55x，
         * 与原版 aScale = mScaleZombie 同一口径（小僵尸的值正好一致）。 */
        float scale = (h / S(166.0f)) * k;
        if (scale > 2.4f) scale = 2.4f;
        if (scale < 0.15f) scale = 0.15f;

        /* ---- v171 立体投影：本体同帧再画一遍，黑 + 纵向压扁 ----
         * 只画「基本贴地」的：离地超过 CHAR_SHADOW_SIL_MAX_ALT（气球 54、
         * 跳砸峰值 ~60）或挂在蹦极绳上的，压扁的姿势不像影子。 */
        if (sil && alt <= CHAR_SHADOW_SIL_MAX_ALT && !(z->zbh & TD_ZBF_BUNGEE)) {
            ZombieVisualDecision pose = zombie_visual_decide(z);
            int st = pose.animation;
            /* 与 draw_zombie_body 同口径（v166 小僵尸护甲 /4）。 */
            float armor_full = zdef(z)->armor;
            if (level_is_little_zombie(g_level)) armor_full *= LITTLE_ZOMBIE_HP_SCALE;
            float armor_ratio = armor_full > 0.0f ? z->armor_hp / armor_full : 1.0f;
            int facing_right = (z->dig_reversed && z->dig == 2) || z->hypno;
            int slot = (int)(z - world->zombies);
            /* 光源在左上：投影整只往右下偏一点点，影子才有方向感。
             * 偏移量按渲染高归一化，巨人和小僵尸的相对位移一致。 */
            float sx = z->x + h * CHAR_SHADOW_SIL_DX;
            zombie_sprite_set_entity(z, slot, z->generation);
            draw_zombie_silhouette(z->type, sx, foot, h, st, z->zvar,
                                   pose.animation_time, z->armor_hp > 0.0f,
                                   armor_ratio, z->arm_off, facing_right,
                                   z->imp_thrown);
            zombie_sprite_set_entity(NULL, -1, 0);
        }
        /* v194（维护者 2026-11-12）：「这个影子也特别短」 ------------------
         * 椭圆一直按「身高」缩放（scale = 渲染高 / 普通僵尸 166），车类
         * 又扁又长 —— 冰车 1.05×身高、床车 1.85×身高，按身高缩出来的椭圆
         * 只有车底中间一小圈。这里给车类按实测包围盒把椭圆横向拉开
         * （stretch = 模型宽 / 椭圆自然宽），并把中心对到包围盒中心。 */
        float stretch = 1.0f;
        float shadow_dx = CHAR_SHADOW_ZOMBIE_DX + zombie_pool_overlay_dx(z);
        if (zdef(z)->physique == TD_ZP_VEHICLE) {
            float bw = 0.0f, bdx = 0.0f;
            if (zombie_sprite_body_box(z->type, h, &bw, &bdx)) {
                /* draw_char_shadow 内部的 y_scale 与本处同口径，先算椭圆自然宽。 */
                float y_scale = (S(CHAR_SHADOW_TEX_H) * scale) / CHAR_SHADOW_TEX_H;
                float natural = CHAR_SHADOW_TEX_W * y_scale;
                if (natural > 1.0f) {
                    stretch = bw / natural;
                    if (stretch > 3.2f) stretch = 3.2f;   /* 床车最宽，约 3.5 */
                    if (stretch < 1.0f) stretch = 1.0f;
                    shadow_dx += bdx;
                }
            }
        }
        /* v173：椭圆整体右移 11、上移 8 屏幕像素（用户指定的贴合量）。 */
        draw_char_shadow(sh, z->x + shadow_dx,
                         ground + CHAR_SHADOW_ZOMBIE_DY, scale, stretch);
    }
}

/* 地面层统一入口：植物影子 + 僵尸影子，画在 draw_plants()/draw_zombies()
 * 之前。合成一趟而不是各自插在两边，是因为植物按行主序绘制、僵尸按
 * 独立顺序绘制，中间插任何地面层都会出现「后画的影子压在前面的植物上」。 */
static void draw_character_shadows(const Game *world) {
    draw_plant_shadows(world);
    draw_bowling_shadows(world);   /* v211：游离保龄球不在 plants 里，单独补一趟 */
    draw_zombie_shadows(world);
}

/* add_tint != 0 = 「受击闪亮」的第二遍：调用方已切到加法混合，这里只要
 * 把整只精灵按灰阶重画一遍。frame / h / foot / zst / zanim 全部沿用第一遍
 * 的原值，所以逐像素对齐，不会出现「亮的那层错位」。
 * 对应原版 Zombie.cpp:6032-6041 的 DRAWMODE_ADDITIVE + SetColorizeImages。 */
/* 埃德加二世有独立画布与原版动画，不能借用普通僵王的 200px 帧条。
 * 画布/脚线来自原始 PCK 的动画提取 manifest，图片保留原始像素密度。 */
typedef struct {
    int variant; const char *clip,*part; int frames,x,y,w,h,cols,rows;
} BossHDClip;
#include "boss_hd_catalog.h"
#include "boss_driver_catalog.h"

typedef struct { int x, y, width, height, cell_w, cell_h; } BossHeadExitArt;
#include "boss_head_exit_catalog.h"

typedef struct { vita2d_texture *tex; float x,y,w,h; int local,pages; } BossHDTile;
static int draw_classic_boss_hd_impl(const Zombie *z,float cx,float foot,float h,unsigned int tint,int cached_only) {
    int variant=!strcmp(zdef(z)->name,"ZombieBossDave");
    const char *clip="Idle"; float t=z->anim; int loop=1;
    if(z->dying && !z->ash_die){clip="Death";t=z->die_t*z->die_scale;loop=0;}
    else switch(z->boss_action){
      case BOSS_CLASSIC_ENTER:clip="Enter";t=z->boss_t;loop=0;break;
      case BOSS_CLASSIC_SPAWN:clip="Spawn1";t=z->boss_t;loop=0;break;
      case BOSS_CLASSIC_HEAD_ENTER:clip="HeadEnter";t=z->boss_t;loop=0;break;
      case BOSS_CLASSIC_HEAD_IDLE:clip="HeadIdle";t=z->boss_t;break;
      case BOSS_CLASSIC_HEAD_ATTACK:
        clip="HeadAttack4";t=z->boss_t;loop=0;
        if(t>23.0f/12.0f)t=t<23.0f/12.0f+1.0f?23.0f/12.0f:t-1.0f;
        break;
      case BOSS_CLASSIC_HEAD_EXIT:clip="HeadExited";t=z->boss_t;loop=0;break;
      case BOSS_CLASSIC_STOMP:clip=z->boss_classic_stomp==0?"Stomp1":z->boss_classic_stomp==1?"Stomp2":z->boss_classic_stomp==2?"Stomp3":"Stomp4";t=z->boss_t;loop=0;break;
      case BOSS_CLASSIC_BUNGEE_ENTER:clip="BungeeEnter";t=z->boss_t;loop=0;break;
      case BOSS_CLASSIC_BUNGEE_WAIT:clip="BungeeEnter";t=24.0f/12.0f;loop=0;break;
      case BOSS_CLASSIC_BUNGEE_EXIT:clip="BungeeExited";t=z->boss_t;loop=0;break;
      case BOSS_CLASSIC_RV:clip="RV";t=z->boss_t;loop=0;break;
      case BOSS_CLASSIC_DAVE_PLANT:clip="PlantEnter";t=z->boss_t;loop=0;break;
      case BOSS_CLASSIC_DAVE_MISSILE:clip="Missile";t=z->boss_t;loop=0;break;
      case BOSS_CLASSIC_DAVE_DOOM_START:clip="DoomStart";t=z->boss_t;loop=0;break;
      case BOSS_CLASSIC_DAVE_DOOM_IDLE:clip="DoomIdle";t=z->boss_t;break;
      case BOSS_CLASSIC_DAVE_DOOM_END:clip="DoomEnd";t=z->boss_t;loop=0;break;
      case BOSS_CLASSIC_DAVE_DOOM_CANCEL:clip="DoomCancel";t=z->boss_t;loop=0;break;
    }
    /* Original scene offset; TransformPoint(+12,+33) and sprite(-12,-33) cancel.
     * HD source pixels must not be scaled through the legacy 303x200 thumbnail. */
    (void)h;
    float sx=S(z->visual_scale>0.0f?z->visual_scale:1.0f),sy=sx;
    float xbase=cx-700.0f*sx,ybase=foot-300.0f*sy;
    if(z->boss_action==BOSS_CLASSIC_HEAD_ATTACK){
        float move=z->boss_t;if(move>1.0f)move=1.0f;
        if(z->boss_t>30.0f/12.0f+1.0f){
            move=1.0f-(z->boss_t-(30.0f/12.0f+1.0f))/0.5f;
            if(move<0.0f)move=0.0f;
        }
        xbase+=S(BOSS_HEAD_ATTACK_SHIFT_W)*move;
        ybase+=S(CELL_H)*(float)(z->boss_smash_row+1-(ROWS/2+2))*move;
    }
    BossHDTile tiles[40];int used=0,missing=0,found=0;
    const unsigned mech_count = sizeof(BOSS_HD_CLIPS) / sizeof(BOSS_HD_CLIPS[0]);
    const unsigned driver_count = sizeof(BOSS_DRIVER_CLIPS) / sizeof(BOSS_DRIVER_CLIPS[0]);
    for (unsigned k = 0; k < mech_count + driver_count; ++k) {
        const BossHDClip *c = k < mech_count ? &BOSS_HD_CLIPS[k] : &BOSS_DRIVER_CLIPS[k - mech_count];
        if(c->variant!=variant || strcmp(c->clip,clip) || !strcmp(c->part,"rv"))continue;
        found=1;int f=(int)(t*12.0f);if(f<0)f=0;if(loop)f%=c->frames;else if(f>=c->frames)f=c->frames-1;
        float arm_offset=0.0f;
        if(!strcmp(c->part,"arm") && z->boss_action==BOSS_CLASSIC_SPAWN){
            float k0=z->boss_t/0.5f;if(k0>1)k0=1;
            arm_offset=S(CELL_H)*(float)(z->boss_smash_row+2-ROWS/2)*k0;
        }
        for(int yy=0;yy<c->rows;++yy)for(int xx=0;xx<c->cols;++xx){
            float tw=(float)((c->w-xx*512)<512?(c->w-xx*512):512);
            float th=(float)((c->h-yy*512)<512?(c->h-yy*512):512);
            float x=xbase+(c->x+xx*512)*sx,y=ybase+(c->y+yy*512)*sy+arm_offset;
            if(x>=960 || y>=544 || x+tw*sx<=0 || y+th*sy<=0)continue;
            if(used>=40)return 0;
            char path[160];snprintf(path,sizeof(path),"zombies/BossHD/%s/%s_%s_%d_%d.png",
                 variant?"ZombieBossDave":"ZombieBoss",clip,c->part,xx,yy);
            int local=0,pages=0,shown=0;
            vita2d_texture *tex=cached_only?png_sprite_page_cached(path,c->frames,f,&local,&pages):
                png_sprite_page_aligned(path,c->frames,f,&local,&pages,&shown,0);
            if(!cached_only && f+4<c->frames)png_sprite_page_request_ex(path,c->frames,f+4,0);
            if (!tex || pages <= 0 || (!cached_only && z->boss_action == BOSS_CLASSIC_HEAD_EXIT &&
                                         !z->dying && shown != f)) missing = 1;
            tiles[used++]=(BossHDTile){tex,x,y,tw,th,local,pages};
        }
    }
    if(!found || missing)return 0;
    for(int i=0;i<used;++i){BossHDTile *v=&tiles[i];
        vita2d_texture_set_filters(v->tex,SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);
        sprite_draw_stats_record(v->tex,0);
        vita2d_draw_texture_tint_part_scale(v->tex,v->x,v->y,v->local*v->w,0,v->w,v->h,sx,sy,tint);
    }
    if(variant && z->shield_hp>0.0f &&
       (z->boss_action==BOSS_CLASSIC_DAVE_DOOM_START || z->boss_action==BOSS_CLASSIC_DAVE_DOOM_IDLE)) {
        int stage=z->shield_hp>6666.667f?0:z->shield_hp>3333.333f?1:2;
        vita2d_texture *shield=battle_render_assets_get((BattleRenderArtId)(BART_DAVE_SHIELD_1+stage));
        if(shield){
            float scale=S(0.8f*6.5f),center_x=xbase+650.0f*sx,center_y=ybase+180.0f*sy;
            vita2d_draw_texture_scale(shield,center_x-23.0f*scale,center_y-37.5f*scale,scale,scale);
        }
    }
    return 1;
}

/* Cache pressure holds a complete HD pose; never alternate with thumbnail art.
 * Latch a pending pose so decoding can finish even when the simulation advances. */
static struct {const Zombie *entity;uint64_t generation;int valid,pending;Zombie pose,next;
    float cx,foot,h,ncx,nfoot,nh;} boss_hd_last[2];
static struct {const Zombie *entity;uint64_t generation;const char *path;int frames,frame;} boss_edgar_last;
static const TowerDefenseLevelConfig *entry_preview_level;

void battle_render_reset_history(void){
    flag_level=NULL;flag_manager=NULL;
    entry_preview_level = NULL;
    boss_preview_art_level = NULL;
    memset(boss_hd_last,0,sizeof(boss_hd_last));
    memset(&boss_edgar_last,0,sizeof(boss_edgar_last));
}

static int draw_classic_boss_fallback(const Zombie *z, float cx, float foot, unsigned tint) {
    int dave = !strcmp(zdef(z)->name, "ZombieBossDave");
    vita2d_texture *tex = battle_render_assets_get(dave ? BART_BOSS_DAVE_FALLBACK : BART_BOSS_FALLBACK);
    if (!tex) return 0;
    float scale = S(z->visual_scale > 0.0f ? z->visual_scale : 1.0f);
    sprite_draw_stats_record(tex, 0);
    sprite_draw_stats_hold(0, 1);
    vita2d_draw_texture_tint_part_scale(tex, cx + (633.0f - 700.0f) * scale,
        foot + (-233.0f - 300.0f) * scale, 0, 0, 343, 697, scale, scale, tint);
    return 1;
}

static int draw_boss_head_exit_fallback(const Zombie *z, float cx, float foot,
                                        unsigned tint, int dave) {
    vita2d_texture *tex = battle_render_assets_get(
        dave ? BART_BOSS_DAVE_EXIT_FALLBACK : BART_BOSS_EXIT_FALLBACK);
    if (!tex) return 0;
    const BossHeadExitArt *art = &BOSS_HEAD_EXIT_ART[dave];
    const int frames = BOSS_HEAD_EXIT_GRID * BOSS_HEAD_EXIT_GRID;
    int frame = (int)(z->boss_t / BOSS_HEAD_EXIT_SEC * (frames - 1) + 0.5f);
    if (frame >= frames) frame = frames - 1;
    float scale = S(z->visual_scale > 0.0f ? z->visual_scale : 1.0f);
    vita2d_draw_texture_tint_part_scale(tex, cx + (art->x - 700.0f) * scale,
        foot + (art->y - 300.0f) * scale, (frame % BOSS_HEAD_EXIT_GRID) * art->cell_w,
        (frame / BOSS_HEAD_EXIT_GRID) * art->cell_h, art->cell_w, art->cell_h,
        scale * art->width / art->cell_w, scale * art->height / art->cell_h, tint);
    return 1;
}

static int draw_classic_boss_hd(const Zombie *z,float cx,float foot,float h,unsigned tint){
    int i=!strcmp(zdef(z)->name,"ZombieBossDave");
    vita2d_texture *fallback=battle_render_assets_get(
        i ? BART_BOSS_DAVE_FALLBACK : BART_BOSS_FALLBACK);
    /* An incomplete old resource installation stays on one legacy quality level. */
    if(!fallback)return 0;
    if(boss_hd_last[i].entity!=z || boss_hd_last[i].generation!=z->generation){
        boss_hd_last[i].valid=boss_hd_last[i].pending=0;boss_hd_last[i].entity=z;boss_hd_last[i].generation=z->generation;
    }
    if (!z->dying && z->boss_action == BOSS_CLASSIC_HEAD_EXIT) {
        /* Never hold the last attack pose into the rising/invulnerable phase. */
        boss_hd_last[i].pending = boss_hd_last[i].valid = 0;
        return draw_classic_boss_hd_impl(z, cx, foot, h, tint, 0) ||
               draw_boss_head_exit_fallback(z, cx, foot, tint, i) ||
               draw_classic_boss_fallback(z, cx, foot, tint);
    }
    if (boss_hd_last[i].pending && (z->dying != boss_hd_last[i].next.dying ||
        z->boss_action != boss_hd_last[i].next.boss_action)) boss_hd_last[i].pending = 0;
    if (boss_hd_last[i].valid && !z->dying &&
        boss_hd_last[i].pose.boss_action != z->boss_action &&
        boss_classic_vulnerable(boss_hd_last[i].pose.boss_action, boss_hd_last[i].pose.boss_t) !=
        boss_classic_vulnerable(z->boss_action, z->boss_t)) boss_hd_last[i].valid = 0;
    const Zombie *candidate=boss_hd_last[i].pending?&boss_hd_last[i].next:z;
    float px=boss_hd_last[i].pending?boss_hd_last[i].ncx:cx,py=boss_hd_last[i].pending?boss_hd_last[i].nfoot:foot;
    float ph=boss_hd_last[i].pending?boss_hd_last[i].nh:h;
    if(draw_classic_boss_hd_impl(candidate,px,py,ph,tint,0)){
        boss_hd_last[i].pose=*candidate;boss_hd_last[i].cx=px;boss_hd_last[i].foot=py;boss_hd_last[i].h=ph;
        boss_hd_last[i].valid=1;boss_hd_last[i].pending=0;return 1;
    }
    if(!boss_hd_last[i].pending){boss_hd_last[i].next=*z;boss_hd_last[i].ncx=cx;boss_hd_last[i].nfoot=foot;boss_hd_last[i].nh=h;boss_hd_last[i].pending=1;}
    if(boss_hd_last[i].valid && draw_classic_boss_hd_impl(&boss_hd_last[i].pose,boss_hd_last[i].cx,boss_hd_last[i].foot,boss_hd_last[i].h,tint,1)){
        sprite_draw_stats_hold(0,0);return 1;
    }
    return draw_classic_boss_fallback(z, cx, foot, tint);
}

static int draw_edgar_boss(const Zombie *z, float cx, float foot, unsigned int tint) {
    const char *path="boss_edgar/Idle.png";
    int frames=23, loop=1;
    float t=z->anim;
    if (z->dying && !z->ash_die) { path="boss_edgar/Death.png"; frames=60; loop=0; t=z->die_t; }
    else if (!z->dying) switch(z->boss_action) {
        case 0: path="boss_edgar/Walk.png"; frames=44; break;
        case 2: path="boss_edgar/Walk.png"; frames=44; t=z->boss_t; break;
        case 3: path="boss_edgar/Smash.png"; frames=67; loop=0; t=z->boss_t; break;
        case 4: path="boss_edgar/Walk2.png"; frames=44; t=z->boss_t; break;
        case 5: path="boss_edgar/Fire.png"; frames=67; loop=0; t=z->boss_t; break;
        case 6: path="boss_edgar/Electronic.png"; frames=45; loop=0; t=z->boss_t; break;
        case 7: path="boss_edgar/Summon.png"; frames=45; loop=0; t=z->boss_t; break;
    }
    int frame=(int)(t*12.0f);
    if(frame<0)frame=0;
    if(loop)frame%=frames; else if(frame>=frames)frame=frames-1;
    int local=0,pages=0;
    vita2d_texture *tex=png_sprite_page(path,frames,frame,&local,&pages);
    if(boss_edgar_last.entity!=z || boss_edgar_last.generation!=z->generation)boss_edgar_last.path=NULL;
    if(!tex || pages<=0){
        if(boss_edgar_last.path)tex=png_sprite_page(boss_edgar_last.path,boss_edgar_last.frames,boss_edgar_last.frame,&local,&pages);
        if(!tex || pages<=0)tex=png_sprite_page("boss_edgar/Idle.png",23,0,&local,&pages);
        if(!tex || pages<=0)return 0;
        sprite_draw_stats_hold(0,0);
    }else{
        boss_edgar_last.entity=z;boss_edgar_last.generation=z->generation;boss_edgar_last.path=path;boss_edgar_last.frames=frames;boss_edgar_last.frame=frame;
    }
    sprite_draw_stats_record(tex,0);
    float w=(float)vita2d_texture_get_width(tex)/pages;
    float height=(float)vita2d_texture_get_height(tex);
    /* 1.2 是原版 ZombieBossEdgarII 场景中的节点缩放。 */
    float scale=S(0.8f*1.2f)*(z->visual_scale>0.0f ? z->visual_scale : 1.0f);
    vita2d_draw_texture_tint_part_scale(tex,cx-273.39f*scale,foot-303.31f*scale,
        local*w,0,w,height,scale,scale,tint);
    return 1;
}

static void draw_zombie_body(const Zombie *z, int frame, float h, float foot,
                             const ZombieVisualDecision *pose,
                             float dx, int slot, unsigned int add_tint) {
    /* 隐形食脑者（MiniGames_Level6_1..3）：本关僵尸本体不渲染，其他特效正常。 */
    if (level_is_invisible_zombie(g_level)) return;
    /* All passes for this entity consume the same read-only animation
     * decision. Resource-page misses do not update gameplay or this pose. */
    int zst = pose->animation;
    float zanim = pose->animation_time;
    const TowerDefenseZombieDef *definition = zdef(z);
    /* v166：小僵尸大麻烦的护甲也按原版 /4（Zombie.cpp:809-811），
     * armor_hp 在 spawn 时已缩，满值分母必须同步缩，否则铁桶小僵尸
     * 一出生血条就只有 25%，看起来像被打过。 */
    float armor_full = definition->armor;
    if (level_is_little_zombie(g_level)) armor_full *= LITTLE_ZOMBIE_HP_SCALE;
    float armor_ratio = armor_full > 0.0f ? z->armor_hp / armor_full : 1.0f;
    float cx = z->x + dx;   /* v82：被熏时摇晃；非演出的 dx 恒为 0 */

    /* v88：被魅惑的友军整帧染紫红。
     * 原作 TowerDefenseCharacterBuffHypnoses.cs:117 CHARM_COLOR
     *   = Color(0.83, 0.34, 0.81, 1)，:185 FrameMeshColorMultiplier
     * 是 frame mesh 的颜色乘数，所以本体 / 护甲层 / 铁门前景层一起染。
     * 同时把阵营翻向右侧（:236 ApplyCharacterFacingSign(-1)）——之前友军
     * 逻辑上向右走，画面却还朝左，现在镜像过来。 */
    unsigned int tint;
    if (z->ash_die) {
        /* v193g：爆炸致死的灰烬态 —— 原作 EFFECT_ASH 就是 COLOR *= (0,0,0,1)，
         * 整只（含护甲层、胡子层）压成纯黑剪影，alpha 保持不变。 */
        tint = RGBA8(0, 0, 0, 255);
    } else if (add_tint) {
        /* 加光遍只带灰阶，不再叠魅惑/冰冻/减速等状态染色。 */
        tint = add_tint;
    } else if (z->hypno) {
        tint = RGBA8((int)(255.0f * CHARM_COLOR_R), (int)(255.0f * CHARM_COLOR_G),
                     (int)(255.0f * CHARM_COLOR_B), 255);
    } else if (z->freeze > 0.0f ||
               (!z->dying && z->night_frozen)) {
        /* v95 完全冻结（BuffFrozen）：原作 Step 里 timeScale *= 0，同时
         * Enter() 挂 Icetrap 冰壳。这里是「冻住的那一下」的整体霜白，
         * 冰壳由 draw_icetrap() 另画。 */
        tint = RGBA8((int)(255.0f * FROZEN_TINT_R), (int)(255.0f * FROZEN_TINT_G),
                     (int)(255.0f * FROZEN_TINT_B), 255);
    } else if (z->red_heat_t > 0.0f) {
        /* v94 红热（BuffRedHeat）：原作 RED_HEAT_COLOR = Color(0.78, 0, 0, 1)，
         * 同样是 frame mesh 的颜色乘数，配置时长 15 秒。本移植把绿蓝各留
         * 35%/30% —— 烘焙 PNG 没有原作那层网格，纯 (0.78,0,0) 会变成红色剪影
         * （见 battle_burn.h 的说明与 v94 预览图）。
         * v98：时长按用户反馈从 15 秒压到 0.3 秒的一次闪红（RED_HEAT_FLASH_SEC），
         * 伤害仍由 BuffBurn 结算，不受影响。 */
        tint = RGBA8((int)(255.0f * RED_HEAT_R), (int)(255.0f * RED_HEAT_G),
                     (int)(255.0f * RED_HEAT_B), 255);
    } else if (z->slow > 0.0f || (!z->dying && z->night_cold_age > 0.0f)) {
        /* v219：强减速（BuffIceSpeedDown，速度 ×0.5）改成蓝色 30% 正片叠底，
         * 与植物的 cold_t 同一口径（用户 2026-11-11：「僵尸被弱减速时的特效
         * 也改成这个」）。旧的 v95 重口味乘色 (0.55,0.68,1.0) 见 battle_ice.h。 */
        tint = cold_mult_tint(COLD_MULT_STRONG);
    } else if (z->weak_freeze > 0.0f) {
        /* v219：弱冰冻（速度 ×0.75）= 蓝色 20% 正片叠底，与植物 cold_weak_t
         * 同一口径；强弱按玩法倍率分档，不按「哪个更常见」。 */
        tint = cold_mult_tint(COLD_MULT_WEAK);
    } else {
        tint = RGBA8(255, 255, 255, 255);
    }
    /* ---- v221 传送猫尾草 10%：僵尸「渐隐 -> 后退 1.5 格 -> 渐现」--------
     * 只压 tint 的 alpha 通道（vita2d 的 tint 是逐通道乘色，alpha 一乘就
     * 整体淡出），颜色链路——魅惑 / 冻结 / 减速 / 灰烬——一个字不动。
     * 加光遍（add_tint）也一起压：否则渐隐期间那层加法高光会单独亮着。
     * tp_phase == 0 时完全不进这段，memset 出来的 tp_alpha=0 不会误伤。
     * dying 期间不压：被打死之后演出不再推进，残留的半透明值会把尸体
     * 定格成半透明，直到死亡动画结束。 */
    if (z->tp_phase && !z->dying) {
        float za = z->tp_alpha;
        if (za < 0.0f) za = 0.0f;
        if (za > 1.0f) za = 1.0f;
        unsigned int ta = (unsigned int)(255.0f * za + 0.5f);
        if (ta > 255u) ta = 255u;
        tint = (tint & 0x00FFFFFFu) | (ta << 24);
        /* ---- v318 魔法猫尾草：淡紫染色（tp_phase 3 = 渐隐 / 4 = 渐现）----
         * 用户口径：「变淡紫，渐隐 … 然后紫色消失渐现」。所以渐隐阶段保持
         * 满紫（同时被上面的 alpha 压淡），渐现阶段让紫色随 alpha 从 0 回升
         * 到 1 而线性褪回原色 —— 落地那一帧正好完全恢复。
         * 用 plant_tint_mul_rgb() 叠乘色而不是直接写 RGB：它只乘 RGB、保留
         * alpha，魅惑 / 冻结 / 减速 / 灰烬 / 加光遍已有的染色链路一字不动，
         * 且 v221 的 phase 1/2 完全不进这个分支。 */
        if (z->tp_phase >= 3) {
            float pm = (z->tp_phase == 3) ? 1.0f : (1.0f - za);
            if (pm < 0.0f) pm = 0.0f;
            if (pm > 1.0f) pm = 1.0f;
            float k = pm * MZTP_PURPLE_MIX;
            unsigned int tr = 255u - (unsigned int)((255u - MZTP_PURPLE_R) * k + 0.5f);
            unsigned int tg = 255u - (unsigned int)((255u - MZTP_PURPLE_G) * k + 0.5f);
            unsigned int tb = 255u - (unsigned int)((255u - MZTP_PURPLE_B) * k + 0.5f);
            tint = plant_tint_mul_rgb(tint, RGBA8(tr, tg, tb, 255u));
        }
    }
    if (!strcmp(definition->name,"ZombieBossEdgarII") && draw_edgar_boss(z,cx,foot,tint))return;
    if (z->boss_classic && draw_classic_boss_hd(z,cx,foot,h,tint)) return;
    /* T37: The sprite context is reset by zombie_sprite_set_entity(NULL)
     * after EVERY draw. The pool and dolphin flags are reset there too.
     * Bind them for EACH body pass, not once in draw_one_zombie: otherwise
     * a slow-glow first pass, or a later hit-flash pass, silently selects
     * land Walk/Eat instead of Swim/Dolphin clips for the same entity. */
    zombie_sprite_set_pool(battle_zombie_touches_water(z));
    zombie_sprite_set_dolphin(z->dolphin);
    /* v154/v156: complete-pose snapshots are keyed by pool slot and
     * generation; no auxiliary pass may change that identity. */
    zombie_sprite_set_entity(z, slot, z->generation);
    zombie_sprite_set_tint(tint);
    zombie_sprite_set_squash(z->squashed ? 1.35f : 1.0f, 1.0f);
    /* v137：分层外观状态。GROSSOUT 是瞬时演出，胡子 / 水面是跨帧开关。
     * 头部换层由 draw_zombie_sprite 内部完成，这里不再另画第二个脑袋。 */
    {
        unsigned int vis = (zombie_sprite_global_visual() | (achievements_mustache()?ZVIS_MUSTACHE:0))
                           & (ZVIS_MUSTACHE | ZVIS_WATER);
        vis |= pose->local_visual_flags;
        zombie_sprite_set_visual(vis);
    }
    int facing_right = (z->dig_reversed && z->dig == 2) || z->hypno;
    if (!draw_zombie_sprite(z->type, cx, foot - h, h, zst, z->zvar, zanim,
                            z->armor_hp > 0.0f, armor_ratio, z->arm_off,
                            facing_right, z->imp_thrown)) {
        Sprite *s = spr(S_ZOMBIE);
        /* 无独立贴图的僵尸：死亡/砸扁时冻结在第 0 帧，不再播走路动画 */
        if (s && s->tex && s->h) {
            float fw = (float)s->w / (float)(s->frames > 0 ? s->frames : 1);
            float w = fw * (h / (float)s->h);
            draw_sprite_tint(s, cx - w * 0.5f, foot - h, h,
                             (z->dying || z->squashed) ? 0 : frame, tint);
        }
    }
    /* set 必须成对 reset，否则会污染下一只僵尸 / 下一帧的植物图集绘制。 */
    zombie_sprite_set_tint(0xFFFFFFFFu);
    zombie_sprite_set_squash(1.0f, 1.0f);
    zombie_sprite_set_visual(0);
    zombie_sprite_set_entity(NULL, -1, 0);
}

/* T37: visual-only passes (slow halo, hit flash, sun lead glow) are
 * projections of the body, NOT authoritative complete-pose samples.
 * The body pass itself is the only writer of per-generation pose history.
 *
 * Explicitly pair no_commit around the call: draw_zombie_body() resets its
 * sprite entity context on return, but no_commit has a separate lifetime. */
static void draw_zombie_body_aux(const Zombie *z, int frame, float h, float foot,
                                  const ZombieVisualDecision *pose,
                                  float dx, int slot, unsigned int tint) {
    zombie_sprite_set_no_commit(1);
    draw_zombie_body(z, frame, h, foot, pose, dx, slot, tint);
    zombie_sprite_set_no_commit(0);
}

static void draw_zombie_buffs(const Zombie *z, const TowerDefenseZombieDef *zd,
                              float h, float foot, float dx) {
    /* v150：这里原来画一个代码椭圆当气球（"Balloon" 名字匹配 + armor_hp>0）。
     * 气球现在是真的贴图 —— 飞行条 <Folder>_Idle/Swing/FlyEat 里整张带着
     * 气球、吊绳、帽子和悬挂姿势，再叠一个椭圆就是两个气球。删除。 */
    /* Original ButterSplat image; position remains an approximation until
     * baked zombie animations expose a head attachment point. */
    /* v87：死亡瞬间黄油就该消失。原先只判 butter_time>0，而死亡态
     * 由 zombie_try_death 提前 return，计时器不再递减，黄油会一直
     * 挂到整段死亡动画播完才随实体一起消失。 */
    if (z->butter_time > 0.0f && !z->dying) {
        Sprite *butter = spr(S_BUTTER_SPLAT);
        if (butter && butter->tex)
            draw_sprite_center(butter, z->x + dx - S(5.0f), foot - h - S(8.0f), S(49.0f), 0);
    }

}

static void draw_zombie_health(const Zombie *z, const TowerDefenseZombieDef *zd,
                               float h, float foot, float dx) {
    /* v135：僵尸血条默认不画（原作没有）。v136 起和植物血条共用作弊面板
     * 同一项「关闭植物、僵尸血量」；「显示僵尸名字」打开时仍只连带画出
     * 僵尸自己的血条，保持原有调试习惯。 */
    if (!cheat_show_zombie_hp()) return;
    /* 血条 + [调试] 僵尸类型名
     *
     * 调试开关打开时：满血也画血条（绿色），并在上方写出关卡里的
     * 真实类型名（ZombieBalloonCone 这种），方便核对刷怪配置到底
     * 刷出了什么。空中单位头顶有气球图标，名字再抬高一点免得盖住。 */
    {
        int dbg = cheat_show_zombie_name();
        if (dbg || z->hp < z->max_hp) {
            float bw = 46.0f * (z->hp / z->max_hp);
            float by = foot - h - 8.0f;
            float hx = z->x + dx;
            vita2d_draw_rectangle(hx - 23, by, 46, 4,
                    RGBA8(20, 20, 20, 190));
            unsigned int bcol;
            if (z->slow > 0) bcol = RGBA8(120, 200, 255, 255);
            else if (z->weak_freeze > 0) bcol = RGBA8(165, 215, 255, 255); /* v175 弱冰冻 */
            else if (dbg && z->hp >= z->max_hp) bcol = RGBA8(110, 210, 110, 255);
            else bcol = RGBA8(230, 70, 70, 255);
            vita2d_draw_rectangle(hx - 23, by, bw, 4, bcol);
            if (dbg) {
                /* 名字最长 38 字符（ZombieFootballGargantuarBlackWhiteEyes），
                 * 固定字号会横跨四个格子，所以按目标宽度 76px 自适应缩，
                 * 地板 0.85（≈6pt）保证再长也还看得出字母，底下垫一层
                 * 半透明衬板，草坪底色上也能读。 */
                float ty = by - 12.0f - (z->air ? S(46.0f) : 0.0f);
                float px = 1.5f;
                float tw = text_width(zd->name, px);
                if (tw > 76.0f) {
                    px *= 76.0f / tw;
                    if (px < 0.85f) px = 0.85f;
                    tw = text_width(zd->name, px);
                }
                vita2d_draw_rectangle(hx - tw * 0.5f - 2.0f, ty - 1.5f,
                        tw + 4.0f, px * 7.0f + 3.0f, RGBA8(0, 0, 0, 135));
                draw_text_center(hx, ty, px,
                        RGBA8(250, 246, 190, 255), zd->name);
            }
        }
    }

}

static void draw_burn_flame(const Zombie *z, float foot, float dx) {
    /* v94 挂身火焰（BuffBurn.StepSplatVisual）。
     * 原作每 splatInterval=1.0 秒在僵尸的 LogicalGlobalPosition 再补一团
     * FireSplats（0.767s 播完），所以两团之间有 0.23 秒空档、看起来是
     * 「一股一股往上窜」。这里不往命中特效池里塞实体，直接按
     * burn_splat_t 现算帧号：僵尸被吹退 / 换行 / 被推时火焰跟着走，
     * 而且不会因为池满而丢火。
     * 落位与命中特效同一套：单元格 39×65（已按原作 0.5 预缩放），
     * 舞台原点在格内 (18,14.5) ⇒ 中心 = 参考点 - 22。
     * 参考点不能用脚线：原作粒子挂在角色节点（GetLogicalGlobalPosition，
     * 格内 0.42 高度的射击线附近），偏移 -80*0.5 = -40 艺术像素之后再叠
     * 单元格自身的原点。按脚线挂会整团压在地面上（v94 预览发现），
     * 所以这里直接对齐 cell_shot_y 那条线 —— 火苗正好舔到小腿→腰腹。 */
    if (z->burn_t <= 0.0f) return;
    float ff = zombie_burn_flame_frame(z);
    if (ff < 0.0f) return;                 /* 这一小段是灭着的 */
    Sprite *s = spr(S_FIRE_SPLAT);
    if (!s || !s->tex || s->frames <= 0) return;
    int fr = (int)(ff + 0.5f);
    if (fr < 0) fr = 0;
    if (fr >= s->frames) fr = s->frames - 1;
    draw_sprite_frame(s, fr, z->x + dx, foot - S(CELL_H * 0.42f) - S(22.0f), S(65.0f));
}

static void draw_icetrap(const Zombie *z, float foot, float dx, float zh,
                         int mirrored) {
    /* v95 完全冻结的冰壳。原作 TowerDefenseCharacterBuffFrozen.Enter():
     *   ShowIceTrapVisual() -> 取 BuffVisualDefinition("Frozen") 的
     *   texture = Asset/Texture/Character/Effect/Icetrap.png（54×30 的一圈
     *   冰柱），AddChild 到 character.spriteGroup；Exit() 时
     *   SetBuffVisualVisible(false) 再补一个 15 秒 IceSpeedDown。
     * v95 的冰壳是固定世界高度（宽 ≈94），普通僵尸脚宽只有 0.5×身高，
     *   小鬼更窄 —— 画面上冰壳宽出 1.3~2.3 倍（用户 2026-11-06 反馈）。
     * v100：改成逐僵尸实测的脚宽（zombie_trap_sizes.h，脚线以上 22% 站高
     *   的不透明跨度 ×1.05），中心对准脚部中心 —— 与僵尸同宽、居中。 */
    if (z->freeze <= 0.0f &&
        (z->dying || !z->night_frozen)) return;
    Sprite *s = spr(S_ICETRAP);
    if (!s || !s->tex || s->w <= 0 || s->h <= 0) return;
    /* v100：优先用逐僵尸实测的脚宽（zombie_trap_sizes.h），冰壳宽 = 脚宽 ×1.05，
     * 中心对准脚部中心（out_dx）；被魅惑镜像时偏移取反。
     * 车类 / UFO 等没有精灵条，退回「渲染高 × 0.56」。 */
    float ww = 0.0f, hh = 0.0f, off = 0.0f;
    if (!zombie_sprite_trap_box(z->type, zh, &ww, &off)) {
        ice_trap_size(zh, &ww, &hh);
    }
    if (ww < ICETRAP_MIN_W) ww = ICETRAP_MIN_W;
    hh = ww * (ICETRAP_ART_H / ICETRAP_ART_W);
    if (mirrored) off = -off;
    float cx = z->x + dx + off;
    float top = foot + zh * ICETRAP_SINK_COEF - hh;
    vita2d_draw_texture_part_scale(s->tex, cx - ww * 0.5f, top,
                                   0.0f, 0.0f, (float)s->w, (float)s->h,
                                   ww / (float)s->w, hh / (float)s->h);
}

/* v192：水面泡沫带（原作 Character/Zombie/WaterLine，4 帧循环）。
 *
 * 它是「水面」的视觉交代：本工程把水下部分**裁掉**（见 draw_one_zombie 的
 * pool_clip），裁剪边是个硬边，必须有一条白色泡沫压在上面，否则看起来
 * 像「人被截断了」。原作 ZombieWaterLine.scn：offset(-28,10)、timeScale 0.5
 * —— 泡沫带的动画只跑一半速度，这里照抄。
 *
 * 位置：以水面（该行脚线）为基准**垂直居中**。原作节点是挂在僵尸身上的
 * 子节点，具体挂点由 WaterInteractionComponent 的 _waterLineSpritePath 决定、
 * 导出场景里没有这个节点（只有 .remap），所以取「贴着水面居中」这个最稳的口径。
 */
static void draw_water_line(float cx, float water_y, float anim_t) {
    int frame = (int)(anim_t * 30.0f * WATERLINE_TIME_SCALE);
    frame %= WATERLINE_FRAMES;
    if (frame < 0) frame += WATERLINE_FRAMES;
    int local = 0, cnt = 0;
    vita2d_texture *t = png_sprite_page("effects/pool/waterline.png",
                                        WATERLINE_FRAMES, frame, &local, &cnt);
    if (!t || cnt <= 0) return;
    float cw = WATERLINE_W, ch = WATERLINE_H;
    /* 带宽 62、高 18 美术像素；内容占 y1..16，居中后上边抬高 2px，
     * 让泡沫主体正好压在裁剪线上。v193f：横向 +12px（实战对位）。 */
    float w = S(cw), h = S(ch);
    vita2d_draw_texture_part_scale(t, cx + WATERLINE_DX - w * 0.5f,
                                   water_y - h * 0.5f + S(2.0f),
                                   (float)local * cw, 0.0f, cw, ch,
                                   S(1.0f), S(1.0f));
}

static void draw_zombie_parts(const Zombie *z) {
    /* v62：断肢碎片（头 / 胳膊）绘制。
     * 物理更新在 zombie_update_parts 里已经推进（死亡态也推进），
     * 这里把「还在飞 / 落地滚」的碎片画出来；落地后按 prt_t 淡出。
     * 之前只做了物理没接绘制，碎片等于白飞，这是 v62 遗留 bug。 */
    for (int k = 0; k < 2; k++) {
        if (!z->prt_live[k]) continue;
        int alpha = 255;
        if (z->prt_live[k] == 2) {
            float t = z->prt_t[k];
            if (t >= 1.2f) continue;
            alpha = (int)(255.0f * (1.0f - t / 1.2f));
            if (alpha < 0) alpha = 0;
        }
        draw_zombie_part_ex(z->type, k, z->prt_x[k], z->prt_y[k],
                            z->prt_scl[k], z->prt_rot[k], alpha,
                            z->prt_visual[k]);
    }

}

/* v86：舞王伴舞「从地里钻出来」。
 *
 * 原作 ZombieBackup.res 只有 ArmRise / Walk 两个 clip，没有独立的 Rise 帧动画；
 * 出土是 RiseComponent 做的：精灵先沉在地面线以下，再按 1.5s tween 顶上来，
 * 上面盖一层地面遮罩只露地面以上的部分。参数见 orig/td_dancer.h：
 *   riseEase = EASE_OUT / riseTransition = TRANS_BACK / duration = 1.5
 * 移植侧没有节点遮罩，用等价做法：把整只僵尸（含护甲层、前景层，它们都在
 * draw_zombie_body 内部连着画）下沉 (1-rise)*h，再用 vita2d 全局裁剪把
 * y > 地面线 的部分切掉。不改 zombie_sprite.c 的绘制签名，也不碰逻辑层。 */
static float dancer_rise_ease(float t) {
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    /* easeOutBack = TRANS_BACK 的过冲：冒出地面时轻轻一弹 */
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    float u = t - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
}

static void draw_zombie_rise(const Zombie *z, int frame, float h, float foot,
                             const ZombieVisualDecision *pose, int slot) {
    /* v161：rise_t 不一定等于伴舞时长 —— v87 友军僵尸用 Rise(2.5)，
     * WallnutZ 死亡巨人用 0.5s 缩放登场。超出 1.5s 的部分当作「还埋在
     * 土里」的等待期钳住，等降到 1.5s 内再开始顶上来，避免 t 为负时
     * dancer_rise_ease 钳到 0 让整只僵尸凭空隐身更久。 */
    float remain = z->rise_t;
    if (remain > TD_DANCER_RISE_SEC) remain = TD_DANCER_RISE_SEC;
    if (remain < 0.0f) remain = 0.0f;
    float t = 1.0f - remain / TD_DANCER_RISE_SEC;
    float rise = dancer_rise_ease(t);
    float elapsed = TD_DANCER_RISE_SEC - remain;

    /* 裁剪是全局状态，用完必须完整恢复，不能影响同帧其它僵尸/植物/UI。 */
    int was_on = vita2d_get_clipping_enabled();
    int ox0 = 0, oy0 = 0, ox1 = SCREEN_W, oy1 = SCREEN_H;
    if (was_on) vita2d_get_clip_rectangle(&ox0, &oy0, &ox1, &oy1);

    vita2d_enable_clipping();
    vita2d_set_clip_rectangle((int)(z->x - h * 1.5f), (int)(foot - h * 2.0f),
                              (int)(z->x + h * 1.5f), (int)foot);
    draw_zombie_body(z, frame, h, foot + (1.0f - rise) * h, pose, 0.0f, slot, 0);

    if (was_on) vita2d_set_clip_rectangle(ox0, oy0, ox1, oy1);
    else vita2d_disable_clipping();

    /* 破土口的原作尘土帧（tools/extract_rise_dirt.py 烘焙，非自绘占位） */
    rise_dirt_draw(z->x, foot, h * 1.05f, h * 0.35f, elapsed);
}

/* v199：灰烬死亡第 ② 段 —— ashScene 一次性动画。
 *
 * 原作 TowerDefenseManager.CreateCharacterAshEffect() 在角色的
 * GetLogicalGlobalPosition(sprite) 处实例化 ashScene，Scale 跟角色一致，
 * 播 "Idle" 一次：焦黑身体 -> 身体塌成灰堆 -> 只剩脑袋 -> 脑袋掉下来。
 * 灰烬使用自己的舞台尺寸。角色的装备与走路画布不会参与缩放；
 * 实例的额外缩放仍与角色同步。
 *
 * 页缓存按帧切页，与 portal_art / vase_art 同一套 png_sprite_page()。 */
static void draw_zombie_ash_anim(const Zombie *z, float cx, float foot) {
    const ZAshClip *c = zombie_ash_clip_for(z->ash_scene, z->ash_no_axe);
    if (!c) return;
    float t = z->ash_t - ASH_BLACK_SEC;
    if (t < 0.0f) t = 0.0f;
    int frame = zombie_ash_anim_frame(c, t);
    int local = 0, count = 0;
    vita2d_texture *tex = png_sprite_page(c->file, c->frames, frame, &local, &count);
    if (!tex || count <= 0) return;
    int fw = vita2d_texture_get_width(tex) / count;
    int fh = vita2d_texture_get_height(tex);
    if (fw <= 0 || fh <= 0 || c->cell_w <= 0.0f || c->cell_h <= 0.0f) return;

    float visual_scale = z->visual_scale > 0.0f ? z->visual_scale : 1.0f;
    float dw = S(c->stage_w) * visual_scale;
    float dh = S(c->stage_h) * visual_scale;
    float left = cx - c->ref_cx * dw / c->cell_w;
    float top = foot - c->foot_y * dh / c->cell_h;
    vita2d_draw_texture_part_tint_scale_rotate(
        tex, left + dw * 0.5f, top + dh * 0.5f,
        (float)(local * fw), 0.0f, (float)fw, (float)fh,
        dw / fw, dh / fh, 0.0f, RGBA8(255, 255, 255, 255));
}

/* T37: the Bungee cargo is drawn before the zombie body, including while
 * rising/ash handling may return early. It never changes plant occupancy. */
static void draw_zombie_bungee_cargo(const Zombie *z, float foot) {
    if ((z->zbh & TD_ZBF_BUNGEE) && z->bungi_plant > 0) {
        const TowerDefensePlantRow *pd = pdef(z->bungi_plant);
        const PlantVisualSize *vs = plant_visual_size(pd->saveName);
        float ph = S(vs ? vs->canvas_h : 70.0f);
        float vh = vs ? vs->world_h : 70.0f;
        float px = z->x + S(vs ? vs->dx : 0.0f);
        if (!plant_sprite_draw(pd->saveName, px, foot, ph, 0.0f, 0, 0.0f))
            draw_plant_at(pd->ax, pd->ay, pd->aw, pd->ah, px, foot, S(vh));
    }
}

/* Water clipping is a temporary vita2d state scope, NOT an entity state.
 * The overlay ice/burn still draws inside the clip; the foam/waterline
 * draws after restoring the caller's clipping settings. */
typedef struct {
    int active, was_on;
    int x0, y0, x1, y1;
    float water_y;
} ZombiePoolClip;

static ZombiePoolClip zombie_pool_clip_begin(const Game *w, const Zombie *z,
                                             int row, float h, float foot) {
    ZombiePoolClip clip = {0};
    clip.x1 = SCREEN_W;
    clip.y1 = SCREEN_H;
    /* The unmounted part of the jump crosses the waterline before the
     * simulation applies its landing step. Clip the tail, not the vault. */
    int landing=z->dolphin_jt>0.f && z->dolphin_jt<=8.f/12.f && zombie_is_dolphi_sn(z);
    if (battle_zombie_touches_water(z) && (z->pool_sink > 0.5f || landing)) {
        clip.water_y = zombie_ground_line(w, z, row);
        int top = (int)(foot - h * 1.5f);
        int bot = (int)clip.water_y;
        if (top < 0) top = 0;
        if (bot > SCREEN_H) bot = SCREEN_H;
        if (bot > top) {
            clip.was_on = vita2d_get_clipping_enabled();
            if (clip.was_on)
                vita2d_get_clip_rectangle(&clip.x0, &clip.y0, &clip.x1, &clip.y1);
            vita2d_enable_clipping();
            vita2d_set_clip_rectangle(0, top, SCREEN_W, bot);
            clip.active = 1;
        }
    }
    return clip;
}

static void zombie_pool_clip_end(const Zombie *z, float dx,
                                 const ZombiePoolClip *clip) {
    if (!clip->active) return;
    if (clip->was_on)
        vita2d_set_clip_rectangle(clip->x0, clip->y0, clip->x1, clip->y1);
    else
        vita2d_disable_clipping();
    /* The foam must sit over the surface, not be clipped by it. */
    if (z->pool_sink > 0.5f)
        draw_water_line(z->x + dx + zombie_pool_overlay_dx(z), clip->water_y, z->anim);
}

static void draw_one_zombie(const Game *w, const Zombie *z, int row) {
    const TowerDefenseZombieDef *zd = zdef(z);
    int frame = (int)(z->anim * 14.0f) % 32;
    /* v129 Vampire.tres：ZombieVampire visualScaleMultiplier=1.2。
     * 原作改的是 transformPoint.Scale，只影响外观，碰撞/索敌尺寸不变。 */
    float h = zombie_render_height(z, zd) * (z->visual_scale > 0.0f ? z->visual_scale : 1.0f);
    float foot = zombie_render_foot(w, z, row);
    if (!z->morph_done && !strcmp(zd->name, "ZombieMagicYeti")) h *= 0.6f;
    if (!strcmp(zd->name, "ZombieGargantuarArmed") ||
        !strcmp(zd->name, "ZombieGargantuarRedEyesArmed") ||
        !strcmp(zd->name, "ZombieGargantuarGD"))
        foot += 30.0f;
    if (w->state == ST_PLAY && !z->dying && !level_is_invisible_zombie(g_level) &&
        z->x >= 0.0f && z->x <= SCREEN_W && foot > 0.0f && foot - h < SCREEN_H)
        almanac_note_zombie_visible(z->type, zd->name);
    ZombieVisualDecision pose = zombie_visual_decide(z);
    /* v82：被熏两段整身轻微左右摇晃；dx 同时传给本体 / buff / 血条，
     * 免得摇晃时血条和黄油留在原位。CHANGE 段 dx=0，专心走过去。 */
    float dx = garlic_wobble(&z->garlic) * S(3.0f);
    /* v156：完整视觉状态表按池槽索引，槽号由 Game* 与实体指针推出。 */
    int slot = (int)(z - w->zombies);
    /* v75：被偷的植物挂在绳下，随 bungi_z 一起升走。原作是把植物
     * Reparent 到 spriteGroup；这里按僵尸当前 foot 重画一株纯视觉精灵，
     * 它不占格子、不参与索敌/伤害/血量，只是跟着绳子飞出画面。 */
    draw_zombie_bungee_cargo(z, foot);
    /* v161：接上 v86 遗留的渲染接线。draw_zombie_rise() 自 v86 定义以来
     * 全仓没有调用点，于是 rise_t>0 的僵尸（舞王伴舞 / 友军召唤 /
     * 现在从墓碑里冒出来的）逻辑层原地不动，画面却仍是完整僵尸站在地面。
     * 现在统一走「沉在地面线以下 + 裁剪只露地面以上 + 破口尘土帧」。
     * 出土期间角色还在土里，血条 / 冰壳 / 挂件不该浮在半空，画完即返回。 */
    if (z->rise_t > 0.0f) {
        draw_zombie_rise(z, frame, h, foot, &pose, slot);
        return;
    }
    /* v199：灰烬死亡第 ② 段。这一段原作已经把角色本体销毁，只留下
     * ashScene 的一次性特效（ZIndex -= 6），所以这里本体、护甲、挂件、
     * 血条、断肢、加光遍全部不画，画完立即返回。
     * 第 ① 段（ash_t < ASH_BLACK_SEC）仍走下面的常规链路，由 tint 涂黑
     * + zombie_render_state() 冻在走路首帧完成「剪黑」。
     * 水中僵尸按原作 CreateCharacterAshEffect() 的 inWater 早退：不播
     * 化灰动画，第 ② 段直接空白（等同沉入水中消失）。 */
    if (z->ash_die && z->ash_t >= ASH_BLACK_SEC) {
        if (!battle_zombie_touches_water(z)) draw_zombie_ash_anim(z, z->x + dx, foot);
        return;
    }
    /* v192：泳池裁剪。水面 = 该行的脚线（zombie_ground_line）。
     *
     * 原作 Zombie::Draw 在池里设
     *     mClipHeight = -mAltitude - 7 + (10 - 10*mScaleZombie) [+7 吃]
     * 再按 `SetClipRect(x-200, imageTop+bodyY-78, 520, 191 - mClipHeight)`
     * 裁掉下方 —— 把 191 与 -78 这两个常数代回去，裁剪线正好落在
     * 「下沉前的脚线」上，也就是水面。所以水下部分是被**裁掉**的，
     * 不是用水色盖的。（这也是为什么只做下沉会像「站在池底」。）
     *
     * 只在真正沉下去（sink>0.5）之后开裁剪：刚踏进水里 sink≈0 时不开，
     * 免得出现「脚还在岸上就被切掉」的硬边。
     */
    ZombiePoolClip pool_clip = zombie_pool_clip_begin(w, z, row, h, foot);
    /* v219：强减速（速度 ×0.5）的极弱蓝色辉光 —— 与植物强减速同一套：同一帧、
     * 同一 pose、放大 COLD_GLOW_SCALE、加法混合，画在本体**之前**，只有
     * silhouette 外缘渗出一圈蓝边。完全冻结时本体已经走了 FROZEN_TINT + 冰壳，
     * 这里不再叠蓝光，免得冻成一整块蓝冰。 */
    if (z->slow > 0.0f && z->freeze <= 0.0f && !z->ash_die) {
        float gh = h * COLD_GLOW_SCALE;
        float gf = foot + (gh - h) * 0.5f;   /* 以身体中心为锚放大 */
        vita2d_set_blend_mode_add(1);
        draw_zombie_body_aux(z, frame, gh, gf, &pose, dx, slot,
                             cold_add_tint(COLD_GLOW_LEVEL));
        vita2d_set_blend_mode_add(0);
    }
    draw_zombie_body(z, frame, h, foot, &pose, dx, slot, 0);
    /* 受击闪亮 / 产阳光前导辉光：紧接着用同一帧、同一 pose 再画一遍，
     * 加法混合。放在本体之后、冰壳 / 火焰 / 血条 / 断肢之前 —— 原版
     * Zombie.cpp:6032 也只给 body reanim 上 DRAWMODE_ADDITIVE，
     * 挂件不跟着发亮。（破土中的僵尸走 draw_zombie_rise 提前返回，
     * 那段带全局裁剪，不额外叠混合模式。）
     * v190：向日葵僵尸产阳光前会先渐亮（原作 ProduceComponent 的
     * glowLeadTime，植物侧 v167 已接 sun_glow_t）。暖黄加光与中性灰
     * 受击闪亮取较亮的一层，不互相叠加；复用同一 pose / 同一张精灵页，
     * 所以「亮起来」不会有任何位置偏移。 */
    float zflash_level = hit_flash_level(z->hit_flash_t);
    float zsun_level = SUN_GLOW_BODY * sun_glow_phase_value(z->sun_glow_t);
    unsigned int zglow = (zsun_level > zflash_level)
                       ? warm_add_tint(zsun_level) : gray_add_tint(zflash_level);
    if (zglow) {
        vita2d_set_blend_mode_add(1);
        draw_zombie_body_aux(z, frame, h, foot, &pose, dx, slot, zglow);
        vita2d_set_blend_mode_add(0);
    }
    /* v88：压扁的尸体不该再挂血条 / 黄油 / 断肢。
     * 冰壳与挂身火焰属于「贴着身体」的图层，必须在裁剪区内画 ——
     * 水下的冰柱/火焰本来就不该露出来。 */
    if (!z->squashed) {
        /* v95：完全冻结的冰壳画在本体之后 —— 冰柱要「包住」小腿。
         * v100：尺寸随本僵尸的渲染高 h 走（见 battle_ice.h 的 ice_trap_size）。 */
        draw_icetrap(z, foot, dx, h,
                     (z->dig_reversed && z->dig == 2) || z->hypno);
        /* v94：燃烧中的挂身火焰画在本体之上、血条之下（原作粒子是挂在
         * 角色节点下的子节点，层级也在本体之上）。 */
        draw_burn_flame(z, foot, dx);
    }
    zombie_pool_clip_end(z, dx, &pool_clip);
    if (z->squashed) return;
    draw_zombie_buffs(z, zd, h, foot, dx);
    draw_zombie_health(z, zd, h, foot, dx);
    draw_zombie_parts(z);
}

/* v82「被熏到了」演出层 --------------------------------------------------
 * 原作 GarlicComponent.ApplyGrossoutVisual() 把 Zombie_head.png 换成
 * ZombieHeadGrossout.png（uid://bbidqxovk4j7y，绿脸吐舌），并关掉
 * garlicFliters；pck 里还有 GarlicSplats 粒子。
 * v137 起头部换层由 draw_zombie_sprite 的分层渲染器完成（__nohead 底图
 * + __head_grossout 头层，同 cell 同帧序），这里只保留：
 *   - 从大蒜格飘向僵尸的 5 团软椭圆臭气（复用 shadow.png 染绿，
 *     不新增粒子系统 / 不新增美术资源）；
 *   - GROSSOUT 段整身淡绿雾。
 * 早期版本在这里单独叠画一张绿脸，会同时出现两个脑袋且位置不对。
 * 每行在本行角色之后、弹丸之前绘制：臭气盖得住
 * 僵尸、又不会盖住子弹和 UI。位移本身由 zombie_render_foot() 插值。
 */
static void draw_tint_center(Sprite *s, float cx, float cy, float h,
                             unsigned int tint) {
    if (!s || !s->tex || s->h <= 0) return;
    float sc = h / (float)s->h;
    float w  = (float)s->w * sc;
    draw_sprite_tint(s, cx - w * 0.5f, cy - h * 0.5f, h, 0, tint);
}

static int zombie_depth_row(const Game *world, const Zombie *z) {
    if (z->garlic.phase == GARLIC_PHASE_CHANGE || z->boss_action == 2)
        return render_row_at_ground(world, z->x, zombie_ground_line(world, z, z->row));
    return z->row;
}

/* 本体原本先按逻辑行、再按槽号排，跨行时用脚线决定画在哪一行。
 * 蒜雾却始终只按槽号排。两条链分别逆序头插，不能合并排序，否则
 * 换行中途同屏的僵尸/蒜雾会交换遮挡。只保存当帧的槽号，不跨帧复用。 */
typedef struct {
    int16_t first[GRID_MAX_ROWS], next[ZOMBIE_COUNT];
} ZombieDrawRows;
_Static_assert(ZOMBIE_COUNT <= INT16_MAX, "zombie draw slot index too small");

static void build_zombie_draw_rows(const Game *world, ZombieDrawRows *body,
                                   ZombieDrawRows *garlic) {
    for (int r = 0; r < GRID_MAX_ROWS; ++r) body->first[r] = garlic->first[r] = -1;
    int order[ZOMBIE_COUNT];
    int count = battle_zombie_draw_order(world->zombies, world->rows, order);
    for (int j = count - 1; j >= 0; --j) {
        int i = order[j];
        int r = zombie_depth_row(world, &world->zombies[i]);
        if ((unsigned)r >= GRID_MAX_ROWS || r >= world->rows) continue;
        body->next[i] = body->first[r];
        body->first[r] = (int16_t)i;
    }
    for (int i = ZOMBIE_COUNT - 1; i >= 0; --i) {
        const Zombie *z = &world->zombies[i];
        if (!z->used || !garlic_active(&z->garlic) || garlic_biting(&z->garlic)) continue;
        if (z->ash_die && z->ash_t >= ASH_BLACK_SEC) continue;
        int r = zombie_depth_row(world, z);
        if ((unsigned)r >= GRID_MAX_ROWS || r >= world->rows) continue;
        garlic->next[i] = garlic->first[r];
        garlic->first[r] = (int16_t)i;
    }
}

static void draw_zombie_row(const Game *world, int row, const ZombieDrawRows *body) {
    for (int i = body->first[row]; i >= 0; i = body->next[i]) {
        const Zombie *z = &world->zombies[i];
        draw_one_zombie(world, z, z->row);
    }
}

static void draw_garlic_effects(const Game *world, int row, const ZombieDrawRows *garlic) {
    if (garlic->first[row] < 0) return;
    Sprite *puff = spr(S_SHADOW);   /* 96x48 软边椭圆，染绿就是蒜味云 */
    if (!puff || !puff->tex) return;
    for (int i = garlic->first[row]; i >= 0; i = garlic->next[i]) {
        const Zombie *z = &world->zombies[i];
        const TowerDefenseZombieDef *zd = zdef(z);
        float h    = zombie_render_height(z, zd);
        float foot = zombie_render_foot(world, z, z->row);
        float cx   = z->x + garlic_wobble(&z->garlic) * S(3.0f);
        float sx   = cell_cx(z->garlic.src_col);
        float sy   = cell_bottom(z->garlic.src_row) - S(34.0f);
        float t    = garlic_elapsed(&z->garlic);
        /* CHANGE 段臭气随「走过去」逐渐散掉 */
        float tail = (z->garlic.phase == GARLIC_PHASE_CHANGE)
                   ? garlic_progress(&z->garlic) : 0.0f;
        for (int k = 0; k < 5; ++k) {
            float u = t * 1.15f - (float)k * 0.17f;
            if (u < 0.0f || u > 1.7f) continue;
            float travel = (u < 1.0f) ? u : 1.0f;
            float fade   = (u < 1.0f) ? 1.0f : (1.0f - (u - 1.0f) / 0.7f);
            fade *= 1.0f - tail * 0.85f;
            if (fade <= 0.0f) continue;
            float px = sx + (cx - sx) * travel * 0.9f
                     + ((k & 1) ? S(8.0f) : -S(7.0f)) * (1.0f - travel * 0.5f);
            float py = sy - S(30.0f) * travel - S(12.0f) * u
                     + ((k & 1) ? -S(5.0f) : S(4.0f));
            int a = (int)(150.0f * fade);
            if (a > 190) a = 190;
            if (a <= 0) continue;
            draw_tint_center(puff, px, py, S(24.0f + 12.0f * travel),
                             RGBA8(145, 215, 100, a));
        }
        if (z->garlic.phase == GARLIC_PHASE_GROSSOUT) {
            /* v137：绿脸不再在这里另画一层。原先是「在脑袋上再叠一个脑袋」，
             * 表现为同时两个头且位置不对。现在由 draw_zombie_sprite 走
             * __nohead + __head_grossout 分层路径，逐帧图层自带仿射，
             * 与身体精确对位，且掉头碎片也跟随同一版本。 */
            draw_tint_center(puff, cx, foot - h * 0.55f, S(96.0f),
                             RGBA8(135, 205, 95, 60));
        }
    }
}

/* v159：两种火豌豆各有独立动画，按**弹种整名**选择素材，不再用 strstr 混画。
 *   FirePea  —— 向日葵女王发射的追踪火球（橙红圆核 + 橙色火舌，FirePeaS.res）；
 *   FirePeaS —— 普通豌豆经过火焰点燃后的火豌豆（焦黑核 + 黄色火星，
 *               FirePea.res，原作 hitTargetEventList 挂 BuffBurn / BuffRedHeat /
 *               同格溅射）。
 * v196：上面这两句的贴图归属按维护者 2026-11-10 实机核对对调过（v159~v195
 * 写反了），只换美术，弹种名 / 伤害 / 命中效果一律没动。
 * ⚠ 别按 .res 名字改回去：原作注册表里名字与美术是**交叉**的 ——
 *   QueenSunFlower 开火组件的 projectileName = "FirePea"、FirePea.tres 的
 *   projectileScene 也指向 FirePea/FirePea.tscn，但实机女王打出来的是橙红核。
 *   维护者二次确认「女王 = 橙红圆核」，以实际观感为准（详见
 *   tools/bake_fire_effects.py 顶部同一条注释）。
 * IceFirePea 名字里也含 "FirePea"，但它走自己那格染成冰蓝的图元，必须排除。 */
static int projectile_uses_fire_pea_art(const char *name) {
    return name && !strstr(name, "IceFire") &&
           (!strcmp(name, "FirePea") || !strcmp(name, "FirePeaS"));
}

/* 弹种 -> 横条精灵。两套素材若要互换，只改这一行映射即可。 */
static int fire_pea_art_sprite(const char *name) {
    return !strcmp(name, "FirePea") ? S_FIRE_PEA_QUEEN : S_FIRE_PEA;
}

/* Render-only projectile dispatch. One Bullet is evaluated as a single
 * ordered visual unit; early return corresponds exactly to the old outer
 * loop 'continue', while inner trail/ring loops keep their own continues. */
/* The magnetic projectile adds its trail/rings/core before the ordinary
 * projectile sprite. Preserve add-blend toggles and all intermediate draws. */
static void draw_projectile_magnet_fx(const Bullet *b,
                                      const TowerDefenseProjectileRow *pj) {
            if (b->mag_lob && pj && pj->aw > 0) {
                Sprite *atlas = spr(S_PROJ_ATLAS);
                float vx = b->vx, vy = b->vy;
                float vlen = sqrtf(vx * vx + vy * vy);
                if (atlas && atlas->tex && (b->mag_phase == 0 || b->mag_phase == 2) &&
                    vlen > S(20.0f)) {
                    float h0 = S((float)pj->oh * PROJ_VIS_SCALE);
                    float sc = h0 / (float)pj->ah;
                    float ang = atan2f(vy, vx);
                    for (int t = 1; t <= 4; ++t) {
                        float f = (float)t;
                        float bx = b->x - vx / vlen * S(12.0f) * f;
                        float by = b->y - vy / vlen * S(12.0f) * f;
                        float k = 1.0f - f * 0.19f;
                        unsigned int tint = gray_add_tint(96.0f * k);
                        if (!tint) continue;
                        vita2d_set_blend_mode_add(1);
                        vita2d_draw_texture_part_tint_scale_rotate(
                            atlas->tex, bx, by,
                            (float)pj->ax, (float)pj->ay, (float)pj->aw, (float)pj->ah,
                            sc * k, sc * k, ang, tint);
                        vita2d_set_blend_mode_add(0);
                    }
                }
                if (b->mag_phase == 1) {
                    /* 蓄磁：0.14 秒内两圈光环外扩，越外越淡。 */
                    float u = b->mag_t / MAG_HOLD_SEC;
                    for (int r = 0; r < 2; ++r) {
                        float k = u - (float)r * 0.34f;
                        if (k <= 0.0f || k >= 1.0f) continue;
                        int a = (int)(120.0f * (1.0f - k));
                        if (a <= 0) continue;
                        vita2d_draw_fill_circle(b->x, b->y, S(16.0f + 44.0f * k),
                                                RGBA8(120, 190, 255, a));
                    }
                } else if (b->mag_phase == 2) {
                    /* 冲刺：磁力核脉动（约 6.4Hz），亮度跟着速度走。 */
                    float sp = sqrtf(vx * vx + vy * vy) / S(MAG_DASH_MAX_W);
                    if (sp > 1.0f) sp = 1.0f;
                    float pulse = 0.55f + 0.45f * sinf(b->mag_t * 40.0f);
                    int a = (int)(70.0f + 90.0f * sp * pulse);
                    vita2d_draw_fill_circle(b->x, b->y, S(8.0f) * (0.7f + 0.5f * pulse),
                                            RGBA8(160, 215, 255, a));
                }
            }
}

/* Atlas scale/tint and additive overlays are a separate rendering unit.
 * Sprite queries stay in the same draw phase; never mutate Bullet state. */
static void draw_projectile_atlas(const Bullet *b,
                                  const TowerDefenseProjectileRow *pj) {
            if (pj && pj->aw > 0) {
                /* 原作弹种按原生像素 1:1 绘制（世界坐标即原图像素），
                 * 这里用 ow/oh 而不是写死高度，否则大图元（西瓜/玉米）
                 * 会被放大、小图元（豌豆）也会失真。
                 *
                 * PROJ_VIS_SCALE 是最后一道「观感系数」：按用户给的公式
                 *   原作屏幕像素 × PSV 屏高 / 杂交版 viewport 高
                 * 严格算下来是 24 × 544/600 = 21.8 px，正是 S(oh) 的结果
                 * （杂交版 project.binary 实测 viewport_width=1080、
                 *  viewport_height=600，PSV 960×544，纵向比 0.9067
                 *  与我们 WORLD_SCALE 完全一致，横向 960/1080=0.889 只差 2%）。
                 * 也就是说公式本身已经落实，收这一档纯粹是实机观感 ——
                 * 胶囊屏上 22px 的亮绿色实心圆比 PC 上同样占比的一颗显眼，
                 * 用户反馈「还是大了一点」。取 0.8 后豌豆 19.2 世界单位
                 * （约 0.24 格宽，接近 PvZ2 原作的观感比例）。
                 * 只影响绘制，不影响碰撞（原作 projectile size 默认 28）。 */
                float h = S((float)pj->oh * PROJ_VIS_SCALE);
                /* v209：小猫向日葵的小阳光贴图缩到 50%（维护者 2026-11-11）。
                 * 只缩 b->mote 这一种；Sun 图元还供真正的阳光 / 阳光弹使用，
                 * 它们必须保持原尺寸，所以改的是这里的局部变量而不是 pj->oh。 */
                if (b->mote) {
                    h *= CAT_MOTE_ART_SCALE;
                    if (pj->name && !strcmp(pj->name, "SunSpore"))
                        h *= SUN_SPORE_ART_SCALE;   /* v296 阳光孢子图元尺寸归一 */
                }
                if (b->half_art) h *= MELONNUT_ART_SCALE;
                /* v312：钻石种子的钻石弹再收一档（见 DIAMOND_ART_SCALE）。 */
                if (pj->name && !strcmp(pj->name, "CoinDiamond"))
                    h *= DIAMOND_ART_SCALE;
                /* v314：精灵孢子弹出膛放大 0→1（0.25s）。life 是「剩余秒数」，
                 * 见 ELF_SPORE_GROW_SEC 处的说明。留 0.08 的下限，纯粹是为了
                 * 别让 h 变成 0 后 draw_proj_rotated 算出零尺寸。 */
                if (pj->name && !strcmp(pj->name, "PuffShroomElfPuff")) {
                    float grow = (ELF_SPORE_LIFE - b->life) / ELF_SPORE_GROW_SEC;
                    if (grow < 0.08f) grow = 0.08f;
                    if (grow > 1.0f) grow = 1.0f;
                    h *= grow;
                }
                /* v217：传送猫尾草淡入淡出。draw_proj_rotated() 内部把 tint
                 * 写死成 alpha=255，不能改它（会影响所有弹种），所以这一档
                 * 直接用同一张 proj_atlas / 同样的缩放与角度画一遍，只换 alpha。 */
                if (b->tp && b->tp_alpha < 1.0f) {
                    int a = (int)(255.0f * b->tp_alpha + 0.5f);
                    Sprite *patlas = spr(S_PROJ_ATLAS);
                    if (a > 0 && patlas && patlas->tex) {
                        float sc = h / (float)pj->ah;
                        vita2d_draw_texture_part_tint_scale_rotate(
                            patlas->tex, b->x, b->y,
                            (float)pj->ax, (float)pj->ay, (float)pj->aw, (float)pj->ah,
                            sc, sc, battle_projectile_visual_angle(b),
                            RGBA8(255, 255, 255, a));
                    }
                } else {
                    draw_proj_rotated(pj->ax, pj->ay, pj->aw, pj->ah, b->x, b->y, h,
                                      battle_projectile_visual_angle(b));
                }
                /* v194：暴击坚果弹闪烁 —— 复用 v143「选中/铲子高光」那套
                 * 「同一张精灵再画一遍 + 加法混合」的口径（灰阶 0..128），
                 * 只是把常亮换成约 6Hz 的呼吸闪烁。只叠在弹丸自身像素上，
                 * 不会往格子里盖矩形。 */
                if (b->nutpult_crit) {
                    float k = 0.5f - 0.5f * cosf(b->nutpult_t * 37.6991f);
                    unsigned int tint = gray_add_tint(SHOVEL_HI_LEVEL * (0.15f + 0.85f * k));
                    Sprite *atlas = spr(S_PROJ_ATLAS);
                    if (tint && atlas && atlas->tex) {
                        float sc = h / (float)pj->ah;
                        vita2d_set_blend_mode_add(1);
                        vita2d_draw_texture_part_tint_scale_rotate(
                            atlas->tex, b->x, b->y,
                            (float)pj->ax, (float)pj->ay, (float)pj->aw, (float)pj->ah,
                            sc, sc, battle_projectile_visual_angle(b), tint);
                        vita2d_set_blend_mode_add(0);
                    }
                }
                /* v208：小猫向日葵的「小阳光」（Bullet.mote）——维护者要的
                 * 「轻轻闪烁」。复用上面暴击坚果弹那套「同精灵加法混合再画
                 * 一遍」，只是频率更慢（约 1.2Hz）幅度更小（0.10~0.55），
                 * 观感是呼吸式的微亮，不是闪爆。顺带按同一相位做 ±6% 的缩放
                 * 呼吸，让停在草里的一团小光真的"活"着。
                 * v209（2026-11-11）在此基础上补一层轻微辉光，见下。
                 * 只画像素，不动碰撞，也不生成任何池对象。 */
                if (b->mote) {
                    float k = 0.5f - 0.5f * cosf(b->mote_t * 7.5398f);
                    unsigned int mtint = gray_add_tint(SHOVEL_HI_LEVEL * (0.10f + 0.45f * k));
                    Sprite *matlas = spr(S_PROJ_ATLAS);
                    /* v209：轻微辉光（维护者 2026-11-11）。vita2d 是固定管线、
                     * 没有 fragment shader，所以不做 blur 后处理，而是三层同心
                     * 加法混合圆近似径向衰减：半径 1.00 / 0.66 / 0.40 递减，
                     * alpha 16→30 递增，叠在缩小后的阳光上就是一圈由内向外淡出
                     * 的暖光。强度与 1.2Hz 呼吸同相（k），最亮时外圈也才 28/255
                     * —— 刻意压到「轻微」，再亮就糊成一团白斑。 */
                    float gr = h * CAT_MOTE_GLOW_SCALE * (0.90f + 0.14f * k);
                    vita2d_set_blend_mode_add(1);
                    vita2d_draw_fill_circle(b->x, b->y, gr,
                                            RGBA8(255, 214, 126, (int)(16.0f + 12.0f * k)));
                    vita2d_draw_fill_circle(b->x, b->y, gr * 0.66f,
                                            RGBA8(255, 228, 158, (int)(22.0f + 16.0f * k)));
                    vita2d_draw_fill_circle(b->x, b->y, gr * 0.40f,
                                            RGBA8(255, 242, 200, (int)(30.0f + 20.0f * k)));
                    if (mtint && matlas && matlas->tex) {
                        float msc = h / (float)pj->ah * (1.0f + 0.06f * k);
                        vita2d_draw_texture_part_tint_scale_rotate(
                            matlas->tex, b->x, b->y,
                            (float)pj->ax, (float)pj->ay, (float)pj->aw, (float)pj->ah,
                            msc, msc, 0.0f, mtint);
                    }
                    vita2d_set_blend_mode_add(0);
                }
            }
}

static void draw_one_projectile(const Game *world, const Bullet *b) {
        if (b->boss_dave_missile) {
            vita2d_texture *missile = battle_render_assets_get(BART_JACK_MISSILE);
            if(missile){
                float angle=atan2f(b->vy,b->vx)-1.57079633f;
                vita2d_draw_texture_scale_rotate_hotspot(missile,b->x,b->y,S(0.8f),S(0.8f),angle,30.0f,51.5f);
            }
            return;
        }
        if(b->vehicle_projectile==1 || b->vehicle_projectile==3){
            vita2d_texture *ball=png_sprite_texture(b->vehicle_projectile==1?"effects/zombie_basketball.png":"effects/zombie_iceball.png",1);
            if(ball){float w=vita2d_texture_get_width(ball),h=vita2d_texture_get_height(ball);
                vita2d_draw_texture_scale_rotate_hotspot(ball,b->x,b->y,S(0.65f),S(0.65f),b->visual_rotation,w*0.5f,h*0.5f);
                return;
            }
        }
        if (b->boss_classic_ball) {
            int rise=b->boss_classic_ball_t<BOSS_BALL_FORM_SEC;
            int frames=rise?16:(b->boss_classic_ball==BOSS_BALL_FIRE?57:60);
            float t=rise?b->boss_classic_ball_t:b->boss_classic_ball_t-BOSS_BALL_FORM_SEC;
            int frame=(int)(t*12.0f);if(frame<0)frame=0;if(frame>=frames)frame%=frames;
            char path[96];snprintf(path,sizeof(path),"boss_ball/%s/%s.png",
                b->boss_classic_ball==BOSS_BALL_FIRE?"ItemFireball":"ItemIceball",rise?"Rise":"Roll");
            int local=0,pages=0;vita2d_texture *tex=png_sprite_page(path,frames,frame,&local,&pages);
            if(tex && pages>0){
                float w=(float)vita2d_texture_get_width(tex)/pages;
                float h=(float)vita2d_texture_get_height(tex), scale=S(0.8f);
                if (rise)
                    vita2d_draw_texture_part_scale(tex,b->x-w*scale*0.5f,b->y-h*scale*0.5f,
                                                   local*w,0,w,h,scale,scale);
                else
                    vita2d_draw_texture_part_tint_scale_rotate(tex,b->x,b->y,local*w,0,w,h,
                                                               scale,scale,b->visual_rotation,0xFFFFFFFFu);
            }
            return;
        }
        {
            const TowerDefenseProjectileRow *pj =
                    (b->ptype > 0 && b->ptype < TD_PROJECTILE_COUNT)
                    ? &TD_PROJECTILES[b->ptype] : NULL;

            if(pj&&!strcmp(pj->name,"SpikeMagic")){
                vita2d_texture *magic = battle_render_assets_get(BART_SPIKE_MAGIC);
                if(magic){
                    unsigned fr=(unsigned)(world->t*SPIKE_MAGIC_FPS)%SPIKE_MAGIC_FRAMES;
                    float sx=(float)(fr%SPIKE_MAGIC_COLS)*SPIKE_MAGIC_W;
                    float sy=(float)(fr/SPIKE_MAGIC_COLS)*SPIKE_MAGIC_H;
                    float angle=battle_projectile_visual_angle(b);
                    vita2d_draw_texture_part_tint_scale_rotate(magic,b->x,b->y,sx,sy,
                        SPIKE_MAGIC_W,SPIKE_MAGIC_H,S(PROJ_VIS_SCALE),S(PROJ_VIS_SCALE),angle,0xffffffffu);
                    return;
                }
            }
            /* v196：磁力玉米投手的弹 —— 「强磁力」全靠这一段视觉撑起来：
             *   · 拖影：沿速度反方向抽 4 段同图元、越来越小越淡（加法混合），
             *     体现「被拽着高速前进」而不是自由落体；
             *   · 蓄磁环：顶点悬停时两圈由内向外扩的淡蓝光环；
             *   · 磁力核：冲刺段弹体中心一颗高频脉动的亮蓝点。
             * 只画像素，不生成任何池对象，也不改碰撞。 */
            draw_projectile_magnet_fx(b, pj);

            /* v92 火豌豆弹丸：原作是 25 帧 / 12fps 的 Adobe Animate 动画
             * （红橙色豌豆核心 + 向后拖的火舌 + 三点火星），pck 里没有静态
             * PNG。旧实现用 tools/gen_fire_projectiles.py 把普通绿豌豆按
             * 火焰色阶重映射，形状根本不对（用户 2026-11-05 报「素材有问题」）。
             * 现在直接播 bake_fire_effects.py 从两套 .res 分别烘的横条：
             *   · 帧序按**飞行距离**推进 —— 原作 12fps 期间弹丸约飞 34 原像素，
             *     与按时间播放等价，还省掉给 Bullet 加 age 字段；
             *   · 高度取 40.6：精灵里实心火球只占帧高的 26/44（0.591，
             *     FirePea/FirePeaS 两套逐帧实测相同）。旧值 27 时火球只有
             *     16 世界单位，而普通豌豆在 PROJ_VIS_SCALE=1.0 后是 24
             *     （proj_atlas 的 Pea 格不透明内容满格 24x24）——注释里的
             *     「19.2px 齐平」是 0.8 旧系数时代的结论，早已失效，
             *     2026-11-09 用户实机反馈火焰豌豆明显偏小。40.6 = 24/0.591，
             *     两种火豌豆共用本调用，一处改完两种一起放大到与普通豌豆
             *     一致；豌豆核心、拖尾按比例外扩，支点仍是精灵中心不甩尾。 */
            /* v285：骄阳仙人掌的骄阳尖刺（维护者 2026-11-14 提供的
             * 337x176 单帧，native/assets/game/SunCactusSpike.png）。
             * 素材是「头朝右的锥形光刺」，支点在图心，和火豌豆一样按速度
             * 方位角旋转；零速（刚出膛/屏外悬停）退回射向。
             * 尺寸按 16 世界单位高：宽 = 16 × 337/176 ≈ 30.6，与原来共用
             * proj_atlas 的 WhiteFireSpike（29x16 图元）观感基本一致 ——
             * 只换美术，命中框仍是 pb_shot 给的 hit_radius。
             * 必须排在火豌豆分支之前：WhiteFireSpike 不在
             * projectile_uses_fire_pea_art 名单里，但顺序保持一致更安全。 */
            if (pj && b->sunspike) {
                Sprite *sp = spr(S_PROJECTILE_SUNCACTUS);
                if (sp && sp->tex) {
                    float vx = b->vx, vy = b->vy;
                    float ang = (vx * vx + vy * vy > 1e-6f)
                        ? atan2f(vy, vx)
                        : ((b->dir < 0) ? 3.14159265f : 0.0f);
                    draw_sprite_rotated(sp, b->x, b->y, S(16.0f), ang);
                }
                return;
            }
            /* v214：骄阳豌豆射手的骄阳子弹 —— 用户提供的新贴图
             * （native/assets/game/SunFirePea.png，49x47 单帧）。
             * 用 b->sunfire 判定而不是弹种名：只有这一株会置它，所以
             * 不需要往 TD_PROJECTILES 塞新行、也不会影响别的用
             * WhiteFirePea 图元的植物。必须排在火豌豆分支**之前**，
             * 否则会被 projectile_uses_fire_pea_art 抢走。
             * v224：尺寸对齐普通豌豆（维护者 2026-11-12「调整成和普通豌豆
             * 一样」）。旧值 34 是当初拍的「稍大于一颗豌豆」，实机看明显
             * 大一圈。对齐不能直接写 24 —— 两张图的「实心内容占比」不同，
             * 得按实心球径折算：
             *   · 豌豆：proj_atlas 的 Pea 格 24x24，alpha>=128 的内容满格
             *     24x24（占比 1.00），绘制高度 S(24) → 球径就是 24。
             *   · 骄阳：49x47 的图里 alpha>=128 的内容只有 44x44（上下各
             *     留 1~3px 外圈光晕，占比 44/47 = 0.936）。
             * 要求实心球径也是 24，整图高度就得
             *   24 × 47/44 = 25.64
             * 直接写 24 会让实心部分只有 22.5，反而比豌豆小 6%，看着
             * 「火球比豌豆小」又是另一种不对。25.6 世界单位 ≈ 24px，
             * 两张贴图叠在一起时球径一致，光晕仍在球外多出一圈。 */
            if (pj && b->sunfire) {
                Sprite *sp = spr(S_PROJECTILE_SUNFIRE);
                if (sp && sp->tex) {
                    float vx = b->vx, vy = b->vy;
                    float ang = (vx * vx + vy * vy > 1e-6f)
                        ? atan2f(vy, vx)
                        : ((b->dir < 0) ? 3.14159265f : 0.0f);
                    draw_sprite_rotated(sp, b->x, b->y, S(25.6f), ang);
                }
                return;
            }
            if (pj && !b->butter && projectile_uses_fire_pea_art(pj->name)) {
                Sprite *sp = spr(fire_pea_art_sprite(pj->name));
                if (sp && sp->tex && sp->frames > 0) {
                    float traveled = fabsf(b->x - b->ox) + fabsf(b->y - b->oy);
                    int fr = (int)(traveled / S(34.0f));
                    /* v186：焰尾必须恒指向**运动方向的反方向**。素材是
                     * 「头朝右、焰尾朝左」的帧条，绕速度方位角旋转即可：
                     * 头朝 (vx,vy)，尾自然朝 -(vx,vy)。
                     *
                     * 旧实现取 battle_projectile_visual_angle()：那是追踪弹的
                     * 渐进瞄准角（dt*5 插值，起飞时仍是 0）或抛射弹的累计
                     * 自转，任意角齐射弹（b->angle=1）干脆恒为 0；只对
                     * dir<0 补 π。于是斜射 / 垂直射 / 女王环形弹的焰尾跟
                     * 实际飞行方向无关，看起来像固定朝左（用户 2026-11-10
                     * 报「没有自动变成负法向方向」）。
                     *
                     * 用速度向量还顺带覆盖了左射（atan2(0,-v)=π）和抛射
                     * 轨迹切线，不再需要按 dir / track 分情况。零速（刚生成
                     * 或屏外悬停）退回射向，避免 atan2(0,0) 乱指。 */
                    float vx = b->vx, vy = b->vy;
                    float ang = (vx * vx + vy * vy > 1e-6f)
                        ? atan2f(vy, vx)
                        : ((b->dir < 0) ? 3.14159265f : 0.0f);
                    draw_sprite_frame_rotated(sp, fr, b->x, b->y,
                                              S(40.6f*(b->boss_edgar_fireball?2.25f:1.0f)), ang);
                }
                return;
            }
            if (pj && (b->butter || !strcmp(pj->name, "Puff") || !strcmp(pj->name, "Gloom"))) {
                Sprite *sp = spr(b->butter ? S_PROJECTILE_BUTTER :
                                 !strcmp(pj->name, "Gloom") ? S_PROJECTILE_GLOOMPULT : S_PROJECTILE_PUFF);
                if (sp && sp->tex) draw_sprite_rotated(sp, b->x, b->y, S(sp->h),
                                                       battle_projectile_visual_angle(b));
                return;
            }
            draw_projectile_atlas(b, pj);
        }
}

static int projectile_render_row(const Game *world, const Bullet *b) {
    if (b->cannon_arc && b->cannon_arc_phase >= 2)
        return render_row_at_ground(world, b->x, b->target_y);
    if (b->row >= 0 && b->row < world->rows) return b->row;
    return render_row_at_ground(world, b->x, b->y);
}

/* Frame-local: geometry (including the cannon's landing row) can change even
 * without a spawn. A backwards pass + prepend keeps stable pool-slot order. */
typedef struct {
    int16_t first[GRID_MAX_ROWS], next[BULLET_COUNT];
} ProjectileDrawRows;
_Static_assert(BULLET_COUNT <= INT16_MAX, "projectile draw slot index too small");

static void build_projectile_draw_rows(const Game *world, ProjectileDrawRows *list) {
    for (int r = 0; r < GRID_MAX_ROWS; ++r) list->first[r] = -1;
    for (int i = BULLET_COUNT - 1; i >= 0; --i) {
        const Bullet *b = &world->bullets[i];
        if (!b->used) continue;
        int r = projectile_render_row(world, b);
        if ((unsigned)r >= GRID_MAX_ROWS || r >= world->rows) continue;
        list->next[i] = list->first[r];
        list->first[r] = (int16_t)i;
    }
}
static void draw_projectiles(const Game *world, int row, const ProjectileDrawRows *list) {
    for (int i = list->first[row]; i >= 0; i = list->next[i])
        draw_one_projectile(world, &world->bullets[i]);
}
/* v88：被砸扁的植物残影（原版 Plant::Squish 的 mSquished 表现）。
 * 植物死亡即出池，所以单独留纯视觉池；按脚底对齐、纵向压到 22%、
 * 横向拉回 1.35 倍原宽，配暗土色并随时间淡出。僵尸不需要这里——
 * 它死亡期间仍在池里，由 z->squashed 让 draw_one_zombie 直接压扁。 */
/* v313：压扁倍率。纵向 0.22 是原作 Squish() 的观感（一张薄饼），
 * 横向 1.0 = **保持原宽**：只压不缩，才是「被压扁」而不是「变小了」。
 * 旧版走图集立绘时横向要乘 1.35/0.22 才能补回宽度，现在直接用动画帧，
 * 只需要一个纵向系数。 */
#define SQUASH_SPLAT_Y 0.22f
#define SQUASH_SPLAT_X 1.0f

static void draw_squashes(const Game *world, int row) {
    for (int i = 0; i < SQUASH_POOL_MAX; ++i) {
        const SquashVisual *s = &world->squashes[i];
        if (s->h <= 0.0f || !s->is_plant || s->row != row) continue;
        float t = s->age / SQUASH_LIFE_SEC;
        if (t > 1.0f) t = 1.0f;
        int a = (int)(255.0f * (1.0f - t));
        if (a <= 0) continue;
        const TowerDefensePlantRow *pd = pdef(s->type);
        /* v313：用**死亡那一刻的那一帧**重画，纵向压扁，不做任何染色
         * （维护者 2026-11-15：「也不要加颜色遮罩」）。这里的白色 alpha
         * 只负责 0.9 秒淡出，乘 255/255/255 不改变像素颜色。
         * 帧参数全部来自 s->snap —— 三条时钟 + 状态 + 动作 + 朝向，
         * 与这张植物活着时最后一次绘制的输入完全一致。 */
        plant_sprite_draw_squashed(pd->saveName, s->snap.x, s->snap.fy, s->snap.h,
                                   s->snap.time, s->snap.action, s->snap.action_time,
                                   s->snap.gray, s->snap.facing, s->snap.state,
                                   s->snap.state_time,
                                   SQUASH_SPLAT_X, SQUASH_SPLAT_Y,
                                   RGBA8(255, 255, 255, a));
    }
}

#if DOOM_SHOW_ENABLE
/* ===== V174：核爆演出（可复用）=========================================
 * 一组四张贴图 = 一套核爆演出，换图就能给别的核弹类爆炸复用：
 *   base   471x85 = 3 帧 x 157x85 碗状云边（0.1s/帧循环）
 *   stem   136x229 蘑菇柱
 *   cloud  147x157 单朵云团
 *   text   200x200 拟声字（字形 bbox 14,48,186,129）
 *
 * 舞台坐标：原点 = 爆炸点（弹坑底中心），y 向上，1 单位 = 1 美术像素。
 *   (0, 9)   Base 下沿中心，宽 133
 *   (0, 20)  柱底中心（= Base 底 + 11），宽 106、高 135→205.2
 *   (0, 40)  拟声字字形下沿，字形宽 159
 *
 * 云帽 17 朵：中心 7（太阳）+ 内环 6 + 外环 4，真 3D 椭球里分布后弱透视：
 * 近大远小 / 近深远浅 / 近的后画，横向 x1.10、纵向 x0.90 压成飞碟。
 * 每次爆炸用 impact 坐标哈希出一个 seed，随机只扰动细节（±4px、±3%、
 * ±8°），骨架不变 —— 所以同一次爆炸每帧稳定，不同次爆炸略有差别。
 * ==================================================================== */
typedef struct { const char *base, *stem, *cloud, *text; } DoomArt;

static const DoomArt DOOM_ART[5] = {
    /* 20 DoomShroom */
    { "effects/doom_explosion/DoomShroomExplosionBase.png",
      "effects/doom_explosion/DoomShroomExplosionStem.png",
      "effects/doom_explosion/DoomShroomExplosionTop.png",
      "effects/doom_explosion/Doom.png" },
    /* 21 DoomShroomF */
    { "effects/doom_explosion/DoomShroomF_Explosion_Base.png",
      "effects/doom_explosion/DoomShroomF_Explosion_Stem.png",
      "effects/doom_explosion/DoomShroomF_Explosion_Top.png",
      "effects/doom_explosion/Doom.png" },
    /* 22 DoomShroomGar */
    { "effects/doom_explosion/DoomShroomGaExplosionBase.png",
      "effects/doom_explosion/DoomShroomGaExplosionStem.png",
      "effects/doom_explosion/DoomShroomGaExplosionTop.png",
      "effects/doom_explosion/Doom.png" },
    /* 23 HypnoDoomShroom —— 自己的「魅惑!」，不是毁灭菇变体 */
    { "effects/doom_explosion/HypnoDoomShroom_Explosion_Base.png",
      "effects/doom_explosion/HypnoDoomShroom_Explosion_Stem.png",
      "effects/doom_explosion/HypnoDoomShroom_Explosion_Top.png",
      "effects/doom_explosion/HypnoDoom.png" },
    /* 24 TabooDoomShroom */
    { "effects/doom_explosion/TabooDoomShroomExplosionBase.png",
      "effects/doom_explosion/TabooDoomShroomExplosionStem.png",
      "effects/doom_explosion/TabooDoomShroomExplosionTop.png",
      "effects/doom_explosion/Doom.png" },
};

typedef struct { float x, y, s, zlo, zhi; } DoomCloudBase;

/* 17 朵骨架（与 tools/render_doom_cloud_stage.py 的 CORE/MID/OUT 一致） */
static const DoomCloudBase DOOM_CLOUDS[] = {
    /* 太阳：7 朵挤在半径 24 内 */
    {   0.0f,   2.0f, 0.48f, 0.55f, 0.95f },
    { -13.0f,  11.0f, 0.44f, 0.55f, 0.95f },
    {  14.0f,   9.0f, 0.44f, 0.55f, 0.95f },
    {  -7.0f,  23.0f, 0.42f, 0.55f, 0.95f },
    {   9.0f,  25.0f, 0.42f, 0.55f, 0.95f },
    { -18.0f,  -9.0f, 0.40f, 0.55f, 0.95f },
    {  17.0f,  -7.0f, 0.40f, 0.55f, 0.95f },
    /* 内环：6 朵 */
    {  42.0f,  15.0f, 0.42f, 0.25f, 0.70f },
    { -44.0f,  13.0f, 0.42f, 0.25f, 0.70f },
    {  27.0f,  34.0f, 0.40f, 0.25f, 0.70f },
    { -29.0f,  32.0f, 0.40f, 0.25f, 0.70f },
    {   3.0f, -26.0f, 0.42f, 0.25f, 0.70f },
    {  50.0f, -19.0f, 0.40f, 0.25f, 0.70f },
    /* 外环：4 朵 */
    {  84.0f,   9.0f, 0.40f, 0.00f, 0.38f },
    { -86.0f,   5.0f, 0.40f, 0.00f, 0.38f },
    {  64.0f,  34.0f, 0.38f, 0.00f, 0.38f },
    { -66.0f, -28.0f, 0.38f, 0.00f, 0.38f },
};

#define DOOM_CLOUD_MAX 17
#ifndef DOOM_CLOUD_COUNT
#define DOOM_CLOUD_COUNT DOOM_CLOUD_MAX   /* 掉帧时可降到 11 */
#endif

#define DOOM_GROW_SEC     1.70f   /* 柱长满 / 云放到最大 */
#define DOOM_CAP_CY      (-26.0f) /* 云帽中心相对柱顶（整体下移 66） */
#define DOOM_STEM_H0     135.0f
#define DOOM_STEM_H1     205.2f   /* 216 x 0.95 */
#define DOOM_STEM_W      106.0f
#define DOOM_STEM_W0      0.90f   /* 柱宽 90% -> 100% */
#define DOOM_BASE_W      119.7f   /* v178: 133 * 0.9，只压宽 */
#define DOOM_BASE_H       72.0f   /* 原 133 宽时的等比高（133*85/157），高度不变 */
#define DOOM_BASE_BOTTOM   9.0f
#define DOOM_STEM_BOTTOM  20.0f
#define DOOM_TEXT_W      159.0f   /* 字形宽 */
#define DOOM_TEXT_BOTTOM  40.0f   /* 字形下沿距弹坑底 */

static float doom_ease(float age) {
    float t = age / DOOM_GROW_SEC;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return 1.0f - (1.0f - t) * (1.0f - t);
}

/* 每朵云自身 80% -> 120%，t^2.2 做「前慢后快」。 */
static float doom_cloud_scale(float age) {
    float t = age / DOOM_GROW_SEC;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return 0.80f + 0.40f * powf(t, 2.2f);
}

/* 离心力：所有云随时间长开（0.90 -> 1.06）。 */
static float doom_spread(float age) {
    float t = age / DOOM_GROW_SEC;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return 0.90f + 0.16f * powf(t, 1.6f);
}

/* 用爆炸点与 kind 哈希出稳定 seed：同一次爆炸每帧一致，不同次爆炸不同。 */
static unsigned doom_seed_of(const ImpactVisual *v) {
    unsigned s = (unsigned)(v->x * 17.0f) ^ ((unsigned)(v->y * 31.0f) << 8)
               ^ ((unsigned)v->kind * 2654435761u) ^ (unsigned)((int)(v->x + v->y) * 7919);
    if (!s) s = 0x9E3779B9u;
    return s;
}

static unsigned doom_rand(unsigned *s) {
    *s = (*s * 1664525u) + 1013904223u;
    return (*s >> 8) & 0xFFFFu;
}

static float doom_rnd(unsigned *s) {
    return (float)doom_rand(s) / 65535.0f;
}

/* 一次爆炸的完整演出：柱 -> Base -> 17 朵云（字由 draw_doom_screen_fx 画在最上层）。
 * 顺序不能换：柱在 Base 下图层，Base 只盖住柱底。 */
static void draw_doom_show(const ImpactVisual *v) {
    int idx = v->kind - 20;
    if (idx < 0 || idx >= 5) return;
    const DoomArt *art = &DOOM_ART[idx];

    float life = v->life > 0.0f ? v->life : 2.0f;
    float fade = v->age > life - 0.30f ? (life - v->age) / 0.30f : 1.0f;
    if (fade < 0.0f) fade = 0.0f;
    if (fade > 1.0f) fade = 1.0f;
    int alpha = (int)(255.0f * fade);
    if (alpha <= 0) return;

    float e = doom_ease(v->age);
    float sh = DOOM_STEM_H0 + (DOOM_STEM_H1 - DOOM_STEM_H0) * e;
    float sw = DOOM_STEM_W * (DOOM_STEM_W0 + (1.0f - DOOM_STEM_W0) * e);
    float cc = doom_cloud_scale(v->age);
    float sp = doom_spread(v->age);
    int local = 0, count = 0;
    /* v173b：用户 2026-11-10 要求整套蘑菇云特效整体下移 76 像素。
     * 四个组成部分（柱 / Base / 云帽 / 轰隆!字）的纵向锚点统一 +76。 */
    float oy = v->y + 76.0f;

    /* (1) 柱 */
    vita2d_texture *ts = png_sprite_page(art->stem, 1, 0, &local, &count);
    if (ts && count > 0)
        vita2d_draw_texture_tint_part_scale(ts,
            v->x - S(sw) * 0.5f, oy - S(DOOM_STEM_BOTTOM + sh),
            0.0f, 0.0f, 136.0f, 229.0f,
            S(sw) / 136.0f, S(sh) / 229.0f, RGBA8(255, 255, 255, alpha));

    /* (2) Base：三帧 0.1s 循环，盖住柱底。
     * v178 起宽高独立：宽 119.7（原 133 的 90%）、高仍 72。
     * 横向 sx=S(W)/157、纵向 sy=S(H)/85，不再按原图比例等比。 */
    float bh = DOOM_BASE_H;
    int bf = ((int)(v->age / 0.10f)) % 3;
    vita2d_texture *tb = png_sprite_page(art->base, 1, 0, &local, &count);
    if (tb && count > 0)
        vita2d_draw_texture_tint_part_scale(tb,
            v->x - S(DOOM_BASE_W) * 0.5f,
            oy - S(DOOM_BASE_BOTTOM + bh),
            (float)(bf * 157), 0.0f, 157.0f, 85.0f,
            S(DOOM_BASE_W) / 157.0f, S(bh) / 85.0f, RGBA8(255, 255, 255, alpha));

    /* (3) 云帽：整体中心 = 柱顶 + DOOM_CAP_CY，17 朵各自旋转 */
    float cap_y = DOOM_STEM_BOTTOM + sh + DOOM_CAP_CY;
    unsigned rng = doom_seed_of(v);
    vita2d_texture *tc = png_sprite_page(art->cloud, 1, 0, &local, &count);
    if (!tc || count <= 0) return;
    for (int i = 0; i < DOOM_CLOUD_COUNT && i < DOOM_CLOUD_MAX; ++i) {
        const DoomCloudBase *b = &DOOM_CLOUDS[i];
        float jx = (doom_rnd(&rng) - 0.5f) * 8.0f;
        float jy = (doom_rnd(&rng) - 0.5f) * 8.0f;
        float z = b->zlo + (b->zhi - b->zlo) * doom_rnd(&rng);
        float js = 0.97f + doom_rnd(&rng) * 0.06f;
        float spin0 = doom_rnd(&rng) * 360.0f;
        float omag = 14.0f + doom_rnd(&rng) * 30.0f;
        float rdir = doom_rnd(&rng);

        float persp = 0.86f + 0.28f * z;
        float x = (b->x + jx) * persp * 1.10f;
        float y = (b->y + jy) * persp * 0.90f;
        if (b->y < 0.0f) x *= 0.80f;          /* 下半部收窄 -> 蘑菇头收腰 */

        /* 自转方向：左侧 80% 顺时针（负角），右侧 80% 逆时针（正角） */
        float prefer = (x < 0.0f) ? -1.0f : 1.0f;
        float sign = (rdir < 0.8f) ? prefer : -prefer;
        float ang = (spin0 + sign * omag * v->age) * 0.01745329252f;

        float w = 147.0f * b->s * js * persp * cc;
        float dark = 0.40f + 0.25f * powf(z, 1.6f);
        if (y < 0.0f) dark += 0.05f;
        if (dark > 0.72f) dark = 0.72f;
        int lum = (int)(255.0f * (1.0f - dark));

        vita2d_draw_texture_part_tint_scale_rotate(tc,
            v->x + S(x * sp), oy - S((cap_y + y) * sp),
            0.0f, 0.0f, 147.0f, 157.0f,
            S(w) / 147.0f, S(w) / 147.0f,
            ang, RGBA8(lum, lum, lum, alpha));
    }
}
#endif /* DOOM_SHOW_ENABLE */

/* ===== V179：炮弹 / 地雷落点爆炸 ====================================
 *
 * 用户 2026-11-10 报：「大炮的投掷物掉下去之后爆炸开缺少动画，土豆雷也缺；
 * 目前只有毁灭菇炮（复用覆灭菇）和豌豆炮（炸开）有」。
 *
 * 原版这些落点根本不止一张图，而是三层：
 *   ① GPUParticles2D 碎片   —— 速度 300~400、重力 980，向外抛再落下
 *   ② 贴地痕迹               —— Mashed（土豆泥/南瓜酱/果酱）或 BlastMark（焦痕）
 *   ③ Sprite2D 拟声字        —— 唏噗!!（Spudow）/ POWIE!
 *
 * 移植版此前只给 PeaCobCannon 映射了 kind 17、DoomCobCannon 映射了 kind 20，
 * 其余 5 门炮的炮弹名既不含 Melon 也不含 Pea，`projectile_impact()` 判成
 * kind 0 → 只响一声 ProjectileHit，画面全空；土豆雷同理（`explosion_visual()`
 * 的 cloud_kind 表里没有它）。
 *
 * 这里用三层静态近似：碎片序列帧（横向 N 帧，到末帧停住）+ 贴地痕迹 + 拟声字。
 * 尺寸单位是**世界单位**（1 格 = 80 × 98），由调用处的 S() 转屏幕像素。
 */
typedef struct {
    const char *burst;   /* 碎片序列图：横向 frames 帧 */
    int   frames;
    float fps;
    int   count;         /* 碎片实例数（原版 GPUParticles2D.amount 的近似） */
    float chunk_w;       /* 单块宽（世界单位） */
    float speed;         /* 初速（世界单位/秒） */
    float gravity;       /* 重力（世界单位/秒²） */
    const char *mark;    /* 贴地痕迹，NULL = 无 */
    float mark_w;
    float mark_dy;
    float mark_alpha;    /* 痕迹浓度 0..1（焦痕要压暗，不能抢碎片） */
    const char *word;    /* 拟声字，NULL = 无 */
    float word_w;
    float word_dy;
    /* v235：拟声字的微调，默认全 0 即保持原样（未写的条目自动补 0）。
     * word_shift_x/y 单位是**屏幕像素**（右 / 下为正），不参与 S() 换算 ——
     * 维护者量的是 960x544 实际画面上的位移量。
     * word_scale <= 0 视为 1.0，免得每条都要写满。 */
    float word_shift_x;
    float word_shift_y;
    float word_scale;
} ExplodeArt;

/* 索引 = kind - 30，见 battle_internal.h 的 IMPACT_EXPLODE_* */
static const ExplodeArt EXPLODE_ART[] = {
    /* 30 玉米加农炮：原版 CobCannonExplosion.scn = 48 个爆米花粒子 + BlastMark。
     * 这里用 14 块近似（48 块在 960×544 上会糊成一坨），焦痕压到 50% 浓度。 */
    { "effects/explosion/CobCannonPopcorn.png", 5, 12.0f, 16, 34.0f, 80.0f, 220.0f,
      "effects/explosion/BlastMark.png", 84.0f, 0.0f, 0.42f, NULL, 0.0f, 0.0f },
    /* 31 寒冰加农炮：同结构，贴图换冰爆米花 */
    { "effects/explosion/IceCobCannonPopcorn.png", 5, 12.0f, 16, 34.0f, 80.0f, 220.0f,
      "effects/explosion/BlastMark.png", 84.0f, 0.0f, 0.42f, NULL, 0.0f, 0.0f },
    /* 32 南瓜加农炮：原版 16 粒子 + PumpkinCannonMashed + 唏噗!! */
    { "effects/explosion/PumpkinCannonParticles.png", 6, 13.0f, 12, 30.0f, 72.0f, 205.0f,
      "effects/explosion/PumpkinCannonMashed.png", 86.0f, -4.0f, 0.85f,
      "effects/explosion/ExplosionSpudow.png", 100.0f, 46.0f },
    /* 33 土豆雷 / 土豆加农炮：原版 MineExplosion = 16 粒子 + MineMashed + 唏噗!!
     * （土豆加农炮的 PotatoCobCannonExplode 直接复用 MineExplosion）
     * v235：拟声字按维护者口径右下移 15,46 px、放大 15%。 */
    { "effects/explosion/MineExplosionParticles.png", 6, 13.0f, 12, 30.0f, 70.0f, 200.0f,
      "effects/explosion/MineMashed.png", 88.0f, -4.0f, 0.85f,
      "effects/explosion/ExplosionSpudow.png", 96.0f, 44.0f, 15.0f, 46.0f, 1.15f },
    /* 34 全息土豆雷：冰色碎块（同一枚唏噗!!，同一条微调） */
    { "effects/explosion/MineQXExplosionParticles.png", 6, 13.0f, 12, 30.0f, 70.0f, 200.0f,
      "effects/explosion/MineQXMashed.png", 88.0f, -4.0f, 0.85f,
      "effects/explosion/ExplosionSpudow.png", 96.0f, 44.0f, 15.0f, 46.0f, 1.15f },
    /* 35 樱桃雷：红色果酱 + POWIE! */
    { "effects/explosion/CherryMineExplosionParticles.png", 6, 13.0f, 12, 30.0f, 70.0f, 200.0f,
      "effects/explosion/CherryMineMashed.png", 88.0f, -4.0f, 0.85f,
      "effects/explosion/ExplosionPowie.png", 96.0f, 44.0f },
};
#define EXPLODE_ART_COUNT ((int)(sizeof(EXPLODE_ART) / sizeof(EXPLODE_ART[0])))

/* 画一张「按宽度缩放、保持原图宽高比」的整图（effects 目录都是单张，不分页，
 * 所以统一用 png_sprite_page(..., 1, 0) 取整图，不要传 frames>1）。 */
static void draw_fx_image(const char *rel, float cx, float cy,
                          float w_world, int alpha, float alpha_k) {
    if (!rel || w_world <= 0.0f || alpha <= 0) return;
    int local = 0, count = 0;
    vita2d_texture *t = png_sprite_page(rel, 1, 0, &local, &count);
    if (!t || count <= 0) return;
    float tw = (float)vita2d_texture_get_width(t);
    float th = (float)vita2d_texture_get_height(t);
    if (tw <= 0.0f || th <= 0.0f) return;
    float w = S(w_world);
    float h = w * th / tw;
    int a = (int)((float)alpha * alpha_k);
    if (a <= 0) return;
    vita2d_draw_texture_tint_part_scale(t,
        cx - w * 0.5f, cy - h * 0.5f,
        0.0f, 0.0f, tw, th, w / tw, h / th,
        RGBA8(255, 255, 255, a));
}

/* 碎片：count 个实例向外抛射 + 重力回落 + 各自旋转。
 *
 * 为什么不是「一张序列图居中放大」：这些 PNG 是**单个碎块**的多帧贴图
 * （CobCannonPopcorn 5 帧 / MineExplosionParticles 6 帧），不是整团爆炸的
 * 展开过程。整张居中画出来只会是一根放大的竖条，而原版是 16~48 个粒子
 * 四散 —— 必须按实例铺开才对。 */
static void draw_fx_chunks(const ExplodeArt *a, const ImpactVisual *v, int idx) {
    if (!a->burst || a->frames <= 0 || a->count <= 0) return;
    /* 碎片在 0.55s 内落地消失；拟声字留到 1.0s，所以碎片单独算 alpha */
    float cf = v->age > 0.55f ? (1.0f - (v->age - 0.55f) / 0.20f) : 1.0f;
    if (cf <= 0.0f) return;
    int ca = (int)(255.0f * cf);

    int local = 0, count = 0;
    vita2d_texture *t = png_sprite_page(a->burst, 1, 0, &local, &count);
    if (!t || count <= 0) return;
    float tw = (float)vita2d_texture_get_width(t);
    float th = (float)vita2d_texture_get_height(t);
    float fw = tw / (float)a->frames;
    if (fw <= 0.0f || th <= 0.0f) return;

    for (int j = 0; j < a->count; ++j) {
        unsigned h = (unsigned)(idx * 7919u + j * 104729u);
        /* 黄金角撒点 + 每块独立的抖动，避免出现规则的齿轮状 */
        float ang = (float)j * 2.39996323f + (float)(h % 97u) * 0.0241f;
        float spd = a->speed * (0.45f + 0.55f * (float)((h >> 5) % 100u) * 0.01f);
        float vx = cosf(ang) * spd;
        float vu = sinf(ang) * spd + a->speed * 0.55f;   /* 整体略偏上抛 */
        float px = v->x + S(vx * v->age);
        float py = v->y - S(vu * v->age) + S(0.5f * a->gravity * v->age * v->age);
        float w = S(a->chunk_w * (0.80f + 0.40f * (float)((h >> 17) % 100u) * 0.01f));
        float hh = w * th / fw;
        float rot = (float)((h >> 9) % 360u) * 0.0174533f
                  + v->age * (((h >> 3) & 1u) ? 6.5f : -6.5f);
        int f = (int)(v->age * a->fps) + (int)((h >> 13) % (unsigned)a->frames);
        f %= a->frames;
        vita2d_draw_texture_part_tint_scale_rotate(t, px, py,
            (float)f * fw, 0.0f, fw, th, w / fw, hh / th, rot,
            RGBA8(255, 255, 255, ca));
    }
}

static void draw_explode_art(const ImpactVisual *v, const ExplodeArt *a, int idx) {
    float life = v->life > 0.0f ? v->life : IMPACT_EXPLODE_LIFE_SEC;
    float t = v->age / life;
    if (t < 0.0f) t = 0.0f;
    float fade = t > 0.70f ? (1.0f - t) / 0.30f : 1.0f;
    if (fade < 0.0f) fade = 0.0f;
    int alpha = (int)(255.0f * fade);

    /* ① 贴地痕迹：先画，压在碎片下面 */
    if (a->mark && a->mark_w > 0.0f)
        draw_fx_image(a->mark, v->x, v->y + S(a->mark_dy),
                      a->mark_w, alpha, a->mark_alpha);

    /* ② 碎片：多实例抛射 */
    draw_fx_chunks(a, v, idx);

    /* ③ 拟声字：最上层，0.05s 抖动（原版 Sprite2DEffect 口径），0.75s 后淡出 */
    if (a->word && a->word_w > 0.0f && v->age < 1.0f) {
        int step = (int)(v->age / 0.05f);
        float jx = (float)(((step * 37 + idx * 11) % 5) - 2) * 0.8f;
        float jy = (float)(((step * 53 + idx * 7) % 5) - 2) * 0.8f;
        float wf = v->age > 0.75f ? (1.0f - v->age) / 0.25f : 1.0f;
        if (wf < 0.0f) wf = 0.0f;
        /* v235：逐条的微调量（默认 0/1，不影响南瓜加农炮与樱桃雷）。
         * 单位是屏幕像素，抖动 S(jx)/S(jy) 是世界单位，两者直接相加。 */
        float wsc = a->word_scale > 0.0f ? a->word_scale : 1.0f;
        draw_fx_image(a->word, v->x + S(jx) + a->word_shift_x,
                      v->y - S(a->word_dy) + S(jy) + a->word_shift_y,
                      a->word_w * wsc, alpha, wf > 1.0f ? 1.0f : wf);
    }
}

/* T20：单个冲击特效的专属分发。
 * 返回 1 表示已完成该 kind 的绘制（或资源缺失时安全跳过），
 * 返回 0 才继续普通瓜/雪/火焰碎片绘制。保持原池位和图层顺序。 */
/* EM current is a pure six-segment visual path. Keep endpoint-seeded
 * jitter deterministic, in the same draw slot as the previous inline branch. */
static void draw_impact_em_current(const ImpactVisual *v) {
            /* v302 电磁路灯花：两株同类之间的一道路径不规则的电流。
             * 原作是 EMPlanternCurrent.tscn 序列帧，移植版没有这套素材
             * （烘焙目录里只有 Idle 一页），所以按「分段偏移的亮条」现场
             * 拼一条锯齿：6 段水平/垂直偏移 + 外层辉光 + 快闪，观感与
             * 电流一致，且零素材依赖。
             * 抖动种子固定用端点坐标派生 —— 同一发电流每帧形状不变，
             * 只有亮度在闪，否则会像噪声。 */
            float elife = v->life > 0.0f ? v->life : 1.6666667f;
            float t = v->age / elife;
            if (t > 1.0f) t = 1.0f;
            float fade = t > 0.86f ? (1.0f - t) / 0.14f : 1.0f;
            if (fade < 0.0f) fade = 0.0f;
            int flick = ((int)(v->age * 16.0f) & 1) ? 255 : 190;
            int a_core = (int)((float)flick * fade);
            int a_halo = (int)((float)flick * fade * 0.30f);
            int horiz = fabsf(v->y2 - v->y) <= 1.0f;
            float len = horiz ? (v->x2 - v->x) : (v->y2 - v->y);
            float half_w = S(2.6f), halo_w = S(7.5f);
            unsigned seed = (unsigned)(v->x * 13.0f + v->y * 29.0f + v->x2 * 7.0f);
            /* v326：任意方向的电流（光环八方向电弧用）。成对放电只会横/竖，
             * 原来只有这两条分支；光环要斜着打，而 PC 垫片没有 draw_line、
             * 也没有纯白贴图去做旋转四边形，所以沿线段按 3px 步长打方块，
             * 拼出一条同样带辉光的斜向光带。 */
            if (fabsf(v->y2 - v->y) > 1.0f && fabsf(v->x2 - v->x) > 1.0f) {
                float dx = v->x2 - v->x, dy = v->y2 - v->y;
                float dlen = sqrtf(dx * dx + dy * dy);
                if (dlen < 2.0f) return;
                float nx = -dy / dlen, ny = dx / dlen;
                int steps = (int)(dlen / 3.0f);
                if (steps < 2) steps = 2;
                if (steps > 60) steps = 60;
                for (int i = 0; i <= steps; ++i) {
                    float f = (float)i / (float)steps;
                    seed = seed * 1664525u + 1013904223u;
                    float j = ((float)((seed >> 16) & 0xFFu) / 255.0f - 0.5f) * S(7.0f);
                    if (i == 0 || i == steps) j = 0.0f;
                    float px = v->x + dx * f + nx * j;
                    float py = v->y + dy * f + ny * j;
                    if ((i & 1) == 0)
                        vita2d_draw_rectangle(px - halo_w * 0.5f, py - halo_w * 0.5f,
                                              halo_w, halo_w, RGBA8(120, 205, 255, a_halo));
                    vita2d_draw_rectangle(px - half_w * 0.5f, py - half_w * 0.5f,
                                          half_w, half_w, RGBA8(235, 250, 255, a_core));
                }
                float node = S(9.0f);
                int na = a_halo + 40 > 255 ? 255 : a_halo + 40;
                vita2d_draw_rectangle(v->x - node * 0.5f, v->y - node * 0.5f, node, node,
                                      RGBA8(200, 235, 255, na));
                vita2d_draw_rectangle(v->x2 - node * 0.5f, v->y2 - node * 0.5f, node, node,
                                      RGBA8(200, 235, 255, na));
                return;
            }
            const int SEG = 6;
            for (int i = 0; i < SEG; ++i) {
                float s0 = (float)i / (float)SEG, s1 = (float)(i + 1) / (float)SEG;
                seed = seed * 1664525u + 1013904223u;
                float j = ((float)((seed >> 16) & 0xFFu) / 255.0f - 0.5f) * S(22.0f);
                if (i == 0 || i == SEG - 1) j *= 0.25f;   /* 两端贴回格心 */
                if (horiz) {
                    float x0 = v->x + len * s0, x1 = v->x + len * s1;
                    /* v326：光环电弧会朝左，len 变负。矩形不能给负宽，
                     * 统一取「小端 + 绝对长度」；成对放电只有右/下，
                     * len 恒正，这条改动对它的绘制结果没有任何影响。 */
                    float w = fabsf(x1 - x0);
                    float xa = x0 < x1 ? x0 : x1;
                    float yc = v->y + j;
                    vita2d_draw_rectangle(xa, yc - halo_w * 0.5f, w, halo_w,
                                          RGBA8(120, 205, 255, a_halo));
                    vita2d_draw_rectangle(xa, yc - half_w * 0.5f, w, half_w,
                                          RGBA8(235, 250, 255, a_core));
                } else {
                    float y0 = v->y + len * s0, y1 = v->y + len * s1;
                    float h = fabsf(y1 - y0);
                    float ya = y0 < y1 ? y0 : y1;
                    float xc = v->x + j;
                    vita2d_draw_rectangle(xc - halo_w * 0.5f, ya, halo_w, h,
                                          RGBA8(120, 205, 255, a_halo));
                    vita2d_draw_rectangle(xc - half_w * 0.5f, ya, half_w, h,
                                          RGBA8(235, 250, 255, a_core));
                }
            }
            /* 两端各一小团更亮的光核，模拟电极。 */
            float node = S(9.0f);
            vita2d_draw_rectangle(v->x - node * 0.5f, v->y - node * 0.5f, node, node,
                                  RGBA8(200, 235, 255, a_halo + 40 > 255 ? 255 : a_halo + 40));
            vita2d_draw_rectangle(v->x2 - node * 0.5f, v->y2 - node * 0.5f, node, node,
                                  RGBA8(200, 235, 255, a_halo + 40 > 255 ? 255 : a_halo + 40));
}

/* v325 电磁路灯花的光环电场环 + 中心亮核。
 * v326 起这里只剩「环」：电弧改回 kind 42（成对放电那套），
 * 任意方向的分支见 draw_impact_em_current。 */
static void draw_impact_em_aura(const ImpactVisual *v) {
    float life = v->life > 0.0f ? v->life : 0.32f;
    float t = v->age / life;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    int flick = ((int)(v->age * 20.0f) & 1) ? 255 : 205;
    float fade = t > 0.70f ? (1.0f - t) / 0.30f : 1.0f;
    if (fade < 0.0f) fade = 0.0f;
    int a_core = (int)((float)flick * fade);
    if (a_core < 0) a_core = 0;
    if (a_core > 255) a_core = 255;
    unsigned seed = (unsigned)(v->x * 13.0f + v->y * 29.0f + v->x2 * 7.0f);
    if (v->dir == 0) {
        /* 判定是「水平 ±1.5 格 / 垂直 ±1 行」，环按 1.45 格 / 1.45 行画，
         * 略收一点让外沿压在格子内沿，涨到 t=1 正好贴住能打到的边界。 */
        float grow = 0.45f + 0.55f * t;
        float rx = S(CELL_W * 1.45f) * grow;
        float ry = S(CELL_H * 1.45f) * grow;
        int a_ring = (int)((float)a_core * (0.90f - 0.45f * t));
        int a_halo = a_ring / 3;
        /* 点数按周长自适应（目标点距 8px），Vita(960x544) 与 PC 缩放不同，
         * 固定 36 点在 PC 上会稀成虚线。 */
        int N = (int)((rx + ry) * 3.1416f / 8.0f);
        if (N < 24) N = 24;
        if (N > 56) N = 56;
        for (int i = 0; i < N; ++i) {
            float ang = (float)i * (6.2831853f / (float)N);
            seed = seed * 1664525u + 1013904223u;
            float jr = 1.0f + ((float)((seed >> 16) & 0xFFu) / 255.0f - 0.5f) * 0.09f;
            float px = v->x + cosf(ang) * rx * jr;
            float py = v->y + sinf(ang) * ry * jr;
            float sz = (i & 1) ? 3.0f : 2.0f;
            if (a_halo > 0)
                vita2d_draw_rectangle(px - sz, py - sz, sz * 2.0f, sz * 2.0f,
                                      RGBA8(120, 205, 255, a_halo));
            vita2d_draw_rectangle(px - sz * 0.5f, py - sz * 0.5f, sz, sz,
                                  RGBA8(150, 220, 255, a_ring));
        }
        /* 中心亮核：前 45% 一颗白光，边收边淡。 */
        if (t < 0.45f) {
            float k = 1.0f - t / 0.45f;
            float r = S(26.0f) * (0.55f + 0.45f * k);
            vita2d_draw_fill_circle(v->x, v->y, r,
                                    RGBA8(235, 250, 255, (int)(190.0f * k * fade)));
        }
    }
}

static int draw_special_impact(const ImpactVisual *v, int i) {
    if (v->kind == IMPACT_WARM_TILE) {
        float progress = v->age / v->life;
        if (progress < 1.0f) {
            for (int j = 0; j < 4; ++j)
                draw_rising_flame(v->x + S((j - 1.5f) * 14.0f),
                                  v->y - S(2.0f + (j % 2) * 9.0f),
                                  S(18.0f + (j % 2) * 5.0f),
                                  progress + j * 0.21f);
        }
        return 1;
    }
    if (v->kind == IMPACT_IMITATER_MORPH) {
        /* Both strips are exported Imitater particle textures from the PCK. */
        Sprite *cloud = spr(S_IMITATER_CLOUDS);
        Sprite *puffs = spr(S_IMITATER_PUFFS);
        float t = fminf(v->age / 0.6f, 1.0f);
        if (cloud && cloud->tex)
            draw_sprite_frame(cloud, t >= 0.5f, v->x, v->y, S(32.0f + 24.0f * t));
        if (puffs && puffs->tex && t > 0.15f) {
            for (int n = 0; n < 6; ++n) {
                float angle = n * 1.04719755f;
                float radius = S(8.0f + 43.0f * t);
                draw_sprite_frame(puffs, n, v->x + cosf(angle) * radius,
                                  v->y + sinf(angle) * radius, S(20.0f * (1.0f - t)));
            }
        }
        return 1;
    }
        if (v->kind >= 14 && v->kind <= 16) {
            /* Original Fire.tscn plays Flame followed by Done at the source
             * cell's plant position + (0,30), with sprite offset (0,-80). */
            const char *path=v->kind==15 ? "effects/jalapeno_fire/IceFire/IceFire.png" :
                v->kind==16 ? "effects/jalapeno_fire/PurifyFire/PurifyFire.png" :
                              "effects/jalapeno_fire/Fire/Fire.png";
            int total=v->kind==16 ? 13 : 57;
            float fps=v->kind==16 ? 12.0f : 60.0f;
            int frame=(int)(v->age*fps),local=0,count=0;
            if(frame<total) {
                vita2d_texture *tex=png_sprite_page(path,total,frame,&local,&count);
                if(tex && count>0) {
                    float scale=S(149.0f)/135.0f;
                    vita2d_draw_texture_part_scale(tex,v->x-S(47.0f),v->y-S(128.0f),
                        (float)(local*88),0.0f,88.0f,135.0f,scale,scale);
                }
            }
            return 1;
        }
        if (v->kind == 41) {
            /* SpikeShroomAttackEffect Idle: 15 frames, source offset (-220,-60),
             * AttackMarker (+64,+7.5), cropped bounds (145,46)-(1903,77).
             * Paged textures use 440x8 cells, expanded to source dimensions. */
            int frame=(int)(v->age*24.0f), local=0, count=0;
            if (frame < 15) {
                vita2d_texture *tex=png_sprite_page("effects/spikeshroom/spike_attack.png",15,frame,&local,&count);
                if (tex && count>0)
                    vita2d_draw_texture_part_scale(tex,v->x-S(11.0f),v->y-S(6.5f),
                        (float)(local*440),0.0f,440.0f,8.0f,S(1758.0f)/440.0f,S(31.0f)/8.0f);
            }
            return 1;
        }
        if (v->kind == IMPACT_EMP_CURRENT) {
            draw_impact_em_current(v);
            return 1;
        }
        if (v->kind == IMPACT_EMP_AURA) {
            draw_impact_em_aura(v);
            return 1;
        }
        if (v->kind == 19) {
            /* Original ImitaterCloud: one two-frame cloud plus eight-frame
             * puffs, lasting 0.75s; alpha follows the source fade curve. */
            float t=v->age/0.75f;
            float alpha=t<0.232f ? t/0.232f : t>0.737f ? (1.0f-t)/0.263f : 1.0f;
            if(alpha<0.0f) alpha=0.0f; if(alpha>1.0f)alpha=1.0f;
            Sprite *cloud=spr(S_IMITATER_CLOUDS),*puffs=spr(S_IMITATER_PUFFS);
            float size=S(120.0f*(0.512f+0.488f*t));
            draw_sprite_tint(cloud,v->x-size*0.5f,v->y-size*0.5f,size,t<0.5f?0:1,
                             RGBA8(255,255,255,(int)(255.0f*alpha)));
            for(int j=0;j<8;++j) {
                float ang=(float)j*0.78539816f+t*3.8f;
                float rad=S(10.0f+20.0f*t),h=S(50.0f*alpha);
                draw_sprite_tint(puffs,v->x+cosf(ang)*rad-h*0.5f,
                    v->y+sinf(ang)*rad-h*0.5f,h,j,RGBA8(255,255,255,(int)(255.0f*alpha)));
            }
            return 1;
        }
        if (v->kind >= 20 && v->kind <= 24) {
#if DOOM_SHOW_ENABLE
            /* V174：一组四张贴图 = 一套核爆演出，见 draw_doom_show()。 */
            draw_doom_show(v);
#else
            const char *base = v->kind==20 ? "effects/doom_explosion/DoomShroomExplosionBase.png" :
                               v->kind==21 ? "effects/doom_explosion/DoomShroomF_Explosion_Base.png" :
                               v->kind==22 ? "effects/doom_explosion/DoomShroomGaExplosionBase.png" :
                               v->kind==23 ? "effects/doom_explosion/HypnoDoomShroom_Explosion_Base.png" :
                                             "effects/doom_explosion/TabooDoomShroomExplosionBase.png";
            const char *stem = v->kind==20 ? "effects/doom_explosion/DoomShroomExplosionStem.png" :
                               v->kind==21 ? "effects/doom_explosion/DoomShroomF_Explosion_Stem.png" :
                               v->kind==22 ? "effects/doom_explosion/DoomShroomGaExplosionStem.png" :
                               v->kind==23 ? "effects/doom_explosion/HypnoDoomShroom_Explosion_Stem.png" :
                                             "effects/doom_explosion/TabooDoomShroomExplosionStem.png";
            const char *top = v->kind==20 ? "effects/doom_explosion/DoomShroomExplosionTop.png" :
                              v->kind==21 ? "effects/doom_explosion/DoomShroomF_Explosion_Top.png" :
                              v->kind==22 ? "effects/doom_explosion/DoomShroomGaExplosionTop.png" :
                              v->kind==23 ? "effects/doom_explosion/HypnoDoomShroom_Explosion_Top.png" :
                                            "effects/doom_explosion/TabooDoomShroomExplosionTop.png";
            /* v166 旧实现：整条 471px 当一张画，三层各自硬编码偏移（保留供回退）。 */
            float t=v->age/(v->life>0.0f?v->life:2.0f);
            if(t<0.0f)t=0.0f; if(t>1.0f)t=1.0f;
            float grow=t<0.24f?t/0.24f:1.0f;
            float fade=t>0.72f?(1.0f-t)/0.28f:1.0f;
            int alpha=(int)(255.0f*fade); if(alpha<0)alpha=0;
            int local=0,count=0;
            vita2d_texture *tb=png_sprite_page(base,1,0,&local,&count);
            if(tb && count>0) vita2d_draw_texture_tint_part_scale(tb,
                v->x-S(235.5f*grow),v->y+76.0f-S(18.0f),0.0f,0.0f,471.0f,85.0f,
                S(0.42f*grow),S(0.42f*grow),RGBA8(255,255,255,alpha));
            vita2d_texture *ts=png_sprite_page(stem,1,0,&local,&count);
            if(ts && count>0) vita2d_draw_texture_tint_part_scale(ts,
                v->x-S(68.0f*grow),v->y+76.0f-S(145.0f*grow),0.0f,0.0f,136.0f,229.0f,
                S(0.56f*grow),S(0.56f*grow),RGBA8(255,255,255,alpha));
            vita2d_texture *tt=png_sprite_page(top,1,0,&local,&count);
            if(tt && count>0) vita2d_draw_texture_tint_part_scale(tt,
                v->x-S(73.5f*grow),v->y+76.0f-S(245.0f*grow),0.0f,0.0f,147.0f,157.0f,
                S(0.66f*grow),S(0.66f*grow),RGBA8(255,255,255,alpha));
#endif
            return 1;
        }
        /* v179：炮弹 / 地雷落点爆炸（碎片序列 + 贴地痕迹 + 拟声字）。
         * kind 与 EXPLODE_ART[] 索引一一对应（kind - 30）。 */
        if (v->kind >= IMPACT_EXPLODE_COB && v->kind <= IMPACT_EXPLODE_CHERRY_MINE) {
            int ai = v->kind - IMPACT_EXPLODE_COB;
            if (ai >= 0 && ai < EXPLODE_ART_COUNT)
                draw_explode_art(v, &EXPLODE_ART[ai], i);
            return 1;
        }
        /* v192：入水水花（原作 Anime/Effect/Splash，40 帧 @54fps 播一次）。
         * 锚点推导见 battle_internal.h 的 WATER_SPLASH_* 注释：特效节点在
         * shadowSprite 上 20 单位，精灵 offset(-50,-40)，画布原点 (3,1)
         * → 画布左上角 = 入水点 + (-53, -61)。 */
        if (v->kind == IMPACT_SPLASH) {
            int frame = (int)(v->age * 54.0f);
            if (frame < 0 || frame >= WATER_SPLASH_FRAMES) return 1;
            int local = 0, cnt = 0;
            vita2d_texture *st = png_sprite_page("effects/pool/splash.png",
                                                 WATER_SPLASH_FRAMES, frame,
                                                 &local, &cnt);
            if (!st || cnt <= 0) return 1;
            float cw = WATER_SPLASH_W, ch = WATER_SPLASH_H;
            vita2d_draw_texture_part_scale(st,
                v->x + S(WATER_SPLASH_DX), v->y + S(WATER_SPLASH_DY),
                (float)local * cw, 0.0f, cw, ch, S(1.0f), S(1.0f));
            return 1;
        }
        if (v->kind == 13 || v->kind == 17 || v->kind == 18) {
            Sprite *cloud=spr(S_CHERRY_CLOUD), *pow=spr(v->kind==17 ? S_PEA_BOMB_POW :
                                                   v->kind==18 ? S_SUN_BOMB_POW : S_CHERRY_POW);
            float t=v->age/(v->life>0.0f?v->life:1.0f);
            /* Source scene: 32 clouds in radius 50 at scale 1.5..2,
             * plus 12 side clouds at radius 75 and scale 0.5..1. */
            for (int j=0;j<44;++j) {
                int side=j>=32;
                int wide=v->kind!=13;
                int ring=wide ? !side : side;
                float peak=ring ? 0.159705f : 0.2457f;
                float initial=ring ? 0.713683f : 0.524836f;
                float envelope=t<peak ? initial+(1.0f-initial)*t/peak : (1.0f-t)/(1.0f-peak);
                if (envelope<0.0f) envelope=0.0f;
                float angle=(float)j*2.39996323f;
                float radius=S(ring ? (wide?90.0f:75.0f) :
                    (wide?80.0f:50.0f)*sqrtf((float)((j*37)%101)/100.0f));
                float size=S(80.0f*(ring ? 0.5f+(float)(j%6)*0.1f : 1.5f+(float)(j%6)*0.1f)*envelope);
                float x=v->x+cosf(angle)*radius, y=v->y+sinf(angle)*radius;
                float mix=t<0.56f ? t/0.56f : 1.0f;
                draw_sprite_tint(cloud,x-size*0.5f,y-size*0.5f,size,0,
                    RGBA8((int)(255.0f-54.0f*mix),(int)(68.0f+32.0f*mix),0,255));
            }
            /* Original scene has a static 200px sprite over the clouds. */
            float size=S(200.0f);
            draw_sprite_center(pow,v->x,v->y-size*0.5f,size,0);
            return 1;
        }
        /* v88：巨人砸地冲击（GargantuarSmashComponent.SmashAttack 的
         * cameraShake + 落地烟尘）。无音频系统，只复刻视觉：一道贴地
         * 扩散的土色冲击带 + 亮边，随 0.38s 淡出。 */
        if (v->kind == 12) {
            float sl = v->life > 0.0f ? v->life : IMPACT_LIFETIME_SEC;
            float st = v->age / sl; if (st > 1.0f) st = 1.0f;
            int a = (int)(190.0f * (1.0f - st)); if (a < 0) a = 0;
            float w = S(28.0f + 90.0f * st);
            float hh = S(5.0f + 9.0f * st);
            vita2d_draw_rectangle(v->x - w * 0.5f, v->y - hh * 0.5f, w, hh,
                                  RGBA8(96, 62, 30, a));
            vita2d_draw_rectangle(v->x - w * 0.28f, v->y - hh * 0.5f - S(2.0f),
                                  w * 0.56f, S(3.0f), RGBA8(230, 205, 160, a));
            return 1;
        }
        /* v114：玉米地刺踩踏后脚下蹦出的 Kernal / Butter 贴地碎粒。
         * 原版那 4 颗是 useGravity 弹（isShooter=false），原地小跳、落回
         * 本行地面才开碰撞；这里只补「看得见的碎粒」，不画任何飞行 /
         * 抛物线条。4 片按原版 ±30 世界单位的落点铺开，0.3 秒淡出。
         * Kernal 与 Butter 在原作图集里本就共用同一块图元，故用同一贴图。 */
        if (v->kind == 25) {
            Sprite *grain = spr(S_PROJECTILE_BUTTER);
            if (grain && grain->tex) {
                float life = v->life > 0.0f ? v->life : 0.30f;
                float t = v->age / life;
                if (t > 1.0f) t = 1.0f;
                int a = (int)(255.0f * (1.0f - t));
                if (a < 0) a = 0;
                for (int j = 0; j < 4; ++j) {
                    float dx = ((float)j - 1.5f) * S(16.0f);
                    float dy = -S(8.0f) - S(10.0f) * (1.0f - t);
                    draw_sprite_tint(grain, v->x + dx - S(10.0f),
                                     v->y + dy - S(10.0f), S(20.0f), 0,
                                     RGBA8(255, 255, 255, a));
                }
            }
            return 1;
        }
    return 0;
}

/* 通用命中粒子不与专属爆炸、入水、EMP 等效果混调度。 */
static void draw_generic_impact(const ImpactVisual *v) {
        Sprite *s = spr(v->kind == 1 ? S_IMPACT_MELON : v->kind == 2 ? S_IMPACT_WINTER :
                        v->kind == 3 ? S_IMPACT_GOLD : v->kind == 4 ? S_IMPACT_FIRE :
                        v->kind == 5 ? S_SPLAT_PEA : v->kind == 6 ? S_SPLAT_SNOWPEA :
                        v->kind == 7 ? S_SPLAT_STAR : v->kind == 8 ? S_SPLAT_SNOWSTAR :
                        v->kind == 9 ? S_SPLAT_ZOMBIEPEA : S_PROJECTILE_PUFF);
        if (!s || !s->tex) return;
        float life = v->life > 0.0f ? v->life : IMPACT_LIFETIME_SEC;
        float t = v->age / life;
        if (t > 1.0f) t = 1.0f;
        if (v->kind == 10 || v->kind == 11 || v->kind == 26) {
            for (int j = 0; j < 8; ++j) {
                float x, y, h;
                if (v->kind == 10) {
                    float a = (float)j * 0.78539816f;
                    x = cosf(a) * S(75.0f) * t; y = sinf(a) * S(60.0f) * t;
                    h = S(27.0f * (0.8f + 0.5f * t));
                } else if (v->kind == 26) {
                    /* v125：植物僵尸（大喷菇头）喷气 —— 与下表 kind 11 同一套
                     * 8 团错峰雾，只是方向反过来（僵尸朝左喷，x 取负）。
                     * 生命取一整个 fireInterval，两次攻击之间雾气不断，
                     * 原作 _fireParticles.lifetime ≈ fireInterval 一致。
                     * kind 20~24 已被毁灭菇爆炸占用，故此处取 26。 */
                    float ph = fmodf(v->age + (float)j * (FUME_PUFF_CYCLE_SEC / 8.0f),
                                     FUME_PUFF_CYCLE_SEC) / FUME_PUFF_CYCLE_SEC;
                    x = -S(20.0f + (float)j * 35.0f * ph);
                    y = S((float)(j % 3 - 1) * 12.0f * ph);
                    float fade = (t > 0.85f) ? (1.0f - t) / 0.15f : 1.0f;
                    h = S(27.0f * (0.8f + 0.5f * ph)) * fade;
                } else {
                    /* 大喷菇雾气：原作 Attack() 里 _fireParticles.Restart()
                     * 重启一个 GPUParticles2D，场景 lifetime≈2.0、与
                     * fireInterval 等长 —— 一次攻击是**连续喷射一整段**，
                     * 不是「喷一下就没」。旧实现让整段动画在 0.45s 内
                     * 一次性跑完，于是每 1.5s 只亮 0.45s，看起来就是
                     * 「出现一下→停→再出现一下」（用户 2026-11-05 报）。
                     * 现在每个循环周期把 8 团雾按 j 错峰重新推出，
                     * 整段 life 里嘴里始终有雾，尾端统一缩小收尾。 */
                    float ph = fmodf(v->age + (float)j * (FUME_PUFF_CYCLE_SEC / 8.0f),
                                     FUME_PUFF_CYCLE_SEC) / FUME_PUFF_CYCLE_SEC;
                    x = S(20.0f + (float)j * 35.0f * ph);
                    y = S((float)(j % 3 - 1) * 12.0f * ph);
                    float fade = (t > 0.85f) ? (1.0f - t) / 0.15f : 1.0f;
                    h = S(27.0f * (0.8f + 0.5f * ph)) * fade;
                }
                /* v195：增压大喷菇四向喷射。kind 11 的偏移本身是按「朝右」
                 * 写死的（x = 沿喷射方向推出去，y = 垂直方向的抖动），
                 * 这里按 dir 把整组偏移在屏幕平面上转过去：
                 *   0 右 = 原样 / 1 下 / 2 左 / 3 上（顺时针一步 90°）。
                 * 屏幕 y 轴向下，所以「右 (1,0) -> 下 (0,1)」对应
                 * (x,y) -> (-y,x)，与 battle_plants.c 里 fume_anchor_of_dir
                 * 的方位编码保持一致。大喷菇本体与僵尸大喷菇头（kind 26）
                 * 的 dir 恒为 0，走 default 分支，一个像素都不变。 */
                if (v->kind == 11 && v->dir) {
                    float rx = x, ry = y;
                    switch (v->dir & 3) {
                    case 1:  rx = -y; ry = x;  break;   /* 下 */
                    case 2:  rx = -x; ry = -y; break;   /* 左 */
                    case 3:  rx = y;  ry = -x; break;   /* 上 */
                    default: break;
                    }
                    x = rx; y = ry;
                }
                draw_sprite_center(s, v->x + x, v->y + y - h * 0.5f, h, 0);
            }
        } else if (v->kind == 6) {
            /* v95 冰豌豆命中：原作 SnowPeaSplats.tscn 是**两层 GPUParticles2D**
             *  主层 amount=4  SnowPeaSplats.png   4 帧 24×24
             *  副层 amount=6  SnowPeaParticles.png 3 帧 11×11
             * 都是 lifetime=0.3 / one_shot / explosiveness=1.0，材质
             * spread=180（全向）、初速 148.44、重力 (0,98,0)、scale 1→0。
             * 旧实现（kind 5..9 共用分支）把 4 帧**同时**铺在命中点左右
             * （横 ±13 / 纵 ±14），既不缩放归零也不播帧，看起来是一团
             * 定格的白色贴片。这里按粒子语义重写：4 片碎雪各自成一路，
             * 全向飞散 + 重力下坠 + 按 age 播 4 帧 + 整段缩到 0；
             * 再叠 6 颗小雪点。 */
            float sc = ice_splat_scale(v->age);
            for (int j = 0; j < ICE_SPLAT_COUNT; ++j) {
                float ox = 0.0f, oy = 0.0f;
                ice_splat_offset(j, v->age, &ox, &oy);
                draw_sprite_frame(s, ice_splat_frame(v->age, j),
                                  v->x + S(ox), v->y + S(oy), S(24.0f) * sc);
            }
            Sprite *dot = spr(S_SPLAT_SNOWDOT);
            if (dot && dot->tex && dot->frames > 0) {
                for (int j = 0; j < ICE_DOT_COUNT; ++j) {
                    float ox = 0.0f, oy = 0.0f;
                    ice_dot_offset(j, v->age, &ox, &oy);
                    draw_sprite_frame(dot, ice_dot_frame(v->age, j),
                                      v->x + S(ox), v->y + S(oy), S(11.0f) * sc);
                }
            }
        } else if (v->kind >= 5 && v->kind <= 9) {
            for (int j = 0; j < 4; ++j) {
                float dx = (float)(j - 1) * S(13.0f) * t;
                float dy = (float)((j % 2) * 2 - 1) * S(14.0f) * t;
                float scale = S(0.8f * (1.0f - 0.5f * t));
                vita2d_draw_texture_part_scale(s->tex, v->x + dx - 12 * scale,
                    v->y + dy - 12 * scale, j * 24, 0, 24, 24, scale, scale);
            }
        } else if (v->kind == 4) {
            /* v92 火豌豆命中火焰：原作 FireSplats 场景 = Fire.tres 的 "Done"
             * 片段（46 帧 / 60fps ≈ 0.77 秒），场景自带 scale(0.5,0.5) 与
             * offset(0,-80) —— 也就是「三股小火苗朝上窜、边烧边收，然后灭」，
             * 只有半格高。旧实现画的是 FireballParticles.png 首帧
             * （Boss 火球的 106×72 粒子），既大又横躺，方向还是朝下的
             * （用户 2026-11-05 报「火焰应该是朝上的、太大了、应该有好多股」）。
             * 单元格 39×65（已按 0.5 预缩放），舞台原点在格内 (18,14.5)：
             *   画面上边 = 命中点 - offset40 - 14.5，中心即 hit_y - 22。 */
            Sprite *fs = spr(S_FIRE_SPLAT);
            if (fs && fs->tex && fs->frames > 0) {
                int fr = (int)(t * (float)(fs->frames - 1) + 0.5f);
                draw_sprite_frame(fs, fr, v->x + S(1.5f), v->y - S(22.0f), S(65.0f));
            }
        } else {
            /* v103 西瓜 / 冰瓜 / 黄金西瓜碎裂。
             *
             * 按原作 Prefab/Particles/Splats/MelonpultSplats/MelonpultSplats.tscn
             * 的 GPUParticles2D 逐颗重算（参数全文见 battle_melon_splat.h）：
             * 12 颗（黄金西瓜 4 颗）、纹理横排 9 格随机取帧、37px 原尺寸不缩放、
             * 全向初速 148.44 + 重力 490、0.3 秒、后半程 alpha 线性淡出。
             *
             * 旧实现是「5 颗、scale 0.65→0.33、只会沿水平左右散开」：
             * 碎块只有原作的三分之一大，而且越飞越小、末帧堆在地面附近，
             * 用户 2026-11-06 报「缺少碎裂特效」就是这套参数太弱。
             * 帧宽按 贴图宽/9 现算（37.1），不再用手工 offsets 表 —— 那张表
             * 按 39 步进切 36 宽，和实际的 37.1 格对不上，每格都错开 1~2px。 */
            int n = melon_splat_count(v->kind == 3);
            float fw = (float)s->w / (float)MELON_SPLAT_FRAMES;
            int a = melon_splat_alpha(v->age);
            if (a > 0 && fw > 0.0f && s->h > 0) {
                float size = S(MELON_SPLAT_ART_H);
                float scx = size / fw, scy = size / (float)s->h;
                for (int j = 0; j < n; ++j) {
                    float ox = 0.0f, oy = 0.0f;
                    melon_splat_offset(j, v->age, &ox, &oy);
                    int fr = melon_splat_frame(j);
                    vita2d_draw_texture_tint_part_scale(s->tex,
                        v->x + S(ox) - size * 0.5f, v->y + S(oy) - size * 0.5f,
                        (float)fr * fw, 0.0f, fw, (float)s->h, scx, scy,
                        RGBA8(255, 255, 255, a));
                }
            }
        }
}

/* 仍按 IMPACT_POOL_MAX 原池位顺序绘制，不排序、不合批。 */
static void draw_impacts(const Game *world) {
    for (int i = 0; i < IMPACT_POOL_MAX; ++i) {
        const ImpactVisual *v = &world->impacts[i];
        if (!v->kind || v->age < 0.0f) continue;
        if (draw_special_impact(v, i)) continue;
        draw_generic_impact(v);
    }
}

#if DOOM_SHOW_ENABLE
/* 取一个「正在演」的核弹菇爆炸：age 最小的那个（同帧多次爆炸只演最早的一朵）。 */
static int doom_fx_pick(const Game *world, float *out_age) {
    int best = -1;
    float best_age = 1e9f;
    for (int i = 0; i < IMPACT_POOL_MAX; ++i) {
        const ImpactVisual *v = &world->impacts[i];
        if (v->kind < 20 || v->kind > 24) continue;
        if (v->age < 0.0f) continue;
        if (v->age < best_age) { best_age = v->age; best = i; }
    }
    if (best < 0) return -1;
    if (out_age) *out_age = best_age;
    return best;
}

/* 原版 ViewManager.RunCameraShake 的确定性复刻：
 *   首步 Offset = dir * force；之后每步 Offset = -Offset / 2；共 4 步 x 0.05s。
 * ExplodeComponent 默认 force=5 / interval=0.05 / time=4（5 株均未覆写）。
 * 方向由爆炸槽位奇偶决定，整段保持同一极性（原版是随机 ±1 归一化，这里用
 * 确定性替代，避免渲染帧率变化时抖动方向乱跳）。
 *
 * v191：抽成 shake_offset_at()，供毁灭菇与寒冰菇两条时间线共用。 */
static void shake_offset_at(float age, int idx, float force, float *ox, float *oy) {
    *ox = 0.0f;
    *oy = 0.0f;
    if (age < 0.0f) age = 0.0f;
    if (age >= DOOM_SHAKE_STEP_SEC * (float)DOOM_SHAKE_STEPS) return;
    int step = (int)(age / DOOM_SHAKE_STEP_SEC);
    float mag = force;
    for (int i = 0; i < step; ++i) mag = -mag * 0.5f;
    *ox = mag * ((idx & 1) ? 0.7071f : -0.7071f);
    *oy = mag * 0.7071f;
}

static void doom_shake_offset(const Game *world, float *ox, float *oy) {
    *ox = 0.0f;
    *oy = 0.0f;
    float age;
    int idx = doom_fx_pick(world, &age);
    if (idx < 0) return;
    shake_offset_at(age, idx, DOOM_SHAKE_FORCE, ox, oy);
}

/* v191：寒冰菇冰蓝闪的震屏。相位取 cold_flash_t 已过的秒数，力度与毁灭菇
 * 相同（用户要求「加上这个特效」，即同一套表演）。idx 固定 1 —— 让冰蓝闪
 * 与常见的毁灭菇槽位 0 抖向相反侧，两者同帧叠加时能看出是「两下」。
 * 没有寒冰菇在演时返回 0 偏移。 */
static void cold_shake_offset(const Game *world, float *ox, float *oy) {
    *ox = 0.0f;
    *oy = 0.0f;
    if (!world || world->cold_flash_t <= 0.0f) return;
    shake_offset_at(COLD_FLASH_SEC - world->cold_flash_t, 1, DOOM_SHAKE_FORCE, ox, oy);
}

/* 屏幕级演出：全屏淡紫加深 + 漫画拟声字。
 * 必须画在 UI 之后 —— 原版 FullScreenColorRect 挂在 ViewManager 的
 * CanvasLayer 上，盖住整个战斗视图（含 HUD）。 */
static void draw_doom_screen_fx(const Game *world) {
    float age;
    int idx = doom_fx_pick(world, &age);
    if (idx < 0) return;
    const ImpactVisual *v = &world->impacts[idx];

    /* (1) 全屏染色：rise=false → 从峰值线性降到 0，duration=0.5s。
     * DarkSlateBlue #483D8B，观感是「画面瞬间压暗并偏紫」。 */
    if (age < DOOM_FLASH_SEC) {
        float k = 1.0f - age / DOOM_FLASH_SEC;
        if (k < 0.0f) k = 0.0f;
        int a = (int)(DOOM_FLASH_PEAK * k * 255.0f + 0.5f);
        if (a > 0)
            vita2d_draw_rectangle(0.0f, 0.0f, (float)SCREEN_W, (float)SCREEN_H,
                                  RGBA8(DOOM_FLASH_R, DOOM_FLASH_G, DOOM_FLASH_B, a));
    }

    /* (2) 拟声字：0.10s 内弹出，Sprite2DEffect.Shake 每 0.05s 在 ±2px 内重取偏移，
     * 1.05s 后淡出。毁灭诱惑菇（kind 23）用它自己的「魅惑!」，其余用「轰隆!!」。 */
    if (age < DOOM_TXT_SEC) {
        const char *txt = v->kind == 23 ? "effects/doom_explosion/HypnoDoom.png"
                                        : "effects/doom_explosion/Doom.png";
        int local = 0, count = 0;
        vita2d_texture *t = png_sprite_page(txt, 1, 0, &local, &count);
        if (t && count > 0) {
            /* 字形 bbox = (14,48,186,129)：宽 172、字形下沿距图片底 71。
             * 目标：字形宽 159、字形下沿距弹坑底 40（用户口径）。 */
            float k = DOOM_TEXT_W / 172.0f;
            float dw = 200.0f * k;
            float img_top = DOOM_TEXT_BOTTOM - 129.0f * k;  /* 图片顶边的舞台高度 */
            float fade = age > DOOM_TXT_SEC - 0.25f
                       ? (DOOM_TXT_SEC - age) / 0.25f : 1.0f;
            if (fade < 0.0f) fade = 0.0f;
            int a = (int)(255.0f * fade);
            int step = (int)(age / 0.05f);
            float jx = (float)(((step * 37 + idx * 11) % 5) - 2) * 0.8f;
            float jy = (float)(((step * 53 + idx * 7) % 5) - 2) * 0.8f;
            /* 轰隆! 字：随蘑菇云特效整体下移 76 像素（用户 2026-11-10），
             * 并额外整体右移 69 像素。 */
            float cx = W2SX(v->x) + S(jx) + S(69.0f);
            float cy = W2SY(v->y) + S(76.0f) - S(img_top + dw * 0.5f) + S(jy);
            vita2d_draw_texture_tint_part_scale(t,
                cx - S(dw) * 0.5f, cy - S(dw) * 0.5f,
                0.0f, 0.0f, 200.0f, 200.0f,
                S(dw) / 200.0f, S(dw) / 200.0f, RGBA8(255, 255, 255, a));
        }
    }
}

/* v191：寒冰菇类植物的全屏冰蓝闪烁。
 * 与毁灭菇紫闪同一套曲线（0.5s 内从峰值线性降到 0，全屏铺满、压在 UI 之上），
 * 只是把 DarkSlateBlue 换成偏青的深蓝。没有拟声字 —— 寒冰菇原作并没有
 * 「轰隆!!」这类气泡字，只有冰冻音效。 */
static void draw_cold_screen_fx(const Game *world) {
    if (!world || world->cold_flash_t <= 0.0f) return;
    /* 峰值系数：1.0 = 标准，COLD_FLASH_WEAK(0.5) = 寒冰炮。
     * battle_start 的 memset 会把它清成 0，兜底按 1.0 处理，免得漏置位时不闪。 */
    float sc = world->cold_flash_scale;
    if (sc <= 0.0f) sc = 1.0f;
    float k = world->cold_flash_t / COLD_FLASH_SEC;
    if (k > 1.0f) k = 1.0f;
    if (k <= 0.0f) return;
    int a = (int)(COLD_FLASH_PEAK * sc * k * 255.0f + 0.5f);
    if (a > 0)
        vita2d_draw_rectangle(0.0f, 0.0f, (float)SCREEN_W, (float)SCREEN_H,
                              RGBA8(COLD_FLASH_R, COLD_FLASH_G, COLD_FLASH_B, a));
}

/* v305 灵感菇爆发：像阳光炸弹一样「光一下」的全屏暖金闪。
 * 与寒冰菇冰蓝闪同款线性衰减曲线，压在 UI 之上；渲染层只读计时。 */
static void draw_inspiration_screen_fx(const Game *world) {
    if (!world || world->insp_flash_t <= 0.0f) return;
    float k = world->insp_flash_t / INSP_FLASH_SEC;
    if (k > 1.0f) k = 1.0f;
    if (k <= 0.0f) return;
    int a = (int)(140.0f * k + 0.5f);
    if (a > 0)
        vita2d_draw_rectangle(0.0f, 0.0f, (float)SCREEN_W, (float)SCREEN_H,
                              RGBA8(255, 238, 170, a));
}

/* v209：「深寒!!」屏幕拟声字（用户 2026-11-11）。
 * 复用核爆「轰隆!!」的整套参数：字形 bbox (14,48,186,129) 宽 172
 * -> 目标宽 DOOM_TEXT_W(159)、总时长 DOOM_TXT_SEC(1.05s)、
 * DOOM_SHAKE_STEP_SEC(0.05s) 重取 ±2px 抖动、末尾 0.25s 淡出。
 * 差别只有两点：贴图换成 DeepCold.png，锚点从爆炸落点改成屏幕中央
 * （深寒是全场事件，没有落点）。
 * DeepCold.png 由用户给的「深寒.png」按同一 200x200 画布 / 同一 bbox
 * 预处理，所以 k / dw 这一套换算可以原样照搬。 */
static void draw_deep_cold_screen_fx(const Game *world) {
    if (!world || world->deep_cold_txt_t <= 0.0f) return;
    float age = DEEP_COLD_TXT_SEC - world->deep_cold_txt_t;
    if (age < 0.0f) age = 0.0f;
    if (age >= DEEP_COLD_TXT_SEC) return;
    const char *txt = "effects/doom_explosion/DeepCold.png";
    int local = 0, count = 0;
    vita2d_texture *t = png_sprite_page(txt, 1, 0, &local, &count);
    if (!t || count <= 0) return;
    float k = DOOM_TEXT_W / 172.0f;
    float dw = 200.0f * k;
    float fade = age > DEEP_COLD_TXT_SEC - 0.25f
               ? (DEEP_COLD_TXT_SEC - age) / 0.25f : 1.0f;
    if (fade < 0.0f) fade = 0.0f;
    int a = (int)(255.0f * fade);
    int step = (int)(age / DOOM_SHAKE_STEP_SEC);
    float jx = (float)(((step * 37 + 11) % 5) - 2) * 0.8f;
    float jy = (float)(((step * 53 + 7) % 5) - 2) * 0.8f;
    float cx = (float)SCREEN_W * 0.5f + S(jx);
    float cy = (float)SCREEN_H * 0.45f + S(jy);
    vita2d_draw_texture_tint_part_scale(t,
        cx - S(dw) * 0.5f, cy - S(dw) * 0.5f,
        0.0f, 0.0f, 200.0f, 200.0f,
        S(dw) / 200.0f, S(dw) / 200.0f, RGBA8(255, 255, 255, a));
}
#endif /* DOOM_SHOW_ENABLE */

static void draw_suns(const Game *world) {
    /* v197：IZM 的 BrainSun 掉落物用原作 SunBrain.png（pck 解码），
     * 不是普通阳光贴图，也不是手绘。共用同一个池 / 同一套收集入账，
     * 只有这里的绘制按 s->brain 分叉。 */
    vita2d_texture *brain = world->izm_mode ? izm_art(IZM_TEX_SUNBRAIN) : NULL;
    /* v303 科技阳光（全息向日葵产出）：独立贴图 assets/game/TechSun.png，
     * 16 帧 / 128px 一格，与普通阳光同一套尺寸与收集链路，只换这张图。 */
    Sprite *techsun = spr(S_TECHSUN);
    /* v305 灵感（金色感叹号）：单帧 PNG，懒加载，缺图时静默退回普通阳光绘制。
     * 源图 235x911（透明底），按高度等比缩放，别拉伸成方块。 */
    vita2d_texture *insp_tex = battle_render_assets_get(BART_INSPIRATION);
    /* 阳光 */
    for (int i = 0; i < SUN_POOL_MAX; i++) {
        const Sun *s = &world->suns[i];
        if (!s->used) continue;
        if (s->insp && insp_tex) {
            float age = SUN_LIFETIME_SEC - s->life;
            if (age < 0.0f) age = 0.0f;
            float k = (s->life < SUN_FADE_SEC) ? (s->life / SUN_FADE_SEC) : 1.0f;
            if (k < 0.0f) k = 0.0f;
            float h = S(58.0f);
            if (s->flying) {
                float t = s->fly_t > 1.0f ? 1.0f : s->fly_t;
                h *= 1.0f - 0.5f * t;      /* 被吸进卡槽时略微缩小 */
                k = 1.0f;                   /* 飞行中保持满亮度 */
            } else if (age < SUN_POP_IN_SEC) {
                h *= SUN_POP_IN_START + (1.0f - SUN_POP_IN_START) * (age / SUN_POP_IN_SEC);
            }
            float w = h * 235.0f / 911.0f;
            vita2d_draw_texture_tint_part_scale(insp_tex,
                    s->x - w*0.5f, s->y - h*0.5f, 0.0f, 0.0f, 235.0f, 911.0f,
                    w/235.0f, h/911.0f,
                    RGBA8(255,255,255,(int)(255.0f*k)));
            continue;
        }
        /* 原作 TowerDefenseSunBase：不是「大小两张图」，是同一套 Idle 动画
         * 按价值缩放 —— 25 阳光 1 倍、50 阳光 2 倍（封顶 2 倍）、15 阳光 0.6 倍。
         * 出现瞬间先缩到 0.25 倍，再在 0.1 秒内 Tween 到目标倍率。 */
        float age = SUN_LIFETIME_SEC - s->life;
        if (age < 0.0f) age = 0.0f;
        float scale = sun_visual_scale(s->value);
        /* v114 飞行中的阳光（正飞向卡槽）不再做 pop-in / 淡出，用完整亮度，
         * 只在接近卡槽时略微缩小，显得被「吸进去」。 */
        if (s->flying) {
            float t = s->fly_t;
            if (t > 1.0f) t = 1.0f;
            scale *= 1.0f - 0.5f * t;
            float side = S(SUN_VIS_SIZE) * scale;
            int frame = (int)(age * SUN_ANIM_FPS) % SUN_FRAMES;
            if (frame < 0) frame = 0;
            if (s->special_kind == SUN_SPECIAL_TECH && techsun && techsun->tex)
                draw_sprite_tint(techsun, s->x - side * 0.5f, s->y - side * 0.5f, side, frame, RGBA8(255,255,255,255));
            else if (s->brain && brain)
                izm_draw_icon_tint(brain, s->x, s->y, side, RGBA8(255,255,255,255));
            else
                draw_sprite_tint(spr(S_SUN), s->x - side * 0.5f, s->y - side * 0.5f, side, frame, s->special_kind == SUN_SPECIAL_MAGIC ? RGBA8(218,120,255,255) : RGBA8(255,255,255,255));
            continue;
        }
        if (age < SUN_POP_IN_SEC)
            scale *= SUN_POP_IN_START + (1.0f - SUN_POP_IN_START) * (age / SUN_POP_IN_SEC);
        float side = S(SUN_VIS_SIZE) * scale;
        /* 原作 Idle 是 61 帧 / 60fps 的脉动循环，这里抽成 SUN_FRAMES 帧播放。
         * 帧号按**每颗阳光自己的年龄**推，同时掉落的几颗自然错峰。 */
        int frame = (int)(age * SUN_ANIM_FPS) % SUN_FRAMES;
        if (frame < 0) frame = 0;
        /* 最后 1.5 秒淡出 */
        float k = (s->life < SUN_FADE_SEC) ? (s->life / SUN_FADE_SEC) : 1.0f;
        if (k < 0.0f) k = 0.0f;
        unsigned int tint = s->special_kind == SUN_SPECIAL_MAGIC
            ? RGBA8(218, 120, 255, (int)(255 * k)) : RGBA8(255, 255, 255, (int)(255 * k));
        if (s->special_kind == SUN_SPECIAL_TECH && techsun && techsun->tex)
            draw_sprite_tint(techsun, s->x - side * 0.5f, s->y - side * 0.5f, side, frame, tint);
        else if (s->brain && brain)
            izm_draw_icon_tint(brain, s->x, s->y, side, tint);
        else
            draw_sprite_tint(spr(S_SUN), s->x - side * 0.5f, s->y - side * 0.5f, side, frame, tint);
    }


}

static void draw_rake(const Game *world) {
    if(!world->rake.active)return;
    int kind=world->rake.sun?1:0;
    vita2d_texture *rake_tex=battle_render_assets_get(kind?BART_RAKE_SUN:BART_RAKE);
    if(!rake_tex)return;
    int frame=world->rake.phase==0?0:world->rake.phase==1?(int)(world->rake.elapsed*20.0f):7;
    if(frame>7)frame=7;
    float x=cell_cx(world->rake.col)+S(-47.0f);
    float y=cell_foot(world->rake.row)+S(roof_dy_col(world,world->rake.col)+terrain_dy_cell(world->rake.row,world->rake.col)-20.0f)-22.0f;
    vita2d_draw_texture_part_scale(rake_tex,x,y,(float)(frame*113),0,113,112,WORLD_SCALE,WORLD_SCALE);
}

static void draw_packets(const Game *world) {
    /* v38 草坪上的免费种子卡（备用物资掉的 packet）/ 卡片雨：
     * 一张小卡片立在地上，最后 5 秒闪烁提示快消失。
     * 卡面直接用植物的图集区域，点一下收进卡槽。
     *
     * v115：旧版只画一块 40x40 米色底 + 图鉴卡面，对后补的 59 株来说
     * 那张卡面就是透明底立绘，看着「只掉了个植物」。现在铺原作
     * PacketNormal 卡框并整体放大 50%（40 -> 60），命中半径同步放大。 */
    for (int i = 0; i < PACKET_POOL_MAX; i++) {
        const Packet *pk = &world->packets[i];
        if (!pk->used) continue;
        if (world->selected_packet!=i+1 && pk->life < 5.0f && (((int)(pk->life * 4.0f)) & 1)) continue;
        float w = PACKET_CARD_W, h = PACKET_CARD_H;
        float x = pk->x - w * 0.5f, y = pk->y - h - 6.0f;
        draw_plant_packet_card(pk->plant_type,x,y,w,h);
        if(world->selected_packet==i+1) {
            vita2d_draw_rectangle(x,y+h-3,w,3,RGBA8(255,225,80,255));
            vita2d_draw_rectangle(x,y,3,h,RGBA8(255,225,80,255));
            vita2d_draw_rectangle(x+w-3,y,3,h,RGBA8(255,225,80,255));
        }
        vita2d_draw_rectangle(x, y, w, 3, world->selected_packet==i+1 ? RGBA8(255,225,80,255) : RGBA8(126, 100, 44, 255));
    }
}

static void draw_coins(const Game *world) {
    /* v74 几何占位 → v121 原版 PvZ1 reanim 分件贴图（rendering/coin_art.c）。
     * 淡出系数 k 的算法保持 v118/v119 原样；飞行、到账、拾取半径都不在这里。 */
    for (int i = 0; i < COIN_POOL_MAX; i++) {
        const Coin *c = &world->coins[i];
        if (!c->used) continue;
        /* v118/v119：飞行中不再推进 life，也不该因落地前的寿命淡出；
         * flying==2 是抵达钱袋后按原作 0.25s 做的 modulate:a→0 淡出。 */
        float k;
        if (c->flying == 2) k = 1.0f - c->fly_t;   /* 0.25s 淡出 */
        else if (c->flying) k = 1.0f;
        else k = (c->life < SUN_FADE_SEC) ? (c->life / SUN_FADE_SEC) : 1.0f;
        if (k < 0.0f) k = 0.0f;

        /* v201：掉落池里有非货币类了（巧克力 / 禅境盆栽）。
         * 它们不走金币 reanim，各画一张静态图标，尺寸与金币接近即可。 */
        if (c->kind == COIN_KIND_CHOCOLATE) {
            Sprite *sp = spr(S_CHOCOLATE);
            /* v234：巧克力按**原始分辨率**画（57x66 乘世界缩放 ≈ 60px 高），
             * 旧代码把它压到 34px 高，在草坪上比金币还小一圈。
             * 同时补一圈底辉光 —— 巧克力不是币，走不到 coin_art_draw 的
             * 分件链路，得单独借 CoinGlow。 */
            float ch = 66.0f * WORLD_SCALE;
            coin_art_glow(c->x, c->y, ch * 2.0f, 0.85f * k);
            if (sp && sp->tex && sp->h > 0) {
                float kk = WORLD_SCALE;
                float ww = (float)sp->w * kk;
                float hh = (float)sp->h * kk;
                vita2d_draw_texture_tint_part_scale(sp->tex,
                    c->x - ww * 0.5f, c->y - hh * 0.5f,
                    0.0f, 0.0f, (float)sp->w, (float)sp->h, kk, kk,
                    RGBA8(255, 255, 255, (int)(255 * k)));
            } else {
                vita2d_draw_rectangle(c->x - 12.0f, c->y - 15.0f, 24.0f, 30.0f,
                                      RGBA8(96, 56, 28, (int)(255 * k)));
                vita2d_draw_rectangle(c->x - 12.0f, c->y - 5.0f, 24.0f, 8.0f,
                                      RGBA8(226, 194, 128, (int)(255 * k)));
            }
            continue;
        }
        if (c->kind == COIN_KIND_ZEN_PLANT) {
            /* v202：掉在地上的是原版礼盒（Present.png），点开的瞬间切
             * PresentOpen.png 再消失 —— 原作 Coin::COIN_PRESENT_PLANT 走的就是
             * IMAGE_PRESENT / IMAGE_PRESENTOPEN 这一对。
             * 不再画植物卡面：卡面会提前剧透里面是什么，原版也是拆开才知道。 */
            Sprite *sp = spr(c->flying == 2 ? S_PRESENT_OPEN : S_PRESENT);
            /* v234：礼盒同样补底辉光（金色礼物光），并让淡出走 tint，
             * 与币一起消失而不是"到点硬消失"。直径按它实际的 44px 显示高
             * 算（1.9 倍），不要拿 80px 的原图去算 —— 那会大出近一倍。 */
            coin_art_glow(c->x, c->y, 44.0f * 1.9f, 0.9f * k);
            if (sp && sp->tex && sp->h > 0) {
                float kk = 44.0f / (float)sp->h;      /* 约金币两倍高，够醒目 */
                float ww = (float)sp->w * kk;
                float hh = (float)sp->h * kk;
                vita2d_draw_texture_tint_part_scale(sp->tex,
                    c->x - ww * 0.5f, c->y - hh * 0.5f,
                    0.0f, 0.0f, (float)sp->w, (float)sp->h, kk, kk,
                    RGBA8(255, 255, 255, (int)(255 * k)));
            } else {
                /* 贴图没加载出来时的兜底：红盒 + 白丝带，至少还能看见能点。 */
                vita2d_draw_rectangle(c->x - 16.0f, c->y - 18.0f, 32.0f, 34.0f,
                                      RGBA8(186, 32, 40, 255));
                vita2d_draw_rectangle(c->x - 16.0f, c->y - 6.0f, 32.0f, 8.0f,
                                      RGBA8(236, 226, 210, 255));
            }
            continue;
        }

        int art;
        switch (c->kind) {
        case COIN_KIND_DIAMOND: art = COIN_ART_DIAMOND; break;
        case COIN_KIND_SILVER:  art = COIN_ART_SILVER;  break;
        default:                art = COIN_ART_GOLD;    break;
        }
        /* v133：相位改为全局动画时钟，飞行途中金币照样翻转、钻石照样闪。
         * scale 与世界坐标一致，用 WORLD_SCALE。 */
        if (coin_art_draw(art, c->x, c->y, WORLD_SCALE, k, coin_art_time())) continue;

        /* 贴图加载失败时的兜底：保留 v74 几何占位，至少还能看见并可拾取。 */
        if (c->kind == COIN_KIND_DIAMOND) {
            float r = 9.0f;
            unsigned int tint = RGBA8(120, 200, 255, (int)(255 * k));
            vita2d_draw_rectangle(c->x - r, c->y - r, r * 2, r * 2, tint);
            vita2d_draw_rectangle(c->x - r * 0.6f, c->y - r * 0.6f, r * 1.2f, r * 1.2f,
                                  RGBA8(200, 240, 255, (int)(255 * k)));
        } else if (c->kind == COIN_KIND_SILVER) {
            unsigned int tint = RGBA8(215, 220, 228, (int)(255 * k));
            vita2d_draw_fill_circle(c->x, c->y, 9.0f, tint);
            vita2d_draw_fill_circle(c->x, c->y, 5.0f, RGBA8(245, 248, 252, (int)(255 * k)));
        } else {
            unsigned int tint = RGBA8(250, 210, 60, (int)(255 * k));
            vita2d_draw_fill_circle(c->x, c->y, 9.0f, tint);
            vita2d_draw_fill_circle(c->x, c->y, 5.0f, RGBA8(255, 240, 140, (int)(255 * k)));
        }
    }
}

/* v165 砸罐子的罐子与锤子。
 * 罐子贴图来自 pck 的 Asset/Anime/Character/Vase/.../Vase*.res（80x101，
 * 第 0 帧 = 完整罐，第 1 帧 = 砸开后露出的空内胆），锤子来自
 * Asset/Anime/Effect/Hammer/Hammer.res 的 OpenPot（36 帧 @60fps）。
 * 两者都是原作舞台像素，绘制时乘 WORLD_SCALE。
 * v196：锚点不再是「贴图底边贴格底」，改为原版 GridItem::DrawScaryPot()
 * 的「格左上 + (-5,-15)」，与命中框 / 锤子共用 battle_vase.h 的 vase_pose()。 */
/* v166：罐子被照亮时露出来的内容（原作 _packetShow 那张卡）。
 * 植物 -> 复用选卡界面的完整卡（卡框 + 图鉴卡面），与「砸出来的就是这张卡」
 * 保持一致；僵尸 -> 没有卡面资源，直接画一帧走路姿态的立绘。 */
static void draw_vase_content(const Vase *v, float cx, float foot) {
    if (v->packet > 0 && v->packet <= TD_PLANT_COUNT) {
        float w = 40.0f, h = 50.0f;
        draw_plant_packet_card(v->packet, cx - w * 0.5f, foot - h - 4.0f, w, h);
    } else if (v->packet < 0) {
        int zt = -v->packet - 1;
        if (zt < 0 || zt >= TD_ZOMBIE_DEF_COUNT) return;
        float h = 56.0f;
        zombie_sprite_set_no_commit(1);
        zombie_sprite_set_tint(0xFFFFFFFFu);
        zombie_sprite_set_squash(1.0f, 1.0f);
        zombie_sprite_set_visual(0);
        draw_zombie_sprite(zt, cx, foot - h, h, ZS_WALK, 0, 0.0f,
                           0, 1.0f, 0, 0, 0);
        zombie_sprite_set_no_commit(0);
        zombie_sprite_set_tint(0xFFFFFFFFu);
    }
}

/* v196：罐子的脚底投影。用户要求「复用植物 / 僵尸的那套投影」——
 * 原版 GridItem::DrawScaryPot() 本来就有一圈 IMAGE_PLANTSHADOW2 @1.3，
 * 所以这里直接调植物 / 僵尸 / 墓碑共用的 draw_char_shadow()（同一张
 * S_CHAR_SHADOW 椭圆、同一套「中心压在脚线上」的锚点、同一套 S() 换算），
 * 不新增任何素材。
 *
 * 画在 draw_vases() 之前：影子是地面层，罐身压住它。
 * ground 取「罐底再往上 8px」（v197，CHAR_SHADOW_PROP_DY）：罐底是画布
 * 底边、下方还有一圈罐脚厚度，椭圆压在底边上会露到罐子前面；整体上提后
 * 才像被罐身压住。 */
static void draw_vase_shadows(const Game *world) {
    Sprite *sh = spr(S_CHAR_SHADOW);
    if (!sh || !sh->tex) return;
    for (int i = 0; i < VASE_POOL_MAX; i++) {
        const Vase *v = &world->vases[i];
        if (!v->used) continue;
        VasePose p;
        vase_pose(world, v, &p);
        /* v257：影子不走罐身那条整体偏移。p.x 里含 VASE_BODY_EXTRA_X，
         * 先扣掉，再叠加影子自己的 (-31,-47) 屏幕像素位移（v270 把 x 从
         * -38 右移 7px）；draw_char_shadow 的 cx / ground 都是屏幕坐标。 */
        float sx = p.x + p.w * 0.5f - VASE_BODY_EXTRA_X + VASE_SHADOW_NUDGE_X;
        float sy = p.y + p.h - S(VASE_SHADOW_LIFT_W) + CHAR_SHADOW_PROP_DY
                   + VASE_SHADOW_NUDGE_Y;
        draw_char_shadow(sh, sx, sy, VASE_SHADOW_SCALE, 1.0f);
    }
}

static void draw_vases(const Game *world, int row) {
    int first = 0;
    while (first < VASE_POOL_MAX && (!world->vases[first].used || world->vases[first].row != row))
        ++first;
    if (first == VASE_POOL_MAX) return;
    /* 罐壳只有 3 种，先一次性取好本帧要用的帧条，避免每个罐都查一次
     * png_sprite_page（最密的关一屏能有 60+ 个罐）。
     * 每个罐壳的 2 帧（0=完整罐前壳 / 1=砸开后的空内胆）都在同一页里，
     * 这里把两帧的**源数据 x 偏移**一次算好：源坐标必须带 local*fw，
     * 否则每页只有第 0 格被取到（v165 首版漏了这个，只是因为一直画第 0 帧
     * 才没暴露）。 */
    vita2d_texture *tex3[VASE_ART_SHELLS];
    int fw3[VASE_ART_SHELLS], fh3[VASE_ART_SHELLS];
    int off0[VASE_ART_SHELLS], off1[VASE_ART_SHELLS];
    int any = 0;
    for (int s = 0; s < VASE_ART_SHELLS; s++) {
        tex3[s] = 0;
        fw3[s] = fh3[s] = 0;
        off0[s] = off1[s] = 0;
        int local = 0, count = 0;
        vita2d_texture *tex = png_sprite_page(VASE_ART[s].path,
                                              VASE_ART[s].frames, 0,
                                              &local, &count);
        if (!tex || count <= 0) continue;
        int fw = vita2d_texture_get_width(tex) / count;
        int fh = vita2d_texture_get_height(tex);
        if (fw <= 0 || fh <= 0) continue;
        tex3[s] = tex;
        fw3[s] = fw;
        fh3[s] = fh;
        off0[s] = local * fw;
        off1[s] = (local + 1 < count) ? (local + 1) * fw : local * fw;
        any = 1;
    }
    if (!any) return;

    for (int i = first; i < VASE_POOL_MAX; i++) {
        const Vase *v = &world->vases[i];
        if (!v->used || v->row != row) continue;
        int shell = v->shell;
        if (shell < 0 || shell >= VASE_ART_SHELLS) shell = 0;
        vita2d_texture *tex = tex3[shell];
        if (!tex) continue;
        int fw = fw3[shell], fh = fh3[shell];
        if (fw <= 0 || fh <= 0) continue;
        /* v196：位置全部来自 vase_pose()（与命中 / 锤子同一套几何）。
         * 旧实现在这里又写了一遍 cell_cx / cell_bottom 公式，和
         * vase_hit_pixel() 各算一份，改一处就会「看着点到了判定在别处」。 */
        VasePose p;
        vase_pose(world, v, &p);
        /* 贴图按 fw x fh 乘 WORLD_SCALE 画，尺寸正好等于 p.w x p.h（catalog
         * 的 80x101 就是帧尺寸），所以命中框与画出来的罐身严丝合缝。 */
        float dx = p.x, dy = p.y;
        /* 正在挥锤的罐子轻微抖动（原作 press 时罐身不动，锤子动；
         * 这里只做 1px 位移让「点到了」有反馈，不改贴图本身）。 */
        if (v->hammer_t > 0.0f) dx += (float)(((int)(v->hammer_t * 60.0f)) & 1) - 0.5f;

        /* 1) 内胆层：砸开后的空罐内部，只有前壳淡出时才看得见。 */
        if (v->reveal > 0.01f) {
            vita2d_draw_texture_part_tint_scale_rotate(
                tex, dx, dy, (float)off1[shell], 0.0f,
                (float)fw, (float)fh, WORLD_SCALE, WORLD_SCALE, 0.0f,
                RGBA8(255, 255, 255, 255));
        }
        /* 2) 内容：原作 _packetShow 那张卡，被前壳盖着；前壳透明后露出来。
         * v196：中心取罐身矩形（vase_pose），不再单独算一遍格心。 */
        if (v->reveal > 0.01f && v->packet != 0)
            draw_vase_content(v, p.x + p.w * 0.5f, p.y + p.h);
        /* 3) 前壳层：完整罐。被照亮时 alpha 按 reveal 线性压到 0。 */
        int shell_a = (int)(255.0f * (1.0f - v->reveal));
        if (shell_a < 0) shell_a = 0;
        if (shell_a > 0)
            vita2d_draw_texture_part_tint_scale_rotate(
                tex, dx, dy, (float)off0[shell], 0.0f,
                (float)fw, (float)fh, WORLD_SCALE, WORLD_SCALE, 0.0f,
                RGBA8(255, 255, 255, shell_a));
    }
}

static void draw_vase_hammer(const Game *world) {
    const Vase *v = vase_swinging(world);
    if (!v) return;
    int frame = (int)(v->hammer_t * VASE_HAMMER_FPS);
    if (frame >= VASE_HAMMER_FRAMES) frame = VASE_HAMMER_FRAMES - 1;
    if (frame < 0) frame = 0;
    int local = 0, count = 0;
    vita2d_texture *tex = png_sprite_page(VASE_HAMMER_PATH, VASE_HAMMER_FRAMES,
                                          frame, &local, &count);
    if (!tex || count <= 0) return;
    int fw = vita2d_texture_get_width(tex) / count;
    int fh = vita2d_texture_get_height(tex);
    if (fw <= 0 || fh <= 0) return;
    float dw = (float)fw * WORLD_SCALE, dh = (float)fh * WORLD_SCALE;
    /* 画布原点 (VASE_HAMMER_OX, VASE_HAMMER_OY) 是 OpenPot 全帧包围盒的左上角，
     * 这里把整块画布居中到罐子身上：水平居中，垂直以罐身中线为准。
     * v196：罐身中心改取 vase_pose()，与罐体 / 命中框同一套坐标。 */
    VasePose pp;
    vase_pose(world, v, &pp);
    float cx = pp.x + pp.w * 0.5f;
    float cy = pp.y + pp.h * 0.5f;
    float dx = cx - dw * 0.5f;
    float dy = cy - dh * 0.5f;
    vita2d_draw_texture_part_tint_scale_rotate(
        tex, dx, dy, (float)(local * fw), 0.0f,
        (float)fw, (float)fh, WORLD_SCALE, WORLD_SCALE, 0.0f,
        RGBA8(255, 255, 255, 255));
}

/* v167 锤僵尸：锤子跟着指针走（原作 TowerDefenseHammerMode._Input() 里
 * `hammer.GlobalPosition = GetGlobalMousePosition()`，与按不按下无关）。
 * 不挥锤时画第 0 帧（举起姿态），挥锤时按 hammer_t 取 WhackZombie 的对应帧。 */
static void draw_hammer_cursor(const Game *world) {
    if (!world->hammer_mode) return;
    const int frames = VASE_WHACK_FRAMES;
    int frame = 0;
    if (world->hammer_t > 0.0f) {
        /* v181：按挥锤进度比例取**完整** 41 帧动画，而不是按固定 60fps 取帧。
         * 这样把 HAMMER_STRIKE_SEC 压到 0.10s（v277）时，整段挥锤依旧是
         * 「举起→砸下」的完整动作，只是更快，不会出现只播前几帧就归零的
         * 「半截挥锤」。 */
        float k = world->hammer_t / HAMMER_STRIKE_SEC;
        if (k > 1.0f) k = 1.0f;
        frame = (int)(k * (frames - 1) + 0.5f);
        if (frame < 0) frame = 0;
        if (frame >= frames) frame = frames - 1;
    }
    int local = 0, count = 0;
    vita2d_texture *tex = png_sprite_page(VASE_WHACK_PATH, frames, frame,
                                          &local, &count);
    if (!tex || count <= 0) return;
    int fw = vita2d_texture_get_width(tex) / count;
    int fh = vita2d_texture_get_height(tex);
    if (fw <= 0 || fh <= 0) return;
    float hx, hy;
    hammer_pos(world, &hx, &hy);
    /* (VASE_WHACK_OX, VASE_WHACK_OY) 是 WhackZombie 全帧变换包围盒相对**角色
     * 原点**（= 指针位置）的左上角，所以直接加偏移还原即可。
     * 这里**不能**像砸罐锤那样居中 —— 那个锤子是砸固定格子的罐子，居中才对齐；
     * 这个锤子必须和手指像素对齐，偏一点就会「看着砸中了其实没中」。 */
    float dx = hx + VASE_WHACK_OX * WORLD_SCALE;
    float dy = hy + VASE_WHACK_OY * WORLD_SCALE;
    vita2d_draw_texture_part_tint_scale_rotate(
        tex, dx, dy, (float)(local * fw), 0.0f,
        (float)fw, (float)fh, WORLD_SCALE, WORLD_SCALE, 0.0f,
        RGBA8(255, 255, 255, 255));
}

/* v174：占格障碍（墓碑 / 符文石 / 银箱 / 金箱）的脚底阴影。
 *
 * 用户要求「在墓碑下加一个投影，复用僵尸、植物的那个投影」——所以这里
 * 直接调与植物 / 僵尸同一个 draw_char_shadow()：同一张 char_shadow.png
 * （S_CHAR_SHADOW，86x36 软边椭圆）、同一套「中心压在脚线上」的锚点
 * （char_shadow_center_y + CHAR_SHADOW_GROUND_SINK），不新增任何素材。
 *
 * 画在 draw_graves() **之前**：影子是地面层，石碑压住它；而植物/僵尸的
 * 影子那趟（draw_character_shadows）排在墓碑之后，角色踩到碑格时影子
 * 仍会盖在碑面上，属既有观感，本次不动。
 *
 * 脚线取精灵内容的底边：图集每格 128px 里最下面 4px 是空的，土堆下沿在
 * 124/128 处，与 grave_art_draw() 里 bx/by/bw/bh 同一套换算。
 * 出土过程中影子由浅到实（rise 0→1），落地后与原作的固定影子一致。
 * v197（用户：「墓碑的阴影应该再往上 8px」）：土堆下沿还有一圈厚度，
 * 椭圆压在它上面像掉在碑前，统一叠 CHAR_SHADOW_PROP_DY 再上提 8。 */
#define GRAVE_SHADOW_SCALE 0.90f   /* 86*0.9≈70px 宽：比碑身(0.8 格≈58px)宽一圈，两侧露头 */
static void draw_grave_shadows(const Game *world) {
    Sprite *sh = spr(S_CHAR_SHADOW);
    if (!sh || !sh->tex) return;
    for (int i = 0; i < GRAVE_POOL_MAX; i++) {
        const Grave *gv = &world->graves[i];
        if (!gv->used) continue;
        float x = W2SX(GRID_X + (float)gv->col * CELL_W);
        float y = W2SY(GRID_Y + (float)gv->row * CELL_H + world->roof_dy[gv->col]);
        float cw = S(CELL_W), ch = S(CELL_H);
        float bw = cw * 0.80f, bh = ch * 0.80f;   /* 与 draw_graves 同源 */
        float ground = y + ch * 0.12f + bh * (124.0f / 128.0f);
        float k = (gv->rise >= 1.0f) ? 1.0f : (0.35f + 0.65f * gv->rise);
        draw_char_shadow(sh, x + cw * 0.5f,
                         ground + CHAR_SHADOW_PROP_DY,
                         GRAVE_SHADOW_SCALE * k, 1.0f);
    }
}

static void draw_graves(const Game *world, int row) {
    /* v74 墓碑格 / v80 宝箱格：都是占格障碍，按 kind 分开画。 */
    for (int i = 0; i < GRAVE_POOL_MAX; i++) {
        const Grave *gv = &world->graves[i];
        if (!gv->used || gv->row != row) continue;
        float x = W2SX(GRID_X + (float)gv->col * CELL_W);
        float y = W2SY(GRID_Y + (float)gv->row * CELL_H + world->roof_dy[gv->col]);
        float cw = S(CELL_W), ch = S(CELL_H);
        float gx = x + cw * 0.5f;

        if(gv->kind==GRAVE_KIND_DUCK_TUBE){
            vita2d_texture *tube = battle_render_assets_get(BART_DUCK_TUBE);
            if(tube){float tw=vita2d_texture_get_width(tube),th=vita2d_texture_get_height(tube);
                float scale=S(1.0f);
                float bottom=cell_bottom(gv->row)+S(terrain_dy_x(gv->row,gv->anchor_x));
                vita2d_draw_texture_scale(tube,gv->anchor_x-tw*scale*0.5f,bottom-th*scale,scale,scale);}
            continue;
        }
        /* v84：优先用 pck 逆向出的原作图集（墓碑 / 符文石 / 银箱 / 金箱 +
         * 破土土堆）。rise < 1 时只画露出地面的上半段 = 从地里钻出来。
         * 图集缺失时才回退到下面那套早期几何占位。 */
        {
            float bw = cw * 0.80f, bh = ch * 0.80f;
            float bx = gx - bw * 0.5f, by = y + ch * 0.12f;
            if (grave_art_draw(gv->kind, gv->variant, bx, by, bw, bh, gv->rise)) continue;
        }

        if (gv->kind == TD_GRAVE_LOOK_RUNE) {
            /* 符文石：深蓝石柱 + 顶部斜切面 + 三道青色符文。
             * 宝藏岛场景右侧那排就是它（原作 RuneStones/RuneStonesLow）。 */
            float rw = cw * 0.54f, rh = ch * 0.60f;
            float rx = gx - rw * 0.5f, ry = y + ch * 0.30f;
            unsigned int stone = RGBA8(48, 68, 104, 255);
            unsigned int edge  = RGBA8(28, 42, 68, 255);
            unsigned int face  = RGBA8(72, 100, 144, 255);
            unsigned int rune  = RGBA8(96, 220, 240, 255);
            vita2d_draw_rectangle(rx, ry, rw, rh, stone);
            vita2d_draw_rectangle(rx - 2.0f, ry + rh, rw + 4.0f, 4.0f, edge);
            vita2d_draw_rectangle(rx + rw * 0.18f, ry - 7.0f, rw * 0.64f, 8.0f, face);
            for (int k = 0; k < 3; k++) {
                float yy = ry + rh * (0.18f + 0.22f * (float)k);
                vita2d_draw_rectangle(rx + rw * 0.26f, yy, rw * 0.48f, 4.0f, rune);
            }
            continue;
        }
        if (gv->kind == TD_GRAVE_LOOK_CHEST_COIN || gv->kind == TD_GRAVE_LOOK_CHEST_GOLD) {
            /* 宝箱：箱体 + 拱形盖 + 锁扣。金色箱更亮、带高光条。 */
            int gold = (gv->kind == TD_GRAVE_LOOK_CHEST_GOLD);
            unsigned int body  = gold ? RGBA8(196, 148, 52, 255) : RGBA8(146, 132, 112, 255);
            unsigned int dark  = gold ? RGBA8(136, 96, 26, 255)  : RGBA8(104, 92, 78, 255);
            unsigned int lid   = gold ? RGBA8(232, 188, 84, 255) : RGBA8(176, 160, 138, 255);
            unsigned int shine = gold ? RGBA8(255, 232, 150, 255) : RGBA8(214, 202, 184, 255);
            float bw = cw * 0.66f, bh = ch * 0.30f;
            float bx = gx - bw * 0.5f, by = y + ch * 0.50f;
            /* 箱身 */
            vita2d_draw_rectangle(bx, by, bw, bh, body);
            /* 底座阴影 */
            vita2d_draw_rectangle(bx - 3.0f, by + bh, bw + 6.0f, 4.0f, dark);
            /* 拱形盖（两个矩形叠出圆角感） */
            vita2d_draw_rectangle(bx - 2.0f, by - bh * 0.52f, bw + 4.0f, bh * 0.60f, lid);
            vita2d_draw_fill_circle(bx + bw * 0.5f, by - bh * 0.50f, bw * 0.30f, lid);
            /* 盖子描边 + 正面高光 */
            vita2d_draw_rectangle(bx - 2.0f, by - 2.0f, bw + 4.0f, 3.0f, dark);
            vita2d_draw_rectangle(bx + bw * 0.18f, by + 3.0f, bw * 0.14f, bh * 0.72f, shine);
            /* 锁扣 */
            vita2d_draw_rectangle(gx - 4.0f, by - 4.0f, 8.0f, 10.0f, shine);
            vita2d_draw_rectangle(gx - 2.0f, by + 1.0f, 4.0f, 4.0f, dark);
            continue;
        }

        /* 墓碑主体（圆顶石牌） */
        float gy = y + ch * 0.42f;
        vita2d_draw_rectangle(gx - 14.0f, gy, 28.0f, 34.0f, RGBA8(95, 92, 88, 255));
        vita2d_draw_fill_circle(gx, gy, 14.0f, RGBA8(110, 106, 100, 255));
        vita2d_draw_rectangle(gx - 6.0f, gy + 6.0f, 12.0f, 22.0f, RGBA8(70, 67, 63, 255));
        /* 底座 */
        vita2d_draw_rectangle(gx - 18.0f, gy + 34.0f, 36.0f, 6.0f, RGBA8(80, 77, 73, 255));
    }
}


/* ---- v134：选中植物后跟着指针的半透明「种植影子」 ----------------------
 * 原作从拿起卡那一刻起就有 PreviewSprite 跟着手，移植版此前只有一个黄色
 * 光标框，所以「拖着卡去草坪」看不出会落在哪、也就不像能拖放。
 * 这里画的是「这株植物刚种下时的待机第 0 帧」，叠 alpha 画在指针所指的格上
 * （v140 起与战场实体共用 plant_visual_pose + plant_sprite_draw_ex_tint）：
 *   · PC 鼠标 / 手指：吸附到指针所在格；指针在草坪外则跟着指针飘并转红，
 *     提示这一下种不下去；
 *   · 纯手柄（无指针）：退回 cursor_row/col 那一格。
 * 纯绘制，不碰任何玩法状态；合法性只做视觉提示，真正的判定仍在动作层。 */
static int ghost_plant_type(const Game *w) {
	if (!w || w->state != ST_PLAY || w->shovel || w->cannon_armed) return 0;
	if (w->selected_packet > 0 && w->selected_packet <= PACKET_POOL_MAX) {
		const Packet *pk = &w->packets[w->selected_packet - 1];
		return pk->used ? pk->plant_type : 0;
	}
	if (!w->card_focus || w->seed_count <= 0 || w->selected < 0 ||
	    w->selected >= w->seed_count || w->selected + 1 >= P_KIND_COUNT) return 0;
	const Seed *sd = &w->seeds[w->selected + 1];
	if (sd->zombie_type > 0) return 0;   /* 僵尸卡没有植物立绘，交给光标框 */
	return sd->plant_type;
}

/* v159：半透明植物虚影的统一绘制入口。
 * 种植前跟着光标的影子（draw_plant_ghost）与「观星」关卡里固定在提示格上的
 * 影子（draw_lookstar_previews）走的是**同一条链路**：构造一株刚落位的假
 * 植物 -> plant_visual_pose() 算锚点 -> plant_sprite_draw_ex_tint() 叠 alpha。
 * 原作 EnsureCheckPreview() 同样取 GetCharacterSprite(packetName) 的待机首帧、
 * 设 meshColor.A=previewOpacity、pause=true，只是位置固定在 gridPos。
 * v140：visual_time=0 即待机第 0 帧，与 plant_place_init() 落位后的第一帧一致；
 * v144：虚影只画植物本体，不加任何落点底衬 / 矩形提示。 */
static void draw_plant_preview_at(const Game *w, int pt, int pose_r, int pose_c,
                                  float drift_x, float drift_y,
                                  int gray, int gold, unsigned int tint) {
	if (!w || pt < 1 || pt > TD_PLANT_COUNT) return;
	Plant fake;
	memset(&fake, 0, sizeof(fake));   /* 同 plant_place_init() 的落位起点 */
	fake.used = 1;
	fake.type = pt;
	fake.row = pose_r; fake.col = pose_c;
	fake.slot = TD_SLOT_GROUND;
	fake.visual_time = 0.0f;          /* 待机第 0 帧 */
	fake.arm_timer = pb_mine_arm_time(pt);
	fake.armed = (fake.arm_timer > 0.0f) ? 0 : 1;
	/* grown=0 / wake_t=0 / visual_action=0 / squash_phase=0：memset 后
	 * 本来就是刚落位态，与 plant_place_init() 一致。 */
	fake.imitater_gray = gray;
	/* 复现 battle_plants_on_placed()：白天名单内蘑菇落位即睡，金卡例外。 */
	fake.asleep = ((w->is_day && pb_sleeps_at_day(pt) && !gold) ||
        (!w->izm_mode && !battle_is_dave_chapter_six(g_level) &&
         battle_plants_dark_sleep(g_level,pt))) ? 1 : 0;

	const TowerDefensePlantRow *pd = pdef(pt);
	/* v229：虚影与卡面 / 战场球查同一张染色表。按「原卡名」判定而不是按
	 * 回退后的 fb（fb 是普通坚果，查不到红），否则爆炸坚果拿在手上还是
	 * 棕色、落地才变红。只乘 RGB，虚影原本的半透明 alpha 必须保留。 */
	unsigned int draw_tint = plant_tint_mul_rgb(tint, plant_tint_for(pd->saveName));
	float px, fy, ph, vh;
	plant_visual_pose(w, &fake, pose_r, pose_c, -1, &px, &fy, &ph, &vh);
	px += drift_x; fy += drift_y;
	fy -= S(5.0f);
	if (!plant_sprite_draw_ex_tint(pd->saveName, px, fy, ph, 0.0, 0, 0.0,
	                               gray, draw_tint)) {
		/* v211：保龄球变体在 pck 里没有独立待机页（13 株里只有
		 * PlantWallnutBowling / PlantBowlingEasterEgg 有），滚动时靠
		 * bowling_idle_fallback() 借同族普通坚果的立绘。虚影这条路
		 * 之前没接同一条回退链，于是保龄球卡拿在手上时：
		 *   ① 待机页画不出来 → 进这里；
		 *   ② 保龄球植物的图集区域 pd->ax/aw 全是 0（它们的图不在
		 *      plants_atlas 里，见 draw_bowling_plants 注释）→ 画了个空。
		 * 结果就是用户说的「种之前没有半透明虚影」。补一次同族回退即可，
		 * 与战场上滚动的那颗球用同一张图、同一个高度。 */
		float fb_scale = 1.0f;
		const char *fb = bowling_idle_fallback(pd->saveName, &fb_scale);
		if (fb && plant_sprite_draw_ex_tint(fb, px, fy, ph * fb_scale, 0.0, 0, 0.0,
		                                    gray, draw_tint)) return;
		/* 没有烘焙待机页的植物：和真实植物一样回退图集，只是半透明。 */
		draw_plant_at_tint_stretch(pd->ax, pd->ay, pd->aw, pd->ah,
		                           px, fy, S(vh), 1.0f, draw_tint);
	}
}

static void draw_plant_ghost(const Game *w, const TowerDefenseLevelConfig *level) {
	int pt = ghost_plant_type(w);
	if (pt < 1 || pt > TD_PLANT_COUNT) return;
	float gx = 0.0f, gy = 0.0f;
	int r = -1, c = -1, on_field = 0;
	if (w->pointer_valid && (w->drag_mode == 1 || w->drag_mode == 3)) {
		on_field = grid_cell_at_screen(w, w->pointer_x, w->pointer_y, &r, &c);
		gx = (float)w->pointer_x;
		gy = (float)w->pointer_y;
	} else {
		r = w->cursor_row; c = w->cursor_col; on_field = 1;
		gx = cell_cx(c); gy = cell_cy(r);
	}
	/* v135：原作没有「无效落点变红」这种可种性染色，影子一律白色半透明。
	 * 落点吸附到指针所在格；指针在草坪外时以光标格算 pose 再整体平移，
	 * 让影子继续跟着手飘（那里本来就种不下）。 */
	int pose_r = r, pose_c = c;
	float drift_x = 0.0f, drift_y = 0.0f;
	if (on_field && r >= 0 && r < w->rows && c >= 0 && c < COLS) {
		gx = cell_cx(c);
		gy = cell_bottom(r);
	} else {
		pose_r = w->cursor_row; pose_c = w->cursor_col;
		if (pose_r < 0 || pose_r >= w->rows) pose_r = 0;
		if (pose_c < 0 || pose_c >= COLS) pose_c = 0;
		drift_x = gx - cell_cx(pose_c);
		drift_y = gy - cell_bottom(pose_r);
	}
	if (!on_field || !battle_actions_can_plant(w, level, pose_r, pose_c, cheat_sun_free())) return;
	unsigned int tint = PLANT_PREVIEW_TINT;
	/* v144：删除 v134 那条「脚下一小片落点提示」绿色横条（0.72 格宽 / 4px 高，
	 * 画在 cell_bottom() 上）。它只有 4px 高、位置又在植物脚下，看上去就是
	 * 一条莫名其妙的小横杠 / 血条，用户要求关掉。原作 PreviewSprite 就是纯粹的
	 * 半透明植物本体，没有任何落点底衬，所以这里也不补替代物。
	 * ⚠️ 别再往虚影里加矩形提示：虚影只负责「这株植物会长什么样」。 */
	int gold = 0, gray = 0;
	if (!w->selected_packet && w->card_focus && w->selected >= 0 &&
	    w->selected < w->seed_count) {
		const Seed *sd = &w->seeds[w->selected + 1];
		gray = sd->imitater;
		gold = sd->gold;
	}
	/* v140：预览 = 「这株植物刚种下时的那一帧」；手指/鼠标划过哪一格，
	 * grid_cell_at_screen() 已把 (pose_r,pose_c) 吸附到该格。 */
	draw_plant_preview_at(w, pt, pose_r, pose_c, drift_x, drift_y, gray, gold, tint);
	/* 排山倒海：种一株会整列长出来，所以这一列其余能种的格子也画虚影，
	 * 让玩家一眼看出「会种一整列」。每格的可见性走
	 * battle_actions_paishan_clonable()，与克隆落位判据同源 ——
	 * 屋顶关没花盆的格子 pb_can_place 不通过，虚影就不画。 */
	if (level && level_is_paishan_daohai(level) && on_field) {
		for (int rr = 0; rr < w->rows; rr++) {
			if (rr == pose_r) continue;
			if (!battle_actions_paishan_clonable(w, level, pt, rr, pose_c)) continue;
			draw_plant_preview_at(w, pt, rr, pose_c, 0.0f, 0.0f, gray, gold, tint);
		}
	}
}

/* v159：「观星 / 看星星」的格子提示。
 * 原作 EnsureCheckPreview() 给 checkList 每格摆一个静止的半透明植物精灵，
 * FreshGround() 里 `preview.Visible = !mapCell.HasCharacter(packetName)`：
 * 种上了就藏起来，铲掉了又出现。这里逐帧重算，逻辑等价且不用维护影子池。
 * 通关（ST_WIN）后全部隐藏，对应原作 SyncDeserialize 的 SetAllPreviewsVisible(false)。 */
static void draw_lookstar_previews(const Game *w, const TowerDefenseLevelConfig *level) {
	if (!w || !level || w->state != ST_PLAY) return;
	const LookStarLevel *cfg = lookstar_level(level->name);
	if (!cfg || !cfg->checks) return;
	for (int i = 0; i < cfg->count; ++i) {
		const LookStarCheck *ck = &cfg->checks[i];
		if (ck->row < 0 || ck->row >= w->rows ||
		    ck->col < 0 || ck->col >= COLS) continue;
		if (lookstar_cell_filled(w, ck)) continue;
		draw_plant_preview_at(w, ck->plant, ck->row, ck->col,
		                      0.0f, 0.0f, 0, 0, PLANT_PREVIEW_TINT);
	}
}

static void draw_grid_focus(const Game *world) {
    /* 光标格子框。v144：铲子模式不再画任何格子框/铲子图标，
     * 改为只靠 shovel_highlight_plant() 的「被铲对象高光」提示。 */
    {
        /* v79：手上拿着两格植物时，预览框要一次框住两格 —— 否则玩家
         * 看不出这株会占掉右邻格，也看不出最右列根本种不下。 */
        int span = 1;
        if (!world->shovel) {
            int pt = 0;
            if (world->selected_packet > 0 && world->selected_packet <= PACKET_POOL_MAX) {
                const Packet *pk = &world->packets[world->selected_packet - 1];
                if (pk->used) pt = pk->plant_type;
            } else if (world->card_focus && world->selected >= 0 &&
                       world->selected + 1 < P_KIND_COUNT) {
                /* 没焦点时不预览占格：那时光标只是个位置指示，不代表要种什么。 */
                pt = world->seeds[world->selected + 1].plant_type;
            }
            if (pt > 0) span = pb_plant_col_span(pt);
            if (world->cursor_col + span > COLS) span = 1;   /* 越界退回单格 */
        }
        /* v282：高台格用自己的网格与格尺寸（平地两项恒为 0 / CELL_*）。 */
        int hrow = world->cursor_row, hcol = world->cursor_col;
        int on_high = terrain_is_highland_cell(hrow, hcol);
        float x = W2SX(GRID_X + (float)hcol * CELL_W + terrain_dx_cell(hrow, hcol));
        float y = W2SY(GRID_Y + (float)hrow * CELL_H + terrain_dy_cell(hrow, hcol)
                       + world->roof_dy[hcol]);
        float cw = S(on_high ? DAVE_HIGHLAND_COL_W : CELL_W) * (float)span;
        float ch = S(on_high ? DAVE_HIGHLAND_ROW_H : CELL_H);
        vita2d_texture *box=battle_render_assets_get(BART_GRID_FOCUS);
        vita2d_texture *arrow=battle_render_assets_get(BART_GRID_ARROW);
        if(box) vita2d_draw_texture_scale(box,x,y,cw/94.0f,ch/110.0f);
        if(arrow) vita2d_draw_texture(arrow,x+cw*0.5f-12.5f,y-15+3*sinf(world->t*4));
    }
}
static void draw_cursor(const Game *world) {
    /* ---- v91 加农炮手动开火：装填指示 + 瞄准态高亮 ------------------
     * v135：原作没有这些提示（CD 进度条 / 就绪绿点 / 青框），整块改成
     * 调试渲染，由作弊面板「大炮装填 UI」控制，默认关闭。
     * 注意：装填**计时玩法**不受影响，始终按原作 35s/30s 生效。
     *   · 已装填：格子右上角绿点；
     *   · 装填中：格子底边一条黄色进度条；
     *   · 瞄准中：整株炮身（含两格宽）描一圈亮青框。
     * 只读 plants[]，不改任何玩法状态。 */
    if (cheat_show_cannon_ui() && world->state == ST_PLAY) {
        int armed = world->cannon_armed > 0;
        int ar = 0, ac = 0, aslot = -1;
        if (armed) {
            int idx = world->cannon_armed - 1;
            ar = idx / COLS; ac = idx % COLS;
            aslot = world->cannon_armed_slot - 1;
        }
        for (int r = 0; r < world->rows; ++r) {
            for (int c = 0; c < COLS; ++c) {
                for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
                    const Plant *p = &world->plants[r][c][sl];
                    if (!p->used || !pb_is_cannon(p->type)) continue;
                    int span = pb_plant_col_span(p->type);
                    float x = W2SX(GRID_X + (float)c * CELL_W);
                    float y = W2SY(GRID_Y + (float)r * CELL_H + world->roof_dy[c]);
                    float cw = S(CELL_W) * (float)span, ch = S(CELL_H);
                    if (battle_cannon_ready(world, r, c, sl)) {
                        vita2d_draw_rectangle(x + cw - 14.0f, y + 5.0f, 9.0f, 9.0f,
                                RGBA8(120, 255, 150, 235));
                    } else {
                        float rest = pb_cannon_reload(p->type);
                        float k = rest > 0.0f ? p->act_timer / rest : 0.0f;
                        if (k < 0.0f) k = 0.0f;
                        if (k > 1.0f) k = 1.0f;
                        vita2d_draw_rectangle(x + 5.0f, y + ch - 9.0f, cw - 10.0f, 4.0f,
                                RGBA8(0, 0, 0, 130));
                        vita2d_draw_rectangle(x + 5.0f, y + ch - 9.0f, (cw - 10.0f) * k, 4.0f,
                                RGBA8(255, 200, 80, 210));
                    }
                    if (armed && r == ar && c == ac && sl == aslot) {
                        unsigned int hc = RGBA8(90, 255, 220, 240);
                        vita2d_draw_rectangle(x, y, cw - 1, 3, hc);
                        vita2d_draw_rectangle(x, y + ch - 4, cw - 1, 3, hc);
                        vita2d_draw_rectangle(x, y, 3, ch - 1, hc);
                        vita2d_draw_rectangle(x + cw - 4, y, 3, ch - 1, hc);
                    }
                    break;   /* 同格只会有一门炮，取第一个即可 */
                }
            }
        }
    }
}

/* ---- v128 睡眠 Zzz 指示器（原作 Effect/SleepZ）--------------------------
 * 依据（全部来自 pck / 反编译，不按名字猜）：
 *   .godot/exported/adobe_animate/Asset/Anime/Effect/SleepZ/SleepZ.res
 *     frameRate = 60、frameMax = 81、clips.Idle = [0,80]  => 1.35s 循环
 *     mediaDictionary 只有 "Z.png"、mediaRects = 30x34（三层共用同一字形）
 *     layerDictionary: z1 / z2 / z3，sliceAlpha 让其中一层周期性淡出再出现
 *   SleepComponent.cs
 *     SleepEntered() -> EnsureSleepIndicator() 挂到 spriteGroup；
 *     SleepExited()  -> HideSleepIndicator()，即完全由 instance.sleep 驱动
 *   SleepComponentDefinition.cs
 *     sleepIndicatorPosition = (20, 25)
 * 移植版没有 PackedScene / 特效实例，也没抽 Z.png，用位图字体的 'Z' 走同一
 * 节奏：三层按 1/3 周期错相向右上飘、逐层放大、淡入淡出，白字加深色描边。
 * 这样零新增素材、零打包改动，睡着/唤醒的开关仍是 Plant.asleep 一位。 */
#define SLEEP_ZZZ_PERIOD (81.0f / 60.0f)  /* Idle clip: 81 帧 @ 60fps */
#define SLEEP_ZZZ_LAYERS 3                /* z1 / z2 / z3 */
/* 每个 Z 要画 5 遍（4 向描边 + 白字）。给同屏数量封顶，避免极端情况下
 * 满屏睡着的蘑菇把文字绘制次数推到几百次（PS Vita 上会掉帧）。 */
#define SLEEP_ZZZ_MAX    24

static void draw_sleep_zzz_at(const Game *w, const Plant *p, int r, int c) {
    const TowerDefensePlantRow *pd = pdef(p->type);
    const PlantVisualSize *vs = plant_visual_size(pd->saveName);
    float vh = vs ? vs->world_h : 70.0f;
    float top = cell_bottom(r) - S(vh) + S(roof_dy_col(w, c)+terrain_dy_cell(r,c));
    float cx  = grid_plant_cx(c, pb_plant_col_span(p->type));
    /* 每株一个固定相位，避免整屏 Zzz 齐步飘。 */
    float base = w->t / SLEEP_ZZZ_PERIOD
               + (float)(r * 7 + c * 13 + p->slot * 3) * 0.37f;
    for (int i = 0; i < SLEEP_ZZZ_LAYERS; i++) {
        float q = base - (float)i / (float)SLEEP_ZZZ_LAYERS;
        q -= floorf(q);
        float px = 1.6f + 1.6f * q;              /* 30x34 的 Z 越飘越大 */
        float x = cx + S(20.0f) + S(14.0f) * q;  /* sleepIndicatorPosition */
        float y = top - S(4.0f) - S(26.0f) * q;
        float fade = (q < 0.12f) ? (q / 0.12f)
                                 : (1.0f - (q - 0.12f) / 0.88f);
        if (fade <= 0.0f) continue;
        unsigned int ink  = RGBA8(255, 255, 255, (int)(225.0f * fade));
        unsigned int edge = RGBA8(38, 46, 82, (int)(190.0f * fade));
        /* 位图字体没有描边：四向偏移画一层深色底近似原版白字描边。 */
        draw_text_center(x - 1.0f, y, px, edge, "Z");
        draw_text_center(x + 1.0f, y, px, edge, "Z");
        draw_text_center(x, y - 1.0f, px, edge, "Z");
        draw_text_center(x, y + 1.0f, px, edge, "Z");
        draw_text_center(x, y, px, ink, "Z");
    }
}

static void draw_sleep_zzz_row(const Game *w, int row, int *drawn) {
    for (int c = 0; c < COLS && *drawn < SLEEP_ZZZ_MAX; ++c)
        for (int sl = 0; sl < TD_SLOT_COUNT && *drawn < SLEEP_ZZZ_MAX; ++sl) {
            const Plant *p = &w->plants[row][c][sl];
            if (!p->used || !p->asleep) continue;
            draw_sleep_zzz_at(w, p, row, c);
            ++*drawn;
        }
}

/* ============ v132 结算奖励：让奖励本体自己闪烁 ==========================
 * 旧实现在奖励上叠一个半径 54 的半透明白圆，按 3Hz 呼吸；那是移植版凭空
 * 加的。原作依据（pck 内 TowerDefenseAwardBase.tscn）：
 *   - AnimationPlayer 只有 "Arrow"：length=0.6 / loop_mode=1，轨道只改
 *     DownArrow:position（(0,-100) ↔ (0,-80)），是箭头上下浮动；
 *   - AwardPickupGlow 是位于 (0,-26) 的独立光晕贴图，Pressed() 里隐藏；
 *   - Purse 是静态 Sprite2D，全场景没有任何 modulate 动画轨道。
 * 也就是说原作醒目靠「箭头 + 光晕 + AwardRay 粒子」，从来没有圆形遮罩，
 * 更没有把圆盖在钱袋上。钱袋 victory_moneybag.png 是 91x78 RGBA 的布袋，
 * 圆形既不对版也对不上轮廓。
 *
 * 现在改成奖励**自身**明暗闪烁：把一系列亮度帧烘焙成常量表（等价于离线
 * 烘焙的动画序列，但不产生任何 PNG、不改打包、不写资源），运行时作为乘法
 * tint 套在本体贴图上。vita2d 是乘法混合：tint=黑 ⇒ 贴图逐像素变纯黑而
 * alpha 轮廓原样保留，tint=白 ⇒ 完全恢复本来模样 —— 正是「彻底变黑再彻底
 * 恢复」，且严格贴合钱袋布袋形状，透明区不受影响。
 *
 * 周期 24 帧 @ 40fps = 0.6s，与原作 Arrow 的 0.6s 循环同拍；表里连续 0
 * 帧给出「全黑」保持段、连续 255 帧给出「原样」保持段，中间是短过渡。
 * 帧间线性插值，60fps 下不会跳帧。要调快只改 REWARD_FLASH_FPS。 */
#define REWARD_FLASH_FPS 40.0f
#define REWARD_FLASH_N   24
static const unsigned char REWARD_FLASH_LUT[REWARD_FLASH_N] = {
    255,255,255,                                  /* 0..2   原样 */
    208,128, 48,  0,                              /* 3..6   压暗到全黑 */
      0,  0,  0,  0,  0,                          /* 7..11  全黑保持（连同 6 共 6 帧） */
     48,128,208,255,                              /* 12..15 恢复 */
    255,255,255,255,255,255,255,255               /* 16..23 原样 */
};

/* 返回 0..255 的亮度；0 = 贴图全黑，255 = 原样。 */
static int reward_flash_level(float t) {
    float f = fmodf(t * REWARD_FLASH_FPS, (float)REWARD_FLASH_N);
    if (f < 0.0f) f = 0.0f;
    int i = (int)f;
    if (i >= REWARD_FLASH_N) i = REWARD_FLASH_N - 1;
    int j = (i + 1) % REWARD_FLASH_N;
    int a = REWARD_FLASH_LUT[i], b = REWARD_FLASH_LUT[j];
    int v = (int)(a + (b - a) * (f - i) + 0.5f);
    if (v < 0) v = 0;
    if (v > 255) v = 255;
    return v;
}

/* v230：通关奖励背后的放射星芒（第二版）。
 *
 * 用户给的参考是一段 fragment shader：角度切 sin(ang*rayCount) 得到多条
 * 光束、smoothstep 柔化边缘、再按距离衰减。PSV 这条管线是 PNG 页直接出图，
 * 没有自定义 shader，所以把「角度切片」离线烘焙成透明贴图，运行时只做
 * shader 里 u_time 那部分：旋转 + 缩放 + 亮度脉动。
 *
 * v230 三处调整：
 *   1) 主层 / 细层离线各加一道高斯模糊，光束边缘更雾化；
 *   2) 动态范围拉开：起始 120px（几乎看不见）-> 末尾 1400px（铺满屏幕）；
 *   3) 新增 bloom 柔光层：主层再强模糊 26px 得到无硬边光团，尺寸比星芒
 *      大 10%、低 alpha 垫在最下，让星芒本身带一层轻微柔光辉光。
 *
 * 三层错相转动 + 各自脉动，才有「闪烁」的层次，不是一张死图在转。
 * 时序对齐奖励的「放大 -> 移到屏幕中央 -> 白幕」：拾取后 0..VICTORY_FADE_AT
 * (4s) ease-in 长到最显眼；4..6s 白幕推进时强度同步退到 0，光自然收掉。
 * 画在奖励本体之前 = 光从奖励身后透出来；走加法混合，草坪会被照亮。 */
#define REWARD_RAY_ART       "effects/reward_rays/RewardRays.png"
#define REWARD_RAY_FINE_ART  "effects/reward_rays/RewardRaysFine.png"
#define REWARD_RAY_GLOW_ART  "effects/reward_rays/RewardRaysGlow.png"
#define REWARD_RAY_MIN_D     120.0f   /* 起始直径：小小一圈 */
#define REWARD_RAY_MAX_D    1400.0f   /* 末尾直径：光束明显铺出 960x544 屏幕 */
#define REWARD_RAY_SPIN_A     0.38f   /* 主层 rad/s，4s 约 87 度 */
#define REWARD_RAY_SPIN_B    -0.26f   /* 细层反向慢转 */
#define REWARD_RAY_SPIN_G     0.08f   /* 柔光几乎不转，只跟着呼吸 */

static void draw_reward_rays(float cx, float cy, float elapsed) {
    if (elapsed <= 0.0f) return;
    float q = elapsed / VICTORY_FADE_AT;
    if (q > 1.0f) q = 1.0f;
    float grow = powf(q, 1.75f);          /* ease-in：前期更小、后段加速铺开 */
    float dia = (REWARD_RAY_MIN_D + (REWARD_RAY_MAX_D - REWARD_RAY_MIN_D) * grow)
                * (1.0f + 0.025f * sinf(elapsed * 5.0f));  /* 轻微呼吸 */
    float strength = 0.13f + 0.87f * grow;
    /* 4s 时正好最显眼；之后白幕从 0 推到全白，光同步退场，
     * 免得半透明白幕下面还有一圈光在闪。 */
    if (elapsed > VICTORY_FADE_AT) {
        float f = (elapsed - VICTORY_FADE_AT) / (VICTORY_DURATION - VICTORY_FADE_AT);
        if (f > 1.0f) f = 1.0f;
        strength *= 1.0f - f;
    }
    if (strength <= 0.0f) return;
    float aa = strength * (0.86f + 0.14f * sinf(elapsed * 10.5f)) * 0.74f;
    float ab = strength * (0.82f + 0.18f * sinf(elapsed * 7.1f + 1.9f)) * 0.52f;
    float ag = strength * 0.30f;
    if (aa > 1.0f) aa = 1.0f;
    if (ab > 1.0f) ab = 1.0f;
    if (ag > 1.0f) ag = 1.0f;

    /* 单帧整图直接走 texture_request，跳过 __part000.png 页探测。
     * 页还没供上时返回 NULL，最多空一两帧，不阻塞结算动画。 */
    vita2d_texture *g = png_sprite_texture(REWARD_RAY_GLOW_ART, 1);
    vita2d_texture *a = png_sprite_texture(REWARD_RAY_ART, 1);
    vita2d_texture *b = png_sprite_texture(REWARD_RAY_FINE_ART, 1);
    if (!g && !a && !b) return;

    vita2d_set_blend_mode_add(1);
    /* 柔光辉光垫底：尺寸比星芒大 10%，几乎不转，强度只有主层四成。 */
    if (g) {
        float w = (float)vita2d_texture_get_width(g);
        float h = (float)vita2d_texture_get_height(g);
        if (w > 0.0f && h > 0.0f) {
            float d3 = dia * 1.10f;
            vita2d_draw_texture_part_tint_scale_rotate(g, cx, cy,
                0.0f, 0.0f, w, h, d3 / w, d3 / h,
                elapsed * REWARD_RAY_SPIN_G,
                RGBA8(190, 226, 255, (int)(ag * 255.0f + 0.5f)));
        }
    }
    if (a) {
        float w = (float)vita2d_texture_get_width(a);
        float h = (float)vita2d_texture_get_height(a);
        if (w > 0.0f && h > 0.0f)
            vita2d_draw_texture_part_tint_scale_rotate(a, cx, cy,
                0.0f, 0.0f, w, h, dia / w, dia / h,
                elapsed * REWARD_RAY_SPIN_A,
                RGBA8(225, 242, 255, (int)(aa * 255.0f + 0.5f)));
    }
    if (b) {
        float w = (float)vita2d_texture_get_width(b);
        float h = (float)vita2d_texture_get_height(b);
        if (w > 0.0f && h > 0.0f) {
            float d2 = dia * 0.86f;
            vita2d_draw_texture_part_tint_scale_rotate(b, cx, cy,
                0.0f, 0.0f, w, h, d2 / w, d2 / h,
                elapsed * REWARD_RAY_SPIN_B,
                RGBA8(255, 248, 220, (int)(ab * 255.0f + 0.5f)));
        }
    }
    vita2d_set_blend_mode_add(0);
}

/* v141：战斗内 HUD（钱袋）绘制钩子，见 battle_render.h。
 * 调用点必须卡在「游戏世界 / 结算动画之上，全屏遮罩之下」：
 *   - 普通游玩：压在 draw_ui() 之上（钱袋本来就贴屏幕底边）；
 *   - 胜利：推车变金币飞进钱袋，那些金币要在钱袋**之下**（原作 CoinBank
 *     是独立 CanvasLayer，币飞过去会被袋子挡住），而终场白色遮罩要在
 *     钱袋**之上** —— 否则白屏时钱袋还浮着，就是用户报的那个 bug；
 *   - 失败：黑幕同理。
 * 所以不是在 battle_render_draw() 末尾统一画，而是在 draw_overlays() 里
 * 分状态卡点。 */
static BattleRenderHudHook s_hud_hook;

void battle_render_set_hud_hook(BattleRenderHudHook hook) { s_hud_hook = hook; }

static void draw_battle_hud(void) { if (s_hud_hook) s_hud_hook(); }

/* Ordered overlay stage, moved without changing its draw operations.
 * This stage does not modify Game or the sprite-cache lifetime. */
static void draw_wave_banner_overlay(const Game *world) {
    if (world->state == ST_PLAY && world->wave_banner_t > 0.0f &&
        (world->wave_banner == WAVE_BANNER_HUGE || world->wave_banner == WAVE_BANNER_FINAL)) {
        const char *art = (world->wave_banner == WAVE_BANNER_FINAL)
            ? "effects/battle_word/BattleFinalWave.png"
            : "effects/battle_word/BattleApproching.png";
        int local = 0, count = 0;
        vita2d_texture *tex = png_sprite_page(art, 1, 0, &local, &count);
        if (tex && count > 0) {
            int tw = vita2d_texture_get_width(tex) / count;
            int th = vita2d_texture_get_height(tex);
            if (tw > 0 && th > 0) {
                float elapsed = WAVE_BANNER_SEC - world->wave_banner_t;  /* 已播秒数 */
                if (elapsed < 0.0f) elapsed = 0.0f;
                const float IN_SEC = 0.38f, OUT_SEC = 0.55f;
                float x_off = 0.0f, y_off = 0.0f, scale = 1.0f, alpha = 255.0f;
                if (elapsed < IN_SEC) {
                    /* 滑入：从右侧 340px 外飞入，ease-out 三次方，顺带放大淡入。 */
                    float q = elapsed / IN_SEC;
                    float e = 1.0f - powf(1.0f - q, 3.0f);
                    x_off = (1.0f - e) * 340.0f;
                    scale = 0.55f + 0.45f * e;
                    alpha = q * 255.0f;
                } else if (world->wave_banner_t < OUT_SEC) {
                    /* 淡出：上浮 14px，轻微缩小。 */
                    float q = world->wave_banner_t / OUT_SEC;            /* 1 → 0 */
                    y_off = -(1.0f - q) * 14.0f;
                    scale = 0.96f + 0.04f * q;
                    alpha = q * 255.0f;
                } else {
                    /* 停留：呼吸缩放 + 高频小幅横抖（原作 Shake 观感）。 */
                    float hold = elapsed - IN_SEC;
                    scale = 1.0f + 0.022f * sinf(hold * 7.0f);
                    x_off = 0.7f * sinf(hold * 43.0f);
                }
                if (alpha < 0.0f) alpha = 0.0f; else if (alpha > 255.0f) alpha = 255.0f;
                if (scale > 0.01f) {
                    /* 统一字高 100px（两张贴图同为 80px 高，比例一致），宽度按原图比例。
                     * 贴图自带黑色描边，但缺下投影 —— 补一层黑色剪影压在下面，
                     * 红字落在草坪上才不飘。 */
                    float k = (100.0f / (float)th) * scale;
                    float dw = (float)tw * k, dh = (float)th * k;
                    float cx = 480.0f + x_off, cy = 236.0f + y_off;
                    vita2d_draw_texture_tint_part_scale(tex,
                        cx - dw * 0.5f, cy - dh * 0.5f + 4.0f,
                        (float)(local * tw), 0.0f, (float)tw, (float)th, k, k,
                        RGBA8(0, 0, 0, (int)(alpha * 0.45f + 0.5f)));
                    vita2d_draw_texture_tint_part_scale(tex,
                        cx - dw * 0.5f, cy - dh * 0.5f,
                        (float)(local * tw), 0.0f, (float)tw, (float)th, k, k,
                        RGBA8(255, 255, 255, (int)(alpha + 0.5f)));
                }
            }
        }
    }
}

/* Ordered overlay stage, moved without changing its draw operations.
 * This stage does not modify Game or the sprite-cache lifetime. */
static void draw_victory_overlay(const Game *world) {
    if (world->state == ST_WIN) {
        const VictorySequence *v=&world->victory; float t=world->end_timer;
        /* Each unused mower flies to the existing coin balance. */
        for(int r=0;r<world->rows && r<MAX_ROWS;r++) {
            unsigned bit=1u<<r; float q;
            if(!(v->launched&bit) || (v->credited&bit))continue;
            q=(t-victory_launch_time(v,r,world->rows))/VICTORY_FLIGHT;
            if(q<0)q=0;
            if(q>1)q=1;
            /* v133：终点必须与点击拾取的金币一致 —— 钱袋图案内部
             * (COIN_HUD_TARGET_X, COIN_HUD_TARGET_Y)。以前写死 x=35 /
             * 屏幕底边，胜利时整排推车会飞去左下角而不是钱袋。 */
            float px=world->mower_x[r]+(COIN_HUD_TARGET_X-world->mower_x[r])*q;
            float py0=cell_bottom(r)-S(30.0f);
            /* v277：屋顶清洁车停在斜坡上，金币起点要跟车走同一份地面偏移，
             * 否则会比车高约 S(90)≈81.6px。其它推车 roof_dy 恒 0，不进入。 */
            if(world->mower_type[r]==MOWER_ROOF)
                py0+=S(roof_dy_x(world, world->mower_x[r]));
            float py=py0+(COIN_HUD_TARGET_Y-py0)*q-50.0f*sinf(q*3.14159265f);
            draw_proj_at(137,73,45,45,px,py,30.0f);
        }
        /* v141：钱袋画在推车金币之后 —— 币飞进袋子时被袋子挡住（原作
         * CoinBank 是独立 CanvasLayer，币是场景内 Sprite）。终场白色遮罩见
         * 下方奖励块之后（v166 修正：原先白遮罩画在奖励之前，结果钱袋浮在
         * 白幕之上，白屏时钱袋没被盖住）。 */
        draw_battle_hud();
        {
            /* Collected award flies toward the center while enlarging, as in Coin::UpdateCollected. */
            float elapsed=v->collected?t-v->collect_time:0.0f;
            /* v132：未拾取 = 本体按 LUT 黑白闪烁；已拾取 = 本体淡出。
             * 淡出取自 TowerDefenseAwardCollectable.cs:99 的
             * TweenProperty(sprite,"modulate:a",0.0,2.0)：原作用在奖励精灵
             * 自身，取代移植版那组「白色扩散圆环」。原作该 tween 串在
             * 5s/7s 位移缩放之后（SetParallel(false)），移植版结算只有
             * VICTORY_DURATION=6s，故改为拾取即起算 2s，时长保持原值。 */
            int level=255, alpha=255;
            if(!v->collected) {
                level=reward_flash_level(t);
            } else {
                /* v166：通关奖励（钱袋 / 奖励卡）拾取后保持满不透明，不再
                 * 2s alpha 渐隐（用户要求去掉奖励本身的渐隐效果）。 */
                alpha=255;
            }
            unsigned int reward_tint=RGBA8(level,level,level,alpha);
            float move=elapsed/3.5f, zoom=elapsed/4.0f;
            if(move>1)move=1;
            if(zoom>1)zoom=1;
            move=1-(1-move)*(1-move);
            float rw=VICTORY_REWARD_W*(1+zoom),rh=VICTORY_REWARD_H*(1+zoom);
            float cx=v->spawn_x+(480-v->spawn_x)*move,cy=v->spawn_y+(200-v->spawn_y)*move;
            float x=cx-rw*0.5f,y=cy-rh*0.5f;
            /* v233：DownArrow 的悬挂点默认是奖励卡矩形的上沿；纸条比卡片矮
             * 得多（78x52 比例），沿用卡片上沿会让箭头离纸面越飘越远
             * （放大后差 60px+）。这里记一个「箭头锚点」，纸条分支把它改成
             * 纸面真实上沿。 */
            float arrow_anchor_y=y;
            float scale=rw/120.0f;
            /* v230：星芒（含柔光辉光）以奖励当前中心为准（跟着一起移到
             * 480,200），画在奖励本体之前 = 在奖励下层；白幕仍在整块之后。 */
            if(v->collected) draw_reward_rays(cx,cy,elapsed);
            if(v->kind==VICTORY_CARD) {
                vita2d_texture *frame = battle_render_assets_get(BART_PACKET_FRAME);
                /* v286：一关发多张卡时，主卡背后叠放其余几张。
                 * v289：方向改成「主卡压左上、后面的卡往右下露边」，像一摞
                 * 摊开的卡牌 —— 之前往上错开，看着像飘在空中的第二张卡，
                 * 不像一叠。横向给足（每层 13% 宽），纵向只 8% 高，缩 4%。
                 * 位移 / 缩放全部按主卡尺寸比例算，跟着 move/zoom 一起动，
                 * 所以「飞向屏幕中央并放大」的演出完全复用，不用另写时序。 */
                if(frame){
                    for(int k=v->extra_count-1;k>=0;k--){
                        float kk=1.0f-0.04f*(float)(k+1);
                        float ex=x+rw*0.13f*(float)(k+1);
                        float ey=y+rh*0.08f*(float)(k+1);
                        float ew=rw*kk,eh=rh*kk;
                        int el=level*7/10;      /* 后面几张压暗一点，层次分明 */
                        vita2d_draw_texture_tint_part_scale(frame,ex,ey,0.0f,0.0f,
                            (float)vita2d_texture_get_width(frame),(float)vita2d_texture_get_height(frame),
                            ew/(float)vita2d_texture_get_width(frame),eh/(float)vita2d_texture_get_height(frame),
                            RGBA8(el,el,el,alpha));
                        draw_original_plant_card_rect_ex(v->extra[k],ex+ew*0.055f,ey+eh*0.10f,
                                                         ew*0.89f,ew*0.89f,0,RGBA8(el,el,el,alpha));
                    }
                }
                if(frame)vita2d_draw_texture_tint_part_scale(frame,x,y,0.0f,0.0f,
                                              (float)vita2d_texture_get_width(frame),(float)vita2d_texture_get_height(frame),
                                              rw/(float)vita2d_texture_get_width(frame),rh/(float)vita2d_texture_get_height(frame),reward_tint);
                draw_original_plant_card_rect_ex(v->plant,x+rw*0.055f,y+rh*0.10f,rw*0.89f,rw*0.89f,0,reward_tint);
                for(int i=0;i<TD_PLANT_COUNT;i++)if(!strcmp(TD_PLANTS[i].saveName,v->plant)) {
                    char cost[20];snprintf(cost,sizeof(cost),"%d",TD_PLANTS[i].cost);
                    draw_text(x+rw*0.08f,y+rh*0.78f,2.3f*scale,
                              RGBA8(35*level/255,28*level/255,18*level/255,alpha),cost);break;
                }
            } else if(v->kind==VICTORY_CARKEY || v->kind==VICTORY_SILVER_SUNFLOWER) {
                BattleRenderArtId art = v->kind==VICTORY_CARKEY ? BART_REWARD_KEY : BART_REWARD_SILVER_SUNFLOWER;
                vita2d_texture *key = battle_render_assets_get(art);
                if(key){
                    float tw=(float)vita2d_texture_get_width(key), th=(float)vita2d_texture_get_height(key);
                    float kw=rw, kh=tw>0 ? kw*th/tw : 0;
                    arrow_anchor_y=cy-kh*0.5f;
                    if(tw>0 && th>0)vita2d_draw_texture_tint_part_scale(key,cx-kw*0.5f,cy-kh*0.5f,0,0,tw,th,kw/tw,kh/th,reward_tint);
                }
            } else if(v->kind==VICTORY_NOTE) {
                /* v201：@PAPERn 纸条奖励 —— 只替换场上这张「卡」的贴图，
                 * reward_tint（闪烁 LUT）、move(3.5s)/zoom(4s)、cx/cy、
                 * DownArrow、终场白色遮罩全部沿用上面同一套，不另写时序。 */
                vita2d_texture *note = battle_render_assets_get(BART_REWARD_NOTE);
                if(note){
                    float nw=rw,nh=rw*(52.0f/78.0f);   /* 78x52 原比例 */
                    /* v233：箭头改挂在纸面上沿，和钱袋一样由公共分支画。 */
                    arrow_anchor_y=cy-nh*0.5f;
                    float tw=(float)vita2d_texture_get_width(note);
                    float th=(float)vita2d_texture_get_height(note);
                    vita2d_draw_texture_tint_part_scale(note,cx-nw*0.5f,cy-nh*0.5f,
                        0.0f,0.0f,tw,th,nw/tw,nh/th,reward_tint);
                }
            } else if(v->kind==VICTORY_BAG) {
                /* v227：钱袋被点开时喷 5 枚金币 —— 散开 130°、各自再飞回
                 * 袋口。画在钱袋**之前** = 层级比钱袋低一级，回飞时被布袋
                 * 盖住（与上面推车金币同一层级关系）。位置由 collect_time
                 * 解析算出，不加 Game 字段、不动存档。 */
                /* 钱袋出现在最后一只僵尸倒下的地方（battle.c 把 x/y 夹在
                 * 80..880 / 90..450）。贴边时 96px 的扇形会顶出屏幕 ——
                 * 贴着上边界时中间那枚能到 y=-42，直接看不见。按可用
                 * 空间等比收半径，整组一起缩，扇形形状不变。 */
                float spread_r=VICTORY_BAG_COIN_R;
                {
                    float ax=v->spawn_x-14.0f;
                    float ax2=(float)SCREEN_W-14.0f-v->spawn_x;
                    if(ax2<ax)ax=ax2;
                    float ay=v->spawn_y-VICTORY_BAG_COIN_RISE-14.0f;
                    /* 0.9063f = sin(65°)：最外侧那枚的水平投影占比。 */
                    float lim=ay;
                    if(ax/0.9063f<lim)lim=ax/0.9063f;
                    if(lim<spread_r)spread_r=lim;
                    if(spread_r<28.0f)spread_r=28.0f;
                }
                for(int bi=0;bi<VICTORY_BAG_COIN_COUNT;bi++){
                    float bx,by;
                    /* v234：散开之后的回飞终点从"钱袋袋口"改成**屏幕下方的
                     * 钱袋 UI**(554,524) —— 与普通拾取完全同一条落点。
                     * 原来 5 枚币又飞回钱袋里，看着像"点了没捡到东西"；
                     * 现在和平时捡币一样，币一路飞到余额图标上才入账。 */
                    if(!victory_bag_coin(v,t,bi,COIN_HUD_TARGET_X,COIN_HUD_TARGET_Y,
                                         spread_r,&bx,&by))continue;
                    /* 飞行最后 0.25s 淡出，长度与普通拾取的 COIN_HUD_FADE_SEC 一致。 */
                    float fade=1.0f;
                    {
                        float left=VICTORY_BAG_TOTAL_T-(t-v->collect_time);
                        if(left<COIN_HUD_FADE_SEC){
                            fade=left/COIN_HUD_FADE_SEC;
                            if(fade<0.0f)fade=0.0f;
                        }
                    }
                    /* 每枚错开动画相位：这 5 枚共用同一张金币图，相位一致
                     * 会整齐同步翻转，一眼看出是同一帧的复制品。 */
                    if(!coin_art_draw(COIN_ART_GOLD,bx,by,WORLD_SCALE,fade,
                                      coin_art_time()+(float)bi*0.13f) && fade>0.05f)
                        vita2d_draw_rectangle(bx-9.0f,by-9.0f,18.0f,18.0f,
                                              RGBA8(255,214,64,(int)(255*fade)));
                }
                vita2d_texture *bag = battle_render_assets_get(BART_REWARD_BAG);
                /* Keep the money bag's native aspect ratio.  The old code
                 * forced it into the reward card's 90x120 rectangle, which
                 * visibly stretched the 91x78 source asset. */
                if(bag) {
                    float bw=vita2d_texture_get_width(bag)*(1.0f+zoom);
                    float bh=vita2d_texture_get_height(bag)*(1.0f+zoom);
                    /* v132：tint 乘在钱袋本体上，变黑/恢复都走布袋自己的
                     * alpha 轮廓，不再往它身上叠任何圆形遮罩。 */
                    vita2d_draw_texture_tint_part_scale(bag,cx-bw*0.5f,cy-bh*0.5f,
                                              0.0f,0.0f,
                                              (float)vita2d_texture_get_width(bag),
                                              (float)vita2d_texture_get_height(bag),
                                              bw/(float)vita2d_texture_get_width(bag),
                                              bh/(float)vita2d_texture_get_height(bag),
                                              reward_tint);
                }
            } else if(v->kind==VICTORY_DIAMOND) {
                /* 与 draw_proj_at(73,73,45,45,cx,cy,110*scale) 逐像素等价，
                 * 只是换成带 tint 的图集绘制；直接取已导出的 spr() 纹理，
                 * 不改渲染模块的公共接口。 */
                Sprite *atlas=spr(S_PROJ_ATLAS);
                if(atlas && atlas->tex) {
                    float sc=(110.0f*scale)/45.0f;
                    float dw=45.0f*sc, dh=45.0f*sc;
                    vita2d_draw_texture_tint_part_scale(atlas->tex,
                        cx-dw*0.5f,cy-dh*0.5f,
                        73.0f,73.0f,45.0f,45.0f,sc,sc,reward_tint);
                }
            }

            /* v132 待拾取提示：只保留原作 DownArrow（AwardBase.tscn 的
             * "Arrow" 0.6s 循环）的浮动与透明度脉冲。醒目效果已改为上方
             * 奖励**本体**的明暗闪烁，此处不再叠任何圆形遮罩；拾取后也不再
             * 画白色扩散圆环 —— 原作是 AwardRay 粒子 + 奖励本体淡出，不是圆。
             * Pressed() 里 downArrow.Visible=false，所以只在未拾取时画。 */
            if(!v->collected) {
                vita2d_texture *arrow = battle_render_assets_get(BART_REWARD_ARROW);
                float pulse=0.5f+0.5f*cosf(t*6.0f*3.14159265f);
                if(arrow) {
                    /* v233：纸条复用同一枚 DownArrow，只把悬挂间距收窄 ——
                     * 箭头高 45，卡片分支的 -48 等于「贴卡片上沿留 3px」；
                     * 纸面矮，改成贴纸面上沿留 8px（45+8=53）。 */
                    float gap=(v->kind==VICTORY_NOTE)?53.0f:48.0f;
                    float ay=arrow_anchor_y-gap+sinf(t*6.0f*3.14159265f)*6.0f;
                    float aw=40.0f,ah=45.0f;
                    vita2d_draw_texture_tint_part_scale(arrow,cx-aw*0.5f,ay,
                        0.0f,0.0f,(float)vita2d_texture_get_width(arrow),
                        (float)vita2d_texture_get_height(arrow),
                        aw/(float)vita2d_texture_get_width(arrow),
                        ah/(float)vita2d_texture_get_height(arrow),
                        RGBA8(255,255,255,(int)(150.0f+105.0f*pulse)));
                }
            }
        }
        /* v166：终场白色遮罩必须在奖励（钱袋 / 奖励卡 / 钻石）**之上** ——
         * 否则白屏推进时钱袋仍浮在白幕之前，正是用户报的那个 bug。
         * 故白遮罩放到奖励块之后绘制；v、t 仍在 ST_WIN 作用域内可用。 */
        if(v->collected && t-v->collect_time>=VICTORY_FADE_AT) {
            float q=(t-v->collect_time-VICTORY_FADE_AT)/(VICTORY_DURATION-VICTORY_FADE_AT);
            if(q>1)q=1;
            if(q<0)q=0;
            vita2d_draw_rectangle(0,0,SCREEN_W,SCREEN_H,RGBA8(255,255,255,(int)(q*255)));
        }
    }
}

/* Ordered overlay stage, moved without changing its draw operations.
 * This stage does not modify Game or the sprite-cache lifetime. */
static void draw_defeat_overlay(const Game *world) {
    if (world->state == ST_LOSE) {
        float t = world->end_timer;
        /* 1) 全屏渐暗：杂交版 TweenProperty(ColorRect, "modulate:a", 0.5, 1.0)。
         *    旧实现是瞬间盖一层红，既没有渐入也不该是红色。 */
        float fade = (t < LOSE_FADE_SEC)
                ? (LOSE_FADE_ALPHA * t / LOSE_FADE_SEC) : LOSE_FADE_ALPHA;
        vita2d_draw_rectangle(0, 0, SCREEN_W, SCREEN_H,
                RGBA8(0, 0, 0, (unsigned int)(fade * 255.0f + 0.5f)));

        /* 2) 杂交版 ZombiesWon.res 的 Idle clip：前 55 帧 @30fps
         *    （frameRate 120 × timeScale 0.25）从 sx=0.016815 放大到 1.0，
         *    剩余 61 帧保持原尺寸；以屏幕中心为锚点缩放。 */
        float z = (t < LOSE_ZOOM_SEC)
                ? (LOSE_ZOOM_MIN + (1.0f - LOSE_ZOOM_MIN) * t / LOSE_ZOOM_SEC)
                : 1.0f;
        /* 3) 2.0s 惨叫点：杂交版 ShakeSprite 5 次 x 0.05s、±10px。
         *    用确定性三角函数代替 GD.RandRange，不污染全局 RNG。 */
        float dx = 0.0f, dy = 0.0f;
        float shake_end = LOSE_SCREAM_AT + LOSE_SHAKE_STEP * LOSE_SHAKE_COUNT;
        if (t >= LOSE_SCREAM_AT && t < shake_end) {
            /* +1e-4f 抵消 (2.10-2.0)/0.05 这类浮点误差，否则第 3 拍
             * 会被算成上一拍，5 次抖动退化成 4 次。 */
            int k = (int)((t - LOSE_SCREAM_AT) / LOSE_SHAKE_STEP + 1e-4f);
            dx = sinf((float)k * 12.9898f) * LOSE_SHAKE_PX;
            dy = cosf((float)k * 78.2330f) * LOSE_SHAKE_PX;
        }
        Sprite *won = spr(S_ZOMBIES_WON);
        if (won->tex) {
            draw_sprite(won,
                    (float)SCREEN_W * 0.5f - LOSE_WON_W * z * 0.5f + dx,
                    (float)SCREEN_H * 0.5f - LOSE_WON_H * z * 0.5f + dy,
                    LOSE_WON_H * z, 0);
        }
    }
}

static void draw_overlays(const Game *world) {
    /* v166：手动炮瞄准准星（跟着手柄光标 / 触屏手指走）。
     * 画在草坪与僵尸之上、HUD 之下 —— 它必须能盖住植物和僵尸，
     * 否则瞄准远处时会被挡住看不见指向哪一格。 */
    /* v170：准星按**像素落点**绘制（与格子解耦，点哪标哪）。aim 在按下 /
     * 跟手 / 抬手时都被夹进草坪矩形，取不到才不画（aim_y 初值 0）。 */
    if (world->state == ST_PLAY && world->cannon_armed && world->aim_y > 0.0f)
        draw_cannon_target(world->aim_x, world->aim_y);

    /* v171：铲子模式英文提示条已按维护者要求关闭。
     * 铲子按钮本身有橙色高亮（draw_ui），不再额外压一行 "SHOVEL tap a plant..."。 */

    /* v91 加农炮手动开火：瞄准态的说明条。
     * v166 起准星贴图已经做出来了（见 draw_cannon_target），这条纯文本
     * 只剩调试价值。v135：与装填指示同属调试渲染，默认关闭。 */
    if (cheat_show_cannon_ui() && world->state == ST_PLAY && world->cannon_armed)
        draw_text_center(480, 500, 3.0f,
                RGBA8(140, 255, 190, 255),
                "CANNON READY  tap target cell to fire  (O cancels)");

    /* v180 大波 / 终波横幅：改用原作 BattleWord 贴图 + 完整动画。
     *   WAVE_BANNER_HUGE  → BattleApproching.png（「一大群僵尸即将来袭！」）
     *   WAVE_BANNER_FINAL → BattleFinalWave.png （「最后一波攻势」）
     * 触发见 battle_wave.c（旗帜波按波次序号取模 / 终波）；时长 WAVE_BANNER_SEC。
     * 动画三段：0.38s 右侧滑入放大淡入 → 停留期呼吸缩放 + 横向抖动（原作
     * Sprite2D Shake 观感）→ 末 0.55s 上浮淡出。 */
    draw_wave_banner_overlay(world);

    /* v141：钱袋 HUD —— 战斗内 UI 最高一层（提示条之上），但仍要在失败黑幕
     * 之下。胜利分支另有调用点：必须在推车金币之后（币飞进袋子会被挡住）。 */
    if (world->state != ST_WIN) draw_battle_hud();

    /* 结算 */
    draw_victory_overlay(world);
    draw_defeat_overlay(world);
}

/* 水池水面：已停用「半透明蓝覆盖层 + 动态高光带」。
 * 背景贴图本身已含完整泳池水面美术，再叠一层半透明蓝 + 移动高光会变成
 * 假的「波光粼粼」脏覆盖层（2026-11-06 用户反馈要求去掉）。
 * 保留函数与调用点，便于日后需要时恢复。 */
/* ---- v133：不可种区域提示 —— v166 起停用 -----------------------------
 * 原作地图的弹坑/瓦砾格 gridType=[4]，地面植物一概种不下去；瓦片硬地
 * gridType=[10,4] 要先放花盆。v133 曾把限制可视化：拿卡时给每一格画
 * 暗底 + 四边框（弹坑红框 / 瓦片棕框），v164 又并入毁灭菇限时弹坑。
 * v166（2026-11-09 用户反馈）：种植前只要一个半透明虚影就够了，
 * 满屏框线既不原作也碍眼，故整块停画。半透明虚影由 draw_plant_ghost()
 * 独立绘制，不受影响；弹坑禁种等**玩法判定**在 battle_actions_plant()，
 * 同样不受影响。
 * 保留函数与调用点，便于日后需要时恢复（原绘制体可从 git 取回）。
 * 背景知识：静态坑判定 battle_map_cell_is_blocked() /
 * battle_map_cell_needs_pot()，动态坑 battle_world_crater_at()。 */
static void draw_unplantable_hint(const Game *world, const TowerDefenseLevelConfig *level) {
    (void)world;
    (void)level;
    /* v166：不再画任何格子框线 / 底色，种植前只保留半透明植物虚影。 */
}

static void draw_water(const Game *world, const TowerDefenseLevelConfig *level) {
    (void)world;
    (void)level;
}

/* ---- v197：冰道（原作 TowerDefenseIceCap）-------------------------------
 * 每行一条，从冰面最左端一直铺到画面右缘。
 * 贴图是原作的 Ice.png（152x72，横向可平铺）+ IceCap.png（28x72 的前端收边），
 * 都从 pck 的 .ctex 原图解出来放进 effects/ice/，没有重绘。
 *
 * 原作的铺法是「一张 152 宽的贴图横向拉长 + UV 重复」：
 *   iceSprite.Scale = (1 + length/150, 1)
 *   shader: COLOR = texture(TEXTURE, UV * vec2(iceLength/150, 1) - vec2(iceLength/150, 0))
 * 等价于在这里按 152 原像素一格一格平铺，最后不足一格时裁源宽度。
 * iceCapSprite 放在 -length（冰面最左端）收边，所以 Cap 画在 front 上。
 *
 * 高度按格高落位：底边压在脚线下面一点（S(8)），往上 72 原像素 ≈ 65 屏幕像素，
 * 占一格的七成 —— 与原图「一条压在地面上的冰带」比例一致。
 */
/* T11 opt-in: ice-tile loop has no other GPU/state/asset operations.
 * Keep the original path unless hardware A/B validation enables this. */
#ifndef PVZH_T11_ICE_TRAIL_BATCH
#define PVZH_T11_ICE_TRAIL_BATCH 0
#endif
static void draw_ice_trails(const Game *world) {
    if (!world) return;
    /* 两张整图先各取一次：png_sprite_texture 是缓存查找，但没必要每行查一遍。 */
    vita2d_texture *tile = png_sprite_steady_texture("effects/ice/ice.png");
    vita2d_texture *cap = png_sprite_steady_texture("effects/ice/icecap.png");
    float tw = tile ? (float)vita2d_texture_get_width(tile) : 0.0f;
    float th = tile ? (float)vita2d_texture_get_height(tile) : 0.0f;
    float cw = cap ? (float)vita2d_texture_get_width(cap) : 0.0f;
    float ch = cap ? (float)vita2d_texture_get_height(cap) : 0.0f;

    for (int r = 0; r < ROWS; ++r) {
        const IceTrail *it = &world->ice[r];
        if (!it->active) continue;
        float front = W2SX(it->front) - 10.0f;
        float right = (float)SCREEN_W;
        if (front >= right) continue;
        float h = S(ICE_TRAIL_ART_H);
        float y = cell_bottom(r) + S(roof_dy_x(world,front)+terrain_dy_x(r,front)) - h;

        if (tw > 0.0f && th > 0.0f) {
            float x = front;
#if PVZH_T11_ICE_TRAIL_BATCH
            SpriteQuadCommand tiles[32];
            size_t tile_count = 0;
#endif
            while (x < right - 0.5f) {
                float tile_y=cell_bottom(r)+S(roof_dy_x(world,x)+terrain_dy_x(r,x))-h;
                float remain = right - x;
                float sw = tw;                         /* 源宽（原像素） */
                if (S(sw) > remain) sw = remain / WORLD_SCALE;
                if (sw <= 0.0f) break;
#if PVZH_T11_ICE_TRAIL_BATCH
                tiles[tile_count++] = (SpriteQuadCommand) {
                    .texture = tile, .x = x, .y = tile_y,
                    .tex_x = 0.0f, .tex_y = 0.0f, .tex_w = sw, .tex_h = th,
                    .scale_x = S(1.0f), .scale_y = S(1.0f),
                    .tint = RGBA8(255, 255, 255, 255), .mirrored = 0
                };
                if (tile_count == sizeof(tiles) / sizeof(tiles[0])) {
                    (void)sprite_quad_submit_ordered(tiles, tile_count, 1);
                    tile_count = 0;
                }
#else
                vita2d_draw_texture_part_scale(tile, x, tile_y, 0.0f, 0.0f,
                                               sw, th, S(1.0f), S(1.0f));
#endif
                x += S(sw);
            }
#if PVZH_T11_ICE_TRAIL_BATCH
            /* Synchronous flush before IceCap, before the next row and
             * before any subsequent render layer. */
            if (tile_count)
                (void)sprite_quad_submit_ordered(tiles, tile_count, 1);
#endif
        }
        /* 前端收边：原作 iceCapSprite.Position = -length，就压在冰面最左端。 */
        if (cw > 0.0f && ch > 0.0f)
            vita2d_draw_texture_part_scale(cap, front, y, 0.0f, 0.0f,
                                           cw, ch, S(1.0f), S(1.0f));
    }
}

/* ---- v163：毁灭菇弹坑（原版 GridItem::DrawCrater）-----------------------
 * 贴图取自「原版逆向」 PVZ-XPLAT-main/Resources/images/crater*.png，
 * 不是杂交版资源；每条都是横向 2 cel：
 *   crater.png / crater_fading.png   180x61  cel0 白天 / cel1 夜晚
 *   crater_water_day|night.png        170x53  cel0 完整 / cel1 淡化的破碎荷叶
 *   crater_roof_left.png   150x87  / crater_roof_center.png 150x77（2 cel）
 * 分支严格对应 GridItem.cpp:227 DrawCrater()：水面 > 屋顶 > 夜间地面 >
 * 白天地面；age>=90s 换淡化贴图（水面 / 屋顶改走 cel1），最后 0.25s
 * alpha 线性 255→0。水面另有 ±2px 正弦浮动（原版周期 2 秒）。 */
static void draw_craters(const Game *world, const TowerDefenseLevelConfig *level) {
    if (!world || !level) return;
    for (int i = 0; i < CRATER_POOL_MAX; i++) {
        const Crater *cr = &world->craters[i];
        if (!cr->used) continue;
        int r = cr->row, c = cr->col;
        float left = CRATER_LIFE_SEC - cr->age;
        if (left <= 0.0f) continue;
        int fading = cr->age >= CRATER_FADE_SEC;
        float a = left < CRATER_ALPHA_SEC ? left / CRATER_ALPHA_SEC : 1.0f;
        if (a < 0.0f) a = 0.0f; if (a > 1.0f) a = 1.0f;
        unsigned int tint = RGBA8(255, 255, 255, (int)(255.0f * a));

        int night = !world->is_day;
        int water = battle_map_cell_is_water(level, r, c);
        const char *path;
        int cel = 0;
        if (water) {
            path = night ? "effects/crater/crater_water_night.png"
                         : "effects/crater/crater_water_day.png";
            cel = fading ? 1 : 0;
        } else if (world->is_roof) {
            path = c < 5 ? "effects/crater/crater_roof_left.png"
                         : "effects/crater/crater_roof_center.png";
            cel = fading ? 1 : 0;
        } else if (night) {
            cel = 1;
            path = fading ? "effects/crater/crater_fading.png"
                          : "effects/crater/crater.png";
        } else {
            path = fading ? "effects/crater/crater_fading.png"
                          : "effects/crater/crater.png";
        }

        int local = 0, count = 0;
        vita2d_texture *tex = png_sprite_steady_page(path, 2, cel, &local, &count);
        if (!tex || count <= 0) continue;
        int cel_w = vita2d_texture_get_width(tex) / count;
        int tex_h = vita2d_texture_get_height(tex);
        if (cel_w <= 0 || tex_h <= 0) continue;

        float x = W2SX(GRID_X + (float)c * CELL_W + terrain_dx_cell(r,c));
        float y = W2SY(GRID_Y + (float)r * CELL_H + world->roof_dy[c]+terrain_dy_cell(r,c));
        float cw = S(CELL_W), ch = S(CELL_H);
        /* 原版 aXPos = 格左 - 8、aYPos = 格顶 + 40（格 80x100）。
         * 贴图按格子等比铺开，不同地图的格宽（后院 78 / 其余 80）都适用。 */
        float bw = cw * ((float)cel_w / 80.0f);
        float bh = ch * ((float)tex_h / 100.0f);
        float bx = x - cw * 0.10f;
        float by = y + ch * 0.40f;
        /* Roof sprites have their own bounds. Centre the current cel on
         * the blocked tile, not a lawn rectangle plus a second PC offset. */
        if (world->is_roof && !water) {
            bx = x + (cw - bw) * 0.5f;
            by = y + (ch - bh) * 0.5f;
        }
        if (water) {
            float phase = (float)r * 3.1415926f + (float)c * 0.7853982f;
            by += S(2.0f) * sinf(phase + cr->age * 3.1415926f);
        }
        vita2d_draw_texture_tint_part_scale(tex, bx, by,
            (float)(local * cel_w), 0.0f, (float)cel_w, (float)tex_h,
            bw / (float)cel_w, bh / (float)tex_h, tint);
    }
}

/* ---- v198：地刺西瓜投掷物残留物 ------------------------------------------
 * 两张贴图是用户给的原图，按 md5 原样复制进 effects/spikerind/，没有手绘、
 * 没有重采样。落点是自由 x（不吸附格心），底边贴 cell_bottom(row)，
 * 屋顶关再补 roof_dy；寿命末尾 SR_FADE_SEC 线性淡出。
 * 用 png_sprite_texture(rel,1) 直接取整图，避开 __part000 分页探测。 */
static void draw_spikerinds(const Game *world, int row) {
    if (!world) return;
    for (int i = 0; i < SR_POOL_MAX; i++) {
        const SpikeRind *sr = &world->spikerinds[i];
        if (!sr->used || sr->row != row) continue;
        float life = sr->full ? SR_FULL_LIFE_SEC : SR_BROKEN_LIFE_SEC;
        float left = life - sr->age;
        if (left <= 0.0f) continue;
        float a = left < SR_FADE_SEC ? left / SR_FADE_SEC : 1.0f;
        if (a < 0.0f) a = 0.0f; if (a > 1.0f) a = 1.0f;
        const char *path = sr->full
            ? "effects/spikerind/spikerind_full.png"
            : "effects/spikerind/spikerind_broken.png";
        vita2d_texture *tex = png_sprite_texture(path, 1);
        if (!tex) continue;
        float tw = (float)vita2d_texture_get_width(tex);
        float th = (float)vita2d_texture_get_height(tex);
        if (tw <= 0.0f || th <= 0.0f) continue;
        float w = S(sr->full ? SR_FULL_W_W : SR_BROKEN_W_W);
        float h = w * th / tw;
        float ground = cell_bottom(sr->row) + S(roof_dy_col(world, sr->col)+terrain_dy_cell(sr->row,sr->col));
        unsigned int tint = RGBA8(255, 255, 255, (int)(255.0f * a));
        vita2d_draw_texture_tint_part_scale(tex,
            sr->x - w * 0.5f, ground - h,
            0.0f, 0.0f, tw, th, w / tw, h / th, tint);
    }
}


/* v204：战场迷雾 —— 照原版 Board::DrawFog()（ports/PVZ-XPLAT-main/src/Lawn/Board.cpp:7627）。
 *
 * 原版逐格画 fog.jpg 的一个 cel，位置 = (列*80 + 雾偏移 - 15, 行*85 + 20)，
 * cel 选型 = mGridCelLook % 8，颜色由两层正弦做「雾在缓慢翻涌」的明暗呼吸：
 *   aTime    = mMainCounter * 2π         （mMainCounter 是 100Hz 帧计数）
 *   phaseX/Y = 6π*列/9 、6π*行/7
 *   motion   = 13 + 4sin(aTime/900 + phaseY) + 8sin(aTime/500 + phaseX)
 *   R=G      = 255 - look*1.5 - motion*1.5
 *   B        = 255 - look - motion
 *   A        = mGridCelFog（0..255，本格浓度）
 * 三个数（13 / 4 / 8）就是雾「呼吸」的幅度，改手感只改这里。
 *
 * 移植差异只有两处，都是坐标系而非算法：
 *   · 格宽高用运行时的 CELL_W / CELL_H（后院 78x85、前院 80x98、SuperBig 27x15），
 *     原版硬编码 80x85 只对应它自己的 9x5 草坪；
 *   · 雾层画在**草坪之上**：原版把它作为 UI 渲染项排在
 *     RENDER_LAYER_FOG(=500000) > 僵尸(303000)/弹丸(305000)，所以雾要盖住
 *     僵尸与子弹、但压不住卡片栏。这里同样在 draw_coins 之后、draw_packets 之前。
 */
static void draw_fog(const Game *world) {
    if (!world || !world->fog_on) return;
    vita2d_texture *tex = png_sprite_texture(FOG_ART_PATH, 1);
    if (!tex) return;   /* 素材缺失就整层不画，不影响任何逻辑 */
    int cols = world->cols;
    if (cols > FOG_GRID_X) cols = FOG_GRID_X;
    int rows = world->rows + 1;
    if (rows > FOG_GRID_Y) rows = FOG_GRID_Y;
    float a_time = world->fog_phase * 100.0f * 6.2831853f;
    const float PI_F = 3.14159265f;
    for (int x = world->fog_left; x < cols; ++x) {
        float phase_x = 6.0f * PI_F * (float)x / 9.0f;
        for (int y = 0; y < rows; ++y) {
            float retreat = world->fog_retreat_t > 0.0f && x < world->fog_retreat_left
                ? 1.0f - world->fog_retreat_t / FOG_RETREAT_SEC : 0.0f;
            int fade = (int)(world->fog_cel[x][y] * (1.0f - retreat) + 0.5f);
            if (fade < 3) continue;            /* 原版 alpha==0 直接跳过 */
            if (fade > 255) fade = 255;
            int look = world->fog_look[x][y];
            int cel  = look % FOG_CEL_COUNT;
            float phase_y = 6.0f * PI_F * (float)y / 7.0f;
            float motion = 13.0f + 4.0f * sinf(a_time / 900.0f + phase_y)
                         + 8.0f * sinf(a_time / 500.0f + phase_x);
            int cv = (int)(255.0f - (float)look * 1.5f - motion * 1.5f);
            int lv = (int)(255.0f - (float)look - motion);
            if (cv < 0) cv = 0; else if (cv > 255) cv = 255;
            if (lv < 0) lv = 0; else if (lv > 255) lv = 255;
            unsigned int tint = RGBA8(cv, cv, lv, fade);
            /* v317：右滑量跟随本关实际步长（6-12 是 3 列，6-1..6-3 仍是 2 列）。 */
            int step = world->fog_retreat_step > 0 ? world->fog_retreat_step : 2;
            float dx = W2SX(GRID_X + (float)x * CELL_W + world->fog_offset + retreat * CELL_W * (float)step + FOG_CEL_X_OFFSET);
            float dy = W2SY(GRID_Y + (float)y * CELL_H + FOG_CEL_Y_OFFSET);
            float u  = (float)(cel * FOG_CEL_W);
            vita2d_draw_texture_part_tint_scale_rotate(tex, dx, dy, u, 0.0f,
                (float)FOG_CEL_W, (float)FOG_CEL_H,
                WORLD_SCALE, WORLD_SCALE, 0.0f, tint);
            /* 原版最后一列再补画一块（aPosX + 80），把草坪右缘外的天平补满。 */
            if (x == cols - 1)
                vita2d_draw_texture_part_tint_scale_rotate(tex, dx + S(CELL_W), dy, u, 0.0f,
                    (float)FOG_CEL_W, (float)FOG_CEL_H,
                    WORLD_SCALE, WORLD_SCALE, 0.0f, tint);
        }
    }
}

/* v190：僵尸亡语坑洞（死灵法师 / 骷髅 / 重生法师 / 骷髅小鬼）。
 *
 * 图集 assets/game/zombie_craters.png：4 列地形 × 8 行（kind*2+stage），
 * 96x96 一格，内容在格里**水平居中、底边贴格底**。所以运行时：
 *   水平：格中心 ± 半格宽；垂直：格脚线往上整格高。
 * 地形照毁灭菇弹坑的四选一（水面 > 夜间 > 白天，水面另有 ±2px 浮动），
 * 因为原作 TowerDefenseCrater.environmentAnimeComponent.SetFrame(isNight,isWater)
 * 就是同一套分支；坑洞图集本身也按这四个分支烘的四列。
 *
 * 阶段：WeatheringComponent 每 15 秒进一阶，所以 0~15s 画 whole、15~30s
 * 画 half；stage 到 2 的那一帧坑洞已经被移除并由同名僵尸接替。 */
static void draw_zombie_craters(const Game *world, const TowerDefenseLevelConfig *level) {
    if (!world || !level) return;
    Sprite *s = spr(S_ZOMBIE_CRATER);
    if (!s || !s->tex) return;
    for (int i = 0; i < ZCR_POOL_MAX; ++i) {
        const ZombieCrater *zc = &world->zcraters[i];
        if (!zc->used || zc->age >= ZCR_LIFE_SEC) continue;
        int r = zc->row, c = zc->col;
        if (r < 0 || r >= ROWS || c < 0 || c >= COLS) continue;
        int night = !world->is_day;
        int water = battle_map_cell_is_water(level, r, c);
        int terrain = water ? (night ? 3 : 2) : (night ? 1 : 0);
        int stage = zc->stage;
        if (stage < 0) stage = 0;
        if (stage >= ZCR_ART_STAGES) stage = ZCR_ART_STAGES - 1;
        int kind = zc->kind;
        if (kind < 0 || kind >= ZCR_ART_KINDS) continue;
        int row = kind * ZCR_ART_STAGES + stage;

        float ax = (float)(terrain * ZCR_ART_CELL_W);
        float ay = (float)(row * ZCR_ART_CELL_H);
        float cell_w = S((float)ZCR_ART_CELL_W);
        float cell_h = S((float)ZCR_ART_CELL_H);
        float cx = terrain_cell_cx(r,c);
        float bottom = W2SY(GRID_Y + (float)r * CELL_H + world->roof_dy[c]+terrain_dy_cell(r,c)) + S(CELL_H);
        float x = cx - cell_w * 0.5f;
        float y = bottom - cell_h;
        if (water) {
            /* 与弹坑同一条水面浮动曲线，让坑洞跟着水波一起起伏。 */
            float phase = (float)r * 3.1415926f + (float)c * 0.7853982f;
            y += S(2.0f) * sinf(phase + zc->age * 3.1415926f);
        }
        float sc = S(1.0f);   /* 1 美术像素 = 1 世界单位 */
        vita2d_draw_texture_part_scale(s->tex, x, y,
            ax, ay, (float)ZCR_ART_CELL_W, (float)ZCR_ART_CELL_H, sc, sc);
    }
}

static int layout_classic_boss_entry_preview(int type, float *x, float *foot, float *height) {
    const char *name = zdef_of(type)->name;
    if (strcmp(name, "ZombieBoss") && strcmp(name, "ZombieBossDave")) return 0;
    /* The combat scale is taller than the screen. Frame the whole idle pose
     * inside the right edge of the entry camera without clipping the head. */
    *height = fminf(*height, 400.0f);
    *foot = fmaxf(*foot, *height + 20.0f);
    *x -= 82.0f;
    return 1;
}

static int draw_classic_boss_entry_preview(int type, float x, float foot, float height, float time) {
    Zombie pose = {0};
    pose.type = type;
    pose.anim = time;
    pose.visual_scale = height / S(697.0f);
    float scale = S(pose.visual_scale);
    float cx = x - (633.0f + 343.0f * 0.5f - 700.0f) * scale;
    float anchor = foot - (-233.0f - 300.0f + 697.0f) * scale;
    return draw_classic_boss_hd_impl(&pose, cx, anchor, height, 0xFFFFFFFFu, 0) ||
           draw_classic_boss_fallback(&pose, cx, anchor, 0xFFFFFFFFu);
}

/* Build the preview from the wave rules once per battle entry. */
static struct { int type; float x, y, w, h; } entry_hit_boxes[BATTLE_ENTRY_PREVIEW_MAX];
static int entry_hit_count;

int battle_entry_preview_hit(int x, int y) {
    for (int i = entry_hit_count - 1; i >= 0; --i) {
        if (x >= entry_hit_boxes[i].x && x < entry_hit_boxes[i].x + entry_hit_boxes[i].w &&
            y >= entry_hit_boxes[i].y && y < entry_hit_boxes[i].y + entry_hit_boxes[i].h)
            return entry_hit_boxes[i].type;
    }
    return -1;
}

void battle_render_entry(const Game *world, const TowerDefenseLevelConfig *level,
                         float camera_offset, int preview_zombies, float preview_time) {
    float saved_camera = CAM_X;
    CAM_X += camera_offset;
    entry_hit_count = 0;
    int is_empty = battle_render_background_draw(level);
    draw_sod(world, level, is_empty);
    draw_water(world, level);
    if (preview_zombies) {
        static BattleEntryPreview previews[BATTLE_ENTRY_PREVIEW_MAX];
        static int cached_rows, count;
        if(entry_preview_level!=level || cached_rows!=world->rows) {
            count=battle_entry_preview(level,world->rows,previews);
            battle_entry_preview_sort(previews,count);
            entry_preview_level=level;cached_rows=world->rows;
        }
        /* v171：用户反馈选卡界面的僵尸预览没有投影。这里按战斗内同一套
         * 地面层做法分两遍：先画所有投影，再画所有本体 —— 否则后画的
         * 僵尸会把前一只的影子压在身子底下，站位一重叠就穿帮。 */
        for (int i=0; i<count; ++i) {
            int row=previews[i].row, type=previews[i].type;
            float stagger=(row%2==1)?-30.0f:0.0f;
            float x=W2SX(battle_map_entry_preview_anchor(level)-(float)previews[i].column*60.0f+stagger)+80.0f;
            float height=zombie_sprite_world_h(type);
            if(height<=0) height=166.0f;
            height=S(height) * little_zombie_scale(level);
            float foot=cell_bottom(row);
            layout_classic_boss_entry_preview(type, &x, &foot, &height);
            float scale = height / S(166.0f);
            if (scale > 2.4f) scale = 2.4f;
            if (scale < 0.15f) scale = 0.15f;
            zombie_sprite_set_preview(i, ZVS_TAG_BATTLE_PREVIEW);
            /* v394（用户）：预览里的气球僵尸用漂浮形态 —— 复用战斗同款
             * Fly 整套条（ZS_BALLOON_FLY）+ 54px 离地，不再播地面 Walk。
             * 离地量与 little_zombie_scale 同比例，影子仍留在地面。 */
            int st = ZS_WALK;
            float bodyfoot = foot;
            if (zombie_sprite_has_balloon_flight(type)) {
                st = ZS_BALLOON_FLY;
                bodyfoot = foot - S(54.0f) * little_zombie_scale(level);
            }
            /* v173：立体剪影关闭，预览只保留椭圆 —— 与战斗内同一套偏移。 */
#if CHAR_SHADOW_SIL
            draw_zombie_silhouette(type, x + height * CHAR_SHADOW_SIL_DX, bodyfoot,
                                   height, st, 0, preview_time, 1, 1.0f,
                                   0, 0, 0);
            zombie_sprite_set_entity(NULL, -1, 0);
#endif
            draw_char_shadow(spr(S_CHAR_SHADOW),
                             x + CHAR_SHADOW_ZOMBIE_DX,
                             foot + CHAR_SHADOW_ZOMBIE_DY, scale, 1.0f);
        }
        for (int i=0; i<count; ++i) {
            int row=previews[i].row, type=previews[i].type;
            float stagger=(row%2==1)?-30.0f:0.0f;
            /* 站位锚点由地图模块给（贴在背景素材右线内侧），镜头摇到素材
             * 右边线为止时僵尸仍站在画面右侧；旧版锚在网格右线，镜头一摇
             * 到底就把僵尸推出画面。
             * 末尾 +80 是屏幕像素：预览整体再往右挪 80，让僵尸站位更靠画面右缘。
             * vXXX：相对原 +100 左移 20 像素（待机界面右栏布局微调）。 */
            float x=W2SX(battle_map_entry_preview_anchor(level)-(float)previews[i].column*60.0f+stagger)+80.0f;
            float height=zombie_sprite_world_h(type);
            if(height<=0) height=166.0f;
            /* v166：战斗开场的僵尸预览也要同比例缩小。原版
             * Zombie.cpp:805 的条件含 theFromWave == ZOMBIE_WAVE_CUTSCENE，
             * 即 CutScene 预览僵尸同样吃 mScaleZombie=0.5；工程预览是
             * 临时 lineup（没有 Zombie 实体），之前漏了这一层。
             * 只缩高度、foot 不动，脚底仍贴地。 */
            height=S(height) * little_zombie_scale(level);
            float foot=cell_bottom(row);
            /* Original preview pauses behavior, but keeps the sprite playing.
             * WALK is a fallback until packetAnimeClip is imported per type. */
            zombie_sprite_set_preview(i, ZVS_TAG_BATTLE_PREVIEW);
            int classic = layout_classic_boss_entry_preview(type, &x, &foot, &height);
            /* v394：与上面剪影同一套口径 —— 气球类换 Fly 条并抬升 54px，
             * 命中框跟随抬升后的身体。classic boss 路径不含气球，不冲突。 */
            int st = ZS_WALK;
            float bodyfoot = foot;
            if (zombie_sprite_has_balloon_flight(type)) {
                st = ZS_BALLOON_FLY;
                bodyfoot = foot - S(54.0f) * little_zombie_scale(level);
            }
            float bw = height * 0.65f, dx = 0.0f;
            (void)zombie_sprite_body_box(type, height, &bw, &dx);
            int box = entry_hit_count++;
            entry_hit_boxes[box].type = type;
            entry_hit_boxes[box].x = x + dx - bw * 0.5f;
            entry_hit_boxes[box].y = bodyfoot - height;
            entry_hit_boxes[box].w = bw;
            entry_hit_boxes[box].h = height;
            if (!(classic && draw_classic_boss_entry_preview(type, x, foot, height, preview_time)) &&
                !draw_zombie_sprite(type,x,bodyfoot-height,height,st,0,preview_time,1,1,0,0,0))
                draw_sprite_center(spr(S_ZOMBIE),x,bodyfoot-height,height,0);
            zombie_sprite_set_entity(NULL, -1, 0);
        }
    }
    CAM_X=saved_camera;
}

/* Night/light mask presentation moved to battle_render_night.c (T03). */

/* T20：纯绘制阶段。自 battle_render_draw 抽出，不改变叠层顺序。
 * 动画页请求依然仅发生在 draw 阶段，不在这里做同步资源加载。 */
static void draw_battle_portal_visuals(const Game *world) {
    if (world->portal_count > 0) {
        for (int k = 0; k < world->portal_count; ++k) {
            const PortalPair *p = &world->portals[k];
            if (!p->active) continue;
            int shape = p->shape;
            if (shape < 0 || shape >= PORTAL_ART_SHAPES) shape = 1;
            int phase = p->phase;
            if (phase < 0 || phase >= PORTAL_ART_CLIPS) phase = PORTAL_PHASE_PULSE;
            const PortalArtClip *clip = &PORTAL_ART[shape][phase];
            if (clip->frames <= 0 || clip->fps <= 0.0f) continue;
            int frame = (int)(p->anim_t * clip->fps);
            if (phase == PORTAL_PHASE_PULSE) frame %= clip->frames;
            else if (frame >= clip->frames) frame = clip->frames - 1;
            if (frame < 0) frame = 0;
            for (int gate = 0; gate < 2; ++gate) {
                int col = gate ? p->col2 : p->col1;
                int row = gate ? p->row2 : p->row1;
                if (col < 1 || col > world->cols || row < 1 || row > world->rows) continue;
                int local = 0, count = 0;
                vita2d_texture *tex = png_sprite_page(clip->path, clip->frames,
                                                      frame, &local, &count);
                if (!tex || count <= 0) continue;
                int fw = vita2d_texture_get_width(tex) / count;
                int fh = vita2d_texture_get_height(tex);
                if (fw <= 0 || fh <= 0) continue;
                /* 原作 PortalCircle.tscn: offset=(-40,-120)，节点在格子左上 + 半格宽。
                 * 换算到统一画布后，贴图中心 ≈ 格子中心 x+30 / 脚底 y-10（world 单位）。 */
                float cx = cell_cx(col - 1) + S(30.0f);
                float cy = cell_foot(row - 1) - S(10.0f);
                vita2d_draw_texture_part_tint_scale_rotate(
                    tex, cx, cy, (float)(local * fw), 0.0f,
                    (float)fw, (float)fh, WORLD_SCALE, WORLD_SCALE, 0.0f,
                    RGBA8(255, 255, 255, 255));
            }
        }
    }
}

/* T20：纯绘制阶段。自 battle_render_draw 抽出，不改变叠层顺序。
 * 动画页请求依然仅发生在 draw 阶段，不在这里做同步资源加载。 */
static void draw_battle_wave_tip(const Game *world) {
    if (world->wave_tip_t > 0.0f && world->wave_tip[0]) {
        static vita2d_font *tips_font;
        static int tips_font_loaded;
        if(!tips_font_loaded) {
            tips_font=asset_load_font("app0:assets/pvz_fzjz.ttf");
            tips_font_loaded=1;
        }
        float fade=world->wave_tip_t<0.3f ? world->wave_tip_t/0.3f : 1.0f;
        unsigned int alpha=(unsigned int)(255.0f*fade);
        vita2d_draw_rectangle(0,398,960,100,RGBA8(0,0,0,(int)(150*fade)));
        if(tips_font) {
            unsigned int size=25;
            while(size>16 && vita2d_font_text_width(tips_font,size,world->wave_tip)>900) --size;
            float x=480.0f-vita2d_font_text_width(tips_font,size,world->wave_tip)*0.5f;
            int baseline=456;
            /* Hard-edged down-right shadow, then black outline and gold text. */
            vita2d_font_draw_text(tips_font,(int)x+4,baseline+4,RGBA8(0,0,0,alpha),size,world->wave_tip);
            for(int oy=-1;oy<=1;++oy) for(int ox=-1;ox<=1;++ox)
                if(ox || oy) vita2d_font_draw_text(tips_font,(int)x+ox,baseline+oy,RGBA8(0,0,0,alpha),size,world->wave_tip);
            vita2d_font_draw_text(tips_font,(int)x,baseline,RGBA8(255,235,150,alpha),size,world->wave_tip);
        } else draw_text_center(480,435,2.5f,RGBA8(255,235,150,alpha),world->wave_tip);
    }
}

/* T20：纯绘制阶段。自 battle_render_draw 抽出，不改变叠层顺序。
 * 动画页请求依然仅发生在 draw 阶段，不在这里做同步资源加载。 */
static void draw_battle_slot_overlay(const Game *world) {
    if (world->slot_mode && world->state == ST_PLAY) {
        vita2d_texture *slot_overlay = battle_render_assets_get(BART_SLOT_OVERLAY);
        if (slot_overlay) vita2d_draw_texture_scale(slot_overlay, SLOT_X, SLOT_Y,
            SLOT_W / (float)vita2d_texture_get_width(slot_overlay),
            SLOT_H / (float)vita2d_texture_get_height(slot_overlay));
        for (int i = 0; i < 3; ++i) {
            int symbol = world->slot_reel[i];
            /* Individual reels stop from left to right.  Animation is visual
             * only; the already-rolled result cannot change while spinning. */
            if (world->slot_spinning && world->slot_timer > (2-i)*0.22f)
                symbol = ((int)(world->t * 18.0f) + i * 2) % 6;
            float x = SLOT_X + 59.0f + i * 59.0f;
            if (symbol < 4)
                draw_original_plant_card_rect(SLOT_PLANTS[world->slot_mode - 1][symbol], x, SLOT_Y + 18.0f, 43.0f, 43.0f);
            else if (symbol == 4)
                draw_sprite_tint(spr(S_SUN), x + 3.0f, SLOT_Y + 20.0f, 37.0f, 0,
                                 RGBA8(255,255,255,255));
            else
                coin_art_draw(COIN_ART_DIAMOND, x + 21.0f, SLOT_Y + 40.0f,
                              0.65f, 1.0f, coin_art_time());
        }
        const char *message = world->slot_spinning ? "SPINNING" :
            world->slot_message_timer > 0 && world->slot_message == -2 ? "NOT ENOUGH SUN" :
            world->slot_message_timer > 0 && world->slot_message == -1 ? "MISS" :
            world->slot_message_timer > 0 && world->slot_message == 3 ? "TRIPLE!" :
            world->slot_message_timer > 0 && world->slot_message == 1 ? "WIN!" : "SPIN 25";
        draw_text_center(SLOT_X + SLOT_W * 0.5f, SLOT_Y + 80.0f, 1.4f,
                         RGBA8(255,240,170,255), message);
    }
}
void battle_render_draw(const Game *world, const TowerDefenseLevelConfig *level) {
    unsigned long long census_timer=sprite_profile_begin(SDS_PHASE_WORKSET);
    /* Census includes live entities even when their current PNG page is pending. */
    if(PVZ_PERF_STATS){
        for(int r=0;r<ROWS;r++)for(int c=0;c<COLS;c++)for(int sl=0;sl<TD_SLOT_COUNT;sl++){
            const Plant *p=&world->plants[r][c][sl];if(!p->used)continue;
            int state=0;float time=0;plant_render_state(world,p,r,c,sl,&state,&time);
            png_sprite_cache_workset_entity(pdef(p->type)->saveName,state);
        }
        for(int i=0;i<ZOMBIE_COUNT;i++){const Zombie*z=&world->zombies[i];if(z->used)png_sprite_cache_workset_entity(zdef(z)->name,zombie_visual_state(z));}
    }
    sprite_profile_end(SDS_PHASE_WORKSET,census_timer);
#if DOOM_SHOW_ENABLE
    /* V173：爆炸震屏。整帧位移只在渲染期生效 —— UI 走绝对屏幕坐标不受影响，
     * 结束后严格还原，逻辑层读到的 CAM_X / CAM_Y 始终是原值。
     * 0.20s 内 6 → -3 → 1.5 → -0.75（原版 CameraShake 的二分衰减；
     * v191 起步幅度由 5 提到 6）。 */
    float doom_shx = 0.0f, doom_shy = 0.0f;
    doom_shake_offset(world, &doom_shx, &doom_shy);
    /* v191：寒冰菇冰蓝闪的震屏与毁灭菇各自独立，同帧都有就叠加。 */
    float cold_shx = 0.0f, cold_shy = 0.0f;
    cold_shake_offset(world, &cold_shx, &cold_shy);
    float saved_cam_x = CAM_X, saved_cam_y = CAM_Y;
    CAM_X += doom_shx + cold_shx;
    CAM_Y += doom_shy + cold_shy;
#endif
    /* v140：预览影子取待机首帧，所以「卡槽里的卡」和「草坪上的临时卡包」
     * 都要提前把那一页排进异步加载队列，选卡当帧就画得出来。 */
    {
        int pt = 0, gray = 0;
        if (world->selected_packet > 0 && world->selected_packet <= PACKET_POOL_MAX) {
            const Packet *pk = &world->packets[world->selected_packet - 1];
            if (pk->used) pt = pk->plant_type;
        } else if (world->card_focus && world->selected >= 0 &&
                   world->selected < world->seed_count) {
            const Seed *seed = &world->seeds[world->selected + 1];
            pt = seed->plant_type;
            gray = seed->imitater;
        }
        if (pt > 0 && pt <= TD_PLANT_COUNT)
            plant_sprite_prefetch(pdef(pt)->saveName, gray);
    }
    int is_empty = battle_render_background_draw(level);
    draw_sod(world, level, is_empty);
    draw_water(world, level);      /* 水池行水面（背景之上、植物之下） */
    /* v197：冰道 —— 地面层，压在草坪之上、墓碑 / 植物 / 僵尸之下。 */
    draw_ice_trails(world);
    /* v193 我是僵尸：分界列与每行脑子同属地面层，排在墓碑 / 罐子 / 角色之前。 */
    draw_izm_field(world);
    if (!world->izm_mode)
        draw_field_stripe(world, battle_bowling_stripe_column(level ? level->name : NULL));
    /* v184：弹坑是地面凹陷，必须排在所有占格实体（墓碑 / 罐子）**之前**。
     * 原顺序把 draw_craters 放在 draw_graves 之后，坑贴图铺在格子的
     * y+0.40~1.01ch，正好盖住墓碑 y+0.12~0.92ch 的下半身 —— 也就是
     * 反馈里的「墓碑被弹坑挡住」。生成侧（v184）已禁止碑坑同格，这里
     * 再兜一层：万一先立碑、后来毁灭菇在同格炸出坑，碑仍完整可见。 */
    draw_craters(world, level);    /* v163 毁灭菇弹坑：地面层最底、植物之下 */
    /* v190：僵尸亡语坑洞同属地面层，排在墓碑/罐子之前 —— 坑是地上的凹陷，
     * 不该盖住站在同格的障碍物。 */
    draw_zombie_craters(world, level);
    draw_grave_shadows(world);
    draw_vase_shadows(world);
    draw_unplantable_hint(world, level);
    draw_rake(world);
    draw_character_shadows(world);
    draw_projectile_shadows(world);

    /* The belt and its cards sit behind the lawn's row-sorted entities. */
    if (world->conveyor_active) draw_seed_cards(world, battle_ui_shows_sun(world));

    const Plant *shovel_plant = shovel_highlight_plant(world);
    ZombieDrawRows zombie_rows, garlic_rows;
    build_zombie_draw_rows(world, &zombie_rows, &garlic_rows);
    int sleep_markers = 0;
    ProjectileDrawRows projectile_rows;
    build_projectile_draw_rows(world, &projectile_rows);
    /* 战场实体按地面行从远到近绘制，同格保留原有的覆盖顺序。 */
    for (int row = 0; row < world->rows; ++row) {
        draw_graves(world, row);
        draw_vases(world, row);
        draw_mower_row(world, row);
        draw_squashes(world, row);
        if (world->state == ST_PLAY && row == world->cursor_row && !cheat_show_grid_cursor())
            draw_grid_focus(world);
        draw_plants(world, shovel_plant, row);
        draw_placed_ladders(world, row);
        draw_spikerinds(world, row);
        draw_zombie_row(world, row, &zombie_rows);
        battle_render_armor_fly_row(world, row);
        draw_sleep_zzz_row(world, row, &sleep_markers);
        for (int c = 0; c < COLS; ++c)
            for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
                const Plant *p = &world->plants[row][c][sl];
                if (p->used && p->squash_phase && (p->squash_phase == 2 || p->squash_elapsed >= 0.75f))
                    draw_plant_visual(world, p, row, c, -1, sl, shovel_plant);
            }
        draw_bowling_plants(world, row);
        draw_garlic_effects(world, row, &garlic_rows);
        draw_projectiles(world, row, &projectile_rows);
        draw_plant_health_row(world, row);
    }
    draw_impacts(world);
    draw_suns(world);
    draw_coins(world);             /* v74 金币/钻石 */
    draw_fog(world);               /* v204 浓雾层：盖住草坪/僵尸/弹丸，压在卡片栏之下 */
    battle_render_night_draw(world, level);
    battle_render_night_snow(world, level);
    draw_packets(world);
    draw_cursor(world);
    draw_lookstar_previews(world, level);  /* v159 观星格提示（固定虚影，复用种植影子） */
    draw_plant_ghost(world, level);   /* v134 半透明种植影子（跟着光标，画在最上层） */
    draw_ui(world, level);
    /* ---- v132 波次事件表现层（状态由 gameplay/wave_events.c 维护）----
     * 条纹行 / 符文风暴染色 / 传送门标记 / TipsPlay 提示条。纯绘制，不改玩法。 */
    if (world->stripe_row > 0 && world->stripe_row <= MAX_ROWS) {
        float sy = cell_cy(world->stripe_row - 1);
        vita2d_draw_rectangle(0.0f, sy - 5.0f, (float)SCREEN_W, 10.0f,
                              RGBA8(255, 230, 120, 70));
    }
    if (world->rune_color) {
        unsigned int tint;
        const char *label;
        switch (world->rune_color) {
        case 1: tint = RGBA8(150, 70, 200, 26);  label = "符文风暴 · 紫"; break;
        case 2: tint = RGBA8(70, 140, 230, 26);  label = "符文风暴 · 蓝"; break;
        case 3: tint = RGBA8(220, 60, 50, 26);   label = "符文风暴 · 红"; break;
        case 4: tint = RGBA8(70, 200, 110, 26);  label = "符文风暴 · 绿"; break;
        default: tint = RGBA8(240, 160, 50, 26); label = "符文风暴 · 橙"; break;
        }
        vita2d_draw_rectangle(0.0f, 0.0f, (float)SCREEN_W, (float)SCREEN_H, tint);
        draw_text_center(480, 40, 2.2f, RGBA8(255, 250, 225, 235), label);
    }
    /* v162：传送门改用原作 pck 的 AdobeAnimate 贴图（Circle/Square/Rhombus，
     * Appear / Pulse / Dissapper 三段）。帧条格式与 plants_anim 一致，走
     * png_sprite_page() 分页缓存；画布是原作舞台像素，绘制时乘 WORLD_SCALE。 */
    draw_battle_portal_visuals(world);
    /* v165：砸罐锤压在角色之上（原作锤子是 vase 的子节点，z 最高）。 */
    draw_vase_hammer(world);
    /* v167：锤僵尸的锤子跟着指针，永远压在僵尸之上、UI 之下。 */
    draw_hammer_cursor(world);
    draw_battle_wave_tip(world);
    draw_battle_slot_overlay(world);
    draw_overlays(world);
    /* v224：1-5 铲子教程（戴夫对话 / 底部提示条）压在 HUD 之上、全屏演出之下。 */
    battle_tutorial_draw(world);
#if DOOM_SHOW_ENABLE
    /* V173：屏幕级演出压在 UI 之上（原版 FullScreenColorRect 在更高 CanvasLayer）。 */
    draw_doom_screen_fx(world);
    draw_cold_screen_fx(world);   /* v191：寒冰菇类冰蓝闪（压在毁灭菇紫闪之上） */
    draw_deep_cold_screen_fx(world);   /* v209：「深寒!!」压在最上层 */
    CAM_X = saved_cam_x;
    CAM_Y = saved_cam_y;
#endif
    /* v305：不受 DOOM_SHOW_ENABLE 开关影响，爆发必闪。 */
    draw_inspiration_screen_fx(world);
}
