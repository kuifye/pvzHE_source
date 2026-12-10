# Profile catalog refactor — separate Draft PR

Scope: `native/src/profile.c` only. No Plant, Zombie, render, input or
existing `save_record.h` changes.

The former ~92-line compressed catalog module now separates:
- FNV-1a checksum and raw A/B catalog validation
- parity copy selection and verified writes
- profile file path ownership (five records × main/.bak/.tmp = 15 files)
- init/create/rename/select steps
- delete slot-file removal, subsequent-file relocation, catalog name mapping,
  rollback-after-catalog-write failure, and second-catalog refresh

**Disk compatibility contract:** `Catalog` binary field order, padding,
`PROFILE_MAGIC`, FNV-1a byte span, generation selection, file suffixes,
playerNN numbering, main/.bak/.tmp ordering, and public API stay unchanged.
No schema bump or migration is necessary for this refactor.

**Known existing hazard, deliberately not changed:** `profile_delete`
irreversibly calls `remove()` before committing the new catalog. A
`rename()` error partway through the subsequent slot shifts does not roll
back earlier moves, while a failed catalog write invokes only a best-effort
reverse move. This can leave files out of sync with their catalog slot names.
Fixing it safely requires a journal/staging protocol and deliberate fault
injection, not a cosmetic refactor.

## Host smoke test

Run `python tools/test_profile_catalog_host.py` with a C compiler installed.
It compiles the real `profile.c` against a temporary save root; tests
creating/selecting/renaming accounts, deleting the middle account with all 15
files per later player, reloading the dual-copy catalog, and refusing to
reuse an orphaned save slot. It never accesses the Vita save directory.

**This test has not been executed as part of the connector-only refactor.**
It does not cover power-loss, cross-filesystem renames or write-failure
injection; these are prerequisites before changing deletion semantics.
