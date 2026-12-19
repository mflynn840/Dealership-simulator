"""Add the denser mixed forest and town understory to the saved County map."""

from __future__ import annotations

import json
import math
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SCRIPTS_ROOT = PROJECT_ROOT / "Scripts"
sys.path.insert(0, str(SCRIPTS_ROOT))
sys.path.insert(0, str(Path(__file__).resolve().parent))

from county_forest_expansion import ForestPlacement, generate_forest_expansion_plan  # noqa: E402
from county_world_instancing import spawn_hism_clusters  # noqa: E402
from county_world_setdressing import tree_orientation_and_base  # noqa: E402
from county_world_terrain import height_at_world_cm, read_core_heightmap  # noqa: E402


MAP_PATH = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
MESH_ROOT = "/Game/County/Environment/Meshes"
TREE_ROOT = "/Game/County/Environment/Trees/Meshes/"
FOLIAGE_ROOT = f"{MESH_ROOT}/Foliage"
LAYOUT_PATH = PROJECT_ROOT / "Config/CountyWorld/county_layout_v1.json"
CORE_PATH = PROJECT_ROOT / "Saved/CountyWorld/core_heightmap_cm.bin"
RESULT_PATH = PROJECT_ROOT / "Saved/CountyWorld/county_forest_expansion_result.json"
TREE_PATTERN = re.compile(r"CountyWorldHISM_(?:FT_CountyTree_\d{2}|CountyForestExpansionTree_\d{2})")
GRASS_PATTERN = re.compile(r"CountyWorldHISM_FT_CountyGrass_")
OWNED_LABEL_PREFIX = "CountyWorldHISM_CountyForestExpansion"
OWNED_TAG = "CountyForestExpansionV1"
TREE_TARGET_HEIGHTS_CM = (
    660.0, 660.0, 660.0, 660.0, 660.0, 660.0,
    640.0, 640.0, 640.0, 640.0, 640.0,
    700.0, 700.0, 700.0, 700.0, 700.0,
    690.0, 640.0, 590.0,
    720.0, 660.0, 610.0,
    700.0, 640.0, 590.0,
    740.0, 680.0, 620.0,
)
TREE_PATHS = tuple(
    [f"{TREE_ROOT}SM_CountyFabTree_Acacia{index:02d}" for index in range(1, 7)]
    + [f"{TREE_ROOT}SM_CountyFabTree_JuniperTree{index:02d}" for index in range(1, 6)]
    + [f"{TREE_ROOT}SM_CountyFabTree_PineTree{index:02d}" for index in range(1, 6)]
    + [
        f"{TREE_ROOT}SM_CountyGermanForest_Tree{tree_index}_{size_name}"
        for tree_index in range(1, 5)
        for size_name in ("Big", "Mid", "Small")
    ]
)
FOLIAGE_PATHS = {
    "grass": tuple(f"{FOLIAGE_ROOT}/SM_CountyForest_Grass{index:02d}" for index in range(1, 4)),
    "bush": tuple(f"{FOLIAGE_ROOT}/SM_CountyForest_Bush{index:02d}" for index in range(1, 4)),
    "rock": tuple(f"{FOLIAGE_ROOT}/SM_CountyForest_Rock{index:02d}" for index in range(1, 4)),
}
NOMINAL_HEIGHTS_CM = {
    "grass": (36.0, 42.0, 34.0),
    "bush": (115.0, 95.0, 135.0),
    "rock": (72.0, 110.0, 82.0),
}
HISM_CELL_SIZE_CM = 50_000.0


def _mesh_bounds(mesh, label: str) -> tuple[tuple[float, float, float], tuple[float, float, float]]:
    bounds = mesh.get_bounding_box()
    low = bounds.get_editor_property("min")
    high = bounds.get_editor_property("max")
    lower = (float(low.x), float(low.y), float(low.z))
    upper = (float(high.x), float(high.y), float(high.z))
    size = tuple(upper[index] - lower[index] for index in range(3))
    if any(value <= 0.0 or value > 2500.0 for value in size):
        raise RuntimeError(f"{label} has unexpected mesh bounds: {size}")
    return lower, upper


def _load_mesh_catalog() -> tuple[list[object], dict[str, list[object]], dict[str, list[tuple]]]:
    tree_meshes = []
    tree_bounds = []
    for index, path in enumerate(TREE_PATHS):
        mesh = unreal.load_asset(path)
        if mesh is None:
            raise RuntimeError(f"Missing County-owned tree derivative {path}")
        lower, upper = _mesh_bounds(mesh, path)
        size = tuple(upper[i] - lower[i] for i in range(3))
        horizontal = max(size[0], size[1])
        center = ((upper[0] + lower[0]) * 0.5, (upper[1] + lower[1]) * 0.5)
        if not (50.0 <= size[2] <= 2500.0 and size[2] >= 0.45 * horizontal):
            raise RuntimeError(f"{path} is not an upright tree mesh: {size}")
        if abs(lower[2]) > max(5.0, size[2] * 0.05) or max(abs(center[0]), abs(center[1])) > horizontal * 0.25:
            raise RuntimeError(f"{path} has a sideways/off-center pivot: min={lower}, size={size}")
        tree_meshes.append(mesh)
        tree_bounds.append((lower, upper))

    foliage_meshes: dict[str, list[object]] = {}
    foliage_bounds: dict[str, list[tuple]] = {}
    for kind, paths in FOLIAGE_PATHS.items():
        meshes = []
        bounds = []
        for path in paths:
            mesh = unreal.load_asset(path)
            if mesh is None:
                raise RuntimeError(f"Missing County-owned {kind} derivative {path}")
            lower, upper = _mesh_bounds(mesh, path)
            meshes.append(mesh)
            bounds.append((lower, upper))
        foliage_meshes[kind] = meshes
        foliage_bounds[kind] = bounds
    return tree_meshes, foliage_meshes, {"tree": tree_bounds, **foliage_bounds}


def _all_generated_foliage_actor_descriptors() -> list[object]:
    descriptors = unreal.WorldPartitionBlueprintLibrary.get_actor_descs() or []
    matching = []
    for descriptor in descriptors:
        label = str(descriptor.label)
        if label.startswith(OWNED_LABEL_PREFIX) or TREE_PATTERN.search(label) or GRASS_PATTERN.search(label):
            matching.append(descriptor)
    guids = [descriptor.guid for descriptor in matching]
    for start in range(0, len(guids), 16):
        unreal.WorldPartitionBlueprintLibrary.pin_actors(guids[start : start + 16])
    return matching


def remove_legacy_foliage_in_exclusion_zones(
    actor_subsystem: unreal.EditorActorSubsystem,
    layout: dict[str, object],
    anchor_cm: tuple[float, float, float],
) -> list[dict[str, str]]:
    """Remove old individual foliage actors whose centers occupy authored clearings."""
    clearings = []
    for poi in layout["points_of_interest"]:
        half_extents = poi.get("vegetation_exclusion_half_extents_m")
        if not half_extents:
            continue
        local_x, local_y = (float(value) for value in poi["local_position_m"])
        half_x, half_y = (float(value) * 100.0 for value in half_extents)
        clearings.append((
            anchor_cm[0] + local_x * 100.0,
            anchor_cm[1] + local_y * 100.0,
            half_x,
            half_y,
        ))

    descriptors = unreal.WorldPartitionBlueprintLibrary.get_actor_descs() or []
    matches = []
    for descriptor in descriptors:
        label = str(descriptor.label)
        if not label.startswith("GenFoliage_"):
            continue
        bounds = descriptor.bounds
        center_x = (float(bounds.min.x) + float(bounds.max.x)) * 0.5
        center_y = (float(bounds.min.y) + float(bounds.max.y)) * 0.5
        if any(
            abs(center_x - clear_x) <= half_x and abs(center_y - clear_y) <= half_y
            for clear_x, clear_y, half_x, half_y in clearings
        ):
            matches.append(descriptor)

    for start in range(0, len(matches), 16):
        unreal.WorldPartitionBlueprintLibrary.pin_actors(
            [descriptor.guid for descriptor in matches[start : start + 16]]
        )
    actors = actor_subsystem.get_actors_for_actor_descs(matches)
    removed = []
    for descriptor, actor in zip(matches, actors):
        if not actor:
            raise RuntimeError(f"Could not load clearance foliage actor {descriptor.label}")
        label = str(actor.get_actor_label())
        package = str(descriptor.actor_package)
        if not actor_subsystem.destroy_actor(actor):
            raise RuntimeError(f"Could not remove legacy foliage actor {label}")
        removed.append({"label": label, "actor_package": package})
    return removed


def _remove_previous_foliage(actor_subsystem: unreal.EditorActorSubsystem) -> list[str]:
    descriptors = _all_generated_foliage_actor_descriptors()
    matches = []
    for actor in actor_subsystem.get_all_level_actors():
        label = actor.get_actor_label()
        tags = {str(value) for value in actor.get_editor_property("tags")}
        if (
            label.startswith(OWNED_LABEL_PREFIX)
            or OWNED_TAG in tags
            or TREE_PATTERN.search(label)
            or GRASS_PATTERN.search(label)
        ):
            matches.append(actor)
    removed_labels = [actor.get_actor_label() for actor in matches]
    for actor in matches:
        actor_subsystem.destroy_actor(actor)
    return removed_labels


def _make_transforms(
    kind: str,
    placements: list[ForestPlacement],
    meshes: list[object],
    bounds: list[tuple],
    core: object,
    anchor_cm: tuple[float, float, float],
) -> dict[int, list[unreal.Transform]]:
    grouped: dict[int, list[unreal.Transform]] = defaultdict(list)
    for placement in placements:
        index = placement.mesh_index
        mesh = meshes[index]
        lower, upper = bounds[index]
        size_z = upper[2] - lower[2]
        world_x = anchor_cm[0] + placement.x_m * 100.0
        world_y = anchor_cm[1] + placement.y_m * 100.0
        ground_z = height_at_world_cm(core, world_x, world_y)
        if kind == "tree":
            scale = TREE_TARGET_HEIGHTS_CM[index] * placement.scale / size_z
            pitch, roll, base_z = tree_orientation_and_base(lower, upper)
            rotation = unreal.Rotator()
            rotation.yaw = placement.yaw_degrees
            rotation.pitch = pitch
            rotation.roll = roll
            position = unreal.Vector(world_x, world_y, ground_z - base_z * scale)
        else:
            scale = NOMINAL_HEIGHTS_CM[kind][index] * placement.scale / size_z
            yaw_radians = math.radians(placement.yaw_degrees)
            center_x = (upper[0] + lower[0]) * 0.5
            center_y = (upper[1] + lower[1]) * 0.5
            offset_x = center_x * math.cos(yaw_radians) - center_y * math.sin(yaw_radians)
            offset_y = center_x * math.sin(yaw_radians) + center_y * math.cos(yaw_radians)
            rotation = unreal.Rotator()
            rotation.yaw = placement.yaw_degrees
            position = unreal.Vector(
                world_x - offset_x * scale,
                world_y - offset_y * scale,
                ground_z - lower[2] * scale,
            )
        transform = unreal.Transform()
        transform.translation = position
        transform.rotation = rotation.quaternion()
        transform.scale3d = unreal.Vector(scale, scale, scale)
        grouped[index].append(transform)
    return grouped


def main() -> None:
    unreal.EditorPythonScripting.set_keep_python_script_alive(True)
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None or world.get_name() != "Lvl_CountyDrivingSandbox":
        unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH)
        world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None or world.get_name() != "Lvl_CountyDrivingSandbox":
        raise RuntimeError(f"Expected the County Driving Sandbox, got {world.get_name() if world else None}")
    if not LAYOUT_PATH.is_file() or not CORE_PATH.is_file():
        raise RuntimeError(f"Missing County map layout or terrain heightmap: {LAYOUT_PATH}, {CORE_PATH}")

    layout = json.loads(LAYOUT_PATH.read_text(encoding="utf-8"))
    origin = layout["coordinate_frame"]["unreal_world_origin_cm"]
    anchor_cm = (float(origin["x"]), float(origin["y"]), float(origin["z"]))
    core = read_core_heightmap(CORE_PATH)
    plan = generate_forest_expansion_plan(layout)
    tree_meshes, foliage_meshes, all_bounds = _load_mesh_catalog()
    prepared_transforms = {
        "tree": _make_transforms("tree", plan["tree"], tree_meshes, all_bounds["tree"], core, anchor_cm),
        "grass": _make_transforms("grass", plan["grass"], foliage_meshes["grass"], all_bounds["grass"], core, anchor_cm),
        "bush": _make_transforms("bush", plan["bush"], foliage_meshes["bush"], all_bounds["bush"], core, anchor_cm),
        "rock": _make_transforms("rock", plan["rock"], foliage_meshes["rock"], all_bounds["rock"], core, anchor_cm),
    }

    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    removed_clearance_foliage = remove_legacy_foliage_in_exclusion_zones(
        actor_subsystem, layout, anchor_cm
    )
    removed_old_actor_labels = _remove_previous_foliage(actor_subsystem)
    cull_distances = {
        "tree": (18_000, 52_000),
        "grass": (4_000, 12_000),
        "bush": (7_500, 22_000),
        "rock": (12_000, 34_000),
    }
    cluster_counts = {}
    for kind in ("tree", "grass", "bush", "rock"):
        meshes = tree_meshes if kind == "tree" else foliage_meshes[kind]
        for mesh_index, transforms in sorted(prepared_transforms[kind].items()):
            variant_name = f"CountyForestExpansion{kind.title()}_{mesh_index + 1:02d}"
            min_cull, max_cull = cull_distances[kind]
            count = spawn_hism_clusters(
                actor_subsystem,
                meshes[mesh_index],
                transforms,
                variant_name,
                min_cull,
                max_cull,
                anchor_cm=anchor_cm,
                core=core,
                height_at_world_cm=height_at_world_cm,
                cell_size_cm=HISM_CELL_SIZE_CM,
                extra_tags=(OWNED_TAG,),
                casts_shadow=kind == "tree",
            )
            cluster_counts[variant_name] = {
                "instances": count,
                "cells": len({
                    (
                        math.floor((transform.translation.x - anchor_cm[0]) / HISM_CELL_SIZE_CM),
                        math.floor((transform.translation.y - anchor_cm[1]) / HISM_CELL_SIZE_CM),
                    )
                    for transform in transforms
                }),
                "mesh": meshes[mesh_index].get_path_name(),
            }

    save_ok = unreal.EditorLoadingAndSavingUtils.save_current_level()
    if save_ok is False:
        raise RuntimeError("Unreal did not save the County Driving Sandbox after forest expansion")
    report = {
        "map": MAP_PATH,
        "placement_seed": int(layout.get("world", {}).get("generation_seed", 0)),
        "source_mesh_variants": {"tree": len(tree_meshes), "grass": 3, "bush": 3, "rock": 3},
        "new_instances_by_kind": {kind: len(values) for kind, values in plan.items()},
        "new_instances_by_district": {
            district_id: dict(Counter(item.kind for items in plan.values() for item in items
                                      if item.district_id == district_id))
            for district_id in sorted({item.district_id for items in plan.values() for item in items})
        },
        "clusters": cluster_counts,
        "cluster_actor_count": sum(int(row["cells"]) for row in cluster_counts.values()),
        "removed_old_generated_tree_or_grass_actors": removed_old_actor_labels,
        "removed_legacy_foliage_in_vegetation_clearings": removed_clearance_foliage,
        "tree_rotation_policy": "yaw and source upright correction only; all foliage has collision disabled",
        "nominal_tree_heights_cm": TREE_TARGET_HEIGHTS_CM,
        "nominal_grass_bush_rock_heights_cm": NOMINAL_HEIGHTS_CM,
        "saved_level": True,
        "screenshot_review": "pending",
    }
    RESULT_PATH.parent.mkdir(parents=True, exist_ok=True)
    RESULT_PATH.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    unreal.log(
        "County forest expansion saved: "
        + ", ".join(f"{kind}={len(plan[kind])}" for kind in ("tree", "grass", "bush", "rock"))
    )


if __name__ == "__main__":
    main()
