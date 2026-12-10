# Survival checkpoint metadata integrity / round-commit hardening

Date: 2026-11-21  
Parent: `refactor/app-progress-transactions-20261121`  
Branch: `refactor/checkpoint-validated-commit-20261121`

## Confirmed baseline defects

- In checkpoint V4, checksum was `hash(header bytes BEFORE checksum)`,
  then map and stored Game blocks. `level_name`, `wave_idx`, `loop`,
  `seed_count`, seed IDs and `BattleSurvivalState` appear **after** the
  checksum field and were not covered. This let a corrupted but
  range-valid header be presented as an authentic checkpoint.
- The old `battle_checkpoint_query` returned success after reading the
  header alone. A truncated or corrupt block payload could still
  trigger the mode-page resume prompt; `load()` would reject it later.
- The app round-end handoff called `battle_checkpoint_mark_saved()` and
  entered the picker **even if** `battle_checkpoint_save(0)` failed.
  The one-shot `battle_survival_round_end()` event was already consumed.

## Changes

1. V5 checksum covers *all* header bytes except the checksum field itself,
   followed by the full map and each nonzero Game block. The binary header
   layout and Game serialization are unchanged. V4 checksum remains
   supported on read; new saves always emit V5.
2. Query validates complete payload using a fixed 4KiB read buffer and a
   small map allocation. The mode page invokes checkpoint query on input
   (when entering survival), **not** every draw frame, avoiding continuous
   disk scans.
3. Header validation additionally rejects unterminated level names and
   non-boolean mid-wave/at-pick flags. Load rejects non-0/1 map entries,
   checksum mismatches, incomplete data, and trailing unexpected bytes.
4. Round-end handoff enters the picker and marks a saved wave **only after**
   a successful write. On failure, the App world is paused and retries
   every 2 seconds without re-running `battle_update`; this preserves
   the same board, cooldowns and wave state for the retry.
5. An explicit scene exit or profile reload clears both round-end checkpoint
   retry state and terminal-victory commit retry state. A later unrelated
   battle therefore cannot inherit the old pending operation.

## Compatibility and limits

- Old V4 checkpoints remain readable if their structural fields and
  original prefix/body checksum pass; V4 **cannot retrospectively
  authenticate its unprotected metadata**. Saving anew upgrades to V5.
- The format still serializes the raw `Game` structure; same-size C
  layout/semantic changes require an explicit version bump.
- A checksum is an accidental-corruption detection mechanism, not a
  maliciously tamper-resistant signature.
- `fflush`/`rename` are not a universal durable-to-power-loss guarantee
  (no filesystem-specific fsync or two-slot checkpoint rotation yet).
- Automatic wave-clear checkpoints still avoid per-frame retry on error
  to prevent repeated heavy I/O; the new retry specifically handles the
  one-shot round handoff. If storage remains unwritable, that handoff
  cannot proceed and currently has no dedicated user-facing error panel.
- This is a correctness hardening pass, not a measured frame-time gain.

## Added/updated regression coverage

- `native/pc/test_checkpoint_metadata_integrity.py` extracts production
  integrity routines into a small host C harness and exercises legitimate
  V4/V5 snapshots, corruption of V5 metadata, malformed map values,
  truncated block payloads and trailing bytes.
- `native/pc/test_app_scene_flow_contract.py` now guards that a failed
  round checkpoint does not mark a saved wave or advance to the picker,
  and that retry is checked before running another battle frame.

## Merge acceptance

Run host checks and VitaSDK build, then inspect the following scenarios
on a device or trusted simulator: V4 snapshot resume, V5 resume,
interrupted/partial saves, a forced round-end write failure followed by
successful retry, and multiple profile slots. Validate that query I/O
runs only on selection and that no resume prompt appears for truncated
payloads. The host checks and device acceptance **have not been executed
in this connector-only edit session**.
