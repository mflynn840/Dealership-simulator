---
noteId: "d86a66c0f8ef11f1b861c33cdc2f50c7"
tags: []

---

# Architecture Decision Records — Production Studio

> Studio-level ADR log. Project-level ADRs live in `Docs/engineering/ARCHITECTURE_DECISIONS.md`.

## ADR-PS-001 — Production management subsystem location and tooling

- Date: 2026-12-16
- Status: Accepted
- Context: Directive requires persistent, recoverable production management for
  10,000 requirements with concurrent agents.
- Decision: Use `Docs/production/` with a SQLite-backed task store
  (`task_store.py`, WAL mode, atomic claims, 4h expiring leases, heartbeats)
  seeded from `TASK_INDEX.jsonl` generated deterministically by
  `index_checklist.py`. Markdown artifacts (PRODUCTION_STATE.md, BLOCKERS.md,
  DEPARTMENT_OWNERSHIP.md, STUDIO_ORGANIZATION.md) are human-readable views;
  the DB is the concurrency-control mechanism.
- Consequences: Agents never contend on Markdown/JSON writes for scheduling;
  recovery after crash = `task_store.py recover`.

## ADR-PS-002 — Dependency graph seeding policy

- Date: 2026-12-16
- Status: Accepted
- Decision: Package-level dependencies derive from (1) explicit cross-references
  in requirement text and (2) a universal dependency on A001 for all Section >1
  packages, honoring the checklist's First Hard Gate. Within-section packages
  may parallelize unless an explicit edge exists. Foundation packages:
  A001, B001, B002, B003, B006, B007, B008, B011.
- Consequences: Scheduling promotes packages to ready automatically when their
  dependencies complete; Section 1 (A001–A015) is the first wave.

## ADR-PS-003 — Worker execution route

- Date: 2026-12-16
- Status: Accepted
- Decision: EP performs orchestration and Windows Editor/MCP work directly
  (MCP sessions are serialized single-owner resources). Independent review and
  bounded implementation packages are delegated to child conversations where
  the profile exposes delegation; otherwise EP executes packages sequentially
  with independent-review passes recorded in the task store evidence field.
- Consequences: No fabricated agent claims; every assignment is real and tracked.
