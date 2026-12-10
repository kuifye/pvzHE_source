# PSV high-density follow-up — 2026-11-23

Base: `71e2caa` on `fix/ladder-drop-ui-pool-20261123`. Main remains unchanged.

## Passing a placed ladder
`battle_zombie_melee_target.c` already ignores a living plant with `ladder=1`.
The ladder placer also instantaneously teleported by `-CELL_W` after placement.
That snap changes the render ground height if X crosses a sloped roof segment,
giving a brief elevation discontinuity. The teleport has been removed; it
passes naturally without an additional ladder-specific vertical jump.
Other zombie types have no ladder-specific Y shift in the present code.
If a flat-lawn-only visual bump remains, capture the specific animation.

## ZombieDolphiSN
The aquatic update sinks DolphiSN by 40 world units, but the completed
DolphinJump frame forced 48 and the next update clamped back to 40.
The blocked-vault case also applied 40 for other dolphin rider variants.
Now every landing and update uses the same helper: 40 for DolphiSN,
48 for the other dolphin riders. The unmounted DolphiSN snorkel-like pose
also gets the snorkel waterline/foam overlay horizontal correction; a mounted
rider does not.

This fixes two concrete state/overlay inconsistencies. The precise authored
PNG offset for ALL DolphiSN clips cannot be certified from source alone:
PNG frames and a screenshot are needed if a remaining sprite offset appears.

## Spare RAM
Measured free RAM is user-reported around 100 MiB, with 80 MiB used as a
conservative allowance. The resident PNG cache cap increases 96 -> 112 MiB,
decoded CPU-page cap 64 -> 80 MiB; each is a *ceiling*, not eager allocation.
Maximum possible additional retention is 32 MiB combined, leaving 48 MiB of
the conservative allowance and respecting decoded cache's existing 48 MiB
free-user-RAM guard. This does not assume CDRAM equals USER memory.
The 4 MiB Vita2D geometry pool is unchanged.

A/B compile macros: `PVZ_VITA_PNG_BUDGET_BYTES` and
`PVZ_VITA_DECODED_BUDGET_BYTES`. Compare under 100/200/300 zombie workloads
using cache evictions, decoded allocation failures, GPU wait and user/CDRAM
free memory. Revert caps if pressure or stability worsens.

Host tests (manual): `python3 native/pc/test_ladder_ui_pool.py`,
`python3 native/pc/test_aquatic_ladder_memory.py`. No GitHub Actions
or PSV build was performed.
