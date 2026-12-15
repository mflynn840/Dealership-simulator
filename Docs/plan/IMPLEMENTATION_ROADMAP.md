---
noteId: "a1178a70f5e011f1a30b47a8b5ed7f95"
tags: []

---

# Implementation roadmap and work packages
v0.3 | Owns sequencing, dependencies and release gates | Depends on all specs


> **Cross-cutting camera requirement:** The playable character must support switching at runtime between first-person and third-person views while on foot. This applies across all gameplay domains; vehicle camera modes are separate. See `PLAYER_LIFE_DESIGN.md` LIFE-02 for behavior and `TESTING_SPECIFICATION.md` LIFE-02 for acceptance checks.

> **Production architecture guardrail:** Assign behavior to the correct Unreal Gameplay Framework class and small, reusable Actor Components. Decouple with interfaces, delegates, and scoped subsystems; separate data from logic; organize assets by feature; keep Character and Level Blueprints small. Follow [CORE_ARCHITECTURE.md](CORE_ARCHITECTURE.md) and [TESTING_SPECIFICATION.md](TESTING_SPECIFICATION.md).

## ROAD-00 | Build order and scope
No time estimate without measured engineering throughput. Milestones are vertical end-to-end gates, not dates. Every package has a responsible owner, review, automated evidence, and changed files. Work in small PRs; do not assign an agent 'make the whole game'. Pin version/config at M0. Track feature status Planned -> Specified -> Implemented -> Tested -> Playtested -> Polished -> Released. NPC logical capacity is not player gameplay completion. Start with private LAN/co-op, small district, one production chain. Huge county and 19 polished roles are long-term scope. The master GDD remains intact; this roadmap chooses staged implementation to avoid fragile gameplay.

| Package | Dependencies | Concrete deliverable / gate |
|---|---|---|
| M0-A Engine setup | none | Pin Unreal Engine 5.9; install and verify the native Linux editor in WSL2, its C++ toolchain, project license terms, and Linux server target |
| M0-B Repository / CI | A | Git LFS for binary assets or chosen Perforce, locks, worktrees, reproducible build wrappers, isolated test worlds, report schema |
| M0-C Agent harness | A,B | verified local editor automation, screenshot/clip capture, asset validation, scoped agent tools, 2-client launch, no invented API |
| M0-D Pure sim contracts | B | CORE types, fake clock, RNG, command bus, in-memory store, basic error/receipt tests |
| M0-E Persistent store | D | SQLite schema, journal, receipts, migrations, backups, crash injection, DB gate |
| M1-A Character / interaction | A,D | first-/third-person on-foot movement with runtime camera switching, item target prompt, carry proxy, server input validation, UI/error flow |
| M1-B Networking | A,E,M1-A | LAN dedicated and listen, account/session, two clients, reconnect and replication, NET smoke |
| M1-C World / land | E,M1-B | 1 district, roads/parcels, deed/lease, map, persistent cells, time and seed loader |
| M1-D Construction | C,M1-A | 12 structural shapes, custom placement, template apply, bills, collision/support, access and utility graph |
| M1-E Registry / assets | M0-C,M1-D | data definition validator, asset catalog, preview meshes, initial building kit, 15 functional stations marked by status |
| M2-A Ledger / market | M0-E,M1-E | wallets, escrow, posting, quotes, tax, contracts, transfer, property transactions, ECON/INV tests |
| M2-B Inventory / production | M2-A,M1-D | containers, lots, reservations, cutter/bench recipes, power/wear, queue, cancel/recovery |
| M2-C NPC economy | M2-A,B | logical households and 92 shift seed, actual buyer demand, service placeholders, regional boundary, headless CLI and metrics |
| M2-D Employees / handover | M2-C | task leases, payroll, job/startup/purchase/lease/agency transition, offline caps and controller |
| M2-E Vehicle / shipment | M2-B,M1-B | van, keys, cargo, driving, fuel/pump, route, pickup/delivery, damage/repair stub |
| M2-F First lawful loop | M2-D,E,M1-E | retailer, factory, builder/landlord, gas service, funded orders, first sale F01/F02, NPC baseline E0 passed |
| M3-A Agency core | M2-F | appointments, dispatch, local police, permits, case evidence, independent review, audit and appeal |
| M3-B Fictional scenarios | M3-A | opt-in abstract contraband/token and theft challenge; NPC authored crisis response optional, no player antagonist baseline |
| M3-C Personal life | M1-A,M2-F,M5-A vehicle/animation compatibility baseline | character customization per [CHARACTER_CUSTOMIZATION_DESIGN.md](CHARACTER_CUSTOMIZATION_DESIGN.md), equipment, housing, health/clinic logical, policy-gated abstract combat, F05; preserve and test locomotion, vehicle occupants, cameras and weapon handling across supported appearance bounds |
| M3-D Three-role slice | M3-A,B,C | 2–4 humans/NPC replacements complete lawful business, optional abstract scenario, audit, case and correction; F04 |
| M4-A Persistent host | M3-D | unattended Linux server, logical jobs, 24h soak, backup/restart/reconnect and migration, DB/NET full gates |
| M4-B Economic stability | M2-D,M4-A | E0–E9, 30-seed baseline/shocks, 5-year runs, explicit balance calibration, no unexplained money/stock |
| M5-A Art / interaction polish | M3-D | reference scenes in both on-foot camera modes and both vehicle views, curated assets, responsive animation/audio, visual gates, performance capture |
| M5-B UX / accessibility | M5-A,M4-A | onboarding, business/agency UI, controller, prompts, accessibility, human playtest; conversational tutorial guide per [tutorial/tutorial_guide_implementation.md](tutorial/tutorial_guide_implementation.md) and [tutorial/introductory_script.md](tutorial/introductory_script.md), F08 |
| M5-C Private release | M4-B,M5-B | packaged clients/server, actual LAN demo, installer/readme, known issues, all critical tests pass |
| M6-A Business expansion | M5-C | restaurant, farm, dealer, full gas, laundromat, arcade, real estate, clinic one at a time with parity gate |
| M6-B Specialized agencies | M6-A as needed,M3-A | distinct fictional FBI and IRS workflows, agency staffing and budgets; full case/filing tests |
| M6-C Content/world expansion | M6-A | additional materials, products, machinery, templates, vehicles, towns, import/export routes, migration |
| M6-D Scalability/public | M6-C | 32+ concurrency measured, stronger secure auth, moderation, policy/content review, no reset |

## ROAD-00A | Framework prerequisites by subsystem

The table below maps planned work to installed framework owners. “Available” does not mean adopted; the precise state and rationale live in [`Docs/engineering/dependencies.json`](../engineering/dependencies.json). Add a dependency only after the owner documents a specific need, compatible platform/license, and test gate.

| Planned subsystem | Primary framework prerequisites | Current state / required gate |
|---|---|---|
| Player movement and camera | Character/Pawn, PlayerController, Enhanced Input, Camera Components, UMG | Current player framework is present; validate both on-foot views and input restoration in PIE/package. |
| Character customization | [Character customization design](CHARACTER_CUSTOMIZATION_DESIGN.md), SkeletalMesh modularization or morph targets, Animation Blueprints, IK Rig/Retargeter, Asset Manager, SaveGame/persistence owner, vehicle seat and weapon compatibility | Initial implemented slice: two body shapes, ten face morph presets, ten hairstyles plus bald, and five selectable items for each of shirts, pants, shoes and hats. All assets share one skeleton; the body/face mesh has 92 targets while each accessory imports the meaningful nonzero subset for its region. Choices persist in a versioned local cosmetic profile. Continue with visual/playability gates across on-foot locomotion, vehicles, combat, camera, and save migration before calling the system complete. |
| Vehicle driving and occupants | Chaos Vehicles, Enhanced Input, physical materials, model-specific data assets/curves, AnimationCore/IK Rig, UMG, MetaSounds | The 95 mph target passed fresh straight-line runs: buggy 95.0 mph and van 95.1 mph grounded, each reaching gears 1–6 and reverse. Keep the buggy as reference; its rendered occupant pose and van driver visibility still fail acceptance. Evaluate an authored compatible drive animation before expanding vehicles, then complete route, camera, interior/HUD/audio, performance and package tests. |
| Shared interactions | Enhanced Input, Actor Components, interfaces/delegates, Smart Objects only when placement/use benefits | Shared interaction owner still needs consolidation; do not implement per-object input systems. |
| Health/damage/status | Unreal Damage framework or GAS, Actor Components, Gameplay Tags, replication | GAS is installed but disabled and under evaluation; keep the current owner until a feature ADR justifies migration. |
| Inventory/equipment | Actor Components, structs/Data Assets, Gameplay Tags, authoritative server commands, persistence | Planned; inventory must have one owner and transaction-safe quantities. |
| NPC jobs, police and schedules | AIController, StateTree or Behavior Trees, Blackboard/tasks, AI Perception, NavMesh/Navigation System | StateTree template code exists; County-specific behavior is planned. Choose one primary decision graph per NPC class. |
| Police, wanted status and agency case flow | AIController, AI Perception, StateTree or Behavior Trees (one decision owner), Gameplay Tags, existing vehicle/damage owners, authoritative case/justice subsystem | County police pursuit and wanted-level gameplay is planned; evidence, warrants and outcomes stay server-owned and inspectable. |
| Road traffic and NPC vehicle operation | Road/spline graph, vehicle controller over Chaos Vehicles, AIController/StateTree, collision/perception | Not implemented as full traffic. Pedestrian NavMesh alone is insufficient for vehicle routes. Evaluate Mass only after profiling NPC scale. |
| Vehicle fueling, dealership and repair service | Existing Chaos vehicle base, fuel/condition Actor Components, shared interaction interface, Smart Objects where useful, Control Rig/Cable only for authored nozzle handling, UMG, authoritative wallet/stock transaction owner | Persistent fuel/title/condition and station workflow are planned; do not put costs, stock or ownership in the vehicle mesh or menu. |
| Business and economic simulation | Pure C++ `CountySimCore`, deterministic commands/events, Game/World Subsystems as adapters, Data Assets/Tables, stable IDs | Core contracts exist; build deterministic scenario/replay tests before production systems. No UI or Actor becomes the ledger owner. |
| Persistent world and backups | SaveGame for bounded local settings; SQLite or an equivalent single-writer store for durable economy; Unreal subsystems as adapters | SQLite is an approved candidate, not an installed project runtime dependency. Schema, crash/replay, migration and backup tests precede adoption. |
| Construction/world streaming | World Partition/Data Layers, Landscape, PCG, Splines, HISM/ISM, Asset Manager | Evaluate per map need; no blanket plugin enablement. Measure cook/streaming before scaling map size. |
| UI, menus and controls | UMG, Enhanced Input; CommonUI only if focus/activation/gamepad requirements need it | UMG/Enhanced Input are in use; CommonUI is under evaluation, not enabled. Test mouse and controller navigation. |
| Audio and effects | MetaSounds/Audio Mixer, Niagara, physical materials, pooled components | Engine frameworks are candidates for vehicle and environmental feedback; drive each layer from measured gameplay state and profile. |
| Multiplayer/session | Actor replication, server-authoritative RPCs/properties, stable commands, Online Subsystem/Services only for a selected provider | Networking architecture is specified; no multiplayer support claim until dedicated server/client tests pass. |
| Regression/performance/content validation | Unreal Automation, Functional Testing, Gauntlet when scaling, Unreal Insights, Visual Logger, MCP on loopback | Current local automation and capture exist; add meaningful test matrix gates as each subsystem becomes playable. |

### ROAD-00A subsystem coverage from the master GDD

These entries complete the framework map for the major systems in `Enterprise_County_GDD_v0.2.md`. Use the owning system in `FRAMEWORK_USAGE.md`; this table names prerequisites and acceptance boundaries, not a requirement to enable every candidate plugin.

| GDD system | Framework prerequisites and existing owner | Required implementation gate |
|---|---|---|
| Identity, roles, company membership and permissions | PlayerState, Gameplay Tags, server-authoritative command/permission service, stable IDs | Deny unauthorized commands on server; test membership changes, stale revisions, reconnect, and audit events. |
| Property, parcels, ownership, damage and leases | CountySim domain; World/GameInstance subsystem adapters; data assets/tables; Actor Components for world presentation | Transactional acquire/transfer/lease, idempotent commands, persistence and crash/replay tests; actors never own title or balances. |
| Construction, templates, utilities and access | Actor Components, interfaces, splines/constraints as needed, construction data assets, World Partition/Data Layers for scale | Validate placement/support/collision, utility graph, access, bills and undo/reload from authoritative state. |
| Business lifecycle, staffing, roles and contracts | CountySim commands/events, server authority, PlayerState identity, UMG presentation, data-driven definitions | Test permissions, hiring/task leases, contracts, fulfilment, concurrent edits, save/recovery and NPC-player transition. |
| Production, machines, inventory flow and logistics | Pure C++ domain rules, Data Assets/Tables/Curves, Asset Manager, Subsystems, Mass only after scale measurement | Deterministic input/output and route scenarios, inventory conservation, scheduling, offline catch-up bounds and replay tests. |
| NPC buyers, labor, schedules and town behavior | AIController, StateTree or Behavior Tree per NPC class, AI Perception, Navigation, deterministic CountySim decisions | Seeded multi-day simulation, reconciliation of money/stock/labor, population scale and player handoff scenarios. |
| Banking, payments, credit, tax and market | Pure C++ `CountySimCore`, integer minor currency, idempotent transaction commands, repository/storage adapter, UMG | Duplicate/reorder/replay and concurrent balance tests; no floating-point authoritative money or real-world payment rail. |
| Government, audits, agencies, courts and criminal justice | Server-owned case/evidence components and domain records; Gameplay Tags; StateTree/AI Perception for agents; data-driven policy | Test evidence provenance, permissions, warrants/case transitions, appeals, deadlines, audit trails and multiplayer authority. |
| Public safety, emergency and medical services | Existing health/damage owner, Actor Components, AI Perception/StateTree, vehicle/interaction owners, UMG | Test dispatch and response state, injury/treatment, scene lifecycle, respawn/save and role permissions without parallel health systems. |
| Personal life, needs, progression and customization | Character/Pawn plus reusable components, Animation Blueprint, IK Rig/Retargeter, Asset Manager, SaveGame for bounded local settings | Preserve male/female/custom body compatibility; test locomotion, seat fit, interactions, save migration and first/third-person switching. |
| Firearms, equipment, health and combat | Existing template equipment/damage owners, Gameplay Tags, Projectile Movement, montages, physical materials, Niagara/audio | Extend one equipment and damage owner; test pickup/equip/aim/fire/reload/ammo/damage and both camera views. GAS migration requires an ADR. |
| Social, hosting, reconnect and multiplayer | Unreal replication, server-owned state, RPC/replicated properties, stable command receipts; Online Services only after provider decision | Dedicated and listen-server clients, latency/reconnect, authority tampering, relevancy, duplicate command and versioned-save gates. |
| World growth, schedules, time and long-running persistence | World Partition/Data Layers/PCG as map requires; World Subsystems; CountySim scheduler; persistent store/migrations | Streaming/memory/nav measurements, deterministic pause/restart/catch-up, backups, migration and multi-day reconciliation tests. |

## ROAD-01 | First implementation sprint (dependency ordered, not time-boxed)
1. Initialize repo, place pack under Docs, root AGENTS copy or reference, record engine/build ADR and license constraints. 2. Implement pure canonical types, command envelope, deterministic scheduler, in-memory store, 5 unit tests for money/qty/dedup/revisions/clock. 3. Implement SQLite adapter and a single transfer command; inject crash before/after commit and replay. 4. Build editor/client/server, launch 2 clients on local map, interact with one persistent object. 5. Implement container transfer and atomic checkout with two clients last unit. 6. Add headless NPC households and one retailer buying from explicit supplier; run 30 days and reconcile. 7. Build one valid structural module and one template with materials. 8. Add cutter/workbench chain and transport. 9. Expand seed town and test coverage before additional business gameplay. 10. Only after core gameplay stable, add public service and fictional scenarios. This is a sequence, not permission to skip requirements or report complete when docs generated.

## ROAD-02 | Agent work decomposition
Lead architect owns shared contracts and ADRs, integration branch and review. Economy agent owns ledger/market/NPC balance but not private alternate inventory. Gameplay agent owns interaction/character/vehicles, construction agent owns graph and build UI, production agent owns machines/stock, NPC agent owns tasks/buyers, network/persistence agent owns server/store adapter, art agent owns asset imports and camera captures, QA agent writes independent negative tests and playtest harness, reviewer evaluates change against specs. Small team can reuse model instances sequentially. One owner per file/module and binary asset lock. Interface changes require architecture review; cross-domain PR uses versioned schema and migration. Do not parallelize on same schema or same map asset. Prioritize critical invariants before aesthetic expansion; art graybox and asset research can parallelize without committing incompatible data.

## ROAD-03 | Requirements trace and definition of done
Each issue has `REQ-ID`, source doc section, acceptance IDs, assumptions, affected modules, dependencies, data migration, test fixtures and visual evidence if relevant. E.g. BUS-07 factory requires PROD-01/02, INV-01/02, ECON-01/02, CON-01 and F01; cannot mark done without NPC variant and state save. Business status table maintained as machine-readable progress file, fields `roleId,logical,playerInteractive,polished,tests,knownBlockers,version`. M6 requires every requested lawful and public-service role full parity; optional fictional crime roles respect server policy, crisis NPC-only exception disclosed. No scheduled wipe test includes old save upgrade. All critical acceptance gates actual passing reports; release package includes build version, server config, instructions, known limitations, backups and asset licenses. Performance numbers measured, not estimates. Human approves gameplay feel/art and significant policy decisions.

## ROAD-04 | Decisions to obtain before scaling
Engine exact version/plugin choice, asset sourcing budget/licensing, starter balance and economic policies, starter town size and exact game geography, host OS/auth/security, default online PvP and offline caps, game content rating, scope of fictional criminal roles, NPC-only crisis exception, death/detention consequences, whether to permit mod scripts, monetization, public moderation/privacy, minimum spec and server capacity. Baseline choices in README are provisional so implementation can start without silent divergence; owner must approve changes before public release. No promise of full autonomous AAA production, unlimited worlds, or stable economy without testing.
