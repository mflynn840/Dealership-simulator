---
noteId: "a10254c1f5e011f1a30b47a8b5ed7f95"
tags: []

---

# Item, equipment, recipe and content catalog
v0.3 | Owns static content definitions and registry | Depends on CORE


> **Cross-cutting camera requirement:** The playable character must support switching at runtime between first-person and third-person views while on foot. This applies across all gameplay domains; vehicle camera modes are separate. See `PLAYER_LIFE_DESIGN.md` LIFE-02 for behavior and `TESTING_SPECIFICATION.md` LIFE-02 for acceptance checks.

> **Production architecture guardrail:** Assign behavior to the correct Unreal Gameplay Framework class and small, reusable Actor Components. Decouple with interfaces, delegates, and scoped subsystems; separate data from logic; organize assets by feature; keep Character and Level Blueprints small. Follow [CORE_ARCHITECTURE.md](CORE_ARCHITECTURE.md) and [TESTING_SPECIFICATION.md](TESTING_SPECIFICATION.md).

> **📦 CC0 Asset Inventory**: Before authoring new equipment/placeable meshes, check `outside_resources/cc0/ASSET_INVENTORY.md` for pre-integrated CC0 libraries. Available: 15+ industrial equipment meshes (Retro3D: workbench, cutter, packer, storage_rack, pallet, conveyor, POS terminal, retail shelf, refrigerator, kitchen station, dining table, fuel pump, fuel tank, vehicle lift, display pad, grow plot, washer, dryer, arcade cabinet, exam station, office terminal, evidence locker, utility panel, water node), 50+ furniture/props, modular building components, 300 character avatars with 6+ appearance combos each, vehicles (van, compact car candidates). All CC0 — no attribution required.

## CAT-01 | Data authoring contract
Source of truth is versioned declarative JSON or CSV imported into validated Unreal data assets at build/editor time. Do not maintain duplicate independent numbers in Blueprints. IDs are immutable, lower-case dotted namespaces; renames require alias/migration, deleted IDs are tombstoned. Content manifest lists schema version, registry hash, compatible game version, asset bundle and license. Runtime authoritative definitions are immutable for a loaded world. Use soft asset references for visuals; missing required assets fail content validation; fallback icons only during development. Quantity units are explicit: discrete item, liter-milliunit, kg-gram, meter-centimeter, or service slot. Choose smallest integer unit to avoid float money/stock. Prices are cents per declared trade unit; convert base quantities with checked rational arithmetic. Examples below are EC whole-unit reference prices, not vendor offers or final balance.

```
ItemDef { id, version, nameKey, descriptionKey, category, tags[], baseUnit,
  tradeUnitSize, stackLimitBaseUnits, massGPerBaseUnit, volumeMlPerBaseUnit,
  referencePriceCentsPerTradeUnit, qualityPolicy, shelfLifeSimSec?, legalCategory,
  iconAsset, meshAsset?, materialVariants[], equipSlot?, placeableDefId?,
  consumeEffectId?, allowedContainers[], licenseRecordId }
PlaceableDef { id,itemId, dimensionsCm[3], footprintHull, snapSockets[],
  supportRule, collisionProfile, allowedZones[], clearanceVolumes[],
  interactionSockets[], ports[], capacity?, conditionMaxBps, installTimeSec,
  installCostItems[], upgradeSlots[], animationSet, soundSet, meshVariants[] }
MachineDef { id,placeableDefId, recipeTags[], inputSlots[], outputSlots[],
  powerDemandUnits, waterDemandUnits, workerSkills[], cycleModifiers,
  maintenanceIntervalSimSec, faultPolicy, upgradeSlots[], cues }
RecipeDef { id, machineTag, inputs[{id,qty}], outputs[{id,qty}], waste[],
  durationSimSec, laborSeconds, powerRate, waterRate, qualityRuleId,
  cancellationPolicyId, requiredPermitTags[], category }
ServiceDef { id, stationTag, inputItems[], durationSimSec, capacity,
  customerEligibility, priceRef, queuePolicy, outcomeType }
BusinessTypeDef { id, legalCategory, zones[], requiredStationTagsAndCounts,
  allowedRecipes[], services[], jobDefs[], permits[], customerTypes[],
  startupTemplateIds[], progressionProfileId, npcPolicyId }
```
Validate every ID and reference, unique socket/port IDs within placeable, dimensions >0, finite transforms, nonnegative cost, positive durations, output quantity <= capacity, no dangling animation references, no recipe with empty inputs unless funded service/explicit resource origin. Validate licenses and legal categories. A consumed placeable stack creates exactly one placed object and its empty owned containers; remove reverses or converts to salvage as policy. State is never stored in static assets.

## CAT-02 | Starter product catalog
These items are enough for initial headless town. Service IDs have no carryable stock unless otherwise noted. Food is an abstract product, not nutrition guidance. Additional exact variants author in CSV after baseline validation.

| ID suffix (`item.`) | Trade unit | EC ref | Stack | Tags / consumer |
|---|---|---:|---:|---|
| raw_food | crate | 4 | 20 | farm, perishable, processor |
| packaged_food | unit | 8 | 50 | grocery, household, 7-day shelf life |
| meal | unit | 12 | 10 | restaurant, 1-day shelf life |
| water_supply | 1 service unit | 2 | virtual | utility |
| fuel | L | 10 | tank only | gas station, vehicles, 1000 base units/L |
| lumber | board | 15 | 40 | factory, construction |
| cut_board | piece | 22 | 40 | assembly |
| fasteners | pack | 5 | 100 | assembly, construction |
| furniture | crate | 350 | 4 | households, export |
| steel | piece | 25 | 40 | upgrades, maintenance |
| concrete | block | 12 | 40 | foundations |
| glass | panel | 18 | 20 | windows |
| packaging | carton | 2 | 100 | food and factory |
| repair_kit | kit | 25 | 10 | machine and vehicle service |
| detergent | unit | 3 | 50 | laundry |
| medical_supply | unit | 15 | 30 | clinic, abstract |
| office_supply | unit | 5 | 50 | firms/agencies |
| arcade_part | unit | 20 | 20 | maintenance |
| decor | unit | 50 | 10 | household discretionary |
| seed_food | unit | 2 | 100 | lawful agriculture |
| crop_output | token | config | 20 | fictional restricted gameplay only |
| contraband_input | token | config | 20 | fictional abstract scenario only |
| contraband_output | token | config | 20 | fictional abstract scenario only |
| salvage | unit | 4 | 40 | repair/recycle |

Default mass/volume for prototype: food/packaging 1 kg/2 L, lumber 3 kg/6 L, furniture crate 30 kg/150 L, construction block 10 kg/5 L, small supplies 0.5 kg/1 L, explicit overrides per asset. Player backpack max 30 kg/40 L; heavy items require carry mode, dolly or vehicle. Volume and mass constraints both enforced; tank-only fuel cannot enter backpack. Quality at creation 10000 unless recipe; perishable lots expire by sim clock, disposal emits event, no silent disappearing reserved stock. No active illegal content in default lawful test seed. Service IDs: `service.rent_day`, `service.power_day`, `service.water_day`, `service.laundry`, `service.arcade_session`, `service.clinic_visit`, `service.delivery`, `service.construction_work`, `service.vehicle_repair`, `service.property_brokerage`, `service.audit`, `service.patrol`, `service.case_review`. Paid agencies funded by public wallets not per-arrest revenue.

## CAT-03 | Functional starter equipment
All dimensions rough authoring bounds, verify against final mesh collision. Electrical/water values are fictional capacity units per hour, not engineering specifications. Costs EC. Each piece has interaction socket for player, NPC access marker, footprint and optional service clearance. Standard interaction height 0.8–1.2m, aisle target ≥1m where accessible. Asset ID `asset.<id>` generated mapping.

| Equipment ID suffix | Cost | Footprint m | Function / capacity | Power/water |
|---|---:|---|---|---|
| workbench | 250 | 2x1 | assembly 1 job, 4 output slots | 0/0 |
| cutter | 800 | 2x2 | cutting 1 job, 20 boards buffer | 2/0 |
| packer | 450 | 2x1 | packing 1 job, 50 output | 1/0 |
| storage_rack | 120 | 2x1 | 250kg/600L | 0/0 |
| pallet | 30 | 1x1 | 500kg/1m³, transportable | 0/0 |
| conveyor_segment | 100 | 1x1 | 1 crate/min, logical transfers | 1/0 |
| pos_terminal | 200 | 1x1 | 1 customer queue | 1/0 |
| retail_shelf | 100 | 2x1 | 100 units, visible facings | 0/0 |
| refrigerator | 400 | 2x1 | 150kg, cold-storage flag | 2/0 |
| kitchen_station | 500 | 2x1 | 1 meal job, 10 output | 2/1 |
| dining_table | 100 | 2x2 | 4 seats | 0/0 |
| fuel_pump | 1200 | 1x1 | 1 vehicle fueling slot | 2/0 |
| fuel_tank | 2000 | 3x3 | 1000L logical storage | 0/0 |
| vehicle_lift | 1000 | 3x5 | 1 service bay | 2/0 |
| display_pad | 100 | 3x6 | 1 vehicle listing | 0/0 |
| grow_plot | 100 | 2x2 | lawful abstract farm cycle | 0/1 |
| washer | 350 | 1x1 | 1 laundry service job | 1/2 |
| dryer | 350 | 1x1 | 1 laundry service job | 2/0 |
| arcade_cabinet | 500 | 1x1 | 1 entertainment session | 1/0 |
| exam_station | 600 | 2x2 | 1 abstract clinic slot | 1/0 |
| office_terminal | 250 | 1x1 | admin, brokerage or agency UI by permission | 1/0 |
| evidence_locker | 300 | 1x1 | case-scoped inventory | 0/0 |
| utility_panel | 300 | 1x1 | 20 capacity, abstract graph | 0/0 |
| water_node | 250 | 1x1 | 20 capacity, abstract graph | 0/0 |
| abstract_scenario_station | policy | 2x2 | fictional event-only state | abstract |

Vehicle defs separate in VEHICLE. Furniture family: bed, couch, table, chair, desk, cabinet, light, mirror, rug, sink, toilet, shower, stove prop, TV, plant, wall art, sign; variants share IDs with material/color choices; interaction types seat, sleep, storage, toggle, decorative. Structural family: foundation 2x2m, floor 2x2m, full wall 2x3m, half wall 2x1.5m, roof flat/sloped, corner, door frame, door, window frame, pane, column, stairs, ramp, rail, fence, parking bay, road/decal; support and BOM in CONSTRUCTION. Each tier defines concrete cost and functional attributes; decorative skins don't alter collision or capabilities. Build initial 75 distinct definitions incl variants before gate; don't inflate functional count by colors alone.

## CAT-04 | Starter recipes and services
Game durations in simulated seconds, one job unless noted. Resource tokens for crime are deliberately fictional and abstract; do not add actual substances, real chemical equipment or processes.

| Recipe | Input -> output | Station | Duration | Labor |
|---|---|---|---:|---:|
| food_pack | 2 raw_food + 1 packaging -> 2 packaged_food | packer | 120 | 60 |
| cut_boards | 1 lumber -> 2 cut_board | cutter | 120 | 60 |
| furniture | 4 cut_board + 1 fasteners + 1 packaging -> 1 furniture | workbench | 600 | 300 |
| meal | 1 raw_food -> 1 meal | kitchen_station | 180 | 120 |
| farm_food | 1 seed_food + plot utility entitlement -> 10 raw_food | grow_plot | 21600 | 300 |
| laundry | 1 detergent + reserved washer and dryer -> service.laundry | washer/dryer | 1800+1200 | 120 |
| repair | 1 repair_kit -> condition recovery (max 2000 bps) | authorized station | 300 | 300 |
| clinic_visit | 1 medical_supply -> validated game health service | exam_station | 300 | 180 |
| arcade_session | reserved cabinet -> time-limited entertainment | arcade_cabinet | 300 | 0 |

Food pack and farm yields are abstract, not physical mass conservation; declared transformations reconcile per item. Farms require plot capacity and actual inputs, no infinite output. Production rates in headless seed use scaled station counts and queues, not special NPC multipliers. Reference prices and costs must be tuned, especially low-margin food and capex. At v1, upgrades use 1 slot each for throughput +20% (cap 2), efficiency -10% utility use (cap 2), capacity +25% (cap 2); bounded multiplicative or additive rules explicitly stored; no zero-duration/free production. Upgrade consumes purchased kit and downtime, preserves contents. Cosmetics separate from economic upgrade.

## CAT-05 | Delivery and validation
Implement editor import, content validator, generated registry digest, asset thumbnail/index (tags, license, dimensions, collision, socket, compatible skeleton, quality tier), export CSV for balance review. Create fixtures for every required station in BUSINESS; missing actual mesh/animation means placeholder status, not feature complete. Every content pack has dependency versions and license provenance. Test all definitions can load headless, each placeable preview and install, item unit conversion, overflow, invalid IDs, incompatible containers, upgrades, missing asset and old-save aliases. No copying assets into distributable builds without verified license.
