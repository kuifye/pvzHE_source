/* td_izm_art.h —— 自动生成，勿手改（tools/export_izm_art.py）
 *
 * v195「我是僵尸」全部美术来自原作 pck，渲染层不得自行绘制任何形状。
 * 像素来源与逆向依据见 tools/export_izm_art.py 顶部注释；build.sh 在
 * 缺图时自动重跑导出。native/assets/ 是构建产物，不入库。
 */
#ifndef TD_IZM_ART_H
#define TD_IZM_ART_H

/* 战斗内三张单图 */
#define IZM_ART_BRAIN_PATH    "app0:assets/game/izm/Brain.png"
#define IZM_ART_SUNBRAIN_PATH "app0:assets/game/izm/SunBrain.png"
#define IZM_ART_STRIPE_PATH   "app0:assets/game/izm/Stripe.png"
#define IZM_ART_BRAIN_W       36
#define IZM_ART_BRAIN_H       35
#define IZM_ART_SUNBRAIN_W    146
#define IZM_ART_SUNBRAIN_H    146
#define IZM_ART_STRIPE_W      12
#define IZM_ART_STRIPE_H      252

/* 解谜页插图图集：cell = IZM 关序号（0 起），与 IZM_LEVELS[] 同序。
 * v274 起只用到前 10 格（原版 9 关 + 无尽），图集本身仍是 40 格的老资源。 */
#define IZM_ART_ATLAS_PATH    "app0:assets/game/mode_ui/izm_atlas.png"
#define IZM_ART_CELL_W        80
#define IZM_ART_CELL_H        65
#define IZM_ART_ATLAS_COLS    8
#define IZM_ART_LEVELS        10

#endif /* TD_IZM_ART_H */
