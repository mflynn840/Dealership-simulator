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

Reconciled 2026-12-19 from the current runtime source, content inventory, design pack, test inventory, and local verification runs. This is a scope classification, not a release certification. Every completion-style claim about a system must map to a row below. Classification rules:

- **Verified-complete** — implemented and covered by tests that have actually passed, with evidence linked.
- **Partially-implemented** — real code exists but documented gates, authority wiring, or coverage remain open.
- **Prototype** — working slice exists but is explicitly prototype-grade (single-path, unwired, or template-derived).
- **Not-implemented** — design exists only in planning documents; no runtime source.

| System / claim | Classification | Evidence (files, tests, or blockers) |
|---|---|---|
| Core domain rules (checked money/quantities, stable IDs, idempotent commands, revisions) | Prototype | Pure C++ rules in `Source/CountySimCore/Public/CountySimCore/`; `bash Scripts/test_cpp_core.sh` passed CTest 1/1 on 2026-12-18. The full Python suite also passed 84/84. Windows integration and release authority checks remain open. |
| Bank / wallet ledger (ECON-01/02) | Prototype | `CountySimCore::Bank` plus UE adapter `Source/TP_VehicleAdv/Economy/CountyBankSubsystem.{h,cpp}`; automation cases in `CountyBankSubsystemTests.cpp`. Caller ID ownership, explicit server-role checks and module ownership remain open audit items (`A004`/`A005`). |
| Construction / parcels (CON-01/02 starter kit) | Prototype | `CountySimCore::Construction` and `UCountyConstructionSubsystem` support parcel claims, placement, businesses and persistence projection. Unit and UE placement tests exist; the full modular construction and utility plan in `Docs/plan/CONSTRUCTION_DESIGN.md` remains open. |
| Persistence | Prototype | UE local save/checkpoint flow is wired through `Source/TP_ThirdPerson/Construction/CountySaveSubsystem.{h,cpp}` and `CountyWorldSaveGame`; `CountyCheckpointTests.cpp` covers checkpoint behaviors. `CountySimCore::JsonWorldStore` remains a separate prototype and is not the UE adapter. SQLite/WAL transactions and dedicated-server durable storage are open. |
| Tutorial guide NPC | Prototype | `Source/TP_VehicleAdv/Tutorial/*` provides a moving subtitle guide and short route. `TutorialRoute::full_route()` includes a fuel stop in pure C++; the UE guide still uses only the short route and has no durable multiplayer progress or speech backend. Core tests passed in the current CTest run; UE graph/spawn tests were not run in this checkpoint. |
| Police dispatch | Prototype | `Source/TP_ThirdPerson/Combat/CountyPoliceDispatchSubsystem.{h,cpp}` assigns a single available vehicle and advances an incident through a timer-driven resolution. Multi-unit coordination, dedicated dispatch coverage and full case/evidence review remain open. |
| Combat / firearms / health | Prototype | `Source/TP_ThirdPerson/Combat/*` contains firearm definitions, projectiles, training, health, presentation and HUD paths, with source automation coverage in combat test files. Seated/cockpit presentation, network authority, packaging and sustained performance remain open. |
| Vehicles | Partially-implemented | The dealership targets 8 sporty passenger models and 9 personal/work utility models; semi, bus and refuse truck are 3 county fleet special orders. On commit `bd2801df`, the Windows UE 5.9 Development Editor build and `EnterpriseCounty.Gameplay.DealershipCatalogLanAndNpcHeads` passed (25 asset-version warnings). A fresh 28-second PIE capture and local Qwen 4 review confirmed the centered arrival instruction no longer crosses the Sports/Utility headings. Qwen's low-confidence quest/minimap concern was checked at 2s and 4s and in a dense 1.5–5.5s review; the text sits below the map, so it was triaged as a false positive. GitHub run `50478198528` passed source tests and the UE 5.9 Shipping cook, then published [`installer.exe`](https://github.com/mflynn840/Dealership-simulator/releases/download/build-2ccf3b6e2268/installer.exe) in release [`build-2ccf3b6e2268`](https://github.com/mflynn840/Dealership-simulator/releases/tag/build-2ccf3b6e2268) (1,984,652,233 bytes). Individual driving/handling, cabin fit, packaged gameplay, and multiplayer gates remain open. |
| Character appearance / retargeting | Prototype | `Source/TP_ThirdPerson/Character/*` and `Source/CountySimUI/*` provide the appearance catalog, customization state and first/third-person view toggle. Compatibility and rendered character-creation/retargeting review remain open. |
| Settings / UI widgets | Prototype | Graphics, controls, character creation, phone, marketplace and LAN widgets live under `Source/CountySimUI/` and feature modules. Automation cases cover graphics limits, appearance, marketplace and checkpoint UI; current screenshot review is pending. |
| County map / world content | Prototype | `Lvl_CountyDrivingSandbox` has a dense mixed forest and town understory: 21,661 added trees across 28 variants, 227,463 grass placements, 6,517 bushes and 1,096 rocks. The dealership clearing excludes generated vegetation and five legacy grass/bush actors were removed. Human PIE review and local Qwen 4 review confirm the showroom apron stays clear; performance gates remain open. The detailed, visited 5 km county and A001 gates remain open. |
| 19 roles / business catalog | Prototype | Runtime includes 14 `ECountyBusinessType` entries, 24 employee roles, six pure-C++ business activities, specialized `CountyDomains` workflows and quest lines. This is a broad logical slice; the 19 distinct physical role loops and parity requirements in `Docs/plan/BUSINESS_CATALOG.md` are not complete. |
| Law & crime | Prototype | Abstract agency cases, world policy and opt-in scenario controls exist in `CountySimCore::CountyDomains`; dispatch and combat provide additional bounded gameplay paths. Full case lifecycle, evidence permissions, justice progression and policy data registry remain open. |
| Medical / death | Prototype | Health and clinic-visit state exist in `Source/TP_ThirdPerson/Combat/*` and `CountySimCore::CountyDomains`; resident health/death state is represented in `CountyPopulation`. Treatment breadth, respawn/lifecycle, UI and persistent authoritative multiplayer behavior remain open. |
| NPC simulation | Prototype | `CountySimCore::CountyPopulation` provides bounded deterministic schedules, health/death state and checkpoint capture; `UCountyPopulationSubsystem` projects residents through world anchors. Household budgets, reviewed county anchor coverage and larger acceptance loads remain open. |
| Production / logistics | Prototype | `CountySimCore::BusinessOperations` supports bounded retail/restaurant/factory/farm/laundry/arcade cycles; `CountyDomains` adds warehouse manifests, fuel and contractor flows; construction integrates specialized workflows. Full item registry, physical task coverage and multi-site logistics remain open. |
| Multiplayer (solo + 30-player LAN at 1.0) | Prototype | `UCountyLanSessionSubsystem` and the lobby UI support Null-provider LAN host/search/join/direct-connect and clamp lobby size up to 30. Gameplay replication, two-client authority regression and 30-client load tests remain open. |
| Voiced NPC dialogue | Prototype | Campaign quest audio playback/subtitles have authored voice assets and `County.Quests.CampaignVoiceCatalog` asserts 324 unique campaign recordings. The tutorial guide is subtitle-only; resident dialogue coverage and human-reviewed mix/consent registers remain open. |
| Performance profiling | Not verified | The gates are defined in `Docs/plan/PERFORMANCE_BASELINE.md`; no current Windows packaged-session profile and frame-time/memory report has been captured. Record a Windows baseline before changing this status. |
| Windows packaging / release | Prototype | Windows package workflow exists in `.github/workflows/` and has previously produced an installer, but the newest tree-fix workflow did not complete its Windows package job. Current commit packaging and release publication are not verified. |
| Online readiness | Prototype | The LAN session slice is present, but replication, recovery, server authority, 30-client load, and online readiness gates from `Docs/plan/ONLINE_READINESS.md` have not passed. |

**Test evidence status.** Historical runs are recorded in `Docs/PHASE_0_STATUS.md`. Current WSL, Windows Editor and packaged runs for this reconciliation are pending; no test result is inferred from a source declaration. The new MCP video recorder and tutorial route/index changes require the checks listed in `Docs/engineering/GAMEPLAY_VIDEO_QA_SOP.md` before acceptance.

**Known scope corrections made by this reconciliation.** The earlier matrix missed the UE local checkpoint system, NPC schedule core, specialized business domains, LAN sessions, marketplace, and campaign voice path. These now appear as prototypes with explicit scope limits. `Docs/PHASE_0_STATUS.md` is retained as historical evidence and does not prove current completion. The GDD (`Docs/plan/Enterprise_County_GDD_v0.2.md`) remains the design intent; no system is marked verified-complete here.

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
