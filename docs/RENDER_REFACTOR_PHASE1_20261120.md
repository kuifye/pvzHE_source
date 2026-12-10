# PSV rendering refactor — Phase 1 (2026-11-20)

Base: `main` at `a8166ee131dcced20f0e395f04e6e5a18f67ec02`.

## Scope delivered

**T01 (partial): frame-interval quantiles.**
The existing two-second `ux0:data/PVZH/boot.log` performance report now adds
`frame_interval_quantiles`, with approximate P50/P95/P99 from a fixed 500-us
histogram. Values are integer lower bounds of the matching buckets; the
`ge256ms` bin is saturated. These are *frame interval* measurements including
VBlank, not GPU execution times or the `draw_submit` phase.
`PVZ_PERF_STATS=OFF` compiles out the histogram.

**T01/T02 diagnostic: synchronous draw-phase PNG load counter.**
`asset_png_set_draw_phase(1/0)` brackets the main rendering pass and the
`asset_load_png` entrypoint increments a plain in-memory counter only when
called in that pass. Every perf report emits `draw_phase_png_sync_attempts`
and resets the window. This does not do any I/O or per-load logging in the draw
pass. The counter covers all scenes, not only battle.

**T02 (partial): prepare fixed battle sprites and core HUD before draw.**
`battle_render_prepare_resources()` is called after `app_update()` and
before `vita2d_start_drawing()` on both SCENE_PICK and SCENE_BATTLE. It loads
JackMissile, projectile_spike_magic, duckytube, BattleCardSlot,
BattleSunBar, PacketNormal and the three FlagMeter assets at most once each
for the life of the process. The victory card reuses the same PacketNormal
pointer rather than decoding a second copy. The three corresponding drawing paths only access the
prepared texture pointers. Preparing this small fixed set together avoids an initial
missing frame when entering battle directly through a checkpoint; the cost
is paid during scene entry instead of during their first live appearance.
This is still **synchronous loading**, not async PNG decoding, and can shift
a one-time hitch into the scene-entry/update phase. Compare both
`update_max_us` and `draw_submit_max_us`, not just the latter.

## Remaining synchronous PNG loading inside battle_render.c

This change is intentionally a small first migration, **not completion of T02**.
The render file still contains about 16 `asset_load_png` invocations inside
draw-related accessors/paths, including:
- Conditional HUD/card assets: ConveyorBelt, CobCannonTarget, Shovel,
  and IZM artwork.
- Dynamic backgrounds: Dave highland variants. These currently rely on
  `texture_retire` on transitions, so moving them requires preserving that
  lifetime rule rather than simply pinning every background forever.
- Boss assets: NanoSheild stages and HD fallback.
- World/UI extras: Inspiration, rake variants, victory reward assets and
  SlotMachine overlay.

The native rendering and other scene modules may have their own synchronous
loads. The global draw-phase counter is designed to expose them as well.

## Reproducible measurement on Vita

1. Build the usual VPK with `PVZ_PERF_STATS=ON`; keep the exact build ID.
2. Run the same fixed gallery F (200 zombies) and G (300 zombies) setups,
   then a real endless battle. Compare each *within* its own scenario;
   gallery F/G do not simulate the full battle's bullets, particles and AI.
3. Save `ux0:data/PVZH/boot.log`. Compare `frame_interval_quantiles`,
   `frame_intervals`, `phases`, `render_pressure`, cache stats,
   and `draw_phase_png_sync_attempts` against the old VPK.
4. Verify appearance and continuity after transitions, armored zombie
   damage, highland maps, boss missiles, SpikeMagic projectiles, and duck-tube
   obstacles. No flicker, incorrect fallback or missing first frame is allowed.
5. Compare a Release VPK with perf stats disabled before making final FPS
   claims. This branch has not been Vita-device validated yet.

## Subsequent tasks

- **T02 continuation**: move remaining draw-time `asset_load_png` sites to
  resource preparation with bounded scheduling and explicit lifetime, without
  changing the PNG animation-page cache. Target `draw_phase_png_sync_attempts=0`.
- **T03**: separate HUD/background/effect/projectile rendering in small
  buildable steps. Keep draw order, screen-space transforms and overlays exact.
- **T04**: emit complete visual pose (including armor and accessories) before
  changing drawing backends; preserve snapshot generation and atomic pose replay.
- **T05**: introduce command forwarding first; batch only *consecutive*
  state-compatible quads once a Vita profile shows the actual savings.
- **T06**: hardware A/B at 100/200/300 entities, with true endless-mode
  stress, P95/P99 and correctness checks. Stable 60 FPS at 300 is not
  asserted by this change.

Historical `draw_submit` values are not themselves FPS figures. No new
hardware timing results are available from this refactor yet.
