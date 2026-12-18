"""Import the authored County phone in the Windows Unreal Editor."""

from pathlib import Path
import unreal

project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
source = project / "Assets" / "Source" / "Phone" / "SM_CountyPhone.glb"
task = unreal.AssetImportTask()
task.set_editor_property("filename", str(source))
task.set_editor_property("destination_path", "/Game/County/Phone")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", True)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
objects = task.get_objects()
meshes = [asset for asset in objects if isinstance(asset, unreal.StaticMesh)]
if len(meshes) != 1:
    raise RuntimeError(f"Expected one phone static mesh, received {task.get_editor_property('imported_object_paths')}")
mesh = meshes[0]
target = "/Game/County/Phone/SM_CountyPhone"
target_object = target + ".SM_CountyPhone"
if mesh.get_path_name() != target_object:
    if unreal.EditorAssetLibrary.does_asset_exist(target_object):
        raise RuntimeError(f"Unexpected second mesh {mesh.get_path_name()} while {target} already exists")
    if not unreal.EditorAssetLibrary.rename_asset(mesh.get_path_name(), target):
        raise RuntimeError(f"Could not move {mesh.get_path_name()} to {target}")
    mesh = unreal.load_asset(target)
unreal.EditorAssetLibrary.save_directory("/Game/County/Phone")
unreal.log(f"County phone mesh {mesh.get_path_name()} size in cm {mesh.get_bounding_box().get_editor_property('max') - mesh.get_bounding_box().get_editor_property('min')}")
