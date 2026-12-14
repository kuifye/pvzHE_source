/* sprite_hue.c —— 见 sprite_hue.h */
#include "sprite_hue.h"

#include <math.h>

/* RGB(0..255) -> HSV。h 输出 0..360、s/v 输出 0..1。 */
static void rgb_to_hsv(const unsigned int r, const unsigned int g,
                       const unsigned int b, float *h, float *s, float *v) {
    const float rf = (float)r, gf = (float)g, bf = (float)b;
    float mx = rf > gf ? rf : gf;
    if (bf > mx) mx = bf;
    float mn = rf < gf ? rf : gf;
    if (bf < mn) mn = bf;
    const float d = mx - mn;
    *v = mx / 255.0f;
    if (mx <= 0.0f) { *s = 0.0f; *h = 0.0f; return; }
    *s = d / mx;
    if (d <= 0.0f) { *h = 0.0f; return; }
    float hh;
    if (mx == rf)      hh = (gf - bf) / d;
    else if (mx == gf) hh = 2.0f + (bf - rf) / d;
    else               hh = 4.0f + (rf - gf) / d;
    hh *= 60.0f;
    if (hh < 0.0f) hh += 360.0f;
    *h = hh;
}

/* HSV -> RGB(0..255)。h 任意（内部取模），s/v 0..1。 */
static void hsv_to_rgb(float h, float s, float v,
                       unsigned char *r, unsigned char *g, unsigned char *b) {
    if (s <= 0.0f) {
        const unsigned int y = (unsigned int)(v * 255.0f + 0.5f);
        *r = *g = *b = (unsigned char)(y > 255u ? 255u : y);
        return;
    }
    h = fmodf(h, 360.0f);
    if (h < 0.0f) h += 360.0f;
    const float hh = h / 60.0f;
    const int   i  = (int)hh;
    const float f  = hh - (float)i;
    const float p  = v * (1.0f - s);
    const float q  = v * (1.0f - s * f);
    const float t  = v * (1.0f - s * (1.0f - f));
    float rf, gf, bf;
    switch (i) {
        case 0:  rf = v; gf = t; bf = p; break;
        case 1:  rf = q; gf = v; bf = p; break;
        case 2:  rf = p; gf = v; bf = t; break;
        case 3:  rf = p; gf = q; bf = v; break;
        case 4:  rf = t; gf = p; bf = v; break;
        default: rf = v; gf = p; bf = q; break;
    }
    *r = (unsigned char)(rf * 255.0f + 0.5f);
    *g = (unsigned char)(gf * 255.0f + 0.5f);
    *b = (unsigned char)(bf * 255.0f + 0.5f);
}

void sprite_hue_rotate_rgba(unsigned char *rgba, unsigned int width,
                            unsigned int height, unsigned int stride,
                            int degrees) {
    if (!rgba || !width || !height) return;
    if (stride < width * 4u || stride > width * 8u) return;
    int deg = degrees % 360;
    if (deg < 0) deg += 360;
    if (deg == 0) return;
    for (unsigned int y = 0; y < height; ++y) {
        unsigned char *p = rgba + (size_t)y * stride;
        for (unsigned int x = 0; x < width; ++x, p += 4) {
            /* 全黑 / 全白 / 灰：色相无定义，原样保留 —— 这就是「旋转色相」
             * 与「套滤镜」的分界，眼睛和牙齿不会被染成怪色。 */
            if (p[0] == p[1] && p[1] == p[2]) continue;
            float h, s, v;
            rgb_to_hsv(p[0], p[1], p[2], &h, &s, &v);
            if (s <= 0.0f) continue;
            /* v363：用户要求辣椒小喷菇「更红、提高偏红色的纯度」。
             * 纯度 = HSV 饱和度 S（不是色相、不是明度）。旋转后把 S 乘一个
             * 温和增益并截到 1，伞盖砖红更纯；S=0 的黑/白/灰上面已 continue，
             * 低饱和的米白柄仍按 S 比例只轻微偏色，不会变成高饱和怪色。 */
            s = s * SPRITE_HUE_SAT_GAIN;
            if (s > 1.0f) s = 1.0f;
            hsv_to_rgb(h + (float)deg, s, v, &p[0], &p[1], &p[2]);
            /* p[3] alpha 原样保留 */
        }
    }
}

unsigned int sprite_hue_rotate_texture(vita2d_texture *texture, int degrees) {
    if (!texture) return 0;
    if (degrees % 360 == 0) return 0;
#ifdef PVZ_VITA_BUILD
    if (vita2d_texture_get_format(texture) == SCE_GXM_TEXTURE_FORMAT_P8_ABGR) {
        /* 调色板纹理只转 256 个调色项即可，索引不动。 */
        sprite_hue_rotate_rgba(vita2d_texture_get_palette(texture), 256, 1, 1024, degrees);
        return vita2d_texture_get_width(texture) * vita2d_texture_get_height(texture);
    }
#endif
    {
        unsigned char *data = (unsigned char *)vita2d_texture_get_datap(texture);
        unsigned int w = vita2d_texture_get_width(texture);
        unsigned int h = vita2d_texture_get_height(texture);
        unsigned int stride = vita2d_texture_get_stride(texture);
        if (!data || !w || !h) return 0;
        if (stride < w * 4u || stride > w * 8u) return 0;
        sprite_hue_rotate_rgba(data, w, h, stride, degrees);
        return w * h;
    }
}
