# Application scene flow: non-Plant/non-Zombie refactor

Branch: `refactor/app-battle-update-phases-20261121`

## Boundaries

- `app_route_scene_request()`: gallery guard, mode picker back-routing,
  survival card-backtrack disposal and temporary map override cleanup.
  Executes **before** reading the previous scene.
- `app_scene_enter()`: the unchanged scene enter switch, including
  `SCENE_PICK`'s direct vase/IZM battle routes and preservation of live
  `Game` state during survival continuation. `app_goto` owns leave hooks,
  skip-enter consumption, scene assignment, audio stop/open/close and music.
- `app_update_battle()`: battlefield pre-checks and `battle_update`,
  post-update checkpoint tick, credits, first-clear bookkeeping, then result.
- `app_battle_consume_credits()`: rake, coins, chocolate, Zen pots.
  **Each existing `app_save_progress()` call remains in the same place**;
  grouping them into one save is deliberately deferred (changes failure
  semantics and journal ordering).
- `app_battle_record_first_clears()`: survival, IZM and vase first clear.
- `app_battle_finish_event()`: small ordered event dispatcher; individual
  restart, win, pick-card, select/main-menu, and loss/quit outcomes maintain
  their own distinct rules.

## Preservation contract

- No battle engine, plant or zombie code was changed.
- No mode priority, scene event, timer, reward amount or save order changed.
- The old `break` statements exited only the `SCENE_BATTLE` switch arm;
  extracted early return statements now exit the outcome helper, after which
  `app_update()` still updates achievements and coin HUD.
- `app_goto()` remains recursive in preset-card modes, by design.
- Survival checkpoint and seed-setup skip flags retain original ordering.
- Shop PICK soft-return does not execute `pick_enter` or `battle_start`.

## Deferred testing

`python tools/check_app_scene_flow.py` contains static ordering contracts;
it does **not** execute the state machine. Before merging, use host and PSV
end-to-end checks: adventure clear with/without plant reward; challenge first
clear vs replay; vase, IZM, minigame and survival success/quit/lose/restart;
survival between-wave re-pick and mid-wave checkpoint restore; shop open/back
while card picking; coin, rake, chocolate and Zen pots crossing a scene
transition. Test every branch with and without a pending skip-enter flag.
