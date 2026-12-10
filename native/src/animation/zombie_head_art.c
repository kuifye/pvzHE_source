/* zombie_head_art.c —— v87 头碎片查表。数据由 tools/extract_zombie_heads.py
 * 生成到 zombie_head_data.h，勿手改。 */
#include <string.h>
#include "zombie_head_art.h"
#include "zombie_head_data.h"

int zombie_head_lookup(const char *folder, float *bbox) {
    if (!folder) return 0;
    for (int i = 0; i < ZOMBIE_HEAD_COUNT; ++i) {
        const ZHeadData *d = &ZOMBIE_HEAD_DATA[i];
        if (!strcmp(d->folder, folder)) {
            if (bbox) {
                bbox[0] = d->x;
                bbox[1] = d->y;
                bbox[2] = d->w;
                bbox[3] = d->h;
            }
            return 1;
        }
    }
    return 0;
}

int zombie_head_is_plant(const char *folder) {
    if (!folder) return 0;
    for (int i = 0; i < ZOMBIE_PLANT_HEAD_COUNT; ++i)
        if (!strcmp(ZOMBIE_PLANT_HEADS[i], folder)) return 1;
    return 0;
}
