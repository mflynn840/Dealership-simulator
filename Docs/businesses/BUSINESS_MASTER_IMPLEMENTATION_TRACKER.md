---
noteId: "27caef00fa4e11f19106c51aaa70b593"
tags: []

---

# Business master implementation tracker

Use the [business catalog](../plan/BUSINESS_CATALOG.md) for role definitions, equipment, staffing, progression and acceptance cases. The [economy dependency map](BUSINESS_ECONOMY_DEPENDENCIES.md) records the counterparties each workflow relies on. `BUS-xx` identifies a design entry. Existing runtime enum values, quest keys and saved IDs retain their meaning.

## Shared framework

| Responsibility | Existing code | Implementation gate |
| --- | --- | --- |
| Money and accounting | `Bank` in `CountySimCore` and the dealership settlement use integer cents and command receipts. The generic operating loop still has scripted payouts. | Post revenue, supplies, wages, rent and liabilities through the common ledger. Bind each payment to the originating order, shift or contract. Verify authorization, insufficient funds, duplicate submission, and funding conservation. |
| Inventory and logistics | The `CountySimCore` dealership domain tracks vehicle units and their titles. The Unreal construction subsystem also has prototype catalog and plot stock. | Reuse stable unit or lot IDs, checked quantities, containers, custody, reservations and order fulfillment. Support physical receiving, transfers, consumption and customer delivery through the same transactions. Verify last-unit contention and interrupted receiving. |
| Employment and customers | `CountyBusinessManagement.cpp` implements prototype employee records, payroll and role assignment. Dealership quote evaluation uses buyer profiles. | Share employment contracts, schedules and payroll, customer budgets and orders, and exclusive work or station leases. Worker, player and aggregate execution use the same completion rules. Verify stale leases, simultaneous claims and reconnects. |
| Ownership and access | `ConstructionRegistry` in `CountySimCore` owns parcel and module records. The existing Unreal business adapter associates activities and employees with plots. | Represent company, site, property, equipment and stock rights as related records with scoped permissions. Validate purchases, leases, role revocation and title transfers against the server-authenticated actor. |
| Durable state | `WorldStore` in `CountySimCore` is a storage contract with an in-memory implementation. The current snapshot covers bank and construction state. | Extend the shared save boundary to business instances, open orders, reservations, shifts, posted payroll, work in progress, command receipts and quest references. Test older saves, interruption before or after commit, replay, and late join. |

## Business and occupation inventory

The current Unreal prototype exposes 14 business types through `ECountyBusinessType`. Its generic operations and the authored campaign chapter files are implementation inputs. The workflow, scene, UI, live quest, persistence, multiplayer, automation, playtest and video gates remain open unless a linked tracker provides evidence for a specific slice.

| Catalog entry | Current basis | Specialized implementation and next gate |
| --- | --- | --- |
| BUS-01 Car dealership | Native unit inventory, quotes, title settlement and standalone phone handover exist. [Dealership tracker](../dealership/IMPLEMENTATION_TRACKER.md) | Bind Lot 01 to physical receiving, display allocation, inspection, test-drive return and funded title settlement. Use actual sale events for the campaign. Verify that simultaneous buyers cannot take the same title. |
| BUS-02 Retail store | Generic business prototype and `retail` campaign. | Model stockroom, shelves, basket holds and checkout. Configure grocery and convenience stock, spoilage and equipment as appropriate. Verify that only one customer can purchase the last unit. |
| BUS-03 Restaurant | Generic business prototype and `restaurant` campaign. | Author kitchen, recipe jobs, seats, service and table reset. Give the café a counter-service configuration with its own work. Verify that completing a meal consumes its reserved ingredients once. |
| BUS-04 Gas station | Generic business prototype and `gas_station` campaign. | Bind tanker receipt, bulk tank, pump, vehicle fuel and settlement. Verify a partial fill reconciles station stock and vehicle fuel and refunds unused escrow. |
| BUS-05 Landlord | Generic business prototype and `landlord` campaign. | Implement unit access, deposit, recurring rent, maintenance and renewal. Verify that a sale preserves an active lease and that rent posts once per period. |
| BUS-06 Contractor/builder | Construction domain and generic business prototype. `contractor` campaign authored. | Connect bids, materials, delegated placement, inspection and milestone payment. Verify that failed inspection blocks final payment and interrupted work restores correctly. |
| BUS-07 Factory | Generic business prototype and `factory` campaign. | Author distinct cutting, assembly, storage and shipping stations. Test missing inputs, blocked output, power interruption and an interrupted job across reload. |
| BUS-08 Farm | Generic business prototype and `farm` campaign. | Bind field ownership, timed growth, harvest, storage and shipping to actual stock. Test that concurrent harvest claims yield one accepted result. |
| BUS-09 Fictional restricted lab | `SynthesisLab` prototype and `synthesis_lab` campaign. | Implement only the authored symbolic tasks and bounded policy-gated outcomes. Verify the lawful-world toggle and token reconciliation. |
| BUS-10 Fictional regulated crop | `BotanicalCoop` prototype and `botanical_coop` campaign. | Connect abstract crop tokens and timers to permitted demand and separate storage. Verify authorization after policy changes. |
| BUS-11 Fictional crisis scenario | Scenario-only occupation entry in the catalog. | Preserve NPC-authored scenario scope. Verify opt-in, abort and funded recovery through responder gameplay. |
| BUS-12 Fictional theft scenario | Bounded scenario entry in the catalog. | Use symbolic outcomes and scoped policy. Verify consent, cooldown, disconnect and reward deduplication. |
| BUS-13 Police station | Dispatch and case-related gameplay owners exist. | Connect the station duty loop to incident assignment, authorized observations and independent review. Verify duty and jurisdiction permissions. |
| BUS-14 Fictional regional investigation | Public-service design entry. | Connect case referrals to scoped records and independent review. Verify that an unrelated case cannot be accessed. |
| BUS-15 Fictional revenue service | Public-service design entry. | Connect authorized ledger projections to audit cases, notices and appeals. Verify duplicate assessments and corrections. |
| BUS-16 Laundromat | Generic business prototype and `laundromat` campaign. | Persist one customer load across washer, dryer and pickup. Test two users claiming the same machine and interruption before payment. |
| BUS-17 Arcade | Generic business prototype and `arcade` campaign. | Connect original cabinet games, session leases, service fees and maintenance. Verify single occupancy and the disconnect refund policy. |
| BUS-18 Real estate brokerage/development | Generic business prototype and `real_estate` campaign. | Build listings, showings, funded escrow, deed transfer and commission. Verify stale-title rejection and preservation of active leases. |
| BUS-19 Doctor's office | Generic business prototype and `doctors_office` campaign. | Connect appointments, capacity, fictional service and shared health commands. Verify consent, insufficient supplies and duplicate treatment rejection. |
| BUS-20 Freight, warehousing, wholesale, utilities, bank and repair | Support operators in the catalog. The dealership tracker lists repair bays and service work orders as open. | Author distinct receiving, storage, picking and dispatch for distribution. Bind repair work orders to diagnosis in game, compatible parts, service bays, inspection and billing. Prove finite supply, unique custody and paid service capacity. |

## Integration order

1. Start with Lot 01's existing bank and unit inventory. Route the first physical delivery and sale through the shared command path, with the quest consuming committed delivery and sale events. Preserve current stock and save identifiers during the change.
2. Exercise shared stock and checkout with retail, shared tasks and production with restaurant, and shared custody and partial settlement with fuel. Extend the same shared services as each distinct workflow exposes a gap.
3. For each business, record the implemented interaction path, authored assets and exact map, employee and NPC execution, quest integration, durable state, permissions, automation, and reviewed gameplay recording. Include denied actions, interrupted or retried operations and a simultaneous-player case where applicable.

The inventory above describes the starting point. The integration checkpoint below records the implemented subset and remaining work.

## Windows gameplay integration checkpoint

- `BusinessOperations` owns staged stock, limited market supply, held work, settlement, receipts and employment accounts. Existing counter, phone, installed workstation and scheduled staff calls use it for retail, restaurant, factory, farm, laundromat and arcade operations. The arcade workflow reserves and charges for an admission session. A playable cabinet game remains open.
- The native construction/phone adapter still funds player-operated workflows from the existing sandbox wallet. Payroll now pays an employee ledger account and the converted NPC firms pay for input deliveries from funded company accounts. Their settlement totals reflect completed orders. The phone's B2B purchase consumes the exact catalog items and the firm's next cycle draws from that prepaid supply.
- Dealership lots use the existing unit inventory and title ledger. The wholesale request uses a real spawn acknowledgment. Inspection lists that unit, the test-drive gate checks its observed motion and return to the lot, and sale requires a funded quote and title transfer. The original narrative IDs and quest gates remain in place.
- Shared snapshots carry wallet metadata, ledger receipts, business inventory, held work and payroll enrollment. The in-memory restore test covers resuming a funded order and retrying acknowledged commands. Current sandbox business sessions do not yet write this snapshot to a durable runtime store, and the dealership pawn and title lifecycle still needs save/reload coverage.
- Gas dispensing to a vehicle, leasing, contractor milestones, real-estate deeds and commissions, clinic appointments, service-center work orders, warehousing, and restricted/public-service scenarios still need dedicated workflow integration. The current authored scenes and campaigns remain in place. Production company permissions, networked co-op, original cabinet games, and gameplay video review remain open.

### Verification and launch

- Windows UE 5.9.0 CL 61469031 built `EnterpriseCountyEditor Win64 Development` using the configured source-matched project at `C:\EnterpriseCountyBuild\EnterpriseCounty.uproject`. Build and synchronization evidence are in `Saved/BusinessVerification/windows-editor-build.log` and `source-sync.json`. Compile recovery adjusted Unreal API and reflection compatibility in the existing menu, phone, traffic light and vehicle code.
- Windows Editor automation ran five tests with zero failures. NPC firms and supply delivery, employee and business operations, dealership lot delivery and funded title settlement, and cue and objective integration passed. Two tests reported existing asset metadata or asset compilation warnings. The reports are in `Saved/BusinessVerification/{Business,Dealership,Quests,Staffing}/index.json`. The first run's failed assertions and logs are retained under `first-automation/`.
- The standalone `CountySimCoreTests` target passed, including all six staged workflow profiles, finite supply, supplier-to-firm stock transfer, denied and duplicate commands, payroll and checkpoint restore. The Python suite passed 74 tests and the dependency metadata audit passed. No Unreal plugin or runtime module was added.
- Open the configured Windows project, load `/Game/County/Maps/Lvl_CountyDrivingSandbox`, and run standalone. Use the county phone's Businesses tab to buy a lot and use its counter or installed stations. For the Lot 01 sale, order the unit, accept delivery, inspect and list it, drive and return it to the marked delivery area, then settle the title. Automation used an isolated test world with controlled movement. It did not qualify a rendered player session. The same build also brought up the canonical County Driving Sandbox in a standalone NullRHI process. Startup evidence is in `Saved/BusinessVerification/SandboxStartup.log`.
- Rendered playthroughs, target package, performance, and multiplayer verification remain open. The configured LocalLLM video analyzer could not be reached because Docker Desktop's Linux engine was unavailable. No gameplay MP4 was retained for this checkpoint.
