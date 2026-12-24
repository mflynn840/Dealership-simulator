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

## Fresh-machine development setup

From an Ubuntu 24.04 WSL2 checkout, run `./setup.sh` to install source tooling, initialize submodules and Git LFS, install dashboard test dependencies, and check Windows Unreal/Fab prerequisites. Epic account sign-in is required to install UE 5.9 and the licensed vehicle packs. See [the full setup guide](Docs/engineering/DEVELOPMENT_SETUP.md).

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

Reconciled 2026-12-22 against the runtime source, content inventory, and recorded test evidence. Gameplay and infrastructure rows describe the available prototype scope. Verification dates identify the revision that was exercised.

- **Verified-complete** — implemented and covered by tests that have actually passed, with evidence linked.
- **Prototype** — a working slice exists, with production gates, breadth, or evidence still open.
- **In progress** — this change is being integrated and awaits verification.
- **Verification pending** — a project quality gate is open.

| System / claim | Classification | Evidence (files, tests, or blockers) |
|---|---|---|
| Core domain rules (checked money/quantities, stable IDs, idempotent commands, revisions) | Prototype | Pure C++ rules in `Source/CountySimCore/Public/CountySimCore/`; `bash Scripts/test_cpp_core.sh` passed CTest 1/1 on 2026-12-18. The full Python suite also passed 84/84. Windows integration and release authority checks remain open. |
| Bank / wallet ledger (ECON-01/02) | Prototype | `CountySimCore::Bank` plus UE adapter `Source/TP_VehicleAdv/Economy/CountyBankSubsystem.{h,cpp}`; automation cases in `CountyBankSubsystemTests.cpp`. Caller ID ownership, explicit server-role checks and module ownership remain open audit items (`A004`/`A005`). |
| Construction / parcels (CON-01/02 starter kit) | Prototype | `CountySimCore::Construction` and `UCountyConstructionSubsystem` support parcel claims, placement, businesses and persistence projection. Unit and UE placement tests exist; the full modular construction and utility plan in `Docs/plan/CONSTRUCTION_DESIGN.md` remains open. |
| Persistence | Prototype | UE local save/checkpoint flow is wired through `Source/TP_ThirdPerson/Construction/CountySaveSubsystem.{h,cpp}` and `CountyWorldSaveGame`; `CountyCheckpointTests.cpp` covers checkpoint behaviors. `CountySimCore::JsonWorldStore` remains a separate prototype and is not the UE adapter. SQLite/WAL transactions and dedicated-server durable storage are open. |
| Startup and first dealership mission | In progress | The existing startup prototype has a title flow, character setup, EC 98.7 drive-in, and Town Hall registration. The requested opening, first-save changes, taxi and mentor call are tracked under [START-01 through START-03](Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md#startup-and-first-dealership-mission). The revised flow requires a Windows playthrough and cold save/load check. |
| Tutorial guide NPC | Prototype | `Source/TP_VehicleAdv/Tutorial/*` provides a moving subtitle guide and short route. `TutorialRoute::full_route()` includes a fuel stop in pure C++; the UE guide still uses only the short route and has no durable multiplayer progress or speech backend. Core tests passed in the current CTest run; UE graph/spawn tests were not run in this checkpoint. |
| Police dispatch | Prototype | `Source/TP_ThirdPerson/Combat/CountyPoliceDispatchSubsystem.{h,cpp}` responds to incidents with deputies, tracks wanted state, and checks traffic on authority. Dedicated dispatch coverage, coordinated vehicle response, and the full case lifecycle remain open. |
| Combat / firearms / health | Prototype | `Source/TP_ThirdPerson/Combat/*` contains firearm definitions, projectiles, training, health, presentation and HUD paths, with source automation coverage in combat test files. Seated/cockpit presentation, network authority, packaging and sustained performance remain open. |
| Vehicles | Prototype | `Source/TP_VehicleAdv/TP_VehicleAdvPawn.cpp` implements Chaos driving, seat interaction and camera modes. The dealership targets 8 sporty passenger models, 9 personal/work utility models, and 3 county fleet special orders. On `bd2801df`, the Windows UE 5.9 Development Editor build and `EnterpriseCounty.Gameplay.DealershipCatalogLanAndNpcHeads` passed with 25 asset-version warnings. The associated 28-second PIE recording and reviewed frames verified the showroom labels. Individual handling, cabin fit, packaged gameplay, and multiplayer gates remain open. |
| Character appearance / retargeting | Prototype | `Source/TP_ThirdPerson/Character/*` and `Source/CountySimUI/*` provide the appearance catalog, customization state and first/third-person view toggle. Compatibility and rendered character-creation/retargeting review remain open. |
| Settings / UI widgets | Prototype | Graphics, controls, character creation, phone, marketplace and LAN widgets live under `Source/CountySimUI/` and feature modules. Automation cases cover graphics limits, appearance, marketplace and checkpoint UI; current screenshot review is pending. |
| County map / world content | Prototype | `Lvl_CountyDrivingSandbox` has a dense mixed forest and town understory: 21,661 added trees across 28 variants, 227,463 grass placements, 6,517 bushes and 1,096 rocks. The dealership clearing excludes generated vegetation and five legacy grass/bush actors were removed. Human PIE review and local Qwen 4 review confirm the showroom apron stays clear; performance gates remain open. The detailed, visited 5 km county and A001 gates remain open. |
| 19 roles / business catalog | Prototype | `CountyConstructionTypes.h` defines 14 business types and 24 employee roles. `CountyBusinessSpecialized.cpp`, the phone UI, quests, and pure-C++ `BusinessOperations` and `CountyDomains` provide shared operations and role-specific slices. Physical site loops and NPC/player parity across all 19 roles remain open. [Business implementation tracker](Docs/businesses/BUSINESS_MASTER_IMPLEMENTATION_TRACKER.md) |
| Law & crime | Prototype | Abstract agency cases, world policy and opt-in scenario controls exist in `CountySimCore::CountyDomains`; dispatch and combat provide additional bounded gameplay paths. Full case lifecycle, evidence permissions, justice progression and policy data registry remain open. |
| Medical / death | Prototype | `UCountyHealthComponent` and `UCountyCombatLifeComponent` handle injury and death. `UCountyConstructionSubsystem::CompleteClinicVisit` handles the clinic interaction, and `CountyPopulation` represents resident health and death. Treatment breadth, respawn/lifecycle, UI and persistent authoritative multiplayer behavior remain open. |
| NPC simulation | Prototype | `CountySimCore::CountyPopulation` provides bounded deterministic schedules, health/death state and checkpoint capture; `UCountyPopulationSubsystem` projects residents through world anchors. Household budgets, reviewed county anchor coverage and larger acceptance loads remain open. |
| Production / logistics | Prototype | `CountySimCore::BusinessOperations` supports bounded retail/restaurant/factory/farm/laundry/arcade cycles; `CountyDomains` adds warehouse manifests, fuel and contractor flows; construction integrates specialized workflows. Full item registry, physical task coverage and multi-site logistics remain open. |
| Multiplayer (solo + 30-player LAN at 1.0) | Prototype | `UCountyLanSessionSubsystem` and the lobby UI support Null-provider LAN host/search/join/direct-connect and clamp lobby size up to 30. Gameplay replication, two-client authority regression and 30-client load tests remain open. |
| Voiced NPC dialogue | Prototype | Campaign quest audio playback/subtitles have authored voice assets and `County.Quests.CampaignVoiceCatalog` asserts 324 unique campaign recordings. The tutorial guide is subtitle-only; resident dialogue coverage and human-reviewed mix/consent registers remain open. |
| Performance profiling | Verification pending | The Windows tier, frame-time, loading, memory and VRAM gates require a current packaged-session capture. [Performance baseline](Docs/plan/PERFORMANCE_BASELINE.md) · [Startup renderer and quality register](Docs/engineering/STARTUP_VISUAL_QUALITY.md) |
| Windows packaging / release | Prototype | Run `50478198528` passed source checks and the Windows UE 5.9 Shipping cook, then published an installer for `2ccf3b6e`. The current checkout needs its own build/cook result. [Installer release](https://github.com/mflynn840/Dealership-simulator/releases/tag/build-2ccf3b6e2268) |
| Online readiness | Prototype | The LAN session slice is present, but replication, recovery, server authority, 30-client load, and online readiness gates from `Docs/plan/ONLINE_READINESS.md` have not passed. |

The verification results above belong to their recorded runs. The revised startup and current release require their own evidence. [Historical setup and results](Docs/PHASE_0_STATUS.md) · [Gameplay video QA](Docs/engineering/GAMEPLAY_VIDEO_QA_SOP.md)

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
