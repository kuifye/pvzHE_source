"""Exercise real page selection, flight animation and pose replay without a GPU.

The fake store completes requests only between frames. It models an old data pack
without any Fly pages as well as partially available or evicted newer artwork.
"""
from pathlib import Path
import os
import subprocess
import tempfile


native = Path(__file__).resolve().parents[1]
anim = native / "src/animation"
sprite = (anim / "zombie_sprite.c").read_text(encoding="utf-8")
cache = (anim / "png_sprite_cache.c").read_text(encoding="utf-8")


def function(src, signature):
    start = src.index(signature)
    return src[start:src.index("\n}", start) + 2] + "\n"


probe = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "zombie_sprite.h"
#include "zombie_balloon_clips.h"
#include "zombie_swan_clips.h"
#include "png_sprite_cache.h"
#include "zombie_pose_atomic.h"

#define ZS_COUNT 1
#define TD_ZOMBIE_DEF_COUNT 1
#define CACHE_STAT(...) ((void)0)
#define png_sprite_cache_workset_texture(...) ((void)0)
#define png_sprite_cache_workset_timing(...) ((void)0)
#define png_sprite_cache_workset_context(...) ((void)0)
#define png_sprite_cache_workset_replay(...) ((void)0)
#define png_sprite_cache_note_atomic_wait(...) ((void)0)
#define png_sprite_cache_note_atomic_replay(...) ((void)0)
#define sprite_draw_stats_hold(...) ((void)0)
#define sprite_draw_stats_serial(...) (serial)
#define zvs_preview_identity(...) 1
#define draw_zombie_legacy(...) (assert(0), 0)
static const struct { const char *folder; float ref_cx, foot_y; } ZSPR[] = {
    {"ZombieSwanRider", 162.3f, 274.7f}
};
static float g_zs_sx = 1, g_zs_sy = 1;
static unsigned g_zs_visual, serial;
static int g_zs_no_commit, displayed;
static struct { int active; } g_zvs;
struct vita2d_texture { int dummy; };
static vita2d_texture tex;
enum { STRIP = 5 };
static int pages[STRIP + 1], queued[STRIP + 1];
static int key(const char *name) {
    if (!strcmp(name, ZSWAN[0].fly.file)) return STRIP;
    assert(!strncmp(name, "page", 4) && name[4] >= '0' && name[4] < '0' + STRIP);
    return name[4] - '0';
}
static int page_format(char *out, size_t n, const char *src, int page) {
    assert(!strcmp(src, ZSWAN[0].fly.file));
    return snprintf(out, n, "page%d", page);
}
static void page_key(char *dst, size_t n, const char *name, int gray) {
    assert(!gray);
    snprintf(dst, n, "%s", name);
}
static vita2d_texture *lookup(const char *name, int *known) {
    int state = pages[key(name)];
    *known = state != PNG_PAGE_PENDING;
    return state == PNG_PAGE_RESIDENT ? &tex : NULL;
}
static void request(const char *name, int frames, int urgent) { queued[key(name)] = 1; }
static float zs_ref_h(int type) { return 179.0f; }
static int zb_strip_ready(const ZBClip *clip, int frame) {
    return pages[frame / 4] == PNG_PAGE_RESIDENT ||
          (pages[frame / 4] == PNG_PAGE_ABSENT && pages[STRIP] == PNG_PAGE_RESIDENT);
}
static int zb_draw_strip(const ZBClip *clip, int frame, float x, float y,
                         float sx, float sy, int mirrored) {
    assert(zb_strip_ready(clip, frame));
    ++serial;
    displayed = frame;
    return 1;
}
"""
probe += sprite[sprite.index("enum { SWAN_UNKNOWN"):sprite.index('#include "zombie_bungi_clips.h"')]
probe += sprite[sprite.index("#define ZVS_SLOTS"):sprite.index("void zombie_sprite_set_entity(")]
for signature in ("static vita2d_texture *texture_request(", "static vita2d_texture *page_aligned_impl(",
                  "int png_sprite_page_state(", "vita2d_texture *png_sprite_page_exact_ex("):
    probe += function(cache, signature)
for signature in ("int zombie_sprite_has_swan_flight(", "static int draw_swan_state(",
                  "void zombie_sprite_reset_history(", "static int zs_special_family("):
    probe += function(sprite, signature)
probe += r"""
static int draw_zombie_sprite_impl(int type, float x, float top, float h, int st,
        int var, float time, int armor, float ratio, int arm, int facing, int thrown) {
    if (st == ZS_SWAN_FLY) return draw_swan_state(type, x, top, h, st, time, facing);
    assert(st == ZS_WALK);     /* Normal same-character art is resident in the old pack. */
    displayed = -1;
    g_zs_pose_complete = 1;
    ++serial;
    return 1;
}
"""
probe += function(sprite, "static int zs_dolphisn(")
probe += function(sprite, "static int draw_zombie_sprite_profiled(")
probe += r"""
static void reset(void) {
    zombie_sprite_reset_history();
    memset(pages, 0, sizeof pages);
    memset(queued, 0, sizeof queued);
    g_zs_entity = &tex; g_zs_slot = 0; g_zs_identity = 1;
}
static void draw(int frame, int expected) {
    const unsigned before = serial;
    int flight = zombie_sprite_has_swan_flight(0);
    assert(flight == zombie_sprite_has_swan_flight(0)); /* foot and body agree */
    draw_zombie_sprite_profiled(0, 0, flight ? 0 : -54, 179,
        flight ? ZS_SWAN_FLY : ZS_WALK, 0, (frame + 0.1f) / 12.0f, 0, 0, 0, 0, 0);
    assert(serial == before + 1 && displayed == expected);
}
static void missing(void) {
    for (int i = 0; i <= STRIP; ++i) if (queued[i]) {
        pages[i] = PNG_PAGE_ABSENT; queued[i] = 0;
    }
}
int main(void) {
    for (int warmed = 0; warmed < 2; ++warmed) {
        reset();
        if (warmed) pages[0] = PNG_PAGE_ABSENT;
        draw(8, -1);
        assert(queued[warmed ? STRIP : 0]);
        missing();
        draw(8, -1);
        missing();
        draw(8, -1);
        assert(swan_strip_state[0] == SWAN_MISSING);
        for (int i = 0; i < 19; ++i) draw(i, -1);
        for (int i = 0; i <= STRIP; ++i) assert(!queued[i]);
    }
    reset();
    draw(8, -1);       /* Pending is not a permanent absence. */
    pages[0] = PNG_PAGE_RESIDENT; queued[0] = 0;
    draw(8, 0);        /* Takeoff continues the walk clock, not necessarily frame 0. */
    assert(queued[2] && g_zvs_states[0].last_drawn.st == ZS_WALK);
    pages[2] = PNG_PAGE_RESIDENT; queued[2] = 0;
    draw(8, 8);
    float last = g_zvs_states[0].last_drawn.time;
    draw(15, 8);       /* Pending: prefer the previous flight pose. */
    missing();
    draw(15, 8);
    missing();
    draw(15, 8);       /* Confirmed gap does not replace history or other pages. */
    assert(g_zvs_states[0].last_drawn.time == last);
    pages[2] = PNG_PAGE_PENDING;
    draw(15, 0);       /* Previous flight page evicted, first flight page still resident. */
    assert(g_zvs_states[0].last_drawn.time == last);
    pages[2] = PNG_PAGE_RESIDENT;
    ++g_zs_identity;
    draw(15, 0);       /* A recycled slot cannot replay the old swan's pose. */
    assert(!g_zvs_states[0].last_drawn.valid);
    draw(10, 10);
    assert(g_zvs_states[0].last_drawn.identity == g_zs_identity);
    reset();
    for (int i = 0; i < STRIP; ++i) pages[i] = PNG_PAGE_RESIDENT;
    for (int i = 0; i < 19; ++i) draw(i, i);
    puts("PASS swan: old pack cold/warm, first/middle page, exact flight, history, eviction, reuse");
}
"""

with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "swan"
    subprocess.run([os.getenv("CC", "cc"), "-std=gnu11", "-O2", "-I", anim,
                    "-I", native / "pc/perf/platform/include", "-x", "c", "-",
                    anim / "animation_clip.c", "-lm", "-o", exe], input=probe,
                   text=True, check=True)
    subprocess.run([exe], check=True)
