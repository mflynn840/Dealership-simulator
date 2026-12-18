"""Import the green CC0 tree set, replace County map clusters, and save evidence."""

from __future__ import annotations

import runpy
from pathlib import Path

import unreal  # type: ignore[import-not-found]


root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
script_dir = root / "Scripts/unreal"
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
if not unreal.EditorLoadingAndSavingUtils.load_map("/Game/County/Maps/Lvl_CountyDrivingSandbox"):
    raise RuntimeError("Could not load the County Driving Sandbox before replacing foliage")
runpy.run_path(str(script_dir / "import_county_tree_variants.py"))
runpy.run_path(str(script_dir / "replace_county_trees_in_map.py"))
unreal.log("County tree asset import and saved-map replacement completed.")
