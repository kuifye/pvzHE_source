/* 自动生成，勿手改 —— tools/bake_portal_art.py
 * 像素全部来自原作 pck 的 AdobeAnimateVisualTextureArray 第 14 层 DXT5，
 * 帧参数来自 Asset/Anime/Effect/Portal/{Circle,Square,Rhombus}/Portal*.res。
 * 画布 0,-20 + 140x220；原作 60fps 每 3 帧取 1 → 20.0fps；每页 4 帧。
 * clip 下标：0=Appear 1=Pulse 2=Dissapper；shape 下标：0=Circle 1=Square 2=Rhombus。 */
#ifndef PORTAL_ART_CATALOG_H
#define PORTAL_ART_CATALOG_H

#define PORTAL_ART_CELL_W 140
#define PORTAL_ART_CELL_H 220
#define PORTAL_ART_OX 0.0f
#define PORTAL_ART_OY -20.0f
#define PORTAL_ART_SHAPES 3
#define PORTAL_ART_CLIPS 3

typedef struct { const char *path; int frames; float fps; } PortalArtClip;

static const PortalArtClip PORTAL_ART[PORTAL_ART_SHAPES][PORTAL_ART_CLIPS] = {
    {  /* Circle */
        {"portal/Circle/Appear.png", 28, 20.0f},
        {"portal/Circle/Pulse.png", 23, 20.0f},
        {"portal/Circle/Dissapper.png", 26, 20.0f}
    },
    {  /* Square */
        {"portal/Square/Appear.png", 21, 20.0f},
        {"portal/Square/Pulse.png", 30, 20.0f},
        {"portal/Square/Dissapper.png", 23, 20.0f}
    },
    {  /* Rhombus */
        {"portal/Rhombus/Appear.png", 28, 20.0f},
        {"portal/Rhombus/Pulse.png", 23, 20.0f},
        {"portal/Rhombus/Dissapper.png", 21, 20.0f}
    },
};

#endif /* PORTAL_ART_CATALOG_H */
