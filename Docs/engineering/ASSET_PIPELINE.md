---
noteId: "6d355bd0f6ab11f1830d93fc53eec03a"
tags: []

---

# Asset pipeline and provenance

## Project conventions

- Organize Content Browser assets by feature and use `Content/County/<Feature>/...` for Enterprise County-owned content. Keep required source `.uasset` and `.umap` files in Git; never track `Saved`, `Intermediate`, `DerivedDataCache`, local builds, editor caches, credentials, or generated review output.
- Use existing folder prefixes: `SM_`, `SK_`, `M_`, `MI_`, `T_`, `BP_`, `DA_`, `A_`; keep canonical gameplay IDs independent of filenames.
- Preserve the imported source package in its own folder where practical; place modified project-owned derivatives in a County feature folder and record the parent asset and modifications. Never silently replace a source asset with an untraceable derivative.
- Do not scale an entire vehicle to compensate for character fit. Record source units, imported dimensions, pivot, skeleton, physics asset, collision, LODs, material slots, wheel radius and bone/sockets before integration.

## Required asset manifest fields

For each third-party or source-derived asset record:

```text
asset_id, project_path, source_url_or_package, creator, source_version,
license_name_and_version, acquisition_date, permitted_use_and_redistribution,
source_hash, parent_asset_id, modifications, UE_version, mesh_dimensions_cm,
unit_scale, pivot, skeleton/retarget_source, physics_asset, collision,
material_slots, dependencies, LODs, estimated_VRAM, validation_status
```

Mark `license_status=NOT_VERIFIED` if the listing’s license/provenance data has not been captured. Do not include raw restricted assets in a redistributable build until terms are verified. User acceptance of Fab's general EULA does not replace recording the individual listing and permitted use.

## Import and validate

1. Verify source and license before download/import; do not install a commercial item without explicit purchase authorization.
2. Quarantine the downloaded item outside shipped Content until its source, license, units, skeleton and engine compatibility are recorded.
3. Import a minimal subset. Preserve the original import; derive County-specific maps/skins/meshes in project-owned feature paths.
4. Inspect dimensions in centimeters, pivots, skeletal hierarchy, material dependencies, collision and physics assets. Use editor inspection and scripted measurements rather than screenshot guesswork.
5. Validate in the engine: compile/reimport warnings, collision view, materials, animation, representative gameplay, and target-platform cook. Save all required derivative/source assets.
6. Add provenance entry and references in the owning feature spec; run dependency and Git tracking checks.

## Current content inventory observations

- UE Third Person and Vehicle Template content exists under `Content/ThirdPerson`, `Content/VehicleTemplate`, and `Content/Variant_*`; treat it as Unreal template/source content under Epic's terms, not as original County art.
- County vehicle models, maps, HUD and the cargo van implementation are under `Content/County` and `Source/TP_VehicleAdv`.
- The current temporary vehicle occupant base is Quaternius' CC0 `Driving_Loop`, retargeted to Quinn at `/Game/County/Animation/Quaternius/Retargeted/AS_QuaterniusDrivingLoop_Quinn`. Its source, hashes, processing steps and attribution are recorded in `Content/ThirdParty/Quaternius_UniversalAnimationLibrary/ASSET_ATTRIBUTION.md`. The source pose passes numeric height/reach assertions, but fresh 2026-12-13 lit/cutaway captures still show an unnatural buggy lower-body fit and a cramped/partly hidden van occupant. Do not treat the current pose as visually accepted.
- Quaternius `Sitting_Idle_Loop` was prepared from the retained CC0 archive, retargeted temporarily, sampled in the headless editor, and rejected because its legs and arms do not form a vehicle-driving pose. Its temporary derived Unreal asset was removed; the imported asset should not reappear unless it passes a fresh pose review. The existing Fab `Going somewhere in vehicle` clip remains rejected for forward lean and an extended arm.
- Fab's `Going somewhere in vehicle` clip is retained as an evaluated candidate, not used by the seat code. Headless pose samples at 0–14 seconds showed a forward lean and extended arm; pelvis-to-crown measured 45.3 cm against the 62 cm regression threshold. Its listing ID, creator and license observations remain in `Content/Fab/Going_somewhere_in_vehicle/ASSET_ATTRIBUTION.md`. Do not redistribute raw source assets standalone; the Fab EULA and item terms apply.
- The next free candidate is Anderson Rohr's [Everyday Actions Pack 2](https://andersonrohr.gumroad.com/l/mocap_pack7): the seller lists a 60 fps `16_Driving` FBX on the UE5 Manny skeleton and permits personal/commercial use while prohibiting standalone redistribution. It is not acquired, imported, or tested in UE 5.9; no asset file or receipt has been added. If obtained, quarantine and inspect only this clip first.
- In the 2026-12-13 headless pose comparison, the temporary UE mannequin idle base measured the same roughly 31.7 cm shoulder-root span along vehicle-local X as the active Quaternius driving base. The idle clip was not adopted. A follow-up axis audit found the old facing assertion measured Quinn mesh-component +X even though the visible mannequin front is local +Y after the mesh’s baked -90° offset. That incorrect assertion forced a sideways actor yaw. Both vehicle profiles now use zero relative yaw and the regression measures actor forward plus mesh +Y; the van left foot was moved 5 cm forward within the footwell to remain inside its knee-angle limit. Corrected renders show forward-facing torsos and improved van readability, but the natural full seated-pose gate remains open. Do not use the shoulder measurement alone to rotate a character or alter body proportions.
- A public Fab search also found [In Car Animations](https://www.fab.com/listings/cdf95d19-0abc-4183-b913-2a822ca69442) by SoerGame. The listing describes 33 motion-captured in-car clips including driving and sitting in a car, and its metadata includes UE 5.9. The exact skeleton and item-specific terms are not visible in the public page; it is paid, unacquired, and untested. It is the next Fab preview candidate after account access.
- Other paid candidates are listed in `Docs/engineering/DEPENDENCIES.md`: `Drive Car` by animo-mocap (42 humanoid clips, including in-car idle and entry/exit; low public rating and native UE support only through 5.6), Fab's `Car Interaction Animset Vol. 01` (Manny-native per seller, 31 driving and 7 mount/dismount clips, no Animation Blueprints), and AssetLoom's 12-clip Vehicle and Seated pack (seller reports Blender validation, not Unreal validation). Do not purchase any without explicit authorization; compare skeleton, UE 5.9 import, real vehicle contact points, reviews, and per-item terms first.

## Visual review

Use `Scripts/capture_vehicle_review.py` and the official loopback Unreal MCP `SceneCaptureToolset` to create reproducible game-viewport/camera captures and telemetry without asking the user to open the game or send screenshots. Capture actual A and D input for both vehicle classes; inspect the signed wheel angle and hand positions. The side-view unlit capture is only a geometry/occlusion diagnostic; use the lit viewport for appearance acceptance. Store transient output under ignored `Saved/VehicleReview`; attach exact paths and review status to the test report. Captures prove the recorded camera/frame only; they do not substitute for dynamic playthrough, human feel review, or asset license review.
