"""Import and bind the CC0 Poly Haven leafy-grass PBR textures.

Run inside the UE 5.9 editor before generating or reimporting county terrain.
"""

from __future__ import annotations

from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(__file__).resolve().parents[2]
SOURCE_FOLDER = PROJECT_ROOT / "Assets/Source/AmbientCG/Grass005"
TEXTURE_FOLDER = "/Game/County/Environment/Materials/Textures"
MATERIAL_PATH = "/Game/County/Environment/Materials/M_CountyLandscape.M_CountyLandscape"
MAPPING_SCALE = 0.0015


def _import_texture(asset_tools: unreal.AssetTools, filename: str, asset_name: str) -> unreal.Texture2D:
    source = SOURCE_FOLDER / filename
    if not source.is_file():
        raise RuntimeError(f"Missing licensed Poly Haven texture source: {source}")
    task = unreal.AssetImportTask()
    task.filename = str(source)
    task.destination_path = TEXTURE_FOLDER
    task.destination_name = asset_name
    task.automated = True
    task.replace_existing = True
    task.replace_existing_settings = True
    task.save = True
    asset_tools.import_asset_tasks([task])
    asset = unreal.load_asset(f"{TEXTURE_FOLDER}/{asset_name}")
    if asset is None:
        raise RuntimeError(f"Could not import texture {filename} as {asset_name}")
    return asset


def main() -> None:
    material = unreal.load_asset(MATERIAL_PATH)
    if material is None:
        raise RuntimeError(
            f"The reviewed county Landscape material is missing: {MATERIAL_PATH}. "
            "Copy the UE-authored asset into this project's Content folder first."
        )

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    textures = {
        "CountyGrassDiffuse": _import_texture(asset_tools, "Grass005_2K-JPG_Color.jpg", "T_CountyGrass_Diffuse"),
        "CountyGrassNormal": _import_texture(asset_tools, "Grass005_2K-JPG_NormalDX.jpg", "T_CountyGrass_Normal_DX"),
        "CountyGrassRoughness": _import_texture(asset_tools, "Grass005_2K-JPG_Roughness.jpg", "T_CountyGrass_Roughness"),
    }
    textures["CountyGrassNormal"].set_editor_property("srgb", False)
    textures["CountyGrassNormal"].set_editor_property(
        "compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP
    )
    textures["CountyGrassRoughness"].set_editor_property("srgb", False)

    found: set[str] = set()
    coords_found = False
    for expression in unreal.MaterialEditingLibrary.get_material_expressions(material):
        if isinstance(expression, unreal.MaterialExpressionTextureSampleParameter2D):
            parameter = str(expression.get_editor_property("parameter_name"))
            if parameter in textures:
                expression.set_editor_property("texture", textures[parameter])
                if parameter == "CountyGrassNormal":
                    expression.set_editor_property(
                        "sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
                    )
                found.add(parameter)
        elif isinstance(expression, unreal.MaterialExpressionLandscapeLayerCoords):
            expression.set_editor_property("mapping_scale", MAPPING_SCALE)
            coords_found = True

    if found != set(textures):
        raise RuntimeError(f"Landscape texture parameter mismatch. Found {sorted(found)}")
    if not coords_found:
        raise RuntimeError("M_CountyLandscape is missing its LandscapeLayerCoords expression")
    compile_errors = unreal.MaterialEditingLibrary.recompile_material(material)
    if compile_errors:
        raise RuntimeError(f"M_CountyLandscape compile errors: {compile_errors}")
    for asset in [*textures.values(), material]:
        if not unreal.EditorAssetLibrary.save_asset(asset.get_path_name()):
            raise RuntimeError(f"Could not save county landscape asset {asset.get_path_name()}")
    unreal.log(
        "County landscape material updated with 2K ambientCG Grass 005 CC0 color, DX normal, "
        f"and roughness maps at mapping scale {MAPPING_SCALE}."
    )


main()
