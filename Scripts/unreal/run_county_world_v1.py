"""Build the full County World V1 terrain and road blockout for editor review.

Run with UE 5.9 Editor Python after the current sandbox map has been handed off.
The script keeps the editor open, never saves the level, and leaves the original
Landscape, campus, runtime-spawned vehicles, and training range intact.
"""

from __future__ import annotations

import json
import hashlib
import os
import runpy
import sys
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(__file__).resolve().parents[2]
SCRIPTS_DIR = PROJECT_ROOT / "Scripts"
TILE_DIR = PROJECT_ROOT / "Saved/CountyWorld/TerrainTiles"
SOURCE_CORE_PATH = PROJECT_ROOT / "Saved/CountyWorld/core_heightmap_cm.bin"
CORE_PATH = PROJECT_ROOT / "Saved/CountyWorld/softened_core_heightmap_cm.bin"
LAYOUT_PATH = PROJECT_ROOT / "Config/CountyWorld/county_layout_v1.json"
RESULT_PATH = PROJECT_ROOT / "Saved/CountyWorld/world_v1_import_result.json"
EXPECTED_LEVEL = "/Game/County/Maps/Lvl_CountyDrivingSandbox"

sys.path.insert(0, str(SCRIPTS_DIR))

from county_world_terrain import (  # noqa: E402
    TERRAIN_GENERATION_VERSION,
    read_core_heightmap,
    resolve_terrain_heightmap_path,
    soften_core_heightmap,
    terrain_tile_specs,
    write_core_heightmap,
    write_terrain_tiles,
)


def _run_editor_script(filename: str) -> None:
    runpy.run_path(str(PROJECT_ROOT / "Scripts/unreal" / filename), run_name=f"county_{filename}")


def _load_or_generate_tiles(core: object) -> list[dict[str, object]]:
    """Reuse complete deterministic R16 tiles instead of recomputing millions of samples."""
    manifest_path = TILE_DIR / "manifest.json"
    marker_path = TILE_DIR / "source_heightmap.sha256"
    layout_digest = hashlib.sha256(
        (PROJECT_ROOT / "Config/CountyWorld/county_layout_v1.json").read_bytes()
    ).digest()
    source_digest = hashlib.sha256(
        CORE_PATH.read_bytes() + layout_digest + TERRAIN_GENERATION_VERSION.encode("utf-8")
    ).hexdigest()
    cached: list[dict[str, object]] = []
    if manifest_path.is_file():
        try:
            cached = json.loads(manifest_path.read_text(encoding="utf-8"))
        except (json.JSONDecodeError, OSError):
            cached = []
    expected_specs = {spec.tile_id: spec for spec in terrain_tile_specs()}
    cache_complete = len(cached) == 8 and {tile.get("tile_id") for tile in cached} == set(expected_specs)
    if cache_complete:
        for tile in cached:
            spec = expected_specs[tile["tile_id"]]
            heightmap_path = resolve_terrain_heightmap_path(tile, TILE_DIR)
            metadata_path = TILE_DIR / f"{spec.tile_id}.json"
            if (
                not heightmap_path.is_file()
                or heightmap_path.stat().st_size != spec.vertices_x * spec.vertices_y * 2
                or not metadata_path.is_file()
            ):
                cache_complete = False
                break
            tile["path"] = heightmap_path.name
    cache_current = cache_complete and (
        (marker_path.is_file() and marker_path.read_text(encoding="ascii").strip() == source_digest)
        or (not marker_path.exists() and all((TILE_DIR / f"{tile_id}.r16").stat().st_mtime >= CORE_PATH.stat().st_mtime for tile_id in expected_specs))
    )
    if cache_current:
        marker_path.write_text(source_digest + "\n", encoding="ascii")
        manifest_path.write_text(json.dumps(cached, indent=2) + "\n", encoding="utf-8")
        return cached

    manifest = write_terrain_tiles(core, TILE_DIR)
    if len(manifest) != 8:
        raise RuntimeError(f"Expected 8 outer terrain tiles, generated {len(manifest)}")
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    marker_path.write_text(source_digest + "\n", encoding="ascii")
    return manifest


def main() -> None:
    unreal.EditorPythonScripting.set_keep_python_script_alive(True)
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None or EXPECTED_LEVEL not in world.get_path_name():
        raise RuntimeError(f"Open {EXPECTED_LEVEL} before generating County World V1")
    if not SOURCE_CORE_PATH.is_file():
        raise RuntimeError(f"Missing exported sandbox heightmap: {SOURCE_CORE_PATH}")

    source_core = read_core_heightmap(SOURCE_CORE_PATH)
    if (
        source_core.width != 2017
        or source_core.height != 2017
        or source_core.min_x_cm != -100_800
        or source_core.min_y_cm != -100_800
        or source_core.spacing_cm != 100
    ):
        raise RuntimeError(
            "Unexpected sandbox terrain source layout: "
            f"{source_core.width}x{source_core.height}, min=({source_core.min_x_cm},{source_core.min_y_cm}) cm, "
            f"spacing={source_core.spacing_cm} cm"
        )

    layout = json.loads(LAYOUT_PATH.read_text(encoding="utf-8"))
    origin = layout["coordinate_frame"]["unreal_world_origin_cm"]
    development_sites = [
        (
            float(origin["x"]) + float(poi["local_position_m"][0]) * 100.0,
            float(origin["y"]) + float(poi["local_position_m"][1]) * 100.0,
        )
        for poi in layout["points_of_interest"]
        if poi["category"] in {"civic", "commercial", "industrial"}
    ]
    core = soften_core_heightmap(
        source_core,
        (float(origin["x"]), float(origin["y"])),
        preserved_radius_cm=float(layout["world"].get("preserved_spawn_radius_m", 10.0)) * 100.0,
        flattened_radius_cm=float(layout["world"].get("flattened_core_radius_m", 150.0)) * 100.0,
        outside_height_scale=float(layout["world"].get("core_relief_scale", 0.05)),
        flattened_sites_world_xy_cm=development_sites,
        site_pad_radius_cm=float(layout["world"].get("building_pad_radius_m", 50.0)) * 100.0,
        site_blend_radius_cm=float(layout["world"].get("building_pad_blend_radius_m", 80.0)) * 100.0,
    )
    write_core_heightmap(CORE_PATH, core)

    manifest = _load_or_generate_tiles(core)
    if len(manifest) != 8:
        raise RuntimeError(f"Expected 8 outer terrain tiles, found {len(manifest)}")

    os.environ["COUNTY_WORLD_PILOT_ONLY"] = "0"
    unreal.log("County World V1: importing and compiling the CC0 ground material.")
    _run_editor_script("setup_county_landscape_material.py")
    unreal.log("County World V1: softening the sandbox hills and updating terrain tiles.")
    _run_editor_script("import_county_terrain_tiles.py")
    unreal.log("County World V1: placing subdivided road surfaces on the softened terrain.")
    _run_editor_script("create_county_road_surfaces.py")
    unreal.log("County World V1: starting civic sites and foliage placement.")
    _run_editor_script("populate_county_civic_and_foliage.py")

    terrain_result = {
        "map": EXPECTED_LEVEL,
        "layout_id": "enterprise_county.initial",
        "source_heightmap": str(SOURCE_CORE_PATH),
        "softened_heightmap": str(CORE_PATH),
        "outer_tile_count": len(manifest),
        "outer_tile_ids": [tile["tile_id"] for tile in manifest],
        "playable_bounds_m": 5000,
        "terrain_bounds_m": 5040,
        "surface_type": "CC-BY scanned asphalt on aligned county-road surfaces",
        "civic_sites": [
            "county.town_hall",
            "county.police_station",
            "county.courthouse",
            "county.jail",
        ],
        "vegetation": "native HISM trees and shrubs plus the free CC-BY single-file grass GLB",
        "terrain_profile": "spawn ground preserved within 10 m; core relief reduced to 5 percent by 150 m; development site pads levelled",
        "terrain_material": "/Game/County/Environment/Materials/M_CountyLandscape",
        "level_saved": False,
        "visual_walkthrough_and_gameplay_review_pending": True,
    }
    RESULT_PATH.parent.mkdir(parents=True, exist_ok=True)
    RESULT_PATH.write_text(json.dumps(terrain_result, indent=2) + "\n", encoding="utf-8")
    unreal.log(f"County World V1 terrain and road surfaces are ready for review: {RESULT_PATH}")


main()
