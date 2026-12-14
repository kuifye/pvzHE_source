#ifndef SPRITE_HUE_H
#define SPRITE_HUE_H
/* 运行时色相旋转（v316）。
 *
 * 用途：辣椒小喷菇 = 小喷菇的**真色相旋转**版本。维护者明确要求「是色相变，
 * 不是随便换个柔光滤镜」，所以这里走 HSV 空间的 h += degrees：
 *   · 饱和度 S 与明度 V **原样保留**；
 *   · 纯黑 / 纯白 / 灰（S=0）旋转后仍然是原色 —— 数学上色相无定义，
 *     强行染色才会变成「滤镜」；
 *   · 低饱和像素（比如小喷菇的米白伞柄）只按 S 比例轻微偏色，不会变成
 *     一块高饱和的怪颜色。
 * 这跟 vita2d 的顶点色 tint（乘法）是两回事：tint 只能压暗某个通道，
 * 绿永远变不成红。
 *
 * 与 sprite_desaturate 同一套接法：png_sprite_cache 给源 PNG 挂一个
 * 变体后缀，解码完、首次绘制前原地处理一次，之后按普通页缓存复用。
 * 于是同屏不增加 draw call，也不新增 PNG 素材。
 */
#include <vita2d.h>
#include <stddef.h>

/* 小喷菇 → 辣椒红（v340 实测校准）：
 * 源页 Idle__part000.png 的伞盖主色是 h≈311°（品红紫），+50° → ≈1°（砖红）；
 * 柄 h≈98° → 148°（浅青绿），所以成品是「红伞 + 青柄」。
 * v316 原本写 +240°（误以为母本是绿相 120°），实测 311+240=191 出来是青色，
 * 与「辣椒」不符，故改为 50。 */
#define SPRITE_HUE_RED_DEG 50

/* v363：辣椒小喷菇纯度（饱和度）增益，>1 提高颜色纯度；1.0 = 不改。
 * 只作用于走 @hue50 色相链的像素（待机/开火/卡面同一条链），灰度像素不受影响。 */
#define SPRITE_HUE_SAT_GAIN 1.35f

/* 纯像素运算，不涉及 GPU。rgba 为 byte0=R/byte1=G/byte2=B/byte3=A，
 * stride 为每行字节数。degrees 可为负，内部取模。 */
void sprite_hue_rotate_rgba(unsigned char *rgba, unsigned int width,
                            unsigned int height, unsigned int stride,
                            int degrees);

/* 对 asset_load_png() 产出的 RGBA8 纹理原地旋转色相。
 * 必须在纹理加载完成、尚未作为任何已提交绘制源之前调用。
 * 数据指针 / 步长异常时返回 0 并保持纹理原样（安全降级为原色）。
 * 返回实际处理的像素数。 */
unsigned int sprite_hue_rotate_texture(vita2d_texture *texture, int degrees);

#endif /* SPRITE_HUE_H */
