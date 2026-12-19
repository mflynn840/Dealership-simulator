"""Remove legacy individual foliage actors inside authored County clearings."""

from __future__ import annotations

import json
import sys
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
sys.path.insert(0, str(PROJECT_ROOT / "Scripts"))
sys.path.insert(0, str(Path(__file__).resolve().parent))

from populate_county_forest_expansion import remove_legacy_foliage_in_exclusion_zones  # noqa: E402


MAP_PATH = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
LAYOUT_PATH = PROJECT_ROOT / "Config/CountyWorld/county_layout_v1.json"
RESULT_PATH = PROJECT_ROOT / "Saved/CountyWorld/county_legacy_foliage_clearance_result.json"


def main() -> None:
    unreal.EditorPythonScripting.set_keep_python_script_alive(True)
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None or world.get_name() != "Lvl_CountyDrivingSandbox":
        unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH)
        world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None or world.get_name() != "Lvl_CountyDrivingSandbox":
        raise RuntimeError("Could not load the County Driving Sandbox for foliage clearance.")

    layout = json.loads(LAYOUT_PATH.read_text(encoding="utf-8"))
    origin = layout["coordinate_frame"]["unreal_world_origin_cm"]
    anchor_cm = (float(origin["x"]), float(origin["y"]), float(origin["z"]))
    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    removed = remove_legacy_foliage_in_exclusion_zones(actor_subsystem, layout, anchor_cm)

    if unreal.EditorLoadingAndSavingUtils.save_current_level() is False:
        raise RuntimeError("Unreal did not save the County map after clearing authored foliage zones.")
    RESULT_PATH.parent.mkdir(parents=True, exist_ok=True)
    RESULT_PATH.write_text(
        json.dumps({"map": MAP_PATH, "saved_level": True, "removed_actors": removed}, indent=2) + "\n",
        encoding="utf-8",
    )
    unreal.log(f"Removed {len(removed)} legacy foliage actors from authored vegetation clearings.")


if __name__ == "__main__":
    main()
