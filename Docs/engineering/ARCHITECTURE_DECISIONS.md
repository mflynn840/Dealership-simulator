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
