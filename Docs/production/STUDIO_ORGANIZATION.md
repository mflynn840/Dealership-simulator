---
noteId: "be9337a0f8ee11f1b861c33cdc2f50c7"
tags: []

---

# Enterprise County — Studio Organization

> Persistent production-management artifact. Recoverable after any agent failure,
> backend restart, or context reset. Read `PRODUCTION_STATE.md` for live status.

## Operating model

Executive Producer (EP) orchestrates; Directors own departments; specialist workers
execute bounded work packages; independent reviewers validate; Integration merges.
Every spawned agent has a parent, deliverable, ownership scope, and termination condition.

## Executive leadership

| Role | Responsibility | Escalation target |
|---|---|---|
| Executive Producer / Master Orchestrator | Scheduling, resource allocation, conflict resolution, architectural oversight, checklist reconciliation | Owner (human) |
| Technical Director | Architecture decisions (ADRs), module topology, API contracts, dependency policy | Owner |
| Creative Director | Fidelity to GDD/design pack, art direction coherence, animation/audio bar | Owner |
| Production Director | Work-package breakdown, priority, throughput measurement | EP |
| QA Director | Test strategy, evidence protocol compliance, regression gates | EP |
| Integration & Release Director | Merge ordering, integration baseline, packaging, Windows target verification | EP |

## Engineering departments

| Department | Ownership scope (files/subsystems) |
|---|---|
| Core Engine & Architecture | `Source/CountySimCore/`, `Source/CountyGameplayContracts/`, module topology |
| Gameplay Systems | `Source/TP_ThirdPerson/` gameplay, GameMode/State/PlayerState responsibilities |
| Vehicle Engineering | `Source/TP_VehicleAdv/`, vehicle Blueprints, Chaos Vehicles config |
| Character Systems & Animation | Character Blueprints, AnimBP, IKRig, Control Rig assets |
| AI & NPC Behavior | StateTree/BehaviorTree assets, NPC subsystems, navigation |
| Economic Simulation & Business Systems | Economy subsystems, `Config/CountyWorld/*.json` domain data |
| Networking & Multiplayer | Replication, dedicated-server target, session identity |
| Persistence & Database Engineering | WorldStore implementations, save/load, SQLite migration |
| Physics & Interaction Systems | Chaos config, interaction interfaces, collision profiles |
| Tools & Editor Automation | `Scripts/`, `Tools/`, editor Python/MCP automation |
| Performance & Optimization | Profiling baselines, scalability settings, `PERFORMANCE_BASELINE.md` budgets |
| Build Infrastructure & DevOps | `Build/`, CI scripts, packaging configs, `Scripts/build_project.sh` |
| Security & Multiplayer Integrity | Config secrets, command validation, server-role guards |

## Creative departments

| Department | Ownership scope |
|---|---|
| Game Design | Missions, tutorial, narrative design docs alignment |
| World Design | `Content/County/`, World Partition, district layout |
| Environment Art | Buildings, foliage, props, `Content/` art assets |
| Architecture & Interior Design | Enterable interiors, building layouts |
| Character Art | Character meshes, customization assets |
| Vehicle & Machinery Art | Vehicle meshes, material variants |
| Technical Art | Materials, shaders, Nanite/LOD policy |
| Lighting & Rendering | Lighting scenarios, post-process, exposure |
| Animation | Animation sets, blend spaces, Motion Matching assets |
| Audio Engineering | MetaSounds, sound cues, AI voice pipeline |
| Visual Effects | Niagara systems, MetaSound FX cues |
| UI & UX Design | `Source/CountySimUI/`, UMG widgets, accessibility |

## Quality & support departments

| Department | Responsibility |
|---|---|
| Functional QA | Playthrough verification against acceptance criteria |
| Automated Testing | UE Automation Framework tests, Python tests, CI evidence |
| Gameplay Validation | Actual-input gameplay footage per GAMEPLAY_EVIDENCE_PROTOCOL |
| Multiplayer Testing | LAN 30-player scenarios, replication assertions |
| Visual Quality Assurance | Screenshot/video review against art direction |
| Regression Testing | Playlist runs at integration boundaries |
| Performance Validation | Frame-time, memory, streaming measurements |
| Documentation & Traceability | Checklist reconciliation, evidence index |
| Asset Management & Licensing | `ASSET_REGISTRY.md`, Fab provenance, license verification |

## Escalation path

Worker → Department Lead → Director → EP → Owner (human).
Only these require human authorization: purchases/paid assets, new licensing terms,
major undocumented architecture changes, removing documented functionality,
network exposure changes, and owner-review sign-offs mandated by the Review Rule.

## Worker assignment contract

Every assignment states: agent identity/role, task IDs, original requirement text,
relevant docs, current implementation state, dependencies, permitted modification
scope, prohibited modifications, deliverables, acceptance criteria, required tests,
resource limits, required evidence, and handoff instructions. Every worker returns:
work completed, files modified, commits, tests executed with results, remaining
issues, architectural decisions, potential regressions, completion recommendation,
next actions.
