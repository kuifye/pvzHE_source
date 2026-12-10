# App scene / battle outcome flow: 2026-11-21

Base: `5d6b445b9ad1c46572ccab11d9a5b94f94bfcd97` (`main`).
Branch: `refactor/app-scene-result-flow-20261121`.

## Scope and boundaries

This is a **private application orchestration** refactor. It does not change
`battle_plants.c`, `battle_zombies.c`, `Game` structure layout, check-point
format, assets, game rules or reward amounts.

- `app.c` retains the `App` state, public APIs, audio HUD coordination and
  frame-level scene/update dispatch.
- `app_scene_flow.inc` owns target routing, leave hooks and scene enter handlers.
- `app_battle_flow.inc` owns battle-side credits, first-clear milestones,
  round handoff, result routing and reward/achievement writes.

The `.inc` files are **included once by `app.c`**, rather than separately
compiled. This is intentional: `s_level_override`, `s_survival_resume`,
`s_skip_seed_setup`, and `s_rake_pending` remain private to one translation
unit. A separate `.c` migration requires an explicit `AppFlowContext` /
transaction interface first; it should not start by exporting these flags as
unrestricted globals. No CMake source additions are necessary.

## Transition contracts retained

1. **Pick entry, new game:** prewarm, `battle_start`, apply coins/shop,
   then either auto-enter Vase/IZM or start the normal picker.
2. **Pick entry, survival handoff:** `pick_enter_resume` **without**
   `battle_start`, so the existing world, formation and cooldowns survive.
3. **Battle entry, checkpoint recovery:** consume `s_skip_seed_setup`,
   clear pending rake accounting and leave restored seeds/board untouched.
4. **Battle entry, new seeds after survival selection:** change seeds, clear
   `s_survival_resume`, resume the wave manager; do **not** place a fresh rake.
5. **Shop soft-return:** consume `s_goto_skip_enter` before the enter
   dispatcher, including when nested `app_goto` calls occur.
6. **Leaving a battle:** keep map overrides through survival selection only;
   scene-specific leave hooks and cache/history reset stay before enter.
7. **Audio:** stop previous scene SFX after enter dispatch, then apply shop
   SFX and music using **actual** `app.scene` (nested enter can redirect).

## Battle result / credit ordering

```text
battle_set_zen_loot_enabled
battle_update
optional survival checkpoint_tick
  -> collect rake, coins, chocolate, zen pots
  -> record survival / IZM / Vase endless first-clear
  -> survival round_end -> checkpoint and resume picker (early return)
  -> dispatch RESTARTED, WIN, PICK_CARDS, SELECT_LEVEL, MAIN_MENU, LOSE, QUIT
```

- Survival WIN: record completion, route to survival tab, reset survival state,
  clear checkpoint before changing scene.
- Challenge first WIN: fill award, check first-clear marker, grant challenge
  coins once, save and route to award/challenge tab.
- Puzzle/other minigame WIN: record completion, clear award state, route to
  the appropriate modes tab without modifying adventure frontier.
- Adventure WIN: fill award, mark completion, monotonically advance unlocked
  frontier, save before award/next-level navigation.
- Survival QUIT: save precise mid-wave checkpoint before survival reset;
  LOSE deliberately invalidates that checkpoint.

## Guardrails and limits

- `native/pc/test_app_scene_flow_contract.py` checks the phase ordering,
  resume gates, scene redirects, result routing and reward paths.
- `native/pc/test_night_picker_rules.py` was adjusted to read the extracted
  production routing block rather than assuming it remains inside `app.c`.
- **Not executed in this source-only pass:** VitaSDK build, real battle host
  simulation, emulator/device smoke tests, and failure injection.
- This document describes the **first scene-flow-only extraction**. On
  descendant branch `refactor/app-progress-transactions-20261121`, progress
  failure handling and commit batching were introduced separately. See
  `docs/APP_PROGRESS_TRANSACTIONS_20261121.md` for the later behavioral
  changes, tests and power-loss limitations.
- The extraction itself is not a GPU or FPS optimization. It makes lifecycle
  contracts observable for a subsequent focused integration pass.
