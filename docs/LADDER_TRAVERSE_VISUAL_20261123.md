# Ladder traversal visual correction — 2026-11-23

**User-confirmed correct behavior:** The ladder zombie first places its ladder
without teleporting. It then walks up the ramp, crosses above the protected
plant and descends behind it. Other ground walkers use the same ladder.

The former v198 `z->x -= CELL_W` jumped over the whole cell, masking the
missing traversal presentation. It was intentionally removed in 39ce079.
This follow-up restores the *intended visible climb*, not the teleport:

- `battle_ladder_visual_fraction` is a pure smoothstep ascent/crest/descent
  based on position relative to the currently placed ladder. Its domain is
  ±0.85 tiles; crest spans the central 0.30 tile.
- `zombie_placed_ladder_lift` reads real `Plant.ladder` attachments from
  nearby cells. Applies max lift (not sum) for overlapping ramps. Taller
  plants crest at 70 world units; shorter shells at 54. Both travel directions
  are supported, including hypnotized/reversed walking.
- Only the displayed foot/body and its overlays rise. Ground line and ground
  shadows remain in the terrain's coordinates; game movement/collision/damage
  and save-file layout are unchanged.
- Pre-existing jumps, flyers, vehicles, bungee, swimming, underground and
  dying entities do not inherit this grounded walk lift. Freeze/slow do not
  alter the curve; the zombie remains at its current position and height.
- Contact still skips `ladder=1` targets and the placing zombie still
  consumes its carried ladder armor.

Host C11 test: `python3 native/pc/test_ladder_visual.py`.
It compiles the *production header* and checks boundaries, monotonic climb,
zero-slope transitions, both directions, and render/source wiring.

No Actions, VitaSDK build or real PSV run was performed; verify animation
against the real ladder sprites on flat lawns and roofs before main merge.
