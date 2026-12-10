#ifndef SPRITE_DESATURATE_H
#define SPRITE_DESATURATE_H
/* v135：模仿者灰层的运行时降饱和滤镜（战场植物 + 选卡卡面共用）。
 *
 * 之前有两套互相矛盾的离线烘焙：
 *   tools/bake_imitater_gray.py  BT.601 亮度灰度 y=0.299R+0.587G+0.114B
 *                               —— 既改明度又把色相丢干净，黄色被压暗；
 *   tools/bake_pick_gray.py      HSL 的 L=(max+min)/2、S=0
 *                               —— 保明度，但和战场那套不是同一张脸。
 * 二者还各自给每个植物 / 每张卡多存一份 PNG（433 页 + 2 张图集）。
 *
 * 这里把「同一套数学」挪到运行时，在纹理刚解码完、首次绘制前原地处理一次：
 *
 *   L = (max(R,G,B) + min(R,G,B)) / 2          （HSL 明度，全程不变）
 *   C' = C + (L - C) * strength / 256
 *
 * 因为三个通道都朝同一个 L 按同一比例插值，插值后仍有
 *   (max(C')+min(C'))/2 = L            明度不变
 *   (C'-L) = (C-L)*(1-strength/256)    色相不变、饱和度按该比例缩放
 * alpha 原样保留。strength=256 即 S=0，strength=0 即原图。
 *
 * 这是 CPU 侧一次性 O(像素) 运算，不是每帧 shader：vita2d 的固定管线
 * tint 是顶点色乘法，做不了 per-pixel 去饱和；但结果由 png_sprite_cache
 * 按「灰页变体」缓存，同一页一辈子只算一次，不增加同屏 draw call。
 */
#include <vita2d.h>
#include <stddef.h>

#define SPRITE_DESATURATE_FULL 256
int sprite_clear_png_palette(void *png,size_t length);
void sprite_clear_transparent_rgba(unsigned char *rgba,unsigned int width,unsigned int height,unsigned int stride);
unsigned int sprite_clear_transparent_texture(vita2d_texture *texture);

/* 纯像素运算，不涉及 GPU，可供测试与其它 CPU 侧图集复用。
 * rgba 为 byte0=R/byte1=G/byte2=B/byte3=A，stride 为每行字节数。 */
void sprite_desaturate_rgba(unsigned char *rgba, unsigned int width,
                            unsigned int height, unsigned int stride,
                            int strength);

/* 对 asset_load_png() 产出的 RGBA8 纹理原地降饱和。
 * 必须在纹理加载完成、尚未作为任何已提交绘制源之前调用（当前两条接入点
 * 都满足）。数据指针 / 步长异常时返回 0 并保持纹理原样，安全降级为彩图。
 * 返回实际处理的像素数。 */
unsigned int sprite_desaturate_texture(vita2d_texture *texture, int strength);

#endif
