---
noteId: "6d355bd1f6ab11f1830d93fc53eec03a"
tags: []

---

# Dependency registry

This registry is the source of truth for project dependency state. It distinguishes engine availability, project enablement, build linkage, and verified runtime use. The machine-readable records live in [`dependencies.json`](dependencies.json); validate them with `python3 Scripts/audit_dependencies.py`.

## CC0 Asset Libraries (Git Submodules)

**Location**: `outside_resources/cc0/` — managed as git submodules for reproducible pulls.  
**Inventory**: `outside_resources/cc0/ASSET_INVENTORY.md` — full catalog with UE5 readiness.

| Submodule | Source | Path | License | Status | UE5 Ready |
|---|---|---|---|---|---|
| `buildings/base_meshes` | M3-org/base-meshes | `buildings/base_meshes/` | CC0 | ✅ Submodule | ✅ GLB, cm scale |
| `buildings/retro3d` | M3-org/retro3d-assets | `buildings/retro3d/` | CC0 | ✅ Submodule | ✅ GLB/Blend, modular |
| `buildings/polygonal_mind` | PolygonalMind/initiative-opensource-release | `buildings/polygonal_mind/` | CC0 | ✅ Submodule | ✅ FBX + textures |
| `characters/avatars` | madjin/100avatars | `characters/avatars/` | CC0 | ✅ Submodule | ✅ VRM/FBX, retargetable |
| `tools/awesome_blender` | agmmnn/awesome-blender | `tools/awesome_blender/` | Various | ✅ Submodule | Reference only |
| `textures/lily_surface_scraper` | eliemichel/LilySurfaceScraper | `textures/lily_surface_scraper/` | MIT (tool) | ✅ Submodule | ✅ Blender addon |

**Fresh clone**: `git clone --recurse-submodules ...` or `git submodule update --init --recursive --remote outside_resources/cc0`

**Audio Policy**: Do NOT pull CC0 sound libraries. Generate SFX/music via project's internal audio tooling (see `Docs/plan/ART_DIRECTION.md` ART-05).

---

## Verified baseline

## Verified baseline

- Unreal Engine **5.9**, source build `5.9.0-0+UE5`, project association `5.9`; current local source commit is recorded in [`PHASE_0_STATUS.md`](../PHASE_0_STATUS.md).
- Linux development uses UE's bundled Clang/.NET toolchain in Ubuntu 24.04 WSL2. Windows targets are a separate build and cook gate.
- Runtime architecture is native Unreal C++ and the pure C++20 `CountySimCore`; Blueprints and Data Assets configure/present gameplay.
- The registry covers five project modules, three targets, the selected engine plugins used/configured by this project, asset provenance, and isolated Qwen3-TTS and Stable Audio 3 Medium authoring tools. These models are local content tools, not packaged-game dependencies. No project `.uplugin`, Git submodule, or vendored third-party runtime library was introduced for audio authoring.
- `EnhancedInput` and `IKRig` are enabled by the installed engine descriptor default and therefore have no explicit `.uproject` rows. `project_enabled` records effective enablement after applying that default.
- `python3 Scripts/audit_dependencies.py` always validates checked-in registry/project/Build.cs metadata. In this intentionally engine-less WSL checkout it reports installed engine descriptor/module validation as `NOT RUN`; use `--require-engine` only on a host that has the approved complete engine tree, where it fails if descriptor inspection cannot run.
- Playwright Test `1.66.0` is a pinned development-only Node package for the local production-readiness dashboard browser harness. It is not a game/runtime/editor dependency, does not ship, and launches the host's explicitly configured Chrome binary against a private local static server.

## Known third-party library gap

`Source/CountySimCore/Private/JsonWorldStore.cpp` includes `nlohmann/json.hpp`, and `Source/CountySimCore/CMakeLists.txt` requires `nlohmann_json`. `Scripts/setup_user_nlohmann_json.sh` staged the pinned Ubuntu `nlohmann-json3-dev=3.11.3-1` package under the user-owned prefix on 2026-12-15 without `sudo`; `Scripts/test_cpp_core.sh` discovered it and passed the standalone `CountySimCoreTests` suite. The Unreal module instead lists `RapidJSON`, which does not establish an include/distribution path for `nlohmann/json.hpp`; no current Unreal integration is verified. This record is intentionally **Configured**, not cross-platform actively verified. Resolve it through `A007`: replace the JSON prototype with approved SQLite-grade persistence, or make a separately reviewed cross-platform dependency decision. Do not describe the user-local standalone header as Unreal or production-persistence verification.
- UE 5.9 plugin descriptors are under the installed engine's `Engine/Plugins`. Descriptor version `1.0` is the plugin descriptor version, not a separate vendor release number.
- No dependency was installed during this audit. Existing enabled plugins and module dependencies were recorded from the actual `.uproject`, plugin descriptors, and `Build.cs` files.

## Adoption states

Use these exact states in the JSON registry: `Required`, `Installed`, `Configured`, `Actively used`, `Approved for future implementation`, `Under evaluation`, `Deferred`, `Rejected`, and `Deprecated`. A plugin enabled explicitly in `.uproject` or enabled through its installed `EnabledByDefault` descriptor is configured; mark it **Actively used** only when a current integration point is verified. `project_enabled` is effective enablement, not the presence of an explicit `.uproject` row. A successful link proves module availability, not correct gameplay behavior.

## Current framework and module map

| Area | Current implementation | Dependency evidence | Limits / next gate |
|---|---|---|---|
| Vehicle physics | Chaos Vehicles; shared `ATP_VehicleAdvPawn`, model-specific subclasses, `UVehicleSeatComponent` | `ChaosVehiclesPlugin`; `ChaosVehicles`, `ChaosVehiclesCore`, `PhysicsCore`; W/S and gear tests | Do not introduce a second vehicle solver. Per-vehicle physics tuning and packaged dynamic drive tests remain required. |
| Dashboard browser validation | Playwright Test harness at `Tools/ProductionReadinessDashboard/tests/run-dashboard-tests.mjs` using system Chrome | `package.json` pins `@playwright/test` `1.66.0`; exact license/version and system Chrome path recorded in `dependencies.json` | Development-only UI test. It validates dashboard workflow, not Unreal gameplay, video evidence, or human art/audio review. |
| Generic seat compatibility | `CountyGameplayContracts`; vehicle and occupant Unreal interfaces; shared seat component | `CountyGameplayContracts` has only Core/CoreUObject/Engine dependencies; both gameplay modules depend on the contract module | Fit reports are approximate screening; each model still needs measured geometry, fit-boundary tests and rendered pose/collision validation. |
| Player and vehicle input | Enhanced Input actions and mapping contexts | `EnhancedInput` engine plugin; `EnhancedInput` module; actual C++ bindings and controller contexts | Context ownership and held-input restoration are covered by local tests; gamepad coverage still needs playtest. |
| Character / vehicle pose | `UVehicleSeatComponent` evaluates a temporary Quaternius `Driving_Loop` base, computes wheel/pedal targets, and sends them through the occupant interface; `UCountyCharacterRetargetAnimInstance` now applies bounded `AnimationCore::SolveTwoBoneIK` to the visible post-retarget character pose | UE 5.9 `AnimationCore` module privately linked by `TP_ThirdPerson` and already used by `TP_VehicleAdv`; `IKRig` is enabled by default; ControlRig and FullBodyIK are not used by this seat path | The prior IK solved only a hidden pose mesh while the drawn appearance mesh followed unsolved retargeting. That mismatch is corrected in code; the render gate is pending fresh captures. The van wheel contacts were also corrected for the yawed wheel frame. Do not count the IK/build as proof of seated visual fit. Free Fab vehicle/animation options remain unacquired and untested; see candidates below. |
| Player/NPC framework | Gameplay Framework classes, Actor Components, `UTickableWorldSubsystem`, `AAIController`, Navigation; pure population schedule in `CountySimCore` | `StateTreeModule`, `GameplayStateTreeModule`, `AIModule`, existing `Engine` module; source integration uses authored `ACountyPopulationAnchor` and a 24-actor nearby cap | Population core/runtime bridge is source-implemented but the county map has no reviewed anchor placement yet. Household budgets/purchases, traffic, labor leases, near/far continuity, packaged performance and gameplay evidence remain open. Do not combine StateTree and Behavior Trees for one decision owner. |
| UI | UMG widgets, C++ state, project HUD/settings | `UMG`, `Slate`, `SlateCore` modules in Build.cs | Keep authoritative values in gameplay state; HUD is presentation. CommonUI is not enabled. |
| Simulation | `CountySimCore`, pure C++20, independent CMake/CTest build | project module `CountySimCore`, no UObject dependency; `CountySimCoreTests` | Do not move renderer, Actor, or Unreal object APIs into the simulation core. |
| Editor automation | Epic Unreal MCP plus EditorToolset; custom loopback capture/test scripts | `ModelContextProtocol`, `EditorToolset`; editor-only target allowlists; port bound to loopback in Config | MCP is experimental. Tool availability is per running editor, and MCP is not a shipping runtime dependency. |
| Unreal automation tests | UE Automation Framework, isolated transient worlds, C++ assertions | `UnrealEd` privately linked to `TP_ThirdPerson` only when `Target.bBuildEditor` is true; module source is `Engine/Source/Editor/UnrealEd/UnrealEd.Build.cs` | `UnrealEd` must not enter Game or Server targets. Tests still require Windows and Linux editor links; gameplay and visual acceptance remain separate gates. |
| Editor Python | UE Python and Editor Scripting Utilities are enabled for local editor work | `PythonScriptPlugin`, `EditorScriptingUtilities` editor allowlists | Repository automation currently uses Python standard library and MCP; the Python editor APIs are not a gameplay dependency. |

## County map asset sources

These source packs are installed in separate `Content` folders and licensed CC BY 4.0. Required credits and imported-source hashes are kept with each pack; the map still needs saved-level, runtime, visual, and target-platform validation before the sources count as an accepted map integration.

| Source | Project path | Intended map use |
|---|---|---|
| [Desktop Trees Pack 60](https://www.fab.com/listings/43b47da3-b552-4b6f-9deb-d638c26d3021) by Tree Master | `Content/Desktop_Trees_60/` | Instanced tree source meshes; County-specific optimization belongs under `Content/County/`. |
| [Trees Gen02 Volume 01](https://www.fab.com/listings/b7281477-1014-489d-b063-b53ddd5a48bd) by Immersive-Games | `Content/TreesGen02_01/` and `Content/County/Environment/Trees/Meshes/` | CC BY 4.0. Existing Acacia, Juniper and Pine derivatives cover the mixed forest. The Pine and Juniper meshes replace the crossed-card references and supply future civic foliage generation. |
| [Roads 05 — Scanned Photogrammetry Materials](https://www.fab.com/listings/c3c8f49c-c7d1-4b7e-9ef0-4b57bedbee0f) by ScansMatter | `Content/SM_Roads_05/` | Asphalt surface material for authored county roads. |
| [Realistic Bush Flower — Verdant Worlds Vol.08](https://www.fab.com/listings/d28716d3-202b-4192-a82a-e18f95914295) by Toro Studio | `Content/Foliage_Vol01/` | Instanced shrubs and civic garden dressing; Linux support is not listed by Fab. |
| [Modular Urban Houses](https://www.fab.com/listings/c6a42d9c-f2c5-4155-8ced-b1d6d1592f41) by Replex | `Content/Buildings04/` | Modular civic exterior shells; add and validate project-owned floors, access, signage and room dressing. |
| [Old Furniture Pack](https://www.fab.com/listings/2e77512a-87a4-4992-8d80-02f0e8d07b7f) by BB Arts | `Content/OldFurniturePack_01/` | Civic interior furniture; Fab lists Windows support, while Linux support is unverified. |
| [Bath Hygiene](https://sketchfab.com/3d-models/bath-hygiene-208f434fab0f4d918afd4dc1e27ed9ac) by Elbolillo | `Content/County/Environment/TownHall/Fixtures/` | CC BY 4.0 toilet and washbasin derivatives for the playable Town Hall. [Source manifest](../../Assets/Source/TownHall/ASSET_ATTRIBUTION.md) |

No plugin or runtime module was added for these imports. UE-native Landscape, editor scripting and instanced foliage are the selected owners; source imports remain intact, and map integration is not accepted until the current editor pass is reviewed and saved.

## Install and upgrade procedure

1. Confirm the selected UE association, installed engine root, plugin descriptor, exact module names, supported platforms, engine-version compatibility, documentation, and license.
2. Search existing code and the ownership matrix before adding another implementation of the same responsibility.
3. For a plugin, add only its actual identifier to `EnterpriseCounty.uproject`; record required plugin dependencies there or in a project plugin descriptor as Unreal expects.
4. Add only the required module identifiers to the owning module's `PublicDependencyModuleNames` or `PrivateDependencyModuleNames`. Prefer private linkage when public headers do not expose the dependency. Never put editor-only modules in a runtime target.
5. Configure the actual required assets/settings and the per-platform implications. Save asset changes through the editor and preserve `.uasset`/`.umap` source files in Git.
6. Update the JSON registry, framework guide, relevant subsystem spec, and dependency changelog. Run `python3 Scripts/audit_dependencies.py`, then build the editor/game targets and relevant automation/playtest gates.
7. Record exact commands, log paths, result, and limitations. Revert or disable a dependency if it adds no verified value or creates competing subsystem ownership.

Do not install, purchase, or enable every candidate listed in the framework guide. Commercial purchases require explicit user authorization. No unknown repository install scripts or network service dependencies are allowed.

## Registry coverage and candidate policy

The registry records the installed engine plugins relevant to current integrations, every explicit project plugin, all five project `Build.cs` owners, all three `Target.cs` files, and asset provenance. It deliberately does not enumerate every plugin shipped with the engine as if it were a project dependency. `future_candidates` names candidate plugins/modules only after checking the installed UE 5.9 descriptors; the Gameplay Message Router is deferred because no matching plugin/module was present in this engine tree. Candidate rows explain when to adopt them and their compatibility/license limits.

The Fab [City Sample Vehicles](https://www.fab.com/listings/2909157b-ddfa-4cef-a925-69dc2467021f) pack is imported into the private Windows UE 5.9 project and integrated in source as eleven per-model Chaos configurations. Fab currently lists Personal and Professional licenses as free and marks the pack UE-only; its search results list native asset versions through UE 5.3. UE 5.9 AssetToolset loaded the configured paths, but build and driving verification remain open. Raw source assets stay out of public Git and are copied only by the Windows packaging stage.

Use `python3 Scripts/audit_dependencies.py` for the full installed-engine descriptor/module check. CI runs `python3 Scripts/audit_dependencies.py --metadata-only`; it checks the manifest, local docs/assets, module/target declarations and ownership records without requiring UE on the hosted runner. The full local audit also validates effective plugin enablement, module identifiers, plugin Build.cs use, engine sample paths and editor-only leakage.

## Vehicle occupant-animation candidates

These are asset candidates for the open seat-pose gate. Status is not equivalent to acquisition or integration; inspect only the driving clip first, verify the actual skeleton/import in UE 5.9, and retain the source terms with the imported asset.

| Candidate | Listing evidence | Compatibility and license state | Next decision |
|---|---|---|---|
| [Free Animation Library, voxel vision](https://www.fab.com/listings/481ef75b-892b-424f-a213-f1cc058c9c19) | Fab currently lists it as free; the seller describes two car clips in version 2.0. | Exact poses, skeleton, loop quality, item terms, and UE 5.9 import/retarget behavior remain unverified. Not acquired. | Preview the two clips first, then inspect the hands, pelvis and legs against both cockpits in a disposable UE 5.9 test copy. |
| [Free Animations Pack, SoerGame](https://www.fab.com/listings/9e93d929-36e8-45f9-b925-325db1b9385d) | Fab currently lists it as free; its seller says it contains selected clips from the paid In Car Animations collection and permits use for any purpose. | Exact included car clips, skeleton, item terms and UE 5.9 import/retarget behavior are not identified. Not acquired. | Check the preview and exact included driving clips before treating it as a candidate pose. Keep Fab item terms with any acquired content. |
| [Everyday Actions Pack 2, Anderson Rohr](https://andersonrohr.gumroad.com/l/mocap_pack7) | Seller lists 22 FBX clips at 60 fps, including `16_Driving`, and an Unreal Engine 5 Manny skeleton. The pack is $0+; seller permits personal/commercial use and forbids standalone redistribution. | Promising free direct candidate for Quinn/Manny, but no download, source hash, FBX inspection, import, or UE 5.9 test has been performed. Gumroad acquisition/receipt is not in the repository. | Prefer this first: obtain only through the seller page, preserve its terms, inspect the driving clip, import it in a disposable test branch, and compare fit/steering captures. Do not copy the whole pack into the runtime project. |
| [Vehicle Variety Pack, Switchboard Studios](https://www.fab.com/listings/dc1ada50-2523-44b1-b0e2-a72d14076fb4) | Fab lists free Personal and Professional tiers; the local Windows project contains six skeletal body setups, including a flatbed chassis. | Shared Chaos configurations now map the source skeleton, physics asset, wheel classes and animation. Local asset paths load in UE 5.9; driving, cabin fit, paint and package checks remain open. | Keep using the County pawn/seat interfaces. Validate each source model in gameplay before counting it as a finished drivable car. |
| [Vehicle Variety Pack Volume 2, Switchboard Studios](https://www.fab.com/listings/591e3b3f-9d49-4cd2-8e28-d471c1a10cab) | Fab currently lists it as free; seller describes a sedan, delivery box truck, SUV and campervan, all with interiors. | Cabin dimensions, wheel/seat proportions, Chaos setup, and UE 5.9 County-interface compatibility are unverified. Not acquired. | Compare the sedan and van interiors as free cockpit/footwell references before changing the current body shape. Adapt only in a test copy until driver fit is proven. |
| [City Sample Vehicles, Epic Games](https://www.fab.com/listings/2909157b-ddfa-4cef-a925-69dc2467021f) | Fab lists 13 unique styles (sedan, coupe, SUV, hatchback, sports car, pickup, semi, garbage truck, taxi, bus and van); the local Windows project imports eleven skeletal bodies. | Fab lists free Personal and Professional licenses and UE-only content, with engine versions through UE 5.3. Paths load in UE 5.9; the County interface and per-model Chaos setup are implemented in source but not yet built or driven. | Keep police, refuse, bus and semi variants out of ordinary retail. Validate the actual body and cockpit before approving names or display placement. |
| [In Car Animations, SoerGame](https://www.fab.com/listings/cdf95d19-0abc-4183-b913-2a822ca69442) | Fab describes 33 motion-captured in-car animations, including driving and sitting in a car. The current listing metadata includes UE 5.9; the page has one 5-star review. | Paid Fab asset. Public listing does not identify its exact skeleton or expose item-specific license terms; UE 5.9 support is listed but import/retarget fit is not verified. Not acquired. | Best current Fab candidate to inspect after account access: check the exact license and price, then preview the driving clip and verify skeleton/contact alignment before purchase or import. Purchase requires explicit authorization. |
| [Drive Car, animo-mocap](https://www.fab.com/listings/04cf0db9-0e23-4e5e-b8f6-163b30cb50e3) | Fab describes 42 humanoid motion-capture clips: 38 driving idles plus four inside/outside transitions, with FBX/GLB/glTF options. | Paid listing, 2.3/5 from three reviews; its native UE asset versions stop at UE 5.6. Direct FBX import into UE 5.9 may be possible but is unverified. Not acquired. | Secondary candidate only; inspect the preview and import pipeline before considering it. Do not treat the rating or seller description as a compatibility test. |
| [Car Interaction Animset Vol. 01, SpectraMotions](https://www.fab.com/listings/55c80a94-955e-468b-904f-9df6155be5dd) | Fab seller describes 109 UE5 Manny animations, 31 driving/riding clips (idle, steering, reverse, braking, gear, etc.), and 7 mount/dismount/seat-transition clips. Animation Blueprints are not included. | UE5 skeleton is seller-claimed; UE 5.9 import/retarget behavior is unverified. Fab listing page does not expose selected price or item license terms in the unauthenticated view. Not acquired. | Stronger breadth candidate if the free mocap is unsuitable. Check Fab item price/license while signed in, then require explicit purchase authorization before acquiring. |
| [Vehicle and Seated Animation Pack, AssetLoom](https://assetloom.io/assets/vehicle-and-seated-pack) | Seller lists 12 clips including driving idle, left/right steering, entry/exit, FBX with UE5-style naming and alignment/contact helpers. Current listing says 300 credits and version 1.4.0. | Seller states personal/commercial use with no resale/sharing; listing says it was re-imported/checked in Blender but not opened in Unreal. Its mannequin FBX still requires UE skeleton/retarget verification. Not acquired. | Alternative if the Manny-native candidate does not fit. Do not purchase without explicit authorization; test all wheel/pedal contacts after import. |

Free Fab animation candidates are listed before paid options. Vehicle Variety Pack and City Sample Vehicles are installed only in the private Windows project and now have source-level shared Chaos mappings; their source listing claims do not prove wheel handling, body fit, rendering or package integration. The animation candidates remain unacquired and unused. Current seat captures, source links, test commands and exact adoption state are recorded in the dependency changelog, asset pipeline and vehicle goal.

Read [`FRAMEWORK_USAGE.md`](FRAMEWORK_USAGE.md) for the subsystem ownership matrix and [`DEVELOPMENT_TOOLS.md`](DEVELOPMENT_TOOLS.md) for sample-project, external tool, and Python package evaluations. A candidate entry does not authorize enabling a plugin, purchasing it, or importing content.

## License and asset handling

Code and engine plugins are governed by Epic's Unreal Engine EULA unless a plugin has a different license. Epic sample/template content and each Fab item retain their own terms. The Fab `Going somewhere in vehicle` item is retained as an evaluated, unused candidate; its listing and Fab Standard License govern use, and raw source assets must not be redistributed standalone. The active Quaternius driving animation is CC0 1.0; source archive, license, hashes and attribution are recorded under `Content/ThirdParty/Quaternius_UniversalAnimationLibrary/`. See [Fab EULA](https://www.fab.com/eula) for Fab content terms. This vehicle pass adds no plugin, library, Unreal module or target dependency; it uses the existing Chaos Vehicles framework with two locally staged Fab content packs.
