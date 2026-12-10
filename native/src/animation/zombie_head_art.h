/* zombie_head_art.h —— v87 让每个僵尸用「自己的脑袋」掉头
 *
 * 现役 zombie_sprites_data.h 里除 ZombieNormal 外 part[0..3] 全是 -1，
 * VPK 里也只有 ZombieNormal__head.png。tools/extract_zombie_heads.py 把
 * anime_extract 已导出的 <Folder>__head.png 按 bake 的同一缩放系数整理成
 * assets/game/zombie_heads/，并生成 zombie_head_data.h 的查表数据。
 * 这里只在 ZSPR 缺 part 时补位，已有 part 的僵尸走原路径不变。
 */
#ifndef ZOMBIE_HEAD_ART_H
#define ZOMBIE_HEAD_ART_H

/* 按 folder 名查原作头碎片；bbox 可为 NULL（只判断有没有）。
 * 命中时 bbox[4] = {x, y, w, h}，烘焙像素、cell 局部坐标。 */
int zombie_head_lookup(const char *folder, float *bbox);

/* 脑袋是植物的杂交僵尸（死亡瞬间植物头要直接消失）。 */
int zombie_head_is_plant(const char *folder);

#endif
