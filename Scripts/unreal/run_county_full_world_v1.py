"""Build the saved County World V1 terrain, civic center, and forest in order.

Run with the configured Windows UE 5.9 Editor after backing up the sandbox map.
The terrain/civic pass is intentionally review-first; the final forest pass
resaves the complete map after its 5 km terrain and foliage are in place.
"""

from __future__ import annotations

import json
import runpy
from datetime import datetime, timezone
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SCRIPT_ROOT = PROJECT_ROOT / "Scripts/unreal"
PROGRESS_PATH = PROJECT_ROOT / "Saved/CountyWorld/full_world_v1_progress.json"
RESULT_PATH = PROJECT_ROOT / "Saved/CountyWorld/full_world_v1_result.json"
EXPECTED_LEVEL = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
STEPS = (
    ("run_county_world_v1.py", "terrain, roads, civic buildings, and interiors"),
    ("run_county_forest_expansion.py", "28 green tree variants and dense foliage"),
)


def _write_progress(completed: list[str], active: str | None, **extra: object) -> None:
    PROGRESS_PATH.parent.mkdir(parents=True, exist_ok=True)
    PROGRESS_PATH.write_text(
        json.dumps(
            {
                "updated_at_utc": datetime.now(timezone.utc).isoformat(),
                "map": EXPECTED_LEVEL,
                "completed_steps": completed,
                "active_step": active,
                **extra,
            },
            indent=2,
        )
        + "\n",
        encoding="utf-8",
    )


def main() -> None:
    unreal.EditorPythonScripting.set_keep_python_script_alive(True)
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None or EXPECTED_LEVEL not in world.get_path_name():
        raise RuntimeError(f"Open {EXPECTED_LEVEL} before building County World V1")

    completed: list[str] = []
    try:
        for filename, description in STEPS:
            _write_progress(completed, filename, description=description)
            unreal.log(f"County World V1: {description}.")
            runpy.run_path(str(SCRIPT_ROOT / filename), run_name=f"county_{filename}")
            completed.append(filename)

        terrain_path = PROJECT_ROOT / "Saved/CountyWorld/world_v1_import_result.json"
        forest_path = PROJECT_ROOT / "Saved/CountyWorld/county_forest_expansion_result.json"
        terrain = json.loads(terrain_path.read_text(encoding="utf-8"))
        forest = json.loads(forest_path.read_text(encoding="utf-8"))
        if terrain.get("outer_tile_count") != 8:
            raise RuntimeError(f"County World V1 terrain tile gate failed: {terrain}")
        forest_counts = forest.get("new_instances_by_kind", {})
        if int(forest_counts.get("tree", 0)) <= 0:
            raise RuntimeError(f"County World V1 forest gate failed: {forest}")
        if int(forest.get("source_mesh_variants", {}).get("tree", 0)) < 15:
            raise RuntimeError(f"County World V1 tree variety gate failed: {forest}")

        if unreal.EditorLoadingAndSavingUtils.save_current_level() is False:
            raise RuntimeError("Could not save the complete County World V1 map")

        result = {
            "status": "saved_for_visual_review",
            "created_at_utc": datetime.now(timezone.utc).isoformat(),
            "map": EXPECTED_LEVEL,
            "terrain": terrain,
            "forest": forest,
            "level_saved": True,
            "gameplay_and_visual_acceptance": "pending",
        }
        RESULT_PATH.parent.mkdir(parents=True, exist_ok=True)
        RESULT_PATH.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
        _write_progress(completed, None, status="saved_for_visual_review")
        unreal.log(f"County World V1 is saved for rendered review: {RESULT_PATH}")
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)
    except Exception as error:
        _write_progress(
            completed,
            None,
            status="failed",
            error=f"{type(error).__name__}: {error}",
        )
        # Leave the Editor open after a failed authoring run so its log and
        # partial state can be inspected and repaired without losing context.
        unreal.EditorPythonScripting.set_keep_python_script_alive(True)
        raise


main()
