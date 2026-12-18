---
noteId: "a09d2a52f5e011f1a30b47a8b5ed7f95"
tags: []

---

# Enterprise County | Implementation design pack v0.3

Status: implementation design pack v0.3. The v0.2 master remains the intent source; this pack records implementation defaults and resolves ambiguities for the first vertical slice. The Phase 0 implementation selects Unreal Engine 5.9 and supports switchable first-person and third-person player views. All values use in-game currency and fictional units. No real-world crime, clinical, tax or engineering operating instructions are intended. Engine installation and project validation status is tracked in `Docs/PHASE_0_STATUS.md`; do not treat planned work as verified.


> **Cross-cutting camera requirement:** The playable character must support switching at runtime between first-person and third-person views while on foot. This applies across all gameplay domains; vehicle camera modes are separate. See `PLAYER_LIFE_DESIGN.md` LIFE-02 for behavior and `TESTING_SPECIFICATION.md` LIFE-02 for acceptance checks.

> **Production architecture guardrail:** Assign behavior to the correct Unreal Gameplay Framework class and small, reusable Actor Components. Decouple with interfaces, delegates, and scoped subsystems; separate data from logic; organize assets by feature; keep Character and Level Blueprints small. Follow [CORE_ARCHITECTURE.md](CORE_ARCHITECTURE.md) and [TESTING_SPECIFICATION.md](TESTING_SPECIFICATION.md).

## Reading and implementation order

| File | Owns | Dependencies |
|---|---|---|
| [Enterprise_County_GDD_v0.2.md](Enterprise_County_GDD_v0.2.md) | Vision and 19 required roles | None |
| [AGENTS.md](AGENTS.md) | Agent working contract, milestone gates | All specs |
| [CORE_ARCHITECTURE.md](CORE_ARCHITECTURE.md) | Canonical types, command/event contracts, modules | Master |
| [ECONOMY_DESIGN.md](ECONOMY_DESIGN.md) | Ledger, markets, balancing, seed town | Core |
| [NPC_SIMULATION.md](NPC_SIMULATION.md) | Households, labor, customer behavior, role handovers | Core, economy |
| [ITEM_CATALOG.md](ITEM_CATALOG.md) | Content definitions, initial items, asset IDs | Core |
| [BUSINESS_CATALOG.md](BUSINESS_CATALOG.md) | All 19 roles, equipment, loops, parity | Economy, NPC, items |
| [Business implementation tracker](../businesses/BUSINESS_MASTER_IMPLEMENTATION_TRACKER.md) | Shared business services, individual workflows and acceptance gates | Business catalog, core, economy |
| [PRODUCTION_LOGISTICS.md](PRODUCTION_LOGISTICS.md) | Inventory, machines, orders, automation | Core, items |
| [CONSTRUCTION_DESIGN.md](CONSTRUCTION_DESIGN.md) | Parcels, building, templates, utilities | Core, items |
| [WORLD_DESIGN.md](WORLD_DESIGN.md) | Town generation, time, streaming, expansion | Core, economy, NPC |
| [world_and_map.md](world_and_map.md) | Campus-centered county map layout and verified sandbox anchor | World design, framework ownership |
| [world_implementation_checklist.md](world_implementation_checklist.md) | Phased map work, implementation evidence and remaining gates | World map |
| [World overhaul tracker](../world/WORLD_OVERHAUL_TRACKER.md) | County overhaul work queue, Town Hall status and acceptance checks | World map, quests, testing |
| [VEHICLE_DESIGN.md](VEHICLE_DESIGN.md) | Driving, cargo, fueling, damage | Core, production |
| [VEHICLE_PLATFORM_GOAL.md](VEHICLE_PLATFORM_GOAL.md) | Current production vehicle objective, priority and completion gates | Vehicle design, architecture, testing |
| [CHARACTER_CUSTOMIZATION_DESIGN.md](CHARACTER_CUSTOMIZATION_DESIGN.md) | Reusable character creation, appearance, body metrics, persistence, animation and compatibility requirements; current slice includes 2 body shapes, 10 faces, 10 hairstyles and 5 choices per wardrobe category | Player life, vehicles, combat, UI, persistence, testing |
| [PLAYER_LIFE_DESIGN.md](PLAYER_LIFE_DESIGN.md) | Avatar, interactions, health, equipment, progression | Core, items |
| [LAW_AND_CRIME.md](LAW_AND_CRIME.md) | Fictional crime, police, FBI, IRS, justice | Core, economy |
| [UI_UX_DESIGN.md](UI_UX_DESIGN.md) | Screens, workflows, controls, accessibility | All gameplay |
| [Smartphone and marketplace overhaul](SMARTPHONE_MARKETPLACE_OVERHAUL.md) | Phone device, apps, product catalogs, checkout, fulfillment and verification queue | UI, items, economy, logistics, persistence |
| [MULTIPLAYER_ARCHITECTURE.md](MULTIPLAYER_ARCHITECTURE.md) | Authority, networking, host, LAN, online | Core |
| [PERSISTENCE_DESIGN.md](PERSISTENCE_DESIGN.md) | DB, transactions, migrations, backup | Core |
| [ART_DIRECTION.md](ART_DIRECTION.md) | Visual quality, asset workflow, audio | World, items |
| [PRODUCT_DECISIONS.md](PRODUCT_DECISIONS.md) | Owner-approved release direction and decision control | All scopes |
| [MAP_DETAIL_BIBLE.md](MAP_DETAIL_BIBLE.md) | County detail, visitability, interior and review requirements | World, art, roles |
| [ANIMATION_QUALITY_BIBLE.md](ANIMATION_QUALITY_BIBLE.md) | Action coverage, quality bar, source hierarchy and review | Player, vehicles, roles |
| [CONTENT_RATING_AND_SAFETY_POLICY.md](CONTENT_RATING_AND_SAFETY_POLICY.md) | Mature content, player protection and moderation boundaries | Law, lifecycle, multiplayer |
| [PERFORMANCE_BASELINE.md](PERFORMANCE_BASELINE.md) | Quality-first Windows performance and profiling gates | World, vehicles, release |
| [ONLINE_READINESS.md](ONLINE_READINESS.md) | 30-player LAN delivery and online-server extension gate | Multiplayer, persistence |
| [NO_WIPE_OPERATIONS_COVENANT.md](NO_WIPE_OPERATIONS_COVENANT.md) | Persistent-world operations and recovery commitment | Persistence, operations |
| [TESTING_SPECIFICATION.md](TESTING_SPECIFICATION.md) | Acceptance tests and performance | All specs |
| [IMPLEMENTATION_ROADMAP.md](IMPLEMENTATION_ROADMAP.md) | Work packages and release gates | All specs |
| [tutorial/introductory_script.md](tutorial/introductory_script.md) | Canonical arrival and guided-tour script, guide persona, contextual fallback dialogue | GDD, player life, world map |
| [tutorial/tutorial_guide_implementation.md](tutorial/tutorial_guide_implementation.md) | Conversational tutorial guide NPC: architecture, speech backends, movement, progression, service contract, acceptance tests | Introductory script, NPC simulation, multiplayer, UI/UX |

For the actual UE 5.9 plugin/module inventory, framework ownership, local editor/MCP tools, asset provenance and architecture decisions, see the [Engineering references](../engineering/README.md). Keep that implementation inventory distinct from planned design-pack dependencies.

## Precedence

Master owns intent; companion owning a domain owns concrete interface/defaults for that domain; CORE owns shared invariants; TESTING owns measurable gates. If a companion conflicts with the master, record a decision and obtain owner approval before changing the vision. For prototype work use v0.3 defaults, explicitly marked as provisional, rather than silently inventing alternate values. Cross-document references are normative only within this design pack. File paths in design specifications refer to the planned project layout unless explicitly marked as present in the repository. Pseudocode and schemas are internal proposed contracts, not Unreal APIs. Verify actual API names against the pinned engine's local headers/docs.

## First implementation decisions

- UE5.9 C++ authoritative gameplay and pure C++ simulation, Blueprint presentation. Pin the installed engine build and required plugin versions. Develop in the native Linux editor inside WSL2; build Linux dedicated servers. Validate any additional client platform separately; solo is a local authority, no cloud account for LAN.
- SQLite single-writer world store, WAL on local SSD, transactions covering all authoritative changes. One server process per world. No microservices, distributed DB or sharding in v1.
- 1 real second = 10 game seconds at default running speed. Calendar days are 144 real minutes. Solo pauses when closed; dedicated advances while up. No simulated downtime catch-up. Offline business production allowance 24 real hours, subject to funded resources and config.
- Money in signed int64 cents with checked arithmetic; quantities int64 in item-defined units, fixed-point quality; persistent IDs UUIDs. No client mutation of money, stock or police evidence.
- Default private world: eight players, consensual PvP off by default, no offline hostile property destruction. Crime is fictional abstract gameplay; crisis/terrorist scenario NPC-only, player-controlled mode not in baseline release. No real-world attack/drug instructions.
- Seed town is not materially self-sufficient: bounded regional imports/exports are explicit counterparties. Essential service fallback is finite, funded and audited. Headless seed is a test hypothesis, not a proven stable equilibrium.
- Fully playable is a separate status from simulated logical service. All 19 role entries retained, staged by gate. One initial production chain and neighborhood are implemented before expanding.

## Delivery expectations

These documents define a detailed baseline, not a literal exhaustive enumeration of every future asset, animation, recipe or implementation branch. The implementation team must resolve remaining owner decisions, build the proposed contracts, measure balance, validate engine integration, and playtest. See ROAD-00 and TEST-00 for the baseline validation sequence.

## Validation of this documentation package
The v0.2 master expresses game intent; the companion specifications distinguish implementation defaults, schema/interface contracts, acceptance targets and verified results. No executable implementation, engine API integration, asset licensing review, economy simulation, benchmark or playtest was performed in producing the pack. Full implementation still requires checked-in content definitions, asset production, concrete engine binding code and empirical tuning. The master may describe long-term features beyond the first release; roadmap gates define when to implement them. Business and test section IDs have their own namespaces even when a short numeric suffix matches. In a requirements tracker qualify identifiers by file (e.g. `PRODUCTION_LOGISTICS:PROD-02`, `TESTING_SPECIFICATION:PROD-02`).
