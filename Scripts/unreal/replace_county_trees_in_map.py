"""Replace generated county tree actors/clusters while preserving their placements."""

from __future__ import annotations

import json
import re
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
MESH_FOLDER = "/Game/County/Environment/Meshes/OptimizedFoliage"
MATERIAL_FOLDER = "/Game/County/Environment/Materials/CountyTrees"
MAP_PATH = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
RESULT_PATH = PROJECT_ROOT / "Saved/CountyWorld/county_tree_map_replacement_result.json"
HISM_LABEL_PATTERN = re.compile(r"(?:FT_CountyTree|CountyCivicTree)_(\d{2})")
INDIVIDUAL_TREE_PATTERN = re.compile(r"^(GenTree|GenDenseTree|GenLushTree)_(\d+)$")
INDIVIDUAL_VARIANT_OFFSETS = {"GenTree": 0, "GenDenseTree": 3, "GenLushTree": 7}


def _pins_generated_tree_actors() -> dict[str, str]:
    descriptors = unreal.WorldPartitionBlueprintLibrary.get_actor_descs() or []
    tree_descriptors = [
        descriptor
        for descriptor in descriptors
        if INDIVIDUAL_TREE_PATTERN.fullmatch(str(descriptor.label))
        or (
            str(descriptor.label).startswith("CountyWorldHISM_")
            and HISM_LABEL_PATTERN.search(str(descriptor.label))
        )
    ]
    guids = [descriptor.guid for descriptor in tree_descriptors]
    for start in range(0, len(guids), 16):
        unreal.WorldPartitionBlueprintLibrary.pin_actors(guids[start : start + 16])
    return {str(descriptor.label): str(descriptor.guid) for descriptor in tree_descriptors}


def _validate_mesh(mesh, label: str) -> tuple[float, float, float]:
    bounds = mesh.get_bounding_box()
    low = bounds.get_editor_property("min")
    high = bounds.get_editor_property("max")
    size = (high.x - low.x, high.y - low.y, high.z - low.z)
    horizontal = max(size[0], size[1])
    center = ((high.x + low.x) * 0.5, (high.y + low.y) * 0.5)
    if not (300.0 <= size[2] <= 3000.0 and size[2] >= 0.75 * horizontal):
        raise RuntimeError(f"{label} is not upright or has unexpected bounds in cm: {size}")
    if abs(low.z) > 5.0 or max(abs(center[0]), abs(center[1])) > horizontal * 0.12:
        raise RuntimeError(f"{label} has a sideways or off-center pivot: min={low}, size={size}")
    return low.z, high.z, size[2]


def main() -> None:
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None:
        raise RuntimeError("The county map is not loaded in the Editor")
    if world.get_name() != "Lvl_CountyDrivingSandbox":
        raise RuntimeError(f"Expected {MAP_PATH}, got Editor world {world.get_name()}")

    actor_guids = _pins_generated_tree_actors()
    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    placements_by_variant = {index: 0 for index in range(1, 11)}
    updated_clusters = 0
    updated_individual_actors = 0
    actor_families = {"GenTree": 0, "GenDenseTree": 0, "GenLushTree": 0}
    max_abs_pitch = 0.0
    max_abs_roll = 0.0
    actor_prefixes = ("CountyWorldHISM_FT_CountyTree_", "CountyWorldHISM_CountyCivicTree_")

    for actor in actor_subsystem.get_all_level_actors():
        label = actor.get_actor_label()
        individual_match = INDIVIDUAL_TREE_PATTERN.fullmatch(label)
        hism_match = HISM_LABEL_PATTERN.search(label) if label.startswith(actor_prefixes) else None
        if individual_match is None and hism_match is None:
            continue

        if individual_match is not None:
            family, ordinal_text = individual_match.groups()
            ordinal = int(ordinal_text)
            index = ((ordinal + INDIVIDUAL_VARIANT_OFFSETS[family]) % 10) + 1
            mesh_path = f"{MESH_FOLDER}/SM_CountyTree_{index:02d}"
            material_path = f"{MATERIAL_FOLDER}/M_CountyTree_{index:02d}"
            mesh = unreal.load_asset(mesh_path)
            material = unreal.load_asset(material_path)
            if mesh is None or material is None:
                raise RuntimeError(f"Missing replacement tree mesh or material for {label}")
            low_z, _, _ = _validate_mesh(mesh, label)
            component = actor.get_component_by_class(unreal.StaticMeshComponent)
            if component is None:
                raise RuntimeError(f"No StaticMeshComponent was found on {label}")
            old_mesh = component.get_editor_property("static_mesh")
            component.set_editor_property("static_mesh", mesh)
            for slot in range(component.get_num_materials()):
                component.set_material(slot, material)
            rotation = actor.get_actor_rotation()
            pitch = float(rotation.pitch)
            roll = float(rotation.roll)
            max_abs_pitch = max(max_abs_pitch, abs(pitch))
            max_abs_roll = max(max_abs_roll, abs(roll))
            yaw_only = unreal.Rotator()
            yaw_only.yaw = float(rotation.yaw)
            actor.set_actor_rotation(yaw_only, False)
            actor_families[family] += 1
            updated_individual_actors += 1
            placements_by_variant[index] += 1
            continue

        index = int(hism_match.group(1))
        if not 1 <= index <= 10:
            raise RuntimeError(f"Generated tree actor has an unsupported variant index: {label}")
        mesh_path = f"{MESH_FOLDER}/SM_CountyTree_{index:02d}"
        material_path = f"{MATERIAL_FOLDER}/M_CountyTree_{index:02d}"
        mesh = unreal.load_asset(mesh_path)
        material = unreal.load_asset(material_path)
        if mesh is None or material is None:
            raise RuntimeError(f"Missing replacement tree mesh or material for {label}")
        low_z, _, _ = _validate_mesh(mesh, label)
        components = actor.get_components_by_class(unreal.HierarchicalInstancedStaticMeshComponent)
        if len(components) != 1:
            raise RuntimeError(f"Expected one HISM component on {label}, found {len(components)}")
        component = components[0]
        before_count = component.get_instance_count()
        component.set_editor_property("static_mesh", mesh)
        for slot in range(component.get_num_materials()):
            component.set_material(slot, material)
        for instance_index in range(before_count):
            transform = component.get_instance_transform(instance_index, False)
            rotation = transform.rotation.rotator()
            pitch = float(rotation.pitch)
            roll = float(rotation.roll)
            max_abs_pitch = max(max_abs_pitch, abs(pitch))
            max_abs_roll = max(max_abs_roll, abs(roll))
            yaw_only = unreal.Rotator()
            yaw_only.yaw = float(rotation.yaw)
            transform.rotation = yaw_only.quaternion()
            transform.translation.z -= low_z * transform.scale3d.z
            changed = component.update_instance_transform(
                instance_index, transform, False, instance_index == before_count - 1, True
            )
            if changed is False:
                raise RuntimeError(f"Could not update tree placement {instance_index} on {label}")
        after_count = component.get_instance_count()
        if after_count != before_count:
            raise RuntimeError(f"Tree instance count changed on {label}: {before_count} -> {after_count}")
        updated_clusters += 1
        placements_by_variant[index] += after_count

    total_placements = sum(placements_by_variant.values())
    if not total_placements:
        raise RuntimeError("No generated County tree placements were found in the loaded map")
    missing = [index for index, count in placements_by_variant.items() if count <= 0]
    if missing:
        raise RuntimeError(f"The saved map does not use all ten green tree variants: {missing}")
    if updated_individual_actors != sum(actor_families.values()):
        raise RuntimeError("The tree actor-family replacement counts do not reconcile")

    save_ok = unreal.EditorLoadingAndSavingUtils.save_current_level()
    if save_ok is False:
        raise RuntimeError("Unreal did not save the County Driving Sandbox after tree replacement")
    report = {
        "map": MAP_PATH,
        "pinned_tree_actor_descriptors": len(actor_guids),
        "updated_individual_actors": updated_individual_actors,
        "updated_hism_clusters": updated_clusters,
        "individual_actor_families": actor_families,
        "placements_by_variant": placements_by_variant,
        "total_placements": total_placements,
        "max_source_pitch_degrees": max_abs_pitch,
        "max_source_roll_degrees": max_abs_roll,
    }
    RESULT_PATH.parent.mkdir(parents=True, exist_ok=True)
    RESULT_PATH.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    unreal.log(
        f"Replaced {total_placements} County trees across {updated_individual_actors} individual actors "
        f"and {updated_clusters} HISM clusters with ten upright green CC0 variants."
    )


main()
