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
    build_road_surface_pieces,
    road_layout_digest,
)
from county_world_terrain import (  # noqa: E402
    height_at_world_cm,
    read_core_heightmap,
)


EXPECTED_LEVEL = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
CORE_HEIGHTMAP_PATH = PROJECT_ROOT / "Saved/CountyWorld/core_heightmap_cm.bin"
LAYOUT_PATH = PROJECT_ROOT / "Config/CountyWorld/county_layout_v1.json"
RESULT_PATH = PROJECT_ROOT / "Saved/CountyWorld/road_surface_import_result.json"
ROAD_LABEL_PREFIX = "RoadV1_"
ROAD_GENERATED_TAG = "CountyRoadSurfaceV1"


def _tag_strings(actor: unreal.Actor) -> set[str]:
    return {str(tag) for tag in actor.get_editor_property("tags")}


def _apply_piece(actor: unreal.Actor, piece: object, layout_hash: str) -> None:
    location = unreal.Vector(*piece.world_start_cm)
    rotation = unreal.Rotator(piece.pitch_degrees, piece.yaw_degrees, 0.0)
    actor.set_actor_location(location, False, False)
    actor.set_actor_rotation(rotation, False)
    actor.set_actor_scale3d(unreal.Vector(*piece.scale))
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
    core = read_core_heightmap(CORE_HEIGHTMAP_PATH)
    pieces = build_road_surface_pieces(
        segments,
        lambda x, y: height_at_world_cm(core, x, y),
        anchor,
    )

    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    existing: dict[str, unreal.Actor] = {}
    for actor in actor_subsystem.get_all_level_actors():
        label = actor.get_actor_label()
        if label.startswith(ROAD_LABEL_PREFIX):
            existing[label] = actor
    expected_labels = {piece.actor_label for piece in pieces}
    unexpected = sorted(set(existing) - expected_labels)
    if unexpected:
        raise RuntimeError(
            "Generated road actors exist outside the current source layout; "
            f"review them before regeneration: {', '.join(unexpected[:12])}"
        )
    stale = [
        label
        for label, actor in existing.items()
        if ROAD_GENERATED_TAG not in _tag_strings(actor)
        or f"CountyRoadLayout_{layout_hash}" not in _tag_strings(actor)
    ]
    if stale:
        raise RuntimeError(
            "A RoadV1 actor label is already used by hand-authored or stale content: "
            + ", ".join(stale[:12])
        )

    track_mesh = unreal.load_asset(ROAD_MESH_ASSET)
    if track_mesh is None:
        raise RuntimeError(f"Existing road surface mesh could not be loaded: {ROAD_MESH_ASSET}")

    created: list[str] = []
    reused: list[str] = []
    for piece in pieces:
        actor = existing.get(piece.actor_label)
        if actor is None:
            actor = actor_subsystem.spawn_actor_from_object(
                track_mesh,
                unreal.Vector(*piece.world_start_cm),
                unreal.Rotator(piece.pitch_degrees, piece.yaw_degrees, 0.0),
            )
            if actor is None:
                raise RuntimeError(f"Could not spawn road surface actor {piece.actor_label}")
            created.append(piece.actor_label)
        else:
            reused.append(piece.actor_label)
        _apply_piece(actor, piece, layout_hash)

    RESULT_PATH.parent.mkdir(parents=True, exist_ok=True)
    RESULT_PATH.write_text(
        json.dumps(
            {
                "map": EXPECTED_LEVEL,
                "layout_id": layout["layout_id"],
                "layout_hash": layout_hash,
                "mesh_asset": ROAD_MESH_ASSET,
                "surface_type": "temporary_track_mesh_blockout",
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
        f"created={len(created)}, reused={len(reused)}, pieces={len(pieces)}. "
        "The logical road graph remains in project-owned JSON; the level was not saved."
    )


main()
