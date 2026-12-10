# Profile + application persistence lifecycle integration

Working branch: `refactor/persistence-lifecycle-integration-20261121`.
Parent: PR #18 on top of PR #16. PR #17's scene/result source was
re-applied here, **not merged into main**; the original PR #17 is unchanged.
The independent `profile-stable-slots` and `app-progress-transactions`
implementations were reviewed and selectively reconciled into this branch.

## P0: Stable physical player identity

- V1 positional catalog is read and converted to V2 physical-slot mapping.
  The catalog row is a UI index; its `slots[]` entry is the immutable
  playerNN on disk. No other player's files are renamed when a row is
  deleted.
- Existing V1 records keep the same playerNN physical ownership after
  migration. The two alternating checksummed catalog copies must both
  commit the deletion before reclaiming the **explicitly removed slot**.
  If mirroring fails, retain removed player's files and refuse ambiguous
  reuse. New player allocation skips any occupied/orphaned slot.
- A global sweep of unreferenced files is deliberately prohibited:
  unknown orphan records may represent recoverable data from a damaged
  older catalog. A crash after a catalog commit but before safe cleanup
  may leak one physical slot until manual recovery; this is safer than
  destroying an unknown player's files.
- Slot recognition covers 23 variants: five record kinds times three
  copies (15), purchase journal plus backups/temp (3), survival checkpoint
  primary/backup/temp (3), and checkpoint deletion tombstone/temp (2).
- `scene_profiles` refuses create/delete/switch if the current profile
  has an uncommitted progress snapshot. `app_reload_profile` drops
  old-profile retry state only AFTER such gated transition.

## P1: Survival checkpoint commit boundaries

- PR #18 provides full sparse-snapshot validation, legacy-layout checks,
  A/B backup reads, V6 header checksum and bounded failed-write retry.
- `battle_checkpoint_clear()` is now a two-phase logical deletion:
  create/flush/rename `survival_ckpt.deleted` first, then remove
  primary/backup/temp, remove the tombstone last. Recovery refuses a
  snapshot when **any** tombstone exists, including a damaged one.
  A failed cleanup leaves the tombstone in place, so an old backup
  cannot be accidentally offered as a valid resume.
- New survival game refuses entry until old checkpoint clear succeeds.
  Resume failure requires successful cleanup before falling back to a
  fresh pick screen.
- If round-end save, pause-exit save, restart clear, loss clear or win
  clear fails, `app` holds a pending event. It retries every 2 seconds
  without re-running `battle_update`, consuming credits or advancing
  to a new scene. The underlying battle remains frozen until persistence
  succeeds; this is a safety trade-off, not yet a polished error UI.
- A BattleResult of `BATTLE_RESTARTED` already resets the world in
  `battle_update` before it reaches app. On failed clear this branch
  freezes that new world rather than running more frames against the
  old persisted checkpoint; it must be tested on Vita.
- Win-side progress settlement is committed before the winning survival
  checkpoint is removed.

## P1: Progress and rewards

- Progress-only purchases now restore live balance/inventory when the
  single-record commit fails. The marigold purchase keeps the existing
  Progress+Zen journal semantics.
- A failed ProgressRecord write is retried using the **latest App**
  snapshot rather than stale data. Account changes flush pending writes
  before altering the profile path.
- Battle rake/coin/chocolate/fallback credits are batched into one
  progress write per ordinary update. Independent Zen saves remain
  separate; a terminal win may require a second commit.
- Challenge first-clear reward, adventure unlock frontier and completion
  markers are rolled back together on a failed write, with the one-shot
  outcome kept pending. Replaying a completed challenge cannot grant
  the first-clear coins twice.

## Regressions to test, not assumed resolved

- No code or fault-injection test was executed through this connector.
  Source structure and change boundaries were inspected but neither
  C compilation, VitaSDK/VPK, nor real PSV gameplay has been validated.
- Run `python tools/test_profile_catalog_host.py` and
  `python native/pc/test_profile_stable_slots.py`, then
  `python native/pc/test_app_purchase_atomicity.py`,
  `python native/pc/test_app_win_commit_retry.py`,
  `python tools/host_probe/check_save_checkpoint_recovery.py`,
  `python tools/check_app_scene_flow.py` and
  `python tools/check_persistence_integration.py`.
- Inject failure at each profile catalog write, tombstone creation,
  primary/backups unlink, checkpoint tmp promotion, record write/flush,
  progress settlement and journal replay. Repeat with forced reboot.
- Test quitting mid-wave, victory, defeat, pause-menu return, survival
  round handoff, restart from battle and modes, and all profile
  create/switch/delete flows with 2-8 accounts.
- Check the 200/300-zombie scene for checkpoint save-time spikes;
  full-file validation is intentionally slower than header-only query.
- No verified `fsync`/directory flush guarantee on PSV. Marker + rename
  protects interrupted logical deletion when the writes reach disk, but
  this is **not** a proven hard power-cut guarantee across all filesystems.
- No migration for structurally different `Game` layouts; V4/V5 raw
  snapshots load only if `sizeof(Game)` matches and legacy metadata
  remains subject to its original checksum limitation.
- The pending-save freeze needs a visible storage-error status and a
  graceful recovery/cancel UX before general release.
- Separate achievement/Zen/checkpoint records are not one global
  multi-record transaction, apart from the existing Progress+Zen pair.

## Merge sequencing

1. Preserve main; do not fast-forward it to this Draft branch.
2. Review/merge PR #16, then PR #18, then this stacked integration PR
   once complete host/Vita validation is available.
3. Do not independently merge PR #17's old `app.c` over the integrated
   branch; its scene-flow changes have been carried here. Reconcile or
   close the duplicate PR after validation.
4. Rebase against Plant/Zombie branch checkpoints after their interface
   contracts are frozen. V6 checkpoint still cannot read old Game layouts.
