---
noteId: "12dbaf70f8f111f1b861c33cdc2f50c7"
tags: []

---

# Enterprise County

## Download & Play (Standalone Release)

- **Windows Standalone Installer (GitHub Releases):** Download [`installer.exe`](https://github.com/mflynn840/Dealership-simulator/releases/latest/download/installer.exe) directly from [GitHub Releases](https://github.com/mflynn840/Dealership-simulator/releases/latest) and run it — single-file self-extracting installer containing the complete playable game.
- **Repo Root Installer (`installer.exe`):** [`installer.exe`](./installer.exe) in the repository root installs from local files when `Installers/payload/Windows` is present, or automatically downloads `installer.exe` from GitHub Releases.
- **Ubuntu Linux Installer:** `./Installers/ubuntu/install_enterprise_county.sh`
- **Controls Highlight:** `[Up Arrow / P]` Smartphone (Plots, BuildMart, Businesses, HR, Dealership, Catalog) · `[B]` Build Mode · `[M]` Full County Map · `[Tab]` Weapon Wheel · `[F4]` LAN Co-op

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

## Current Reality — Verified Feature Matrix

Reconciled 2026-12-16 by checklist package `A002` (static source, documentation, and test review only; no Unreal Editor or build was run for this reconciliation). Every completion-style claim about a system must map to a row below. Classification rules:

- **Verified-complete** — implemented and covered by tests that have actually passed, with evidence linked.
- **Partially-implemented** — real code exists but documented gates, authority wiring, or coverage remain open.
- **Prototype** — working slice exists but is explicitly prototype-grade (single-path, unwired, or template-derived).
- **Not-implemented** — design exists only in planning documents; no runtime source.

| System / claim | Classification | Evidence (files, tests, or blockers) |
|---|---|---|
| Core domain rules (checked money/quantities, stable IDs, idempotent commands, revisions) | Partially-implemented | `Source/CountySimCore/Public/CountySimCore/{Types,Bank,Construction,RuntimeContracts}.h`; tests in `Tests/Unit/CountySimCoreTests.cpp` (`test_money_and_quantity`, `test_command_idempotency`, `test_expected_revisions`); last recorded pass 2026-12-14 (`Docs/PHASE_0_STATUS.md`) — revalidation **NOT RUN** on Windows |
| Bank / wallet ledger (ECON-01/02) | Partially-implemented | `Source/CountySimCore/{Public/CountySimCore/Bank.h,Private/Bank.cpp}`; UE bridge `Source/TP_VehicleAdv/Economy/CountyBankSubsystem.{h,cpp}`; automation tests `EnterpriseCounty.Economy.Bank.WalletCommands`, `EnterpriseCounty.Economy.Construction.Placement` in `Source/TP_VehicleAdv/Tests/CountyBankSubsystemTests.cpp`; open P0 audit items: caller-supplied IDs, no server-role guard, economy authority inside the vehicle module (master checklist Section 1; packages `A004`/`A005`) |
| Construction / parcels (CON-01/02 starter kit) | Partially-implemented | `Source/CountySimCore/{Public/CountySimCore/Construction.h,Private/Construction.cpp}`; test `test_construction_claim_and_place` in `Tests/Unit/CountySimCoreTests.cpp`; starter-kit scope only — full modular construction per `Docs/plan/CONSTRUCTION_DESIGN.md` not implemented |
| Persistence (JSON world store) | Prototype | `Source/CountySimCore/{Public/CountySimCore/JsonWorldStore.h,Private/JsonWorldStore.cpp}`; round-trip test `test_json_world_store_round_trip`; **not wired into any UE module** (no reference outside `CountySimCore`); SQLite/WAL/backup/migration guarantees of `Docs/plan/PERSISTENCE_DESIGN.md` absent; open in packages `A007` and Section 1 |
| Tutorial guide NPC | Partially-implemented | `Source/CountySimCore/Public/CountySimCore/TutorialGraph.h` + `Source/TP_VehicleAdv/Tutorial/*`; automation tests `EnterpriseCounty.Tutorial.Guide.Graph` / `.Spawn` in `Source/TP_VehicleAdv/Tests/TutorialGuideTests.cpp`; `TutorialRoute::full_route()` currently degrades to the short route (`Source/CountySimCore/Private/TutorialGraph.cpp`); no durable authoritative progress, no speech backend |
| Police dispatch | Prototype | `Source/TP_ThirdPerson/Combat/DispatchSubsystem.{h,cpp}` (single vehicle per incident, timer-driven auto-resolve); no dedicated dispatch tests; multi-vehicle coordination gate open (`Docs/PHASE_0_STATUS.md`) |
| Combat / firearms / health | Partially-implemented | `Source/TP_ThirdPerson/Combat/*` (firearms, projectiles, health, training range, HUD); automation tests `EnterpriseCounty.Combat.*` in `Source/TP_ThirdPerson/Combat/*Tests.cpp`; seated pose, cockpit visibility, first-person hands, firearm presentation, packaging, multiplayer and performance gates explicitly open (master checklist Section 1) |
| Vehicles (starter car, cargo van, offroad/sports template chassis) | Partially-implemented | `Source/TP_VehicleAdv/{County,OffroadCar,SportsCar,Components}/*`; automation tests `EnterpriseCounty.Vehicle.*` in `Source/TP_VehicleAdv/Tests/VehicleFeatureRegressionTests.cpp`; template variants still shipping in-module (quarantine tracked in package `A003`) |
| Character appearance / retargeting | Partially-implemented | `Source/TP_ThirdPerson/Character/*`; automation tests `EnterpriseCounty.Character.AppearanceCatalog`, `EnterpriseCounty.Player.OnFootFirstThirdPersonToggle` |
| Settings / UI widgets | Partially-implemented | `Source/CountySimUI/*` (graphics, controls, character customization); automation test `EnterpriseCounty.Settings.GraphicsFramePacingCapsAndVSync` |
| County map / world content | Prototype | Default map `Lvl_CountyDrivingSandbox` (`Config/DefaultEngine.ini`, `Content/County/Maps/`); sandbox/proving-ground only — versioned vertical-slice county map per `Docs/plan/MAP_DETAIL_BIBLE.md` not created (master checklist Section 1; package `A001` hard gate) |
| 19 roles / business catalog | Not-implemented (design only) | Specified in `Docs/plan/BUSINESS_CATALOG.md` and GDD §05; no role/business runtime source in `Source/` |
| Law & crime, medical/death, NPC simulation, production/logistics | Not-implemented (design only) | Specs in `Docs/plan/{LAW_AND_CRIME,LIFECYCLE,NPC_SIMULATION}.md` and `Config/CountyWorld/{law_justice_definitions,medical_death_definitions,npc_ai_definitions}.json`; no runtime C++ consumes these JSON definitions (verified by source search); data-driven registry open in master checklist Section 1 |
| Multiplayer (solo + 30-player LAN at 1.0) | Not-implemented | Target in `Docs/plan/{MULTIPLAYER_ARCHITECTURE,ONLINE_READINESS}.md`; no replication/two-client tests in `Source/` or `Tests/` |
| Voiced NPC dialogue | Not-implemented | Direction in README "Approved 1.0 Direction" and `Docs/engineering/AI_CONTENT_GOVERNANCE.md`; no voice source or voice coverage register entries yet |
| Performance / packaging / online readiness | Not verified | Gates in `Docs/plan/{PERFORMANCE_BASELINE,ONLINE_READINESS}.md`; profiling and packaged Win64 runs **NOT RUN** (Windows path owned by another agent) |

**Test evidence status.** Last recorded verification is `Docs/PHASE_0_STATUS.md` (2026-12-14): Windows Editor build SUCCESS, core C++ tests 11/11 PASS, Python tests 62/62 PASS, UE automation tests compiled. Those results predate the current uncommitted source changes and the `A001` map-repair gate; treat them as historical until re-run on the configured Windows path. Current static inventory: 11 test functions in `Tests/Unit/CountySimCoreTests.cpp`, 16 UE automation tests across 8 `*Tests.cpp` files, 65 Python test functions across 8 `Scripts/test_*.py` files.

**Known claim corrections made by this reconciliation.** (1) The standalone `CountySimCore` test suite passes with a user-local `nlohmann_json` package, but the Unreal module declares `RapidJSON` without a verified nlohmann distribution path — open in package `A007`; never present host-only JSON setup as production verification. (2) `Docs/PHASE_0_STATUS.md` labels tutorial, persistence, and dispatch "COMPLETED"; per the rules above those are at best partially-implemented/prototype and must be revalidated before any completion claim. (3) The GDD (`Docs/plan/Enterprise_County_GDD_v0.2.md`) is explicitly "Proposed, not implemented"; no GDD system may be described as finished without a matrix row above marked verified-complete.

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
