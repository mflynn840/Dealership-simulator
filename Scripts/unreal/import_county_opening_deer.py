"""Import the CC0 opening deer into the County-owned cinematic folder.

Run with UnrealEditor-Cmd.exe on the configured Windows UE 5.9 project:
    -ExecutePythonScript=<project>/Scripts/unreal/import_county_opening_deer.py
"""

from __future__ import annotations

import hashlib
import json
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SOURCE = PROJECT_ROOT / "Assets/Source/CountyDeer/deer-light.fbx"
DESTINATION = "/Game/County/Opening/Wildlife"
ASSET_NAME = "SM_OpeningWhiteTail"
REPORT = PROJECT_ROOT / "Saved/CountyOpening/deer-import.json"


def main() -> None:
    if not SOURCE.is_file():
        raise FileNotFoundError(SOURCE)

    unreal.EditorAssetLibrary.make_directory(DESTINATION)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(SOURCE))
    task.set_editor_property("destination_path", DESTINATION)
    task.set_editor_property("destination_name", ASSET_NAME)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("replace_existing_settings", True)
    task.set_editor_property("save", True)

    options = unreal.FbxImportUI()
    options.set_editor_property("import_mesh", True)
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("import_materials", True)
    options.set_editor_property("import_textures", True)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    options.set_editor_property("automated_import_should_detect_type", False)
    static_data = options.get_editor_property("static_mesh_import_data")
    static_data.set_editor_property("import_uniform_scale", 1.0)
    static_data.set_editor_property("combine_meshes", True)
    task.set_editor_property("options", options)

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    path = f"{DESTINATION}/{ASSET_NAME}"
    mesh = unreal.load_asset(path)
    if mesh is None:
        imported = task.get_editor_property("imported_object_paths")
        raise RuntimeError(f"Deer import failed; Unreal reported {imported}")

    bounds = mesh.get_bounds()
    extents = bounds.box_extent
    if not 140.0 <= float(extents.z) * 2.0 <= 200.0:
        raise RuntimeError(
            f"Unexpected imported deer height: {float(extents.z) * 2.0:.1f} cm; expected about 170 cm"
        )

    if not unreal.EditorAssetLibrary.save_asset(path):
        raise RuntimeError(f"Could not save imported deer asset: {path}")

    result = {
        "asset": path,
        "source": str(SOURCE.relative_to(PROJECT_ROOT)),
        "source_sha256": hashlib.sha256(SOURCE.read_bytes()).hexdigest(),
        "bounds_cm": {
            "x": round(float(extents.x) * 2.0, 2),
            "y": round(float(extents.y) * 2.0, 2),
            "z": round(float(extents.z) * 2.0, 2),
        },
        "materials": len(mesh.get_editor_property("static_materials")),
    }
    REPORT.parent.mkdir(parents=True, exist_ok=True)
    REPORT.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    unreal.log(f"COUNTY_OPENING_DEER_IMPORT {json.dumps(result)}")


main()
