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
| Ten additional distinct vehicles | 0/10. No Unreal vehicle assets or Blender source files created. |
| World persistence and multiplayer | Pending. Unit IDs exist in the running world. Save/load and per-player authorization, reconnects, shared stock and atomic durable commits remain open. |

The existing catalog contains County Trail Buggy, Apex GT Sports Coupe, Midnight Track GT, Gold Coast Roadster, Enterprise High-Roof Van, BuildMart Utility Van, Civic Commuter Sedan, Rancher 4x4 Pickup, Overland Family SUV and County Interceptor Cruiser. Its entries share model families or fall back to the generic dealership pawn. Source references include `/Game/Vehicles/OffroadCar`, `/Game/Vehicles/SportsCar` and `/Game/County/Vehicles/BP_CountyStarterCar`. These paths are existing content.

## Asset sourcing

- [Epic's City Sample Vehicles](https://www.fab.com/listings/2909157b-ddfa-4cef-a925-69dc2467021f) is publicly listed as free UE-only content and advertises 13 drivable vehicles across several body styles. Acquisition, on-disk mesh and skeleton inspection, UE 5.9 migration, collision, seating, and integration with the County vehicle interface are pending.
- No assets acquired or imported. Record each chosen mesh and its license in the asset provenance records before integration.

## Verification

- Standalone CMake build and CTest passed with AddressSanitizer and UndefinedBehaviorSanitizer. Five test groups ran, including authorization, rejected funding, stale/expired quotes, title transfer, duplicate commands, wallet balances and gross profit. Expanded the shared bank receipt fingerprint to hold all 40 bytes written by the existing transfer code.
- Windows source, config and project descriptor verified against WSL before the Editor build. The Windows map has pre-existing external-actor differences, so preserve that work and use a synchronized disposable map/copy for rendered regression evidence.
- Windows UE 5.9 `EnterpriseCountyEditor Win64 Development` build passed. Build log is `Saved/Verification/Dealership/windows-editor-build.log`.
- Windows Editor Automation passed `EnterpriseCounty.Gameplay.DealershipCatalogLanAndNpcHeads` in a transient test world. Report is `Saved/Verification/Dealership/Automation/index.json`. The first `-game` launch discovered zero tests. The successful retry used Editor context. Neither launch was a multiplayer lifecycle test.
- A second Windows Editor Automation run passed seven regression tests for wallet commands, construction placement, the generic business and employee flow, Chaos configuration, controls/camera and entry/exit. Report is `Saved/Verification/Dealership/Regression/index.json`. Across both runs, four tests passed cleanly and four passed with warnings for empty asset engine-version metadata or seat-fit rejections. The reported cockpit pose remains open.
- Rendered gameplay and Qwen review are NOT RUN. The Windows sandbox contains local external-actor changes, and a synchronized disposable map was not set up for this checkpoint. No MP4 or telemetry was produced. Save/reconnect and multiplayer lifecycle are NOT RUN because the durable world adapter and authenticated dealership commands are pending.

## How to exercise the current slice

Open `C:\EnterpriseCountyBuild\EnterpriseCounty.uproject` in the configured Windows UE 5.9 Editor and run the County Driving Sandbox in standalone. Open the phone with P and select Dealership. Purchase a model and inspect the handover pad. In Session Frontend, run `EnterpriseCounty.Gameplay.DealershipCatalogLanAndNpcHeads` for the two-unit identity and delivery acknowledgment assertions.

## Exact next action

Add a plot-bound inventory in the construction subsystem backed by CountySimCore and the same ledger. Replace the Lot 01 wholesale step with an actual unit order and bind receipt to a vehicle arriving at a free display pad. Wire inspection and verified test-drive events to the quest journal. Route the title-sale step through a funded buyer, accepted quote, and bank settlement. Only then retire the scripted dealership payout. Continue with durable snapshots, employee delegation, service, content production, and full rendered and multiplayer gates.
