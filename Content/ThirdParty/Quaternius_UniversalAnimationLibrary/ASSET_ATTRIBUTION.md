---
noteId: "quaternius-driving-loop-2026-12-12"
tags: [asset-provenance, vehicle, animation]
---

# Quaternius Universal Animation Library — driving loop

- Creator: Quaternius
- Source pack: [Universal Animation Library](https://quaternius.com/packs/universalanimationlibrary.html)
- Downloaded edition: Standard, Unreal/Godot GLB source
- Source archive: `Universal_Animation_Library_Standard.zip`
- Archive SHA-256: `cc73fc4e495b82958207316596317a3f40b9fa38065bde1027937452da537724`
- Source GLB inside archive: `Unreal-Godot/UAL1_Standard.glb`
- Selected clip: `Driving_Loop`
- License: CC0 1.0 Universal; the archive includes its own `LICENSE.txt`. The creator's pack page states that the library is CC0 and available for commercial projects.
- Acquisition: 2026-12-12; free package download, no purchase.
- Extraction: `Scripts/prepare_quaternius_driving_clip.py` validates the embedded license and writes a one-animation GLB to ignored `Intermediate/AssetPrep/Quaternius_Driving_Loop.glb`.
- Filtered GLB SHA-256: `acf65133785386120d186019319422b510685c9a1a0712d411c7d9a56739e1a4`
- Unreal import: UE 5.9 Interchange created a dedicated source mesh/skeleton and `Driving_Loop` sequence under `Content/County/Animation/Quaternius/Quaternius_Driving_Loop/`.
- Retargeting: source IK Rig `IKR_QuaterniusDrivingSource`, the project's Quinn IK Rig, and `RTG_QuaterniusDrivingToQuinn` produce `Content/County/Animation/Quaternius/Retargeted/AS_QuaterniusDrivingLoop_Quinn.uasset`.
- Integration: shared `UVehicleSeatComponent` samples this retargeted sequence at a fixed time and uses Unreal's non-stretching `AnimationCore::SolveTwoBoneIK` only for steering-wheel and pedal contacts. The animation's base body proportions are preserved; no runtime character or bone scaling is used.
- Status: configured and used as a temporary base by the buggy and cargo van. Automated retarget evaluation measured pelvis-to-crown height at 64.3 cm on Quinn's target skeleton. Fresh rendered captures on 2026-12-13 still showed outboard buggy leg placement and poor van head visibility, so this pose has not passed ergonomic visual acceptance.
- Candidate review: `Sitting_Idle_Loop` from the same retained CC0 archive was temporarily extracted and retargeted for evaluation, then rejected because its arm and leg pose did not fit a driving cockpit. The temporary derived Unreal asset was deleted; `Driving_Loop` remains the only active sequence from this archive.
- Redistribution: CC0. Keep this record and the source license with the repo so the exact source and processing path remain auditable.
