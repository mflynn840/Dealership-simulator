"""Import ten upright green CC0 trees and their masked atlas materials in UE 5.9."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SOURCE_ROOT = PROJECT_ROOT / "Assets/Source/CountyTrees/Retro3D_CC0"
MESH_FOLDER = "/Game/County/Environment/Meshes/OptimizedFoliage"
TEXTURE_FOLDER = f"{MESH_FOLDER}/Textures"
MATERIAL_FOLDER = "/Game/County/Environment/Materials/CountyTrees"
MASTER_MATERIAL_PATH = f"{MATERIAL_FOLDER}/M_CountyTreeMasked"
VARIANTS = ("02", "04", "07", "09", "10", "11", "16", "19", "21", "23")
RESULT_PATH = PROJECT_ROOT / "Saved/CountyWorld/county_tree_import_result.json"


def _ensure_folder(path: str) -> None:
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        raise RuntimeError(f"Could not create Content Browser directory: {path}")


def _asset_tools():
    return unreal.AssetToolsHelpers.get_asset_tools()


def _import_asset(filename: Path, folder: str, name: str, *, mesh: bool = False):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(filename))
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("replace_existing_settings", True)
    task.set_editor_property("save", True)
    if mesh:
        options = unreal.FbxImportUI()
        options.set_editor_property("import_mesh", True)
        options.set_editor_property("import_as_skeletal", False)
        options.set_editor_property("import_materials", False)
        options.set_editor_property("import_textures", False)
        options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
        static_data = options.get_editor_property("static_mesh_import_data")
        static_data.set_editor_property("import_uniform_scale", 1.0)
        static_data.set_editor_property("combine_meshes", True)
        task.set_editor_property("options", options)
    _asset_tools().import_asset_tasks([task])
    asset = unreal.load_asset(f"{folder}/{name}")
    if asset is None:
        imported = task.get_editor_property("imported_object_paths")
        raise RuntimeError(f"Could not import {filename.name}; imported objects were {imported}")
    return asset


def _create_master_material():
    material = unreal.load_asset(MASTER_MATERIAL_PATH)
    if material is None:
        material = _asset_tools().create_asset(
            "M_CountyTreeMasked", MATERIAL_FOLDER, unreal.Material, unreal.MaterialFactoryNew()
        )
    if material is None:
        raise RuntimeError("Could not create M_CountyTreeMasked")
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    material.set_editor_property("two_sided", True)
    material.set_editor_property("opacity_mask_clip_value", 0.35)

    graph = unreal.MaterialEditingLibrary
    expressions = graph.get_material_expressions(material)
    atlas_parameter = next(
        (
            expression
            for expression in expressions
            if isinstance(expression, unreal.MaterialExpressionTextureSampleParameter2D)
            and str(expression.get_editor_property("parameter_name")) == "TreeAtlas"
        ),
        None,
    )
    if atlas_parameter is None:
        atlas_parameter = graph.create_material_expression(
            material, unreal.MaterialExpressionTextureSampleParameter2D, -400, 0
        )
        atlas_parameter.set_editor_property("parameter_name", unreal.Name("TreeAtlas"))
        if not graph.connect_material_property(
            atlas_parameter, "RGB", unreal.MaterialProperty.MP_BASE_COLOR
        ):
            raise RuntimeError("Could not connect the tree atlas color")
        if not graph.connect_material_property(
            atlas_parameter, "A", unreal.MaterialProperty.MP_OPACITY_MASK
        ):
            raise RuntimeError("Could not connect the tree atlas alpha mask")
    errors = graph.recompile_material(material)
    if errors:
        raise RuntimeError(f"Tree master material compilation failed: {errors}")
    if not unreal.EditorAssetLibrary.save_asset(MASTER_MATERIAL_PATH):
        raise RuntimeError("Could not save the tree master material")
    return material


def _variant_material(master, texture, index: int):
    path = f"{MATERIAL_FOLDER}/M_CountyTree_{index + 1:02d}"
    material = unreal.load_asset(path)
    if material is None:
        material = _asset_tools().create_asset(
            f"M_CountyTree_{index + 1:02d}",
            MATERIAL_FOLDER,
            unreal.MaterialInstanceConstant,
            unreal.MaterialInstanceConstantFactoryNew(),
        )
    if material is None:
        raise RuntimeError(f"Could not create tree material instance {path}")
    unreal.MaterialEditingLibrary.set_material_instance_parent(material, master)
    unreal.MaterialEditingLibrary.set_material_instance_texture_parameter_value(
        material, "TreeAtlas", texture
    )
    if not unreal.EditorAssetLibrary.save_asset(path):
        raise RuntimeError(f"Could not save tree material instance {path}")
    return material


def _assign_mesh_material(mesh, material, label: str) -> None:
    slots = list(mesh.get_editor_property("static_materials"))
    if not slots:
        raise RuntimeError(f"Imported mesh has no material slot: {label}")
    for slot in slots:
        slot.set_editor_property("material_interface", material)
    mesh.set_editor_property("static_materials", slots)
    if not unreal.EditorAssetLibrary.save_asset(mesh.get_path_name()):
        raise RuntimeError(f"Could not save material assignment for {label}")


def _sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> None:
    unreal.EditorPythonScripting.set_keep_python_script_alive(True)
    for folder in (MESH_FOLDER, TEXTURE_FOLDER, MATERIAL_FOLDER):
        _ensure_folder(folder)
    master = _create_master_material()
    results = []
    for index, source_id in enumerate(VARIANTS):
        source_mesh = SOURCE_ROOT / "Models" / f"tree{source_id}.fbx"
        source_texture = SOURCE_ROOT / "Textures" / f"tree{source_id}.png"
        if not source_mesh.is_file() or not source_texture.is_file():
            raise RuntimeError(f"Missing source pair for CC0 tree {source_id}")
        mesh = _import_asset(
            source_mesh, MESH_FOLDER, f"SM_CountyTree_{index + 1:02d}", mesh=True
        )
        texture = _import_asset(
            source_texture,
            TEXTURE_FOLDER,
            f"T_CountyTree_{index + 1:02d}",
        )
        texture.set_editor_property("srgb", True)
        material = _variant_material(master, texture, index)
        _assign_mesh_material(mesh, material, f"tree{source_id}")
        bounds = mesh.get_bounding_box()
        low = bounds.get_editor_property("min")
        high = bounds.get_editor_property("max")
        size = (high.x - low.x, high.y - low.y, high.z - low.z)
        horizontal = max(size[0], size[1])
        center = ((high.x + low.x) * 0.5, (high.y + low.y) * 0.5)
        if not (300.0 <= size[2] <= 3000.0 and size[2] >= 0.75 * horizontal):
            raise RuntimeError(
                f"Tree {source_id} is not upright or has implausible UE bounds (cm): {size}"
            )
        if abs(low.z) > 5.0 or max(abs(center[0]), abs(center[1])) > horizontal * 0.12:
            raise RuntimeError(
                f"Tree {source_id} needs pivot correction before placement: min={low}, size={size}"
            )
        results.append(
            {
                "variant_index": index,
                "source_id": source_id,
                "mesh": mesh.get_path_name(),
                "texture": texture.get_path_name(),
                "material": material.get_path_name(),
                "bounds_cm": {"min": [low.x, low.y, low.z], "max": [high.x, high.y, high.z]},
                "source_sha256": {
                    "fbx": _sha256(source_mesh),
                    "png": _sha256(source_texture),
                },
            }
        )
    unreal.EditorAssetLibrary.save_directory(MESH_FOLDER)
    unreal.EditorAssetLibrary.save_directory(TEXTURE_FOLDER)
    unreal.EditorAssetLibrary.save_directory(MATERIAL_FOLDER)
    RESULT_PATH.parent.mkdir(parents=True, exist_ok=True)
    RESULT_PATH.write_text(json.dumps({"trees": results}, indent=2) + "\n", encoding="utf-8")
    unreal.log(f"Imported and validated {len(results)} upright green County tree variants.")


main()
