/* rise_dirt.h —— v86 舞王伴舞破土口贴的原作尘土动画帧
 *
 * 素材由 tools/extract_rise_dirt.py 走工程自带的 Adobe Animate 烘焙管线导出，
 * 帧布局常量在 rise_dirt_cells.h（同一脚本生成）。
 *   cx / ground_y  破口中心与地面线（屏幕坐标）
 *   w / h          绘制尺寸
 *   elapsed        从开始出土起经过的秒数，按 RISE_DIRT_FPS 取帧
 * 返回 0 表示图集没加载上；调用方无需几何回退，本体出土遮罩仍然生效。
 */
#ifndef RISE_DIRT_H
#define RISE_DIRT_H

int rise_dirt_ready(void);
int rise_dirt_draw(float cx, float ground_y, float w, float h, float elapsed);

#endif
