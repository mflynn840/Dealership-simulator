"""Import generated smartphone app icons and shop/vehicle/property thumbnails into UE 5.9.

Run in Unreal Editor Python:
  UnrealEditor-Cmd.exe <Project>.uproject -run=pythonscript -script=Scripts/unreal/import_phone_and_shop_assets.py

Sources:
  Assets/Source/CountyPhoneIcons/*.png      -> /Game/County/Phone/Icons/T_Icon_<App>
  Assets/Source/CountyShopThumbnails/*.png  -> /Game/County/Phone/Thumbs/T_Thumb_<Key>

Texture settings applied to every imported UTexture2D:
  - lod_group = TEXTUREGROUP_UI
  - srgb = True
  - address_x / address_y = TA_CLAMP
  - never_stream = True
  - mip_gen_settings = TMGS_NO_MIPMAPS
"""

from pathlib import Path
import unreal


def import_png_folder(source_dir: Path, dest_path: str) -> int:
    if not source_dir.exists():
        unreal.log_warning(f"Source directory missing, skipping: {source_dir}")
        return 0

    pngs = sorted(source_dir.glob("*.png"))
    if not pngs:
        unreal.log_warning(f"No PNG files found in: {source_dir}")
        return 0

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    tasks = []
    for png in pngs:
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(png))
        task.set_editor_property("destination_path", dest_path)
        task.set_editor_property("destination_name", png.stem)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", False)
        tasks.append(task)

    asset_tools.import_asset_tasks(tasks)

    imported_count = 0
    for task in tasks:
        asset_name = task.get_editor_property("destination_name")
        object_path = f"{dest_path}/{asset_name}.{asset_name}"
        tex = unreal.load_asset(object_path)
        if not isinstance(tex, unreal.Texture2D):
            unreal.log_warning(f"Expected UTexture2D at {object_path}, got {type(tex)}")
            continue
        tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        tex.set_editor_property("srgb", True)
        tex.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
        tex.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
        tex.set_editor_property("never_stream", True)
        tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        tex.modify(True)
        unreal.EditorAssetLibrary.save_loaded_asset(tex, only_if_is_dirty=False)
        imported_count += 1

    unreal.EditorAssetLibrary.save_directory(dest_path)
    unreal.log(f"Imported & configured {imported_count}/{len(pngs)} UI textures into {dest_path}")
    return imported_count


def main() -> None:
    project_dir = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
    icons_dir = project_dir / "Assets" / "Source" / "CountyPhoneIcons"
    thumbs_dir = project_dir / "Assets" / "Source" / "CountyShopThumbnails"

    n_icons = import_png_folder(icons_dir, "/Game/County/Phone/Icons")
    n_thumbs = import_png_folder(thumbs_dir, "/Game/County/Phone/Thumbs")
    unreal.log(f"County Phone UI asset import complete: {n_icons} icons, {n_thumbs} thumbnails.")


if __name__ == "__main__":
    main()
