---
noteId: "a09d2a50f5e011f1a30b47a8b5ed7f95"
tags: []

---

# Core architecture and shared contracts
Version 0.3 | Owner: lead architect | Depends on MASTER_GDD, README


> **Cross-cutting camera requirement:** The playable character must support switching at runtime between first-person and third-person views while on foot. This applies across all gameplay domains; vehicle camera modes are separate. See `PLAYER_LIFE_DESIGN.md` LIFE-02 for behavior and `TESTING_SPECIFICATION.md` LIFE-02 for acceptance checks.

> **Production architecture guardrail:** Assign behavior to the correct Unreal Gameplay Framework class and small, reusable Actor Components. Decouple with interfaces, delegates, and scoped subsystems; separate data from logic; organize assets by feature; keep Character and Level Blueprints small. Follow [CORE_ARCHITECTURE.md](CORE_ARCHITECTURE.md) and [TESTING_SPECIFICATION.md](TESTING_SPECIFICATION.md).

## 1. System boundary
The Unreal authority is the only writer. Rendering, actor transforms, input and UI are representations of state, not alternative economic systems. Build a platform-neutral `CountySim` C++ library without UObject dependencies; link it into both the dedicated game server and `CountySimCLI` for deterministic headless testing. Use Unreal adapters for collision, navigation, actor spawning and replication. Do not create a second simulator in Blueprints. Start with one authoritative process and one world database, not a service mesh.

```
Source/
  CountySimCore/          # pure C++ domain rules, types, scheduler and command contracts
  CountyPersistence/     # storage adapters, migrations and backup
  CountyGame/            # Unreal Game Framework classes, feature components and adapters
  CountyUI/              # UI presentation and view models
  CountyEditor/          # editor-only validation and authoring tools
Content/County/{Core,World,Buildings,Items,Vehicles,Characters,UI,Audio,Tests}
Config/County/{balance,content,world_seeds,server_policy}
Scripts/                 # deterministic build/test entry points
Docs/                    # design, implementation and test references
Tests/{Unit,Properties,Integration,Network,Simulation,Visual}
```
Treat these as logical boundaries first. The project currently has `CountySimCore`, `CountyGameplayContracts`, `CountySimUI`, `TP_ThirdPerson` and `TP_VehicleAdv`; add modules only when ownership/dependency boundaries and build times justify them. Record module changes in an ADR. Dependency direction: UI -> presentation contracts; Game -> Sim and adapters; Persistence -> Sim contracts. Sim never calls renderer, UI, or Unreal object APIs. Infrastructure implements `IWorldStore`, `IClock`, `INavigationQuery`, `IPlacementQuery`, `IRandomStream`, and `IContentRegistry`; tests inject fakes and deterministic seeds.

The Unreal reflected contracts live in `CountyGameplayContracts`, separate from the UObject-free `CountySimCore`. `TP_ThirdPerson` and `TP_VehicleAdv` may depend on this small contract module; it must not depend on either feature module or on renderer, Chaos, UI, or content assets.

## 2. Canonical values and invariants
| Value | Representation |
|---|---|
| EntityId | UUID, stable across saves, never reused |
| DefinitionId | immutable namespaced string e.g. `item.lumber` |
| Money | int64 minor units, checked arithmetic, currency `EC` |
| Qty | int64 base units per item, no fractional double stock |
| Quality | uint16 basis points [0,10000] |
| SimTime | int64 seconds since world epoch |
| RealTime | UTC timestamp for offline budgets and administration |
| Revision | uint64 monotonic per entity |
| RegionPosition | region ID + centimeters relative to stable origin, normalized quaternion |
| Rate | rational numerator/denominator or basis points with residual accumulator |

Rounding: calculate invoice line `unitPrice * qty`, apply taxes once per line with half-up integer division, allocate any residual deterministically; store actual values. Reject overflow, NaN transforms, unknown definitions, negative quantities, invalid enums and excessive strings. All currency transfers debit and credit equal totals. Stock movements preserve lot identity/quantity unless an explicit recipe, consumption or disposal changes it. No negative available inventory, no unauthorized overdrafts. Actor instances can vanish, IDs cannot. Exactly one execution lease per logical task. Permissions rechecked at commit. Canonical stable sort by `(dueSimTime, priority, entityId, taskId)`; never use unordered-container iteration as scheduling order.

## 3. Canonical entities
Fields ending Id reference persistent entities; `rev` and created/updated times on each mutable aggregate. Static content definitions carry `definitionVersion`. Many-to-many relationships explicit rather than duplicate ownership fields.

| Aggregate | Required fields |
|---|---|
| Account / Character | accountId, authSubject, characterId, displayName, householdId?, appearanceId, healthId, currentTownId, lastSafePose, status |
| Household | id, members, housingLeaseId, walletId, needs, preferenceSeed, employmentIds |
| Company | id, legalName, businessTypeIds, ownershipShares, walletId, policyId, status, sites, permits |
| Membership / Employment | companyId, characterId or npcId, role, capabilitySet, wage, shiftSchedule, status |
| Agency | id, townOrRegionId, type, budgetWalletId, shifts, jurisdiction, policyVersion |
| Parcel / Building | id, bounds, zoning, deedOwnerId, leaseId?, accessPolicyId, moduleIds, utilityGraphId |
| PlacedObject | id, defId, buildingId, localTransform, conditionBps, containerIds, machineId?, variantId |
| Container / Lot | id, ownerId, locationRef, limits, lotId, defId, qty, quality, expirySimTime?, reservationQty |
| Machine / Job | id, defId, condition, utilityLinks, state, queue, jobId, recipeId, progress, inputEscrow, outputReservation, taskLeaseId |
| Vehicle | id, defId, ownerId, pose, fuelUnits, condition, cargoContainerId, accessPolicyId, occupancy |
| Wallet / Journal | id, ownerRef, kind, balanceCache; txId, sequence, lines, reason, commandId |
| Order / Contract | id, buyerId, sellerId?, lineItems, escrowWalletId, due, deliveryRef, state, acceptedQty, qualityRules |
| Case / Evidence | id, agencyId, scope, status, evidenceRefs, reviewerId?, appealState; evidence immutable event references |
| Task / Event | id, taskType, actorId, targetId, leaseEpoch, due, state; eventId, sequence, causationId, type, payloadVersion |

Ownership of a company wallet is company, not all its members individually. Ownership of deposited stock follows title transfer rules, physical custody separate. Government budgets have separate wallets; officers cannot take public funds. Access policy grants verbs scoped by entity and optional amount. ADMIN privileges do not confer gameplay privileges; admin mutation goes through separately logged maintenance commands.

## 4. Commands and events
```
CommandEnvelope { commandId: UUID, sessionId: UUID, actorId: UUID,
  verb: string, schemaVersion: u16, targetId: UUID?,
  expectedRevisions: [(UUID,u64)], payload: typedRecord }
Result { commandId, status: Accepted|Rejected|Retryable,
  errorCode?, committedSeq?, changedRevisions[], publicDelta? }
DomainEvent { eventId, sequence, commandId, simTime, type, version, payload }
```
Network transport establishes actor identity; ignore actorId if inconsistent with session. Repeated commandId with same actor and payload hash returns stored original result; changed payload with same ID returns `IDEMPOTENCY_CONFLICT`. Failure taxonomy: `INVALID_INPUT`, `NOT_AUTHORIZED`, `STALE_REVISION`, `OUT_OF_RANGE`, `NOT_FOUND`, `INSUFFICIENT_FUNDS`, `INSUFFICIENT_STOCK`, `CAPACITY_FULL`, `BUSY`, `POLICY_BLOCKED`, `SERVICE_UNAVAILABLE`, `RETRYABLE_STORAGE`. Localized UI message separate from code. No detailed secret evidence in errors.

```
execute(command):
  authenticate, decode, rate-limit, validate shape
  begin single-writer transaction
  if receipt exists: compare request hash; return prior result
  load aggregates, compare required revisions, evaluate actor capability
  validate game rules, current authoritative interaction context
  compute proposed mutation and invariant checks without external side effects
  apply all rows, journal lines, events and receipt in same transaction
  durable commit; then publish read-model changes and replicate
```
Physics queries occur on server game thread before submission; use short-lived context token bound to actor, pose/target revision; recheck validity at commit. Never wait on external network while holding transaction. UI reads committed projections, can show pending state but not confirmed currency before acknowledgment. Pure reads are paginated and privacy-filtered.

| Command group | Examples and owner |
|---|---|
| Economy | SubmitOffer, PlaceOrder, AcceptOrder, SettleOrder, PayInvoice, TakeLoan |
| Business/NPC | CreateCompany, HireWorker, SetShift, ClaimTask, FinishTask, TransferBusiness |
| Production | TransferStock, QueueJob, StartJob, CompleteJob, CancelJob |
| Construction | ClaimParcel, PlaceModule, ApplyTemplate, RemoveModule, ConnectUtility |
| Vehicle | EnterSeat, LoadCargo, Refuel, TransferTitle, RepairVehicle |
| Life | EquipItem, ChangeAppearance, RequestTreatment, Interact |
| Law | OpenCase, RequestAudit, SubmitEvidence, ReviewCase, AppealCase |

Each new verb must define input fields, preconditions, transaction write set, emitted events, permissions and tests in its owning domain. Internal NPC or scheduler actor IDs use service-scoped capabilities, same execution path.

### Business workflow ownership

`CountySimCore` provides the shared owners for ledger and settlement, stock and custody, employees and task leases, company/site ownership and access policy, and the world persistence contract. Industry-specific rules compute and validate the proposed workflow change against those owners. One authoritative commit applies the changes to the workflow state, affected shared aggregates, domain events and idempotency receipt. For example, a restaurant can complete a prepared-meal order only when the recipe and work lease are valid and the shared inventory operation can consume the reserved ingredients and produce the finished order.

Unreal interactions, NPCs and quest adapters submit commands or consume committed events. Content definitions describe equipment, recipes, roles and prices. Actor streaming and simulation detail changes use the same entity IDs, reservations, leases and scheduled commands. Reconstruct presentation from persisted state when a site streams in or a world reloads.

## 5. Scheduling and concurrency
Default game clock 10x; server game frame independent of sim steps. Sim pump each real second enqueues due jobs; process bounded batch (start max 200 commands or 4 ms simulation CPU per pump, tune). If backlog grows, mark degraded; never skip financial events to catch up. World clock advancement limited by completed durable time step; physics remains responsive. Recurring tasks persist nextDue. Machine progress uses actual accrued eligible sim seconds, not number of frames. Work tasks lease `{taskId, holderId, epoch, expiresAt}`; expiry permits reassignment only after reconciliation; late completion with old epoch rejects. Physical/aggregate simulation share same lease and reserved assets. NPC planning runs outside writer on immutable snapshots; execution revalidates revisions. Use separate deterministic RNG stream per domain/entity, persist seed and counter, never use wall time for economy random choices.

## 6. Authority and data-driven extensions
Load definitions on startup, validate schema, unique IDs, positive quantities, compatible tags, all references and asset mappings, no unbounded positive-value recipe cycles in starter catalog. Pin content hash to world; content changes require migration. Runtime data-driven mods later only; no arbitrary executable mods or user code in baseline. All domain IDs, commands and event definitions appear in generated registry and golden schema tests. Blueprints can call presentation adapters; no direct wallet or inventory mutation.

## 7. Unreal gameplay architecture (mandatory)

Assign behavior to the Unreal Gameplay Framework class with the right lifetime and authority. Keep these classes as small composition roots; domain rules live in testable C++ services/components, not in an oversized GameMode, Character, Controller, or Level Blueprint.

| Unreal class | Owns | Must not become |
|---|---|---|
| `GameMode` | Server-only match/world rules, admission policy, spawn selection and game flow | Replicated shared state or a global service locator |
| `GameState` | Replicated world/session state every relevant client needs: phase, clock snapshot, public scores/metrics | Durable database or per-player private state |
| `PlayerController` | Local input routing, possession, camera selection, UI/HUD creation and player-only commands | Owner of character/domain state or game-wide rules |
| `PlayerState` | Replicated per-player identity and session values that survive Pawn replacement/respawn | A second account database or secret credentials |
| `Pawn` / `Character` | Physical body, movement, collision, animation-facing state and possession boundary | Inventory, economy, interaction, health and every feature at once |

Use reusable `UActorComponent`/Blueprint Actor Components for cohesive capabilities such as interaction, health, inventory, vehicle access, construction placement, or task participation. A component owns one feature's lifecycle and API, not the whole actor. Put authoritative mutation behind the shared domain command path. Components must not hold duplicate durable state or perform unbounded work on Tick; prefer events, timers, and bounded queries. The on-foot first/third-person view switch belongs to local player presentation/camera coordination and must not modify authority or persisted game state.

Decouple feature communication. Use `UInterface`/Blueprint Interfaces for contracts across unrelated actors (for example `Interact`, `Usable`, or a domain command facade); use delegates/event dispatchers for one-to-many notifications such as `OnHealthChanged` without a UI dependency; use `UGameInstanceSubsystem` for process/session services and `UWorldSubsystem` for world-scoped services. Choose subsystem lifetime deliberately and keep the Level Blueprint limited to map-specific orchestration. Avoid long cast chains and hard asset references across feature modules; use stable IDs, narrow interfaces, soft asset references, and explicit dependency direction.

Separate definitions, tuning, and mutable state. Define validated value records in reflected structs; store designer-authored static catalogs/configuration in Data Tables or Primary Data Assets with stable IDs and versioning. Keep authoritative mutable state in the domain aggregate/repository and expose projections to gameplay/UI. Avoid gameplay tuning constants embedded in event graphs. Prefer native C++ for shared rules, authority, expensive math, complex state transitions, and reusable base capabilities; expose narrow `UPROPERTY`/`UFUNCTION` extension points for Blueprint children to set assets, defaults, animation, audio, effects, and presentation. Blueprint graphs should read top-to-bottom, delegate work to named functions, and remain reviewable; use macros only where latent execution or multiple exec paths require them. No Blueprint may bypass server authorization or domain invariants.

Organize Unreal content by feature so assets that change together are discoverable together, for example `Content/County/Vehicles/<Feature>/` with its Blueprint, mesh, materials, audio, and data assets; avoid global `AllBlueprints`/`AllTextures` buckets. Keep engine-generated folders out of source control and large binary assets under the approved LFS policy. Validate asset references, redirectors, naming, size, dependency cycles, and license/provenance in editor/content gates.

Each feature review checks: correct framework owner and authority; single source of mutable truth; explicit component/interface/delegate boundaries; data/logic separation; no heavy Tick/cast chain; clean feature folders; targeted automated tests. See `TESTING_SPECIFICATION.md` for the required test layers and `Docs/references/UNREAL_ENGINE_5_9.md` for engine APIs. An architecture deviation requires a short ADR describing why, ownership, dependencies, replication/lifetime, test seam, and migration path.

### 7.1 Vehicle and occupant integration contract

Implement `ICountyVehicleInterface` on every enterable vehicle and `ICountyVehicleOccupantInterface` on every character that can occupy a seat. `UVehicleSeatComponent` owns the seat lifecycle and consumes those interfaces; the player Character does not own vehicle-specific offsets, and the PlayerController does not cast through a list of vehicle model classes. A vehicle adapter supplies its cockpit body frame, live steering-wheel frame, one `FCountyVehicleCockpitLayout`, current speed, transition threshold, safe-stop operation, and camera toggle. A pending egress stop is a service-brake state separate from W/S drive semantics: automatic reverse stays suppressed until the vehicle is parked and the exit completes, then normal brake-to-reverse behavior is restored. An occupant adapter supplies its skeletal mesh, body-fit measurements, stable seated-pose lifecycle, and on-foot view preference. A future model must implement these contracts and configure its seat profile before it is offered to the interaction system.

`DriverSeatTransform` is the cushion datum and seat orientation in centimeters in the vehicle cockpit frame. `PelvisContact` is the pelvis offset from that datum; `SeatAdjustmentMinimum/Maximum` and the selected seat adjustment use seat-local axes. The fit evaluator and runtime pose compose these transforms in the same order. The wheel pivot, pedal/footwell, lower-body and cabin envelopes, elbow/knee poles, and pedal adjustment use the cockpit frame. Hand contacts alone use the live steering-wheel frame so hand positions move with the wheel. Seat and wheel anchor frames must have unit scale; do not solve a bad fit by scaling the occupant or its seat frame. Ordered `DriverExitTransforms` in the cockpit frame define preferred door exits; the seat component capsule-sweeps and validates each authored point, then uses only a bounded 600 cm fallback for older vehicles. Do not derive player placement from unconstrained imported component bounds: unusual body/collision assets must supply a measured door anchor. Fit evaluation checks ordered bounds, valid adjustment ranges, head/shoulder/hip envelopes, leg reach and pedal containment, and arm reach before entry; it returns bounded seat/pedal offsets rather than scaling the character. These anthropometric values are screening estimates from the current appearance profile: they do not prove mesh/collision clearance, a natural bent-knee pose, or rendered contact. Keep physical dimensions and rig measurements in the model profile, reject incompatible profiles, and require skeleton/asset tests plus lit visual review before marking a character/vehicle pairing supported. If the buggy cabin cannot fit the supported body range, change its seat/footwell/cabin geometry or replace the model.

#### Cockpit profile authoring checklist

For every new vehicle, measure its imported dimensions and identify one stable body-space cockpit frame before entering anchor values. Set and verify the wheel pivot and seat cushion against that frame; author the pelvis point relative to the cushion, then author grip contacts relative to the live wheel pivot. Place pedal contacts at the shoe contact plane, followed by bent-knee and elbow pole targets. Define cabin, leg and footwell envelopes from the actual interior geometry, then add ordered exits at the usable doors and validate them with the character capsule. The fit report must agree with the runtime skeleton measurements for lower and upper supported body profiles, and the wheel-frame transform must match the profile the evaluator reads. Run obstructed-exit, entry/exit, movement restoration, A/D pose and rendered cockpit/cutaway checks before enabling the model in the sandbox. A numerically compatible report is a screening result, not a visual approval.

The generic contract is not a claim that every third-party vehicle can be driven by Chaos without an adapter. The current shared base supplies Chaos input and movement; another vehicle platform must adapt its own motion/safe-stop behavior to the same contract and pass entry/exit, input, camera, pose, and braking tests.

## 8. Gate CORE-01
Implement pure command bus, in-memory and SQLite repositories, schema validation, fake clock, deterministic RNG and CLI. Prove duplicate/reordered commands, invalid refs, stale writes, overflow, unauthorized requests, partial failures and crash-at-commit handling. No domain may implement private persistence or currency shortcuts. Owner accepts an ADR documenting selected engine version, SQLite binding and threading model before dependent work.
