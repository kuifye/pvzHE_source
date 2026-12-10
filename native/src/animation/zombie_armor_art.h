/* zombie_armor_art.h —— 由 tools/gen_armor_art_table.py 生成，勿手改。
 *
 * 护甲像素在整帧画布里的三个比例（都除以页宽/页高，与缩放无关）：
 *   cx, cy : bbox 中心 —— 掉落自转时当**旋转支点**（绕护甲本体转，
 *            不是绕画布中心转，否则会绕着一个看不见的轴甩大圈）
 *   bottom : bbox 底边 —— 落地时用它把护甲本体放在地面
 *            （页面左上角 y = 地面 − 页高 × bottom）
 * 比例与缩放无关，素材重烘不用重算；但**换过护甲条后要重跑生成器**。
 *
 * 覆盖 23 种 kind；表里没有的（新加的护甲）回落 0.45。
 */
#ifndef ZOMBIE_ARMOR_ART_H
#define ZOMBIE_ARMOR_ART_H

typedef struct { const char *kind; float cx, cy, bottom; } ZArmorArt;

static const ZArmorArt ZOMBIE_ARMOR_ART[] = {
    { "axe", 0.496f, 0.583f, 0.724f },
    { "barrow", 0.495f, 0.668f, 0.890f },
    { "blackhelmet", 0.499f, 0.428f, 0.545f },
    { "bucket", 0.501f, 0.273f, 0.444f },
    { "cathelmet", 0.493f, 0.267f, 0.510f },
    { "chess", 0.502f, 0.199f, 0.324f },
    { "cone", 0.502f, 0.217f, 0.373f },
    { "gargantuargdhelmet", 0.499f, 0.390f, 0.499f },
    { "hardhat", 0.499f, 0.257f, 0.396f },
    { "hat", 0.503f, 0.188f, 0.375f },
    { "hatfarmer", 0.501f, 0.152f, 0.304f },
    { "hatgold", 0.499f, 0.165f, 0.243f },
    { "helmet", 0.493f, 0.245f, 0.477f },
    { "helmetdiamond", 0.494f, 0.569f, 0.778f },
    { "helmetep", 0.503f, 0.244f, 0.439f },
    { "helmetmagnet", 0.499f, 0.373f, 0.527f },
    { "helmetnano", 0.494f, 0.241f, 0.432f },
    { "helmetportal", 0.503f, 0.196f, 0.343f },
    { "ladder", 0.501f, 0.576f, 0.877f },
    { "paper", 0.500f, 0.606f, 0.807f },
    { "screendoor", 0.501f, 0.574f, 0.904f },
    { "target", 0.502f, 0.596f, 0.861f },
    { "workerhardhat", 0.502f, 0.232f, 0.426f },
};

static const int ZOMBIE_ARMOR_ART_COUNT =
    (int)(sizeof(ZOMBIE_ARMOR_ART) / sizeof(ZOMBIE_ARMOR_ART[0]));

/* kind -> 底边比例；未知 kind 返回兜底值。
 * 名字带 _by_kind：zombie_sprite.c 里另有一个按 type 查的对外接口。 */
static const ZArmorArt *zombie_armor_art_find(const char *kind) {
    if (!kind || !kind[0]) return 0;
    for (int i = 0; i < ZOMBIE_ARMOR_ART_COUNT; ++i) {
        const char *a = ZOMBIE_ARMOR_ART[i].kind;
        const char *b = kind;
        while (*a && *b && *a == *b) { ++a; ++b; }
        if (!*a && !*b) return &ZOMBIE_ARMOR_ART[i];
    }
    return 0;
}

static float zombie_armor_bottom_frac_by_kind(const char *kind) {
    const ZArmorArt *e = zombie_armor_art_find(kind);
    return e ? e->bottom : 0.45f;
}

/* kind -> 护甲 bbox 中心（画布归一化坐标）。未知 kind 回落到画布中心，
 * 也就是「不自转」时与旧行为完全一致。 */
static void zombie_armor_pivot_frac_by_kind(const char *kind, float *cx, float *cy) {
    const ZArmorArt *e = zombie_armor_art_find(kind);
    if (cx) *cx = e ? e->cx : 0.5f;
    if (cy) *cy = e ? e->cy : 0.5f;
}

#endif /* ZOMBIE_ARMOR_ART_H */
