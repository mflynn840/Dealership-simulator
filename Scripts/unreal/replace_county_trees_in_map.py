"""Replace generated county tree actors with full-sized, leafy Fab derivatives."""

from __future__ import annotations

import json
import re
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
MAP_PATH = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
MESH_FOLDER = "/Game/County/Environment/Trees/Meshes"
RESULT_PATH = PROJECT_ROOT / "Saved/CountyWorld/county_tree_map_replacement_result.json"
HISM_LABEL_PATTERN = re.compile(r"(?:FT_CountyTree|CountyCivicTree)_(\d{2})")
INDIVIDUAL_TREE_PATTERN = re.compile(r"^(GenTree|GenDenseTree|GenLushTree)_(\d+)$")
INDIVIDUAL_VARIANT_OFFSETS = {"GenTree": 0, "GenDenseTree": 3, "GenLushTree": 7}

# Imported Fab originals remain untouched under their source folders. These
# project-owned duplicates receive generated LODs and are used by the map.
TREE_VARIANTS = (
    {"name": "Acacia01", "source_folder": "Acacia", "target_height_cm": 660.0},
    {"name": "Acacia02", "source_folder": "Acacia", "target_height_cm": 660.0},
    {"name": "Acacia03", "source_folder": "Acacia", "target_height_cm": 660.0},
    {"name": "Acacia04", "source_folder": "Acacia", "target_height_cm": 660.0},
    {"name": "Acacia05", "source_folder": "Acacia", "target_height_cm": 660.0},
    {"name": "Acacia06", "source_folder": "Acacia", "target_height_cm": 660.0},
    {"name": "JuniperTree01", "source_folder": "Juniper", "target_height_cm": 640.0},
    {"name": "JuniperTree02", "source_folder": "Juniper", "target_height_cm": 640.0},
    {"name": "JuniperTree03", "source_folder": "Juniper", "target_height_cm": 640.0},
    {"name": "JuniperTree04", "source_folder": "Juniper", "target_height_cm": 640.0},
    {"name": "JuniperTree05", "source_folder": "Juniper", "target_height_cm": 640.0},
    {"name": "PineTree01", "source_folder": "Pine", "target_height_cm": 700.0},
    {"name": "PineTree02", "source_folder": "Pine", "target_height_cm": 700.0},
    {"name": "PineTree03", "source_folder": "Pine", "target_height_cm": 700.0},
    {"name": "PineTree04", "source_folder": "Pine", "target_height_cm": 700.0},
    {"name": "PineTree05", "source_folder": "Pine", "target_height_cm": 700.0},
    {"name": "GermanTree1_Big", "asset_name": "SM_CountyGermanForest_Tree1_Big", "target_height_cm": 690.0},
    {"name": "GermanTree1_Mid", "asset_name": "SM_CountyGermanForest_Tree1_Mid", "target_height_cm": 640.0},
    {"name": "GermanTree1_Small", "asset_name": "SM_CountyGermanForest_Tree1_Small", "target_height_cm": 590.0},
    {"name": "GermanTree2_Big", "asset_name": "SM_CountyGermanForest_Tree2_Big", "target_height_cm": 720.0},
    {"name": "GermanTree2_Mid", "asset_name": "SM_CountyGermanForest_Tree2_Mid", "target_height_cm": 660.0},
    {"name": "GermanTree2_Small", "asset_name": "SM_CountyGermanForest_Tree2_Small", "target_height_cm": 610.0},
    {"name": "GermanTree3_Big", "asset_name": "SM_CountyGermanForest_Tree3_Big", "target_height_cm": 700.0},
    {"name": "GermanTree3_Mid", "asset_name": "SM_CountyGermanForest_Tree3_Mid", "target_height_cm": 640.0},
    {"name": "GermanTree3_Small", "asset_name": "SM_CountyGermanForest_Tree3_Small", "target_height_cm": 590.0},
    {"name": "GermanTree4_Big", "asset_name": "SM_CountyGermanForest_Tree4_Big", "target_height_cm": 740.0},
    {"name": "GermanTree4_Mid", "asset_name": "SM_CountyGermanForest_Tree4_Mid", "target_height_cm": 680.0},
    {"name": "GermanTree4_Small", "asset_name": "SM_CountyGermanForest_Tree4_Small", "target_height_cm": 620.0},
)
FAMILY_SCALE_VARIATION = {"GenTree": 0.96, "GenDenseTree": 1.04, "GenLushTree": 1.12}
VARIANT_STEP = 11  # coprime with 28: every family cycles through every tree mesh.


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


def _asset_path(index: int) -> str:
    variant = TREE_VARIANTS[index]
    if "asset_name" in variant:
        return f"{MESH_FOLDER}/{variant['asset_name']}"
    return f"{MESH_FOLDER}/SM_CountyFabTree_{variant['name']}"


def _validate_mesh(mesh, label: str) -> tuple[float, float, float]:
    bounds = mesh.get_bounding_box()
    low = bounds.get_editor_property("min")
    high = bounds.get_editor_property("max")
    size = (high.x - low.x, high.y - low.y, high.z - low.z)
    horizontal = max(size[0], size[1])
    center = ((high.x + low.x) * 0.5, (high.y + low.y) * 0.5)
    if not (50.0 <= size[2] <= 2500.0 and size[2] >= 0.45 * horizontal):
        raise RuntimeError(f"{label} has unexpected source bounds in cm: {size}")
    if abs(low.z) > max(5.0, size[2] * 0.05) or max(abs(center[0]), abs(center[1])) > horizontal * 0.25:
        raise RuntimeError(f"{label} has a sideways or off-center pivot: min={low}, size={size}")
    return low.z, high.z, size[2]


def _choose_variant(ordinal: int, family: str) -> int:
    return (ordinal * VARIANT_STEP + INDIVIDUAL_VARIANT_OFFSETS[family]) % len(TREE_VARIANTS)


def _instance_scale(index: int, family: str, ordinal: int, mesh_height: float) -> float:
    variant = TREE_VARIANTS[index]
    jitter_steps = ((ordinal * 37 + index * 11) % 5) - 2
    size_jitter = 1.0 + jitter_steps * 0.045
    return variant["target_height_cm"] * FAMILY_SCALE_VARIATION[family] * size_jitter / mesh_height


def main() -> None:
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None:
        raise RuntimeError("The county map is not loaded in the Editor")
    if world.get_name() != "Lvl_CountyDrivingSandbox":
        raise RuntimeError(f"Expected {MAP_PATH}, got Editor world {world.get_name()}")

    actor_guids = _pins_generated_tree_actors()
    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    placements_by_variant = {
        index + 1: 0 for index in range(len(TREE_VARIANTS))
    }
    updated_clusters = 0
    updated_individual_actors = 0
    actor_families = {"GenTree": 0, "GenDenseTree": 0, "GenLushTree": 0}
    variants_used = {index + 1: TREE_VARIANTS[index]["name"] for index in range(len(TREE_VARIANTS))}
    max_abs_pitch = 0.0
    max_abs_roll = 0.0

    for actor in actor_subsystem.get_all_level_actors():
        label = actor.get_actor_label()
        individual_match = INDIVIDUAL_TREE_PATTERN.fullmatch(label)
        hism_match = HISM_LABEL_PATTERN.search(label) if label.startswith("CountyWorldHISM_") else None
        if individual_match is None and hism_match is None:
            continue

        if individual_match is not None:
            family, ordinal_text = individual_match.groups()
            ordinal = int(ordinal_text)
            index = _choose_variant(ordinal, family)
            mesh_path = _asset_path(index)
            mesh = unreal.load_asset(mesh_path)
            if mesh is None:
                raise RuntimeError(f"Missing County tree derivative for {label}: {mesh_path}")
            low_z, _, mesh_height = _validate_mesh(mesh, label)
            component = actor.get_component_by_class(unreal.StaticMeshComponent)
            if component is None:
                raise RuntimeError(f"No StaticMeshComponent was found on {label}")
            component.set_editor_property("static_mesh", mesh)
            for slot in range(component.get_num_materials()):
                component.set_material(slot, None)

            rotation = actor.get_actor_rotation()
            pitch = float(rotation.pitch)
            roll = float(rotation.roll)
            max_abs_pitch = max(max_abs_pitch, abs(pitch))
            max_abs_roll = max(max_abs_roll, abs(roll))
            yaw_only = unreal.Rotator()
            yaw_only.yaw = float(rotation.yaw)
            actor.set_actor_rotation(yaw_only, False)
            actor.set_actor_scale3d(
                unreal.Vector(_instance_scale(index, family, ordinal, mesh_height),
                              _instance_scale(index, family, ordinal, mesh_height),
                              _instance_scale(index, family, ordinal, mesh_height))
            )
            location = actor.get_actor_location()
            location.z -= low_z * _instance_scale(index, family, ordinal, mesh_height)
            actor.set_actor_location(location, False, False)
            actor_families[family] += 1
            updated_individual_actors += 1
            placements_by_variant[index + 1] += 1
            continue

        # Keep compatibility with older authored HISM clusters if one is present.
        old_index = int(hism_match.group(1))
        if not 1 <= old_index <= len(TREE_VARIANTS):
            raise RuntimeError(f"Generated tree actor has an unsupported variant index: {label}")
        index = old_index - 1
        mesh = unreal.load_asset(_asset_path(index))
        if mesh is None:
            raise RuntimeError(f"Missing County tree derivative for {label}")
        low_z, _, mesh_height = _validate_mesh(mesh, label)
        components = actor.get_components_by_class(unreal.HierarchicalInstancedStaticMeshComponent)
        if len(components) != 1:
            raise RuntimeError(f"Expected one HISM component on {label}, found {len(components)}")
        component = components[0]
        before_count = component.get_instance_count()
        component.set_editor_property("static_mesh", mesh)
        for slot in range(component.get_num_materials()):
            component.set_material(slot, None)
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
            transform.scale3d = unreal.Vector(5.0, 5.0, 5.0)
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
        placements_by_variant[index + 1] += after_count

    total_placements = sum(placements_by_variant.values())
    if not total_placements:
        raise RuntimeError("No generated County tree placements were found in the loaded map")
    missing = [index for index, count in placements_by_variant.items() if count <= 0]
    if missing:
        raise RuntimeError(f"The saved map does not use all {len(TREE_VARIANTS)} green Fab tree variants: {missing}")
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
        "variant_names": variants_used,
        "total_placements": total_placements,
        "max_source_pitch_degrees": max_abs_pitch,
        "max_source_roll_degrees": max_abs_roll,
        "rotation_policy": "preserve yaw; clear pitch and roll",
        "nominal_tree_height_cm": {item["name"]: item["target_height_cm"] for item in TREE_VARIANTS},
    }
    RESULT_PATH.parent.mkdir(parents=True, exist_ok=True)
    RESULT_PATH.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    unreal.log(
        f"Replaced {total_placements} County trees with {len(TREE_VARIANTS)} full-sized green Fab tree variants; "
        f"preserved yaw and cleared pitch/roll."
    )


main()
