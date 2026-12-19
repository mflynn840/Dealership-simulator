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

from county_world_terrain import read_core_heightmap, resolve_terrain_heightmap_path, write_landscape_r16


PROJECT_ROOT = Path(__file__).resolve().parents[2]
TILE_DIR = PROJECT_ROOT / "Saved/CountyWorld/TerrainTiles"
CORE_HEIGHTMAP_PATH = PROJECT_ROOT / "Saved/CountyWorld/softened_core_heightmap_cm.bin"
if not CORE_HEIGHTMAP_PATH.is_file():
    CORE_HEIGHTMAP_PATH = PROJECT_ROOT / "Saved/CountyWorld/core_heightmap_cm.bin"
MANIFEST_PATH = TILE_DIR / "manifest.json"
EXPECTED_LEVEL = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
PILOT_TILE_ID = "CountyTerrain_x01_y02"
GRID_SIZE_COMPONENTS = 8
LAYOUT_TAG_PREFIX = "CountyTerrainV1_"
LANDSCAPE_MATERIAL = "/Game/County/Environment/Materials/M_CountyLandscape.M_CountyLandscape"
CORE_TERRAIN_TAG_PREFIX = "CountyCoreTerrainV1_"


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


def _configure_landscape_paint(
    landscape: unreal.Landscape,
    source_landscape: unreal.Landscape,
    landscape_subsystem: unreal.LandscapeEditorSubsystem,
    vertex_count: int,
) -> dict[str, object]:
    """Copy the source landscape's paint layers and initialize the terrain as Ground."""
    source_layers = {
        str(layer_name): source_landscape.get_target_layer_info(layer_name)
        for layer_name in source_landscape.get_target_layer_names()
    }
    target_names = [str(layer_name) for layer_name in landscape.get_target_layer_names()]
    # M_CountyLandscape currently shades the whole landscape directly and does
    # not contain LandscapeLayerBlend/LayerSample nodes. UE therefore exposes
    # no paint targets on the newly created outer tiles. The material itself
    # still renders correctly without weight maps; do not fail world generation
    # or create a fake layer that the material cannot consume.
    if not target_names:
        unreal.log_warning(
            f"County terrain {landscape.get_actor_label()}: material has no paint targets; "
            "keeping the direct grass material without weight maps."
        )
        return {
            "status": "material_has_no_paint_targets",
            "material": LANDSCAPE_MATERIAL,
            "ground_weightmap": "not applicable; material has no Landscape paint nodes",
        }
    if not any(name.casefold() == "ground" for name in target_names):
        raise RuntimeError(f"Landscape {landscape.get_actor_label()} has no Ground target layer: {target_names}")

    for layer_name in target_names:
        layer_info = source_layers.get(layer_name)
        if layer_info is None:
            raise RuntimeError(
                f"Source Landscape has no layer info for {layer_name!r}; "
                f"available layers: {sorted(source_layers)}"
            )
        landscape.set_target_layer_info(layer_name, layer_info)

    ground_name = next(name for name in target_names if name.casefold() == "ground")
    unreal.log(
        f"County terrain {landscape.get_actor_label()}: assigning Ground to "
        f"{vertex_count} vertices; secondary layers remain unpainted."
    )
    landscape_subsystem.set_weightmap_data(
        landscape,
        "Layer",
        ground_name,
        [1.0] * vertex_count,
    )
    return {
        ground_name: {
            "requested_min": 1.0,
            "requested_max": 1.0,
            "vertex_count": float(vertex_count),
            "readback": 0.0,
        }
    }


def _pin_landscape_edit_region(
    tile: dict[str, object],
    actor_subsystem: unreal.EditorActorSubsystem,
) -> None:
    """Load the existing Landscape and all intersecting proxies before height import."""
    tile_id = str(tile["tile_id"])
    min_x, min_y, max_x, max_y = (float(value) for value in tile["bounds_cm"])
    descriptors = unreal.WorldPartitionBlueprintLibrary.get_actor_descs()
    landscape_guid = None
    proxy_guids = []
    expected_proxy_count = 0
    for descriptor in descriptors or []:
        label = str(descriptor.get_editor_property("label"))
        guid = descriptor.get_editor_property("guid")
        if label == tile_id:
            landscape_guid = guid
        elif label.startswith("LandscapeStreamingProxy_"):
            bounds = descriptor.get_editor_property("bounds")
            low = bounds.get_editor_property("min")
            high = bounds.get_editor_property("max")
            if high.x > min_x and low.x < max_x and high.y > min_y and low.y < max_y:
                proxy_guids.append(guid)
                expected_proxy_count += 1
    if landscape_guid is None or expected_proxy_count == 0:
        raise RuntimeError(
            f"Could not find the saved Landscape descriptor and streaming proxies for {tile_id}"
        )

    unreal.WorldPartitionBlueprintLibrary.pin_actors([landscape_guid, *proxy_guids])
    loaded = actor_subsystem.get_all_level_actors()
    loaded_proxy_count = 0
    for actor in loaded:
        label = actor.get_actor_label()
        if not label.startswith("LandscapeStreamingProxy_"):
            continue
        origin, extent = actor.get_actor_bounds(False, True)
        actor_min_x, actor_max_x = origin.x - extent.x, origin.x + extent.x
        actor_min_y, actor_max_y = origin.y - extent.y, origin.y + extent.y
        if actor_max_x > min_x and actor_min_x < max_x and actor_max_y > min_y and actor_min_y < max_y:
            loaded_proxy_count += 1
    if loaded_proxy_count < expected_proxy_count:
        raise RuntimeError(
            f"Loaded {loaded_proxy_count}/{expected_proxy_count} Landscape streaming proxies for {tile_id}"
        )
    unreal.log(f"Pinned Landscape edit region {tile_id}: {loaded_proxy_count} streaming proxies loaded.")


def _import_smoothed_core_if_needed(
    landscape: unreal.Landscape,
    subsystem: unreal.LandscapeEditorSubsystem,
) -> bool:
    if not CORE_HEIGHTMAP_PATH.is_file():
        raise RuntimeError(f"Missing softened core heightmap: {CORE_HEIGHTMAP_PATH}")
    content_tag = _tag_value(
        CORE_TERRAIN_TAG_PREFIX + hashlib.sha256(CORE_HEIGHTMAP_PATH.read_bytes()).hexdigest()[:16]
    )
    tags = _actor_tags(landscape)
    if content_tag in tags:
        unreal.log("County core Landscape already matches the softened heightmap; import skipped.")
        return False

    core = read_core_heightmap(CORE_HEIGHTMAP_PATH)
    min_x, min_y = core.min_x_cm, core.min_y_cm
    max_x = min_x + (core.width - 1) * core.spacing_cm
    max_y = min_y + (core.height - 1) * core.spacing_cm
    descriptors = unreal.WorldPartitionBlueprintLibrary.get_actor_descs() or []
    core_proxy_descriptors = []
    for descriptor in descriptors:
        label = str(descriptor.get_editor_property("label"))
        if not label.startswith("LandscapeStreamingProxy_"):
            continue
        bounds = descriptor.get_editor_property("bounds")
        low = bounds.get_editor_property("min")
        high = bounds.get_editor_property("max")
        center_x = (low.x + high.x) * 0.5
        center_y = (low.y + high.y) * 0.5
        if min_x <= center_x <= max_x and min_y <= center_y <= max_y:
            core_proxy_descriptors.append(descriptor)
    proxy_labels = [str(item.get_editor_property("label")) for item in core_proxy_descriptors]
    if len(proxy_labels) != len(set(proxy_labels)):
        raise RuntimeError("Original sandbox Landscape has duplicate streaming-proxy labels")
    proxy_guids = [item.get_editor_property("guid") for item in core_proxy_descriptors]
    if not proxy_guids:
        raise RuntimeError("Could not find core-bounds sandbox Landscape streaming proxies for height import")
    unreal.WorldPartitionBlueprintLibrary.pin_actors(proxy_guids)
    loaded_proxy_labels = {
        actor.get_actor_label()
        for actor in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
        if actor.get_actor_label().startswith("LandscapeStreamingProxy_")
    }
    missing_proxy_labels = sorted(set(proxy_labels) - loaded_proxy_labels)
    if missing_proxy_labels:
        raise RuntimeError(
            f"Could not load {len(missing_proxy_labels)}/{len(proxy_guids)} core Landscape proxies: "
            f"{', '.join(missing_proxy_labels[:8])}"
        )

    import_path = TILE_DIR / "CountyCore_softened.r16"
    write_landscape_r16(import_path, read_core_heightmap(CORE_HEIGHTMAP_PATH))
    # This parameter is an edit-layer name, not a paint-layer name. Replace
    # the lowest existing edit layer so the imported world heights remain the
    # Landscape base; upper sculpt/spline layers and paint weights stay intact.
    edit_layers = list(landscape.get_edit_layers())
    if not edit_layers:
        base_layer = landscape.create_edit_layer("CountyWorldBase")
        if base_layer is None:
            raise RuntimeError("Could not create a writable base edit layer on the sandbox Landscape")
    else:
        base_layer = edit_layers[0]
    layer_name = str(base_layer.get_layer_name())
    subsystem.import_heightmap_from_file(landscape, layer_name, str(import_path), False, False)
    retained_tags = [tag for tag in tags if not str(tag).startswith(CORE_TERRAIN_TAG_PREFIX)]
    landscape.set_editor_property("tags", retained_tags + [_tag_value("CountyCoreTerrainV1"), content_tag])
    unreal.log(
        f"Imported softened sandbox Landscape heights from {import_path.name}; "
        f"pinned core proxies={len(proxy_guids)}, destination edit layer={layer_name}."
    )
    return True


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
    for label, actor in existing.items():
        tags = _actor_tags(actor)
        if label in {tile["tile_id"] for tile in manifest} and not any(
            str(tag).startswith(LAYOUT_TAG_PREFIX) for tag in tags
        ):
            raise RuntimeError(f"Existing actor {label} is missing its generated-terrain identity tag")

    original_landscapes = [
        landscape
        for landscape in unreal.get_editor_subsystem(unreal.LandscapeEditorSubsystem).get_landscapes()
        if landscape.get_actor_label() == "Landscape"
    ]
    if len(original_landscapes) != 1:
        raise RuntimeError(f"Expected the original sandbox Landscape; found {len(original_landscapes)}")
    material = unreal.load_asset(LANDSCAPE_MATERIAL)
    if material is None:
        raise RuntimeError(f"Could not load county terrain material {LANDSCAPE_MATERIAL}")
    source_landscape = original_landscapes[0]
    source_landscape.set_editor_property("landscape_material", material)

    landscape_subsystem = unreal.get_editor_subsystem(unreal.LandscapeEditorSubsystem)
    _import_smoothed_core_if_needed(source_landscape, landscape_subsystem)
    created: list[str] = []
    reused: list[str] = []
    paint_diagnostics: dict[str, dict[str, object]] = {}
    for tile in manifest:
        tile_id = tile["tile_id"]
        if tile_id in existing:
            landscape = existing[tile_id]
            landscape.set_editor_property("landscape_material", material)
            reused.append(tile_id)
            if content_tag in _actor_tags(landscape):
                paint_diagnostics[tile_id] = {
                    "status": "reused_unchanged_tile",
                    "height_rewrite": "skipped; saved terrain tag matches the generated heightmap",
                }
                continue
            _pin_landscape_edit_region(tile, actor_subsystem)
            old_tags = [
                tag
                for tag in _actor_tags(landscape)
                if str(tag) != "CountyTerrainV1" and not str(tag).startswith(LAYOUT_TAG_PREFIX)
            ]
            landscape.set_editor_property("tags", old_tags + [_tag_value("CountyTerrainV1"), content_tag])
        else:
            landscape = None

        x, y = tile["center_cm"]
        components_x, components_y = tile["component_count"]
        width, height = tile["resolution"]
        scale_x, scale_y, _scale_z = tile["scale_cm"]
        if width != components_x * 63 + 1 or height != components_y * 63 + 1:
            raise RuntimeError(f"Invalid Landscape resolution in {tile_id}")
        if scale_x != scale_y or scale_x != 200:
            raise RuntimeError(f"Invalid outer Landscape quad spacing in {tile_id}: {scale_x} x {scale_y} cm")
        heightmap_path = resolve_terrain_heightmap_path(tile, TILE_DIR)
        if not heightmap_path.is_file() or heightmap_path.stat().st_size != width * height * 2:
            raise RuntimeError(f"Missing or malformed R16 heightmap for {tile_id}: {heightmap_path}")

        if landscape is None:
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
        # Reimport the height data for regenerated tiles while preserving each
        # actor's package identity and previously initialized layer weights.
        landscape_subsystem.import_heightmap_from_file(landscape, "Layer", str(heightmap_path), False, False)
        if tile_id not in existing:
            paint_diagnostics[tile_id] = _configure_landscape_paint(
                landscape,
                source_landscape,
                landscape_subsystem,
                width * height,
            )
        else:
            paint_diagnostics[tile_id] = {
                "status": "regenerated_existing_tile",
                "ground_rewrite": "preserved saved Landscape weightmaps",
            }
        landscape.set_actor_label(tile_id)
        if tile_id not in existing:
            tags = _actor_tags(landscape)
            tags.extend((_tag_value("CountyTerrainV1"), content_tag))
            landscape.set_editor_property("tags", tags)
            created.append(tile_id)

    (TILE_DIR / "paint_assignment_diagnostics.json").write_text(
        json.dumps(paint_diagnostics, indent=2) + "\n", encoding="utf-8"
    )

    unreal.log(
        "County outer terrain import complete: "
        f"created={len(created)}, reused={len(reused)}, pilot_only={pilot_only}. "
        "The original Landscape and its proxies were preserved."
    )
    unreal.log(f"Created tile IDs: {', '.join(created) if created else '(none)'}")
    if reused:
        unreal.log(f"Reused tile IDs: {', '.join(reused)}")
    unreal.log(
        f"Landscape Ground assignment records: {len(paint_diagnostics)} tile(s); "
        f"new={len(created)}, reused={len(reused)}. Existing saved weightmaps were preserved."
    )
    unreal.log("Review the map and save the level through the editor only after visual seam checks pass.")


main()
