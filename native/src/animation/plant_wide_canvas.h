#ifndef PLANT_WIDE_CANVAS_H
#define PLANT_WIDE_CANVAS_H
/* v226：三叶大嘴花（PlantChomperBlow）一次性动作页的宽画布几何。
 *
 * 这株植物咬合时上颚向上顶、吸尘器向右伸、吞咽时整个头右移，图层会越出
 * Idle 页的 112x108 画布。v193c 的 bake_plant_state_clips.py 按「所有页与
 * Idle 同画布」的不变量烘 BiteChain / Swallow，等于把伸出去的部分硬切掉 ——
 * 实机表现就是「吃的时候动画没渲染完整、短暂出框」。
 *
 * tools/rebake_chomper_wide_canvas.py 只重烘这两条一次性动作页到 221x167，
 * 旧画布完整落在页内 (L,T)=(31,45)；Idle 与状态替代页 Chew 保持 112x108 不动。
 * 绘制侧（plant_sprite.c）用下面这组常量把宽画布页还原到与 Idle 完全重合的
 * 像素坐标系，因此 world_size / anchor 两张生成表都不用改，也不用手改 catalog。
 *
 * 数值不是手估：由重烘脚本扫全部目标帧的 alpha 并集 + 2px 安全边距算出，
 * 落在 work/chomper-wide-v226/wide_canvas.json。
 * tools/check_v226_chomper_wide_canvas.py 负责两边逐项对账；
 * 改画布尺寸时必须同时改本文件，否则自检会挡住。
 */
#define CHOMPER_WIDE_PLANT   "PlantChomperBlow"
#define CHOMPER_WIDE_W       221   /* 宽画布单帧宽 */
#define CHOMPER_WIDE_H       167   /* 宽画布单帧高（也是页高） */
#define CHOMPER_WIDE_BASE_H  108   /* 旧 Idle 画布高 = 运行时缩放基准 */
#define CHOMPER_WIDE_L       31    /* 旧画布左边在宽画布内的 x */
#define CHOMPER_WIDE_T       45    /* 旧画布顶边在宽画布内的 y */
#define CHOMPER_WIDE_R       78    /* 宽画布右边超出旧画布的量 */
/* 下边 B=14 不参与绘制补偿：顶边补偿 T 之后，多出的下边自然落在本来就该在的
 * 透明区域里，不需要再动底边锚点。 */
#endif
