# Application progress commits and reward transactions (2026-11-21)

Parent branch: `refactor/app-scene-result-flow-20261121`.
Working branch: `refactor/app-progress-transactions-20261121`.
Only `app.c`, application battle flow, profile UI and host tests are in scope.

## Motivation and changes

Before this patch, six progress-only shop purchase routes debited currency
and mutated owned inventory in memory but returned success regardless of
`app_save_progress()`. A failed write thus allowed players to see purchased
goods that had never reached the save file. Additionally, battle pickups
could independently save rake stock, money, chocolate and coin fallback
several times in one frame.

**Progress-only shop commits:** `app_purchase_next_slot`,
`app_purchase_shop_feature`, `app_purchase_rake`,
`app_purchase_shop_orig` (normal/rake), and
`app_purchase_shop_packet` now snapshot their changed fields, apply the
existing shop policy, and return success **only if one progress record
containing both debit and inventory commits**. On failure they restore all
changed fields. This never allocates an entire `App` on the Vita stack.

**Marigold exception:** The potted marigold purchase already commits
`ProgressRecord` and `ZenRecord` through
`zen_save_with_progress` / `save_record_write_pair` (a journal with
recovery on read). Keep that existing transaction; do not replace it with
an unsafe progress-only write or two unrelated saves.

**Battle credits:** Rake spending, coin and chocolate credit, a
full-garden coin fallback, and the three endless first-clear markers mark
a local change flag. They yield **one attempted progress write per
`app_battle_update`** for these categories; independent Zen and
achievement saves retain their own lifecycles. A terminal WIN may
require a second write to commit its newly acquired completion.

**Transient failure retry:** `app_save_progress` records failure and
retries the latest current `App` snapshot no more frequently than every
2 seconds of ordinary app update. No stale blob is queued. Profile
create/switch/delete is blocked if the previous profile still has an
uncommitted progress write; the user can retry when storage is
writable. A failed shop purchase may leave a redundant retry of its
*rolled-back* state; it cannot reapply the failed purchase.

**Victory transaction:** Adventure completion, unlock frontier and
challenge first-clear currency all reside in one ProgressRecord.
If its commit fails, restore the prior completion entry/count, coins,
and unlock frontier. Keep the battle result pending and retry the
completion at a bounded 2-second cadence **without calling
`battle_update` again**. A successful commit is required before
opening the award screen, advancing an adventure level, returning to
the mode menu or clearing a won survival checkpoint.

## Important limits

- This adds **write-failure handling**, not a new on-disk save schema.
  The current `.dat`, `.bak` and `.tmp` handling remains unchanged.
- `fflush` + close + rename is **not equivalent to an fsync-backed
  power-loss guarantee** on all filesystems. Do not claim power-cut
  durability until device-appropriate flush semantics are verified.
- **Cross-record** achievement unlocks, Zen-plant placement and survival
  checkpoints are NOT globally atomic with `ProgressRecord`; the
  marigold progress/Zen pair is the existing exception.
- A persistent storage failure cannot magically preserve unsaved
  income across process termination. Retrying protects transient
  errors during the same process; provide a visible storage warning in
  a later dedicated UI pass if required.
- A first-clear marker already at the maximum completed-record capacity
  follows the prior no-new-marker behavior. Its separate capacity policy
  is outside this refactor.
- This is intended to lower blocking writes on dense pickup frames, but
  no FPS or wear reduction is asserted without measurement.

## Regression checks

- `native/pc/test_app_purchase_atomicity.py`: extracts production
  purchase functions, injects failure/success and asserts currency and
  inventory rollbacks and exactly-once writes.
- `native/pc/test_app_win_commit_retry.py`: extracts production
  settlement routines and checks challenge first-clear currency,
  adventure unlock rollback, repeated success and navigation gating.
- `native/pc/test_app_scene_flow_contract.py`: updated to require
  explicit terminal WIN retry dispatch and failure rollback.
- Existing picker-routing test continues using the extracted scene
  policy.

Source changes and static contracts were inspected; **host C builds,
VitaSDK build and PS Vita gameplay have not been run in this turn**.

## Required device verification before merge

1. Buy card slot, feature, normal rake, original item, packet, and
   potted marigold; reload a profile and verify both stock and debit.
2. Inject a failed progress write. Purchase must report failure and
   retain prior currency/stock; successful retry must purchase once.
3. Inject failure at first challenge victory commit; ensure no
   extra coin grant after subsequent retry or reboot.
4. Fail an adventure clear commit; the level and reward must not
   advance until storage recovers. Check that replaying an earlier
   stage never regresses unlocked progress.
5. Stress pickup bursts; verify one progress save for the credit
   group per frame, plus any independent Zen/achievement/terminal
   writes, and profile switch refusal while a progress retry is
   outstanding.
6. Recheck survival quit / loss / round handoff, and intentional
   checkpoint invalidation after a *committed* completed run.
