"""Import AAA Character Creator assets into UE 5.9 Content folders.

Imports:
  - Assets/Source/CountyAAAPlayers/Skins/*.png      -> /Game/County/Characters/AAA/Skins/
  - Assets/Source/CountyAAAPlayers/Makeup/*.png     -> /Game/County/Characters/AAA/Makeup/
  - Assets/Source/CountyAAAPlayers/FacialHair/*.png -> /Game/County/Characters/AAA/FacialHair/
  - Assets/Source/CountyAAAPlayers/Garments/*.png   -> /Game/County/Characters/AAA/Garments/
  - Assets/Source/CountyAAAPlayers/Piercings/*.glb  -> /Game/County/Characters/AAA/Piercings/

Run with UnrealEditor-Cmd.exe on the configured Windows UE 5.9 project:
    -ExecutePythonScript=<project>/Scripts/unreal/import_aaa_characters.py
"""

from __future__ import annotations

import json
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
AAA_SOURCE_ROOT = PROJECT_ROOT / "Assets" / "Source" / "CountyAAAPlayers"
REPORT_PATH = PROJECT_ROOT / "Saved" / "CountyCharacters" / "aaa-character-import.json"

TEXTURE_GROUPS = [
    ("Skins", "/Game/County/Characters/AAA/Skins", False),
    ("Makeup", "/Game/County/Characters/AAA/Makeup", True),
    ("FacialHair", "/Game/County/Characters/AAA/FacialHair", True),
    ("Garments", "/Game/County/Characters/AAA/Garments", False),
]

PIERCING_SRC = AAA_SOURCE_ROOT / "Piercings"
PIERCING_DEST = "/Game/County/Characters/AAA/Piercings"


def _import_textures(asset_tools: unreal.AssetTools, folder_name: str, dest_path: str, is_overlay: bool) -> list[str]:
    src_dir = AAA_SOURCE_ROOT / folder_name
    if not src_dir.is_dir():
        unreal.log_warning(f"AAA import source missing: {src_dir}")
        return []

    unreal.EditorAssetLibrary.make_directory(dest_path)
    png_files = sorted(src_dir.glob("*.png"))
    if not png_files:
        unreal.log_warning(f"No PNG textures found in {src_dir}")
        return []

    tasks = []
    for png in png_files:
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(png))
        task.set_editor_property("destination_path", dest_path)
        task.set_editor_property("destination_name", png.stem)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("replace_existing_settings", True)
        task.set_editor_property("save", True)
        tasks.append(task)

    asset_tools.import_asset_tasks(tasks)

    imported_paths: list[str] = []
    for png in png_files:
        obj_path = f"{dest_path}/{png.stem}"
        tex = unreal.load_asset(obj_path)
        if not isinstance(tex, unreal.Texture2D):
            unreal.log_error(f"Failed to import texture: {png} -> {obj_path}")
            continue
        tex.set_editor_property("srgb", True)
        if is_overlay:
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
            tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_CHARACTER)
        else:
            tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_CHARACTER)
        unreal.EditorAssetLibrary.save_asset(obj_path)
        imported_paths.append(obj_path)
    unreal.EditorAssetLibrary.save_directory(dest_path)
    return imported_paths


def _import_piercings(asset_tools: unreal.AssetTools) -> list[str]:
    if not PIERCING_SRC.is_dir():
        unreal.log_warning(f"Piercings source missing: {PIERCING_SRC}")
        return []

    unreal.EditorAssetLibrary.make_directory(PIERCING_DEST)
    glb_files = sorted(PIERCING_SRC.glob("*.glb"))
    if not glb_files:
        unreal.log_warning(f"No GLB piercing meshes found in {PIERCING_SRC}")
        return []

    imported_paths: list[str] = []
    for glb in glb_files:
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(glb))
        task.set_editor_property("destination_path", PIERCING_DEST)
        task.set_editor_property("destination_name", glb.stem)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("replace_existing_settings", True)
        task.set_editor_property("save", True)
        asset_tools.import_asset_tasks([task])

        objects = task.get_objects()
        static_meshes = [obj for obj in objects if isinstance(obj, unreal.StaticMesh)]
        expected_path = f"{PIERCING_DEST}/{glb.stem}"
        expected_obj_path = f"{expected_path}.{glb.stem}"

        if len(static_meshes) == 1 and static_meshes[0].get_path_name() != expected_obj_path:
            if not unreal.EditorAssetLibrary.does_asset_exist(expected_obj_path):
                unreal.EditorAssetLibrary.rename_asset(static_meshes[0].get_path_name(), expected_path)

        mesh = unreal.load_asset(expected_path)
        if not isinstance(mesh, unreal.StaticMesh):
            # Fallback: check if Interchange created a subfolder with matching asset name
            candidates = unreal.EditorAssetLibrary.list_assets(PIERCING_DEST, recursive=True, include_folder=False)
            match = next((c for c in candidates if glb.stem in c and isinstance(unreal.load_asset(c), unreal.StaticMesh)), None)
            if match:
                unreal.log(f"Located Interchange piercing mesh {match} (moving to {expected_path})")
                if not unreal.EditorAssetLibrary.does_asset_exist(expected_obj_path):
                    unreal.EditorAssetLibrary.rename_asset(match, expected_path)
                mesh = unreal.load_asset(expected_path)

        if not isinstance(mesh, unreal.StaticMesh):
            unreal.log_error(
                f"Failed to import piercing mesh {glb}; reported={task.get_editor_property('imported_object_paths')}"
            )
            continue

        unreal.EditorAssetLibrary.save_asset(expected_path)
        imported_paths.append(expected_path)

    unreal.EditorAssetLibrary.save_directory(PIERCING_DEST)
    return imported_paths


def main() -> None:
    if not AAA_SOURCE_ROOT.is_dir():
        raise FileNotFoundError(f"AAA character source root not found: {AAA_SOURCE_ROOT}")

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    report: dict[str, list[str]] = {}

    for folder_name, dest_path, is_overlay in TEXTURE_GROUPS:
        report[folder_name] = _import_textures(asset_tools, folder_name, dest_path, is_overlay)

    report["Piercings"] = _import_piercings(asset_tools)

    REPORT_PATH.parent.mkdir(parents=True, exist_ok=True)
    REPORT_PATH.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    unreal.log(f"COUNTY_AAA_CHARACTER_IMPORT {json.dumps(report)}")


main()
