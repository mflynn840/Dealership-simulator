---
noteId: "6d355bd3f6ab11f1830d93fc53eec03a"
tags: []

---

# Framework ownership and reuse

Before creating a new system, find its owner below and extend that system. An enabled plugin is not evidence that a feature has been integrated.

## Ownership matrix

| Responsibility | Owner / framework | Adoption and current integration | Reuse rule and required gate |
|---|---|---|---|
| Game rules, spawn routing and shared world state | GameMode; GameState | County sandbox GameMode; persistent match simulation is not present | Rules/spawning belong in GameMode; shared replicated state belongs in GameState. Test spawn/respawn authority before multiplayer claims. |
| Local input, camera, menus and HUD lifetime | PlayerController, Enhanced Input, UMG | Active in `ATP_VehicleAdvPlayerController` and on-foot controller | Keep input mapping and local view state with the controller. Test context handoff, camera orbit while stopped/moving, and settings focus. |
| On-foot movement | Character/Pawn, CharacterMovementComponent, Animation Blueprint | `ATP_ThirdPersonCharacter`; supports first/third-person on foot | Keep locomotion in the Character/Pawn; use components for cohesive reusable features. Test movement and camera switching after every vehicle exit. |
| Player data that survives respawn | PlayerState | Existing Unreal ownership point; feature state remains future work | Put per-player persistent runtime state in PlayerState, never in a transient Character or HUD. |
| Character customization | `UCountyCharacterAppearanceComponent`, skeletal mesh modularization, morph targets, Animation Blueprint, IK Rig/Retargeter, SaveGame cosmetic profile | Runtime selection now applies two sex-shaped body presets, ten face presets, ten hairstyles plus bald, and five items each for shirts, pants, shoes and hats using shared-skeleton, morph-compatible assets. Build and catalog tests are in place; full visual compatibility across locomotion, weapons and both vehicle cabins remains an open acceptance gate. | Keep appearance cosmetic and separate from gameplay state. Validate supported body/outfit combinations against collision, locomotion, camera, weapon handling and each vehicle seat before expanding the catalog. |
| Vehicle physics and wheel behavior | Chaos Vehicles / Chaos Physics | Active shared `ATP_VehicleAdvPawn` with model-specific buggy and cargo van setup | Chaos remains the single ground-vehicle solver. Keep mass, tires, suspension, steering and engine data per model. Gate with driving scenarios and packaged target builds. |
| Occupant seat, pose and enter/exit | `UVehicleSeatComponent`; authored seated base in an Animation Blueprint or Control Rig layer; Unreal IK for wheel/pedal contact | Shared entry/exit is active. Current Quaternius `Driving_Loop` + `UPoseableMeshComponent`/AnimationCore implementation remains provisional and fails full rendered pose/readability review. The old facing test used the wrong mesh axis; zero relative yaw now passes actor-forward and Quinn mesh-local +Y checks in both profiles. Headless A/D reports show signed input and opposing left/right hand movement along the rim for both models. A free Manny-native driving clip and specialist packs are candidates, not acquired. | Inspect `DEPENDENCIES.md` before asset/framework changes. Treat the current poseable-mesh path as a prototype; test an authored seated base with the IK layer embedded in a reusable Unreal animation system, then fit each vehicle profile to measured anatomy. Avoid guessed bone transforms. Require lit side, cabin and cockpit review plus actual A/D direction, footwell and transition tests. |
| Automatic transmission and top-speed target | Shared automatic profile over `UChaosWheeledVehicleMovementComponent` | Active six-speed automatic and reverse; target 95 mph. Fresh grounded W/S captures measured 95.0 mph for the buggy and 95.1 mph for the van, with all six forward gears and reverse motion. | Keep automatic shifts for current cars. Validate achieved speed with wheel contact; do not report the target as achieved from gearing calculations or an off-road/airborne run. Curves, rough terrain and packaged builds remain unverified. |
| Vehicle fuel, condition and ownership | Vehicle Actor Components, data assets and authoritative simulation commands | Planned; starter vehicles do not implement persistent fuel/title/condition | Compose one owner per concern. Keep ledgers out of vehicle presentation components and HUD. Test integer quantities, authority and duplicate commands. |
| General object interaction | Enhanced Input, Actor Components, interfaces/delegates; Smart Objects if reservation/placement semantics help | Vehicle entry/exit uses the shared seat component; a general world interaction system is future work | Extend one shared interaction contract. Use interfaces for unrelated actors and delegates for one-to-many change events. |
| Health and damage | Existing Unreal Damage/health owner and Actor Components; Gameplay Tags | Current template owner remains; Gameplay Ability System plugin is installed but disabled and under evaluation | Keep one damage/health architecture. Any GAS migration needs an ADR, compatibility plan and tests before code moves. |
| Firearms and combat | Existing template combat owner; Projectile Movement, animation montages, Niagara/audio | Template pickup/equipment and aiming are present | Extend current equipment/damage owners. Test pickup, equip, aim, fire, reload, ammo and first/third-person presentation together. |
| Inventory and equipment | Actor Components, structs/Data Assets/Data Tables, Gameplay Tags, authoritative commands | County inventory is not complete | Use one inventory owner and checked integer quantities. Test capacity/equip, duplicate commands, save/load and client authority. |
| NPC decisions, police and wanted levels | AIController, AI Perception, StateTree or Behavior Tree, Gameplay Tasks and Navigation | StateTree plugins/template are configured; County schedules, dispatch and police behavior are planned | Choose one decision framework per NPC class. Keep deterministic inspectable AI; pedestrian NavMesh alone cannot drive road vehicles. |
| Traffic and vehicle AI | Road graph/ZoneGraph plus a dedicated vehicle controller over Chaos | Not yet integrated | Separate high-level intent from low-level steering/braking. Test route, lanes, intersections, yield behavior and scale. |
| Banking, business and economy | Pure C++ `CountySimCore`; command/event model; World/GameInstance subsystem adapters | Core domain and CTest coverage are active; full game ledger/UI remains incremental | Use integer minor currency, stable IDs, revisions and idempotent server commands. UI and actors never own balances. |
| Persistence | SaveGame for small local state; explicit repository/service for durable economy | SaveGame exists for small project state; durable economy store is not implemented; SQLite is only a candidate | Design schema/version/migrations and stable IDs before persistence. SaveGame alone does not establish production economy durability. |
| Multiplayer and online sessions | Unreal replication, server-authoritative RPCs/properties; Online Services only after provider ADR | Server target and authority design exist; multiplayer gameplay is not tested | Keep protected state server-owned. Select Iris/Replication Graph/provider only after measured need; test dedicated server, latency, reconnect and relevancy. |
| UI, accessibility and input navigation | UMG and Enhanced Input; CommonUI/Common Input only if navigation requirements justify them | Controls menu, graphics settings, HUD and UMG are active; CommonUI is not enabled | Display owner state; do not duplicate it in widgets. Test focus, controller navigation, resolution scaling and input method changes. |
| Audio and visual effects | MetaSounds/Audio Mixer; Niagara; physical materials | Native engine capabilities are available; polished vehicle integration is not verified | Drive effects from measured RPM/surface/impact state. Profile high-frequency effects and use pooling where needed. |
| County/open world | World Partition, Data Layers, Landscape, PCG, HLOD/streaming and instanced meshes; Water as needed | Playable sandbox/test map exists; scalable county world is future work | Keep roads and terrain project-owned. Generate selectively and measure memory, streaming, navigation and target hardware. |
| Tests, captures and performance | Unreal Automation/Functional Testing; CTest; Gauntlet when scaling; Insights/Visual Logger; loopback MCP | Build, 6 local Unreal automation checks, C++ core tests, dependency audit and offscreen capture scripts are available | A build, logic test, physics scenario, package run and rendered visual gate are separate evidence. Do not use still images as proof of dynamic behavior. |

## Framework decisions

- **Chaos Vehicles stays authoritative for ground vehicle movement.** The shared vehicle platform can own input orchestration and profile application, but must configure and call Chaos rather than create an independent vehicle simulation.
- **Use Actor Components to compose features.** Seat/occupant behavior is reusable and model profile data stays outside the player Character. Extract later features (interaction, health, inventory) into independently testable components.
- **Use C++ for authoritative state and heavy/reusable logic; Blueprints for presentation and authored configuration.** Keep `CountySimCore` free of Unreal UObject and rendering APIs.
- **Use curve/data assets for static tuning.** The common transmission builder samples configured engine torque output and wheel dimensions to derive automatic shift points and gearing; record the authored profile and the measured gameplay result separately.
- **Keep the current damage/health architecture.** GAS is under evaluation only; migrate only with an ADR proving that the project needs abilities, replicated attribute effects, or gameplay effects and that migration will not create two owners.
- **Evaluate samples as references, not drop-in architectures.** Lyra, Game Animation Sample, City Sample/PCG and Content Examples have explicit availability and reuse notes in [`DEVELOPMENT_TOOLS.md`](DEVELOPMENT_TOOLS.md). Import only the part that satisfies a measured requirement.
- **Treat enabled Control Rig/FullBodyIK as capability, not proof of use.** The current seated pose path uses a stable animation and UE AnimationCore two-bone solve. Adopt a Control Rig graph only when it is authored, tested, and improves the complete seated pose.

## Framework selection checklist

1. Identify the owning Gameplay Framework class/component and public contract.
2. Check the manifest and existing source for a current owner.
3. Inspect the exact installed UE 5.9 descriptor/header/source and official versioned documentation.
4. State the measured need, platform, license, runtime/editor scope, and removal path for a new dependency.
5. Add focused unit/integration tests before broad adoption; validate the actual asset and PIE/package behavior.
6. Update the registry and ADR. Never mark a framework integrated just because it compiles.

## Version-compatible primary references

- [Chaos Vehicles setup](https://dev.epicgames.com/documentation/unreal-engine/how-to-set-up-vehicles-in-unreal-engine?application_version=5.9)
- [Enhanced Input overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/input-overview-in-unreal-engine?application_version=5.9)
- [StateTree](https://dev.epicgames.com/documentation/en-us/unreal-engine/state-tree-in-unreal-engine?application_version=5.9)
- [Control Rig](https://dev.epicgames.com/documentation/en-us/unreal-engine/control-rig-in-unreal-engine?application_version=5.9)
- [Full Body IK in Control Rig](https://dev.epicgames.com/documentation/unreal-engine/control-rig-full-body-ik-in-unreal-engine?application_version=5.9)
- [IK Rig and retargeting](https://dev.epicgames.com/documentation/unreal-engine/ik-rig-in-unreal-engine?application_version=5.9)
- [Animation Blueprint Two Bone IK](https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-blueprint-two-bone-ik-in-unreal-engine?application_version=5.9)
- [Actor Components](https://dev.epicgames.com/documentation/en-us/unreal-engine/components-in-unreal-engine?application_version=5.9)
- [Unreal MCP](https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor?application_version=5.9)
- [UE 5.9 release notes](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-9-release-notes?application_version=5.9)
