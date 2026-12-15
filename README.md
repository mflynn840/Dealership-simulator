# Enterprise County

**Status:** Production-planning and prototype-foundation project for a persistent first-/third-person Unreal Engine 5.9 economic sandbox. It is **not release-ready**. Do not interpret design documents, configuration files, prototype assets, or a successful compile as completed gameplay.

## First Hard Gate

The current first task is `A001` in `Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md`: repair the user-reported Windows Unreal Editor **“No scene loaded”** startup failure. Do not begin broad feature/content expansion until three cold launches reliably open the intended populated county map, the automated map smoke test passes, and video/frame evidence is reviewed.

## Approved 1.0 Direction

- Complete persistent `5 km × 5 km` county: urban center, commercial/civic/industrial areas, rural farms, wilderness/connectors, lake, and lakefront properties.
- All 19 required roles; every operating business is reachable, enterable, visitable, navigable, and connected to a real gameplay loop.
- Prioritize driving, shooting, construction, policing, NPC interaction, and convincing animation.
- Solo and 30-player LAN play at `1.0`; clean architecture for later online dedicated-server deployment.
- Grounded, detailed realism; free-Fab-first asset/animation pipeline, with original Blender/performance work when free approved assets do not meet quality.
- Fully voiced NPC dialogue through benchmarked free/self-hostable AI models only, with consent/licensing, subtitles, and offline fallback.
- Every player-facing system requires automated real-input gameplay video, authoritative assertions, inspected frames, and designated human art/audio approval before release.

The definitive decisions and change-control rules are in `Docs/plan/PRODUCT_DECISIONS.md`.

## Current Reality

The repository contains prototype/partial foundations including `CountySimCore` types, bank/construction slices, vehicle/character/combat/tutorial implementations, configured assets, map-generation tooling, and focused tests. Significant work remains across authoritative multiplayer, durable persistence, runtime data consumption, complete business/NPC/law/medical systems, full world content, animation, audio, UI, online readiness, performance, packaging, and production review. The standalone `CountySimCore` test now passes using a user-local `nlohmann_json` package, but the prototype JSON store's Unreal `RapidJSON`/`nlohmann` integration split remains explicitly open in checklist package `A007`.

`Docs/PHASE_0_STATUS.md` is restored historical evidence from 2026-12-14. Its observations must be revalidated; it does not override current audit findings or the master checklist.

## Development Workflow

1. Read root `AGENTS.md`, `Docs/plan/README.md`, the relevant domain specification, `Docs/engineering/DEPENDENCIES.md`, and `Docs/engineering/FRAMEWORK_USAGE.md`.
2. Load `Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md` into `Tools/ProductionReadinessDashboard/index.html` and start the next unblocked task.
3. Follow `Docs/engineering/GAMEPLAY_EVIDENCE_PROTOCOL.md`; create real automated gameplay evidence and obtain required human review before closing player-facing work.
4. Use `PROMPT.md` when assigning autonomous implementation work to another agent.
5. Update code, tests, documentation, data/asset provenance, ADRs, and evidence state together. Record unrun Windows work as `NOT RUN` with its concrete blocker.

### Editor and Build Safety

- Keep source in the Ubuntu WSL checkout, but **do not launch/build with the Linux Unreal Editor or Linux Unreal command-line workflow**.
- Before any Unreal validation, verify that the configured Windows project copy contains the WSL source revision.
- Use only the configured loopback-only Windows Unreal Editor through the local Unreal MCP bridge. Never expose MCP or project files to a LAN/public network.
- Do not use direct build/run commands from stale docs. The relevant package/workflow owns the current Windows command and evidence requirements.

## Production Control Documents

- `Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md` — 250 work packages and 10,000 atomic delivery gates.
- `Docs/plan/PRODUCT_DECISIONS.md` — owner-approved release direction and change control.
- `Docs/plan/MAP_DETAIL_BIBLE.md` — county detail, visitability, interior, and route requirements.
- `Docs/plan/ANIMATION_QUALITY_BIBLE.md` — action coverage, animation quality, free-asset, and Blender rules.
- `Docs/plan/CONTENT_RATING_AND_SAFETY_POLICY.md` — mature-content and player-protection boundaries.
- `Docs/plan/PERFORMANCE_BASELINE.md` — quality-first Windows profiling and release evidence.
- `Docs/plan/ONLINE_READINESS.md` — 30-player LAN and later online-server gates.
- `Docs/plan/NO_WIPE_OPERATIONS_COVENANT.md` — persistence, backup, migration, and player communication commitments.
- `Docs/engineering/GAMEPLAY_EVIDENCE_PROTOCOL.md` — mandatory automated video and human-review procedure.
- `Docs/engineering/quality_registers/README.md` — schemas for animation, world, mechanics, and voice coverage.
- `Docs/engineering/AI_CONTENT_GOVERNANCE.md` — AI voice/content provenance, consent, licensing, and review.
- `Tools/ProductionReadinessDashboard/README.md` — local evidence, blocker, and human-approval dashboard.
- `PROMPT.md` — copy-paste autonomous agent execution prompt with subagent rules.

## Architecture Expectations

- `CountySimCore` holds pure C++ domain rules; Unreal code owns presentation, integration, physics, rendering, input, and networking adapters.
- Server authority owns money, stock, property, health, cases, task leases, custody, and other persistent gameplay state.
- Use checked integer currency/quantities, stable IDs, revisions, idempotent commands, receipts, permission checks, durable transactions, migrations, backups, and reconciliation.
- Use Blueprints for configuration/presentation; avoid monolithic Character and Level Blueprints or client-authored authoritative state.
- Reuse approved Unreal frameworks. Any new plugin, library, online backend, AI model, Fab asset, or other dependency requires verified compatibility/license/security evidence and registry updates.

## License

Proprietary project. Third-party assets and generated outputs require recorded provenance and approved licensing before production use.
