# T04 — Centralized zombie visual decision (2026-11-20)

Base: PR #2, branch `refactor/render-phase1-20261120`.

## Responsibility boundary

```
battle_zombies.c / battle_damage.c
  gameplay actions, interrupts, clocks, collision, hits, death
             ↓ (read-only Zombie state)
zombie_visual_decision.c / .h
  state priority + display animation time + per-entity flags
             ↓ ZombieVisualDecision
battle_render.c
  positions, layer ordering, tint, clipping, shadow/body/glow reuse
             ↓ (selected state/time)
zombie_sprite.c
  Clip, exact PNG page, armor/head layers, generation-bound full-pose snapshot
             ↓
sprite_quad.c
  immediate Vita2D quad submission (no sorting/batching)
```

- `ZombieVisualDecision` currently has `animation`,
  `animation_time`, and `local_visual_flags`. This is *not* a gameplay
  `ZombieAction`, and it must not own or mutate any entity timer.
- State priority (`zombie_render_state`) and animation time
  (`zombie_anim_time`) were mechanically moved from `battle_render.c`
  to `zombie_visual_decision.c`. A comparison against `main@a8166ee`
  verified **byte-for-byte identical function bodies**, after the intended
  function renames. All previous behavior-override ordering is preserved by
  the extraction itself.
- Main zombie body, cold glow, hit flash, and rise now share one
  `ZombieVisualDecision` for that entity and draw pass. Shadow rendering
  resolves through the same module, with no mutation of the game simulation.
- The existing `zombie_sprite.c` texture/page fallback, snapshot
  generation/type identity and exact full-pose replay remain intact. A pending
  PNG cannot pause gameplay; the renderer may show the last complete pose.
- Mustache/water flags are presentation-environment state and still come from
  the existing sprite system. The resolver owns only per-entity grossout flags.
  Facing/tint/armor rendering is also unchanged in this first stage.

## Two concrete correctness fixes

1. **Clip ID collision:** `ZS_NECRO_SPAWN` was `29`, colliding with
   `ZS_DOLPHIN_JUMP_IN=29`. This made the necromancer animation time take
   the dolphin time branch and could misroute the sprite path. The necromancer
   display-only ID is now `39`, without changing `ZS_NSTATES`, the native
   gameplay state or any serialized level data.
2. **Death vs stale attack flag:** the state resolver already prefers Death
   to Attack, but the old animation-time formula read `atk_t` first if
   `attacking` was still set. For actual death visual states, time now comes
   from `die_t * die_scale` even with a stale attack marker. No gameplay
   timer or damage behavior is modified.

## Automated checks prepared

- `tools/host_probe/check_zombie_visual_decision.py` compiles the actual
  production visual decision function bodies with mocked animation/character
  dependencies and tests: idle/eating/angry, death and death interruption,
  squash/ash, gargantuar throw, bungee grab/hold, digger drill/land/dizzy,
  garlic bite/grossout, skeleton double-speed Eat, balloon Pop, necromancer
  cast timeline, dolphin jump timeline.
- `tools/check_render_phase.py` guards module registration, removal of
  legacy render-local state functions, draw/body/census entry points, and
  different necromancer/dolphin state IDs.
- `.github/workflows/psv-render-guard.yml` invokes both visual-decision
  and sprite-quad host probes.

**Validation caveat:** source-level equivalence and structural checks passed
via connected GitHub reads. The real host probe has not yet executed on an
Actions runner because current jobs fail before assignment (`runner_id=0`,
`steps=[]`); no full VitaSDK compile, installable VPK, PSV display regression
or 200–300 zombie hardware FPS result is claimed.

After runner access is restored, from repository root:

```sh
python3 tools/check_render_phase.py
python3 tools/host_probe/check_zombie_visual_decision.py
sh tools/host_probe/check_render_quad.sh
```

Then perform the complete VitaSDK release build and visually regression-test
old/new on real PSV, including death during throw/attack/cast, damaged armor,
generation reuse, pool/snorkel/dolphin, charm, slow/freeze, cold cache misses
and 100/200/300 entity stress.

## Remaining technical debt

- The resolver currently maps *already decided gameplay state* to an
  animation. It does not define a standalone interrupt table or behavioral
  `ZombieAction`. A full behavior-to-action contract should be introduced
  only with explicit transition tests to avoid diverging from `battle_zombies.c`.
- The sprite layer still resolves Clip and pages; this is intentional because
  PNG availability must never govern gameplay.
- T05 GPU batching remains separate and disabled. All commands remain
  immediate in original draw order.
