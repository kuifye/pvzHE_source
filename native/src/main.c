#include "asset_path.h"
/*
 * PvZ 杂交版 / PS Vita —— 平台层主循环
 *
 * 这一层只做：vita2d 初始化、日志、时间步、把 update/draw 交给 app 层。
 * 玩法在 battle.c，界面在 scene_*.c，输入在 input.c，绘制原语在 render.c。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#ifdef PVZ_VITA_BUILD
#include <malloc.h>
#endif

#include <psp2/ctrl.h>
#include <psp2/display.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/power.h>

#include <vita2d.h>

#include "app.h"
#include "battle/battle_perf.h"
#include "battle/battle_wave_warm.h"
#include "input.h"
#include "render.h"
#include "scenes/scene.h"
#include "animation/zombie_sprite.h"
#include "animation/texture_retire.h"
#include "shared_texture.h"
#include "texture_memory.h"
#include "ui_shell_cache.h"
#include "gpu_arena.h"
#include "battle/battle_render_assets.h"
#include "battle/battle_render_background.h"
#include "animation/png_sprite_cache.h"
#include "animation/decoded_page_cache.h"
#include "rendering/png_decode_worker.h"
#include "animation/sprite_draw_stats.h"
#include "battle/battle_render.h"
#include "battle/battle_projectiles.h"

/* v395：newlib 堆默认固定 128MiB（在 MAIN 池内），系统剩余内存对 malloc
 * 不可见（perf 日志 scope=newlib_heap_not_kernel_free）。战斗末期堆见底：
 * decoded 页缓存堆内常驻 ~106MB + 战斗本体 ~27MB ≈ 128MiB，贴图页加载
 * 失败（植物隐形）、存档校验 malloc 失败（胜利流程白屏楔死）。
 * 扩到 192MiB；MAIN 池同步经 param.sfo ATTRIBUTE2=12 扩到 365MiB
 * （见 native/CMakeLists.txt 的 VITA_MKSFOEX_FLAGS）。 */
unsigned int _newlib_heap_size_user = 192 * 1024 * 1024;
#include "audio/audio.h"
#include "audio/audio_sfx.h"   /* vXXX：UI 点击反馈音 ButtonPress */

#include "asset_diagnostics.h"
static FILE *g_log = NULL;
static int g_perf_log_batch;

/* v392 日志总开关 -----------------------------------------------------------
 * 发布给玩家的构建把 PVZ_LOG_ENABLE 置 0（build.sh 加 -DPVZ_LOG_ENABLE=0）：
 * boot.log 不再打开，lg()/pvz_log_flow()/ws_lg() 因 !g_log 全部落到空操作，
 * 启动 I/O 归零。逃生门：无论编译期默认值如何，ux0:data/PVZH/debug_log.txt
 * 存在即强制开日志 —— 发布包也能现场取证，不用重刷 vpk。
 * 注意 scene_gallery/audio 的旁路诊断文件由 PVZ_NO_DIAGNOSTIC_FILES 单独
 * 管住（与既有约定一致），发布构建可一并传该宏。 */
#ifndef PVZ_LOG_ENABLE
#define PVZ_LOG_ENABLE 1 /* 调试期默认开；发布构建传 -DPVZ_LOG_ENABLE=0 */
#endif
#if !PVZ_LOG_ENABLE
static int g_log_enabled = 0;
#else
static int g_log_enabled = 1;
#endif

/* The Vita2D default per-frame vertex/command pool is only 1 MiB. A crowded
 * lawn draws hundreds of layered sprites and particles BEFORE the HUD, so
 * exhaustion can drop late UI primitives. This is temporary mapped USER RAM,
 * not the PNG texture cache or VRAM budget. Keep configurable for A/B tests. */
#ifndef PVZ_VITA2D_TEMP_POOL_BYTES
#define PVZ_VITA2D_TEMP_POOL_BYTES (6u * 1024u * 1024u)
#endif
/* Cache ceilings are demand-driven. GPU raises stay within its 198 MiB cap.
 * The GPU tier includes CDRAM and GPU-visible USER memory; CPU tier keeps
 * its independent 48 MiB free-memory admission reserve. The cap is a policy
 * ceiling, not a preallocation -- nothing is committed until a page loads. */
#ifndef PVZ_VITA_PNG_BUDGET_BYTES
#define PVZ_VITA_PNG_BUDGET_BYTES PNG_SPRITE_BUDGET_MAX_BYTES
#endif
#ifndef PVZ_VITA_DECODED_BUDGET_BYTES
#define PVZ_VITA_DECODED_BUDGET_BYTES (164ULL * 1024 * 1024)
#endif

/* 原版 TitleScreen：草铺开的长度控制草卷位置、转角及尺寸。加载期间仍在
 * 主线程创建 GPU 资源，进度按已完成的初始化步骤更新，不另开渲染线程。 */
static vita2d_texture *boot_bg, *boot_dirt, *boot_grass, *boot_roll;
static vita2d_font *boot_font;
static float boot_progress;
static uint64_t boot_last_draw;

void boot_loading_overlay(float progress, int complete) {
    if (progress < 0) progress = 0;
    if (progress > 1) progress = 1;
    const float sc = 544.0f / 600.0f, off = (960.0f - 800.0f * sc) * 0.5f;
    const float x = off + 239.5f * sc, y = 512.0f * sc;
    float width = 314.0f * progress, distance = width * 0.94f;
    if (boot_dirt) vita2d_draw_texture_scale(boot_dirt, x, y + 18.0f * sc, sc, sc);
    if (boot_grass && width > 0.0f)
        vita2d_draw_texture_part_scale(boot_grass, x, y, 0, 0, width, 33, sc, sc);
    if (boot_roll && progress < 1.0f) {
        float roll_scale = 1.0f - 0.5f * progress;
        float rx = x + (11.0f + distance) * sc;
        float ry = y + (-3.0f - 35.0f * roll_scale + 35.0f) * sc;
        vita2d_draw_texture_scale_rotate_hotspot(boot_roll, rx, ry,
            sc * roll_scale, sc * roll_scale, -distance * 6.28318530718f / 180.0f, 36.5f, 35.5f);
    }
    if (boot_font) {
        const char *label = complete ? "CLICK TO START" : "LOADING...";
        float size = 18.0f * sc;
        int w = vita2d_font_text_width(boot_font, size, label);
        vita2d_font_draw_text(boot_font, (int)(x + 321.0f * sc * 0.5f - w * 0.5f),
                              (int)(y + 50.0f * sc), RGBA8(250,220,51,255), size, label);
    }
}

static void boot_loading_draw(float progress, int force) {
    uint64_t now = sceKernelGetProcessTimeWide();
    if (!force && now - boot_last_draw < 25000) return;
    boot_last_draw = now;
    if (progress < 0) progress = 0;
    if (progress > 1) progress = 1;
    boot_progress = progress;
    vita2d_start_drawing();
    vita2d_clear_screen();
    if (boot_bg) vita2d_draw_texture_scale(boot_bg, 0, 0, 1.0f, 1.0f);
    boot_loading_overlay(progress, 0);
    vita2d_end_drawing();
    vita2d_swap_buffers();
    sceDisplayWaitVblankStart();
}

static void boot_loading_free(void) {
    vita2d_wait_rendering_done();
    if (boot_bg) {vita2d_free_texture(boot_bg);boot_bg=NULL;}
    if (boot_dirt) {vita2d_free_texture(boot_dirt);boot_dirt=NULL;}
    if (boot_grass) {vita2d_free_texture(boot_grass);boot_grass=NULL;}
    if (boot_roll) {vita2d_free_texture(boot_roll);boot_roll=NULL;}
    if (boot_font) {vita2d_free_font(boot_font);boot_font=NULL;}
    boot_release_art();
}

static void lg(const char *fmt, ...) {
	if (!g_log) return;
	va_list ap;
	va_start(ap, fmt);
	vfprintf(g_log, fmt, ap);
	va_end(ap);
	if(!g_perf_log_batch)fflush(g_log);
}

/* v391：胜利 -> 奖励页链路的逐步打点（排查「通关后白屏」）。
 * 白屏只有两种来源：战斗 ST_WIN 收尾的满白白幕、奖励页进场 1.8s 白闪；
 * 两条淡出都被 app_update/award_update 的 elapsed 驱动，一旦链路中途
 * 挂死（存档 I/O、场景切换资源加载），最后呈现帧就是满白。这条日志
 * 每次调用都强制 flush —— 白屏（挂死）状态下 ux0:data/PVZH/boot.log
 * 的最后一行 WIN_FLOW 就能钉死卡在哪一步。 */
void pvz_log_flow(const char *fmt, ...) {
	if (!g_log) return;
	fputs("WIN_FLOW ", g_log);
	va_list ap;
	va_start(ap, fmt);
	vfprintf(g_log, fmt, ap);
	va_end(ap);
	fputc('\n', g_log);
	fflush(g_log);
}

/* v362 启动预加载阶段机 ------------------------------------------------
 * 原来的顺序是「放完授权页 + 宝开 LOGO，再开始加载」，两段串行等。
 * 用户要求把预加载提前到 LOGO 出来的那一刻，所以这里把它拆成阶段机，
 * 在 LOGO 每帧的剩余时间里推进。
 *
 * 阶段顺序与原来完全一致：render 固定美术 → zsprite → app → audio。
 * 只是执行时机提前，初始化语义、日志行、进度百分比映射都没变。
 *
 * 每轮 slice 最多占 slice_us 微秒，但保证至少推进一项（step(1) 至少做
 * 一个精灵），否则超大的单张图会让循环永远原地踏步。所有步骤都在
 * vita2d_start_drawing() 之外执行，见 render.h 的分片加载约束。 */
enum { BOOT_PRE_RENDER = 0, BOOT_PRE_ZSPRITE, BOOT_PRE_APP, BOOT_PRE_AUDIO,
       BOOT_PRE_UI_SHELL, BOOT_PRE_DONE };
static int s_preload_stage = BOOT_PRE_RENDER;
/* v365：单张图的最长解码耗时。时间片只能在两张图之间切，所以这个值就是
 * 「掉帧上限」——写进 boot.log 供真机判断预算够不够，也能确认该图的量级。 */
static uint64_t s_preload_worst_us;

static void boot_preload_slice(uint64_t slice_us, int allow_heavy) {
	uint64_t start = sceKernelGetProcessTimeWide();
	for (;;) {
		switch (s_preload_stage) {
		case BOOT_PRE_RENDER: {
			/* v363：重图集（植物图集）只在画面静止窗口装 —— 淡入淡出时画面
			 * 在动，掉一帧看得出来；全亮段整屏静止，同一耗时不可见。
			 * BLOCKED = 只剩它们在等窗口，这时整帧让出，别空转吃预算。 */
			uint64_t item_start = sceKernelGetProcessTimeWide();
			int r = render_init_step_ex(1, NULL, allow_heavy);
			uint64_t item_us = sceKernelGetProcessTimeWide() - item_start;
			if (item_us > s_preload_worst_us) s_preload_worst_us = item_us;
			if (r == RENDER_INIT_DONE) { ++s_preload_stage; return; }
			if (r == RENDER_INIT_BLOCKED) return;
			/* 还有轻量项：时间片用完就交回主循环去画下一帧 LOGO。 */
			if (sceKernelGetProcessTimeWide() - start >= slice_us) return;
			break;
		}
		/* v365：后面三个阶段各自独占一次调用。原先它们在同一次 slice 里
		 * 连着跑（render 装完当帧就 init 精灵库、再进 app、再进 audio），
		 * 三件事叠成一帧，谁也不知道会不会撞上几十毫秒的尖峰。拆开之后
		 * 每个尖峰落在各自那一帧里，而且一定落在全亮段（静止画面）。 */
		case BOOT_PRE_ZSPRITE: {
			zsprite_init();
			int missing = 0;
			for (int i = 0; i < S_COUNT; i++)
				if (!render_sprite_is_deferred(i) && !spr(i)->tex) {
					missing++; lg("  MISSING sprite %d\n", i);
				}
			lg("[2] sprites loaded, missing=%d\n", missing);
			++s_preload_stage;
			return;
		}
		case BOOT_PRE_APP:
			app_init();
			++s_preload_stage;
			return;
		case BOOT_PRE_AUDIO:
			audio_init();
			/* 这一行原来在 audio_init 之后打，位置保持不变。 */
			lg("[3] app init, levels=%d unlocked=%d\n",
			   app_level_count(), app.max_unlocked);
			++s_preload_stage;
			return;
		/* v367：UI 壳进 RAM。这一步之后，主菜单 / 图鉴 / 商店 / 禅境 / 成就 /
		 * 档案 / 奖品页的固定图都不再当场解 PNG —— 进场景只做上传。
		 *
		 * 排在这里而不是 LOGO 段：LOGO 只有两个全亮窗口（合计不到 1 秒），
		 * 119 张装不下；标题页加载条本来就在显示「正在加载」，让进度条封顶
		 * 96% 等一会儿，比在 LOGO 里掉帧诚实。
		 *
		 * 单张解码不可中断，所以这里按张推进：一张一返回，由调用方的时间片
		 * 决定这一帧还要不要继续。 */
		case BOOT_PRE_UI_SHELL: {
			if (!ui_shell_preload_step()) {
				ui_shell_log_summary();
				/* 真机口径：store 少于 total 说明预算或空闲 RAM 在这之后就断掉了，
				 * 没装的条目会退回原来的按需装载，不会坏，但那份卡顿也回来了。 */
				lg("[v367] ui_shell store=%d/%d failed=%u skipped=%u ram_mb=%llu elapsed_ms=%llu\n",
				   ui_shell_preload_stored(), ui_shell_preload_count(),
				   ui_shell_preload_failed(), ui_shell_preload_skipped(),
				   ui_shell_preload_bytes() >> 20, ui_shell_preload_elapsed_ms());
				++s_preload_stage;
				return;
			}
			if (sceKernelGetProcessTimeWide() - start >= slice_us) return;
			break;
		}
		default:
			return;
		}
	}
}

/* v364 加载条演出 ------------------------------------------------------
 * 阶段机在 LOGO 那两页里就把 102 张装得差不多了，回到标题页时真实进度
 * 通常已经是 96%~100%。照实画出来就是「加载条一出现就快满」，看起来像
 * 根本没加载。维护者要的是完整的一段滚动表演，所以这里改成时间驱动：
 * 从 0 起按固定时长匀速走满，真实装载只当闸门 —— 没装完就压在 96%
 * （表示「快好了」），装完了才允许走到 100%。 */
#define BOOT_SWEEP_US 1500000ULL   /* 1.5 s 走满 0 → 100% */

/* v366：主菜单「浏览优先」的静默阈值。
 * 玩家在这里翻按钮时（冒险 / 小游戏 / 拼图 …）切高光本身不加载任何东西，
 * 唯一会打断手感的是同时进行的同步预热（菜单预热的前两步是整屏战斗背景）。
 * 只要最近 0.7 秒内有过方向/触屏输入，就把这些同步 PNG 全部推迟 ——
 * 0.7 秒足够覆盖「按一下、看一眼高光」的节奏，短于此的停顿不预热。 */
#define MENU_QUIET_US 700000ULL
static uint64_t boot_sweep_start;

static int boot_preload_done(void) { return s_preload_stage == BOOT_PRE_DONE; }

static float boot_sweep_progress(void) {
    /* 没装完时封顶 96%：演出可以先跑完，但不能谎称 100%。 */
    float cap = boot_preload_done() ? 1.0f : 0.96f;
    float t = (float)(sceKernelGetProcessTimeWide() - boot_sweep_start) / (float)BOOT_SWEEP_US;
    return t > cap ? cap : t;
}

/* Workset summaries may contain several lines; flush with the existing
 * periodic perf batch, never once per page/entity line. */
static void ws_lg(const char *fmt,...){if(!g_log)return;va_list ap;va_start(ap,fmt);vfprintf(g_log,fmt,ap);va_end(ap);}
static int ws_benchmark=-1,ws_benchmark_done,ws_parameters;static unsigned ws_benchmark_run,ws_capture_frames;
unsigned pvz_render_benchmark_frames(void){return ws_capture_frames;}
void pvz_render_benchmark_set_frames(unsigned frames){ws_capture_frames=frames;}
void pvz_render_benchmark_parameters(int open){ws_parameters=!!open;}
void pvz_render_benchmark_done(unsigned ticks){ws_benchmark_done=1;ws_lg("render_bench_done case=%c ticks=%u seed=0 rng=none\n",'A'+ws_benchmark,ticks);}
void pvz_log_render_benchmark(int scenario) {
    ws_benchmark=scenario;++ws_benchmark_run;ws_benchmark_done=0;
    /* v157：F/G 是 200/300 只极限档，与 D/E 的 100 只构成
     * 100/200/300 三档对照。与 scene_gallery.c 的 counts 必须同步。 */
    static const int counts[]={10,30,60,100,100,200,300};
    if(scenario>=0 && scenario<7) lg("render_bench case=%c entities=%d fixed_step_hz=60\n",'A'+scenario,counts[scenario]);
    else lg("render_bench exit\n");
}

/* Kernel-free baseline is measured before vita2d_init, not a claimed
 * process capacity. The residual includes engine allocations, CPU memory,
 * unobserved objects and any other changes in kernel free pools. */
static SceKernelFreeMemorySizeInfo memory_baseline;
static int memory_baseline_valid;
static void collect_scene_art(int scene,AssetMenuTextureStats *owned) {
    texture_ledger_scene_scope(scene==SCENE_SELECT?SCENE_MODES:
                               scene==SCENE_HELP?SCENE_OPTIONS:scene);
    switch(scene){
      case SCENE_MENU: asset_menu_texture_stats(owned);break;
      case SCENE_SHOP: shop_texture_stats(owned);break;
      case SCENE_PICK: pick_texture_stats(owned);break;
      case SCENE_AWARD: award_texture_stats(owned);break;
      case SCENE_ZEN: zen_texture_stats(owned);break;
      case SCENE_PROFILES: profiles_texture_stats(owned);break;
      case SCENE_MODES: case SCENE_SELECT: mode_ui_texture_stats(owned);break;
      case SCENE_ALMANAC: almanac_texture_stats(owned);break;
      case SCENE_ACHIEVEMENTS: achievements_texture_stats(owned);break;
      case SCENE_OPTIONS: case SCENE_HELP: settings_texture_stats(owned);break;
      case SCENE_BATTLE:
        battle_render_assets_texture_stats(owned);
        battle_render_background_texture_stats(owned);break;
      default:break;
    }
    texture_ledger_scene_scope(-1);
}
static void log_memory_ledger(const char *phase,int scene) {
 if(!g_log)return;
 /* Mark all currently held module resources, not just the visible scene.
  * Shared IDs already have explicit owners and retain a single ledger entry. */
 RenderTextureStats global={0};render_texture_stats(&global);
 for(int i=0;i<SCENE_COUNT;i++){
    AssetMenuTextureStats s={0};collect_scene_art(i,&s);
 }
 SceKernelFreeMemorySizeInfo m={0};m.size=sizeof(m);
 int valid=sceKernelGetFreeMemorySize(&m)>=0;
 TextureLedgerSnapshot l;texture_ledger_snapshot(&l);
 DecodedPageStats cpu={0};decoded_page_cache_stats(&cpu);
 long long cdelta=valid&&memory_baseline_valid?(long long)memory_baseline.size_cdram-m.size_cdram:0;
 long long udelta=valid&&memory_baseline_valid?(long long)memory_baseline.size_user-m.size_user:0;
 lg("MEMORY_LEDGER phase=%s scene=%d level=%d kernel_valid=%d baseline_valid=%d cdram_free=%lld user_free=%lld phycont_free=%lld confirmed_cdram=%llu confirmed_user_gpu=%llu estimated_bytes=%llu textures=%u estimated_count=%u fonts=%u cpu_cache_bytes=%llu delta_cdram=%lld delta_user=%lld residual_cdram_vs_baseline=%lld residual_user_vs_baseline=%lld overflow=%u unobserved_frees=%u\n",
    phase,scene,app.level_index,valid,memory_baseline_valid,
    valid?(long long)m.size_cdram:-1,valid?(long long)m.size_user:-1,
    valid?(long long)m.size_phycont:-1,l.total.cdram,l.total.user_gpu,
    l.total.estimated_bytes,l.total.textures,l.total.estimated_count,l.fonts,
    cpu.bytes,cdelta,udelta,cdelta-(long long)l.total.cdram,
    udelta-(long long)l.total.user_gpu,l.overflow,l.unobserved_frees);
 static const char *const kinds[]={"factory","asset","global","menu","shared",
      "animation","boot","scene","retiring"};
 for(unsigned i=0;i<TEX_LEDGER_KIND_COUNT;i++){
  const TextureLedgerGroup *g=&l.kind[i];
  if(g->textures)lg("MEMORY_LEDGER_GROUP phase=%s scene=%d owner=%s textures=%u cdram=%llu user_gpu=%llu estimated_bytes=%llu\n",
      phase,scene,kinds[i],g->textures,g->cdram,g->user_gpu,g->estimated_bytes);
 }
 for(unsigned i=0;i<TEX_LEDGER_SCENE_COUNT;i++)if(l.scene[i].textures){
  const TextureLedgerGroup *g=&l.scene[i];
  lg("MEMORY_LEDGER_SCENE phase=%s scene=%d owner_scene=%u textures=%u cdram=%llu user_gpu=%llu estimated_bytes=%llu\n",
      phase,scene,i,g->textures,g->cdram,g->user_gpu,g->estimated_bytes);
 }
 gpu_arena_log(lg,phase,scene);
}
/* Actual scene transition memory snapshots complement the per-resource
 * ownership ledger. Kernel free counts include GXM, framebuffer and any
 * untracked allocation, so do not subtract a fabricated category. */
void pvz_log_scene_memory_event(const char *phase,int scene) {
 if(!g_log)return;
 SceKernelFreeMemorySizeInfo m={0};m.size=sizeof(m);
 int valid=sceKernelGetFreeMemorySize(&m)>=0;
 AssetMenuTextureStats owned={0};
 collect_scene_art(scene,&owned);
 lg("SCENE_MEMORY_EVENT phase=%s scene=%d cdram_free=%d user_free=%d kernel_valid=%d tracked_scene_cdram=%llu tracked_scene_user_gpu=%llu tracked_scene_textures=%u estimated=%u\n",
   phase,scene,valid?(int)m.size_cdram:-1,valid?(int)m.size_user:-1,valid,
   owned.cdram_bytes,owned.other_gpu_bytes,owned.textures,owned.estimated);
 SharedTextureStats unique={0};shared_texture_stats(&unique);
 TextureRetireStats retiring={0};texture_retire_stats(&retiring);
 lg("SCENE_RESOURCE_LEDGER phase=%s scene=%d shared_unique_textures=%u shared_refs=%u shared_cdram_bytes=%llu shared_user_gpu_bytes=%llu shared_estimated=%u pending_retire_bytes=%llu retired_queue_full=%u\n",
    phase,scene,unique.live_textures,unique.active_refs,
    unique.cdram_bytes,unique.user_gpu_bytes,
    unique.estimated_allocations,texture_retire_pending_bytes(),
    retiring.queue_full);
 log_memory_ledger(phase,scene);
}

/* One diagnostic line per staged asset: never called by the draw pass. */
void pvz_log_adventure_prewarm(unsigned step,unsigned long long elapsed_us,
                              int target_index,int map_sprite) {
 lg("ADVENTURE_PREWARM step=%u elapsed_us=%llu target=%d bg_sprite=%d\n",
    step,elapsed_us,target_index,map_sprite);
}

void pvz_log_adventure_prewarm_skip(unsigned step,
                                    unsigned cdram_free,unsigned user_free) {
 lg("ADVENTURE_PREWARM_SKIP step=%u reason=memory_reserve cdram_free=%u user_free=%u\n",
    step,cdram_free,user_free);
}

/* Capture the transition even if entering a scene crashes before the next tick. */
void pvz_log_scene_transition(int scene, int completed) {
 lg("scene %d %s\n",scene,completed?"entered":"entering");
 if(!completed||!g_log)return;
 /* Snapshot on actual scene entry, not the first frame. The categories are
  * tracked allocations; CDRAM free includes all of Vita2D/GXM and any other
  * untracked consumers, so do NOT subtract to fabricate an exact remainder. */
 SceKernelFreeMemorySizeInfo m={0};m.size=sizeof(m);
 int valid=sceKernelGetFreeMemorySize(&m)>=0;
 AssetMenuTextureStats menu={0};asset_menu_texture_stats(&menu);
 RenderTextureStats global={0};render_texture_stats(&global);
 PngSpriteCacheStats anim={0};png_sprite_cache_metrics(&anim);
 lg("SCENE_MEMORY scene=%d cdram_free=%d user_free=%d phycont_free=%d kernel_valid=%d global_cdram=%llu global_user_gpu=%llu global_textures=%u menu_cdram=%llu menu_user_gpu=%llu menu_textures=%u animation_cdram=%llu animation_user_gpu=%llu animation_bytes=%llu note=tracked_categories_not_process_total\n",
  scene,valid?m.size_cdram:-1,valid?m.size_user:-1,valid?m.size_phycont:-1,valid,
  global.cdram_bytes,global.other_gpu_bytes,global.textures,
  menu.cdram_bytes,menu.other_gpu_bytes,menu.textures,
  anim.cdram_bytes,anim.other_gpu_bytes,anim.resident_bytes);
 log_memory_ledger("entered",scene);
 static int first_menu=1;
 if(scene==SCENE_MENU&&first_menu) {
  first_menu=0;
  if(g_log){ /* v392：总开关关闭时 g_log 为 NULL，报告与 flush 都跳过 */
   render_texture_report(g_log,20);
   asset_menu_texture_report(g_log,20);
   fflush(g_log);
  }
 }
}

int main(void) {
	sceIoMkdir("ux0:data", 0777);
	sceIoMkdir("ux0:data/PVZH", 0777);
	/* v392 逃生门：玩家版默认关日志，放一个 debug_log.txt 即恢复全量 */
	if (!g_log_enabled) {
		SceUID dbg = sceIoOpen("ux0:data/PVZH/debug_log.txt", SCE_O_RDONLY, 0);
		if (dbg >= 0) { sceIoClose(dbg); g_log_enabled = 1; }
	}
#ifndef PVZ_NO_DIAGNOSTIC_FILES
	if (g_log_enabled) {
		g_log = fopen("ux0:data/PVZH/boot.log", "w");
		if(g_log)setvbuf(g_log,NULL,_IOFBF,8192);
	}
#endif
    asset_diag_init();
	lg("[0] boot\n");
    lg("render_memory_revision=%s\n",PVZ_OPTIMIZATION_REVISION);

	scePowerSetArmClockFrequency(444);
	scePowerSetBusClockFrequency(222);

    memory_baseline.size=sizeof(memory_baseline);
    memory_baseline_valid=sceKernelGetFreeMemorySize(&memory_baseline)>=0;
    log_memory_ledger("pre_vita2d",-1);
	/* Reserve enough per-frame geometry for high-density battles + late HUD. */
	vita2d_init_advanced(PVZ_VITA2D_TEMP_POOL_BYTES);
    gpu_arena_configure(lg);
    log_memory_ledger("post_vita2d",-1);
    texture_memory_probe_granularity(lg);
	vita2d_set_clear_color(RGBA8(12, 12, 12, 255));
	lg("[1] vita2d init ok\n");

    boot_bg = asset_load_png("app0:assets/game/boot/title_screen.png");
    boot_dirt = asset_load_png("app0:assets/game/loading/dirt.png");
    boot_grass = asset_load_png("app0:assets/game/loading/grass.png");
    boot_roll = asset_load_png("app0:assets/game/loading/roll.png");
    texture_ledger_observe(boot_bg,TEX_LEDGER_BOOT);
    texture_ledger_observe(boot_dirt,TEX_LEDGER_BOOT);
    texture_ledger_observe(boot_grass,TEX_LEDGER_BOOT);
    texture_ledger_observe(boot_roll,TEX_LEDGER_BOOT);
    boot_font = asset_load_font("app0:assets/comicbd.ttf");
    input_init();
    boot_init();
    /* High-density ceilings: 268 MiB GPU-mapped animation pages (CDRAM +
     * GPU-visible USER RAM) and 164 MiB decoded CPU backing. Neither is
     * preallocated; the CPU tier keeps its 48 MiB free-RAM reserve.
     * cache_gpu_mb.txt still allows 96/104/178/198/218/238/268 MiB GPU A/B
     * without a rebuild; 268 MiB is the new default (v376 +20、v388 再 +20、v390 再 +30).
     *
     * v362：这一段从 render_init 之后提到了 LOGO 之前。依赖关系没变 ——
     * png_sprite_cache_set_budget() 只写 g_budget_bytes，png_sprite_cache_init()
     * 不会清零它（原来的顺序本来就是「先设预算、再 init」），而且此刻
     * resident_bytes 与 retire pending 都还是 0，守卫条件成立。 */
    unsigned gpu_animation_budget_mib =
        (unsigned)(PVZ_VITA_PNG_BUDGET_BYTES >> 20);
    { FILE *cfg=fopen("ux0:data/PVZH/cache_gpu_mb.txt","rb");
      if(cfg){
        char line[16]={0};
        if(fgets(line,sizeof(line),cfg)){
          unsigned configured=0;char trailing=0;
          if(sscanf(line,"%u %c",&configured,&trailing)==1 &&
             (configured==96u || configured==104u || configured==178u ||
              configured==198u || configured==218u || configured==238u ||
              configured==268u))
            gpu_animation_budget_mib=configured;
        }
        fclose(cfg);
      }
    }
    int gpu_budget_applied=png_sprite_cache_set_budget(
        (unsigned long long)gpu_animation_budget_mib*1024ULL*1024ULL);
    decoded_page_cache_budget(PVZ_VITA_DECODED_BUDGET_BYTES);
    lg("CACHE_BUDGET requested_gpu_mib=%u applied=%d actual_gpu_bytes=%llu cpu_bytes=%llu\n",
       gpu_animation_budget_mib,gpu_budget_applied,
       png_sprite_cache_get_budget(),decoded_page_cache_get_budget());

    /* v362：预加载从 LOGO 出来的第一帧就开始。begin 只装字体与精灵表，
     * 真正的 102 张固定美术在下面每帧的时间片里装。 */
    render_init_begin();
    ui_shell_preload_begin();
    /* 播放授权页与宝开 LOGO（各 1.8 秒），同时把固定美术装进来。
     * 以原来串行时序看，加载被整体前移了约 3.6 秒的展示时间。 */
    uint64_t intro_start = sceKernelGetProcessTimeWide();
    uint64_t intro_prev = intro_start;
    while (!boot_title_ready()) {
        uint64_t now = sceKernelGetProcessTimeWide();
        float dt = (float)(now - intro_prev) / 1000000.0f;
        intro_prev = now;
        if (dt > 0.1f) dt = 0.1f;
        input_update(dt);
        boot_update(dt);
        /* v365「LOGO 不卡优先」：装载只在全亮段做，淡入淡出一张都不装。
         *
         * 原因：时间片只能在两张图之间切，单张解码**不可中断**。只要某张图
         * 本身耗时超过一帧预算（16.7ms），那一帧就必掉 —— 6ms 预算对它无效，
         * 这就是「有时候有点卡」的来源。淡入淡出时画面亮度在变，掉帧一眼看
         * 得出来；全亮段整屏静止，同样的耗时完全不可见。所以这里宁可少装
         * 一点，也要把过场做干净（装不完的留给标题页加载条，那里本来就在
         * 显示"正在加载"）。
         *
         * 全亮段末尾留余量：重图集单张上百毫秒，必须留够，否则最后一张会在
         * 窗口边界起跑、直接拖进淡出段。
         * 调用必须在 start_drawing 之前 —— 纹理创建不能与绘制帧交错提交。 */
        {
            uint64_t slice_us = 0;
            if (boot_static_window()) {
                uint64_t left_us =
                    (uint64_t)(boot_static_window_remaining() * 1000000.0f);
                /* 重图集未装 → 留 300ms；只剩轻量项 → 80ms 足够。 */
                uint64_t tail_us = render_init_heavy_pending() ? 300000ULL : 80000ULL;
                if (left_us > tail_us) {
                    slice_us = left_us - tail_us;
                    /* 单帧最多占一帧的时长（16ms）。全亮段整屏静止，掉到
                     * 40 来帧也看不出来；但进程不能整秒僵住 —— 淡出计时靠
                     * 墙钟推进，卡太久会把淡出整段吞掉。 */
                    if (slice_us > 16000ULL) slice_us = 16000ULL;
                }
            }
            if (slice_us) boot_preload_slice(slice_us, 1);
        }
        vita2d_start_drawing();
        vita2d_clear_screen();
        boot_draw();
        vita2d_end_drawing();
        vita2d_swap_buffers();
        sceDisplayWaitVblankStart();
    }
    /* 真机唯一可观测点：这两页到底装完了多少。worst_item_ms 是单张最长解码
     * 耗时 —— 它就是掉帧上限（时间片切不开单张图）。如果经常停在 8x/102，
     * 说明全亮段的总预算不够，装不完的部分会顺延到标题页加载条。 */
    lg("[1.5] intro done stage=%d render=%d/%d worst_item_ms=%llu elapsed_ms=%llu\n",
       s_preload_stage, render_init_done_count(), render_init_total(),
       (unsigned long long)(s_preload_worst_us / 1000ULL),
       (unsigned long long)((sceKernelGetProcessTimeWide() - intro_start) / 1000ULL));
    /* 标题页：加载条从 0 开始走完整段演出（见 boot_sweep_progress）。
     * 真实装载在这 1.5 秒里继续收尾，进度只当闸门，不再直接上屏。 */
    boot_sweep_start = sceKernelGetProcessTimeWide();
    boot_loading_draw(0.0f, 1);
    while (!boot_preload_done() || boot_sweep_progress() < 1.0f) {
        if (!boot_preload_done()) {
            /* 收尾阶段无条件放行重图集：这时标题页已经出来（画面静止），
             * 而且 s_t 在这里不推进，不能用 boot_static_window() 判，否则死等。 */
            boot_preload_slice(20000ULL, 1);
        } else {
            /* 只剩演出：顺手把选卡期要用的页预取掉，再让出 CPU，
             * 别在 25 ms 重绘间隔里空转。 */
            if (png_sprite_cache_pending_requests()) png_sprite_cache_prepare_budget(2000);
            sceKernelDelayThread(2000);
        }
        /* force=1：演出期间逐帧重画。boot_loading_draw 默认 25 ms 节流是给
         * 真实装载用的（本来就没那么快），套在匀速演出上会看出台阶。 */
        boot_loading_draw(boot_sweep_progress(), 1);
    }

	app_goto(SCENE_MENU);
	lg("[4] scene -> MENU\n");
    /* menu_enter owns the first visible screen. Optional shop, almanac and
     * next-level pages share the paced idle scheduler below, not a boot drain. */
    /* 加载已结束后把草卷平滑收至终点；这段只补足画面，不冒充磁盘进度。 */
    uint64_t finish_start = sceKernelGetProcessTimeWide();
    float finish_from = boot_progress;
    do {
        /* The selector hand already requested its pages. Use spare time in
         * the existing closing animation, with no extra drain at the end. */
        if (sceKernelGetProcessTimeWide() - finish_start < 300000ULL &&
            png_sprite_cache_pending_requests()) png_sprite_cache_prepare_budget(2000);
        float t = (float)(sceKernelGetProcessTimeWide() - finish_start) / 350000.0f;
        if (t > 1.0f) t = 1.0f;
        boot_loading_draw(finish_from + (1.0f - finish_from) * t, 1);
    } while (boot_progress < 1.0f);
	boot_loading_finished();
	int boot_assets_released = 0;

	uint64_t prev_us = sceKernelGetProcessTimeWide();
#if PVZ_PERF_STATS
#define PERF_NOW() sceKernelGetProcessTimeWide()
#else
#define PERF_NOW() 0ULL
#endif
    png_sprite_cache_workset_logger(ws_lg);
    png_sprite_cache_workset_correctness(sprite_draw_stats_lifetime,zombie_sprite_state_failures);
    png_sprite_cache_workset_profiling(sprite_profile_reset,sprite_profile_report);
    /* Cold-start A/B choice, no texture format or budget change. */
    int forecast_enabled = 1;
    WaveWarmPlan forecast = {0};
    FILE *policy = fopen("ux0:data/PVZH/cache_policy.txt","rb");
    if (policy) {
        char mode[32]={0};
        fgets(mode,sizeof(mode),policy);
        fclose(policy);
        png_sprite_cache_set_policy(!strncmp(mode,"dynamic",7));
        png_sprite_cache_set_lookahead(strstr(mode,"prefetch")!=NULL);
        png_sprite_cache_set_warm(strstr(mode,"warm")!=NULL);
        ws_capture_frames=strstr(mode,"fixed")?3600u:0u;
        /* Explicit cold A/B runs must stay cold. */
        forecast_enabled = png_sprite_cache_warm() && png_sprite_cache_lookahead() &&
                           png_sprite_cache_policy();
    }
    lg("cache_policy=%s workset_diagnostics=%d gpu_budget_bytes=%llu cpu_backing_budget_bytes=%llu\n",png_sprite_cache_policy()?"dynamic":"lru",PVZ_PERF_STATS,png_sprite_cache_get_budget(),decoded_page_cache_get_budget());
	int log_tick = 0;
    int stable_scene=-1,stable_level=-1;
    unsigned stable_frames=0;
    unsigned zero_prepare_frames=0;
    uint64_t next_ui_prewarm = 0;
    int ui_prewarm_scene = -1;

    /* v366 浏览优先：最近一次方向/触屏输入的时刻 + 静默阈值。
     * 菜单静默不足 MENU_QUIET_US 时不起任何同步 PNG（见 ui_prewarm 段）。 */
    uint64_t last_input_us = sceKernelGetProcessTimeWide();
    int nav_busy = 0;
    unsigned long long fixed_load_max_us=0;
    unsigned fixed_budget_exhausted=0;
	uint64_t stats_start=prev_us, work_total=0, work_max=0, gpu_wait_total=0, gpu_wait_max=0;
    uint64_t update_total=0,update_max=0,prepare_total=0,prepare_max=0,draw_total=0,draw_max=0;
    uint64_t interval_max=0,swap_total=0,swap_max=0,worst_update=0,worst_prepare=0,worst_draw=0,worst_retire=0,worst_swap=0;
    unsigned interval_over20=0,interval_over33=0,interval_over50=0,interval_over100=0,interval_over250=0;
    int worst_scene=0;
#if PVZ_PERF_STATS
    /* Half-millisecond histogram, 0..255.5ms plus a saturating >=256ms bin.
     * Derives P50/P95/P99 without storing per-frame samples on the Vita heap. */
    unsigned frame_interval_bins[513] = {0};
    unsigned int temp_pool_min_free = PVZ_VITA2D_TEMP_POOL_BYTES;
    unsigned int temp_pool_low_frames = 0;
#endif

	while (app.scene != SCENE_COUNT) {
		uint64_t now = sceKernelGetProcessTimeWide();
		uint64_t work_start=now;
        uint64_t interval=now-prev_us;
        png_sprite_cache_workset_interval_profiled(interval,sprite_profile_previous_frame());
        sprite_profile_begin_frame();
        if(PVZ_PERF_STATS){
#if PVZ_PERF_STATS
            unsigned bucket = interval >= 256000ULL ? 512u : (unsigned)(interval / 500ULL);
            ++frame_interval_bins[bucket];
#endif
            if(interval>interval_max)interval_max=interval;
            interval_over20+=interval>20000;interval_over33+=interval>33333;
            interval_over50+=interval>50000;interval_over100+=interval>100000;interval_over250+=interval>250000;
        }
		float dt = (float)interval / 1000000.0f;
		prev_us = now;
		if (dt > 0.1f) dt = 0.1f;

        uint64_t phase_start=PERF_NOW();
		input_update(dt);
		/* v225：所有 UI 场景的点击反馈音。战斗/禅境内的点击属于 gameplay 交互
		 * （种植、收阳光、浇水已有各自音效），不在此叠加；主菜单走
		 * scene_menu.c::menu_activate() 自己的统一入口（13 个按钮都过它，
		 * 点空白处不会误响），所以这里也排除 SCENE_MENU，避免一次点击响两声。
		 *
		 * 三条要点（用户 2026-11-12 报「主菜单按钮点了没有按钮声音」）：
		 *  ① 触摸 inp.tap **和手柄确认 CROSS** 都算点击。旧逻辑只认 inp.tap，
		 *     用 × 焦点选中菜单项时一声都没有。
		 *  ② 用 audio_sfx_play_carry：app_goto() 末尾会 audio_sfx_stop_all()，
		 *     普通音效刚入队、还没被混音线程消费就被同一帧清空 —— 这正是
		 *     「点按钮进子场景没声音」的根因。carry 的声部与命令不被 stop_all
		 *     掐掉，能跨场景把这一声 0.73s 响完。v97 商店开合声早就踩过
		 *     同一个坑（那里的注释写着「必须放在 stop_all 之后」）。
		 *  ③ 同名同帧重复入队由 audio_sfx 的 50ms cooldown 去重，
		 *     inp.tap 与 CROSS 同一帧同时成立也只会响一声。 */
		if ((inp.tap || (inp.pressed & SCE_CTRL_CROSS)) &&
		    app.scene != SCENE_BATTLE && app.scene != SCENE_ZEN &&
		    app.scene != SCENE_MENU)
			audio_sfx_play_carry("ButtonPress");
        asset_png_begin_frame();
		app_update(dt);
        /* Adventure prewarm and scene-entry PNG work happened inside update. */
        unsigned long long update_asset_us=asset_png_frame_load_us();
        unsigned long long fixed_prepare_started=sceKernelGetProcessTimeWide();
        /* Fixed battle art must be loaded before the GPU drawing pass.
         * Direct checkpoint entry and the pick preview use the same path. */
        if (app.scene == SCENE_BATTLE || app.scene == SCENE_PICK)
            battle_render_prepare_resources(app_level());
        /* Scene art is prepared after update, never by draw submissions. */
        if (app.scene == SCENE_SELECT) select_prepare_resources();
        if (app.scene == SCENE_MODES) modes_prepare_resources();
        if (app.scene == SCENE_SHOP) shop_prepare_draw_resources();
        if (app.scene == SCENE_ZEN) zen_prepare_draw_resources();
        /* Optional fixed-art work shares the animation prepare window. */
        if(update_asset_us+sceKernelGetProcessTimeWide()-fixed_prepare_started<3000ULL)
            render_prepare_deferred();
        /* Optional UI PNGs share one turn. Give scene transitions, input and
         * slow frames breathing room before starting another synchronous PNG.
         *
         * v366：**浏览优先**。玩家按着方向键 / 拨着摇杆翻菜单时，一帧同步 PNG
         * 都不许起 —— 主菜单切高光只是换纹理指针，本身零成本，唯一会让它
         * 「偶尔卡一下」的就是这段并行预热（前两步是整屏战斗背景，几十毫秒）。
         * 所以：只要有方向输入，静默计时归零；静默不足 MENU_QUIET_US 一律不预热。
         * 代价是「一直不停按」时预热不推进，装不进去的部分留给点冒险后的
         * 4.5 秒手部动画 —— 那段本来就在等，没有手感问题。 */
        nav_busy = (inp.held & (SCE_CTRL_UP | SCE_CTRL_DOWN |
                                SCE_CTRL_LEFT | SCE_CTRL_RIGHT)) != 0 ||
                   input_axis_x() != 0.0f || input_axis_y() != 0.0f;
        if (nav_busy || inp.pressed || inp.tap || inp.touch_down) last_input_us = now;
        int menu_quiet = (now - last_input_us) >= MENU_QUIET_US;
        /* 只改主菜单的手感：其它场景的预热节奏保持原样（选卡页要靠它铺卡面，
         * 一律压静默反而会饿死）。 */
        int quiet_ok = (app.scene != SCENE_MENU) || menu_quiet;
        if (ui_prewarm_scene != app.scene || inp.pressed || inp.tap || inp.touch_down ||
            nav_busy || interval > 40000ULL) {
            ui_prewarm_scene = app.scene;
            next_ui_prewarm = now + 180000ULL;
        }
        int ui_prewarm_loaded = 0;
        /* v367：商店 / 图鉴不再在菜单里盲轮转预热。
         * 它们的固定 UI 已经在启动阶段解进 RAM（ui_shell_cache.c），进场景
         * 只是上传。这里只剩「冒险目标关」的战斗美术：背景与僵尸预览页是
         * 关卡数据相关的动态资源，进不了 UI 壳清单，只能点冒险之后装 ——
         * 而那段正好有 4.5 秒手部动画在等。 */
        int warm_hand = app.scene == SCENE_MENU && menu_adventure_hand_held();
        int warm_adventure = app.scene == SCENE_MENU && menu_can_prewarm();
        if ((warm_adventure || warm_hand) && !boot_active() && now >= next_ui_prewarm &&
            !png_sprite_cache_pending_requests() && (warm_hand || quiet_ok) &&
            sceKernelGetProcessTimeWide() - work_start < 3000ULL) {
            uint64_t warm_started = sceKernelGetProcessTimeWide();
            ui_prewarm_loaded = menu_prewarm_adventure();
            uint64_t warm_finished = sceKernelGetProcessTimeWide();
            /* v366：冷却时间跟「这一步实际花了多久」成正比，不再只有两档。
             * 一张整屏背景 60ms 就换来 400ms 静默，避免「50ms 一次、连打
             * 三下」——那种节奏在菜单里就是一串可感的顿挫。 */
            uint64_t spent = warm_finished - warm_started;
            uint64_t cooldown = spent > 5000ULL ? spent * 6ULL : 50000ULL;
            if (cooldown > 800000ULL) cooldown = 800000ULL;
            next_ui_prewarm = warm_finished + cooldown;
        }

        unsigned long long fixed_prepare_us=update_asset_us+sceKernelGetProcessTimeWide()-fixed_prepare_started;
        if(fixed_prepare_us>fixed_load_max_us)fixed_load_max_us=fixed_prepare_us;
        if(fixed_prepare_us>=5000ULL)++fixed_budget_exhausted;
        if (!boot_assets_released && !boot_active()) {
            boot_loading_free();
            boot_assets_released = 1;
            log_memory_ledger("boot_released",app.scene);
        }
        uint64_t phase_us=PERF_NOW()-phase_start;
        uint64_t frame_update=phase_us;
        update_total+=phase_us; if(phase_us>update_max) update_max=phase_us;
		if (app.scene == SCENE_COUNT) break;

        {char load[96];if(battle_perf_active())snprintf(load,sizeof(load),"%s",battle_perf_label());else if(app.scene==SCENE_GALLERY&&ws_parameters)snprintf(load,sizeof(load),"render-parameters");else if(app.scene==SCENE_GALLERY&&ws_benchmark>=0)snprintf(load,sizeof(load),"render-bench-%c-run%u%s",'A'+ws_benchmark,ws_benchmark_run,ws_benchmark_done?"-paused":"");else snprintf(load,sizeof(load),"interactive");
         const char *level=(app.scene==SCENE_BATTLE||app.scene==SCENE_PICK)?app_level()->name:"-";
         png_sprite_cache_workset_logger(battle_perf_active()?battle_perf_log:ws_lg);
         png_sprite_cache_workset_group(app.scene,battle_perf_active()?"PERF_GRASS":level,load,battle_perf_active()?0x13579bdu:0);}
        phase_start=PERF_NOW();
        unsigned long long remaining=(ui_prewarm_loaded || fixed_prepare_us>=5000ULL)
            ? 0 : 5000ULL-fixed_prepare_us;
        /* v366：翻菜单时连「分片解码预算」也一起让掉 —— 那 5ms 投机解码
         * 本身就可能把一帧推过 16.7ms，正好压在玩家按方向键的那一刻。
         * 战斗内不动：那里由波次预热 / forecast 各自控预算。 */
        if (nav_busy && app.scene == SCENE_MENU) remaining = 0;
        if (app.scene != SCENE_BATTLE) forecast.initialized = 0;
        else if (forecast_enabled && g.state == ST_PLAY && remaining >= 3000ULL &&
                 !inp.pressed && !inp.tap && !inp.touch_down && interval <= 40000ULL &&
                 !png_sprite_cache_pending_requests() && png_sprite_cache_prefetch_room() &&
                 sceKernelGetProcessTimeWide() - work_start < 12000ULL) {
            WaveWarmPage page;
            if (wave_warm_next(&forecast, g_level, g.wave_idx, g.rows, g.t, g.wave_countdown, &page))
                zombie_sprite_prefetch_wave(page.type, page.water, page.flight);
        }
        /* Do not compound a costly scene load with a second expensive page.
         * If fixed work keeps exhausting the window, allow one demand page
         * every fourth such frame. Speculative work cannot consume that turn. */
        if(!remaining){
            if(++zero_prepare_frames>=4){remaining=1;zero_prepare_frames=0;}
        }else zero_prepare_frames=0;
        png_sprite_cache_prepare_budget(remaining);
        phase_us=PERF_NOW()-phase_start;
        uint64_t frame_prepare=phase_us;
        prepare_total+=phase_us; if(phase_us>prepare_max) prepare_max=phase_us;
        uint64_t retire_start=PERF_NOW();
        texture_retire_before_draw();
        uint64_t prepare_retire_us=PERF_NOW()-retire_start;
        phase_start=PERF_NOW();
        sprite_draw_stats_begin_frame();
        png_sprite_cache_begin_draw();
        asset_png_set_draw_phase(1);
        unsigned long long render_profile=sprite_profile_begin(SDS_PHASE_SCENE_DRAW);
        unsigned long long begin_profile=sprite_profile_begin(SDS_PHASE_FRAME_BEGIN);
		vita2d_start_drawing();
        sprite_profile_end(SDS_PHASE_FRAME_BEGIN,begin_profile);
		vita2d_clear_screen();
		app_draw();
#if PVZ_PERF_STATS
        /* After the entire scene (including battle HUD), before pool reset. */
        unsigned int pool_free = vita2d_pool_free_space();
        if (pool_free < temp_pool_min_free) temp_pool_min_free = pool_free;
        if (pool_free < 128u * 1024u) ++temp_pool_low_frames;
#endif
        unsigned long long end_profile=sprite_profile_begin(SDS_PHASE_FRAME_END);
		vita2d_end_drawing();
        asset_png_set_draw_phase(0);
        sprite_profile_end(SDS_PHASE_FRAME_END,end_profile);
		/* v229：驱动 PSV 原生系统键盘（SceImeDialog）。common dialog 必须
		 * 在 end_drawing() 之后、swap_buffers() 之前每帧调一次，由 vita2d
		 * 把 GXM render target 交给系统叠加绘制；放在 start/end_drawing()
		 * 之间会抢同一个 context，画面会闪。没有 dialog 时它是空操作。 */
		vita2d_common_dialog_update();
        sprite_profile_end(SDS_PHASE_SCENE_DRAW,render_profile);
        png_sprite_cache_end_draw();
        phase_us=PERF_NOW()-phase_start;
        uint64_t frame_draw=phase_us;
        draw_total+=phase_us; if(phase_us>draw_max) draw_max=phase_us;
        uint64_t wait_start=PERF_NOW();
		texture_retire_finish_frame();
        uint64_t wait_us=prepare_retire_us+(PERF_NOW()-wait_start);
        gpu_wait_total+=wait_us;
        if(wait_us>gpu_wait_max) gpu_wait_max=wait_us;
        uint64_t swap_start=PERF_NOW();
        unsigned long long swap_profile=sprite_profile_begin(SDS_PHASE_SWAP);
		vita2d_swap_buffers();
        sprite_profile_end(SDS_PHASE_SWAP,swap_profile);
        uint64_t swap_us=PERF_NOW()-swap_start;swap_total+=swap_us;if(swap_us>swap_max)swap_max=swap_us;
		battle_perf_frame(frame_update,frame_prepare,frame_draw,wait_us,swap_us);
		uint64_t work_us=sceKernelGetProcessTimeWide()-work_start;
		work_total+=work_us;
		if(work_us>work_max){work_max=work_us;worst_update=frame_update;worst_prepare=frame_prepare;
            worst_draw=frame_draw;worst_retire=wait_us;worst_swap=swap_us;worst_scene=app.scene;}
        unsigned long long vblank_profile=sprite_profile_begin(SDS_PHASE_VBLANK);
		sceDisplayWaitVblankStart();
        sprite_profile_end(SDS_PHASE_VBLANK,vblank_profile);
        sprite_profile_end_frame();
        asset_diag_poll();
        if(boot_assets_released&&!battle_perf_active()){
            if(stable_scene!=app.scene||stable_level!=app.level_index){
                stable_scene=app.scene;stable_level=app.level_index;stable_frames=0;
            }
            if(stable_frames<30&&++stable_frames==30)
                log_memory_ledger("steady30",app.scene);
        }

		if (PVZ_PERF_STATS && ++log_tick && now-stats_start>=2000000ULL) {
            g_perf_log_batch=1;
			uint64_t stamp=sceKernelGetProcessTimeWide(), span=stamp-stats_start;
			unsigned png_loads=0,png_fail=0;
			zsprite_png_cache_stats(&png_loads,&png_fail);
			lg("  perf frames=%d span_ms=%llu work_avg_us=%llu work_max_us=%llu png_load=%u png_fail=%u\n",
			   log_tick,(unsigned long long)(span/1000),
			   (unsigned long long)(work_total/log_tick),(unsigned long long)work_max,
			   png_loads,png_fail);
            BattleProjectileIndexStats projectile_stats = {0};
            battle_projectiles_index_stats(&projectile_stats);
            lg("  projectile_index indexed_queries=%llu fallback_queries=%llu rebuilds=%llu membership_checks=%llu membership_updates=%llu\n",
               (unsigned long long)projectile_stats.indexed_queries,
               (unsigned long long)projectile_stats.fallback_queries,
               (unsigned long long)projectile_stats.rebuilds,
               (unsigned long long)projectile_stats.membership_checks,
               (unsigned long long)projectile_stats.membership_updates);
            lg("  phases update_avg_us=%llu update_max_us=%llu prepare_avg_us=%llu prepare_max_us=%llu draw_submit_avg_us=%llu draw_submit_max_us=%llu\n",
               (unsigned long long)(update_total/log_tick),(unsigned long long)update_max,
               (unsigned long long)(prepare_total/log_tick),(unsigned long long)prepare_max,
               (unsigned long long)(draw_total/log_tick),(unsigned long long)draw_max);
#if PVZ_PERF_STATS
            lg("  vita2d_temp_pool capacity_bytes=%u min_free_after_draw_bytes=%u below_128k_frames=%u sampled_frames=%d\n",
                PVZ_VITA2D_TEMP_POOL_BYTES, temp_pool_min_free,
                temp_pool_low_frames, log_tick);
            temp_pool_min_free = PVZ_VITA2D_TEMP_POOL_BYTES;
            temp_pool_low_frames = 0;
#endif
            lg("  frame_intervals max_us=%llu over20ms=%u over33ms=%u over50ms=%u over100ms=%u over250ms=%u swap_total_us=%llu swap_max_us=%llu\n",
               interval_max,interval_over20,interval_over33,interval_over50,interval_over100,interval_over250,swap_total,swap_max);
            lg("  worst_work scene=%d update_us=%llu prepare_us=%llu draw_submit_us=%llu retire_us=%llu swap_us=%llu\n",
               worst_scene,worst_update,worst_prepare,worst_draw,worst_retire,worst_swap);
#if PVZ_PERF_STATS
            {
                unsigned cumul = 0, p50 = 0, p95 = 0, p99 = 0, found = 0;
                unsigned t50 = ((unsigned)log_tick + 1u) / 2u;
                unsigned t95 = ((unsigned)log_tick * 95u + 99u) / 100u;
                unsigned t99 = ((unsigned)log_tick * 99u + 99u) / 100u;
                for (unsigned b = 0; b <= 512u; ++b) {
                    cumul += frame_interval_bins[b];
                    if (!(found & 1u) && cumul >= t50) { p50 = b * 500u; found |= 1u; }
                    if (!(found & 2u) && cumul >= t95) { p95 = b * 500u; found |= 2u; }
                    if (!(found & 4u) && cumul >= t99) { p99 = b * 500u; found |= 4u; }
                }
                lg("  frame_interval_quantiles approx_p50_us=%u approx_p95_us=%u approx_p99_us=%u resolution_us=500 ge256ms=%u\n",
                   p50, p95, p99, frame_interval_bins[512]);
                memset(frame_interval_bins, 0, sizeof(frame_interval_bins));
            }
#endif
            interval_max=swap_total=swap_max=0;interval_over20=interval_over33=interval_over50=interval_over100=interval_over250=0;
            update_total=update_max=prepare_total=prepare_max=draw_total=draw_max=0;
            PngSpriteCacheStats metrics;
            png_sprite_cache_metrics(&metrics);
            lg("  upload_last estimate_bytes=%llu actual_bytes=%llu resident_before_bytes=%llu retire_pending_bytes=%llu underestimates=%u rejected=%u\n",metrics.upload_estimate_bytes,metrics.upload_actual_bytes,metrics.upload_live_bytes,metrics.upload_pending_bytes,metrics.allocation_underestimates,metrics.post_upload_rejects);
            lg("  cache_probe_us=%llu cache_probe_max_us=%llu scope=pack_index_or_loose_header\n",metrics.probe_us,metrics.probe_max_us);
            lg("  cache hits=%u misses=%u evictions=%u header_reads=%u decode_attempts=%u lookup_steps=%llu resident_est=%llu peak_est=%llu load_us=%llu load_max_us=%llu retire_wait_us=%llu retire_wait_max_us=%llu pressure_wait_us=%llu pressure_wait_max_us=%llu pending_est=%llu prepare_frames=%u prepare_pages=%u prepare_max_pages=%u budget_stops=%u req_evicted=%u req_expired=%u zvs_failures=%u spawn_drops=%u alive_zombies=%d\n",
               metrics.hits, metrics.misses, metrics.evictions, metrics.header_reads, metrics.decode_attempts,
               metrics.lookup_steps, metrics.resident_bytes,
               metrics.peak_resident_bytes, metrics.load_us, metrics.load_max_us,
               (unsigned long long)gpu_wait_total, (unsigned long long)gpu_wait_max,
               metrics.pressure_wait_us, metrics.pressure_wait_max_us, texture_retire_pending_bytes(),
               metrics.prepare_frames, metrics.prepare_pages, metrics.prepare_max_pages,
               metrics.prepare_budget_stops, metrics.request_evicted, metrics.request_expired,
               zombie_sprite_state_failures(), battle_spawn_drops(),
               battle_alive_zombies());
            {unsigned w_sub=0,w_dec=0,w_drop=0,w_cancel=0,w_ni=0,w_queue=0;
             unsigned long long w_us=0,w_max=0;
             png_decode_worker_stats(&w_sub,&w_dec,&w_drop,&w_cancel,&w_ni,&w_queue,&w_us,&w_max);
             lg("  png_worker running=%d submitted=%u decoded=%u not_indexed=%u dropped=%u cancelled=%u queue=%u decode_us=%llu decode_max_us=%llu\n",
                png_decode_worker_running(),w_sub,w_dec,w_ni,w_drop,w_cancel,w_queue,w_us,w_max);}
            SceKernelFreeMemorySizeInfo memory={0};memory.size=sizeof(memory);
            if(sceKernelGetFreeMemorySize(&memory)>=0)
                lg("  memory_free user=%d cdram=%d phycont=%d\n",memory.size_user,memory.size_cdram,memory.size_phycont);
            {unsigned long long bytes;unsigned count,fallbacks;asset_menu_memory_stats(&bytes,&count,&fallbacks);lg("  menu_user_textures bytes=%llu count=%u fallbacks=%u cdram_policy=animation_first\n",bytes,count,fallbacks);}
#ifdef PVZ_VITA_BUILD
            {struct mallinfo heap=mallinfo();lg("  heap arena_bytes=%d used_bytes=%d free_in_arena_bytes=%d scope=newlib_heap_not_kernel_free\n",heap.arena,heap.uordblks,heap.fordblks);}
#endif
            lg("  cache_churn short_reloads_120frames=%u evicted_drawn_within8frames=%u\n",metrics.short_reloads,metrics.evicted_recent_draws);
            {SharedTextureStats sh={0};shared_texture_stats(&sh);
             lg("  SHARED_GPU_TEXTURES unique=%u refs=%u cache_hits=%u loaded=%u released=%u cdram_bytes=%llu user_gpu_bytes=%llu failures=%u full=%u unknown_release=%u estimated=%u\n",
                sh.live_textures,sh.active_refs,sh.cache_hits,sh.loads,sh.retired,
                sh.cdram_bytes,sh.user_gpu_bytes,sh.failures,sh.table_full,
                sh.unknown_releases,sh.estimated_allocations);}
            {TextureRetireStats retired={0};texture_retire_stats(&retired);
             lg("  GPU_CACHE_PRESSURE evict_byte_budget=%u evict_slot_limit=%u prewarm_memory_skips=%u retire_queue_full=%u retire_flushes=%u retire_wait_us=%llu retire_wait_max_us=%llu retire_freed_bytes=%llu pending_retire_bytes=%llu\n",
                metrics.evict_byte_budget,metrics.evict_slot_limit,
                metrics.prewarm_memory_skips,retired.queue_full,retired.flushes,
                retired.wait_us,retired.wait_max_us,retired.freed_bytes,
                texture_retire_pending_bytes());}
            lg("  cache_failures absent=%u probe=%u pack_read=%u decode_or_gpu=%u oversized=%u\n",metrics.absent_pages,metrics.probe_failures,metrics.read_failures,metrics.decode_failures,metrics.oversized_pages);
            SpriteDrawStats draws;
            sprite_draw_stats_snapshot(&draws);
            lg("  sprite_draws zombie=%llu plant=%llu animation_texture_transitions=%llu (ignores other draws)\n",
               draws.zombie_draws,draws.plant_draws,draws.texture_switches);
            lg("  sprite_continuity zombie_holds=%llu plant_holds=%llu cold_fallbacks=%llu protected_stalls=%u redundant_requests=%u\n",
               draws.zombie_holds,draws.plant_holds,draws.empty_fallbacks,
               metrics.protected_stalls,metrics.redundant_requests);
            lg("  render_pressure unique_textures_peak=%u unique_overflow=%u gpu_wait_calls=%llu gpu_wait_total_us=%llu gpu_wait_max_us=%llu\n",
               draws.texture_unique_peak,draws.texture_unique_overflows,draws.gpu_wait_calls,draws.gpu_wait_us,draws.gpu_wait_max_us);
            lg("  LOAD_SCHEDULER fixed_max_us=%llu fixed_budget_exhausted=%u animation_no_budget_total=%u animation_single_page_overruns_total=%u\n",
               fixed_load_max_us,fixed_budget_exhausted,
               metrics.no_budget_frames,metrics.single_page_overruns);
            fixed_load_max_us=0;fixed_budget_exhausted=0;
            lg("  draw_phase_png_sync_attempts=%u target=0 (counts all scenes, including UI)\n",
                asset_png_draw_attempts_reset());
            sprite_draw_stats_reset_window();
            gpu_wait_total=gpu_wait_max=0;
			stats_start=stamp; work_total=work_max=0;
			log_tick = 0;
			lg("  scene=%d level=%d unlocked=%d\n",
			   app.scene, app.level_index, app.max_unlocked);
            png_sprite_cache_workset_report(0);
            g_perf_log_batch=0;if(g_log)fflush(g_log);
		}
	}

    g_perf_log_batch=1;png_sprite_cache_workset_report(1);g_perf_log_batch=0;
	lg("[9] exit\n");
    asset_diag_shutdown();
	audio_shutdown();
    texture_retire_flush();
	vita2d_wait_rendering_done();
	zsprite_shutdown();
	vita2d_fini();
	if (g_log) fclose(g_log);
	sceKernelExitProcess(0);
	return 0;
}
