"""Load the County sandbox, replace its tree meshes, and save the map."""

from __future__ import annotations

import runpy
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
REPLACEMENT_SCRIPT = PROJECT_ROOT / "Scripts/unreal/replace_county_trees_in_map.py"
MAP_PATH = "/Game/County/Maps/Lvl_CountyDrivingSandbox"

unreal.EditorPythonScripting.set_keep_python_script_alive(True)
if not unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH):
    raise RuntimeError("Could not load the County Driving Sandbox before replacing the trees")
runpy.run_path(str(REPLACEMENT_SCRIPT))
unreal.log("Fab county tree replacement is saved and ready for visual review.")
