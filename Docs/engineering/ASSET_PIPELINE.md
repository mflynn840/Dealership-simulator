---
noteId: "6d355bd0f6ab11f1830d93fc53eec03a"
tags: []

---

# Asset pipeline and provenance

## CC0 Asset Inventory — Check First

**Before sourcing new assets, review `outside_resources/cc0/ASSET_INVENTORY.md`** for pre-integrated CC0 libraries managed as git submodules:

| Category | Submodules | Key Assets |
|---|---|---|
| **Buildings** | `buildings/base_meshes`, `buildings/retro3d`, `buildings/polygonal_mind` | 900+ architectural elements, modular house kits, diner, skyscrapers, urban transit, sci-fi modular rooms |
| **Vehicles** | `buildings/retro3d/Vehicles` | PSX-style cars (11), forklift, vintage bike, Volvo, car ramps |
| **Characters** | `characters/avatars` | 300 VRM+FBX avatars, compatible rig, 6+ appearance combos each |
| **Furniture/Props** | `buildings/retro3d/Furniture`, `buildings/retro3d/Boxes_Barrels_Crates` | Armchairs, cabinets, kitchen electronics, storage, signage |
| **Industrial/Equipment** | `buildings/retro3d/Industrial`, `buildings/retro3d/Tools` | Plumbing/wiring, fire extinguisher, guard rail, pump station, traffic cones |
| **Foliage/Nature** | `buildings/retro3d/Nature` | Trees, bushes, hedges, camping gear, low-poly animals |
| **Roads/Streets** | `buildings/retro3d/Road` | Modular road segments, barriers, rocks |
| **Textures/Materials** | `textures/lily_surface_scraper` (tool) | Blender addon for ambientcg/Polyhaven CC0 PBR materials |

**Fresh clone reconstruction**: `git clone --recurse-submodules ...` or `git submodule update --init --recursive --remote outside_resources/cc0`

---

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

## Character wardrobe

The character appearance owner uses the existing modular `USkeletalMeshComponent` clothing slots and shared MakeHuman skeleton. Clothing components follow the animated presentation mesh with `SetLeaderPoseComponent`, then receive the supported body-fit morph weights from the appearance component. This is the project's initial, predictable skinned-clothing path; do not add cloth simulation to these garments without a demonstrated need and a separate performance/pose review.

Four occupation tops are project-authored derivatives of the tracked CC0 shirt, polo, jacket, and wool-trouser source meshes. The police shirt has a county badge and shoulder patch; the paramedic polo has a medical patch and reflective bands; the judge robe has a divided robe silhouette and white jabot; the criminal hoodie has a streetwear chest patch. The police and paramedic uniforms use distinct color palettes and caps. Rebuild their geometry and albedo maps with `python3 Scripts/generate_county_occupation_wardrobe.py`; Blender 4.5.17 and Pillow are authoring tools only. The generator runs the shared GLB preparation code before Unreal import, which expands sparse morph accessors and normalizes the root bone. Generated intermediates stay under the ignored `Content/County/Characters/MakeHuman/ImportSources/CountyWardrobe/`; saved runtime assets are under `Content/County/Characters/MakeHuman/Runtime/CountyWardrobe/`. See [`CharacterCreator-LICENSE-NOTES.md`](../../Content/ThirdParty/MakeHuman_CC0/CharacterCreator-LICENSE-NOTES.md) for source mesh and project addition attribution.

The role assets carry the shared 53-bone skeleton, the male/female shape channels, and the clothing-relevant height/weight/muscle fit targets. Unreal Interchange omits zero-only or unsupported channels from the runtime morph list, so verify those semantic fit targets on imported meshes instead of requiring every source face/animation channel on every garment. The appearance component drives each visible garment with `SetLeaderPoseComponent` and applies supported fit morphs. The Unreal appearance regression covers all four role mesh mappings, visibility, palette, and leader-pose setup; the PIE review also confirmed the selected shirt, pants, and shoes remain visible and share the presentation mesh through on-foot movement, a bent-knee seated pose, and post-exit walking. Diagnostic tooling lives in `Scripts/capture_vehicle_review.py`; the diagnostic cutaway views are not final lighting references. Capture the live UMG preview with Slate; `SceneCaptureToolset` renders the world but excludes UMG.

## Current content inventory observations

- County map source assets currently include five Fab CC BY 4.0 packs: Desktop Trees Pack 60, Roads 05, Realistic Bush Flower — Verdant Worlds Vol.08, Modular Urban Houses, and Old Furniture Pack. Their listing URLs, creators, source hashes, attribution, and target-platform notes are tracked in `Docs/engineering/dependencies.json` and the per-pack attribution files. `DefaultGame.ini` explicitly cooks these five asset roots for Win64 and Linux; `Content/ThirdPartyNotices/Fab/ASSET_CREDITS.md` is staged into each package. Source imports remain unchanged; any County-owned derivatives will be isolated under `Content/County/`. UE 5.9 asset inspection passed for the meshes and building Blueprints. Current Win64 Shipping and Linux Development BuildCookRun passed on 2026-12-14; manifests include all five roots and the Fab/weapon credit notices, and Linux cooked 1,131 packages. Map placement, interior walkability, material rendering, performance, and gameplay checks remain open. The packaged executables have not been launched; Linux runtime compatibility is therefore still unverified, especially for the Old Furniture listing whose platform metadata names Windows only.
- County foliage now has ten green, upright CC0 tree variants sourced from Retro3D's `tree_pack_1.1`: `tree02`, `tree04`, `tree07`, `tree09`, `tree10`, `tree11`, `tree16`, `tree19`, `tree21`, and `tree23`. Original FBX/PNG pairs, source revision, and hashes are retained in `Assets/Source/CountyTrees/Retro3D_CC0/README.md`. UE imports live under `Content/County/Environment/Meshes/OptimizedFoliage/`; each mesh receives a masked, two-sided material using its alpha atlas. The county HISM placement generator uses these assets with yaw-only world-Z rotation and the source trees are not modified. No plugin or runtime dependency was added. Windows import bounds and the saved-map replacement still require the visual gate recorded for this change.

- UE Third Person and Vehicle Template content exists under `Content/ThirdPerson`, `Content/VehicleTemplate`, and `Content/Variant_*`; treat it as Unreal template/source content under Epic's terms, not as original County art.
- County vehicle models, maps, HUD and the cargo van implementation are under `Content/County` and `Source/TP_VehicleAdv`.
- Firearm art source is tracked under `Content/ThirdParty/WeaponSources/`; UE-compatible GLB intermediates and imported runtime assets are isolated under `Content/County/Combat/WeaponSkins/{Source,Runtime}`. The current selection is one 4K PBR Poly Haven wood-grip pistol, the 2K PBR AK-47/M700/MP5 from Stein Games' CC0 Classic Weapons Pack v1.5, and Tevy's CC0 1.04 m pump shotgun. Local licenses, preparation notes, and SHA-256 inputs/derivatives are recorded in the source folder. Blender 4.5.17 prepares the GLBs; UE 5.9 Interchange imports the static meshes and textures. Five unused generated duplicate import folders were removed through the Unreal asset registry after confirming their primary meshes had no referencers; source assets and the active `Runtime` assets remain. No runtime dependency or Fab plugin was added for these weapons. Fresh PIE Slate captures under `Saved/CombatReview/gameplay-goal-2026-12-14/` confirm the imported PBR maps render on pickups and an equipped rifle. The current first-person hands/weapon presentation visibly clips and scales badly; keep firearm art acceptance open and do not describe the current result as hyper-realistic.
- The current temporary vehicle occupant base is Quaternius' CC0 `Driving_Loop`, retargeted to Quinn at `/Game/County/Animation/Quaternius/Retargeted/AS_QuaterniusDrivingLoop_Quinn`. Its source, hashes, processing steps and attribution are recorded in `Content/ThirdParty/Quaternius_UniversalAnimationLibrary/ASSET_ATTRIBUTION.md`. The source pose passes numeric height/reach assertions, but fresh 2026-12-14 lit/cutaway captures under `Saved/VehicleReview/gameplay-goal-2026-12-14/{buggy,van}/` still show an unnatural buggy lower-body fit and elevated/stiff arm poses in both vehicles; the van cockpit view also misses the steering wheel. The default seat path preserves source animation wrist rotation while IK follows live wheel contacts; this does not solve the overall posture. Do not treat the current pose as visually accepted.
- Quaternius `Sitting_Idle_Loop` was prepared from the retained CC0 archive, retargeted temporarily, sampled in the headless editor, and rejected because its legs and arms do not form a vehicle-driving pose. Its temporary derived Unreal asset was removed; the imported asset should not reappear unless it passes a fresh pose review. The existing Fab `Going somewhere in vehicle` clip remains rejected for forward lean and an extended arm.
- Fab's `Going somewhere in vehicle` clip is retained as an evaluated candidate, not used by the seat code. Headless pose samples at 0–14 seconds showed a forward lean and extended arm; pelvis-to-crown measured 45.3 cm against the 62 cm regression threshold. Its listing ID, creator and license observations remain in `Content/Fab/Going_somewhere_in_vehicle/ASSET_ATTRIBUTION.md`. Do not redistribute raw source assets standalone; the Fab EULA and item terms apply.
- Fab's free [Free Animation Library](https://www.fab.com/listings/481ef75b-892b-424f-a213-f1cc058c9c19) by voxel vision lists two car clips. This is the clearest free Fab animation preview candidate, but the exact poses, skeleton, loop quality and UE 5.9 retarget behavior have not been checked. It is not acquired or imported.
- Fab's free [Free Animations Pack](https://www.fab.com/listings/9e93d929-36e8-45f9-b925-325db1b9385d) by SoerGame includes selected animations from the paid In Car Animations collection, but its listing does not identify which in-car clips are included. The seller says the animations may be used for any purpose; keep the actual Fab item terms with any acquired content. It is not acquired or imported.
- Free Fab body/interior candidates include Switchboard Studios' [Vehicle Variety Pack](https://www.fab.com/listings/dc1ada50-2523-44b1-b0e2-a72d14076fb4) (five vehicles with interiors) and [Vehicle Variety Pack Volume 2](https://www.fab.com/listings/591e3b3f-9d49-4cd2-8e28-d471c1a10cab) (sedan, delivery truck, SUV and campervan). Epic's [City Sample Vehicles](https://www.fab.com/listings/2909157b-ddfa-4cef-a925-69dc2467021f) lists 13 drivable vehicles and is UE-only. These are fit/geometry candidates, not drop-in County vehicles; cockpit dimensions, licenses, UE 5.9 compatibility and shared-interface setup remain unverified. None is in the project.
- A free non-Fab candidate is Anderson Rohr's [Everyday Actions Pack 2](https://andersonrohr.gumroad.com/l/mocap_pack7): the seller lists a 60 fps `16_Driving` FBX on the UE5 Manny skeleton and permits personal/commercial use while prohibiting standalone redistribution. It is not acquired, imported, or tested in UE 5.9; no asset file or receipt has been added. If obtained, quarantine and inspect only this clip first.
- In the 2026-12-13 headless pose comparison, the temporary UE mannequin idle base measured the same roughly 31.7 cm shoulder-root span along vehicle-local X as the active Quaternius driving base. The idle clip was not adopted. A follow-up axis audit found the old facing assertion measured Quinn mesh-component +X even though the visible mannequin front is local +Y after the mesh’s baked -90° offset. That incorrect assertion forced a sideways actor yaw. Both vehicle profiles now use zero relative yaw and the regression measures actor forward plus mesh +Y; the van left foot was moved 5 cm forward within the footwell to remain inside its knee-angle limit. Corrected renders show forward-facing torsos and improved van readability, but the natural full seated-pose gate remains open. Do not use the shoulder measurement alone to rotate a character or alter body proportions.
- A public Fab search also found [In Car Animations](https://www.fab.com/listings/cdf95d19-0abc-4183-b913-2a822ca69442) by SoerGame. The listing describes 33 motion-captured in-car clips including driving and sitting in a car, and its metadata includes UE 5.9. The exact skeleton and item-specific terms are not visible in the public page; it is paid, unacquired, and untested. It is the next Fab preview candidate after account access.
- Other paid candidates are listed in `Docs/engineering/DEPENDENCIES.md`: `Drive Car` by animo-mocap (42 humanoid clips, including in-car idle and entry/exit; low public rating and native UE support only through 5.6), Fab's `Car Interaction Animset Vol. 01` (Manny-native per seller, 31 driving and 7 mount/dismount clips, no Animation Blueprints), and AssetLoom's 12-clip Vehicle and Seated pack (seller reports Blender validation, not Unreal validation). Do not purchase any without explicit authorization; compare skeleton, UE 5.9 import, real vehicle contact points, reviews, and per-item terms first.

## Visual review

Use `Scripts/capture_vehicle_review.py` and the official loopback Unreal MCP `SceneCaptureToolset` to create reproducible game-viewport/camera captures and telemetry without asking the user to open the game or send screenshots. Capture actual A and D input for both vehicle classes; inspect the signed wheel angle and hand positions. The side-view unlit capture is only a geometry/occlusion diagnostic; use the lit viewport for appearance acceptance. Store transient output under ignored `Saved/VehicleReview`; attach exact paths and review status to the test report. Captures prove the recorded camera/frame only; they do not substitute for dynamic playthrough, human feel review, or asset license review.
