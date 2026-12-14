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
