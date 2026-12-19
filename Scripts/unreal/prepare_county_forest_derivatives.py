"""Duplicate the selected Fab grass, bush, and rock meshes into County ownership."""

from __future__ import annotations

import json
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SOURCE_ROOT = "/Game/German_Forest/Mesh"
DESTINATION_ROOT = "/Game/County/Environment/Meshes/Foliage"
REPORT_PATH = PROJECT_ROOT / "Saved/CountyWorld/county_forest_derivative_import_result.json"
VARIANTS = tuple(
    {
        "kind": kind,
        "index": index,
        "source": f"{SOURCE_ROOT}/{folder}/SM_{source_prefix}{index}",
        "destination": f"{DESTINATION_ROOT}/SM_CountyForest_{destination_prefix}{index:02d}",
    }
    for kind, folder, source_prefix, destination_prefix in (
        ("grass", "Grass", "Grass", "Grass"),
        ("bush", "Bushes", "Bush", "Bush"),
        ("rock", "Rocks", "Rock", "Rock"),
    )
    for index in range(1, 4)
)


def _mesh_bounds(mesh) -> dict[str, list[float]]:
    bounds = mesh.get_bounding_box()
    low = bounds.get_editor_property("min")
    high = bounds.get_editor_property("max")
    size = [high.x - low.x, high.y - low.y, high.z - low.z]
    if any(value <= 0.0 or value > 2500.0 for value in size):
        raise RuntimeError(f"Unexpected dimensions for {mesh.get_path_name()}: {size}")
    return {
        "min": [low.x, low.y, low.z],
        "max": [high.x, high.y, high.z],
        "size": size,
    }


def _material_paths(mesh) -> list[str]:
    """Read material slots with APIs exposed by UE 5.9's Python wrapper."""
    paths = []
    for index in range(8):
        try:
            material = mesh.get_material(index)
        except Exception:
            break
        if material is None:
            break
        paths.append(str(material.get_path_name()))
    return paths


def main() -> None:
    unreal.EditorPythonScripting.set_keep_python_script_alive(True)
    unreal.EditorAssetLibrary.make_directory(DESTINATION_ROOT)
    results = []
    for variant in VARIANTS:
        source = variant["source"]
        destination = variant["destination"]
        if not unreal.EditorAssetLibrary.does_asset_exist(source):
            raise RuntimeError(f"Missing selected Fab source mesh: {source}")
        if not unreal.EditorAssetLibrary.does_asset_exist(destination):
            if not unreal.EditorAssetLibrary.duplicate_asset(source, destination):
                raise RuntimeError(f"Could not create County-owned foliage derivative: {destination}")
        mesh = unreal.load_asset(destination)
        if mesh is None:
            raise RuntimeError(f"Could not load County foliage derivative: {destination}")
        results.append(
            {
                **variant,
                "source_preserved": True,
                "bounds_cm": _mesh_bounds(mesh),
                "material_slots": _material_paths(mesh),
                "lod_count": int(mesh.get_num_lods()),
            }
        )
    if not unreal.EditorAssetLibrary.save_directory(DESTINATION_ROOT):
        raise RuntimeError(f"Could not save County foliage derivatives under {DESTINATION_ROOT}")
    REPORT_PATH.parent.mkdir(parents=True, exist_ok=True)
    REPORT_PATH.write_text(json.dumps({"meshes": results}, indent=2) + "\n", encoding="utf-8")
    unreal.log(f"Prepared {len(results)} County-owned grass, bush, and rock mesh derivatives.")


main()
