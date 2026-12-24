"""Create the standalone, non-default opening cinematic map in Unreal Editor."""

from __future__ import annotations

import json
from pathlib import Path

import unreal  # type: ignore[import-not-found]


MAP_PATH = "/Game/County/Maps/Lvl_OpeningCinematic"
MAP_NAME = "Lvl_OpeningCinematic"


def main() -> None:
    unreal.EditorPythonScripting.set_keep_python_script_alive(True)
    project_root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    result_path = project_root / "Saved/OpeningMap/create_opening_cinematic_map_result.json"

    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH)
    else:
        unreal.EditorLevelLibrary.new_level(MAP_PATH)

    world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None or world.get_name() != MAP_NAME:
        raise RuntimeError(f"Could not open the opening cinematic map at {MAP_PATH}.")

    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    starts = actor_subsystem.get_all_level_actors()
    if not any(isinstance(actor, unreal.PlayerStart) for actor in starts):
        start = actor_subsystem.spawn_actor_from_class(
            unreal.PlayerStart,
            unreal.Vector(0.0, 0.0, 115.0),
            unreal.Rotator(0.0, 0.0, 0.0),
        )
        if start is None:
            raise RuntimeError("Unreal could not add a PlayerStart to the cinematic map.")
        start.set_actor_label("Opening Map Player Start")

    if unreal.EditorLoadingAndSavingUtils.save_current_level() is False:
        raise RuntimeError("Unreal did not save Lvl_OpeningCinematic.")

    result_path.parent.mkdir(parents=True, exist_ok=True)
    result_path.write_text(
        json.dumps(
            {
                "map": MAP_PATH,
                "saved_level": True,
                "shipping_default": False,
                "staging_owner": "ACountyOpeningSequence",
                "transition_owner": "ATP_VehicleAdvPlayerController",
            },
            indent=2,
        )
        + "\n",
        encoding="utf-8",
    )
    unreal.log(f"Saved the standalone opening cinematic map: {MAP_PATH}")


if __name__ == "__main__":
    main()
