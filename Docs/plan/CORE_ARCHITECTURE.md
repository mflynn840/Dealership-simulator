---
noteId: "a09d2a50f5e011f1a30b47a8b5ed7f95"
tags: []

---

# Core architecture and shared contracts
Version 0.3 | Owner: lead architect | Depends on MASTER_GDD, README


> **Cross-cutting camera requirement:** The playable character must support switching at runtime between first-person and third-person views while on foot. This applies across all gameplay domains; vehicle camera modes are separate. See `PLAYER_LIFE_DESIGN.md` LIFE-02 for behavior and `TESTING_SPECIFICATION.md` LIFE-02 for acceptance checks.

## 1. System boundary
The Unreal authority is the only writer. Rendering, actor transforms, input and UI are representations of state, not alternative economic systems. Build a platform-neutral `CountySim` C++ library without UObject dependencies; link it into both the dedicated game server and `CountySimCLI` for deterministic headless testing. Use Unreal adapters for collision, navigation, actor spawning and replication. Do not create a second simulator in Blueprints. Start with one authoritative process and one world database, not a service mesh.

```
Source/
  CountySim/             # types, rules, scheduler, commands, read models
  CountyPersistence/     # repository, transactions, migrations, backup
  CountyGame/            # UE actors, player controllers, components, adapters
  CountyUI/              # view models and UI bindings
  CountyEditor/          # validation, content authoring, agent automation
Content/County/{Core,World,Buildings,Items,Vehicles,Characters,UI,Audio,Tests}
Config/County/{balance,content,world_seeds,server_policy}
Tools/{sim,build,test,asset_index,report}
Docs/                    # this pack
Tests/{Unit,Properties,Integration,Network,Simulation,Visual}
```
These are logical modules; adjust actual Unreal target/module layout during M0, record any changes. Dependency direction: UI/Game -> Sim, Game -> Persistence adapter, Persistence -> Sim contracts. Sim never calls renderer or UI. Infrastructure implements `IWorldStore`, `IClock`, `INavigationQuery`, `IPlacementQuery`, `IRandomStream`, `IContentRegistry` interfaces. Pure tests inject fake clock, collision results and deterministic RNG.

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

## 5. Scheduling and concurrency
Default game clock 10x; server game frame independent of sim steps. Sim pump each real second enqueues due jobs; process bounded batch (start max 200 commands or 4 ms simulation CPU per pump, tune). If backlog grows, mark degraded; never skip financial events to catch up. World clock advancement limited by completed durable time step; physics remains responsive. Recurring tasks persist nextDue. Machine progress uses actual accrued eligible sim seconds, not number of frames. Work tasks lease `{taskId, holderId, epoch, expiresAt}`; expiry permits reassignment only after reconciliation; late completion with old epoch rejects. Physical/aggregate simulation share same lease and reserved assets. NPC planning runs outside writer on immutable snapshots; execution revalidates revisions. Use separate deterministic RNG stream per domain/entity, persist seed and counter, never use wall time for economy random choices.

## 6. Authority and data-driven extensions
Load definitions on startup, validate schema, unique IDs, positive quantities, compatible tags, all references and asset mappings, no unbounded positive-value recipe cycles in starter catalog. Pin content hash to world; content changes require migration. Runtime data-driven mods later only; no arbitrary executable mods or user code in baseline. All domain IDs, commands and event definitions appear in generated registry and golden schema tests. Blueprints can call presentation adapters; no direct wallet or inventory mutation.

## 7. Gate CORE-01
Implement pure command bus, in-memory and SQLite repositories, schema validation, fake clock, deterministic RNG and CLI. Prove duplicate/reordered commands, invalid refs, stale writes, overflow, unauthorized requests, partial failures and crash-at-commit handling. No domain may implement private persistence or currency shortcuts. Owner accepts an ADR documenting selected engine version, SQLite binding and threading model before dependent work.
