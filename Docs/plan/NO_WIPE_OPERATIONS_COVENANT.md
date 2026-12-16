---
noteId: "b1ba85f3f8e011f1b861c33cdc2f50c7"
tags: []

---

# Enterprise County — No-Wipe Operations Covenant

## Promise

A persistent world is preserved while its host operates and across approved maintenance/migration cycles. The project does not schedule routine wipes. This is a data-integrity commitment, not a promise that corruption, disk failure, or operator error can never cause loss; recovery limits must be honestly communicated.

## Required Operations Controls

- World UUID, content digest, policy hash, schema version, owner, creation date, maintenance state, and backup state are durable and inspectable.
- Admin maintenance drains joins/commands, warns players, stops only at a safe commit, creates and verifies a backup, applies a reviewed migration, runs reconciliation, and records outcome/rollback decision.
- Backups use the approved transactional storage method, independent retention, checksums, restore drills, access control, disk-space monitoring, and explicit RPO/RTO evidence.
- Migration scripts are versioned, checksummed, reversible where feasible, tested on a copy, and preserve stable IDs, ownership, receipts, ledgers, stock, cases, vehicles, parcels, and content aliases.
- Admin, moderator, law-enforcement gameplay, and economy authorities are separate; every exceptional action is scoped, logged, reviewable, and reversible under policy.

## Player Communication

Publish maintenance notice, known issue, outage, recovery, data-loss, compensation, and appeal templates. Never silently overwrite an acknowledged player state. If restoration loses data, state the affected window, evidence, recovery options, and owner decision truthfully.

## Release Gate

No persistent-world release until independent backup restore, migration, two-server lock rejection, crash-after-commit, disk-full, corrupt-copy, receipt replay, and reconciliation exercises pass with recorded evidence.
