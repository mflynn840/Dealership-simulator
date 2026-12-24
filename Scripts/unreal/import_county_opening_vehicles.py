"""Import Blender-authored Taxi, Greyhound Coach Bus, and Airliner GLBs in Unreal Editor."""

from __future__ import annotations

import json
from pathlib import Path

import unreal  # type: ignore[import-not-found]


DEST = "/Game/County/Opening/Vehicles"
ASSETS = [
    ("SM_CountyTaxi.glb", "SM_CountyTaxi"),
    ("SM_CountyTaxi_Wheel.glb", "SM_CountyTaxi_Wheel"),
    ("SM_CountyGreyhoundBus.glb", "SM_CountyGreyhoundBus"),
    ("SM_CountyAirliner.glb", "SM_CountyAirliner"),
]


def import_one(source: Path, target_name: str) -> dict:
    if not source.is_file():
        raise RuntimeError(f"Missing GLB source file: {source}")
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(source))
    task.set_editor_property("destination_path", DEST)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    meshes = [obj for obj in task.get_objects() if isinstance(obj, unreal.StaticMesh)]
    if not meshes:
        raise RuntimeError(
            f"No StaticMesh imported from {source}. Objects: {task.get_editor_property('imported_object_paths')}"
        )
    mesh = meshes[0]
    target_path = f"{DEST}/{target_name}"
    target_obj = f"{target_path}.{target_name}"
    if mesh.get_path_name() != target_obj:
        if unreal.EditorAssetLibrary.does_asset_exist(target_path):
            unreal.EditorAssetLibrary.delete_asset(target_path)
        if not unreal.EditorAssetLibrary.rename_asset(mesh.get_path_name(), target_path):
            raise RuntimeError(f"Could not rename {mesh.get_path_name()} to {target_path}")
        mesh = unreal.load_asset(target_path)

    bbox = mesh.get_bounding_box()
    size = bbox.max - bbox.min
    entry = {
        "name": target_name,
        "path": mesh.get_path_name(),
        "min_cm": [round(bbox.min.x, 2), round(bbox.min.y, 2), round(bbox.min.z, 2)],
        "max_cm": [round(bbox.max.x, 2), round(bbox.max.y, 2), round(bbox.max.z, 2)],
        "size_cm": [round(size.x, 2), round(size.y, 2), round(size.z, 2)],
        "materials": mesh.get_num_sections(0),
    }
    unreal.log(f"Imported {target_name}: size_cm={entry['size_cm']} min={entry['min_cm']} max={entry['max_cm']}")
    return entry


def inspect_mesh_bounds(asset_path: str) -> dict | None:
    mesh = unreal.load_asset(asset_path)
    if not isinstance(mesh, unreal.StaticMesh):
        return None
    bbox = mesh.get_bounding_box()
    size = bbox.max - bbox.min
    return {
        "path": asset_path,
        "min_cm": [round(bbox.min.x, 2), round(bbox.min.y, 2), round(bbox.min.z, 2)],
        "max_cm": [round(bbox.max.x, 2), round(bbox.max.y, 2), round(bbox.max.z, 2)],
        "size_cm": [round(size.x, 2), round(size.y, 2), round(size.z, 2)],
    }


def main() -> None:
    project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    src_dir = project / "Assets" / "Source" / "CountyOpeningVehicles"
    report = {"imported": [], "existing_refs": {}}
    for filename, target_name in ASSETS:
        report["imported"].append(import_one(src_dir / filename, target_name))

    # Log exact bounds for SportsCar, wheel, deer, and phone so C++ offsets are exact.
    for ref in [
        "/Game/Vehicles/SportsCar/SM_SportsCar.SM_SportsCar",
        "/Game/Vehicles/SportsCar/SM_SportsCar_Wheel.SM_SportsCar_Wheel",
        "/Game/County/Opening/Wildlife/SM_OpeningWhiteTail.SM_OpeningWhiteTail",
        "/Game/County/Phone/SM_CountyPhone.SM_CountyPhone",
    ]:
        info = inspect_mesh_bounds(ref)
        if info:
            report["existing_refs"][ref] = info
            unreal.log(f"Ref bounds {ref}: {info}")

    unreal.EditorAssetLibrary.save_directory(DEST)
    out = project / "Saved" / "OpeningMap" / "opening_vehicles_import_result.json"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    unreal.log(f"Saved opening vehicle import report to {out}")


if __name__ == "__main__":
    main()
