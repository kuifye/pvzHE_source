/* 宿主探针：植物原生尺寸表数值自检（不需要 vita2d）。
 *
 * 编译：gcc -O0 -o /tmp/probe_plant_size.c.out tools/host_probe/probe_plant_size.c \
 *            -I native/src/animation
 * 作用：把 plant_world_size_catalog.h 当成普通 C 表读一遍，验证
 *   1) 条目数与名字规范；2) canvas_h >= world_h；3) 汉堡射手明显大于忧郁菇。
 * 运行时 plant_visual_size() 的查表逻辑与此完全一致（见 plant_sprite.c）。
 */
#include <stdio.h>
#include <string.h>
#include "plant_world_size_catalog.h"

static const PlantWorldSize *find(const char *name) {
    for (int i = 0; i < PLANT_WORLD_SIZE_COUNT; ++i)
        if (!strcmp(PLANT_WORLD_SIZES[i].name, name)) return &PLANT_WORLD_SIZES[i];
    return NULL;
}

int main(void) {
    int bad = 0;
    for (int i = 0; i < PLANT_WORLD_SIZE_COUNT; ++i) {
        const PlantWorldSize *v = &PLANT_WORLD_SIZES[i];
        if (!v->name || strncmp(v->name, "Plant", 5)) { printf("BAD name %d\n", i); ++bad; }
        if (v->world_h < 20.0f || v->world_h > 260.0f) { printf("BAD world_h %s %.1f\n", v->name, v->world_h); ++bad; }
        if (v->canvas_h < v->world_h - 2.0f) { printf("BAD canvas_h %s %.1f < %.1f\n", v->name, v->canvas_h, v->world_h); ++bad; }
        if (v->pad < -0.5f || v->pad > 140.0f) { printf("BAD pad %s %.1f\n", v->name, v->pad); ++bad; }
    }
    printf("COUNT %d\n", PLANT_WORLD_SIZE_COUNT);
    const char *keys[] = {"PlantHamburger", "PlantGloomShroom", "PlantCoffeeleaf", "PlantPeaCannon"};
    for (unsigned i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i) {
        const PlantWorldSize *v = find(keys[i]);
        if (!v) { printf("MISS %s\n", keys[i]); ++bad; continue; }
        printf("%-20s world_h=%7.2f canvas_h=%7.2f pad=%6.2f dx=%6.2f\n",
               keys[i], v->world_h, v->canvas_h, v->pad, v->dx);
    }
    const PlantWorldSize *hb = find("PlantHamburger"), *gl = find("PlantGloomShroom");
    if (!hb || !gl || !(hb->world_h > gl->world_h * 1.4f)) { printf("BAD burger/gloom ratio\n"); ++bad; }
    printf("BAD %d\n", bad);
    return bad ? 1 : 0;
}
