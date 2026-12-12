---
noteId: "a09d0340f5e011f1a30b47a8b5ed7f95"
tags: []

---

# Enterprise County | Coding agent operating contract
v0.3 | Put at repository root or reference from root AGENTS.md


> **Cross-cutting camera requirement:** The playable character must support switching at runtime between first-person and third-person views while on foot. This applies across all gameplay domains; vehicle camera modes are separate. See `PLAYER_LIFE_DESIGN.md` LIFE-02 for behavior and `TESTING_SPECIFICATION.md` LIFE-02 for acceptance checks.

> **Production architecture guardrail:** Assign behavior to the correct Unreal Gameplay Framework class and small, reusable Actor Components. Decouple with interfaces, delegates, and scoped subsystems; separate data from logic; organize assets by feature; keep Character and Level Blueprints small. Follow [CORE_ARCHITECTURE.md](CORE_ARCHITECTURE.md) and [TESTING_SPECIFICATION.md](TESTING_SPECIFICATION.md).

## 1. Mission and source of truth
Build Enterprise County as a reliable, high-fidelity first- and third-person cooperative persistent economic sandbox. Read `Docs/plan/Enterprise_County_GDD_v0.2.md` and `Docs/plan/README.md`, then the owning domain specs and `Docs/plan/CORE_ARCHITECTURE.md`, `Docs/plan/TESTING_SPECIFICATION.md`, and `Docs/plan/IMPLEMENTATION_ROADMAP.md` before coding. Paths are relative to the repository root. Preserve all 19 required roles in the master design. Do not reinterpret logical NPC placeholders as polished gameplay. The supplied docs are proposed design, not installed code. Verify actual repository state, engine version, compiler, tools and APIs before implementing. Never invent existing functions, file paths, test results or screenshots. No unsupported dependencies, unapproved licenses, secrets or real-world operational crime/medical instructions. Use fictional abstract scenario mechanics and NPC-only crisis role baseline.

## 2. Architecture rules (mandatory)
- Player camera can switch between first- and third-person while on foot. Vehicle cockpit/chase views remain independent. Camera mode is local presentation state and never changes server authority.
- One authority for funds, stock, property, ownership, health, cases and task leases. Client UI and animation never create economic state. No duplicate private business ledger or stock implementation.
- Pure C++ domain simulation independent of Unreal actors; headless and rendered gameplay share same commands and rules. UE native systems for rendering, movement, physics, nav, networking, animation where compatible. Blueprints presentation/config, no direct authoritative wallet writes.
- Checked int64 cents and base quantities, stable UUIDs, versioned content IDs, fixed-point rates; no float money. Atomic transaction includes rows, ledger, reservations, events, receipt, scheduler. Idempotent commands, revisions, permission checks on server. No hidden free goods, buyers, wages, grants or NPC capacity. Explicit external boundary and finite budgets.
- NPC/player parity via task leases; no two physical/aggregate executions. NPC reserve coverage based on measured demand and fulfilled capacity, not player count. Existing ownership persists on logout. No routine world resets; migrations and verified backups mandatory.
- Server policy and authorization separate from moderation; no unrestricted police powers, client-trusted evidence, or rewards for harm. No automatic illegal activity in lawful-only mode. No real-world drug manufacturing, theft techniques, attack tactics, evasion, or clinical instructions.
- Use curated assets with recorded provenance/license, compatible dimensions/materials/skeletons. Editor tools scoped, no secrets/external data or destructive operations without owner permission. Lock binary assets and maps before editing. Never report placeholder art as polished.

## 3. Workflow for each task
1. Inspect actual code, git status, relevant docs and tests. Identify domain owner, REQ IDs, existing types/interfaces, engine version and dependencies. 2. Create a short plan listing exact files/modules to change, commands and acceptance tests, assumptions and rollback/migration. If ambiguity materially affects interface/security, ask owner; otherwise use explicit provisional defaults in README and document assumption. 3. Write/extend failing tests first for critical state and authorization, including negative/concurrency/restart paths. 4. Implement minimal cohesive feature, reuse native and existing systems; avoid unrelated refactors. 5. Run build and targeted tests using actual verified commands; investigate failures, not disable tests or catch exceptions to hide errors. 6. Launch actual game for interactive feature; record input, state assertions, screenshots/clips, profile; independent QA or visual reviewer checks results. 7. Review diff for leaks, ownership, monetary/material invariants, migrations, performance and license. 8. Commit small changes with traceability; integration owner merges after gates. If test/engine unavailable, mark NOT RUN and exact blocker; do not claim completion. Never claim background progress or future delivery without actual task mechanism.

## 4. Proposed agent harness contract
Implement wrappers per TEST-00, not imaginary available APIs. Tools should expose structured result `{status,exitCode,logPath,artifactPaths,commit,configHash}`. Editor adapter allowlist operations search validated asset registry, preview/import approved asset, create/update permitted actor/asset, run tests, capture fixed camera, record clip, get profiler metrics; require explicit project path and ownership lock. Gameplay adapter load disposable world, spawn test actors, submit game commands, drive scripted input, query authorized game state, wait simulated clock, capture. For live world never bypass authority with test hooks; test hooks compile only in test targets and require local test config. Agents on separate worktrees, exclusive asset locks, canonical integration branch, no force-push or destructive checkout/reset. Test fixtures deterministic, logs sanitized, no production save touched.

## 5. Reporting template
```
Task / REQ IDs:
Design sections:
Assumptions / ADRs:
Files changed:
Implementation and state transitions:
Tests executed (exact command, exit, report path):
Tests not run and reason:
Actual screenshots / clips / metrics (if applicable):
Invariants / permission checks:
Migration / compatibility / rollback:
Known limitations and remaining work:
Review outcome:
```
Do not use 'done' unless all applicable gates pass with evidence. Distinguish implemented, build verified, tested, playtested, polished and released. Agent review must not rely on self-reported quality. Human approval required for gameplay feel, art direction, controversial server policies and public release. On failures report concrete repro and next actionable issue. No code was implemented merely by receiving this design pack.

## 6. First task
Read ROAD-01; establish repo/tooling and shared pure simulation contracts, then atomic money/stock transactions and headless NPC tests before building all industries. Resist scope creep. User wants coherent AAA-style graphical and mechanical quality, not a large pile of partially connected prototypes. Every release demonstrates real cooperation, actual economic circulation and persistent state.
