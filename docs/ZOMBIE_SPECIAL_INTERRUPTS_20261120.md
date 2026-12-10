> **T07 follow-up (2026-11-20):** This is the initial interrupt-policy
> design. The production Garg/Necro progression has since been extracted
> into `zombie_special_action.c/h` and is now called directly by
> `battle_zombies.c`. The authoritative current implementation and
> regression matrix are documented in
> [ZOMBIE_T07_ACTION_LIFECYCLE_20261120.md](ZOMBIE_T07_ACTION_LIFECYCLE_20261120.md).
>
# Gargantuar / Necromancer special-action interrupt contract
2026-11-20 · PR #2 · `refactor/render-phase1-20261120`

This increment explicitly arbitrates **gameplay ability progress**, not PNG cache
progress or rendering snapshots. The existing game `Zombie` fields remain the
authority; no new serialized state or independent playback clocks were added.

## Actual simulation semantics

| Interruption | Garg Fire (throwing/throw_t) | Necro cast (necro_cast_t) | Visual |
|---|---|---|---|
| Normal update | Advance clip and release Imp once at Fire event | Count down cast; effect was applied **on cast entry** | Action's own timer |
| Frozen / butter / magic seal / dizziness | **Hold**, not reset | **Hold**, not reset | Keep current special pose with frozen animation time |
| Garlic bite / reaction / grossout / row-change | **Hold**, not reset | **Hold**, not reset | Garlic Eat/Walk temporarily preempts long special; grossout uses its layer |
| Interrupt ends | Resume same `throw_t`; release event only if crossing it for the first time | Resume same remaining `necro_cast_t`; **do not reapply cast effect** | Original special clip at original time |
| Normal or ash death / squash | **Abort**, clear pending/active throw and time | **Abort**, clear active cast time | Existing Death/Ash/Squash priorities remain authoritative |
| Death after Imp release | Preserve `imp_thrown=1`, never release another | Not applicable | Death takes priority |
| Hypnosis / faction change | Not an abort; an Imp spawned after charm inherits current faction | Cast already applied on start is not rolled back | Existing charm tint/facing retained |

The shared gate is `zombie_special_gate()` in
`native/src/battle/zombie_special_interrupt.h`:
`ZSA_ADVANCE / ZSA_HOLD / ZSA_ABORT`.

The gargantuar path and necromancer path both call it. The death-entry routine
calls `zombie_special_abort()` **before** death callbacks. That abort intentionally
does **not** clear `imp_thrown`, reset the necromancer's long cooldown
`necro_spawn_t`, or generate/undo any gameplay effect.

The time and event semantics **remain different**:
- Garg Fire releases the Imp at the authored event frame, using the forward
  crossing `previous < event_time <= current`. It never releases when held.
- Necromancer N/B/G applies summon/buff/heal once at **cast entry**. The
  `necro_cast_t` window only holds the presentation and prevents acting.
  Freeze during the window does not re-enter the cast or repeat the effect.
- On cast completion, the remaining timer is clamped to zero. It cannot
  become a negative stale countdown after a large dt.

## Separation from rendering page cache

`zombie_visual_decision.c` selects the display state/time from gameplay
fields. It only allows garlic to visually preempt an **active** Garg throw or
necro cast, so unrelated Bungee/Snorkel/Balloon priorities are unchanged.
`zombie_sprite.c` still owns all page readiness and full-pose replay by
pool slot and generation; a missing PNG may show the prior complete pose
but cannot pause the `throw_t`, `necro_cast_t` or gameplay callbacks.

## Regression checks

- `tools/host_probe/probe_zombie_special_interrupt.c` exercises the
  **actual production policy header** with a minimal Zombie stub:
  all hold causes, resume, death/ash/squash abort, one-shot crossing,
  preserve already-released Imp and independent necro cooldown.
- `tools/host_probe/check_zombie_visual_decision.py` tests
  freeze-time stability, garlic visual interruption and recovery,
  death interrupting Fire/Necro, plus previous visual action tests.
- `tools/check_render_phase.py` guards presence of interrupt policy in
  both ability handlers, use from death and the visual garlic preemption.
- CI workflow includes both host suites but its current GitHub runner
  allocation issue is **still unresolved**: `runner_id=0`, `steps=[]`.

## Unverified work

No full VitaSDK compilation, VPK install, or PSV hardware testing was run for
this increment. Run the host checks first when Actions is available:

```sh
python3 tools/check_render_phase.py
python3 tools/host_probe/check_zombie_visual_decision.py
cc -std=c11 -O2 -Wall -Wextra -Werror -I native/src/battle \
  tools/host_probe/probe_zombie_special_interrupt.c -o /tmp/pvzh-interrupt
/tmp/pvzh-interrupt
```

Then test at least: before/after Garg Fire release frame, freezing during
Fire, freeze while necromancer is casting, thaw/resume, garlic reaction during
either action, death/ash before release, and death after release. Compare frame
times and graphic layering on 100/200/300-zombie scenes separately.
