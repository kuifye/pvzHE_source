# PSV rendering refactor — Phase 2 (2026-11-20)

Base: `main` `a8166ee`; continued from the Phase 1 draft PR.

## T02: Battle presentation PNG I/O has been moved out of draw

- `battle_render.c` contains **zero direct `asset_load_png()` calls**.
- `battle_render_assets.c/h` owns **29 typed art slots**. The nine original
  phase-one fixed sprites, card/HUD assets and several small shared art pieces
  are prepared before the Vita2D draw pass. Conditional sprite art (IZM,
  conveyor, shovel, rake, slot machine and victory rewards) is prepared based
  on the updated battle state, not requested by the drawing helpers.
- Classic boss HD fallback textures are prepared only when a matching
  `boss_classic` entity is present. Their existing linear filtering and
  *whole-pose fallback behavior* are preserved. Dave's shield stages are
  prepared when the current action and HP require that stage.
- The new `battle_render_background.c/h` owns the single large Dave highland
  background slot, including `texture_retire()`. It prepares textures before
  drawing and retains the old map-dependent background selection and draw
  ordering. A failed highland lookup is now negatively cached until leaving
  the highland map, avoiding repeated synchronous attempts each frame.
- The primary draw orchestrator no longer owns file paths or PNG loading.
  It still contains most of the battle visual logic; full T03 extraction is
  **not** complete.

**Limit:** Other game scenes and rendering helpers still contain their own
synchronous loads. The `draw_phase_png_sync_attempts` log reports them across
all scenes. A target of zero for the *entire game* has not yet been established.
Likewise, moving a synchronous load to `app_update()` is not asynchronous
decode and may shift a frame hitch from draw-submit into update.

## T03: Extracted resource ownership and background rendering

- `battle_render_assets.c/h`: fixed and conditional art registry with typed
  `BART_*` keys, state-sensitive preload, no I/O in the get accessor.
- `battle_render_background.c/h`: background transition/retirement/draw.
- `battle_render.c`: retains order-critical game visuals and dispatch.
- `native/CMakeLists.txt`: includes both new source files.
- `tools/check_render_phase.py` and
  `.github/workflows/psv-render-guard.yml` are a *source-level* regression
  guard against moving PNG I/O back inside battle draw helpers.

The manual connector-based static checks on the current branch passed:
balanced C braces, both CMake source registrations, 29 registry declarations
and entries, main update-before-draw sequencing, and no direct battle_render
PNG load. This does **not** compile/link the Vita binary or establish frame
correctness. GitHub Actions jobs currently show unsuccessful runs without
step details/logs, so **CI is not confirmed green**; the underlying runner
failure needs separate investigation before relying on CI.

## Visual correctness that must not regress

- Dedicated zombie Clip/layer identity and per-instance generation.
- Atomic body/head/armor poses; no returning to the generic zombie sprite.
- Classic boss HD/legacy fallback, Dave shield damage stages.
- Pick preview and checkpoint entry, including first visible frame.
- Card slot, conveyor, IZM and victory rewards.
- Dave highland day/night/snow transitions with deferred GPU retirement.

## Performance baseline still required

Use identical PSV Release and diagnostics builds for gallery F (200 zombies),
G (300 zombies), then a true endless-mode battle with plants, projectiles
and effects. Compare frame intervals P50/P95/P99, max, CPU update, resource
prepare, draw-submit, swap/VBlank, GPU waits, and texture use. A drop in draw
time without an improvement in frame interval is **not** an FPS improvement.

No VitaSDK compilation or hardware FPS measurement is claimed here.

## Next implementation order

1. Validate VitaSDK build and source guard in a functioning runner.
2. Capture screenshots and logs for mode variants and 200/300 zombie cases;
   repair any first-frame resource gaps without inserting I/O into draw.
3. Continue T03 with small, order-preserving extraction of e.g. HUD or
   projectile/effect presentation. Avoid moving unrelated animation state.
4. T04 typed visual poses and fallback statuses, preserving generation and
   snapshot rules.
5. T05 add optional draw-command forwarding, then **local consecutive**
   compatible batching after actual GXM submission measurements.
