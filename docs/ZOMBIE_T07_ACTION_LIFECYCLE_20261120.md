# T07 — Zombie special-action lifecycle and host regressions

Date: 2026-11-20  
Branch: `refactor/render-phase1-20261120`  
PR: https://github.com/kuifye/pvzHE_psv/pull/2 (draft; main unchanged)

## Architecture

```text
battle_zombies.c                    battle_damage.c
  - authored Garg Fire data             |
  - Necro N/B/G selection               | death/ash
  - event effects (spawn/buff/heal)      v
              |                 zombie_special_abort()
              v
zombie_special_action.c/h
  zombie_special_step_garg()
  zombie_special_step_necro()
  zombie_special_visual()
              |
              v
ZombieSpecialStep { phase, events, consumes_update }
              |
              +---- event callback back in battle_zombies.c
              |     RELEASE_IMP (Fire event frame)
              |     CAST_ENTRY (spawn/buff/heal immediately on entering)
              |
              +---- visual hint only
                    zombie_visual_decision.c:
                    special_clip_at() route table
                    GARG_FIRE before dolphin
                    NECRO_CAST after dolphin
                            |
                            v
                    zombie_sprite.c owns Clip, pages,
                    armor and last-complete-pose replay
```

The transition kernel is **production C**, registered in `native/CMakeLists.txt`.
It reads/writes the existing `Zombie` state fields; no new savegame layout,
global cache, per-zombie heap allocation or independent render clocks.

`ZombieSpecialPhase`: NONE, START, ADVANCE, HOLD, FINISH, ABORT. There is
intentionally no stored `RESUME` marker: the first ADVANCE after HOLD resumes
from the unmodified original timer. Adding a redundant persistent paused flag
would introduce new save/load and entity-generation synchronization problems.

## Behavior contract

| Input | Garg Fire | Necromancer N/B/G |
|---|---|---|
| Ready to start | Must have pending throw; eating delays start; no-clip fallback emits one instant release | Cooldown reaches 10 s |
| Enter action | Clear pending, start `throw_t=0`, suppress move/bite | Set `necro_cast_t=NECRO_CAST_SEC`; emit CAST_ENTRY once |
| Ordinary dt | Advance `throw_t`; emit RELEASE_IMP only on crossing authored event | Decrement `necro_cast_t`; continue charging next cooldown during active cast |
| Freeze, butter, seal, dizziness, garlic | HOLD; clocks and one-shot events unchanged | HOLD; cast or cooldown clocks unchanged |
| Resume | ADVANCE from previous `throw_t`, no re-entry | ADVANCE from remaining `necro_cast_t`, no repeat cast effect |
| Finish | Stop throwing; fall through to normal movement/attack on completion frame | Clamp cast timer to zero; still consume completion frame |
| Normal or ash death, squash | ABORT pending/active throw without producing a deferred Imp | ABORT active cast; preserve independent cooldown |
| Charm | No cancellation; release callback applies the **current** faction to spawned Imp | No cancellation; already-applied effect is not replayed |
| Already released Imp | `imp_thrown` remains true across death/clip completion | N/A |

**Gameplay semantics intentionally retained:** the Garg Imp is generated at
the Fire event frame, and the Necromancer summons/heals/buffs on **cast entry**
rather than cast completion. Visual/PNG readiness never enters this transition.

## Device-free validation

Run from the repository root on Linux with `cc` and Python 3:

```sh
sh tools/host_probe/check_zombie_special_action.sh
python3 tools/host_probe/check_zombie_visual_decision.py
python3 tools/check_render_phase.py
sh tools/host_probe/check_render_quad.sh
```

The **first** command compiles the exact production `zombie_special_action.c`
and the test `probe_zombie_special_action.c` into an executable using
`zombie_special_mock.h` only to replace the platform-specific `Zombie` type
dependencies. It exercises the real action lifecycle and emitted events—not
a copy of the transition code.

Regression coverage:
- Garg bite delay, authored Fire crossing, no-clip instant release,
  multi-frame throw, event when one large dt crosses both event and end.
- Frozen/buttered/sealed/dizzy/garlic-held clocks; resume, charm mid-Fire,
  death before release, ash death after release, squash and lethal HP abort.
- Necromancer cooldown hold, cast entry exactly once, held/resumed countdown,
  continued cooldown during casting, completion-frame semantics, no duplicate
  effect after thaw/charm, ash cancellation without cooldown reset.
- 64 deterministic crossed schedules (control flags, charm, death timing) ×
  90 steps each for both Garg and Necro, asserting no duplicate release/cast
  events and no clock movement while held.
- `tools/check_render_phase.py` validates the gameplay callsites and ensures
  `zombie_special_action.c` and the Garg authored clip-info function do not
  query PNG residency, GPU textures or page caches. Only `zombie_sprite.c`
  owns missing-page handling.

**Executed verification:** the production `.c/.h` and host test `.c/.h`
were copied into an isolated Linux environment. All local copies' Git Blob
SHAs matched their corresponding connected GitHub files, including the expanded
matrix probe. GCC `-std=c11 -O2 -Wall -Wextra -Werror -pedantic` passed and
the complete host probe printed `T07 production special-action lifecycle PASS`.
The same probe separately passed under GCC `-fsanitize=undefined`.

A read-only integration audit also confirmed source registration, callback
wiring, visual priority checkpoints, and separation from PNG residency.

**Not yet verified:** the entire `battle_zombies.c` game loop compiled on
VitaSDK; an installed VPK; actual 200/300-zombie hardware frame times; and
the full visual-state host probe on a GitHub Actions runner. The latest
GitHub-hosted CI runs fail **before runner assignment** (`runner_id=0`,
`steps=[]`); that is separate from the successful standalone T07 C test.

## Follow-up

The next safe code step is to expand the same transition contract to other
one-shot zombie special actions *after* adding their authored timing and
effect-event tests. Do not unify attack mechanics by rewriting
`battle_zombies.c` wholesale, and do not let `zombie_sprite.c` page readiness
affect action clocks. The special visual route registry can be extended
without adding another state-priority branch in `battle_render.c`.
