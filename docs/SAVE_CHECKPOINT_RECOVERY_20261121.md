# SaveRecord / survival checkpoint recovery (2026-11-21)

## Branch & dependency

Working branch: `refactor/save-record-checkpoint-recovery-20261121`.

Parent: `refactor/profile-catalog-lifecycle-20261121` (PR #16).
PR #17 app scene-flow remains independent. No Plant or Zombie behavior changed.

This is a storage-safety follow-up, **not yet a validated release**.

## Storage contracts

### `save_record.h`

- `save_record_read_one` reads into a temporary candidate. Only a full,
  checksum-valid record (including EOF and successful fclose) is copied to
  the caller. A failed read leaves the supplied object unchanged; a valid
  backup can then replace it.
- Existing `SaveRecordHeader`, version 1, magic values, `.dat/.bak/.tmp`,
  purchase journal, and `SavePair` structures are unchanged.
- Pair journal commit semantics are unchanged: a verified, promoted
  `playerNN_purchase.txn` is authoritative until both Progress and Zen
  records have been promoted. Journal replay remains idempotent; the
  journal must not be treated as a new purchase on every application start.
- A purchase commit is not synonymous with OS power-loss durability:
  `fflush` + `fclose` + `rename` are not a verified `fsync` guarantee on
  PS Vita. A durable platform-specific flush policy is still needed.

### `battle_checkpoint.c`

- New files write checkpoint version **6**. V6 checksum covers the
  header before AND after `checksum` (level, seeds, wave summary and
  survival state), plus the sparse block map and nonzero Game blocks.
- Readers still accept v4 and v5 checkpoints **only when the raw
  `sizeof(Game)` agrees**. Those legacy formats lacked full-header
  checksums and cannot gain that guarantee retroactively. A Game layout
  mismatch deliberately refuses unsafe reinterpretation.
- `query()` now validates the entire sparse file, including map values
  (only 0/1), nonzero block count, payload checksum and trailing EOF.
  This prevents presenting a truncated payload as resumable.
- `load()` uses the same verification and does not mutate `Game g`,
  seeds or survival globals until it has validated the private snapshot.
- Save writes a temporary image, rereads/verifies it, then rotates a valid
  old primary to `.bak` before promoting `.tmp`. Reads prefer a complete
  primary and fall back to complete `.bak`. Failed promotion attempts
  a rollback; failed rollback can still leave the backup available.
- A successful load or save may be marked committed. Failed writes do
  not mark a wave saved; automatic retries happen only after **120
  eligible cleared-wave update calls**, never on every frame. This is a
  frame-count bound, not a wall-clock retry interval.
- `clear()` removes current, backup and temporary images and now returns
  an error if any removal fails (including unreadable/non-ENOENT errors).
  Its return value is not yet used by the existing app callers.

## Explicit outstanding risks / integration gates

1. **App clear failure (P1):** PR #17 and current main call
   `battle_checkpoint_clear()` without checking the status. A failed
   deletion can leave an old resumable checkpoint behind. Wire the new
   return value into app new-game, restart, loss, completion, and quit
   policies before considering the lifecycle fully safe. Do not claim
   this is fixed merely because clear now reports failure.
2. **App round-end failure (P1):** app calls `save(0)` then
   `mark_saved()` and moves to the card picker. The verification flag
   now prevents marking an unsuccessful write as saved, but the app still
   advances without handling it. A retry/safe UI policy belongs in the
   app-integration change, not a silent save-layer rewrite.
3. **PR #16 account deletion (P0):** PR #16's 15-file rename/delete
   strategy can orphan `playerNN_purchase.txn` and
   `playerNN_survival_ckpt.dat[.bak/.tmp]`, as well as damage file
   mappings on partial moves. Merge or reconcile a stable physical-slot
   catalog (the separately developed `profile-stable-slots` branch)
   before enabling deletes on real user saves. The current branch does
   not silently alter PR #16's profile storage scheme.
4. **Power loss:** No device-level atomic rename/directory flush or
   fsync guarantee established. A/B backup protects a class of partial
   writes and corruption, not all power failures.
5. **V4/V5 compatibility:** V4/V5 snapshots with matching Game size can
   be read, but their unprotected metadata can still be corrupt. V4
   snapshots will not load after the Plant/Mote Game layout expansion
   that changes `sizeof(Game)`. Do not set an old version number to
   bypass this check.
6. **Performance:** Full snapshot validation adds reads at save/query
   and can cause storage I/O spikes. Profile snapshot sizes and worst
   checkpoint save duration on physical PSV before a release; do not
   infer a measured FPS result from this change.
7. **No binary schema migration:** This patch does not convert a
   checkpoint containing old Game member offsets to a new layout.

## Validation / failure-injection plan

A standalone host test is provided:
`python3 tools/host_probe/check_save_checkpoint_recovery.py`.

- It compiles the real `native/src/save_record.h` consumer and tests
  valid read, corrupt-primary backup recovery, all-invalid buffer
  unchanged, committed purchase journal overlay and idempotent replay.
- The checkpoint portion is **source-contract assertions only**, not a
  compiled or executable battle checkpoint integration test.

Still required before merge:
- Run the host probe, full native source-contract tests, VitaSDK
  compilation/link, and VPK boot/gameplay smoke.
- Add a production-compiled checkpoint fixture with a mock `Game`,
  seeded sparse map, truncated/corrupt body, invalid header metadata,
  bogus map, bad checksum, appended bytes, invalid primary plus valid
  backup and both-invalid failure. Verify no writes to live `Game` on
  any failure.
- Inject write/open/flush/rename/remove faults at every boundary;
  ensure a previous checkpoint remains recoverable. Distinguish the
  incomplete-clear case and the inability to persist during a permanent
  full-disk condition.
- Validate the survival flow: first clear, mid-wave quit, round-end
  card pick, restored wave, repeated reload, loss, restart and final win.
- Stress 200/300 Zombies and measure frame-time outliers during actual
  checkpoint writes; compare the 120-eligible-frame retry policy.
- Check old v4/v5 with the **same** Game layout and ensure a different
  layout is refused.

**Verification status in this work:** connector-based source inspection
and mechanical brace/invariant checks only; no C/Python script executed,
no VitaSDK compile, no VPK link, and no physical PS Vita test.
