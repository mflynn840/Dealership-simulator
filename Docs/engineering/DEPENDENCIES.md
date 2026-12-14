---
noteId: "6d355bd1f6ab11f1830d93fc53eec03a"
tags: []

---

# Dependency registry

This registry is the source of truth for project dependency state. It distinguishes engine availability, project enablement, build linkage, and verified runtime use. The machine-readable records live in [`dependencies.json`](dependencies.json); validate them with `python3 Scripts/audit_dependencies.py`.

## Verified baseline

- Unreal Engine **5.9**, source build `5.9.0-0+UE5`, project association `5.9`; current local source commit is recorded in [`PHASE_0_STATUS.md`](../PHASE_0_STATUS.md).
- Linux development uses UE's bundled Clang/.NET toolchain in Ubuntu 24.04 WSL2. Windows targets are a separate build and cook gate.
- Runtime architecture is native Unreal C++ and the pure C++20 `CountySimCore`; Blueprints and Data Assets configure/present gameplay.
- The registry covers five project modules, three targets, the selected engine plugins used/configured by this project, and asset provenance. No project `.uplugin`, Git submodule, vendored third-party runtime library, or external Python package manifest was found during this audit.
- `EnhancedInput` and `IKRig` are enabled by the installed engine descriptor default and therefore have no explicit `.uproject` rows. `project_enabled` records effective enablement after applying that default.
- UE 5.9 plugin descriptors are under the installed engine's `Engine/Plugins`. Descriptor version `1.0` is the plugin descriptor version, not a separate vendor release number.
- No dependency was installed during this audit. Existing enabled plugins and module dependencies were recorded from the actual `.uproject`, plugin descriptors, and `Build.cs` files.

## Adoption states

Use these exact states in the JSON registry: `Required`, `Installed`, `Configured`, `Actively used`, `Approved for future implementation`, `Under evaluation`, `Deferred`, `Rejected`, and `Deprecated`. A plugin enabled explicitly in `.uproject` or enabled through its installed `EnabledByDefault` descriptor is configured; mark it **Actively used** only when a current integration point is verified. `project_enabled` is effective enablement, not the presence of an explicit `.uproject` row. A successful link proves module availability, not correct gameplay behavior.

## Current framework and module map

| Area | Current implementation | Dependency evidence | Limits / next gate |
|---|---|---|---|
| Vehicle physics | Chaos Vehicles; shared `ATP_VehicleAdvPawn`, model-specific subclasses, `UVehicleSeatComponent` | `ChaosVehiclesPlugin`; `ChaosVehicles`, `ChaosVehiclesCore`, `PhysicsCore`; W/S and gear tests | Do not introduce a second vehicle solver. Per-vehicle physics tuning and packaged dynamic drive tests remain required. |
| Generic seat compatibility | `CountyGameplayContracts`; vehicle and occupant Unreal interfaces; shared seat component | `CountyGameplayContracts` has only Core/CoreUObject/Engine dependencies; both gameplay modules depend on the contract module | Fit reports are approximate screening; each model still needs measured geometry, fit-boundary tests and rendered pose/collision validation. |
| Player and vehicle input | Enhanced Input actions and mapping contexts | `EnhancedInput` engine plugin; `EnhancedInput` module; actual C++ bindings and controller contexts | Context ownership and held-input restoration are covered by local tests; gamepad coverage still needs playtest. |
| Character / vehicle pose | `UVehicleSeatComponent` currently evaluates Quaternius `Driving_Loop` and uses bounded `AnimationCore::SolveTwoBoneIK`; this remains a prototype pose path | `AnimationCore` module; `IKRig` is enabled by default; ControlRig and FullBodyIK are configured but not currently used by this seat path | 2026-12-13 axis regression was corrected: Quinn faces along mesh-local +Y after its baked -90° mesh offset, so the old +X mesh check forced a sideways actor yaw. Both seat profiles now use zero relative yaw; tests check actor forward and mesh +Y. Actual A/D capture telemetry confirms the input sign and expected vertical hand response on both rigs. Corrected renders improve forward-facing torsos and van readability, but natural leg/pedal fit and steering animation still fail visual review. A free Manny-native driving mocap and specialist packs remain under evaluation; none is downloaded or integrated. See the candidate review below. |
| Player/NPC framework | Gameplay Framework classes, Actor Components, StateTree for template AI behaviors | `StateTreeModule`, `GameplayStateTreeModule`; active template source references | County-specific NPC schedules/traffic remain future work. Do not combine StateTree and Behavior Trees for one decision owner. |
| UI | UMG widgets, C++ state, project HUD/settings | `UMG`, `Slate`, `SlateCore` modules in Build.cs | Keep authoritative values in gameplay state; HUD is presentation. CommonUI is not enabled. |
| Simulation | `CountySimCore`, pure C++20, independent CMake/CTest build | project module `CountySimCore`, no UObject dependency; `CountySimCoreTests` | Do not move renderer, Actor, or Unreal object APIs into the simulation core. |
| Editor automation | Epic Unreal MCP plus EditorToolset; custom loopback capture/test scripts | `ModelContextProtocol`, `EditorToolset`; editor-only target allowlists; port bound to loopback in Config | MCP is experimental. Tool availability is per running editor, and MCP is not a shipping runtime dependency. |
| Editor Python | UE Python and Editor Scripting Utilities are enabled for local editor work | `PythonScriptPlugin`, `EditorScriptingUtilities` editor allowlists | Repository automation currently uses Python standard library and MCP; the Python editor APIs are not a gameplay dependency. |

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

The Fab [City Sample Vehicles](https://www.fab.com/listings/2909157b-ddfa-4cef-a925-69dc2467021f) listing is a candidate for cockpit-interface compatibility work. It is shown as free without a temporary discount and therefore is not part of the free-sale claim assistant. It has not been added to the library, downloaded, imported, or tested; verify the item terms and adapt project-owned geometry before use.

Use `python3 Scripts/audit_dependencies.py` for the full installed-engine descriptor/module check. CI runs `python3 Scripts/audit_dependencies.py --metadata-only`; it checks the manifest, local docs/assets, module/target declarations and ownership records without requiring UE on the hosted runner. The full local audit also validates effective plugin enablement, module identifiers, plugin Build.cs use, engine sample paths and editor-only leakage.

## Vehicle occupant-animation candidates

These are asset candidates for the open seat-pose gate. Status is not equivalent to acquisition or integration; inspect only the driving clip first, verify the actual skeleton/import in UE 5.9, and retain the source terms with the imported asset.

| Candidate | Listing evidence | Compatibility and license state | Next decision |
|---|---|---|---|
| [Everyday Actions Pack 2, Anderson Rohr](https://andersonrohr.gumroad.com/l/mocap_pack7) | Seller lists 22 FBX clips at 60 fps, including `16_Driving`, and an Unreal Engine 5 Manny skeleton. The pack is $0+; seller permits personal/commercial use and forbids standalone redistribution. | Promising free direct candidate for Quinn/Manny, but no download, source hash, FBX inspection, import, or UE 5.9 test has been performed. Gumroad acquisition/receipt is not in the repository. | Prefer this first: obtain only through the seller page, preserve its terms, inspect the driving clip, import it in a disposable test branch, and compare fit/steering captures. Do not copy the whole pack into the runtime project. |
| [In Car Animations, SoerGame](https://www.fab.com/listings/cdf95d19-0abc-4183-b913-2a822ca69442) | Fab describes 33 motion-captured in-car animations, including driving and sitting in a car. The current listing metadata includes UE 5.9; the page has one 5-star review. | Paid Fab asset. Public listing does not identify its exact skeleton or expose item-specific license terms; UE 5.9 support is listed but import/retarget fit is not verified. Not acquired. | Best current Fab candidate to inspect after account access: check the exact license and price, then preview the driving clip and verify skeleton/contact alignment before purchase or import. Purchase requires explicit authorization. |
| [Drive Car, animo-mocap](https://www.fab.com/listings/04cf0db9-0e23-4e5e-b8f6-163b30cb50e3) | Fab describes 42 humanoid motion-capture clips: 38 driving idles plus four inside/outside transitions, with FBX/GLB/glTF options. | Paid listing, 2.3/5 from three reviews; its native UE asset versions stop at UE 5.6. Direct FBX import into UE 5.9 may be possible but is unverified. Not acquired. | Secondary candidate only; inspect the preview and import pipeline before considering it. Do not treat the rating or seller description as a compatibility test. |
| [Car Interaction Animset Vol. 01, SpectraMotions](https://www.fab.com/listings/55c80a94-955e-468b-904f-9df6155be5dd) | Fab seller describes 109 UE5 Manny animations, 31 driving/riding clips (idle, steering, reverse, braking, gear, etc.), and 7 mount/dismount/seat-transition clips. Animation Blueprints are not included. | UE5 skeleton is seller-claimed; UE 5.9 import/retarget behavior is unverified. Fab listing page does not expose selected price or item license terms in the unauthenticated view. Not acquired. | Stronger breadth candidate if the free mocap is unsuitable. Check Fab item price/license while signed in, then require explicit purchase authorization before acquiring. |
| [Vehicle and Seated Animation Pack, AssetLoom](https://assetloom.io/assets/vehicle-and-seated-pack) | Seller lists 12 clips including driving idle, left/right steering, entry/exit, FBX with UE5-style naming and alignment/contact helpers. Current listing says 300 credits and version 1.4.0. | Seller states personal/commercial use with no resale/sharing; listing says it was re-imported/checked in Blender but not opened in Unreal. Its mannequin FBX still requires UE skeleton/retarget verification. Not acquired. | Alternative if the Manny-native candidate does not fit. Do not purchase without explicit authorization; test all wheel/pedal contacts after import. |

Current seat captures, source links, test commands and exact adoption state are recorded in the dependency changelog, asset pipeline and vehicle goal. No candidate is marked as installed, configured, or actively used until the relevant FBX and license evidence are in the repository and the UE build/gameplay/rendered gates pass.

Read [`FRAMEWORK_USAGE.md`](FRAMEWORK_USAGE.md) for the subsystem ownership matrix and [`DEVELOPMENT_TOOLS.md`](DEVELOPMENT_TOOLS.md) for sample-project, external tool, and Python package evaluations. A candidate entry does not authorize enabling a plugin, purchasing it, or importing content.

## License and asset handling

Code and engine plugins are governed by Epic's Unreal Engine EULA unless a plugin has a different license. Epic sample/template content and each Fab item retain their own terms. The Fab `Going somewhere in vehicle` item is retained as an evaluated, unused candidate; its listing and Fab Standard License govern use, and raw source assets must not be redistributed standalone. The active Quaternius driving animation is CC0 1.0; source archive, license, hashes and attribution are recorded under `Content/ThirdParty/Quaternius_UniversalAnimationLibrary/`. See [Fab EULA](https://www.fab.com/eula) for Fab content terms. No new third-party dependency was introduced for the current vehicle pass.
