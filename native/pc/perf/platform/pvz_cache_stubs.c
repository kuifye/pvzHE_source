/* pvz_cache_stubs.c —— 主机测试台专用的「后台解码层全关」桩件。
 *
 * 为什么存在：`png_sprite_cache.c` 在 v354 之后接入了 PNG 后台解码线程
 * （png_decode_worker_*）、CPU 页解码（png_cpu_image_free）、纹理台账
 * （texture_ledger_observe）、色相旋转（sprite_hue_rotate_texture）、
 * 预取内存准入（texture_memory_can_preload）。而 native/pc 下的
 * cache_budget / cache_policy / workset_policy / workset_report 四个测试
 * 是把 `png_sprite_cache.c` 直接 #include 进单个 TU 编译的，没有链接
 * 这些实现，于是 ld 报 undefined reference 直接失败 —— 测试台红灯，
 * 与游戏本身无关。
 *
 * 这组桩的语义是「后台解码层不存在」：worker 永不运行、submit 丢弃、
 * take/wait 永远取不到结果、准入永远放行、台账与色相只做空操作。
 * 于是 png_sprite_cache 精确退回当年那条**同步解码**路径 —— 正是这四个
 * 测试编写时假定的行为（它们把 vita2d_load_PNG_buffer 桩成固定指针，
 * 并断言预算/淘汰/工作集语义）。
 *
 * 只给主机测试编译用，不进任何设备构建（native/CMakeLists.txt 不引用它）。
 */
#include <stddef.h>
#include <string.h>

#include "vita2d.h"
/* This revision has no decode worker header. These disabled host adapters
 * pass only pointers and do not require the removed image layout. */
typedef struct PngCpuImage PngCpuImage;
#include "sprite_pack.h"
#include "sprite_hue.h"
#include "texture_memory.h"

void png_decode_worker_start(void) {}
void png_decode_worker_ensure_reader(void) {}
void png_decode_worker_stop(void) {}
int png_decode_worker_running(void) { return 0; }

void png_decode_worker_submit(const char *key, const char *relative, int packed) {
    (void)key; (void)relative; (void)packed;
}
void png_decode_worker_cancel(const char *key) { (void)key; }

int png_decode_worker_take(const char *key, PngCpuImage *out, int *not_indexed) {
    (void)key; (void)out;
    if (not_indexed) *not_indexed = 0;
    return 0;
}
int png_decode_worker_wait(const char *key, PngCpuImage *out, int *not_indexed,
                           unsigned long long timeout_us) {
    (void)key; (void)out; (void)timeout_us;
    if (not_indexed) *not_indexed = 0;
    return 0;
}
void png_decode_worker_stats(unsigned *submitted, unsigned *decoded,
                             unsigned *dropped, unsigned *cancelled,
                             unsigned *not_indexed, unsigned *queue_depth,
                             unsigned long long *decode_us,
                             unsigned long long *decode_max_us) {
    unsigned *u[] = {submitted, decoded, dropped, cancelled, not_indexed, queue_depth};
    for (size_t i = 0; i < sizeof(u) / sizeof(u[0]); ++i)
        if (u[i]) *u[i] = 0;
    if (decode_us) *decode_us = 0;
    if (decode_max_us) *decode_max_us = 0;
}

void png_cpu_image_free(PngCpuImage *image) { (void)image; }

/* 0 = 索引里没有这一页 -> request() 不会提交后台任务。 */
int sprite_pack_size_cached(const char *relative, unsigned *width, unsigned *height) {
    (void)relative; (void)width; (void)height;
    return 0;
}

/* 预取准入永远放行，保持旧代码「只看字节预算」的判定。 */
int texture_memory_can_preload(unsigned long long expected_bytes,
                               TextureMemoryAdmission *sample) {
    (void)expected_bytes;
    if (sample) memset(sample, 0, sizeof(*sample));
    return 1;
}

void texture_ledger_observe(const vita2d_texture *texture, int kind) {
    (void)texture; (void)kind;
}

unsigned int sprite_hue_rotate_texture(vita2d_texture *texture, int degrees) {
    (void)texture; (void)degrees;
    return 0;
}

/* policy / workset_report 的 drop_steady 路径会调它；这两个测试不测释放本身。 */
void vita2d_free_texture(vita2d_texture *texture) { (void)texture; }
