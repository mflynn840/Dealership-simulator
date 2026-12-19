"""Duplicate the selected leafy Fab trees into County-owned assets."""

from __future__ import annotations

import json
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
DESTINATION_ROOT = "/Game/County/Environment/Trees/Meshes"
RESULT_PATH = PROJECT_ROOT / "Saved/CountyWorld/county_tree_derivative_import_result.json"
VARIANTS = tuple(
    [
        {
            "name": f"Acacia{index:02d}",
            "source": f"/Game/TreesGen02_01/Mesh/Acacia/Acacia{index:02d}",
            "destination": f"{DESTINATION_ROOT}/SM_CountyFabTree_Acacia{index:02d}",
        }
        for index in range(1, 7)
    ]
    + [
        {
            "name": f"JuniperTree{index:02d}",
            "source": f"/Game/TreesGen02_01/Mesh/Juniper/JuniperTree{index:02d}",
            "destination": f"{DESTINATION_ROOT}/SM_CountyFabTree_JuniperTree{index:02d}",
        }
        for index in range(1, 6)
    ]
    + [
        {
            "name": f"PineTree{index:02d}",
            "source": f"/Game/TreesGen02_01/Mesh/Pine/PineTree{index:02d}",
            "destination": f"{DESTINATION_ROOT}/SM_CountyFabTree_PineTree{index:02d}",
        }
        for index in range(1, 6)
    ]
    + [
        {
            "name": f"GermanTree{tree_index}_{size_name}",
            "source": f"/Game/German_Forest/Mesh/Trees/SM_Tree{tree_index}_{size_name}",
            "destination": f"{DESTINATION_ROOT}/SM_CountyGermanForest_Tree{tree_index}_{size_name}",
        }
        for tree_index in range(1, 5)
        for size_name in ("Big", "Mid", "Small")
    ]
)


def main() -> None:
    unreal.EditorPythonScripting.set_keep_python_script_alive(True)
    if not unreal.EditorAssetLibrary.does_directory_exist(DESTINATION_ROOT):
        unreal.EditorAssetLibrary.make_directory(DESTINATION_ROOT)
    results = []
    for variant in VARIANTS:
        name = variant["name"]
        source = variant["source"]
        destination = variant["destination"]
        if not unreal.EditorAssetLibrary.does_asset_exist(source):
            raise RuntimeError(f"Missing Fab source mesh: {source}")
        if not unreal.EditorAssetLibrary.does_asset_exist(destination):
            if not unreal.EditorAssetLibrary.duplicate_asset(source, destination):
                raise RuntimeError(f"Could not create County-owned derivative: {destination}")
        mesh = unreal.load_asset(destination)
        if mesh is None:
            raise RuntimeError(f"Could not load duplicated mesh: {destination}")
        bounds = mesh.get_bounding_box()
        low = bounds.get_editor_property("min")
        high = bounds.get_editor_property("max")
        results.append(
            {
                "source_asset": source,
                "county_derivative": destination,
                "source_preserved": True,
                "bounds_cm": {
                    "min": [low.x, low.y, low.z],
                    "max": [high.x, high.y, high.z],
                },
            }
        )
    unreal.EditorAssetLibrary.save_directory(DESTINATION_ROOT)
    RESULT_PATH.parent.mkdir(parents=True, exist_ok=True)
    RESULT_PATH.write_text(json.dumps({"trees": results}, indent=2) + "\n", encoding="utf-8")
    unreal.log(f"Created {len(results)} County-owned tree mesh derivatives; Fab imports remain unchanged.")


main()
