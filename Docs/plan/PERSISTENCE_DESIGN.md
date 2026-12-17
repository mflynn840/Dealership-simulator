---
noteId: "a102a2e0f5e011f1a30b47a8b5ed7f95"
tags: []

---

# Persistence, database, recovery and no-wipe policy
v0.3 | Owns durable storage and migration | Depends on CORE, WORLD, NET


> **Cross-cutting camera requirement:** The playable character must support switching at runtime between first-person and third-person views while on foot. This applies across all gameplay domains; vehicle camera modes are separate. See `PLAYER_LIFE_DESIGN.md` LIFE-02 for behavior and `TESTING_SPECIFICATION.md` LIFE-02 for acceptance checks.

> **Production architecture guardrail:** Assign behavior to the correct Unreal Gameplay Framework class and small, reusable Actor Components. Decouple with interfaces, delegates, and scoped subsystems; separate data from logic; organize assets by feature; keep Character and Level Blueprints small. Follow [CORE_ARCHITECTURE.md](CORE_ARCHITECTURE.md) and [TESTING_SPECIFICATION.md](TESTING_SPECIFICATION.md).

## DB-01 | Storage strategy
Single authoritative server process, SQLite transactional database on local SSD, WAL mode, synchronous FULL for acknowledged economic writes, foreign keys enabled per connection, one writer serialized; benchmark chosen binding and local filesystem. No network-shared live database, no concurrent servers opening same world for writing. OS lock + world UUID ownership guard. Read projections use snapshots/read connections, avoid long transactions starving WAL checkpoint. World state normalized relational tables and append-only domain event/journal history; do not implement full event sourcing unless later justified. Current state + audit log are canonical together; checkpoint/replay tests. Static definitions versioned external manifest, world stores content hash and referenced definition version. Persist IDs, state, rules and logical transforms, not raw UObject memory. Binary save for transient graphics only if explicitly versioned, not economic authority. No passwords/secrets in world event payload.

## DB-02 | Minimum relational schema
SQL-like logical definitions, not final migration script. All mutable aggregate tables include revision and timestamps; UUID TEXT or 16-byte BLOB consistently chosen; integer cents/qty with CHECK constraints; use FKs, unique keys and indexes. Tables reference stable aggregate IDs; deletion restricted for financial/legal history. Soft delete `status=Closed/Archived` where needed.

| Table (primary key) | Important columns / constraints |
|---|---|
| world_meta(world_id) | schema_version, content_hash, sim_time, clock_policy, last_seq, next_due, policy_version |
| accounts(account_id), characters(character_id) | unique auth_subject, account FK, status, appearance, health, town, pose |
| households(household_id), npcs(npc_id) | wallet FK, household FK, needs, RNG state, location |
| wallets(wallet_id) | owner_ref/type, balance_cache>=0, currency; unique owner/kind |
| journal_tx(tx_id), journal_line(tx_id,line_no) | command_id unique, seq, reason, ledger account, signed amount; sum validated in transaction |
| companies(company_id), memberships(company_id,member_id) | wallet FK, type, status, role/capabilities, shares |
| agencies(agency_id), shifts(shift_id), employment(employment_id) | budget wallet, worker, role, schedule, status, scope |
| parcels(parcel_id), deeds(parcel_id), leases(lease_id) | polygon, zoning, owner, lien, tenant, terms, status; one active unit lease |
| buildings(building_id), modules(module_id), placed_objects(object_id) | parcel FK, def/version, transform, condition, support/port edges separate |
| containers(container_id), lots(lot_id), reservations(reservation_id) | owner/custody, limits, lot qty>=0, reserved qty<=qty; capacity validated |
| machines(machine_id), jobs(job_id) | object FK, recipe version, state, progress, escrow, output reservation, unique completion ID |
| vehicles(vehicle_id) | title, pose, cargo container unique, fuel>=0, condition, appearance |
| offers(offer_id), orders(order_id), order_lines(order_id,line_no), shipments(shipment_id) | quantities, escrow FK, terms, accepted qty<=ordered, status, manifest refs |
| tasks(task_id), scheduled_events(task_id,event_kind) | holder, lease_epoch, due_sim_time, state, progress, RNG counter; due index |
| permits(permit_id), incidents(incident_id), cases(case_id), evidence(evidence_id), outcomes(outcome_id) | policy version, agency scope, event refs, unique case/event evidence, unique executed outcome |
| audit_log(log_id), admin_log(log_id) | actor, scope, reason, target, seq, result, UTC; append-only |
| domain_events(seq) | unique event_id, command_id, type, payload_version, sim_time, payload |
| command_receipts(actor_id,command_id) | request_hash, result, committed_seq, created_at; unique composite |
| migration_history(version) | migration checksum, applied_at, input/output content hash |

Indexes: `(status,due_sim_time)` scheduler, `(container_id,item_id,expiry)` lots, `(item_id,town_id,status)` offers, `(owner,status)` deeds/company, `(company_id,period)` returns, `(agency_id,status)` cases, `(actor,created_at)` audit. Use numeric internal ledger accounts, FK owner mapping with validated typed refs; polymorphic owner references validated by domain invariants if SQL FK cannot express. Never serialize entire economy as a single JSON blob. JSON columns only for bounded versioned structured payloads/appearance/config, schema validated. Build plan, utility graph, title shares, tax filing, service appointments, policy records and content aliases extend schema via domain migrations, not separate database. Store all foreign keys in authoritative data model.

## DB-03 | Commit protocol and durability
On command: begin immediate single-writer transaction; dedup receipt; read/check revisions and permissions; compute postings/inventory changes; update rows + revisions; append domain events and journal; update world last_seq and scheduler as needed; insert receipt; commit; publish. A successful response means commit returned successfully. If ambiguous storage error, return retryable and resolve via receipt on retry; never reapply blindly. If process dies after commit before ack, reconnect same command ID returns receipt. If dies before commit, rollback, no visible partial change. Keep receipts for all non-idempotent economic/mutation commands for world lifetime or archived indexed lookup; if pruning in future prove no replay window, not arbitrary 24h TTL. Domain event sequence monotonic global, one command may emit multiple consecutive events; event publication after commit, readers catch up from sequence if missed. Ledger and material consistency checks inside transaction for affected entities; daily global reconcile detects corruption. Mark read-only or stop authority on invariant violation, backup current state for investigation, never silently rewrite balances. Correct via explicit reviewed reversal/repair transaction.

Durable world clock checkpoint once per real second or batch, due tasks committed in order; avoid saving all actor positions every frame. Vehicle last safe pose and bounded fuel checkpoint as VEH; trade state always durable. On boot load meta, validate schema/content, recover SQLite, reconstruct logical queues from DB, reconcile expired leases/reservations by policy, rebuild read projections, verify ledger/cache and material summary, then admit. No catch-up simulated while process down. Idempotent scheduled task completion stored same transaction. Transient NPC/actor render entities reconstructed; clear old network session and seat leases safely, not delete inventory. Offline real timers evaluate policy with current UTC; monotonic real clock during process and bounded sanity checks against system clock changes.

## DB-04 | Backups, restore and migrations
Automated consistent SQLite backup API/checkpoint verified method, not naive copy live DB files. Default hourly snapshot on local separate path (24 retained), daily 14, weekly 8, monthly 12; at least daily encrypted backup to independent physical storage configured by admin. Backups include database, manifest, schema/content versions, config policy, checksum and committed sequence; secrets separately protected. Validate restore into temporary world, run integrity and reconciliation, compare row counts and last sequence, then mark valid. Atomic rename temp archive after verification. Disk space monitor; fail closed if durable writes unavailable, alert admin. Target normal process crash RPO 0 acknowledged economic commits assuming healthy durable storage, disk failure RPO ≤1h with independent hourly backup configured (daily-only offsite RPO up to 24h), RTO ≤30min for pilot restore measured. Don't promise recovery of data not backed up. Regular restore drill monthly and before major update.

Migration workflow: drain joins and transactions, consistent pre-update backup, run migration on copy, integrity and invariant checks, compare economic totals/IDs, update content aliases, run old-world regression, then atomically switch active save after approval. Schema versions monotonic; migration scripts checksummed, transactional when possible, explicit data mapping. No destructive column/asset deletion without reversible transform/archive. If migration fails retain original untouched, restore matching engine/content build. Rollback of acknowledged gameplay after update requires admin notice and loss accounting, never silently overwrite. Handle missing content IDs via approved compatibility alias/tombstone visual placeholder that preserves stock/title, not delete. World history append-only; compress/archive events by sequence while maintaining journal/evidence/receipt lookup. Retention policy case/administrative records and player privacy explicit, not indefinite personal data by default. No scheduled wipes; development test worlds separate disposable fixtures.

## DB-05 | Tests and operational checklist
Inject failure before each write/commit boundary for purchase, build, job complete, title, case penalty; kill process after durable commit before ack; replay command 100x; restore snapshot and compare canonical digest; duplicate/missing FKs, out-of-range integer, invalid template, expired task; simulated disk full and corrupt copy; migration vN->vN+1 preserves counts/values; backup restore from independent disk; two server process lock rejection. Assert no acknowledged economic mutation lost under normal crash assumptions, no duplicate currency/stock, no stale actor ownership. Use SQLite integrity check plus domain reconciliation. Report p95 commit latency target <25ms normal pilot, WAL growth, backup time, restore time. Ship tools for backup/verify/restore with explicit world path and confirmation; do not run destructive recovery on original by default.

## DB-06 | Local gameplay checkpoints

The solo game and local listen host use the existing Unreal SaveGame boundary for checkpoint recovery. The title and pause menus present Manual Save 1–3 and Autosave. The GameInstance save subsystem carries the selected payload into a fresh county world. The host's authoritative construction and quest owners capture a single game-thread snapshot. The checkpoint carries the resident's pose, health, cosmetic appearance, controller-owned equipment and reserve, onboarding flags, quest progression, supported NPC death IDs, placed modules and machines, delivery orders, player-created blueprints, and the live wallet, business, service, and legal agency tables. Layout actors reconstruct from persistent IDs and records. The stored simulation time keeps pending production deadlines consistent across travel.

An automatic request runs after world initialization, mission completion, or 900 seconds of active gameplay. Unsafe states defer the write until the living host character is on foot and the world is ready. The timer excludes a paused solo session and the title screen. The current on-foot requirement means the initial checkpoint for a new solo character can occur after the drive-in sequence. Hosts can select a save before starting a LAN world. Loading into an active LAN simulation is disabled.

The game thread serializes the checkpoint to bytes, then a worker writes a length-checked, SHA-1-digested envelope into the target directory. Replacement uses a flushed temporary file and platform rename. A prior good copy is retained for recovery and is internal to its slot. Legacy world-only state can appear in Manual Save 1 and migrates with the new world providing the missing character fields. No inventory, wallet, or gameplay changes occur on the disk worker.

This checkpoint is the recovery path for the current playable slice. DB-01 through DB-05 still govern the independent transactional database, long-running world durability, and operations targets. Per-player LAN identity and checkpoints across reconnects, full persistent vehicles, transient police/customer reconstruction, the broader criminal record, and database migration/crash drills need their own acceptance evidence.
