"""Swap legacy crossed-card tree actors to the licensed 3D County Fab meshes."""

from __future__ import annotations

import json
import os
import re
import sys
from collections import Counter
from pathlib import Path

import unreal


PROJECT_ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(PROJECT_ROOT / "Scripts"))

from county_world_setdressing import COUNTY_TREE_MESH_PATHS  # noqa: E402


MAP_PATH = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
REPORT_PATH = PROJECT_ROOT / "Saved/CountyWorld/tree_card_migration.json"
TREE_LABEL = re.compile(r"(?:GenTree|GenDenseTree|GenLushTree)_\d+")
CARD_MESH = re.compile(
    r"/Game/County/Environment/Meshes/OptimizedFoliage/SM_CountyTree_(\d{2})"
)


def _mesh_height(mesh):
    bounds = mesh.get_bounding_box()
    return float(bounds.min.z), float(bounds.max.z - bounds.min.z)


def _build_plan(actor_subsystem):
    descriptors = unreal.WorldPartitionBlueprintLibrary.get_actor_descs() or []
    guids = [item.guid for item in descriptors if TREE_LABEL.fullmatch(str(item.label))]
    for start in range(0, len(guids), 16):
        unreal.WorldPartitionBlueprintLibrary.pin_actors(guids[start:start + 16])

    meshes = [unreal.load_asset(path) for path in COUNTY_TREE_MESH_PATHS]
    for path, mesh in zip(COUNTY_TREE_MESH_PATHS, meshes, strict=True):
        if mesh is None or _mesh_height(mesh)[1] <= 0:
            raise RuntimeError(f"Missing or invalid 3D tree mesh {path}")

    placements = []
    for actor in actor_subsystem.get_all_level_actors():
        label = actor.get_actor_label()
        if TREE_LABEL.fullmatch(label) is None:
            continue
        component = actor.get_component_by_class(unreal.StaticMeshComponent)
        if component is None:
            continue
        mesh = component.get_editor_property("static_mesh")
        if mesh is None:
            continue
        match = CARD_MESH.fullmatch(mesh.get_path_name().partition(".")[0])
        if match is None:
            continue
        if component != actor.get_editor_property("root_component"):
            raise RuntimeError(f"Expected a root tree mesh on {label}")
        index = int(match.group(1)) - 1
        if not 0 <= index < len(meshes):
            raise RuntimeError(f"Unknown legacy tree index on {label}: {index + 1}")
        replacement = meshes[index]
        old_base, old_height = _mesh_height(mesh)
        new_base, new_height = _mesh_height(replacement)
        if old_height <= 0:
            raise RuntimeError(f"Invalid legacy mesh height on {label}")
        location = actor.get_actor_location()
        scale = actor.get_actor_scale3d()
        rotation = actor.get_actor_rotation()
        new_scale = scale * (old_height / new_height)
        root_z = float(location.z) + old_base * scale.z
        new_location = unreal.Vector(location.x, location.y, root_z - new_base * new_scale.z)
        placements.append((actor, component, replacement, location, new_location, new_scale, rotation))
    return placements


def main():
    if not unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH):
        raise RuntimeError(f"Could not open {MAP_PATH}")

    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    placements = _build_plan(actor_subsystem)
    expected = os.environ.get("COUNTY_EXPECTED_CARD_TREES")
    if expected is not None and len(placements) != int(expected):
        raise RuntimeError(f"Expected {expected} card tree actors, loaded {len(placements)}")

    by_mesh = Counter(mesh.get_name() for _, _, mesh, *_ in placements)
    apply = os.environ.get("COUNTY_APPLY_TREE_MIGRATION") == "1"
    if apply and placements:
        for actor, component, mesh, _, location, scale, _ in placements:
            actor.modify()
            component.modify()
            if not component.set_static_mesh(mesh):
                raise RuntimeError(f"Could not replace the tree mesh on {actor.get_actor_label()}")
            component.set_editor_property("override_materials", [])
            actor.set_actor_scale3d(scale)
            actor.set_actor_location(location, False, False)

        for actor, component, mesh, before, expected_location, _, rotation in placements:
            after = actor.get_actor_location()
            if (component.get_editor_property("static_mesh") != mesh
                    or abs(after.x - before.x) > 0.01
                    or abs(after.y - before.y) > 0.01
                    or abs(after.z - expected_location.z) > 0.01
                    or actor.get_actor_rotation() != rotation):
                raise RuntimeError(f"Tree migration assertion failed for {actor.get_actor_label()}")
        if _build_plan(actor_subsystem):
            raise RuntimeError("A legacy tree mesh remains on a generated tree actor")
        if not unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True):
            raise RuntimeError("Could not save the migrated World Partition tree actors")

    report = {
        "map": MAP_PATH,
        "applied": apply,
        "tree_actor_count": len(placements),
        "by_mesh": dict(sorted(by_mesh.items())),
        "placement_policy": "preserve XY, rotation, canopy height, and trunk base elevation",
        "maximum_pivot_z_shift_cm": max(
            (abs(after.z - before.z) for _, _, _, before, after, _, _ in placements), default=0.0
        ),
    }
    REPORT_PATH.parent.mkdir(parents=True, exist_ok=True)
    REPORT_PATH.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    unreal.log(f"County tree card migration: {json.dumps(report)}")


main()
