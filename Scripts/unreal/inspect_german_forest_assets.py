"""Inspect selected Fab grass, rock, and bush meshes plus their package dependencies."""

from __future__ import annotations

import json
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
REPORT_PATH = PROJECT_ROOT / "Saved/CountyWorld/german_forest_asset_dependencies.json"
ASSET_PATHS = tuple(
    f"/Game/German_Forest/Mesh/{folder}/SM_{prefix}{index}"
    for folder, prefix in (("Grass", "Grass"), ("Rocks", "Rock"), ("Bushes", "Bush"))
    for index in range(1, 4)
)


def _package_dependencies(asset_path: str) -> list[str]:
    asset_data = unreal.EditorAssetLibrary.find_asset_data(asset_path)
    if not asset_data.is_valid():
        raise RuntimeError(f"Missing German Forest asset: {asset_path}")
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    options = unreal.AssetRegistryDependencyOptions()
    options.set_editor_property("include_hard_package_references", True)
    options.set_editor_property("include_soft_package_references", True)
    options.set_editor_property("include_searchable_names", True)
    pending = [str(asset_data.package_name)]
    visited = set()
    while pending:
        package_name = pending.pop()
        if package_name in visited:
            continue
        visited.add(package_name)
        dependencies = registry.get_dependencies(unreal.Name(package_name), options)
        pending.extend(
            str(value)
            for value in dependencies
            if str(value).startswith("/Game/German_Forest/") and str(value) not in visited
        )
    visited.discard(str(asset_data.package_name))
    return sorted(visited)


def main() -> None:
    results = []
    for asset_path in ASSET_PATHS:
        mesh = unreal.load_asset(asset_path)
        if mesh is None:
            raise RuntimeError(f"Could not load selected Fab mesh: {asset_path}")
        bounds = mesh.get_bounding_box()
        low = bounds.get_editor_property("min")
        high = bounds.get_editor_property("max")
        results.append(
            {
                "asset": asset_path,
                "bounds_cm": {
                    "min": [low.x, low.y, low.z],
                    "max": [high.x, high.y, high.z],
                    "size": [high.x - low.x, high.y - low.y, high.z - low.z],
                },
                "dependencies": _package_dependencies(asset_path),
            }
        )
    REPORT_PATH.parent.mkdir(parents=True, exist_ok=True)
    REPORT_PATH.write_text(json.dumps({"assets": results}, indent=2) + "\n", encoding="utf-8")
    unreal.log(f"Inspected {len(results)} selected German Forest meshes and direct package dependencies.")


main()
