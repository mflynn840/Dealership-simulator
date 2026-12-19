# Dealership implementation tracker

## Current checkpoint

| Area | Status |
| --- | --- |
| Inventory, quotes, ledger settlement and titles | Implemented in CountySimCore. Stock is ordered, delivered, listed and sold with revision checks. Customer profiles evaluate budget, wallet balance, market value, condition, preference match and patience. Accepted quotes expire. A successful sale posts the buyer debit and dealer credit, transfers the title and records gross profit. Exact settlement retries return the prior success. |
| Existing phone retail purchase and handover | Uses the construction subsystem's existing bank. Each purchased unit has a UUID shared with the spawned pawn. Successful spawning acknowledges delivery. This adapter is limited to standalone because the existing construction subsystem has a fixed sandbox player identity. Failed spawning leaves an ordered unit. Delivery retry UI is pending. |
| Lot 01 campaign | Purchase, staffing, upgrade and other generic business gates exist. The four-step Lot 01 operating loop still uses its scripted payout and test-drive step. The real settlement core has no gameplay entry point for owner-to-customer sales yet. |
| Employee roles and payroll | Existing generic slice only. Dealership roles still need navigation, schedules, task assignment, customer and service actions, and delegated permissions. |
| Warranty and service center | Pending. Needs coverage/claims, service work orders and parts, billing, lifts, physical bays, and dealer inventory locks. |
| Lot editing and UI | Pending. The existing phone purchase button is the entry point for this checkpoint. Lot layout, negotiation, work orders, stock and finance views and controller checks remain open. |
| Existing vehicles and animation | Catalog and source inventory inspected. The visible post-retarget solve updates the upper arm, forearm and wrist. The finger chains retain their retargeted pose. An inherited grip pose is a hypothesis for the reported finger twist. Inspect the actual wheel, hand, wrist, fingers, footwell and clearance in a real cockpit session. |
| Dealership sports and utility lineup | The C++ catalog defines 20 unique chassis hints: 8 sporty passenger vehicles and 9 practical/work utility vehicles in public retail, plus 3 county fleet special orders. Six Vehicle Variety Pack bodies and eleven City Sample bodies have shared Chaos setup records; the County buggy, sports body and cargo van complete the pool. A second local Qwen 4 pass found the upper-left green showroom heading crossing the yellow arrival instruction from 5–26 seconds. Human review confirmed the sampled 5.0, 11.0, 14.0 and 26.0 second frames. The objective prompt was centered; the Windows UE 5.9 Development Editor build and `EnterpriseCounty.Gameplay.DealershipCatalogLanAndNpcHeads` automation passed with the change. Fresh PIE/Qwen recheck is pending. Per-model driving/handling, seat fit, Shipping cook and packaged gameplay remain open. |
| World persistence and multiplayer | Pending. Unit IDs exist in the running world. Save/load and per-player authorization, reconnects, shared stock and atomic durable commits remain open. |

The lineup is a sports-and-utility specialist rather than a public service fleet. Its eight sporty listings are Apex GT Sports Coupe, Midnight Track GT, Gold Coast Touring Coupe, Civic Commuter Sport Sedan, Pinnacle Sport Sedan, Townline Sport Hatch, Roadline Performance Coupe, and County Apex Track Special. The nine public utility listings are County Trail 4x4, Enterprise High-Roof Van, BuildMart Utility Van, Rancher Work Truck, Overland Family SUV, Workhorse 4x4 Pickup, Enterprise Box Truck, Enterprise Flatbed, and Metro Delivery Van. County Freight Semi, County Transit Bus and County Refuse Truck remain contract special orders.

The six Switchboard skeletal bodies, eleven City Sample skeletal bodies, and three County body configurations give the project a 20-model pool. The local-source staging script copies licensed Unreal source only into the trusted Windows packaging workspace; raw Fab `.uasset` files remain out of public Git. Fab's current listings identify both Switchboard Vehicle Variety Pack tiers as free, but Volume 2 has no UE 5.9 install option in the live Fab editor search, so it is not included. No paid packs were acquired.

## Asset sourcing

- [Epic's City Sample Vehicles](https://www.fab.com/listings/2909157b-ddfa-4cef-a925-69dc2467021f) is free under Fab Standard Personal and Professional licenses, UE-only, and describes 13 drivable styles. Eleven skeletal meshes, physics assets, wheel classes and body visuals are imported locally under `C:\EnterpriseCountyBuild\Content\CitySampleVehicles` (not public Git). UE 5.9 AssetToolset confirmed 55 chassis/physics/wheel-class/body paths plus the shared vehicle animation path load. Body setup, movement and cabin fit still need build and gameplay verification.
- [Switchboard Studios' Vehicle Variety Pack](https://www.fab.com/listings/dc1ada50-2523-44b1-b0e2-a72d14076fb4) is free under Fab Standard Personal and Professional licenses. It supplies sports car, hatchback, pickup, SUV and box truck, plus the distinct `SK_Truck_Chassis` flatbed body. UE 5.9 AssetToolset confirmed the 30 configured skeleton, physics, animation and wheel-class references load. Chaos setup is now in C++; movement, cockpit fit, paint and packaged cooking remain unverified. Keep source files outside public Git.
- [Vehicle Variety Pack Volume 2](https://www.fab.com/listings/591e3b3f-9d49-4cd2-8e28-d471c1a10cab) is free and describes a sedan, delivery box truck, SUV and campervan. Live Fab search reports no install option for UE 5.9, so this pack is not included or acquired.
- The imported Vehicle Variety Pack contains 1.4 GB in its local Content folder. Its five vehicle dependency closure is about 1.18 GiB, including large texture packages. Do not copy the full source pack into public Git; stage the licensed local source only in the trusted Windows packaging workspace, and verify the cooked executable carries the integrated content.

## Recommended dealership inventory

The dealership should feel like a sports-and-utility specialist. Its public catalog targets eight sporty models and nine useful personal or business vehicles; refuse, bus, and semi-truck bodies stay in county fleet procurement. That gives customers clear reasons to browse without making public retail look like an agency depot.

| # | Showroom slot | Segment | Candidate body source |
|---:|---|---|---|
| 1 | Sport hatch | Sport | Switchboard Vehicle Variety Pack hatchback |
| 2 | Performance coupe | Sport | Switchboard Vehicle Variety Pack sports car |
| 3 | Sport coupe | Sport | City Sample vehicle 02 candidate; confirm shape in rendered review |
| 4 | Street coupe | Sport | City Sample vehicle 03 candidate; confirm shape in rendered review |
| 5 | Grand touring car | Sport | City Sample vehicle 05 candidate; confirm shape in rendered review |
| 6 | Track car | Sport | City Sample vehicle 06 candidate; confirm shape in rendered review |
| 7 | Sport sedan | Sport | City Sample vehicle 07 candidate; confirm shape in rendered review |
| 8 | Track special | Sport | Existing County SportsCar mesh |
| 9 | Trail 4x4 | Utility | Existing County OffroadCar body |
| 10 | Family SUV | Utility | Switchboard Vehicle Variety Pack SUV |
| 11 | Midsize 4x4 pickup | Utility | Switchboard Vehicle Variety Pack pickup |
| 12 | Delivery box truck | Utility | Switchboard `SK_Truck_Box` |
| 13 | Flatbed work truck | Utility | Switchboard `SK_Truck_Chassis` |
| 14 | Utility truck | Utility | City Sample vehicle 04; validate passenger/work use and axle setup |
| 15 | Cargo van | Utility | City Sample vehicle 01 van |
| 16 | Service van | Utility | City Sample vehicle 09 van |
| 17 | Enterprise cargo van | Utility | Existing CountyCargoVan pawn and distinct County body mesh |
| 18 | Semi tractor | County fleet | City Sample vehicle 08 truck |
| 19 | Refuse truck | County fleet | City Sample vehicle 11 truck |
| 20 | County bus | County fleet | City Sample vehicle 10 bus |

The C++ catalog and asset definitions implement the 20-body pool. The Windows Development Editor build and showroom automation passed; the real rendered review verified that sporty and utility stock are separated and that labels stay near the display cars without covering the customer aisle. This visual pass does not prove driving behavior or cockpit fit. Per-model drive tests, driver-seat fit, Shipping cook and packaged gameplay remain open. Different paint or horsepower values never count as distinct models.

## Verification

- `python3 -m unittest discover -s Scripts -p 'test_*.py' -v` passed 84/84 on 2026-12-18. `bash Scripts/test_cpp_core.sh` passed CTest 1/1; `python3 Scripts/audit_dependencies.py --metadata-only` passed (20 plugins, 5 project modules). The earlier standalone CMake build and CTest with AddressSanitizer and UndefinedBehaviorSanitizer also passed five dealership-domain groups, including authorization, rejected funding, stale/expired quotes, title transfer, duplicate commands, wallet balances and gross profit.
- Windows source, config and project descriptor verified against WSL before the Editor build. The Windows map has pre-existing external-actor differences, so preserve that work and use a synchronized disposable map/copy for rendered regression evidence.
- Windows UE 5.9 `EnterpriseCountyEditor Win64 Development` build passed for the current source. Build log is `Saved/Verification/Dealership/2026-12-19/dealership-grounded-side-sign-build.log`.
- Windows Editor Automation passed `EnterpriseCounty.Gameplay.DealershipCatalogLanAndNpcHeads` in a transient test world; report is `Saved/Verification/Dealership/2026-12-19/automation-grounded-side-signs/index.json` (succeeded with existing empty engine-version asset warnings). The first `-game` launch discovered zero tests. The successful run used Editor context. This is not a multiplayer lifecycle test.
- A second Windows Editor Automation run passed seven regression tests for wallet commands, construction placement, the generic business and employee flow, Chaos configuration, controls/camera and entry/exit. Report is `Saved/Verification/Dealership/Regression/index.json`. Across both runs, four tests passed cleanly and four passed with warnings for empty asset engine-version metadata or seat-fit rejections. The reported cockpit pose remains open.
- Current rendered dealership checkpoint (2026-12-18 local; 2026-12-19 UTC): Windows UE 5.9 PIE recorded 56 rendered frames over 28 seconds at the dealership entrance and during real W/A movement. Three screenshots and all source PNG frames are retained in `Saved/GameplayVideoQA/dealership-showroom-grounded-signs-20261219/live-run-final/`. Human inspection confirms the 8 sporty / 9 utility retail mix, visible car bodies, grounded signs, and no overlap with the quest/minimap lane. Qwen 4 review is pending; this clip does not test purchases, ownership, driving, or exit behavior.
- Final apron-clearance review (2026-12-19 local): the first screenshot pass revealed a legacy `GenFoliage_GrassTall_0185` actor on the pavement. World Partition cleanup removed five old grass/bush actors within the authored dealership clearing; `Saved/Verification/Dealership/2026-12-19/county-legacy-foliage-clearance-result.json` records their labels and packages. The capture at `Saved/GameplayVideoQA/dealership-sport-utility-apron-clear-20261219/live-run-final/` contains 56 rendered frames over 28 seconds, source PNG frames, three retained screenshots, actual W/A input and telemetry. Human inspection confirms the pavement is clear. The initial Qwen pass returned no findings; a second pass with run context and input telemetry identified the green Sports/Utility heading crossing the yellow arrival instruction from 5–26 seconds. Human review confirmed the 5.0, 11.0, 14.0 and 26.0 second frames. A new HUD layout centers the objective prompt; the Windows UE 5.9 Development Editor build and dealership catalog/showroom automation passed. Fresh PIE/Qwen verification is pending. The run's exact Qwen submissions and terminal responses are retained in `Saved/GameplayVideoQA/dealership-sports-utility-apron-clear-20261219/`. The analyzer had no local Whisper model. This scenario does not test purchases, ownership, driving or exit behavior.
- Build log: `Saved/Verification/Dealership/2026-12-19/dealership-grounded-side-sign-build.log`. UE automation report: `Saved/Verification/Dealership/2026-12-19/automation-grounded-side-signs/index.json` (one test succeeded with existing asset-version warnings). Actual per-model driving, cabin fit, cooked-package runtime, save/reconnect, and multiplayer lifecycle remain NOT RUN / open.

## How to exercise the current slice

Open `C:\EnterpriseCountyBuild\EnterpriseCounty.uproject` in the configured Windows UE 5.9 Editor and run the County Driving Sandbox in standalone. Open the phone with P and select Dealership. Purchase a model and inspect the handover pad. In Session Frontend, run `EnterpriseCounty.Gameplay.DealershipCatalogLanAndNpcHeads` for the two-unit identity and delivery acknowledgment assertions.

## Exact next action

Add a plot-bound inventory in the construction subsystem backed by CountySimCore and the same ledger. Replace the Lot 01 wholesale step with an actual unit order and bind receipt to a vehicle arriving at a free display pad. Wire inspection and verified test-drive events to the quest journal. Route the title-sale step through a funded buyer, accepted quote, and bank settlement. Only then retire the scripted dealership payout. Continue with durable snapshots, employee delegation, service, content production, and full rendered and multiplayer gates.
