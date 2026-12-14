"""Explicit rollback for County-generated Landscape tiles.

Requires COUNTY_WORLD_ALLOW_REMOVE=1. Only Landscape actors carrying the generator's
CountyTerrainV1 tag are removed; the original sandbox Landscape is never targeted.
Review the editor before saving the resulting level.
"""

from __future__ import annotations

import os

import unreal  # type: ignore[import-not-found]


EXPECTED_LEVEL = "/Game/County/Maps/Lvl_CountyDrivingSandbox"


def main() -> None:
    if os.environ.get("COUNTY_WORLD_ALLOW_REMOVE") != "1":
        raise RuntimeError("Set COUNTY_WORLD_ALLOW_REMOVE=1 to enable this explicit rollback")
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None or EXPECTED_LEVEL not in world.get_path_name():
        raise RuntimeError(f"Open {EXPECTED_LEVEL} before removing generated terrain")

    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    landscape_subsystem = unreal.get_editor_subsystem(unreal.LandscapeEditorSubsystem)
    generated = []
    for actor in actor_subsystem.get_all_level_actors():
        if actor.get_class().get_name() != "Landscape":
            continue
        tags = [str(tag) for tag in actor.get_editor_property("tags")]
        if "CountyTerrainV1" in tags and actor.get_actor_label().startswith("CountyTerrain_"):
            generated.append(actor)

    for actor in generated:
        landscape_subsystem.delete_landscape(actor)
    unreal.log(
        f"County terrain rollback removed {len(generated)} generated Landscape actor(s). "
        "The original Landscape was not targeted; inspect before saving."
    )


main()
