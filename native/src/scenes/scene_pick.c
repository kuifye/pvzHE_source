#include "asset_path.h"
/* Card picker: compact paged grid with source-derived panel textures.
 * v276：右下角「主菜单」挪去右上角 (820,24)，原位置换成「戴夫商店」
 *       （SCENE_SHOP，按 app_shop_unlocked() 把关）；「选择关卡」不动。
 *       从商店按「返回」回到这里时走 app_shop_back() 软返回，已选的卡、页、
 *       焦点、入场动画阶段全部保留，不重跑 battle_start()+pick_enter()。 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <vita2d.h>
#include "app.h"
#include "debug_cheat.h"
#include "scene.h"
#include "input.h"
#include "render.h"
#include "ui.h"
#include "rendering/pvz_nav_button.h"
#include "orig/td_challenge_levels.h"
#include "orig/td_minigame_levels.h"   /* 小游戏 58 关卡组表 */
#include "battle.h"
#include "battle_tutorial.h"
#include "dave_sprite.h"
#include "plant_sprite.h"
#include "rain_rules.h"
#include "conveyor_rules.h"
#include "audio/audio_sfx.h"
#include "orig/td_plant.h"
#include "orig/td_plant_intros.h"
#include "orig/td_plant_unlocks.h"   /* v171：按获取关卡排序选卡 */
#include "orig/td_zombie.h"              /* v129 魅惑僵尸卡 */
#include "gameplay/challenge_balance.h"  /* v245：挑战卡池补底座植物 */
#include "gameplay/plant_behavior.h"     /* v311：升级卡（替换种植）判定 */
#include "gameplay/plant_sources.h"     /* v384：狭义原版判定（原版卡槽共用） */
#include "gameplay/shop_rules.h"          /* v312：升级卡第二来源（戴夫商店 Packet 货架） */
#include "gameplay/challenge_wave.h"
#include "zombie_sprite.h"
#include "orig/td_almanac_zombies.h"
#include "battle_entry_preview.h"
#include "battle_render.h"
#include "../rendering/sprite_desaturate.h"
#include "../animation/animation_data_path.h"  /* v230：ux0 数据包优先 / app0 回退 */
#define PICK_COLS 11
#define PAGE_SIZE 66
#define X0 35.0f
#define Y0 128.0f
#define DX 43.55f
#define DY 59.5f
#define CW 41.0f
#define CH 57.0f
/* v276：战斗前选卡界面的右下角导航重排 ——
 *   · 「主菜单」挪到右上角 (820,24)，与戴夫商店右上角「禅境花园」按钮同坐标同款；
 *     顶栏卡槽最宽时 78 + (10*39+12) = 480，右上角这块是空的，不会压住阳光/卡槽。
 *   · 原来的 (714,492) 换成「戴夫商店」；(834,492)「选择关卡」不动。
 * 绘制和 pick_update 的触摸热区必须共用这组宏，别只改画不改命中。 */
#define PICK_NAV_W 110.0f
#define PICK_NAV_H  40.0f
#define PICK_MENU_BTN_X 820.0f
#define PICK_MENU_BTN_Y  24.0f
#define PICK_SHOP_BTN_X 714.0f
#define PICK_SHOP_BTN_Y 492.0f
#define PICK_LEVEL_BTN_X 834.0f
#define PICK_LEVEL_BTN_Y 492.0f
typedef struct { const char *bank, *category, *name; } PacketCategoryEntry;
typedef struct { const char *level, *method; const char *const *cards; int count; } LevelSeedBankMeta;
#include "orig/td_level_seedbank.h"
static int picked_has(int type);
static int orig_has(int type);
static int base_has(int type);
static int locked_cards[APP_MAX_SEEDS], locked_count, missing_locked;
static int preset_ready, unsupported_preset, unsupported_mode;
/* v189：生存续战选卡。置位时保留上一轮卡组、不自动铺卡、不跳过选择。 */
static int resume_keep_cards;
static int dave6_intro_line = -1;
/* 1=midnight gift, 2=snow, 3=shop key, 4=night-to-midnight warning. */
static int dave6_intro_kind;
static float dave6_intro_age;
static const char *const dave_original_seed_lines[] = {
 "我捡到了一包来自特殊时空的种子。",
 "里面有几十种植物。",
 "他们都正在发芽。",
 "如果你能坚持到晚上夜里。",
 "邻居，这些种子就都归你了！"
};
static const char *const dave6_midnight_lines[] = {
    "夜越来越深了。", "小心你的植物。", "他们需要睡觉。"
};
static const char *const dave6_intro_lines[] = {
    "深夜寒雾会让植物结霜。", "蓝色会逐渐加深，三秒后结冰休眠。", "冰系和火系抗冻，咖啡豆可以叫醒冻住的植物。",
    "我在草坪上种了一株辣椒阳光菇。", "它能温暖周围九格。", "因为它很辣！"
};
#define DAVE_CACTUS_GIFT_LINE 6
static const char *const dave_shop_key_lines[] = {
    "哦，我的邻居。", "你找到了我的车钥匙！", "你知道这意味着什么吗？",
    "现在花哨小玩意开店了！", "但我后院里都是僵尸，希望他半夜不会爬过来。",
    "帮我清理他们，这些小玩意就给你……", "这个给你！", "因为我很疯狂！"
};
static const char *const dave6_snow_lines[] = {
    "天气越来越冷了！", "下雪了，后院也起了浓雾。", "快用火源保护你的植物！"
};
static const LevelSeedBankMeta *level_seedbank(void) {
    /* 新冒险关有独立稳定 ID，不能从旧关编号的元数据表找到选卡方式。 */
    const char *id=app_level()->name;
    if (id && strcmp(id,"Dave3_01") && strcmp(id,"Dave3_02") && (!strncmp(id,"Dave3_",6) || !strncmp(id,"Dave6_",6))) {
        static LevelSeedBankMeta custom;
        custom.level=id; custom.method="Choose"; custom.cards=NULL; custom.count=0;
        return &custom;
    }
    for(unsigned i=0;i<sizeof(LEVEL_SEEDBANK_META)/sizeof(LEVEL_SEEDBANK_META[0]);++i)
        if(!strcmp(LEVEL_SEEDBANK_META[i].level,app_level()->name)) return &LEVEL_SEEDBANK_META[i];
    /* 小游戏 58 关不在生成的元数据表里，方法由 MINIGAME_DECKS 提供；
     * Conveyor/Rain 的卡池查 td_minigame_special.h。 */
    /* 挑战关卡(td_challenge_levels.h)不在生成的 LEVEL_SEEDBANK_META 里。
     * Method=Preset -> setup_preset() 铺整副固定卡；
     * Method=Choose -> Value 是必选(locked)卡，交给 setup_locked_cards()。 */
    for(int i=0;i<CHALLENGE_DECK_COUNT;i++)
        if(!strcmp(CHALLENGE_DECKS[i].level,app_level()->name)) {
            static LevelSeedBankMeta challenge;
            /* v245：挑战卡池里若有「必须种在别的植物身上」的升级/双底座
             * 植物，把底座（原始植物）补进预选池 —— 否则 Preset 关整副
             * 固定卡里没有底座，那张卡永远种不下去。缓冲必须是 static：
             * 返回的 &challenge 会在整个选卡期间被反复读取。 */
            static const char *aug[CHB_MAX_CARDS];
            int n=chb_augment_cards(CHALLENGE_DECKS[i].cards,
                                    CHALLENGE_DECKS[i].count,
                                    aug,CHB_MAX_CARDS);
            challenge.level=app_level()->name;
            challenge.method=CHALLENGE_DECKS[i].method;
            challenge.cards=(const char *const *)aug;
            challenge.count=n;
            return &challenge;
        }
    for(int i=0;i<MINIGAME_DECK_COUNT;i++)
        if(!strcmp(MINIGAME_DECKS[i].level,app_level()->name)) {
            static LevelSeedBankMeta mini;
            mini.level=app_level()->name;
            mini.method=MINIGAME_DECKS[i].method;
            mini.cards=MINIGAME_DECKS[i].cards;
            mini.count=MINIGAME_DECKS[i].count;
            return &mini;
        }
    /* v189：生存 60 关是运行时重建的中文关卡名，不在 pck 元数据表里。
     * 少了这条 fallback，level_seedbank() 返回 NULL -> unsupported_mode=1，
     * 选卡界面只能按 CIRCLE 退出，玩家根本进不了战斗（生存模式实际断点）。
     * 按原版生存模式给 Choose 卡池：无必选卡，玩家自由选满卡槽。 */
    if(app_level_is_survival()) {
        static LevelSeedBankMeta survival;
        survival.level=app_level()->name;
        survival.method="Choose";
        survival.cards=NULL;
        survival.count=0;
        return &survival;
    }
    return NULL;
}
static void setup_locked_cards(void) {
    locked_count=missing_locked=0;
    const LevelSeedBankMeta *m=level_seedbank();
    if(!m || strcmp(m->method,"Choose")) return;
    for(int i=0;i<m->count;i++) {
        int found=0;
        for(int j=0;j<TD_PLANT_COUNT;j++) if(!strcmp(TD_PLANTS[j].saveName,m->cards[i])) {
            found=1;
            int duplicate=0;
            for(int k=0;k<locked_count;k++) if(locked_cards[k]==j+1) duplicate=1;
            if(!duplicate && locked_count<app_seed_capacity()) locked_cards[locked_count++]=j+1;
            else if(!duplicate) missing_locked++;
            break;
        }
        if(!found) missing_locked++;
    }
}
/* Fixed decks are used only if every configured card is supported and fits.
 * Duplicate entries are intentional and remain separate cards. */
static void setup_preset(void) {
    preset_ready=unsupported_preset=0;
    const LevelSeedBankMeta *m=level_seedbank();
    if(!m || strcmp(m->method,"Preset")) return;
    if(m->count<1 || m->count>app_seed_capacity()) { unsupported_preset=1; return; }
    int cards[APP_MAX_SEEDS];
    for(int i=0;i<m->count;i++) {
        cards[i]=0;
        for(int j=0;j<TD_PLANT_COUNT;j++)
            if(!strcmp(TD_PLANTS[j].saveName,m->cards[i])) { cards[i]=j+1; break; }
        /* v129：Zombie* 是 Override.Hypnoses=true 的魅惑僵尸卡，
         * 不是「未移植植物」。编成 PICK_MAKE_ZOMBIE(ztype) 让固定卡组放行。 */
        if(!cards[i]) {
            const ChallengeZombieCard *zc=challenge_zombie_card(m->cards[i]);
            if(zc) cards[i]=PICK_MAKE_ZOMBIE((int)(td_zombie_find(zc->zombie)-TD_ZOMBIE_DEFS));
        }
        if(!cards[i]) { unsupported_preset=1; return; }
    }
    memcpy(app.picked,cards,(size_t)m->count*sizeof(cards[0]));
    app.picked_count=m->count;
    preset_ready=1;
}
static int is_locked(int type) {
    for(int i=0;i<locked_count;i++) if(locked_cards[i]==type) return 1;
    return 0;
}
static void apply_locked_cards(void) {
    int old[APP_MAX_SEEDS], old_count=app.picked_count;
    if(old_count<0) old_count=0;
    if(old_count>APP_MAX_SEEDS) old_count=APP_MAX_SEEDS;
    memcpy(old,app.picked,sizeof(old)); app.picked_count=0;
    for(int i=0;i<locked_count && app.picked_count<app_seed_capacity();i++)
        app.picked[app.picked_count++]=locked_cards[i];
    for(int i=0;i<old_count && app.picked_count<app_seed_capacity();i++)
        if(!is_locked(old[i])) app.picked[app.picked_count++]=old[i];
}
#include "orig/td_packet_categories.h"
#include "gameplay/packet_extra.h"   /* v247：手工新增植物的卡池条目（生成表不可改） */
/* v98b：侧栏顺序交换为 杂交/原版/特殊/彩色，进选卡默认停在杂交页。
 * v311（用户 2026-11-15）：侧栏改名 + 重新分配 ——
 *   原「特殊」(Gold)        整页并入原「彩色」(Diamond/Colour/Star)；
 *   原「特殊」这一格改名「升级」，装「需要替换种植」的升级卡；
 *   原「彩色」这一格改名「特殊」，装上面合并后的那一堆。
 * 于是四页分别是 杂交 / 原版 / 升级 / 特殊。 */
static const char *category_labels[] = {"杂交","原版","升级","特殊"};
/* v98 分类修正：原作数据里「Original」这个标签是广义的——
 *   OriginalPlant 包   = 真正的原版植物 49 株
 *   GeneralPlant 包自己 = 另外 20 株杂交植物也标成了 Original
 *     （冰炬高坚果/寒光土豆雷/冰锥射手/双子阳光向日葵/机枪香蒲/三叶仙人掌/
 *      冰焰南瓜壳/机枪花盆/魅惑菇丛/双重玉米卷香蒲/原始钢刺果/冰冰凉凉大喷菇/
 *      爆米花投手/玉米旋转机/玉米卷重炮手/南瓜堡垒/Z型机枪射手/冰炬魅惑菇/
 *      红眼毁灭菇/冰火裂荚机枪射手）
 * 以前「原版」页直接吃广义标签，这 20 株就混进了原版页。现在按狭义 49 株
 * 判定：狭义内的留在「原版」，狭义外的 Original 条目改归「杂交」。 */
/* v384：狭义原版判定统一走 plant_sources.c，选卡「原版」页、模仿者灰层、
 * 原版卡槽（app.c 的卡组整理）共用同一份口径，不再各抄一份。 */
static int is_narrow_original(const char *name) {
    return plant_is_narrow_original(name);
}
/* v311：「升级」页装的卡（紫卡升级语义）—— 判据只有一条：
 * gameplay/plant_behavior.c 的两张底座表（s_upgrade_base[] / s_dual_base[]）
 * 命中，也就是「必须种在指定底座植物上、落位后把底座换掉」的那些。
 *
 * v315（用户 2026-11-15）：撤掉 v312 加的第二个来源（戴夫商店 Packet 货架）。
 * 商店里卖 ≠ 升级卡：吸金磁射手 / 坚果存钱罐 / 钻石种子 / 水晶蜗牛 / 花园
 * 套装在 pck 里没有 plantCover，冰焰南瓜壳 / 南瓜堡垒的 cover 是「壳」，都不是
 * 「有底座、替换升级」，所以都不进这一页 —— 前者按原分类 Colour 落「特殊」，
 * 后者按原分类 Original 落「杂交」。它们不需要排除表：判据里根本不含它们。
 *
 * 想让某株进升级页，就只往那两张底座表加一行；别在这里另开判据。
 * 这里只做一次预计算：选卡每帧要为 66 个网格 + 10 个卡槽挑卡框，不能每帧
 * 都拿 saveName 去线性扫表。 */
static int upgrade_card_flag[TD_PLANT_COUNT];
static int upgrade_card_ready;
static void ensure_upgrade_cards(void) {
    if (upgrade_card_ready) return;
    upgrade_card_ready = 1;
    for (int i=0;i<TD_PLANT_COUNT;++i)
        upgrade_card_flag[i]=pb_is_base_replace_name(TD_PLANTS[i].saveName);
}
static int is_upgrade_card(int type) {
    if (type<1 || type>TD_PLANT_COUNT) return 0;
    ensure_upgrade_cards();
    return upgrade_card_flag[type-1];
}
static int is_upgrade_card_name(const char *name) {
    if (!name) return 0;
    ensure_upgrade_cards();
    for (int k=0;k<TD_PLANT_COUNT;++k)
        if (!strcmp(TD_PLANTS[k].saveName,name)) return upgrade_card_flag[k];
    return 0;
}
static int category_matches(int tab,const char *source,const char *name) {
    if(!source)return 0;
    if(name && (!strcmp(name,"PlantPuffShroom") || !strcmp(name,"PlantCactus")))return tab==0;
    /* v311/v315：「升级」页只装升级卡（替换种植类，判据只认底座表），
     * 而且这类卡**只**在这一页出现 —— 原先挂在 White/Original/Gold/
     * Diamond/Colour/Star 的条目全部让位。这样「特殊里的卡全部放到彩色里」
     * 之后，紫卡不会在两页重复出现。 */
    { int upg=is_upgrade_card_name(name);
      if(tab==2)return upg;
      if(upg)return 0; }
    /* tab0=杂交 tab1=原版（v98b 交换过位置） */
    if(tab==1)return !strcmp(source,"Original") && is_narrow_original(name);
    if(tab==0)return !strcmp(source,"White") || (!strcmp(source,"Original") && !is_narrow_original(name));
    /* tab3=特殊：v311 起原「特殊」(Gold) 整页并入原「彩色」(Diamond/Colour/Star)。 */
    return !strcmp(source,"Gold") || !strcmp(source,"Diamond") ||
           !strcmp(source,"Colour") || !strcmp(source,"Star");
}
static int category, visible[TD_PLANT_COUNT], visible_count;
/* view: 0=picker, 1=travel to lawn, 2=viewing lawn, 3=returning. */
static int focus,page,loaded,view,card_group;
static float imitater_notice;
/* v236：同一处提示要能说「卡槽已满」和「先去戴夫商店买」两件事。 */
static const char *imitater_notice_text="卡槽已满";
static float view_time;
/* v92 模仿者（原版 PvZ1 机制）：右侧栏入口点开后进入一个「灰色选择层」，
 * 布局与原版页完全一致，只是整屏多一层灰。卡池固定为 Original，
 * 因为原版模仿者复制的是原版植物；模仿者自己不能当目标。 */
static int imit_picking;      /* 1 = 灰色选择层打开 */
static int imit_page, imit_focus;
static int imitater_target;   /* 已选中的模仿目标 type（1-based），0=未选 */
static int imit_visible[TD_PLANT_COUNT], imit_visible_count;
static int last_unlock_cheat, last_capacity;
/* 0: travel right, 1: travel to picker view, 2: choose, 3: close,
 * 5: travel home, 4: ready. Original default travel is 1.5s and exit 0.5s. */
static int phase;
/* Requested once during the end-of-picker camera/Ready-Set-Plants sequence,
 * not during MENU or render. Does not change the chosen deck. */
static int s_selected_card_prewarm_cursor;
static float phase_time, entry_return_from, preview_time;
/* 镜头右移幅度不再写死：按当前关卡背景贴图右线算（battle_map），
 * 保证镜头摇到素材右边线为止。见 battle_map_entry_camera_offset。 */
static float entry_right_offset(void) { return battle_map_entry_camera_offset(app_level()); }
#define ENTRY_TRAVEL_TIME 1.5f
#define ENTRY_EXIT_TIME 0.5f
/* PacketBank.tscn: Translate moves vertically between y=600 and y=80
 * in 0.25 seconds. Its cubic interpolation eases at both ends. */
#define PICK_PANEL_TIME 0.25f
#define PICK_PANEL_TRAVEL 520.0f
#define ENTRY_READY_TIME 2.0f
/* Godot Tween EASE_IN_OUT, TRANS_QUAD / QUART / SINE respectively. */
static float camera_ease(float t,int curve) {
    if(t<0.0f)t=0.0f;
    if(t>1.0f)t=1.0f;
    if(curve==1)return 0.5f-0.5f*cosf(3.14159265358979323846f*t);
    if(curve==3) {
        float p=t<0.5f?t:1.0f-t;
        float q=8.0f*p*p*p*p;
        return t<0.5f?q:1.0f-q;
    }
    return t<0.5f?2.0f*t*t:1.0f-2.0f*(1.0f-t)*(1.0f-t);
}
static vita2d_texture *panel,*sort,*sun_panel,*slot_bar,*card,*slot,*button;
/* v311：升级卡（需要替换种植）的卡框 —— 原作 bgh/shop_upgrade.png 那张紫框。
 * 它 50x70 与 PacketNormal 100x140 同比例，所有绘制点都按目标 w/h 缩放，
 * 卡面与费用字的内缩坐标（+2/+6、+3/+45）不用改。 */
static vita2d_texture *upgrade_card;
/* v97 灰层只把「待模仿的植物卡」去饱和：卡框换成 PacketNormal 的去饱和版，
 * 卡面走 render 的灰度图集。底板/侧栏/顶部栏/背景都还是原色。 */
static vita2d_texture *gray_card;
/* 右侧栏 PacketBankCardSort 的 6 个凹槽在屏幕上的中心 y（实测：84x443 拉伸，
 * 凹槽内纯色 (104,52,24) 的行区间中点）。以前按 125+k*69 硬排，逐格累积
 * 2px 误差，最下面一格低了 11px，模仿者卡框整块往下掉。 */
static const float SORT_SLOT_CY[6] = {130.9f,197.5f,266.8f,332.5f,396.4f,462.1f};
/* 凹槽横向中心（同样实测）：548..632 的条，凹槽本身 556.0..613.2。 */
#define SORT_SLOT_CX 584.6f
/* Top bank is split into a fixed sun panel and a horizontally stretched
 * card bar. The cards and touch rectangles use the same centered geometry. */
static float pick_slot_step(int capacity) { return capacity<=7?42.0f:39.0f; }
static float pick_bar_width(int capacity) {
    float width=(float)capacity*pick_slot_step(capacity)+12.0f;
    return width<331.0f?331.0f:width;
}
static float pick_slot_x(int capacity,int index) {
    float step=pick_slot_step(capacity);
    float content=38.0f+(float)(capacity-1)*step;
    return 78.0f+(pick_bar_width(capacity)-content)*0.5f+(float)index*step;
}
/* ---- v384（用户）：原版卡槽 ------------------------------------------------
 * 独立于普通卡槽（app.orig_picked[]），只收狭义原版植物；UI 复用普通卡槽
 * 那一套（同一条 slot_bar 底图 + 同款 38x50 卡位），区别只是格数 = 商店买
 * 了几份（0/1/2）。摆在普通卡槽正右侧，上下居中对齐、左右紧邻。 */
static float pick_orig_bar_width(int ocap) {
    if (ocap < 1) return 0.0f;
    return (float)ocap * pick_slot_step(ocap) + 12.0f;
}
static float pick_orig_bar_x(int capacity) {
    return 78.0f + pick_bar_width(capacity);
}
static float pick_orig_slot_x(int capacity, int ocap, int index) {
    float step = pick_slot_step(ocap);
    float content = 38.0f + (float)(ocap - 1) * step;
    return pick_orig_bar_x(capacity) + (pick_orig_bar_width(ocap) - content) * 0.5f
           + (float)index * step;
}
/* ---- v389（用户）：底座卡槽 ------------------------------------------------
 * 独立于普通卡槽（app.base_picked[]），只收底座类植物（花盆/莲叶/盛水陶盆
 * 家族，plant_sources.c 的 plant_is_base）；UI 复用普通卡槽那一套（同一条
 * slot_bar 底图 + 同款 38x50 卡位），格数 = 商店买了几份（0/1）。摆在原版
 * 卡槽正右侧，上下居中对齐、左右紧邻。 */
static float pick_base_bar_width(int bcap) {
    if (bcap < 1) return 0.0f;
    return (float)bcap * pick_slot_step(bcap) + 12.0f;
}
static float pick_base_bar_x(int capacity, int ocap) {
    return pick_orig_bar_x(capacity) + pick_orig_bar_width(ocap);
}
static float pick_base_slot_x(int capacity, int ocap, int bcap, int index) {
    float step = pick_slot_step(bcap);
    float content = 38.0f + (float)(bcap - 1) * step;
    return pick_base_bar_x(capacity, ocap) + (pick_base_bar_width(bcap) - content) * 0.5f
           + (float)index * step;
}
static const char *bank_name(void) {
    const char *n=app_level()->packetBankType;
    /* v189：生存 60 关的重建表把卡组 method 塞进了 packetBankType
     * 字段（"Choose"），pck 的真实卡池名是 GeneralPlant 等。若拿
     * "Choose" 去 strcmp 分类表，选卡网格会被全部过滤成空白，玩家
     * 一张卡都选不了、也无法确认进入战斗。这里兜底到通用卡池。 */
    if(!n || !*n || !strcmp(n,"Choose")) return "GeneralPlant";
    return n;
}
static int available_in_bank(int type) {
    if(type<1 || type>TD_PLANT_COUNT) return 0;
    const char *name=TD_PLANTS[type-1].saveName, *bank=bank_name();
    if(!app_plant_unlocked(name)) return 0;
    for(int i=0;i<PACKET_ALL_COUNT;++i) {
        const PacketCategoryEntry *e=packet_entry_at(i);
        if(!strcmp(e->bank,bank)&&!strcmp(e->name,name)) return 1;
    }
    return 0;
}
/* v171：选卡网格按「首次可获取的关卡顺序」排列。
 * 关卡顺序取 TD_LEVEL_TABLE（app_level_at 的顺序，就是主线推进顺序），
 * 而不是 td_plant_unlocks.h 里的字符串序（那里 Level10_* 会排到 Level1_* 前面）。
 * v217：rank 计算统一到 app_plant_unlock_rank()（图鉴用的是同一套口径），
 * 并且紫卡（戴夫商店 9 张升级植物）显式取最大 rank 垫底 —— 它们是商店
 * 专属，不属于关卡获得顺序，不能混在普通卡里。同 rank 保持原卡池顺序
 * （稳定插入排序）。 */
static int pick_unlock_rank_cache[TD_PLANT_COUNT];
static int pick_unlock_seq_cache[TD_PLANT_COUNT];
static int pick_unlock_rank_ready;
static void ensure_pick_unlock_rank(void) {
    if (pick_unlock_rank_ready) return;
    pick_unlock_rank_ready = 1;
    for (int i=0;i<TD_PLANT_COUNT;++i) {
        const char *name=TD_PLANTS[i].saveName;
        pick_unlock_rank_cache[i]=app_plant_unlock_rank(name);
        pick_unlock_seq_cache[i]=0;
        /* v318（维护者 2026-12-04）：杂交页里「没有关卡来源」的那批（戴夫
         * Packet 货架买断、或解锁表里根本没登记）原本一律垫底、彼此再按
         * 卡池顺序排 —— 看着就是一堆乱序。这里给货架植物补一个「页序」当
         * 次级 key：玩家是照商店页码一页页买的，页序即获得先后；
         * 连货架都没有的保持卡池顺序（100000+i，稳定不跳动）。
         * 同一关发多株的情况主 rank 相同，seq 都是 0，仍按卡池顺序稳定排列。 */
        if (pick_unlock_rank_cache[i] >= APP_PLANT_RANK_LAST) {
            int pi=shop_packet_plant_index(name);
            pick_unlock_seq_cache[i]= pi>=0 ? pi : 100000+i;
        }
    }
}
static void sort_by_unlock_order(int *arr,int n) {
    ensure_pick_unlock_rank();
    for (int i=1;i<n;++i) {
        int key=arr[i];
        int kr=pick_unlock_rank_cache[key], ks=pick_unlock_seq_cache[key];
        int j=i-1;
        while (j>=0 && (pick_unlock_rank_cache[arr[j]]>kr ||
               (pick_unlock_rank_cache[arr[j]]==kr && pick_unlock_seq_cache[arr[j]]>ks))) {
            arr[j+1]=arr[j];
            --j;
        }
        arr[j+1]=key;
    }
}
static int tab_slot[6],tab_count;
static int category_sidebar_visible(void){
 return tab_count>0 && !(tab_count==1 && tab_slot[0]>=0);
}
static float tab_center(int raw){
 int slot=raw>=0&&raw<6?tab_slot[raw]:-1;
 return SORT_SLOT_CY[slot>=0?slot:0];
}
static void rebuild_category(void) {
 int all[4][TD_PLANT_COUNT],counts[4]={0},imit_candidates=0;
 const char *bank=bank_name();
 for(int i=0;i<PACKET_ALL_COUNT;i++){
  const PacketCategoryEntry *e=packet_entry_at(i);
  if(strcmp(e->bank,bank)||!strcmp(e->name,"PlantLmitater")||!app_plant_unlocked(e->name))continue;
  int type=-1;for(int k=0;k<TD_PLANT_COUNT;k++)if(!strcmp(TD_PLANTS[k].saveName,e->name)){type=k;break;}
  if(type<0)continue;
  if(!strcmp(e->category,"Original")&&is_narrow_original(e->name))imit_candidates=1;
  for(int tab=0;tab<4;tab++)if(category_matches(tab,e->category,e->name)){
   int dup=0;for(int j=0;j<counts[tab];j++)if(all[tab][j]==type)dup=1;
   if(!dup)all[tab][counts[tab]++]=type;
  }
 }
 tab_count=0;for(int i=0;i<6;i++)tab_slot[i]=-1;
 for(int i=0;i<4;i++)if(counts[i]){tab_slot[i]=i;++tab_count;}
 if(app_imitater_owned()&&imit_candidates){tab_slot[5]=5;++tab_count;}
 if(category<0||category>=4||!counts[category]){category=0;for(int i=0;i<4;i++)if(counts[i]){category=i;break;}}
 visible_count=counts[category];memcpy(visible,all[category],(size_t)visible_count*sizeof(visible[0]));
 sort_by_unlock_order(visible,visible_count);page=focus=0;
}
static int pages(void);

static void page_step(int direction) {
    int next_page = page + direction;
    if (next_page >= 0 && next_page < pages()) {
        page = next_page;
        focus = 0;
        return;
    }
    const int categories = (int)(sizeof(category_labels) / sizeof(category_labels[0]));
    for (int next = category + direction; next >= 0 && next < categories; next += direction) {
        if (tab_slot[next] < 0) continue;
        category = next;
        rebuild_category();
        page = direction < 0 ? pages() - 1 : 0;
        return;
    }
}

/* 灰色选择层的卡池：固定狭义原版（49 株），排除模仿者自己。
 * v98：与左侧「原版」页同一判定——模仿者复制的是真正的原版植物，
 * 那 20 株标了 Original 的杂交植物不在灰层里。 */
static void rebuild_imitater_pool(void) {
    imit_visible_count=0;
    /* v236：没在戴夫商店买下模仿者，灰层就一张卡都不给，
     * 即便有人绕过入口把 imit_picking 置 1 也选不到目标。 */
    if(!app_imitater_owned()){ imit_page=imit_focus=0; return; }
    const char *bank=bank_name();
    for(int i=0;i<PACKET_ALL_COUNT;++i) {
        const PacketCategoryEntry *e=packet_entry_at(i);
        if(strcmp(e->bank,bank)||strcmp(e->category,"Original")||!is_narrow_original(e->name)||!app_plant_unlocked(e->name)) continue;
        if(!strcmp(e->name,"PlantLmitater")) continue;
        for(int k=0;k<TD_PLANT_COUNT;k++) if(!strcmp(TD_PLANTS[k].saveName,e->name)) {
            int dup=0;for(int j=0;j<imit_visible_count;j++)if(imit_visible[j]==k)dup=1;
            if(!dup && imit_visible_count<TD_PLANT_COUNT) imit_visible[imit_visible_count++]=k;
            break;
        }
    }
    sort_by_unlock_order(imit_visible,imit_visible_count);
    imit_page=imit_focus=0;
}
static int imit_pages(void) {
    int n=(imit_visible_count+PAGE_SIZE-1)/PAGE_SIZE;
    return n?n:1;
}
static int imit_index_at(int s) {
    int i=imit_page*PAGE_SIZE+s;
    return s>=0&&s<PAGE_SIZE&&i<imit_visible_count?imit_visible[i]:-1;
}
static int pages(void) { int n=(visible_count+PAGE_SIZE-1)/PAGE_SIZE; return n?n:1; }
static int index_at(int s) { int i=page*PAGE_SIZE+s; return s>=0&&s<PAGE_SIZE&&i<visible_count?visible[i]:-1; }
static void fly_clear(void);   /* v99 飞卡动画，定义见下 */
static void filter_available(void) {
    fly_clear();
    int out=0, have_imit=0;
    const int imitater_ok=app_imitater_owned();   /* v236：没买过就不放行任何模仿卡 */
    int count=app.picked_count;
    if(count<0)count=0;
    if(count>APP_MAX_SEEDS)count=APP_MAX_SEEDS;
    for(int i=0;i<count;i++) {
        int raw=app.picked[i], type=PICK_TYPE(raw), duplicate=0;
        if(!available_in_bank(type))continue;
        if(PICK_IS_IMITATER(raw)) {
            /* v236：没从戴夫那儿买下就整张丢掉（含卡组/存档恢复进来的旧卡）。 */
            if(!imitater_ok)continue;
            /* 模仿卡最多一张；目标必须在本关卡卡池内，否则整张丢掉 */
            if(have_imit)continue;
            have_imit=1;
            app.picked[out++]=raw;
            imitater_target=type;
            continue;
        }
        for(int j=0;j<out;j++)if(app.picked[j]==type){duplicate=1;break;}
        if(!duplicate)app.picked[out++]=type;
    }
    app.picked_count=out;
    /* v384：原版卡槽同样过滤 —— 必须是狭义原版、在当前卡池且未解锁放行、
     * 未与普通卡槽重复，且不超过已购格数。 */
    {
        int ocap=app_orig_slot_capacity(), oout=0;
        for(int i=0;i<app.orig_picked_count;i++) {
            int type=app.orig_picked[i];
            if(oout>=ocap) break;
            if(type<1 || type>TD_PLANT_COUNT) continue;
            if(!is_narrow_original(TD_PLANTS[type-1].saveName)) continue;
            if(!available_in_bank(type)) continue;
            if(picked_has(type)) continue;
            int dup=0;
            for(int j=0;j<oout;j++) if(app.orig_picked[j]==type) { dup=1; break; }
            if(dup) continue;
            app.orig_picked[oout++]=type;
        }
        app.orig_picked_count=oout;
        for(int i=oout;i<APP_ORIG_SEEDS_MAX;i++) app.orig_picked[i]=0;
    }
    /* v389：底座卡槽同样过滤 —— 必须是底座类植物（花盆/莲叶/盛水陶盆家族）、
     * 在当前卡池且未解锁放行、未与其它卡槽重复，且不超过已购格数。 */
    {
        int bcap=app_base_slot_capacity(), bout=0;
        for(int i=0;i<app.base_picked_count;i++) {
            int type=app.base_picked[i];
            if(bout>=bcap) break;
            if(type<1 || type>TD_PLANT_COUNT) continue;
            if(!plant_is_base(TD_PLANTS[type-1].saveName)) continue;
            if(!available_in_bank(type)) continue;
            if(picked_has(type) || orig_has(type)) continue;
            int dup=0;
            for(int j=0;j<bout;j++) if(app.base_picked[j]==type) { dup=1; break; }
            if(dup) continue;
            app.base_picked[bout++]=type;
        }
        app.base_picked_count=bout;
        for(int i=bout;i<APP_BASE_SEEDS_MAX;i++) app.base_picked[i]=0;
    }
    if(!have_imit) imitater_target=0;
    apply_locked_cards();
}
/* v236：进选卡时把没买过却残留在 picked[] 里的模仿卡清掉。
 * 卡组存档 / 断点续玩 / 生存续战都可能把它带进来，光拦入口不够。 */
static void purge_unowned_imitater(void) {
    if(app_imitater_owned())return;
    int out=0;
    for(int i=0;i<app.picked_count;i++)
        if(!PICK_IS_IMITATER(app.picked[i]))app.picked[out++]=app.picked[i];
    app.picked_count=out;
    imitater_target=0;
    imit_picking=0;
}
static void restore_available(void) { app_restore_cards(); filter_available(); }
static void texture(vita2d_texture *t,float x,float y,float w,float h) {
    if(t) vita2d_draw_texture_scale(t,x,y,w/vita2d_texture_get_width(t),h/vita2d_texture_get_height(t));
}

/* ---- v230 开场三连字：改用从 pck 逆向出来的 BattleStart* 美术字 ----
 * 旧实现用 draw_text_center 写「准备 / 就绪 / 种植！」三行程序字。原作
 * Asset/Texture/GUI/General/BattleWord/ 下有三张 300x133 红色带黑描边的
 * 美术字「准备… / 好… / 开始！」，由 tools/build_assets.py 原尺寸导出。
 * 三张同画布、透明留白一致，整张居中叠在草坪上即可，不必逐张补偿对齐。
 *
 * 路径必须走 animation_data_path()：effects/ 组由 package_data.py 装到
 * ux0:data/PVZH/，CMakeLists 并没有把 battle_word/ 打进主 VPK，写死
 * "app0:assets/game/..." 会永远加载失败、静默退回旧程序字。横幅能显示正是
 * 因为 png_sprite_page() 内部走了这个双路径查找（v201 纸条同款）。
 * 用同步 load 而非页缓存：phase 4 只有 2s 窗口，异步解码首帧可能空白；
 * 三张合计不到 0.5MB，与本场景 UI 贴图一样常驻，也不会被 LRU 驱逐。 */
static vita2d_texture *start_word[3];
static const char *const START_WORD_PATH[3] = {
    "assets/game/effects/battle_word/BattleStartReady.png",
    "assets/game/effects/battle_word/BattleStartSet.png",
    "assets/game/effects/battle_word/BattleStartPlant.png",
};
static void load_start_words(void) {
    char path[256];
    for(int i=0;i<3;++i) {
        if(start_word[i]) continue;
        if(animation_data_path(path,sizeof(path),START_WORD_PATH[i]))
            start_word[i]=asset_load_png(path);
    }
}
static void draw_start_word(int idx,float scale) {
    if(idx<0||idx>2||!start_word[idx]) return;
    /* 1.0 = 贴图原尺寸 300x133（可见字形约 77~97px 高）。缩放沿用旧的
     * 0.75→1.0 / 1.25 动画倍率，只是把被乘的对象从字号换成整张画布。 */
    float w=(float)vita2d_texture_get_width(start_word[idx])*scale;
    float h=(float)vita2d_texture_get_height(start_word[idx])*scale;
    vita2d_draw_texture_scale(start_word[idx],480.0f-w*0.5f,240.0f-h*0.5f,scale,scale);
}

/* ---- v99 飞卡动画 ----
 * 原作点卡不是「瞬间出现在顶部候选栏」：卡从网格格位滑上去，取消时滑回原格位。
 * 还有一个边界（用户点名的 trick）：在原版分类选了卡、切到杂交再取消，原格位已经
 * 不在屏幕上，这时卡不凭空消失，而是飞回右侧栏对应的分类格，然后迅速缩小渐隐。
 * 坐标全部按卡框走，卡面/费用字按「网格卡 / 槽位卡」两套内缩插值，所以卡在飞行途中
 * 尺寸连续，落位后和静态绘制逐像素对齐。 */
#define FLY_MAX 6
#define FLY_UP_TIME 0.22f      /* 网格 -> 候选栏 */
#define FLY_BACK_TIME 0.20f    /* 候选栏 -> 网格（或侧栏） */
#define FLY_SHRINK_TIME 0.16f  /* 侧栏兜底：到位后缩小渐隐 */
typedef struct {
    int active, raw, gray, to_bar, shrink, phase;  /* phase 0=移动 1=缩小渐隐 */
    float t, dur;
    float x0,y0,w0,h0, x1,y1,w1,h1;   /* 卡框 起/终 */
    float ins0, ins1;                 /* 1=网格卡(41x57) 0=槽位卡(38x50) */
} PickFly;
static PickFly fly[FLY_MAX];
static float fly_ease(float t) {
    if(t<0.0f)t=0.0f;
    if(t>1.0f)t=1.0f;
    { float u=1.0f-t; return 1.0f-u*u*u; }
}
static void fly_clear(void) { for(int i=0;i<FLY_MAX;i++) fly[i].active=0; }
static PickFly *fly_alloc(void) {
    for(int i=0;i<FLY_MAX;i++) if(!fly[i].active) return &fly[i];
    /* 槽位满了顶掉进度最靠后的那条：宁可少一段动画，也不要新卡不显示 */
    PickFly *old=&fly[0];
    for(int i=1;i<FLY_MAX;i++) if(fly[i].t>old->t) old=&fly[i];
    return old;
}
static void fly_add(int raw,int to_bar,int shrink,
                    float x,float y,float w,float h,float ins,
                    float tx,float ty,float tw,float th,float tins,float dur) {
    /* 同一张卡只保留一条轨迹：连点（选中后立刻取消）时不会出现两个卡影 */
    for(int i=0;i<FLY_MAX;i++) if(fly[i].active && fly[i].raw==raw) fly[i].active=0;
    PickFly *f=fly_alloc();
    f->active=1; f->raw=raw; f->gray=PICK_IS_IMITATER(raw);
    f->to_bar=to_bar; f->shrink=shrink; f->phase=0; f->t=0.0f; f->dur=dur;
    f->x0=x; f->y0=y; f->w0=w; f->h0=h; f->ins0=ins;
    f->x1=tx; f->y1=ty; f->w1=tw; f->h1=th; f->ins1=tins;
}
/* 正在飞向候选栏的卡：槽位先留空，否则会「原地一张 + 飞的一张」重影。 */
static int fly_covers(int raw) {
    for(int i=0;i<FLY_MAX;i++)
        if(fly[i].active && fly[i].to_bar && fly[i].phase==0 && fly[i].raw==raw) return 1;
    return 0;
}
/* 当前页里这张卡占的格位；不在本页返回 0（调用方转侧栏兜底）。 */
static int grid_slot_of(int type,float *x,float *y) {
    for(int i=0;i<PAGE_SIZE;i++)
        if(index_at(i)==type-1) { *x=X0+(float)(i%PICK_COLS)*DX; *y=Y0+(float)(i/PICK_COLS)*DY; return 1; }
    return 0;
}
/* 这张卡属于哪个侧栏分类格（0..3），灰卡固定算第 5 格（模仿者入口）。 */
static int packet_tab_of(int type) {
    if(type<1 || type>TD_PLANT_COUNT) return 0;
    const char *name=TD_PLANTS[type-1].saveName, *bank=bank_name();
    for(int i=0;i<PACKET_ALL_COUNT;++i) {
        const PacketCategoryEntry *e=packet_entry_at(i);
        if(strcmp(e->name,name)||strcmp(e->bank,bank)) continue;
        for(int k=0;k<4;k++) if(category_matches(k,e->category,e->name)) return k;
    }
    return 0;
}
static void fly_to_bar_x(int raw,float gx,float gy,float sx) {
    fly_add(raw,1,0, gx,gy,CW,CH,1.0f, sx,14.0f,38.0f,50.0f,0.0f, FLY_UP_TIME);
}
static void fly_from_grid_to(int raw,float sx) {
    float gx,gy;
    if(!grid_slot_of(PICK_TYPE(raw),&gx,&gy)) return;
    fly_to_bar_x(raw,gx,gy,sx);
}
/* 灰层选完目标：从灰卡自己的格位飞上去，途中保持灰阶。 */
static void fly_from_imit_grid(int raw,int slot) {
    float sx=pick_slot_x(app_seed_capacity(),slot);
    for(int i=0;i<PAGE_SIZE;i++)
        if(imit_index_at(i)==PICK_TYPE(raw)-1) {
            fly_to_bar_x(raw,X0+(float)(i%PICK_COLS)*DX,Y0+(float)(i/PICK_COLS)*DY,sx);
            return;
        }
}
static void fly_back(int raw,int slot,int orig) {
    int type=PICK_TYPE(raw), gray=PICK_IS_IMITATER(raw);
    /* v389：orig 传 2 表示底座卡槽（1 = 原版卡槽，0 = 普通卡槽）。 */
    float sx=orig==2?pick_base_slot_x(app_seed_capacity(),app_orig_slot_capacity(),app_base_slot_capacity(),slot)
             :orig?pick_orig_slot_x(app_seed_capacity(),app_orig_slot_capacity(),slot)
                 :pick_slot_x(app_seed_capacity(),slot), gx,gy;
    if(!gray && grid_slot_of(type,&gx,&gy)) {          /* 原格位还看得见：滑回去 */
        fly_add(raw,0,0, sx,14.0f,38.0f,50.0f,0.0f, gx,gy,CW,CH,1.0f, FLY_BACK_TIME);
        return;
    }
    /* 原格位不在当前页/分类：飞回侧栏分类格，再原地缩小渐隐 */
    { int tab=gray?5:packet_tab_of(type);
      float cy=tab_center(tab);
      fly_add(raw,0,1, sx,14.0f,38.0f,50.0f,0.0f,
              SORT_SLOT_CX-19.0f,cy-25.0f,38.0f,50.0f,0.0f, FLY_BACK_TIME); }
}
static void fly_update(float dt) {
    if(dt<=0.0f) return;
    for(int i=0;i<FLY_MAX;i++) {
        PickFly *f=&fly[i];
        if(!f->active) continue;
        f->t += f->dur>0.0f? dt/f->dur : 1.0f;
        if(f->t<1.0f) continue;
        if(f->phase==0 && f->shrink) { f->phase=1; f->t=0.0f; f->dur=FLY_SHRINK_TIME; continue; }
        f->active=0;
    }
}
static void fly_draw(void) {
    for(int i=0;i<FLY_MAX;i++) {
        PickFly *f=&fly[i];
        if(!f->active) continue;
        float e=fly_ease(f->t), x,y,w,h,ins,alpha=1.0f;
        if(f->phase==0) {
            x=f->x0+(f->x1-f->x0)*e; y=f->y0+(f->y1-f->y0)*e;
            w=f->w0+(f->w1-f->w0)*e; h=f->h0+(f->h1-f->h0)*e;
            ins=f->ins0+(f->ins1-f->ins0)*e;
        } else {
            float k=1.0f-f->t;      /* 1 -> 0 */
            if(k<0.0f)k=0.0f;
            { float cx=f->x1+f->w1*0.5f, cy=f->y1+f->h1*0.5f;
              w=f->w1*k; h=f->h1*k; x=cx-w*0.5f; y=cy-h*0.5f; }
            ins=f->ins1; alpha=k;
        }
        if(w<0.5f || h<0.5f) continue;
        { int a=(int)(255.0f*alpha); if(a<=3) continue;
          int type=PICK_TYPE(f->raw);
          if(type<1 || type>TD_PLANT_COUNT) continue;
          { const TowerDefensePlantRow *p=&TD_PLANTS[type-1];
            unsigned int tint=RGBA8(255,255,255,a);
            /* v311：替换种植类飞进/飞出候选栏时也用紫框，否则落位那一刻
             * 会突然「换脸」成普通卡框。灰卡（模仿者）优先级最高。 */
            vita2d_texture *frame_tex=f->gray?(gray_card?gray_card:card):
                    (is_upgrade_card(type)&&upgrade_card?upgrade_card:card);
            if(frame_tex) {
                float tw=(float)vita2d_texture_get_width(frame_tex);
                float th=(float)vita2d_texture_get_height(frame_tex);
                vita2d_draw_texture_tint_part_scale(frame_tex,x,y,0.0f,0.0f,tw,th,
                        w/tw,h/th,tint);
            }
            /* 卡面：网格 37@(+2,+6)，槽位 35@(+1.5,+5)，按 ins 连续插值 */
            { float art=35.0f+2.0f*ins;
              draw_original_plant_card_rect_ex(p->saveName,x+1.5f+0.5f*ins,y+5.0f+1.0f*ins,
                      art,art,f->gray,tint); }
            { char cost[16]; snprintf(cost,sizeof(cost),"%d",p->cost);
              draw_text(x+3.0f,y+40.0f+5.0f*ins,1.2f,RGBA8(30,25,15,a),cost); } } }
    }
}
static int picked_has(int type) {
    for (int i=0;i<app.picked_count;++i)
        if (!PICK_IS_IMITATER(app.picked[i]) && app.picked[i]==type) return 1;
    return 0;
}
static int orig_has(int type) {
    for (int i=0;i<app.orig_picked_count;++i)
        if (app.orig_picked[i]==type) return 1;
    return 0;
}
static int base_has(int type) {
    for (int i=0;i<app.base_picked_count;++i)
        if (app.base_picked[i]==type) return 1;
    return 0;
}
static void toggle(int index) {
    if(index<0) return;
    int type=index+1;
    if(is_locked(type)) return;
    /* 只和非模仿卡比较：模仿卡占同一个槽位但语义不同 */
    for(int j=0;j<app.picked_count;j++)
        if(!PICK_IS_IMITATER(app.picked[j]) && app.picked[j]==type) {
            fly_back(app.picked[j],j,0);   /* v99 取消：先起动画再挪数组，否则槽位已经变了 */
            for(int k=j;k+1<app.picked_count;k++) app.picked[k]=app.picked[k+1];
            app.picked_count--; return;
        }
    for(int j=0;j<app.orig_picked_count;j++)
        if(app.orig_picked[j]==type) {
            fly_back(app.orig_picked[j],j,1);
            for(int k=j;k+1<app.orig_picked_count;k++) app.orig_picked[k]=app.orig_picked[k+1];
            app.orig_picked_count--; return;
        }
    for(int j=0;j<app.base_picked_count;j++)
        if(app.base_picked[j]==type) {
            fly_back(app.base_picked[j],j,2);
            for(int k=j;k+1<app.base_picked_count;k++) app.base_picked[k]=app.base_picked[k+1];
            app.base_picked_count--; return;
        }
    int ocap=app_orig_slot_capacity();
    const char *name=TD_PLANTS[type-1].saveName;
    /* v384：狭义原版植物优先进原版卡槽（有空格时），满了再排普通卡槽。 */
    if(is_narrow_original(name) && app.orig_picked_count<ocap) {
        int slot=app.orig_picked_count;
        app.orig_picked[app.orig_picked_count++]=type;
        fly_from_grid_to(type,pick_orig_slot_x(app_seed_capacity(),ocap,slot));
        return;
    }
    /* v389：底座类植物（花盆/莲叶/盛水陶盆家族）优先进底座卡槽（有空格时），
     * 满了再排普通卡槽。 */
    int bcap=app_base_slot_capacity();
    if(plant_is_base(name) && app.base_picked_count<bcap) {
        int slot=app.base_picked_count;
        app.base_picked[app.base_picked_count++]=type;
        fly_from_grid_to(type,pick_base_slot_x(app_seed_capacity(),ocap,bcap,slot));
        return;
    }
    if(app.picked_count<app_seed_capacity()) {
        int slot=app.picked_count;
        app.picked[app.picked_count++]=type;
        fly_from_grid_to(type,pick_slot_x(app_seed_capacity(),slot));  /* 选中：从网格格位滑上候选栏 */
    }
}
static int selected(int type) {
    return picked_has(type) || orig_has(type) || base_has(type);
}
/* 模仿卡在 picked[] 里最多一张。设新目标时原地替换，不额外占槽位。 */
static int imitater_slot(void) {
    for(int i=0;i<app.picked_count;i++) if(PICK_IS_IMITATER(app.picked[i])) return i;
    return -1;
}
static void set_imitater_target(int type) {
    if(!app_imitater_owned()) return;   /* v236：没买下就不允许生成模仿卡 */
    if(type<1 || type>TD_PLANT_COUNT) return;
    int slot=imitater_slot();
    if(slot>=0) app.picked[slot]=PICK_MAKE_IMITATER(type);
    else if(app.picked_count<app_seed_capacity()) {
        slot=app.picked_count;
        app.picked[app.picked_count++]=PICK_MAKE_IMITATER(type);
    }
    else { imitater_notice=3.0f; imitater_notice_text="卡槽已满"; return; }
    imitater_target=type;
    fly_from_imit_grid(PICK_MAKE_IMITATER(type),slot);   /* v99 灰卡也飞上去 */
}
/* 选卡使用原始图鉴卡；缺少原图时保留现有贴图兜底。 */
static void draw_card_art(const TowerDefensePlantRow *p,float x,float y,float size) {
    if(draw_original_plant_card(p->saveName,x,y,size))return;
    draw_plant_at(p->ax,p->ay,p->aw,p->ah,x+size*0.5f,y+size,size);
}
/* v97 去饱和卡面：坐标与彩色版逐像素一致，只换图集。灰度图集缺失时
 * 退回彩色 —— 宁可灰层里漏一张彩卡，也不要留个空框。 */
static void draw_card_art_gray(const TowerDefensePlantRow *p,float x,float y,float size) {
    if(draw_original_plant_card_gray(p->saveName,x,y,size))return;
    draw_plant_at(p->ax,p->ay,p->aw,p->ah,x+size*0.5f,y+size,size);
}
/* Choose mode with no more eligible cards than slots: retain mandatory cards
 * and fill with each distinct allowed/unlocked plant before skipping selection. */
static void setup_auto_choose(void) {
    const LevelSeedBankMeta *m=level_seedbank();
    if(!m || strcmp(m->method,"Choose") || missing_locked) return;
    /* 原作以卡池内全部已解锁卡计算跳过条件。不能因为移植表缺卡
     * 就把卡池看小，否则会悄悄跳过原本需要玩家选择的关卡。 */
    const char *bank=bank_name();
    for(int i=0;i<PACKET_ALL_COUNT;++i) {
        const PacketCategoryEntry *e=packet_entry_at(i);
        if(strcmp(e->bank,bank) || !app_plant_unlocked(e->name)) continue;
        int found=0;
        for(int k=0;k<TD_PLANT_COUNT;++k)
            if(!strcmp(TD_PLANTS[k].saveName,e->name)){found=1;break;}
        if(!found)return;
    }
    int cards[APP_MAX_SEEDS], count=0;
    for(int type=1;type<=TD_PLANT_COUNT;++type) {
        if(!available_in_bank(type) && !is_locked(type)) continue;
        if(count>=app_seed_capacity()) return;
        cards[count++]=type;
    }
    if(!count) return;
    app.picked_count=0; app.orig_picked_count=0; app.base_picked_count=0;
    apply_locked_cards();
    for(int i=0;i<count && app.picked_count<app_seed_capacity();++i)
        if(!is_locked(cards[i])) app.picked[app.picked_count++]=cards[i];
    preset_ready=1;
}
/* UI textures only. This never changes the selected deck, the picker phase,
 * or the battle world. A soft SHOP->PICK return calls this without pick_enter. */
void pick_resources_ensure(void) {
    if(!loaded) {
        loaded=1;
        panel=asset_load_png("app0:assets/game/pick/PacketBankPanel.png");
        sort=asset_load_png("app0:assets/game/pick/PacketBankCardSort.png");
        sun_panel=asset_load_png("app0:assets/game/pick/PickerSunPanel.png");
        slot_bar=asset_load_png("app0:assets/game/pick/PickerSlotBar.png");
        card=asset_load_png("app0:assets/game/pick/PacketNormal.png");
        /* v311：升级卡紫框。bgh/*.png 由 native/CMakeLists.txt 的 BGH_UI_ARGS
         * 整目录打进主 VPK，不需要另外加 FILE 清单。缺图时下面一律回退 card。 */
        upgrade_card=asset_load_png("app0:assets/game/bgh/shop_upgrade.png");
        slot=asset_load_png("app0:assets/game/pick/PacketSilhouette.png");
        button=asset_load_png("app0:assets/game/pick/PacketBankButton.png");
        gray_card=asset_load_png("app0:assets/game/pick/PacketNormal.png");
        /* v135：独立纹理 + 运行时降饱和，不再读 pick_gray/ 预烘焙图。 */
        if(gray_card) (void)sprite_desaturate_texture(gray_card,SPRITE_DESATURATE_FULL);
    }
    /* v230：放在 loaded 之外，首次缺图后下次进选卡还能补上。 */
    load_start_words();
}
void pick_texture_stats(AssetMenuTextureStats *out) {
 if(!out)return;
 memset(out,0,sizeof(*out));
 const vita2d_texture *owned[]={
  panel,sort,sun_panel,slot_bar,card,slot,button,upgrade_card,gray_card,
  start_word[0],start_word[1],start_word[2]
 };
 for(unsigned i=0;i<sizeof(owned)/sizeof(owned[0]);i++)
  asset_texture_stats_add(out,owned[i]);
}
void pick_leave(void) {
 if(!loaded&&!start_word[0]&&!start_word[1]&&!start_word[2])return;
 vita2d_wait_rendering_done();
 vita2d_texture **owned[]={
  &panel,&sort,&sun_panel,&slot_bar,&card,&slot,&button,&upgrade_card,&gray_card,
  &start_word[0],&start_word[1],&start_word[2]
 };
 for(unsigned i=0;i<sizeof(owned)/sizeof(owned[0]);i++)if(*owned[i]) {
  vita2d_free_texture(*owned[i]);*owned[i]=NULL;
 }
 loaded=0;
}
#define PICK_CARD_HOLD_SEC 0.45f
static struct {
    int active, pinned, index, slot, tray, tray_orig, x, y, canceled, zombie;
    float age;
} card_hold;

static int pick_hold_zombie_at(void) {
    int type = battle_entry_preview_hit(inp.tap_x, inp.tap_y);
    if (type < 0) return 0;
    card_hold.active = 1;
    card_hold.zombie = 1;
    card_hold.index = type;
    card_hold.x = inp.tap_x;
    card_hold.y = inp.tap_y;
    return 1;
}

/* Card taps commit on release so a hold can inspect the card without changing it. */
static int pick_card_touch(float dt) {
    if (inp.tap) {
        memset(&card_hold, 0, sizeof(card_hold));
        for (int i = 0; !imit_picking && i < app.picked_count; ++i) {
            int raw = app.picked[i];
            if (ui_hit_rect(inp.tap_x, inp.tap_y, pick_slot_x(app_seed_capacity(), i), 14, 38, 50)) {
                card_hold.active = card_hold.tray = 1;
                card_hold.tray_orig = 0;
                card_hold.zombie = PICK_IS_ZOMBIE(raw);
                card_hold.index = card_hold.zombie ? PICK_ZOMBIE_TYPE(raw) : PICK_TYPE(raw) - 1;
                card_hold.slot = i;
                break;
            }
        }
        for (int i = 0; !imit_picking && !card_hold.active && i < app.orig_picked_count; ++i) {
            int raw = app.orig_picked[i];
            if (ui_hit_rect(inp.tap_x, inp.tap_y,
                    pick_orig_slot_x(app_seed_capacity(), app_orig_slot_capacity(), i), 14, 38, 50)) {
                card_hold.active = card_hold.tray = 1;
                card_hold.tray_orig = 1;
                card_hold.zombie = 0;
                card_hold.index = PICK_TYPE(raw) - 1;
                card_hold.slot = i;
                break;
            }
        }
        /* v389：底座卡槽同款触摸。tray_orig 记 2 表示这条槽。 */
        for (int i = 0; !imit_picking && !card_hold.active && i < app.base_picked_count; ++i) {
            int raw = app.base_picked[i];
            if (ui_hit_rect(inp.tap_x, inp.tap_y,
                    pick_base_slot_x(app_seed_capacity(), app_orig_slot_capacity(), app_base_slot_capacity(), i), 14, 38, 50)) {
                card_hold.active = card_hold.tray = 1;
                card_hold.tray_orig = 2;
                card_hold.zombie = 0;
                card_hold.index = PICK_TYPE(raw) - 1;
                card_hold.slot = i;
                break;
            }
        }
        for (int i = 0; !card_hold.active && i < PAGE_SIZE; ++i) {
            int index = imit_picking ? imit_index_at(i) : index_at(i);
            if (index >= 0 && ui_hit_rect(inp.tap_x, inp.tap_y,
                    X0 + (i % PICK_COLS) * DX, Y0 + (i / PICK_COLS) * DY, CW, CH)) {
                card_hold.active = 1;
                card_hold.index = index;
                card_hold.slot = i;
            }
        }
        if (!card_hold.active) pick_hold_zombie_at();
        card_hold.x = inp.tap_x;
        card_hold.y = inp.tap_y;
    }
    if (!card_hold.active) return 0;
    int x = inp.touch_down ? inp.touch_x : inp.rel_x;
    int y = inp.touch_down ? inp.touch_y : inp.rel_y;
    int dx = x - card_hold.x, dy = y - card_hold.y;
    if (dx * dx + dy * dy > 12 * 12) card_hold.canceled = 1;
    if (inp.touch_down) {
        if (!inp.tap) card_hold.age += dt;
        return 1;
    }
    if (inp.tap_released && !card_hold.canceled && card_hold.age >= PICK_CARD_HOLD_SEC)
        card_hold.pinned = 1;
    if (inp.tap_released && !card_hold.canceled && card_hold.age < PICK_CARD_HOLD_SEC) {
        if (card_hold.tray) {
            int slot = card_hold.slot;
            if (card_hold.tray_orig == 1) {
                for (int i = slot + 1; i < app.orig_picked_count; ++i) app.orig_picked[i - 1] = app.orig_picked[i];
                --app.orig_picked_count;
                app.orig_picked[app.orig_picked_count] = 0;
            } else if (card_hold.tray_orig == 2) {
                /* v389：底座卡槽的卡短按移除。 */
                for (int i = slot + 1; i < app.base_picked_count; ++i) app.base_picked[i - 1] = app.base_picked[i];
                --app.base_picked_count;
                app.base_picked[app.base_picked_count] = 0;
            } else {
                for (int i = slot + 1; i < app.picked_count; ++i) app.picked[i - 1] = app.picked[i];
                --app.picked_count;
            }
        } else if (card_hold.zombie) {
            /* A short tap on a preview zombie has no selection side effect. */
        } else if (imit_picking) {
            set_imitater_target(card_hold.index + 1);
            imit_picking = 0;
        } else {
            focus = card_hold.slot;
            toggle(card_hold.index);
        }
    }
    card_hold.active = 0;
    return 1;
}

static void draw_card_hold_info(void) {
    if ((!card_hold.active && !card_hold.pinned) || card_hold.canceled ||
        card_hold.age < PICK_CARD_HOLD_SEC ||
        card_hold.index < 0) return;
    if (card_hold.zombie) {
        if (card_hold.index >= TD_ZOMBIE_DEF_COUNT) return;
        const char *name = TD_ZOMBIE_DEFS[card_hold.index].name;
        const char *title = name, *desc = "暂无描述";
        for (unsigned i = 0; i < sizeof(ALMANAC_ZOMBIES)/sizeof(ALMANAC_ZOMBIES[0]); ++i) {
            if (strcmp(name, ALMANAC_ZOMBIES[i].name)) continue;
            title = ALMANAC_ZOMBIES[i].title;
            desc = ALMANAC_ZOMBIES[i].description;
            break;
        }
        ui_info_box(card_hold.x - 24, card_hold.y - 42, 48, 50, 946.0f, title, desc);
        return;
    }
    if (card_hold.index >= TD_PLANT_COUNT) return;
    const TowerDefensePlantRow *p = &TD_PLANTS[card_hold.index];
    const char *desc = plant_intro_desc(p->saveName);
    if (!desc || !*desc) desc = "暂无描述";
    const int slot = card_hold.slot;
    const float card_x = card_hold.tray
        ? (card_hold.tray_orig
            ? pick_orig_slot_x(app_seed_capacity(), app_orig_slot_capacity(), slot)
            : pick_slot_x(app_seed_capacity(), slot))
        : X0 + (slot % PICK_COLS) * DX;
    const float card_y = card_hold.tray ? 14.0f : Y0 + (slot / PICK_COLS) * DY;
    const float card_w = card_hold.tray ? 38.0f : CW;
    const float card_h = card_hold.tray ? 50.0f : CH;
    const unsigned int highlight = RGBA8(255, 225, 80, 255);
    vita2d_draw_rectangle(card_x, card_y, card_w, 2, highlight);
    vita2d_draw_rectangle(card_x, card_y + card_h - 2, card_w, 2, highlight);
    ui_info_box(card_x, card_y, card_w, card_h, 540.0f, p->cnName, desc);
}

static void lawn_menu_button_origin(int conveyor, float *x, float *y) {
    *x = PICK_MENU_BTN_X - (conveyor ? 643.0f : 0.0f);
    *y = PICK_MENU_BTN_Y - (conveyor ? 20.0f : 0.0f);
}

void lawn_menu_button_draw(int conveyor) {
    float x, y;
    lawn_menu_button_origin(conveyor, &x, &y);
    pvz_nav_button(x,y,PICK_NAV_W,PICK_NAV_H,"主菜单",0);
}

int lawn_menu_button_hit(int x,int y,int conveyor) {
    float left, top;
    lawn_menu_button_origin(conveyor, &left, &top);
    return ui_hit_rect(x,y,left,top,PICK_NAV_W,PICK_NAV_H);
}

void pick_enter(void) {
    battle_request_entry_pages(app_level());
    memset(&card_hold, 0, sizeof(card_hold));
    /* v189 生存续战：沿用上一轮卡组作为默认值，让玩家改卡而不是重选。 */
    int keep=resume_keep_cards;
    resume_keep_cards=0;
    dave6_intro_kind=0;
    if(!keep && app_level()->name) {
        if(!strcmp(app_level()->name,"Dave3_01") && !app_shop_unlocked() &&
           (app_level_completed("Level2_15") || app.max_unlocked >= app.level_index)) dave6_intro_kind=3;
        else if(!strcmp(app_level()->name,"Dave3_01") && !app_level_completed("SeenDaveCactusGift")) dave6_intro_kind=6;
        else if(!strcmp(app_level()->name,"Dave3_09") && !app_level_completed("Dave3_09") && !app_level_completed("SeenDaveOriginalSeeds"))dave6_intro_kind=5;
        else if(!strcmp(app_level()->name,"Dave6_01") && !app_level_completed("SeenDaveMidnight")) dave6_intro_kind=4;
        else if(!strcmp(app_level()->name,"Dave6_21") &&
                !app_level_completed("SeenDaveFrostIntro")) dave6_intro_kind=1;
        else if(!strcmp(app_level()->name,"Dave6_01") &&
                !app_level_completed("GiftDave6") && app_mark_level_completed("GiftDave6"))
            app_save_progress();
        else if(!strcmp(app_level()->name,"Dave6_11") && !app_level_completed("SeenDaveSnow")) dave6_intro_kind=2;
    }
    dave6_intro_line=dave6_intro_kind?0:-1;
    dave6_intro_age=0.0f;
    if(dave6_intro_line>=0) {
        dave_sprite_prepare();
        if(dave6_intro_kind==1)plant_sprite_prefetch("PlantJalaSunShroom",0);
        if(dave6_intro_kind==3 || dave6_intro_kind==6)plant_sprite_prefetch_idle_loop("PlantCactus");
        audio_sfx_play("CrazyDaveShort1");
    }
    s_selected_card_prewarm_cursor=0;
    focus=page=view=phase=category=card_group=0; phase_time=view_time=preview_time=imitater_notice=0; entry_return_from=entry_right_offset();
    if(!keep) { app.picked_count=0; app.orig_picked_count=0; app.base_picked_count=0; }
    imit_picking=0; imitater_target=0; imit_page=imit_focus=0;
    fly_clear();
    rebuild_category();
    rebuild_imitater_pool();
    setup_locked_cards();
    apply_locked_cards();
    setup_preset();
    purge_unowned_imitater();   /* v236：没买过的模仿卡不能从存档/续战混进来 */
    const LevelSeedBankMeta *mode=level_seedbank();
    /* Do not silently run conveyor/rain or missing metadata as Choose. */
    int rain_ready=mode && !strcmp(mode->method,"Rain") &&
        rain_level_supported(rain_level_config(mode->level));
    int conveyor_ready=mode && !strcmp(mode->method,"Conveyor") &&
        conveyor_level_supported(conveyor_level_config(mode->level));
    unsupported_mode = !mode || (strcmp(mode->method,"Choose") && strcmp(mode->method,"Preset") && !rain_ready && !conveyor_ready);
    if(rain_ready || conveyor_ready) { app.picked_count=0; app.orig_picked_count=0; app.base_picked_count=0; preset_ready=1; }
    if(!preset_ready && !unsupported_mode && !keep) setup_auto_choose();
    if(keep) {
        /* 续战必须停在可编辑的选择态：不自动铺卡、不因卡池少而
         * preset_ready=1 直接跳过选卡、不判「不支持」。preserved
         * app.picked 已在 apply_locked_cards() 里原样保留。 */
        preset_ready=0;
        unsupported_mode=0;
        unsupported_preset=0;
    }
    last_unlock_cheat=cheat_all_plants();
    last_capacity=app_seed_capacity();
    pick_resources_ensure();
}
/* v189：生存模式一轮攻势结束后重新选卡。与普通的 pick_enter() 相同，
 * 但保留上一轮卡组、强制停在选择态（见 pick_enter 里的 keep 分支）。 */
void pick_enter_resume(void) {
    resume_keep_cards=1;
    pick_enter();
}
void pick_update(float dt) {
    if (card_hold.pinned && (inp.tap || inp.pressed)) card_hold.pinned = 0;
    if (dave6_intro_line >= 0) {
        if(dt>0.0f)dave6_intro_age+=dt;
        if(dave6_intro_age>=0.35f && ((inp.pressed&(SCE_CTRL_CROSS|SCE_CTRL_CIRCLE|SCE_CTRL_START)) || inp.tap)) {
            ++dave6_intro_line; dave6_intro_age=0.0f;
            int count=dave6_intro_kind==6 ? 1 :
                      dave6_intro_kind==5 ? (int)(sizeof(dave_original_seed_lines)/sizeof(dave_original_seed_lines[0])) :
                      dave6_intro_kind==4 ? (int)(sizeof(dave6_midnight_lines)/sizeof(dave6_midnight_lines[0])) :
                      dave6_intro_kind==1 ? (int)(sizeof(dave6_intro_lines)/sizeof(dave6_intro_lines[0])) :
                      dave6_intro_kind==3 ? (int)(sizeof(dave_shop_key_lines)/sizeof(dave_shop_key_lines[0])) :
                                            (int)(sizeof(dave6_snow_lines)/sizeof(dave6_snow_lines[0]));
            if(dave6_intro_line >= count) {
                const char *seen=dave6_intro_kind==6 ? "SeenDaveCactusGift" :
                                 dave6_intro_kind==5 ? "SeenDaveOriginalSeeds" :
                                 dave6_intro_kind==4 ? "SeenDaveMidnight" :
                                 dave6_intro_kind==1 ? "SeenDaveFrostIntro" :
                                 dave6_intro_kind==3 ? "SeenDaveShop" : "SeenDaveSnow";
                int changed=app_mark_level_completed(seen);
                if(dave6_intro_kind==3)changed|=app_mark_level_completed("SeenDaveCactusGift");
                if(changed)app_save_progress();
                pick_enter();
            } else audio_sfx_play((dave6_intro_kind==1 && dave6_intro_line==5) ||
                                 (dave6_intro_kind==3 && dave6_intro_line==count-1) ? "CrazyDaveCrazy" : "CrazyDaveShort1");
        }
        return;
    }
    /* v276：三颗导航按钮的热区与绘制共用 PICK_* 宏。 */
    if(inp.tap && lawn_menu_button_hit(inp.tap_x,inp.tap_y,0)) {
        audio_sfx_play_carry("ButtonPress");app_goto(SCENE_MENU);return;
    }
    if(inp.tap && ui_hit_rect(inp.tap_x,inp.tap_y,PICK_SHOP_BTN_X,PICK_SHOP_BTN_Y,PICK_NAV_W,PICK_NAV_H)) {
        /* 与主菜单商店花瓶、禅境「商店」按钮同一道解锁门槛；未解锁时不给进。
         * 进商店不清 app.picked / 不重开战斗，回来时走 app_shop_back() 软返回。 */
        if(!app_shop_unlocked()) return;
        audio_sfx_play_carry("ButtonPress");app_goto(SCENE_SHOP);return;
    }
    if(inp.tap && ui_hit_rect(inp.tap_x,inp.tap_y,PICK_LEVEL_BTN_X,PICK_LEVEL_BTN_Y,PICK_NAV_W,PICK_NAV_H)) {
        audio_sfx_play_carry("ButtonPress");app_goto(SCENE_SELECT);return;
    }
    if(dt>0.0f)preview_time+=dt;
    if(imitater_notice>0.0f)imitater_notice-=dt;
    if(imit_picking && !app_imitater_owned()) imit_picking=0;   /* v236 */
    if(last_unlock_cheat != cheat_all_plants() || last_capacity != app_seed_capacity()) {
        last_unlock_cheat=cheat_all_plants();
        last_capacity=app_seed_capacity();
        const LevelSeedBankMeta *mode=level_seedbank();
        setup_locked_cards();
        if(mode && !strcmp(mode->method,"Choose")) filter_available();
        rebuild_category();
        /* 自动选卡依赖卡池和槽位。调试时更改它们后必须重新判断，
         * 否则旧的 preset_ready 会让未完成的选卡直接进入战斗。 */
        if(mode && !strcmp(mode->method,"Choose")) {
            preset_ready=0;
            setup_auto_choose();
            if(!preset_ready && (phase==3 || phase==4 || phase==5)) { phase=2;phase_time=0; }
        } else if(mode && !strcmp(mode->method,"Preset")) {
            setup_preset();
            if(!preset_ready && (phase==3 || phase==4 || phase==5)) { phase=2;phase_time=0; }
        }
    }
    fly_update(dt);
    if(phase==2)s_selected_card_prewarm_cursor=0;
    phase_time += dt;
    if (phase == 0 && phase_time >= ENTRY_TRAVEL_TIME) {
        entry_return_from=entry_right_offset();
        phase=preset_ready?3:2; phase_time=0;
    }
    else if (phase == 1 && phase_time >= ENTRY_TRAVEL_TIME) { phase=2; phase_time=0; }
    else if (phase == 3 && phase_time >= ENTRY_EXIT_TIME) { phase=5; phase_time=0; }
    else if (phase == 5 && phase_time >= ENTRY_TRAVEL_TIME) {
        phase=4; phase_time=0;
        /* 开场音效：原作选卡收束后播 ReadySetPlants（"Ready, Set, Plants!"），
         * 与画面上的「准备 / 就绪 / 种植！」三行字同步起播。用 carry 版：
         * 三行字只停 2s，语音 5.26s，进战斗时让语音自然播完而不是被截断。 */
        audio_sfx_play_carry("ReadySetPlants");
    }
    else if (phase == 4 && phase_time >= ENTRY_READY_TIME) { app_goto(SCENE_BATTLE); return; }
    /* Once the selected deck is committed, request only its first animation
     * pages while the camera retracts and Ready/Set/Plants plays (phases 3/5/4).
     * png_sprite_cache_prepare() in main handles the bounded actual decoding. */
    if((phase==3||phase==5||phase==4)) {
        int all[APP_MAX_SEEDS];
        int total=app_pick_all(all);
        if(s_selected_card_prewarm_cursor<total) {
            int type=all[s_selected_card_prewarm_cursor++];
            if(type>=1&&type<=TD_PLANT_COUNT)
                plant_sprite_prefetch(TD_PLANTS[type-1].saveName,0);
        }
    }
    if (phase != 2) return;
    if (unsupported_mode || unsupported_preset) {
        if (inp.pressed & SCE_CTRL_CIRCLE) app_goto(SCENE_SELECT);
        return;
    }
    if(view) {
        view_time+=dt;
        if(view==1 && view_time>=ENTRY_TRAVEL_TIME){view=2;view_time=0;}
        else if (view==2) {
            if (inp.pressed & SCE_CTRL_CIRCLE) {
                memset(&card_hold, 0, sizeof(card_hold));
                view=3;view_time=0;
            } else if (inp.tap) {
                memset(&card_hold, 0, sizeof(card_hold));
                if (!pick_hold_zombie_at()) { view=3;view_time=0; }
            } else if (card_hold.active) {
                pick_card_touch(dt);
            }
        }
        else if(view==3 && view_time>=ENTRY_TRAVEL_TIME){view=0;view_time=0;phase_time=0;}
        return;
    }
    if(phase_time<PICK_PANEL_TIME) return;
    if (pick_card_touch(dt)) return;
    /* ---- 灰色选择层（模仿者）----
     * 打开时独占输入：否则方向键会同时移动底层网格的焦点，
     * 选完目标退出时会看到底层焦点莫名跳了几格。 */
    if(imit_picking) {
        if(input_repeat(SCE_CTRL_LTRIGGER)) {if(imit_page>0){imit_page--;imit_focus=0;}}
        if(input_repeat(SCE_CTRL_RTRIGGER)) {if(imit_page+1<imit_pages()){imit_page++;imit_focus=0;}}
        if(input_repeat(SCE_CTRL_LEFT)&&imit_focus%PICK_COLS>0) imit_focus--;
        if(input_repeat(SCE_CTRL_RIGHT)&&imit_focus%PICK_COLS<PICK_COLS-1&&imit_index_at(imit_focus+1)>=0) imit_focus++;
        if(input_repeat(SCE_CTRL_UP)&&imit_focus>=PICK_COLS) imit_focus-=PICK_COLS;
        if(input_repeat(SCE_CTRL_DOWN)&&imit_index_at(imit_focus+PICK_COLS)>=0) imit_focus+=PICK_COLS;
        if(inp.pressed&SCE_CTRL_CROSS) {
            int idx=imit_index_at(imit_focus);
            if(idx>=0){set_imitater_target(idx+1);imit_picking=0;}
        }
        if(inp.pressed&SCE_CTRL_CIRCLE) imit_picking=0;
        if(inp.tap) {
            if(ui_hit_rect(inp.tap_x,inp.tap_y,39,105,22,22)&&imit_page>0){imit_page--;imit_focus=0;return;}
            if(ui_hit_rect(inp.tap_x,inp.tap_y,111,105,22,22)&&imit_page+1<imit_pages()){imit_page++;imit_focus=0;return;}
            /* 点空白处退出，避免触摸玩家卡在灰层出不来 */
            imit_picking=0;
        }
        return;
    }
    int prev_page = input_repeat(SCE_CTRL_LTRIGGER | SCE_CTRL_L2);
    int next_page = input_repeat(SCE_CTRL_RTRIGGER | SCE_CTRL_R2);
    if (prev_page != next_page) page_step(next_page ? 1 : -1);
    if(input_repeat(SCE_CTRL_LEFT)&&focus%PICK_COLS>0) focus--;
    if(input_repeat(SCE_CTRL_RIGHT)&&focus%PICK_COLS<PICK_COLS-1&&index_at(focus+1)>=0) focus++;
    if(input_repeat(SCE_CTRL_UP)&&focus>=PICK_COLS) focus-=PICK_COLS;
    if(input_repeat(SCE_CTRL_DOWN)&&index_at(focus+PICK_COLS)>=0) focus+=PICK_COLS;
    if(inp.pressed&SCE_CTRL_CROSS) toggle(index_at(focus));
    /* v274：手柄 X（SDL_CONTROLLER_BUTTON_X -> SCE_CTRL_SQUARE，PSV 上是 □）
     * 一键复选上一次实战用过的整组卡，等价于底部「恢复上次」按钮；
     * 暂停菜单「重新开始」回选卡页后卡是清空的，按一下就能全勾回来。
     * 原「读取手动保存的卡组 1/2/3」保留在 SELECT+X 组合上（同帧不再
     * 切换卡组序号），功能不丢。提示条自 v171 起关闭，不新增任何文字。 */
    int group_read=(inp.pressed&SCE_CTRL_SQUARE) && (inp.pressed&SCE_CTRL_SELECT);
    if((inp.pressed&SCE_CTRL_SELECT) && !group_read) card_group=(card_group+1)%3;
    if(inp.pressed&SCE_CTRL_TRIANGLE) app_save_card_group(card_group);
    if(inp.pressed&SCE_CTRL_SQUARE) {
        if(group_read) { app_load_card_group(card_group); filter_available(); }
        else restore_available();
        return;
    }
    if(inp.tap) {
        for(int i=0;i<app.picked_count;i++) {
            if(ui_hit_rect(inp.tap_x,inp.tap_y,pick_slot_x(app_seed_capacity(),i),14,38,50)) {
                /* Locked level cards must not be removable by this shortcut. */
                if(!is_locked(app.picked[i])) {
                    fly_back(app.picked[i],i,0);   /* v99 取消同样有回程动画 */
                    for(int j=i;j+1<app.picked_count;j++)app.picked[j]=app.picked[j+1];
                    --app.picked_count;
                }
                return;
            }
        }
        for(int i=0;i<app.orig_picked_count;i++) {
            if(ui_hit_rect(inp.tap_x,inp.tap_y,
                    pick_orig_slot_x(app_seed_capacity(),app_orig_slot_capacity(),i),14,38,50)) {
                fly_back(app.orig_picked[i],i,1);
                for(int j=i;j+1<app.orig_picked_count;j++)app.orig_picked[j]=app.orig_picked[j+1];
                --app.orig_picked_count;
                app.orig_picked[app.orig_picked_count]=0;
                return;
            }
        }
        /* v389：底座卡槽同款点击移除。 */
        for(int i=0;i<app.base_picked_count;i++) {
            if(ui_hit_rect(inp.tap_x,inp.tap_y,
                    pick_base_slot_x(app_seed_capacity(),app_orig_slot_capacity(),app_base_slot_capacity(),i),14,38,50)) {
                fly_back(app.base_picked[i],i,2);
                for(int j=i;j+1<app.base_picked_count;j++)app.base_picked[j]=app.base_picked[j+1];
                --app.base_picked_count;
                app.base_picked[app.base_picked_count]=0;
                return;
            }
        }
        for(int k=0;k<6;k++) if(category_sidebar_visible() && tab_slot[k]>=0 && ui_hit_rect(inp.tap_x,inp.tap_y,555,tab_center(k)-29,58,58)) {
            if(k<4){category=k;rebuild_category();}
            else if(k==5){
                /* v236：没从戴夫商店买下就不给进灰层，直接引导去商店。 */
                if(!app_imitater_owned()){imitater_notice=3.0f;imitater_notice_text="请先在戴夫商店购买变身茄子";}
                else {imit_picking=1;rebuild_imitater_pool();}
            }
            return;
        }
        if(ui_hit_rect(inp.tap_x,inp.tap_y,39,490,130,29)) { view=1;view_time=0;return; }
        if(ui_hit_rect(inp.tap_x,inp.tap_y,39,105,22,22)&&page>0){page--;focus=0;return;}
        if(ui_hit_rect(inp.tap_x,inp.tap_y,111,105,22,22)&&page+1<pages()){page++;focus=0;return;}
        if(ui_hit_rect(inp.tap_x,inp.tap_y,206,490,130,29)) {restore_available();return;}
        if(ui_hit_rect(inp.tap_x,inp.tap_y,373,490,130,29)&&(app.picked_count||app.orig_picked_count||app.base_picked_count) && !missing_locked) {app_remember_cards();phase=3;phase_time=0;return;}
    }
    if((inp.pressed&SCE_CTRL_START)&&(app.picked_count||app.orig_picked_count||app.base_picked_count) && !missing_locked) {app_remember_cards();phase=3;phase_time=0;return;}
    if(inp.pressed&SCE_CTRL_CIRCLE) app_goto(SCENE_SELECT);
}
/* v97 灰色选择层：界面其余部分完全保持原样，只把网格里「待模仿的植物卡」
 * 换成去饱和版本（HSL 的 S=0、L 不变）。v92 的「整屏压暗 + 每张卡盖半透明灰」
 * 是降亮度，不是降纯度，已经删掉。底部三个按钮在灰层里不出现，只留植物卡。 */
static void draw_imitater_layer(void) {
    for(int i=0;i<PAGE_SIZE;i++) {
        int index=imit_index_at(i); if(index<0)continue;
        const TowerDefensePlantRow *p=&TD_PLANTS[index];
        float x=X0+(i%PICK_COLS)*DX, y=Y0+(i/PICK_COLS)*DY;
        /* 灰卡贴图缺失就退回彩色卡框，别留空框 */
        texture(gray_card?gray_card:card,x,y,CW,CH);
        draw_card_art_gray(p,x+(CW-37.0f)*0.5f,y+6.0f,37.0f);
        char cost[16];snprintf(cost,sizeof(cost),"%d",p->cost);
        draw_text(x+3,y+45,1.2f,RGBA8(32,30,28,255),cost);
        if(i==imit_focus) {   /* 焦点框是 UI 不是卡，保持原色，才在一片灰里看得见 */
            vita2d_draw_rectangle(x,y,CW,2,RGBA8(255,225,80,255));
            vita2d_draw_rectangle(x,y+CH-2,CW,2,RGBA8(255,225,80,255));
        }
    }
    /* 页码由 pick_draw 统一按 imit 页数画，这里不重复。 */
    draw_text_center(277,82,1.5f,RGBA8(248,248,248,255),"选择要模仿的植物　按 O 返回");
}

/* v276：入场动画态与正常选卡态都画同一组导航按钮，只在这里定义一次。
 * 「戴夫商店」沿用禅境花园「商店」按钮的口径：按钮常驻、动作由
 * app_shop_unlocked() 把关，未解锁时不会把商店提前放出来。 */
static void draw_pick_nav_buttons(void) {
    pvz_nav_button(PICK_MENU_BTN_X,PICK_MENU_BTN_Y,PICK_NAV_W,PICK_NAV_H,"主菜单",0);
    if(app_shop_unlocked())pvz_nav_button(PICK_SHOP_BTN_X,PICK_SHOP_BTN_Y,PICK_NAV_W,PICK_NAV_H,"戴夫商店",0);
    pvz_nav_button(PICK_LEVEL_BTN_X,PICK_LEVEL_BTN_Y,PICK_NAV_W,PICK_NAV_H,"选择关卡",0);
}

void pick_draw(void) {
    float right=entry_right_offset();
    float t=phase_time/ENTRY_TRAVEL_TIME;if(t<0)t=0;if(t>1)t=1;
    float camera = phase==0 ? right*camera_ease(t,4) :
                   phase==1 ? right :
                   phase==2 ? right :
                   phase==3 ? entry_return_from :
                   phase==5 ? entry_return_from*(1.0f-camera_ease(t,1)) : 0.0f;
    if(phase==2 && view) {
        float v=view_time/ENTRY_TRAVEL_TIME;if(v<0)v=0;if(v>1)v=1;
        v=camera_ease(v,1);
        camera=view==1 ? right*(1.0f-v) : view==3 ? right*v : 0.0f;
    }
    battle_draw_entry(camera, phase!=4, preview_time);
    if(dave6_intro_line>=0) {
        const char *line=dave6_intro_kind==6 ? dave_shop_key_lines[DAVE_CACTUS_GIFT_LINE] :
                         dave6_intro_kind==5 ? dave_original_seed_lines[dave6_intro_line] :
                         dave6_intro_kind==4 ? dave6_midnight_lines[dave6_intro_line] :
                         dave6_intro_kind==1 ? dave6_intro_lines[dave6_intro_line] :
                         dave6_intro_kind==3 ? dave_shop_key_lines[dave6_intro_line] : dave6_snow_lines[dave6_intro_line];
        int holding_cactus=dave6_intro_kind==6 ||
                           (dave6_intro_kind==3 && dave6_intro_line==DAVE_CACTUS_GIFT_LINE);
        int gift=holding_cactus ? DAVE_DIALOG_CACTUS :
                 dave6_intro_kind==1 && dave6_intro_line>=5 ? DAVE_DIALOG_FIRE_MUSHROOM : DAVE_DIALOG_EMPTY;
        battle_dave_dialog_draw(line,dave6_intro_age,gift);
        return;
    }
    if (phase == 0 || phase == 1 || phase == 5 || (phase==3 && preset_ready)) {
        draw_pick_nav_buttons();
        return;
    }
    if (phase == 4) {
        /* v230：三连字改用逆向素材。三段节奏 0.6 / 1.2 / 2.0s 与
         * ReadySetPlants 语音起播点（phase 5 → 4）都不变，只换画面。 */
        int idx = phase_time < 0.6f ? 0 : phase_time < 1.2f ? 1 : 2;
        /* ReadySetPlants: first two words grow from .75 to 1 over 17/30s;
         * the last word stays at 1.25 until the label hides at two seconds. */
        float scale=1.25f;
        if(phase_time<1.2f) {
            float word_time=phase_time<0.6f?phase_time:phase_time-0.6f;
            float progress=word_time/(17.0f/30.0f);
            if(progress>1.0f)progress=1.0f;
            scale=0.75f+0.25f*progress;
        }
        if(start_word[idx]) draw_start_word(idx,scale);
        else {
            /* 素材缺失才回退旧程序字，不让开场两秒变成空白。 */
            const char *text = idx==0 ? "准备" : idx==1 ? "就绪" : "种植！";
            draw_text_center(480,240,4.0f*scale,RGBA8(255,240,175,255),text);
        }
        return;
    }
    if (unsupported_mode || unsupported_preset) {
        draw_text_center(480,225,2.2f,RGBA8(255,215,140,255),
            unsupported_preset ? "固定卡组素材尚不完整" : "此关卡模式尚未实现");
        draw_text_center(480,260,1.8f,RGBA8(255,235,200,255),"按 O 返回选关");
        const ConveyorLevelConfig *conveyor=conveyor_level_config(app_level()->name);
        const char *missing=conveyor_missing_plant(conveyor);
        if(missing) {
            char message[128];snprintf(message,sizeof(message),"缺少植物：%s",missing);
            draw_text_center(480,292,1.5f,RGBA8(255,215,140,255),message);
        }
        return;
    }
    if(view==2 || view==3 || (view==1 && view_time>=PICK_PANEL_TIME)) {
        if (view==2) {
            draw_text(24,500,2.0f,RGBA8(255,255,255,255),"返回选卡：触摸或按 O");
            draw_card_hold_info();
        }
        return;
    }
    float progress=(phase==3?phase_time:view==1?view_time:phase_time)/PICK_PANEL_TIME;
    if(progress<0)progress=0;
    if(progress>1)progress=1;
    progress=progress*progress*(3.0f-2.0f*progress);
    float slide=PICK_PANEL_TRAVEL*((phase==3||view==1)?progress:1.0f-progress);
    if(phase==3 && phase_time>=PICK_PANEL_TIME)return;
    texture(panel,6,72+slide,542,456);
    if(category_sidebar_visible())texture(sort,548,75+slide,84,443);
    /* 标签对齐到侧栏凹槽中心：draw_text 的 y 是「字顶」，字号 2.0 的行高 14
     * 加上中文字形在 em 框内下沉约 2px，实测用 8.5 才让字形 bbox 居中。 */
    for(int k=0;k<4;k++) if(category_sidebar_visible() && tab_slot[k]>=0)draw_text_center(584,tab_center(k)-8.5f+slide,2.0f,
        k==category?RGBA8(255,230,110,255):RGBA8(220,205,175,255),category_labels[k]);
    /* v92/v97 模仿者入口：与左侧网格同款卡框（PacketNormal 底 + 37x37 卡面 + 费用），
     * 不再是裸卡面。占右侧栏最下面一格（第 6 个凹槽）。
     * 对齐基准是「卡面中心 = 凹槽中心」而不是卡框中心：卡框 57 高、凹槽只有 47 高，
     * 卡框居中会让卡面看起来下沉；实测玩家量的是卡面。 */
    if(category_sidebar_visible() && tab_slot[5]>=0){
        float cy=tab_center(5), bx=SORT_SLOT_CX-CW*0.5f, by=cy-18.5f-6.0f;
        int imit_owned=app_imitater_owned();
        texture(card,bx,by+slide,CW,CH);
        /* v236：没买下时这一格仍占位，但压暗 + 去饱和，点了会提示去商店。 */
        if(imit_owned) draw_original_plant_card("PlantLmitater",bx+2.0f,by+6.0f+slide,37.0f);
        else {
            if(!draw_original_plant_card_gray("PlantLmitater",bx+2.0f,by+6.0f+slide,37.0f))
                draw_original_plant_card("PlantLmitater",bx+2.0f,by+6.0f+slide,37.0f);
            vita2d_draw_rectangle(bx,by+slide,CW,CH,RGBA8(0,0,0,120));
        }
        int ltype=0;
        for(int i=0;i<TD_PLANT_COUNT;i++)
            if(!strcmp(TD_PLANTS[i].saveName,"PlantLmitater")){ltype=i+1;break;}
        char icost[16];
        snprintf(icost,sizeof(icost),"%d",ltype?TD_PLANTS[ltype-1].cost:100);
        draw_text(bx+3.0f,by+45.0f+slide,1.2f,RGBA8(30,25,15,255),icost);
        if(!imit_owned)draw_text(bx-1.0f,by+CH+2.0f+slide,1.0f,RGBA8(255,190,140,255),"未购买");
    }
    if(imitater_notice>0.0f)draw_text(645,455+slide,1.4f,RGBA8(255,215,140,255),imitater_notice_text);
    /* 灰层打开时网格改由 draw_imitater_layer 用去饱和贴图重画，
     * 这里跳过彩色版，避免彩色边角从灰卡圆角里漏出来。 */
    if(!imit_picking)
    for(int i=0;i<PAGE_SIZE;i++) {
        int index=index_at(i);if(index<0)continue;
        const TowerDefensePlantRow *p=&TD_PLANTS[index];
        float x=X0+(i%PICK_COLS)*DX,y=Y0+(i/PICK_COLS)*DY+slide;
        /* v311：替换种植类（升级紫卡）用 shop_upgrade 紫框，其余仍是 PacketNormal */
        texture(is_upgrade_card(index+1)&&upgrade_card?upgrade_card:card,x,y,CW,CH);
        draw_card_art(p,x+(CW-37.0f)*0.5f,y+6.0f,37.0f);
        char cost[16];snprintf(cost,sizeof(cost),"%d",p->cost);
        draw_text(x+3,y+45,1.2f,RGBA8(30,25,15,255),cost);
        if(selected(index+1)) vita2d_draw_rectangle(x,y,CW,CH,RGBA8(0,0,0,120));
        if(i==focus) {vita2d_draw_rectangle(x,y,CW,2,RGBA8(255,225,80,255));vita2d_draw_rectangle(x,y+CH-2,CW,2,RGBA8(255,225,80,255));}
    }
    int capacity=app_seed_capacity();
    float slot_w=38.0f;
    texture(sun_panel,11,0,67,75);
    texture(slot_bar,78,0,pick_bar_width(capacity),75);
    /* v384：原版卡槽条紧贴普通卡槽右边，上下居中对齐（同 y / 同 75 高），
     * 复用同一条 PickerSlotBar.png，只是格数等于已购份数 0..2。 */
    int ocap=app_orig_slot_capacity();
    if(ocap>0) {
        float obx=pick_orig_bar_x(capacity), obw=pick_orig_bar_width(ocap);
        texture(slot_bar,obx,0,obw,75);
        for(int i=0;i<ocap;i++) {
            float x=pick_orig_slot_x(capacity,ocap,i);
            texture(slot,x,14,slot_w,50);
            if(i<app.orig_picked_count && !fly_covers(app.orig_picked[i])) {
                int raw=app.orig_picked[i], type=PICK_TYPE(raw);
                const TowerDefensePlantRow *p=&TD_PLANTS[type-1];
                texture(is_upgrade_card(type)&&upgrade_card?upgrade_card:card,x,14,slot_w,50);
                draw_card_art(p,x+1.5f,19.0f,35.0f);
                char cost[16];snprintf(cost,sizeof(cost),"%d",p->cost);
                draw_text(x+3.0f,54.0f,1.2f,RGBA8(30,25,15,255),cost);
            }
        }
    }
    /* v389：底座卡槽条紧贴原版卡槽条右边，上下居中对齐（同 y / 同 75 高），
     * 复用同一条 PickerSlotBar.png，只是格数等于已购份数 0..1。 */
    int bcap=app_base_slot_capacity();
    if(bcap>0) {
        float bbx=pick_base_bar_x(capacity,ocap), bbw=pick_base_bar_width(bcap);
        texture(slot_bar,bbx,0,bbw,75);
        for(int i=0;i<bcap;i++) {
            float x=pick_base_slot_x(capacity,ocap,bcap,i);
            texture(slot,x,14,slot_w,50);
            if(i<app.base_picked_count && !fly_covers(app.base_picked[i])) {
                int raw=app.base_picked[i], type=PICK_TYPE(raw);
                const TowerDefensePlantRow *p=&TD_PLANTS[type-1];
                texture(is_upgrade_card(type)&&upgrade_card?upgrade_card:card,x,14,slot_w,50);
                draw_card_art(p,x+1.5f,19.0f,35.0f);
                char cost[16];snprintf(cost,sizeof(cost),"%d",p->cost);
                draw_text(x+3.0f,54.0f,1.2f,RGBA8(30,25,15,255),cost);
            }
        }
    }
    char sun_value[32];snprintf(sun_value,sizeof(sun_value),"%d",battle_current_sun());
    draw_impact_number(46,55,15,RGBA8(0,0,0,255),sun_value,1);
    for(int i=0;i<capacity;i++) {
        float x=pick_slot_x(capacity,i); texture(slot,x,14,slot_w,50);
        /* v99 正飞向这一格的卡先留空，落位后再画，避免重影 */
        if(i<app.picked_count && !fly_covers(app.picked[i])) {
            int raw=app.picked[i], type=PICK_TYPE(raw);
            if(PICK_IS_ZOMBIE(raw)) {
                int zt=PICK_ZOMBIE_TYPE(raw);
                texture(card,x,14,slot_w,50);
                zombie_sprite_set_preview(i, ZVS_TAG_PICK_CARD);
                draw_zombie_sprite(zt, x+slot_w*0.5f, 16.0f, 40.0f,
                                   ZS_WALK, 0, 0.0f, 1, 1.0f, 0, 1, 0);
                zombie_sprite_set_entity(NULL, -1, 0);
                char zcost[16];
                float hp=(zt>=0 && zt<TD_ZOMBIE_DEF_COUNT)?TD_ZOMBIE_DEFS[zt].hp:200.0f;
                int c=(int)(50.0f+hp/20.0f); if(c>300)c=300;
                snprintf(zcost,sizeof(zcost),"%d",c);
                draw_text(x+3.0f,54.0f,1.2f,RGBA8(30,25,15,255),zcost);
                continue;
            }
            const TowerDefensePlantRow *p=&TD_PLANTS[type-1];
            /* 模仿卡：卡框和卡面直接用去饱和贴图（不再叠半透明灰），
             * 费用仍用目标植物的 cost（独立于本体）。 */
            if(PICK_IS_IMITATER(raw)) {
                texture(gray_card,x,14,slot_w,50);
                draw_card_art_gray(p,x+1.5f,19.0f,35.0f);
            } else {
                /* v311：卡槽里同样按升级卡换紫框，与网格 / 飞卡保持一致 */
                texture(is_upgrade_card(type)&&upgrade_card?upgrade_card:card,
                        x,14,slot_w,50);
                draw_card_art(p,x+1.5f,19.0f,35.0f);
            }
            char cost[16];snprintf(cost,sizeof(cost),"%d",p->cost);
            draw_text(x+3.0f,54.0f,1.2f,RGBA8(30,25,15,255),cost);
        }
    }
    /* 灰层里不出现「查看场地/恢复上次/开始战斗」——只有植物卡可选。 */
    if(!imit_picking) {
        for(int i=0;i<3;i++) texture(button,39+i*167,490+slide,130,29);
        draw_text_center(104,496+slide,1.7f,RGBA8(70,30,8,255),"查看场地");
        draw_text_center(271,496+slide,1.7f,RGBA8(70,30,8,255),"恢复上次");
        draw_text_center(438,496+slide,1.7f,RGBA8(70,30,8,255),"开始摇滚");
    }
    /* v171：选卡界面右下角的「卡组 N / SELECT 切换 / △保存 / □读取 / L+SELECT 调试」
     * 提示条已按维护者要求关闭；功能本身不变，只是不再画这行说明。 */
    if(unsupported_preset) draw_text(650,445+slide,1.4f,RGBA8(255,170,100,255),"固定卡组尚未完整支持");
    if(missing_locked) draw_text(650,465+slide,1.5f,RGBA8(255,170,100,255),"预置卡不可用，不能开始");
    /* 灰层翻的是模仿者自己的卡池页，页码必须跟着换，否则会显示底层页数。 */
    char buf[32];
    snprintf(buf,sizeof(buf),"%d / %d",imit_picking?imit_page+1:page+1,
             imit_picking?imit_pages():pages());
    draw_text(39,109+slide,1.6f,RGBA8(245,225,180,255),"<");
    draw_text_center(85,109+slide,1.6f,RGBA8(245,225,180,255),buf);
    draw_text(111,109+slide,1.6f,RGBA8(245,225,180,255),">");
    /* 灰层最后画，压在整套界面之上 */
    if(imit_picking) draw_imitater_layer();
    /* v99 飞卡画在最上面：它要从网格穿出、压过顶部候选栏落位 */
    fly_draw();
    draw_pick_nav_buttons();
    draw_card_hold_info();

}
