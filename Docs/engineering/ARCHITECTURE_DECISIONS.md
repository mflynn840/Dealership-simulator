---
noteId: "6d350db0f6ab11f1830d93fc53eec03a"
tags: []

---

# Architecture decision records

## ADR-0001: Preserve Chaos Vehicles as the ground-vehicle solver

- **Status:** Accepted.
- **Context:** Existing vehicle Blueprints, the buggy and cargo van already use Chaos wheeled movement. Maintaining another solver would split handling, collision, input and test ownership.
- **Decision:** Keep Chaos Vehicles authoritative for wheels, chassis movement, suspension, braking and transmission. The shared native vehicle base applies common input/camera/profile behavior; each model supplies measured configuration and geometry.
- **Consequences:** Chaos remains the required runtime plugin/module dependency. New vehicles extend the profile/component system. Any replacement requires a separate ADR, migration plan and comparative tests.

## ADR-0002: Keep the simulation domain pure C++

- **Status:** Accepted.
- **Context:** Economy/domain rules must be testable without a rendered UE world and usable by local/server workflows.
- **Decision:** `CountySimCore` stays C++20 with no UObject/renderer dependency. Unreal module adapters call domain contracts and maintain authority.
- **Consequences:** Keep CMake/CTest and Unreal module builds separate; no actor types in core public headers.

## ADR-0003: Retain the current damage/ability owner; evaluate GAS per feature

- **Status:** Accepted for current implementation; Gameplay Ability System remains under evaluation.
- **Context:** The project has current health/combat code and the long-term design mentions more complex status effects. Enabling GAS alone does not justify a second gameplay-ability owner.
- **Decision:** Do not migrate current systems until a scoped ADR measures need, migration cost, multiplayer implications and rollback path.
- **Consequences:** No GameplayAbilities plugin or module dependency is currently required by a County runtime module.

## ADR-0004: Use a common automatic transmission profile over Chaos

- **Status:** Accepted; tuning remains in progress.
- **Context:** User requires automatic forward/reverse for all current vehicles with reusable model configuration. RPM-only shift thresholds failed when an authored engine curve lost torque before its configured redline.
- **Decision:** Preserve Chaos's automatic gearbox and derive the shared profile from the configured torque curve, effective usable redline, wheel radius, final drive and user-selected 95 mph target. Record actual gameplay speed separately and require ground-contact evidence for top-speed claims.
- **Consequences:** Every vehicle must be tested through W-driven shifts and S brake-to-reverse in PIE/package; the active 95 mph target has passed straight-line checks, but ratio math does not replace ground-contact telemetry or route/package tests.

## ADR-0005: Author occupant base pose before using bounded UE IK

- **Status:** Provisional; current prototype fails rendered ergonomic acceptance.
- **Context:** Repeated arbitrary bone/root changes produced a compressed/twitching driver and hidden van occupant.
- **Decision:** Use a complete authored vehicle-seat pose as the base and a UE Animation Blueprint/Control Rig or other installed Unreal IK framework for restrained wheel/pedal contacts. Keep vehicle-local targets per model and leave occupancy/seat ownership in `UVehicleSeatComponent`. The current frozen Quaternius sequence + `UPoseableMeshComponent` + AnimationCore solve is diagnostic/prototype code until an authored sequence passes rendered review. Prefer a verified free Manny-native source before any paid pack; do not silently acquire or import a license-restricted asset.
- **Consequences:** Test pelvis, body proportions, joints, footwell, steering hands and exit transition in lit side/interior/cockpit views for both buggy and van. Source-level bone assertions supplement but cannot replace rendered acceptance. No custom full-body solver, arbitrary bone scaling, or whole-vehicle scale fix.

## ADR-0006: Use one vehicle/occupant cockpit contract

- **Status:** Accepted for the current vehicle platform; fit values and the pose renderer remain under validation.
- **Context:** Each vehicle had independent seat, wheel, pedal, limb, camera, and transition assumptions. Future character/vehicle models would otherwise require more hard casts and repeated one-off tuning, while the buggy's dimensions are still in question.
- **Decision:** Add the small Unreal reflected `CountyGameplayContracts` module. Enterable vehicles implement `ICountyVehicleInterface`; seat-capable characters implement `ICountyVehicleOccupantInterface`. `UVehicleSeatComponent` owns attach/exit and pose lifecycle. One vehicle-body frame defines seat, pelvis, pedal, footwell, elbow, leg, and clearance data; live hand contacts use a steering-wheel frame. A profile fit report gates entry and may select bounded seat/pedal adjustments. Keep screening metrics distinct from geometry collision checks and rendered acceptance. Do not scale a character to force a fit; resize or replace a vehicle whose cockpit cannot support the approved driver profiles.
- **Consequences:** Both gameplay feature modules depend on `CountyGameplayContracts`, which has no dependency on Chaos, UI, renderer, or either feature module. Current fit measurements are approximate and do not pass a model on their own. Each new model needs a native/Blueprint adapter, validated cockpit profile, fit-boundary regression cases, transition/input tests, and captured rendered review. A non-Chaos model must adapt its own speed and safe-stop behavior through the same interface before use.

## ADR-0007: Use shared County health and a bounded training firearm owner

- **Status:** Accepted for the prototype foundation; dynamic gameplay and presentation gates remain open.
- **Context:** The active on-foot owner is `ATP_ThirdPersonCharacter` and `ATP_VehicleAdvPlayerController`. The template exposes `ICombatDamageable` and `ACombatDummy`, but no shared County health state, general E interaction contract, County firearm collection, or projectile simulation existed. The LIFE-04 design keeps player-vs-player damage disabled by default. A parallel inventory or GAS adoption would add owners without solving this scoped gap.
- **Decision:** Keep health in `UCountyHealthComponent` and one standardized `FCountyDamageEvent`; attach reusable health/life components to characters and health to range targets. Reuse the controller, Enhanced Input, UMG, Actor Components, physical materials, `UProjectileMovementComponent`, and AI hearing. Add `UCountyInteractionComponent` plus `ICountyInteractable`, bounded `UCountyEquipmentComponent`, shared `ACountyFirearm`/`ACountyProjectile` actors, five Primary Data Asset definitions, and a runtime `ACountyTrainingRange`. Retain the `ACombatDummy` adapter and current vehicle/appearance/camera owners. Player-vs-player projectile damage is denied by default and target health can opt in only for a future scenario policy.
- **Compatibility and migration:** Character movement, local V perspective selection, vehicle C camera selection, vehicle seat ownership, current UI, appearance meshes, and vehicle input contexts remain with their current owners. The old dummy damage interface delegates into shared health, so its physics impulse and broken-constraint behavior remain while vitality state is centralized. Combat equipment is intentionally limited to firearm slots and ammunition; business inventory and persistent ownership are unaffected.
- **Rollback:** Remove the new `Source/TP_ThirdPerson/Combat` owners, their controller components/bindings and the combat mapping contexts/assets, then restore the pre-existing dummy damage callback. Remove `ACountyTrainingRange` spawning and surface-channel configuration. Keep the existing vehicle seat, appearance, camera, menu, HUD, and movement owners intact. Re-run vehicle input/camera/entry/exit and appearance tests after rollback.
- **Validation gates:** UE 5.9 editor build, `Scripts/test_unreal_automation.sh` health/definition checks, projectile and firearm PIE pickup/fire/reload/obstruction/death tests, PvP denial test, first/third-person and vehicle context regression, surface audio/render review, plus packaged and multiplayer authority validation before production use. Build and nine automation tests pass; runtime sequence, packaged build, multiplayer, audible review and weapon pose/impact polish remain unverified.
- **Dependencies:** No plugin, third-party library, or project module was introduced for combat. The new feature uses modules already listed by the project. GAS, CommonUI, Smart Objects, and a general inventory framework remain unadopted.

## ADR-0008: Designate Lvl_CountyDrivingSandbox as the canonical shipping default map

- **Status:** Accepted; map-asset setup changes and Windows Editor verification are open owner/editor actions (see A013 report).
- **Context:** The Section 1 P0 audit found `Lvl_CountyDrivingSandbox` as the current `GameDefaultMap`, `EditorStartupMap`, and GameMode default, while describing only a sandbox/proving-ground map in the County inventory. Package A013 requires a clear shipping-world map ownership decision and removal of sandbox-default ambiguity. `Config/CountyWorld/county_layout_v1.json` already anchors the 5 km x 5 km county generation on this map's spawn campus (`existing_anchor.map_asset`), and `Docs/plan/world_and_map.md` directs expansion outward from it without a competing spawn hub.
- **Decision:** `/Game/County/Maps/Lvl_CountyDrivingSandbox` is the canonical shipping default map: the single persistent county world. Its Campus Training and Vehicle Campus content is the retained first-spawn anchor, not a prototype artifact. `GameDefaultMap`, `EditorStartupMap`, and `GlobalDefaultGameMode` in `Config/DefaultEngine.ini` keep pointing at it with ownership comments recorded. Test-only maps (`Content/County/Tests/Maps/Lvl_CountyVehicleProvingGround`, template variant maps) must never be set as shipping defaults; they are test assets, not candidates for the default-map slot. No second shipping world map is created at this stage; a separate vertical-slice map is deferred until the county expansion in `Docs/plan/world_implementation_checklist.md` passes its regression gates, and any such map must then be registered here before becoming a default.
- **Gameplay Framework ownership:** World settings authority stays with the map's `WorldSettings` GameMode override; the shipped default remains `BP_CountySandboxGameMode` (derived from the shared vehicle-aware `ATP_VehicleAdvGameMode`). `Content/County/Maps/` has exactly one shipping map so the existing `EnterpriseCounty.Sandbox.ProjectOwnedMapAndVehicleDefaults` uniqueness assertion stays valid; no parallel map or GameMode ownership is introduced.
- **Owner actions required (map binary not edited by this package):** the World Design owner must, in the Windows Editor: (1) set the map's World Settings GameMode override to `BP_CountySandboxGameMode` so the shipping map self-selects its GameMode independently of `GlobalDefaultGameMode`; (2) confirm World Partition/data-layer settings match the county direction (`Docs/plan/WORLD_DESIGN.md` WORLD-01/WORLD-03); (3) verify cold-launch loads this map without `No scene loaded` (A001 gate) and record startup evidence. Until then, the config-level default is authoritative and unambiguous.
- **Compatibility and migration:** No asset content changed. Existing automation, spawn anchors, campus transforms, and GameMode vehicle routing are untouched. `Config/DefaultEditorPerProjectUserSettings.ini` remains per-user editor state and is not a shipping default source.
- **Rollback:** Restore the three `[/Script/EngineSettings.GameMapsSettings]` keys to any previously owned map/GameMode; the ownership comments may be kept or removed. No data migration is involved because no asset content changed.
- **Validation gates:** NOT RUN — Windows Editor map-load verification (cold launch opens the shipping map with populated viewport, correct GameMode, World Partition state) requires the configured Windows Editor path per `AGENTS.md`; recorded in the A013 handoff report with the concrete blocker. Config-only changes here are verified by reading back the edited file and confirming the automation test still targets the same map path.
- **Dependencies:** No plugin, module, or third-party dependency introduced. Related packages: A001 (Editor startup repair), A014 (evidence reconciliation).

## ADR-0009 | Route staffed business cycles through shared stock and settlement

**Status:** Accepted for the initial workflows.

`UCountyConstructionSubsystem` currently advances the business counter, phone and delegated staff through scripted steps. Those consumers keep their entry points and existing plot IDs. The new pure C++ owner validates stock, timed work and settlement through the existing `Bank`. The construction subsystem supplies the world clock, market seed and authenticated standalone operator. Counter and phone read the same committed progress. The pre-existing fixed sandbox player identity limits mutations to standalone for these workflows.

Migrate retail, restaurant, factory, farm, laundromat and arcade cycles first. Preserve non-migrated types and existing assets. Bind the dealership quest gates to delivered units, return from a test drive and title settlement. Carry business state and receipts in the shared world snapshot with a versioned shape. Existing snapshots without business data load with empty business state. The runtime world's durable save adapter remains a separate integration gate. To roll back this checkpoint, roll back the adapter and core together on a disposable verification world. Before enabling a durable runtime migration, verify data round-trip and preserve the source save.

Test insufficient funds and stock, price and revision races, out-of-order requests, timed jobs, duplicate commands before and after snapshot restore, and successful existing counter/phone calls. Verify real world scenes and multiplayer separately.

## ADR-0010 | Put the one-time opening film in a separate non-default map

- **Status:** Accepted for the standalone opening flow; Windows Editor map creation, build and gameplay verification are open.
- **Context:** The opening accident, funeral, coach and airport scenes were being staged at a high Z offset inside the playable County world. The user requires a real map boundary and explicit travel for the accident/funeral/second-airport sequence. The existing save system already owns a confirmed appearance checkpoint and pending-film flag in a `UGameInstanceSubsystem`.
- **Decision:** Keep `/Game/County/Maps/Lvl_CountyDrivingSandbox` as the canonical shipping default. Add `/Game/County/Maps/Lvl_OpeningCinematic` as a packaged, non-default map used only for the one-time standalone film. `ATP_VehicleAdvPlayerController` opens the cinematic map after appearance confirmation; `ACountyOpeningSequence` owns transient scene staging there; the game-instance save subsystem preserves the opening marker, stages the Autosave checkpoint before return, and lets the county world restore before handing off to the airport arrival. The second airport is an `ACountyRegionalAirport` instance inside the cinematic world. No second gameplay/save authority is introduced.
- **Implementation boundary:** Accident terrain, funeral/home call, lawyer and coach sets are built at ground-level map coordinates. The crash uses the County car meshes and CC BY 4.0 County forest rocks, the existing Niagara `NS_Damage` impact burst, and the project's glow material/light components for the fire beat. The separate map is added to `MapsToCook`; it does not replace the County default or start map.
- **Compatibility:** Appearance creation and its initial checkpoint remain in the managed County world. The opening movie is still only triggered by the existing pending-film checkpoint. Return stages the same Autosave through `UCountySaveSubsystem::StageLoad`, restoring the playable County and preserving the existing gate-arrival / taxi / Town Hall sequence. Existing saves with no pending opening film do not visit this map.
- **Rollback:** Remove the two OpenLevel calls and transient travel/return state, restore the six-shot sequence to the existing County-owned airport, remove the `MapsToCook` row and editor map creation helper, and restore the pre-existing opening actor implementation. Existing checkpoint schema and data require no migration.
- **Validation gates:** NOT RUN — root is creating/saving the map through the verified Windows UE 5.9 Editor after syncing current WSL source. Then verify the actual map load and cook inclusion, build the Windows target, test save/return and load/resume, and inspect the rendered crash, funeral, airport, and arrival handoff with the gameplay-video SOP. Until the map asset is saved and those gates pass, this remains implemented source plus an editor-creation script, not a build-verified or playtested feature.
- **Dependencies:** No plugin was introduced or enabled. The already-installed, engine-enabled Niagara runtime module is now a private `TP_VehicleAdv` dependency for the opening impact burst; it is recorded in the dependency registry and changelog.

**ADR-0008 follow-up:** Its temporary deferral of a second County map is superseded only for this non-default opening cinematic map. The canonical playable/default map and its GameMode ownership remain unchanged.
