/* Host stubs for MSVC probes: symbols that only exist on the Vita build.
 * Keep every stub side-effect free so probes observe the real battle logic. */
#include <stdint.h>
#include <stddef.h>
#include "battle_internal.h"
#include "gameplay/rain_rules.h"
#include "gameplay/conveyor_rules.h"
#include "battle_map.h"

float CAM_X = 24.0f;
/* 与 battle.c 的默认值同一口径；探针不跑 battle_start，所以在这里给出。 */
float CELL_W = 80.0f, CELL_H = 98.0f, GRID_Y = 75.0f, MOWER_WORLD_X = 230.0f;

/* GCC builtin shim: probes compile the same sources with MSVC. */
int host_ctz(unsigned int v) {
    int n = 0;
    if (!v) return 32;
    while (!(v & 1u)) { v >>= 1; ++n; }
    return n;
}

void audio_sfx_play(const char *name) { (void)name; }
void audio_sfx_play_pick(const char *base, int count) { (void)base; (void)count; }
const char *audio_sfx_explode_for(const char *plant, int fire_method) { (void)plant; (void)fire_method; return NULL; }

int rain_select_packet(const RainPacketConfig *entries, const int *counts, int count, uint32_t random_value) {
    (void)entries; (void)counts; (void)count; (void)random_value; return 0;
}
const RainLevelConfig *rain_level_config(const char *level) { (void)level; return NULL; }
int rain_level_supported(const RainLevelConfig *config) { (void)config; return 0; }

double conveyor_spawn_interval(const ConveyorLevelConfig *config, int packet_count) {
    (void)config; (void)packet_count; return 1.0;
}
const char *conveyor_advance(ConveyorState *state, double dt, int belt_count,
                             const char *const *belt_pool, int *slot_out) {
    (void)state; (void)dt; (void)belt_count; (void)belt_pool; (void)slot_out; return NULL;
}

int battle_map_row_count(const TowerDefenseLevelConfig *lv) {
    (void)lv; return ROWS;
}

/* v161：Vita 构建里 COLS 宏展开成 battle_grid_cols()（battle.c 实现，
 * 读 g.cols / 查 .tres）。探针不跑 battle_start，这里给普通地图的 9 列。
 * 不能写 `return COLS;` —— 那会递归调用本函数。 */
int battle_grid_cols(void) { return 9; }
