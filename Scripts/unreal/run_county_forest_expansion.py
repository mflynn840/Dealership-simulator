"""Run the verified tree replacement, source derivatives, and forest expansion in order."""

from __future__ import annotations

import json
import runpy
from datetime import datetime, timezone
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SCRIPT_ROOT = PROJECT_ROOT / "Scripts/unreal"
PROGRESS_PATH = PROJECT_ROOT / "Saved/CountyWorld/county_forest_pipeline_progress.json"
STEPS = (
    "replace_county_trees_in_map.py",
    "prepare_county_forest_derivatives.py",
    "populate_county_forest_expansion.py",
)


def main() -> None:
    completed = []
    try:
        for script_name in STEPS:
            PROGRESS_PATH.parent.mkdir(parents=True, exist_ok=True)
            PROGRESS_PATH.write_text(
                json.dumps(
                    {
                        "started_at_utc": datetime.now(timezone.utc).isoformat(),
                        "completed_steps": completed,
                        "active_step": script_name,
                    },
                    indent=2,
                )
                + "\n",
                encoding="utf-8",
            )
            runpy.run_path(str(SCRIPT_ROOT / script_name))
            completed.append(script_name)
        if not unreal.EditorAssetLibrary.save_directory("/Game/County/Environment/Trees/Meshes"):
            raise RuntimeError("Could not save County tree derivatives")
        if not unreal.EditorAssetLibrary.save_directory("/Game/County/Environment/Meshes/Foliage"):
            raise RuntimeError("Could not save County foliage derivatives")
        if unreal.EditorLoadingAndSavingUtils.save_current_level() is False:
            raise RuntimeError("Could not save the final County forest map")
        PROGRESS_PATH.write_text(
            json.dumps(
                {
                    "completed_at_utc": datetime.now(timezone.utc).isoformat(),
                    "completed_steps": completed,
                    "active_step": None,
                },
                indent=2,
            )
            + "\n",
            encoding="utf-8",
        )
        unreal.log("County tree variation and forest expansion pipeline completed.")
    except Exception as error:
        PROGRESS_PATH.write_text(
            json.dumps(
                {
                    "failed_at_utc": datetime.now(timezone.utc).isoformat(),
                    "completed_steps": completed,
                    "error": f"{type(error).__name__}: {error}",
                },
                indent=2,
            )
            + "\n",
            encoding="utf-8",
        )
        raise
    finally:
        unreal.EditorPythonScripting.set_keep_python_script_alive(False)


main()
