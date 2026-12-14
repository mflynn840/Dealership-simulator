"""Import generated outer terrain tiles into the current county sandbox.

Run from the UE 5.9 Editor Python integration with Lvl_CountyDrivingSandbox open.
Set COUNTY_WORLD_PILOT_ONLY=1 to import the north-central seam pilot tile only.
This script uses the native Landscape and World Partition systems and never removes
or replaces the original Landscape.
"""

from __future__ import annotations

import hashlib
import json
import os
import sys
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(__file__).resolve().parents[2]
TILE_DIR = PROJECT_ROOT / "Saved/CountyWorld/TerrainTiles"
MANIFEST_PATH = TILE_DIR / "manifest.json"
EXPECTED_LEVEL = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
PILOT_TILE_ID = "CountyTerrain_x01_y02"
GRID_SIZE_COMPONENTS = 8
LAYOUT_TAG_PREFIX = "CountyTerrainV1_"


def _tag_value(value: str) -> unreal.Name:
    return unreal.Name(value)


def _find_existing_actors(actor_subsystem: unreal.EditorActorSubsystem) -> dict[str, unreal.Actor]:
    actors: dict[str, unreal.Actor] = {}
    for actor in actor_subsystem.get_all_level_actors():
        label = actor.get_actor_label()
        if label.startswith("CountyTerrain_"):
            actors[label] = actor
    return actors


def _actor_tags(actor: unreal.Actor) -> list[unreal.Name]:
    return list(actor.get_editor_property("tags"))


def main() -> None:
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None or EXPECTED_LEVEL not in world.get_path_name():
        raise RuntimeError(f"Open {EXPECTED_LEVEL} before importing terrain")
    if not MANIFEST_PATH.is_file():
        raise RuntimeError(f"Missing generated terrain manifest: {MANIFEST_PATH}")

    manifest_bytes = MANIFEST_PATH.read_bytes()
    manifest = json.loads(manifest_bytes.decode("utf-8"))
    if len(manifest) != 8:
        raise RuntimeError(f"Expected 8 outer Landscape tiles, found {len(manifest)}")
    content_hash = hashlib.sha256(manifest_bytes).hexdigest()[:16]
    content_tag = _tag_value(LAYOUT_TAG_PREFIX + content_hash)

    pilot_only = os.environ.get("COUNTY_WORLD_PILOT_ONLY", "0") == "1"
    if pilot_only:
        manifest = [tile for tile in manifest if tile["tile_id"] == PILOT_TILE_ID]
        if len(manifest) != 1:
            raise RuntimeError(f"Pilot tile {PILOT_TILE_ID} is absent from the manifest")

    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    existing = _find_existing_actors(actor_subsystem)
    if any(LAYOUT_TAG_PREFIX not in " ".join(str(tag) for tag in _actor_tags(actor)) for actor in existing.values()):
        raise RuntimeError("A CountyTerrain actor label is already in use by non-generated content")
    stale = [
        label
        for label, actor in existing.items()
        if label in {tile["tile_id"] for tile in manifest} and content_tag not in _actor_tags(actor)
    ]
    if stale:
        raise RuntimeError(f"Generated terrain hash differs for existing actor(s): {', '.join(stale)}")

    original_landscapes = [
        landscape
        for landscape in unreal.get_editor_subsystem(unreal.LandscapeEditorSubsystem).get_landscapes()
        if landscape.get_actor_label() == "Landscape"
    ]
    if len(original_landscapes) != 1:
        raise RuntimeError(f"Expected the original sandbox Landscape; found {len(original_landscapes)}")
    material = original_landscapes[0].get_editor_property("landscape_material")

    landscape_subsystem = unreal.get_editor_subsystem(unreal.LandscapeEditorSubsystem)
    created: list[str] = []
    reused: list[str] = []
    for tile in manifest:
        tile_id = tile["tile_id"]
        if tile_id in existing:
            reused.append(tile_id)
            continue

        x, y = tile["center_cm"]
        components_x, components_y = tile["component_count"]
        width, height = tile["resolution"]
        scale_x, scale_y, _scale_z = tile["scale_cm"]
        if width != components_x * 63 + 1 or height != components_y * 63 + 1:
            raise RuntimeError(f"Invalid Landscape resolution in {tile_id}")
        if scale_x != scale_y or scale_x != 200:
            raise RuntimeError(f"Invalid outer Landscape quad spacing in {tile_id}: {scale_x} x {scale_y} cm")
        heightmap_path = Path(tile["path"])
        if not heightmap_path.is_file() or heightmap_path.stat().st_size != width * height * 2:
            raise RuntimeError(f"Missing or malformed R16 heightmap for {tile_id}: {heightmap_path}")

        landscape = landscape_subsystem.create_landscape(
            unreal.Vector(x, y, tile["location_z_cm"]),
            unreal.Rotator(0.0, 0.0, 0.0),
            unreal.Vector(*tile["scale_cm"]),
            unreal.IntPoint(components_x, components_y),
            1,
            63,
            material,
            GRID_SIZE_COMPONENTS,
        )
        if landscape is None:
            raise RuntimeError(f"Landscape creation failed for {tile_id}")
        landscape_subsystem.import_heightmap_from_file(landscape, "", str(heightmap_path), False, False)
        landscape.set_actor_label(tile_id)
        tags = _actor_tags(landscape)
        tags.extend((_tag_value("CountyTerrainV1"), content_tag))
        landscape.set_editor_property("tags", tags)
        created.append(tile_id)

    unreal.log(
        "County outer terrain import complete: "
        f"created={len(created)}, reused={len(reused)}, pilot_only={pilot_only}. "
        "The original Landscape and its proxies were preserved."
    )
    unreal.log(f"Created tile IDs: {', '.join(created) if created else '(none)'}")
    if reused:
        unreal.log(f"Reused tile IDs: {', '.join(reused)}")
    unreal.log("Review the map and save the level through the editor only after visual seam checks pass.")


main()
