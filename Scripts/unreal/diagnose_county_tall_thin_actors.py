"""Inventory extreme, thin World Partition actors without changing the map.

Run from the configured Windows UE 5.9 Editor with
Lvl_CountyDrivingSandbox open. The script filters descriptor bounds first,
temporarily pins only likely candidates, records live actor/component evidence,
then unpins actors that were not already loaded. It does not delete, move,
resize, edit, or save actors.
"""

from __future__ import annotations

import json
from datetime import datetime, timezone
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(__file__).resolve().parents[2]
EXPECTED_LEVEL = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
REPORT_PATH = PROJECT_ROOT / "Saved/CountyWorld/tall_thin_actor_diagnostic.json"

# The four explicitly named Buildings04 tower placements are intentionally not
# targets. Geometry, rather than names, selects the objects for inspection.
MIN_HEIGHT_CM = 500.0
MIN_VERTICAL_TO_FOOTPRINT_RATIO = 4.0
MAX_CANDIDATES_PER_BATCH = 24


def _normalise_guid(value: object) -> str:
    return "".join(character for character in str(value) if character.isalnum()).upper()


def _vector(value: object) -> dict[str, float]:
    return {axis: float(getattr(value, axis)) for axis in ("x", "y", "z")}


def _descriptor_bounds(descriptor: object) -> tuple[object, object]:
    try:
        bounds = descriptor.bounds
    except AttributeError:
        bounds = descriptor.get_editor_property("bounds")
    return bounds.min, bounds.max


def _candidate(descriptor: object) -> dict[str, object] | None:
    minimum, maximum = _descriptor_bounds(descriptor)
    width_cm = float(maximum.x - minimum.x)
    depth_cm = float(maximum.y - minimum.y)
    height_cm = float(maximum.z - minimum.z)
    footprint_cm = max(width_cm, depth_cm)
    ratio = height_cm / max(1.0, footprint_cm)
    label = str(descriptor.label)
    is_named_lamp = label.startswith("GenLamp_")
    if not is_named_lamp and (
        height_cm < MIN_HEIGHT_CM or ratio < MIN_VERTICAL_TO_FOOTPRINT_RATIO
    ):
        return None
    actor_class = str(descriptor.get_editor_property("class"))
    actor_package = str(descriptor.actor_package)
    return {
        "label": label,
        "guid": _normalise_guid(descriptor.guid),
        "descriptor_name": str(descriptor.name),
        "actor_package": actor_package,
        "actor_class": actor_class,
        "descriptor_bounds_min_cm": _vector(minimum),
        "descriptor_bounds_max_cm": _vector(maximum),
        "height_cm": height_cm,
        "width_cm": width_cm,
        "depth_cm": depth_cm,
        "vertical_to_footprint_ratio": ratio,
        "world_partition_cell": str(getattr(descriptor, "runtime_grid", "")),
    }


def _live_evidence(actor: unreal.Actor) -> dict[str, object]:
    origin, extent = actor.get_actor_bounds(False, True)
    minimum = origin - extent
    maximum = origin + extent
    components = []
    for component in actor.get_components_by_class(unreal.StaticMeshComponent):
        mesh = component.get_editor_property("static_mesh")
        if mesh is None:
            continue
        component_location = component.get_world_location()
        component_scale = component.get_world_scale()
        components.append({
            "component_name": component.get_name(),
            "component_class": component.get_class().get_path_name(),
            "mesh_path": mesh.get_path_name(),
            "world_location_cm": _vector(component_location),
            "world_scale": _vector(component_scale),
        })
    location = actor.get_actor_location()
    rotation = actor.get_actor_rotation()
    scale = actor.get_actor_scale3d()
    return {
        "actor_path": actor.get_path_name(),
        "live_actor_class": actor.get_class().get_path_name(),
        "actor_label": actor.get_actor_label(),
        "location_cm": _vector(location),
        "rotation_degrees": {
            "pitch": float(rotation.pitch),
            "yaw": float(rotation.yaw),
            "roll": float(rotation.roll),
        },
        "actor_scale": _vector(scale),
        "live_bounds_min_cm": _vector(minimum),
        "live_bounds_max_cm": _vector(maximum),
        "live_height_cm": float(extent.z) * 2.0,
        "static_mesh_components": components,
    }


def main() -> None:
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None or EXPECTED_LEVEL not in world.get_path_name():
        raise RuntimeError(f"Open {EXPECTED_LEVEL} before running the tall-actor diagnostic")

    partition = unreal.WorldPartitionBlueprintLibrary
    descriptors = partition.get_actor_descs() or []
    candidates = [row for descriptor in descriptors if (row := _candidate(descriptor)) is not None]
    candidates.sort(
        key=lambda row: (
            float(row["vertical_to_footprint_ratio"]),
            float(row["height_cm"]),
        ),
        reverse=True,
    )

    descriptors_by_guid = {
        _normalise_guid(descriptor.guid): descriptor for descriptor in descriptors
    }
    live_details = []
    for start in range(0, len(candidates), MAX_CANDIDATES_PER_BATCH):
        batch_rows = candidates[start : start + MAX_CANDIDATES_PER_BATCH]
        batch_descriptors = [descriptors_by_guid[str(row["guid"])] for row in batch_rows]
        actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        actors_before = actor_subsystem.get_actors_for_actor_descs(batch_descriptors)
        newly_pinned = [
            descriptor.guid
            for descriptor, actor in zip(batch_descriptors, actors_before)
            if actor is None
        ]
        try:
            if newly_pinned:
                partition.pin_actors(newly_pinned)
            loaded = actor_subsystem.get_actors_for_actor_descs(batch_descriptors)
            for row, actor in zip(batch_rows, loaded):
                if actor is None:
                    live_details.append({
                        "guid": row["guid"],
                        "actor_label": row["label"],
                        "live_inspection": "not_loaded_after_pin",
                    })
                    continue
                live_details.append({
                    "guid": row["guid"],
                    **_live_evidence(actor),
                })
        finally:
            if newly_pinned:
                partition.unpin_actors(newly_pinned)

    report = {
        "status": "diagnostic_only_no_map_mutation",
        "map": EXPECTED_LEVEL,
        "created_utc": datetime.now(timezone.utc).isoformat(),
        "descriptor_count": len(descriptors),
        "candidate_count": len(candidates),
        "selection": {
            "minimum_height_cm": MIN_HEIGHT_CM,
            "minimum_vertical_to_footprint_ratio": MIN_VERTICAL_TO_FOOTPRINT_RATIO,
            "always_include_label_prefixes": ["GenLamp_"],
            "metrics": "World Partition descriptor bounds; actor bounds and static mesh paths recorded after temporary pinning.",
        },
        "candidates": candidates,
        "live_actor_evidence": live_details,
        "excluded_named_towers": [
            "GenBldg_DT_EastTower",
            "GenBldg_GrandTower_Sky1",
            "GenBldg_EastMain_Tower",
            "GenBldg_CivicTower_Sky2",
        ],
        "map_changed": False,
        "map_saved": False,
    }
    REPORT_PATH.parent.mkdir(parents=True, exist_ok=True)
    REPORT_PATH.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    unreal.log_warning(
        f"Tall/thin county actor diagnostic found {len(candidates)} candidates; "
        f"no map changes were made. Report: {REPORT_PATH}"
    )


main()
