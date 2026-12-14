"""Export the fully loaded sandbox Landscape as a read-only terrain source.

Run with UE 5.9's Editor Python support. The script pins the LandscapeStreamingProxy
actors for the export and unpins only those it loaded itself. It does not modify or save
the level.
"""

from __future__ import annotations

import sys
from array import array
from pathlib import Path


PROJECT_ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(PROJECT_ROOT / "Scripts"))

import unreal  # type: ignore[import-not-found]  # noqa: E402

from county_world_terrain import CoreHeightmap, write_core_heightmap  # noqa: E402


def main() -> None:
    expected_level = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
    current_world = unreal.EditorLevelLibrary.get_editor_world()
    if current_world is None or expected_level not in current_world.get_path_name():
        raise RuntimeError(f"Open {expected_level} before exporting terrain")

    result = unreal.WorldPartitionBlueprintLibrary.get_actor_descs()
    if isinstance(result, tuple) and len(result) == 2:
        succeeded, descriptors = result
        if not succeeded:
            raise RuntimeError("World Partition could not enumerate the sandbox actor descriptors")
    else:
        # UE 5.9's Python binding returns the out array directly and discards
        # the reflected bool return value.
        descriptors = result
    if not descriptors:
        raise RuntimeError("World Partition returned no sandbox actor descriptors")
    proxy_descriptors = [
        descriptor
        for descriptor in descriptors
        if descriptor.native_class and descriptor.native_class.get_name() == "LandscapeStreamingProxy"
    ]
    if len(proxy_descriptors) != 16:
        raise RuntimeError(f"Expected 16 source LandscapeStreamingProxy actors; found {len(proxy_descriptors)}")

    editor_actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    loaded_actors = editor_actors.get_actors_for_actor_descs(proxy_descriptors)
    newly_pinned = [
        descriptor.guid
        for descriptor, actor in zip(proxy_descriptors, loaded_actors)
        if not actor
    ]
    try:
        unreal.WorldPartitionBlueprintLibrary.pin_actors([descriptor.guid for descriptor in proxy_descriptors])

        subsystem = unreal.get_editor_subsystem(unreal.LandscapeEditorSubsystem)
        landscapes = subsystem.get_landscapes()
        candidates = [landscape for landscape in landscapes if landscape.get_actor_label() == "Landscape"]
        if len(candidates) != 1:
            raise RuntimeError(f"Expected one original Landscape actor; found {len(candidates)}")
        landscape = candidates[0]

        resolution = subsystem.get_landscape_resolution(landscape)
        if (resolution.x, resolution.y) != (2017, 2017):
            raise RuntimeError(f"Expected 2,017 × 2,017 vertices after pinning, got {resolution.x} × {resolution.y}")
        descriptor_bounds = []
        for descriptor in proxy_descriptors:
            try:
                bounds = descriptor.bounds
            except AttributeError:
                bounds = descriptor.get_editor_property("bounds")
            descriptor_bounds.append(bounds)
        bounds_min_x = min(bounds.min.x for bounds in descriptor_bounds)
        bounds_min_y = min(bounds.min.y for bounds in descriptor_bounds)
        bounds_max_x = max(bounds.max.x for bounds in descriptor_bounds)
        bounds_max_y = max(bounds.max.y for bounds in descriptor_bounds)
        scale = landscape.get_actor_scale3d()
        if abs(scale.x - 100.0) > 0.01 or abs(scale.y - 100.0) > 0.01:
            raise RuntimeError(f"Unexpected sandbox Landscape XY scale: {scale}")

        min_x_cm = round(bounds_min_x)
        min_y_cm = round(bounds_min_y)
        max_x_cm = round(bounds_max_x)
        max_y_cm = round(bounds_max_y)
        expected_span_x = (resolution.x - 1) * scale.x
        expected_span_y = (resolution.y - 1) * scale.y
        if abs((max_x_cm - min_x_cm) - expected_span_x) > scale.x:
            raise RuntimeError(
                "Landscape proxy X bounds do not match the exported heightmap resolution: "
                f"span={max_x_cm - min_x_cm}, expected={expected_span_x}"
            )
        if abs((max_y_cm - min_y_cm) - expected_span_y) > scale.y:
            raise RuntimeError(
                "Landscape proxy Y bounds do not match the exported heightmap resolution: "
                f"span={max_y_cm - min_y_cm}, expected={expected_span_y}"
            )

        values = subsystem.get_heightmap_data(landscape, "")
        if len(values) != resolution.x * resolution.y:
            raise RuntimeError(f"Heightmap returned {len(values)} values for {resolution.x} × {resolution.y}")
        heightmap = CoreHeightmap(
            width=resolution.x,
            height=resolution.y,
            min_x_cm=min_x_cm,
            min_y_cm=min_y_cm,
            spacing_cm=round(scale.x),
            values_cm=array("f", values),
        )
        output_path = PROJECT_ROOT / "Saved/CountyWorld/core_heightmap_cm.bin"
        write_core_heightmap(output_path, heightmap)
        unreal.log(f"County terrain source exported to {output_path}; level was not changed or saved")
    finally:
        if newly_pinned:
            unreal.WorldPartitionBlueprintLibrary.unpin_actors(newly_pinned)


main()
