#!/usr/bin/env python3
"""Build Unreal-friendly weapon meshes while preserving the licensed source maps.

Run with:
  /home/michael/.local/opt/blender-4.5.17/blender --background --python Scripts/unreal/prepare_weapon_visuals.py

The imported FBX assets store their long axis on local +Y. County firearm
definitions aim along +X, so this script rotates those source meshes before
export. Poly Haven's service pistol is a display scene with two variants; the
runtime derivative keeps only the wood-grip variant and its attached parts.
"""

from __future__ import annotations

import math
from pathlib import Path

import bpy
from mathutils import Matrix, Vector


PROJECT_ROOT = Path(__file__).resolve().parents[2]
CLASSIC = PROJECT_ROOT / "Content/ThirdParty/WeaponSources/ClassicWeaponsPack_v1.5"
POLYHAVEN = PROJECT_ROOT / "Content/ThirdParty/WeaponSources/PolyHaven_ServicePistol_4K"
SHOTGUN_SOURCE = PROJECT_ROOT / "Content/County/Combat/WeaponSkins/Source/SM_PumpShotgun_UE_Compatible.glb"
OUTPUT = PROJECT_ROOT / "Content/County/Combat/WeaponSkins/Source/UECompatible"


def clear_scene() -> None:
    bpy.ops.wm.read_factory_settings(use_empty=True)


def mesh_objects() -> list[bpy.types.Object]:
    return [obj for obj in bpy.context.scene.objects if obj.type == "MESH"]


def load_texture(path: Path, non_color: bool = False) -> bpy.types.Image:
    image = bpy.data.images.load(str(path), check_existing=True)
    if non_color:
        image.colorspace_settings.name = "Non-Color"
    return image


def texture_node(material: bpy.types.Material, image: bpy.types.Image) -> bpy.types.Node:
    node = material.node_tree.nodes.new("ShaderNodeTexImage")
    node.image = image
    node.interpolation = "Linear"
    node.extension = "REPEAT"
    return node


def create_classic_pbr_material(
    name: str,
    color_path: Path,
    normal_path: Path,
    roughness_path: Path,
    metal_path: Path | None = None,
    ao_path: Path | None = None,
    packed_rmao_path: Path | None = None,
) -> bpy.types.Material:
    material = bpy.data.materials.new(name)
    material.use_nodes = True
    nodes = material.node_tree.nodes
    links = material.node_tree.links
    nodes.clear()

    output = nodes.new("ShaderNodeOutputMaterial")
    shader = nodes.new("ShaderNodeBsdfPrincipled")
    links.new(shader.outputs["BSDF"], output.inputs["Surface"])

    color_tex = texture_node(material, load_texture(color_path))
    if ao_path:
        ao_tex = texture_node(material, load_texture(ao_path, non_color=True))
        multiply = nodes.new("ShaderNodeMixRGB")
        multiply.blend_type = "MULTIPLY"
        multiply.inputs[0].default_value = 1.0
        links.new(color_tex.outputs["Color"], multiply.inputs[1])
        links.new(ao_tex.outputs["Color"], multiply.inputs[2])
        links.new(multiply.outputs["Color"], shader.inputs["Base Color"])
    else:
        links.new(color_tex.outputs["Color"], shader.inputs["Base Color"])

    normal_tex = texture_node(material, load_texture(normal_path, non_color=True))
    normal_map = nodes.new("ShaderNodeNormalMap")
    normal_map.space = "TANGENT"
    links.new(normal_tex.outputs["Color"], normal_map.inputs["Color"])
    links.new(normal_map.outputs["Normal"], shader.inputs["Normal"])

    roughness_tex = texture_node(material, load_texture(roughness_path, non_color=True))
    links.new(roughness_tex.outputs["Color"], shader.inputs["Roughness"])
    if metal_path:
        metal_tex = texture_node(material, load_texture(metal_path, non_color=True))
        links.new(metal_tex.outputs["Color"], shader.inputs["Metallic"])
    elif packed_rmao_path:
        packed_tex = texture_node(material, load_texture(packed_rmao_path, non_color=True))
        separate = nodes.new("ShaderNodeSeparateRGB")
        links.new(packed_tex.outputs["Color"], separate.inputs["Image"])
        links.new(separate.outputs["G"], shader.inputs["Metallic"])

    shader.inputs["IOR"].default_value = 1.48
    return material


def assign_material(material: bpy.types.Material, objects: list[bpy.types.Object]) -> None:
    for obj in objects:
        obj.data.materials.clear()
        obj.data.materials.append(material)


def rotate_long_axis_to_x(objects: list[bpy.types.Object]) -> None:
    corners = [obj.matrix_world @ Vector(corner) for obj in objects for corner in obj.bound_box]
    extents = [max(p[axis] for p in corners) - min(p[axis] for p in corners) for axis in range(3)]
    if extents[1] > extents[0]:
        # The imported FBX/glTF scene uses +Y for the barrel. Bake parent,
        # scale and rotation transforms before rotating +90 degrees; the
        # source's local forward is -Y, so this puts the muzzle on +X.
        rotate = Matrix.Rotation(math.pi / 2.0, 4, "Z")
    else:
        rotate = Matrix.Identity(4)
    for obj in objects:
        obj.data = obj.data.copy()
        obj.data.transform(rotate @ obj.matrix_world)
        obj.parent = None
        obj.matrix_world = Matrix.Identity(4)


def export_glb(path: Path, objects: list[bpy.types.Object]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    result = bpy.ops.export_scene.gltf(
        filepath=str(path),
        export_format="GLB",
        use_selection=True,
        export_apply=True,
        export_texcoords=True,
        export_normals=True,
        export_materials="EXPORT",
        export_image_format="AUTO",
        export_cameras=False,
        export_lights=False,
    )
    if "FINISHED" not in result or not path.is_file():
        raise RuntimeError(f"Failed to export {path}")
    print(f"EXPORTED {path.relative_to(PROJECT_ROOT)} ({path.stat().st_size} bytes)")
    corners = [obj.matrix_world @ Vector(corner) for obj in objects for corner in obj.bound_box]
    bounds = tuple(
        (round(min(point[axis] for point in corners), 3), round(max(point[axis] for point in corners), 3))
        for axis in range(3)
    )
    print("BOUNDS_METERS", path.stem, bounds)


def export_pistol() -> None:
    clear_scene()
    source = POLYHAVEN / "service_pistol_4k.gltf"
    bpy.ops.import_scene.gltf(filepath=str(source))
    wanted = {
        "service_pistol_pistol_a",
        "service_pistol_slide_a",
        "service_pistol_hammer_a",
        "service_pistol_trigger_a",
    }
    objects = [obj for obj in mesh_objects() if obj.name in wanted]
    missing = wanted - {obj.name for obj in objects}
    if missing:
        raise RuntimeError(f"Poly Haven pistol parts are missing: {sorted(missing)}")
    # Keep the source's 4K worn metal / wood PBR material. The detachable
    # magazines and second grip variant are presentation-only parts in its source scene.
    export_glb(OUTPUT / "SM_ServicePistol_Wood_4K.glb", objects)


def export_classic(
    folder: str,
    source_name: str,
    output_name: str,
    color_name: str,
    normal_name: str,
    roughness_name: str,
    metal_name: str | None = None,
    ao_name: str | None = None,
    packed_rmao_name: str | None = None,
) -> None:
    clear_scene()
    model_folder = CLASSIC / folder
    bpy.ops.import_scene.fbx(filepath=str(model_folder / source_name))
    objects = mesh_objects()
    if not objects:
        raise RuntimeError(f"No mesh objects imported from {source_name}")
    material = create_classic_pbr_material(
        f"M_{output_name.removeprefix('SM_')}_PBR",
        model_folder / color_name,
        model_folder / normal_name,
        model_folder / roughness_name,
        model_folder / metal_name if metal_name else None,
        model_folder / ao_name if ao_name else None,
        model_folder / packed_rmao_name if packed_rmao_name else None,
    )
    assign_material(material, objects)
    rotate_long_axis_to_x(objects)
    export_glb(OUTPUT / f"{output_name}.glb", objects)


def export_shotgun() -> None:
    clear_scene()
    bpy.ops.import_scene.gltf(filepath=str(SHOTGUN_SOURCE))
    objects = mesh_objects()
    if not objects:
        raise RuntimeError("No shotgun mesh objects imported")
    rotate_long_axis_to_x(objects)
    export_glb(OUTPUT / "SM_PumpShotgun_PBR.glb", objects)


def main() -> None:
    OUTPUT.mkdir(parents=True, exist_ok=True)
    export_pistol()
    export_shotgun()
    export_classic(
        "AK47", "SKM_AK47.fbx", "SM_AK47_PBR",
        "T_AK47_01_C_02.png", "T_AK47_01_N.png", "T_AK47_01_R.png",
        "T_AK47_01_M.png", "T_AK47_01_AO.png",
    )
    export_classic(
        "M700", "SKM_M700_01.fbx", "SM_M700_PBR",
        "T_M700_01_C.png", "T_M700_01_N.png", "T_M700_01_R.png",
        "T_M700_01_M.png", "T_M700_01_AO.png",
    )
    export_classic(
        "MP5", "SKM_MP5.fbx", "SM_MP5_PBR",
        "T_MP5_C.png", "T_MP5_N.png", "T_MP5_R2.png",
        packed_rmao_name="T_MP5_RMAO.png",
    )


if __name__ == "__main__":
    main()
