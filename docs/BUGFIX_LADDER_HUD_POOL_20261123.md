# 2026-11-23: Ladder transfer and crowded-scene HUD flicker

Base: main e761bd1. Branch: fix/ladder-drop-ui-pool-20261123.

## Ladder
When ZombieLadder installs a ladder on a defensive plant, the placed plant's `ladder`
marker remains authoritative. The zombie transfers away its carried armor: subtract
the remaining armor_hp from both hp and max_hp (total HP includes armor), then set
armor_hp=0, armor=0, ladder_used=1 and zvar=1. Do not spawn a broken-armor drop
effect. This preserves remaining **body HP** instead of giving the zombie a
phantom extra life bar or making the plant lose its newly placed ladder.

On the visual side invalidate the same entity's old carried-ladder complete
pose if a no-ladder variant is requested. On cache miss it may briefly lack a
new pose, but must not resurrect a ladder that was already placed or destroyed.

## Crowded UI
The default Vita2D temp geometry pool is 1 MiB. Battles draw plants, zombie
layers, projectiles and effects before the HUD; late UI geometry may be starved
if that pool fills. Reserve 4 MiB with vita2d_init_advanced(). This is USER
memory, not a change to the PNG GPU cache or VPK external data pack.
PVZ_VITA2D_TEMP_POOL_BYTES is overrideable for 1 MiB / 4 MiB A/B.

With PVZ_PERF_STATS=ON, boot.log now includes an every-2-seconds sample:
`vita2d_temp_pool capacity_bytes=... min_free_after_draw_bytes=...
below_128k_frames=... sampled_frames=...`.
This captures after the complete scene including UI (not the exact number
of bytes remaining just before draw_ui). A/B test on PSV under the same
100/200/300-zombie + projectile/plant scenarios to confirm whether the
buffer size resolves flicker. If not, inspect clip/blend state and GPU timing;
do not claim the pool hypothesis is proven merely by this code change.

## Validation
`python3 native/pc/test_ladder_ui_pool.py`
This host-only test compiles the actual ladder transfer and contact handling
with C11 stubs and checks body HP, shield removal, placed ladder persistence,
floating exclusions and no duplicate placement. Also checks the visual guard
and pool telemetry in production sources.

**No GitHub Actions or PSV build has been run as part of this commit.**
Use a manually built VPK for device validation; the commit includes
`[skip ci]` to suppress push/PR-triggered GitHub Actions.
