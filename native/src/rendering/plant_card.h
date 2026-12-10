#ifndef PLANT_CARD_H
#define PLANT_CARD_H

/* 植物卡图（原作图鉴卡面）。
 *
 * 图集：app0:assets/game/pick/plant_cards_original.png，1024x512 = 16 列 x 8 行，
 *       每格 64x64。
 * 索引：scenes/plant_card_art.h 的 PLANT_CARD_ART[]，由
 *       tools/pvztool/animation/export_plant_cards.py 从 pck 里的
 *       Award*Custom0.png 抠出，按 saveName 索引（不是按行号）。
 *
 * 和 draw_plant_at() 的区别要说清：draw_plant_at 取的是**战场上的植物图集块**
 * （TD_PLANTS[].ax/ay/aw/ah）。早期没有卡面素材时，它被拿来当卡图占位 ——
 * 那是「瞎扣的一块」，不是卡面。现在凡是要画「一张卡」的地方
 * （选卡界面、顶部种子卡栏、掉在草地上的种子卡）都必须走这里。
 *
 * 缺图情况：TD_PLANTS 有 122 株，卡图只有 116 张（PlantFumeShroom /
 * PlantGloomShroom / PlantSplitPea / PlantPeaShooterSingle / PlantPot /
 * PlantLilyPad 在 pck 里既没有 Custom0 卡面，连战场静态贴图 ax/aw 都是 0）。
 * 这 6 张改画原作空卡框 PacketNormal.png —— 仍然是「一张卡」，而不是早期
 * 从植物图集里瞎扣的一块 / 白方块。因此所有卡片场景都不再走 draw_plant_at。 */

void plant_card_load(void);   /* 幂等：第一次调用时加载图集 */
int  plant_card_ready(void);

/* 按 1-based 植物类型 / saveName 画整张卡面，左上角对齐 (x,y)。
 * 返回 1 = 画了（原作图鉴卡面，或缺图时的原作空卡框）；
 *         0 = type 非法 / 参数为空，调用方不必再画任何占位图。 */
int plant_card_draw_type(int type, float x, float y, float w, float h);
int plant_card_draw_name(const char *save_name, float x, float y, float w, float h);

/* 卡面 tint 版（alpha 即不透明度）。v134 曾用于战斗渲染层的落点预览；
 * v140 起预览改画植物待机首帧、走 plant_sprite_draw_ex_tint()，不再用
 * 卡面。这里保留供其它需要半透明卡面的场景，普通绘制仍走上面两个不带
 * tint 的版本。 */
int plant_card_draw_type_tint(int type, float x, float y, float w, float h,
                              unsigned int tint);
int plant_card_draw_name_tint(const char *save_name, float x, float y,
                              float w, float h, unsigned int tint);

#endif
