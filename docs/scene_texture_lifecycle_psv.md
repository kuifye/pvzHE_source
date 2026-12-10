# PSV scene GPU-resource lifecycle: branch validation

This document describes the experimental `refactor/scene-texture-lifecycle-20261123`
branch. It is not a claim of a successful PSV build or GPU-memory savings.
Do **not** merge until the tests below are performed on hardware. No
GitHub Actions or workflow runs are needed for these checks.

## Design and ownership
- `render.c` global textures and its deferred Beghouled atlas are independent
  of scene-owned assets. Game sprites required by multiple scenes remain shared.
- MENU art has a dedicated registry and USER-RAM quota; it is released when
  transitioning to a heavyweight screen. OPTIONS/HELP/PROFILES draw the MENU
  behind their own UI, so MENU stays resident during these overlays.
- MODE_UI retains only the active tab's background/atlas and current page's
  needed thumbnails. Four thumbnail slots are prepared per update; fresh page
  thumbnails may appear progressively. Switching tabs waits for GPU completion
  before freeing the prior tab art.
- PICK art is freed when leaving, while selected cards, world and camera phase
  remain untouched. `SCENE_SHOP -> SCENE_PICK` soft-return reconstructs art
  through `pick_resources_ensure()` rather than calling `pick_enter()`.
- SHOP art, including grayscale clones and queued clones, is freed on exit.
  Sold-out grayscale clones are generated during update preparation, **not**
  `shop_draw()`; a first-frame color fallback is allowed until the patch is ready.
- AWARD art and current note texture are freed on exit without changing
  committed rewards. ZEN scene-only artwork is freed on exit, without modifying
  persisted plants, coins, snail or garden index. ZEN keeps one active garden
  background; Wisdom Tree images are created/retired before draw.
- Adventure-hand prewarm begins at 0.95s with at most one resource every
  0.20s. When free CDRAM < 8 MiB or free USER RAM < 64 MiB, the corresponding
  prewarm step is skipped, leaving the normal PICK/BATTLE entry path intact.

## Data to collect on PSV
Read `ux0:data/PVZH/boot.log`:
- `SCENE_MEMORY scene=...`: free kernel memory + GLOBAL/MENU/ANIMATION groups
  after enter. Tracked allocations are **not** total process VRAM.
- `SCENE_MEMORY_EVENT phase=before_leave|after_leave scene=...`: kernel free
  CDRAM/USER RAM and live scene-owned textures before/after release.
- `SCENE_RESOURCE_LEDGER`: deduplicated SHARED GPU artwork count/bytes,
  active owner refs and deferred retirement bytes at the SAME transition.
  The shared pool may appear in individual scene and GLOBAL categories too;
  do not add those overlapping classifications together as a process total.
- `TEXTURE_OWNER` and `TEXTURE_TOP`: cold MENU attribution and large images.
- `ADVENTURE_PREWARM step=... elapsed_us=...` or
  `ADVENTURE_PREWARM_SKIP ... reason=memory_reserve`.

Because the memory manager, Vita2D/GXM buffers, caches and deferred
retirement remain in the process, do not require **exact** return to the
prior free-memory figure after each transition. Record multiple steady-state
measurements and compare the same screen after repeated loops.

## Required navigation tests
1. Cold boot -> MENU. Check full background, foreground, profile label and
   all buttons. Capture overlay VMEM plus the first MEMORY/TOP log entries.
2. MENU -> OPTIONS -> MENU, HELP -> MENU, PROFILES -> MENU. These screens
   reuse MENU art; verify the MENU does not turn black. Edit/select a profile;
   repeat the roundtrip after resource release and reload.
3. MENU -> Adventure. Watch the full hand/dirt animation and music. Collect
   `ADVENTURE_PREWARM*`. On a saturated 110/112 MB VMEM cold MENU most
   prewarm may intentionally be skipped; check that PICK still loads normally.
4. PICK -> SHOP -> PICK (soft return). Preserve exact selected cards,
   category/page, camera position, and hand-off phase. Enter SHOP repeatedly.
   Confirm BUY dialog, sold-out grayscale and color fallbacks; no stale gray
   clones or blank cards after return.
5. PICK -> BATTLE -> MENU, repeat 10 times. Check textures, death/armor
   overlays, sunflower, coin collection, FPS, missing page counts and CDRAM
   steady state. Do not infer animation correctness from VRAM totals alone.
6. MENU -> MINIGAMES/PUZZLE/SURVIVAL/CHALLENGE. Rapidly switch tabs/pages,
   confirm all thumbnails and the correct group background. Open SELECT and
   verify Dave highland previews. Fresh thumbnails may populate over ~5 frames.
7. MENU -> ZEN: switch greenhouse, mushroom and aquarium; enter Wisdom Tree,
   grow one step, exit tree and ZEN; return from SHOP. Verify pots/flowers,
   snail, coins and saved state are unchanged. Check each background and tree
   picture, and compare free CDRAM before/after exits.
8. Win a normal adventure level -> AWARD -> next level -> MENU. Verify
   rewards, paper notes, plant cards and saved progress; repeat to detect
   stale pointers and unexpected memory growth.

## Not completed / intentional limitations
- No PSV toolchain compile, Vita device boot, VPK creation, or runtime
  performance test has been performed in this branch.
- The GLOBAL sprite set is still largely boot-loaded. This branch only
  defers the dedicated Beghouled range; reducing the remaining global baseline
  requires a separate, source-verified dependency map and prewarm plan.
- T36: speculative GPU-page admission now accepts safe GPU-visible USER-RAM
  headroom even when CDRAM is saturated. Demand loads retain the existing
  allocation-failure fallback; the 104/64 MiB nominal caps are unchanged.
  `GPU_CACHE_PRESSURE` adds byte-budget/slot-limit evictions, skipped
  preloads, and actual-alloc retirement wait/queue-full counters.
- T37: a small, main-thread-only `shared_texture` ref-counted table now
  owns `render.c` immutable global sprites, Beghouled art, active level
  backgrounds and the original color plant-card art used by SHOP. Exact
  paths and color/gray variants are separate keys. Gray card clones remain
  independent and editable. `SHARED_GPU_TEXTURES` gives UNIQUE live bytes,
  owner refs, hits and misses. Do not add other texture pointers to this
  manager without changing their destruction path from direct `vita2d_free_texture`
  to `shared_texture_release`.
- T37 deliberately does NOT replace the animation PNG LRU, render-target or
  transient mutable gray-patch ownership, and is not a universal allocator.
  Known paths are deduplicated only where the manager is actually used.
  Boot, GXM/font and unrelated UI allocations remain to be audited.
- The remaining GXM/Vita2D framebuffer and font overhead is not completely
  attributed by per-scene texture statistics.
- This branch raises the default GPU animation cache cap **96 -> 104 MiB**
  (+8 MiB) without preallocation. CPU decode cache remains **64 MiB** with
  its existing 48 MiB USER-RAM free-reserve protection. The GPU cap covers
  both CDRAM and GPU-visible USER RAM; it does not increase physical CDRAM.
- A/B test without rebuilding: create `ux0:data/PVZH/cache_gpu_mb.txt` with
  exactly `96` or `104` and restart the game. Missing/invalid configuration
  defaults to `104`. `CACHE_BUDGET` in `boot.log` confirms whether the
  cold-start budget was applied. `BATTLE_PERF` now runs its **same 16 stages**
  at the chosen runtime GPU cap rather than silently forcing 96 MiB.
  Compare LRU/dynamic at the same random seed and CPU cache profile, while
  recording `SCENE_MEMORY`, `SCENE_MEMORY_EVENT`, memory free, frame P95/P99,
  evictions, short reloads, `pressure_wait_us`, `pose_replays` and
  `missing_frames`. A memory-allocation failure or sharply lower USER RAM
  headroom is a reason to revert to 96 MiB.
- The new headroom is deliberately small. Do not raise the default above
  104 MiB without hardware evidence: the MENU/UI/animation caches and
  Vita2D/GXM buffers all share the same process memory pool.

## T38/T39 experiment

- T38: background/card draw misses request fixed artwork for the preparation phase. Explicit map prewarming remains in battle preparation. Mode thumbnails and shop gray patches stop batches at 2 ms between jobs. The main loop accounts for ordinary PNG loading in app_update, fixed preparation and animation preparation against a shared soft 5 ms window. When fixed work consumes the window, animation preparation is postponed; every fourth exhausted frame permits a demand page so requests can progress. The first demand page can still exceed the window. These are not hard deadlines or asynchronous decoding.
- T39: MEMORY_LEDGER is a unique observed-texture registry. MEMORY_LEDGER_GROUP partitions the same registry by owner; MEMORY_LEDGER_SCENE is a subset of its scene group, not an additional allocation. Pending GPU retirements belong exclusively to retiring until destruction. Confirmed CDRAM and GPU-visible non-CDRAM mapped bytes exclude estimated bytes. Font counts do not quantify glyph caches. The pre/post-vita2d snapshots estimate engine overhead by kernel-free deltas; the residual is not an exact process-owned GXM allocation. The boot_released sample follows reclamation of both boot image sets. steady30 records scene/level after 30 frames; SUMMARY_LEDGER and SUMMARY_LOAD_SCHEDULER accompany pressure stages.
- Host tests exercise the ledger using simulated allocations; they do not exercise the Vita allocator, Vita2D linker wrappers or GPU fences. Full PSV compilation and physical-device testing remain required. The 104/64 MiB defaults are unchanged.

### T39 repeatable checks (no GitHub Actions)

From a local checkout, run `python3 tools/test_texture_ledger_host.py` (uses a host C compiler, not Vita SDK). It extracts the actual registry implementation and simulates repeated allocations/frees, owner changes, estimates, and a full table.

On PSV, perform the scene transitions in this document; then copy `boot.log` and the 96/104 MiB pressure runs' `summary.log` files to the PC. Run:

```sh
python3 tools/check_scene_memory_ledger.py boot.log summary96.log summary104.log
```

The checker verifies group totals and no observed boot allocation after boot release. It reports stable-scene drift and per-stage frame/eviction/overrun statistics. It does not claim stability from absent data: an incomplete pressure stage and a missing scene loop need a real rerun. Keep identical fixtures and CPU profiles when comparing GPU budgets.
