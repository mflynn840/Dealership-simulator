---
noteId: "a102a2e2f5e011f1a30b47a8b5ed7f95"
tags: []

---

# Vehicles, driving, fuel and cargo
v0.3 | Owns physical vehicle representation and logistics interface | Depends on CORE, PROD, ITEM, WORLD


> **Cross-cutting camera requirement:** The playable character must support switching at runtime between first-person and third-person views while on foot. This applies across all gameplay domains; vehicle camera modes are separate. See `PLAYER_LIFE_DESIGN.md` LIFE-02 for behavior and `TESTING_SPECIFICATION.md` LIFE-02 for acceptance checks.

## VEH-01 | Vehicle classes and data
Use UE Chaos Vehicles or equivalent supported native vehicle system validated at M0, not custom physics solver. Prototype one van, then compact car, pickup, box truck, forklift, patrol car and tractor. `VehicleDef {id,mesh,physicsConfig,seatSockets,cameraProfiles,cargoCapacityKg/L,allowedCargoTags,fuelCapacityMilliL,consumptionProfile,basePrice,repairProfile,upgradeSlots,handlingPreset}`. `VehicleState {id,defId,ownerId,accessPolicy,pose,lastSafePose,fuelMilliL,conditionBps,odometerCm,cargoContainerId,appearance,upgradeIds,seatAssignments,parked,rev}`. Vehicle ID and cargo persist independently of actor. Fictional tuning values for game, not actual vehicle specifications.

| Class | EC price | Cargo kg/L | Seats | Fuel L | Purpose |
|---|---:|---|---:|---:|---|
| Compact | 8,000 | 100/300 | 4 | 40 | personal, dealership |
| Van | 12,000 | 800/4000 | 2 | 60 | first delivery vehicle |
| Pickup | 16,000 | 900/2500 | 4 | 70 | builder/farm |
| Box truck | 35,000 | 3500/15000 | 2 | 100 | freight |
| Forklift | 6,000 | 500/1000 lifted | 1 | 20 | yard handling, restricted road use |
| Patrol | agency | 100/300 | 4 | 50 | duty-only access |
| Tractor | 22,000 | attachment-defined | 1 | 80 | farm work |

Vehicle purchase/lease uses wallet + title transaction; default starter rental rather than grant of ownership. Seller must own unencumbered title or approved lien payoff, cargo emptied or explicitly excluded and removed before sale. Appearance changes color, wheels cosmetic, trim; performance upgrades bounded in game config, not physical tuning tutorial. Agency vehicles tied to shift; no sale or personal ownership. Insurance optional later; baseline recoverable tow and paid repair.

## VEH-02 | Controls and network authority
Keyboard W/S throttle/brake/reverse, A/D steer, space parking brake, E enter/exit, C camera, F lights (mapping customizable); gamepad analog steering/throttle. Exit only speed <1 m/s and legal exit socket clear; if blocked offer alternate seat side or wait. Provide a cockpit camera and a third-person chase camera, switched with the vehicle camera input (default C); blend safely between them. The selected vehicle camera is independent of the on-foot first-/third-person setting and may persist as a local preference. Automatic transmission baseline, no manual clutch. Driver input timestamp and sequence, clamp [-1,1], rate limit 30 Hz, server authoritative movement; client predicts/visual smoothing, correction when pose diverges. Physics sim target 60 Hz local, server tick target 30 Hz with supported substep if required, tune after measurement. Do not trust client speed, fuel or cargo pose. Seat claim atomic: driver must have key/capability, be in range of door, vehicle stopped, seat free. Passenger seat similar. Driver disconnect immediately release throttle, server brakes to stop and park or safe tow; cargo untouched. No teleport to evade costs; tow fee/availability validated. Vehicle parked safe pose recorded at low speed every 30 real seconds and at exit; live physics transform not written every frame. On restart restore parked/last safe pose, occupancy cleared, cargo persistent, fuel/condition last committed.

## VEH-03 | Fuel and condition
Fuel consumption derived from server movement: per traveled distance + idle elapsed engine-on time; fixed-point residual to avoid rounding exploitation. Starter van baseline 12 fictional L/100km plus 0.5 L/game hour idle (drive distance in world meters, time factor for idle can be tuned for playability). Clamp displacement when teleported/towed; tow does not count as driven distance. Accumulate consumption in memory and commit every 5 real sec or on refuel/exit/important event; for crash durability, bound uncommitted consumption, use durable checkpoint of odometer and fuel or pre-reserve small fuel budget before drive interval. Never acknowledge sale/refuel using stale fuel. At empty fuel taper throttle, safely stop; no free refill. Pump workflow: park in bay, reserve vehicle capacity and station stock, escrow max cost, timed fill, commit chunks or final actual qty, stop early refunds remainder. Tank-only inventory unit conversion explicit. NPC trips consume same rate model plus route estimate, no free cargo transport. Collision damage from server physics impact threshold mapped to bounded condition cost, cosmetic dents optional. Condition below 2000 bps disables new commercial routes; below 500 safely disables driving. Game repair uses shop slot + repair kit + duration, capped recovery. No irreversible loss or full realistic deformation in baseline.

## VEH-04 | Cargo and deliveries
Cargo logical container tied to vehicle. Authorized operator opens parked accessible bay, views manifest/free mass+volume, loads items via PROD transfers. Physical crates are representations; forklift lift reserves pallet custody, attaches visual proxy, commits destination transfer when placed. Never allow same pallet carried by two clients. Cargo secured flag for shipment, no arbitrary physics ejection generating copies. Contract delivery checks destination zone, route status, manifest and receiver authorization. NPC truck follows logical graph route with valid travel time, fuel stock, driver wage, wear, cargo capacity, and payment; when near players instantiate actor and transfer route lease. Driving manually or dispatching employee are equivalent service options. Traffic AI starts with lane spline/graph, safe spacing, stops at designated intersections, bounded route reroutes; no sophisticated traffic optimization until base delivery works. Park vehicles logically off-road at valid parking spots when not active. Impound/recovery only authorized game case, no unrestricted vehicle theft in default mode.

## VEH-05 | Acceptance and feel
Two clients enter same driver seat, rejected unlicensed entry, disconnect at speed, fuel partial fill, duplicate purchase, restart while cargo loaded, collision/wear, repair, tow, NPC route transfer and pickup/drop race. No title/stock/fuel duplication. Drive test route 1km including turn, reverse, park, ramp, intersection; target responsive steering, no persistent wheel clipping, no involuntary flips at ordinary speed. Test 100ms RTT and 1% loss, measure correction rate and p95 divergence, tune native replication. Both vehicle views have adjustable FOV and sensitivity; camera horizon, collision, and motion-sickness settings are configurable. Test view switching while stationary and driving, including tight spaces and exit/entry transitions. Human playtest with controller and keyboard; no claim of realistic driving until approved. Vehicle models, collision, lights, engine audio and tire effects require ART gate.
