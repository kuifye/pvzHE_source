#ifndef SCENES_ALMANAC_LAYOUT_H
#define SCENES_ALMANAC_LAYOUT_H
/* 植物图鉴右侧版面微调（v116，用户 2026-11-06 指定）。
 *
 * 只作用于植物图鉴（view==1）；僵尸图鉴沿用 scene_almanac.c 里的原值。
 *
 * plant_sprite_draw(name, cx, bottom, height, ...) 的第 3 个参数是**底边**
 * y、第 4 个是整张精灵页的目标高度（宽高同比缩放，见 plant_sprite.c:177
 * 的 scale = height / tex_height）。所以「上移 50」= bottom-50，
 * 「缩小 20%」= height*0.8，两者叠加后整张图正好平移 -50 并等比变小。
 *
 * 为什么是这个方向：plant_card.png 的立绘展示窗口是**透明**的
 * （源图 x≈70..255 / y≈30..168），按面板 (551,70,389,439) 换算到屏幕约
 * x=635..857 / y=97..222。改动前立绘占 y=130..270，下面 48px 被木框和
 * 羊皮纸盖住；改后占 y=108..220，完整落进窗口。
 */
#define ALM_PLANT_NAME_Y       (255.0f - 16.0f)   /* 239：植物名字上移 16 */
#define ALM_PLANT_ART_BOTTOM   (270.0f - 50.0f)   /* 220：右侧立绘上移 50 */
#define ALM_PLANT_ART_HEIGHT   (140.0f * 0.80f)   /* 112：右侧立绘缩小 20% */
#define ALM_PLANT_GROUND_Y     (98.0f  - 15.0f)   /* 83：草地背景上移 15 */

/* 展示窗口竖直边界，仅用于回归测试断言「立绘完整可见」，运行时不参与绘制。
 * 来源：plant_card.png 透明区 y=30..168，面板缩放 439/484、偏移 70。 */
#define ALM_PLANT_WINDOW_TOP     97.2f
#define ALM_PLANT_WINDOW_BOTTOM  222.4f

/* 僵尸图鉴右侧版面（v140）：名字 / 一句话简介 / 原作图鉴正文三段。
 *
 * 数值锚点是原作的 Prefab/GUI/InformationPanel/InformationPanelZombie.tscn
 * （卡面 InformationPanelZombie.png 就是本作的 zombie_card.png，324x497）：
 *   NameLabel        native y 263..296、x 65..246、字号 20
 *   ScrollContainer  native y 302..441、x 33..290、字号 14（原作可滚动）
 * 本作把卡面画在 (551,70) 的 389x450 → x 缩放 389/324、y 缩放 450/497，
 * 换算到屏幕：名字带 308..338、正文带 343..469、文本 x 591..897。
 *
 * 卡面像素实测：羊皮纸（正文纸面）占 native y 297..460 / x 25..294，
 * 即屏幕 y 339..486 / x 581..904；中段 279..338 是平板色块（名字放这里，
 * 落在卡面透明展示窗 111..278 之下，不会压到僵尸立绘）。
 * 所以正文起点 341、下限 484 —— 上不碰木框、下不越纸边。
 *
 * 正文行数由纸面高度算；原作这一段是 ScrollContainer，本作没有滚动条，
 * 改成「点卡面翻页」（199 条里有 13 条需要第二页），页码画在名字右侧。
 */
#define ALM_ZOMBIE_NAME_Y       309.0f   /* 名字：平板色块正中（原作 263..296） */
#define ALM_ZOMBIE_DESC_Y       341.0f   /* 一句话简介：羊皮纸第一行（纸面 339 起，留 2px） */
#define ALM_ZOMBIE_DESC_ROWS    1        /* 简介最多一行，再长就截断 */
#define ALM_ZOMBIE_DESC_SCALE   1.4f     /* 10px，与原作 14px*0.905 同量级 */
#define ALM_ZOMBIE_DESC_LH      12.0f
#define ALM_ZOMBIE_BOOK_FIRST   341.0f   /* 正文最早从这里开始 */
#define ALM_ZOMBIE_BOOK_BOTTOM  484.0f   /* 正文末行字形不许超过这（纸面 486） */
#define ALM_ZOMBIE_BOOK_SCALE   1.4f
#define ALM_ZOMBIE_BOOK_LH      12.0f
#define ALM_ZOMBIE_TEXT_X       591.0f   /* 羊皮纸左内边（纸面 581..904） */
#define ALM_ZOMBIE_TEXT_W       303.0f
#define ALM_ZOMBIE_PAGE_Y       313.0f   /* 页码：名字同一行、靠右 */
#define ALM_ZOMBIE_TAP_TOP      300.0f   /* 点卡面翻页的判定上界（下界 500） */

/* 僵尸立绘锚点（v149）。原值 top=100 / h=170 从来没按卡面校准过：
 * zombie_card.png（324x497）的**透明展示窗**实测 native y=58..230 / x=72..254，
 * 按 (551,70) 绘制 389x450 换算到屏幕是 x=637.4..856.0 / y=122.5..278.2
 * （高 155.7）。旧参数让立绘占 y=100..270 —— 头顶 22px 直接压在深色框上，
 * 脚离窗口底还差 8px，看起来就是「图鉴里位置歪了」。
 *
 * 现在脚落在窗口底上方 6px、整张美术高 142（窗口 156 的 91%），
 * 竖直方向完全落在窗内；放大倍率也从 170/ref_h 降到 142/ref_h
 * （以板斧 ref_h=127.1 为例：1.34 → 1.12），图鉴立绘不再被拉糊。
 *
 * v152：142 只是**上限**。小鬼那批素材站立像素只有 76~92px，142/82 = 1.73，
 * 照样是插值放大（用户报的「类型小鬼统一糊」）；方块僵尸 104.3 → 1.36、
 * 摇旗 101.1 → 1.40 同理。所以实际立绘高取 min(142, ref_h)：
 *   ref_h >= 142 的行（1.2 倍余量重烘过的大僵尸）照旧 142，像素 1:1 或缩小；
 *   ref_h <  142 的行按自己的原生像素画，绝不放大，代价是略小一点
 *   （小鬼 100px、摇旗 101px）。脚线不变，仍然踩在同一条线上。
 * 取法见 scene_almanac.c 的 alm_zombie_art_h()。 */
#define ALM_ZOMBIE_ART_CX       746.7f   /* 窗口水平中心（637.4..856.0） */
#define ALM_ZOMBIE_ART_BOTTOM   272.0f   /* 脚线：窗口底 278.2 上方留 6px */
#define ALM_ZOMBIE_ART_HEIGHT   142.0f   /* 立绘高上限：窗口高 155.7 的 91% */

/* 展示窗口边界（屏幕坐标，运行时不参与绘制，供回归断言「立绘完整可见」）。 */
#define ALM_ZOMBIE_WINDOW_TOP     122.5f
#define ALM_ZOMBIE_WINDOW_BOTTOM  278.2f
#define ALM_ZOMBIE_WINDOW_LEFT    637.4f
#define ALM_ZOMBIE_WINDOW_RIGHT   856.0f
#endif
