/* grave_art.h —— v85 战场占格障碍的原作动画帧绘制
 *
 * 素材由 tools/extract_grave_art.py 走工程自带的 Adobe Animate 烘焙管线导出，
 * 格号常量在 grave_art_cells.h（同一脚本生成）。
 *   kind    TD_GRAVE_LOOK_*，只用于图集缺失时的几何回退
 *   variant 图集格号：0..19 是原作 20 种随机石碑，20..35 是 16 种障碍各自正式帧
 *   rise    0..1「从地里钻出」进度
 * 返回 0 表示图集没加载上，调用方应回退几何占位（缺资源时至少还能看见障碍）。
 */
#ifndef GRAVE_ART_H
#define GRAVE_ART_H

int grave_art_ready(void);
/* v175：图集实际总格数（按纹理宽高 / GRAVE_ART_CELL 算）。0 = 没加载上。
 * 与 grave_art_cells.h 的 GRAVE_ART_TOTAL_CELLS 不一致时，以本函数为准：
 * 历史上入库图集曾是 640x128（5 格），而常量按 40 格取样，
 * 导致 variant>=5 的墓碑全部画到图外、看起来「没渲染」。 */
int grave_art_cell_count(void);
int grave_art_draw(int kind, int variant, float x, float y, float w, float h, float rise);

#endif
