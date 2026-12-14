"""Create idempotent V1 road surface blockout actors in the county sandbox.

This uses the existing VehicleTemplate 10 m track slab, preserving the logical
road graph as project-owned JSON. It places no civic buildings and does not save
the level; visually review the road and terrain surfaces before saving.
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(__file__).resolve().parents[2]
SCRIPTS_DIR = PROJECT_ROOT / "Scripts"
sys.path.insert(0, str(SCRIPTS_DIR))

from county_world_roads import (  # noqa: E402
    ROAD_MESH_ASSET,
    ROAD_MATERIAL_ASSET,
    build_road_surface_pieces,
    index_existing_road_actors,
    road_layout_digest,
)
from county_world_terrain import (  # noqa: E402
    height_at_world_cm,
    read_core_heightmap,
)


EXPECTED_LEVEL = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
CORE_HEIGHTMAP_PATH = PROJECT_ROOT / "Saved/CountyWorld/softened_core_heightmap_cm.bin"
if not CORE_HEIGHTMAP_PATH.is_file():
    CORE_HEIGHTMAP_PATH = PROJECT_ROOT / "Saved/CountyWorld/core_heightmap_cm.bin"
LAYOUT_PATH = PROJECT_ROOT / "Config/CountyWorld/county_layout_v1.json"
RESULT_PATH = PROJECT_ROOT / "Saved/CountyWorld/road_surface_import_result.json"
ROAD_GENERATED_TAG = "CountyRoadSurfaceV1"


def _tag_strings(actor: unreal.Actor) -> set[str]:
    return {str(tag) for tag in actor.get_editor_property("tags")}


def _pin_existing_road_actors() -> int:
    descriptors = unreal.WorldPartitionBlueprintLibrary.get_actor_descs() or []
    road_descriptors = [
        descriptor
        for descriptor in descriptors
        if str(descriptor.label).startswith("RoadV1_")
    ]
    guids = [descriptor.guid for descriptor in road_descriptors]
    for start in range(0, len(guids), 16):
        unreal.WorldPartitionBlueprintLibrary.pin_actors(guids[start : start + 16])
    return len(road_descriptors)


def _apply_piece(actor: unreal.Actor, piece: object, layout_hash: str) -> None:
    rotation = unreal.Rotator()
    rotation.pitch = piece.pitch_degrees
    rotation.yaw = piece.yaw_degrees
    rotation.roll = piece.roll_degrees
    transform = unreal.Transform()
    transform.translation = unreal.Vector(*piece.world_center_cm)
    transform.rotation = rotation.quaternion()
    transform.scale3d = unreal.Vector(*piece.scale)
    actor.set_actor_transform(transform, False, False)
    actor.set_actor_label(piece.actor_label)
    tags = _tag_strings(actor)
    tags.update(
        (
            ROAD_GENERATED_TAG,
            f"CountyRoadLayout_{layout_hash}",
            f"CountyRoadID_{piece.road_id.replace('.', '_')}",
        )
    )
    actor.set_editor_property("tags", [unreal.Name(tag) for tag in sorted(tags)])


def _apply_road_material(actor: unreal.Actor, material: unreal.MaterialInterface) -> None:
    component = actor.get_component_by_class(unreal.StaticMeshComponent)
    if component is None:
        raise RuntimeError(f"Generated road actor {actor.get_actor_label()} has no static-mesh component")
    material_slots = component.get_num_materials()
    if material_slots < 1:
        raise RuntimeError(f"Generated road actor {actor.get_actor_label()} has no material slots")
    for slot_index in range(material_slots):
        component.set_material(slot_index, material)


def main() -> None:
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None or EXPECTED_LEVEL not in world.get_path_name():
        raise RuntimeError(f"Open {EXPECTED_LEVEL} before generating county roads")
    if not CORE_HEIGHTMAP_PATH.is_file():
        raise RuntimeError(f"Missing exported sandbox heightmap: {CORE_HEIGHTMAP_PATH}")
    layout = json.loads(LAYOUT_PATH.read_text(encoding="utf-8"))
    segments = layout["road_graph"]["segments"]
    layout_hash = road_layout_digest(segments)
    origin = layout["coordinate_frame"]["unreal_world_origin_cm"]
    anchor = (float(origin["x"]), float(origin["y"]), float(origin["z"]))
    spawn_clearance_cm = float(layout["world"].get("spawn_surface_exclusion_radius_m", 0.0)) * 100.0
    core = read_core_heightmap(CORE_HEIGHTMAP_PATH)
    pieces = build_road_surface_pieces(
        segments,
        lambda x, y: height_at_world_cm(core, x, y),
        anchor,
        exclude_spawn_radius_cm=spawn_clearance_cm,
    )

    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    pinned_road_count = _pin_existing_road_actors()
    loaded_actors = actor_subsystem.get_all_level_actors()
    existing = index_existing_road_actors(loaded_actors)
    if len(existing) != pinned_road_count:
        raise RuntimeError(
            "World Partition reported previously generated roads, but not all were "
            "available to the editor actor subsystem after pinning: "
            f"descriptors={pinned_road_count}, loaded={len(existing)}. "
            "Resolve or clean the unloaded road actors before regeneration."
        )
    expected_labels = {piece.actor_label for piece in pieces}
    unexpected = sorted(
        label
        for label, actor in existing.items()
        if label not in expected_labels and ROAD_GENERATED_TAG not in _tag_strings(actor)
    )
    if unexpected:
        raise RuntimeError(
            "A RoadV1 actor label is in use by non-generated content; "
            f"review them before regeneration: {', '.join(unexpected[:12])}"
        )
    stale = [
        label
        for label, actor in existing.items()
        if label not in expected_labels
        or ROAD_GENERATED_TAG not in _tag_strings(actor)
        or f"CountyRoadLayout_{layout_hash}" not in _tag_strings(actor)
    ]
    if stale:
        unowned = [label for label in stale if ROAD_GENERATED_TAG not in _tag_strings(existing[label])]
        if unowned:
            raise RuntimeError(
                "A RoadV1 actor label is already used by hand-authored content: "
                + ", ".join(unowned[:12])
            )
        for label, actor in list(existing.items()):
            if ROAD_GENERATED_TAG in _tag_strings(actor):
                actor_subsystem.destroy_actor(actor)
        existing = {}

    track_mesh = unreal.load_asset(ROAD_MESH_ASSET)
    if track_mesh is None:
        raise RuntimeError(f"Existing road surface mesh could not be loaded: {ROAD_MESH_ASSET}")
    road_material = unreal.load_asset(ROAD_MATERIAL_ASSET)
    if road_material is None:
        raise RuntimeError(f"Scanned asphalt material could not be loaded: {ROAD_MATERIAL_ASSET}")

    created: list[str] = []
    reused: list[str] = []
    for piece in pieces:
        actor = existing.get(piece.actor_label)
        if actor is None:
            rotation = unreal.Rotator()
            rotation.pitch = piece.pitch_degrees
            rotation.yaw = piece.yaw_degrees
            actor = actor_subsystem.spawn_actor_from_object(
                track_mesh,
                unreal.Vector(*piece.world_center_cm),
                rotation,
            )
            if actor is None:
                raise RuntimeError(f"Could not spawn road surface actor {piece.actor_label}")
            created.append(piece.actor_label)
        else:
            reused.append(piece.actor_label)
        _apply_piece(actor, piece, layout_hash)
        _apply_road_material(actor, road_material)

    RESULT_PATH.parent.mkdir(parents=True, exist_ok=True)
    RESULT_PATH.write_text(
        json.dumps(
            {
                "map": EXPECTED_LEVEL,
                "layout_id": layout["layout_id"],
                "layout_hash": layout_hash,
                "mesh_asset": ROAD_MESH_ASSET,
                "material_asset": ROAD_MATERIAL_ASSET,
                "surface_type": "scanned_asphalt_on_existing_track_mesh",
                "piece_count": len(pieces),
                "created": len(created),
                "reused": len(reused),
                "level_saved": False,
                "road_markings_and_intersections": "not_yet_authored",
            },
            indent=2,
        )
        + "\n",
        encoding="utf-8",
    )
    unreal.log(
        "County road surface blockout ready for visual review: "
        f"created={len(created)}, reused={len(reused)}, pieces={len(pieces)}, "
        f"previously saved road actors pinned and resolved={pinned_road_count}. "
        "The logical road graph remains in project-owned JSON; the level was not saved."
    )


main()
