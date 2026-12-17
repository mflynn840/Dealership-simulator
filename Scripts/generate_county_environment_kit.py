"""Build project-owned shoreline and architectural GLBs with Blender 4.5."""

from __future__ import annotations

import math
import sys
from pathlib import Path

import bpy


SCRIPT_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(SCRIPT_DIR))
from county_world_water import load_water_layout  # noqa: E402

OUTPUT = SCRIPT_DIR.parent / "Assets/Source/CountyEnvironment"


def material(name, color, metallic=0.0, roughness=0.5, emissive=0.0):
    asset = bpy.data.materials.new(name)
    asset.use_nodes = True
    shader = asset.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1.0)
    shader.inputs["Metallic"].default_value = metallic
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Emission Color"].default_value = (*color, 1.0)
    shader.inputs["Emission Strength"].default_value = emissive
    return asset


def box(location, dimensions, finish, bevel=0.006):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=location)
    obj = bpy.context.object
    obj.dimensions = dimensions
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if bevel > 0.0:
        rounded = obj.modifiers.new("Manufactured edge", "BEVEL")
        rounded.width = bevel
        rounded.segments = 3
        bpy.ops.object.modifier_apply(modifier=rounded.name)
    obj.data.materials.append(finish)


def cylinder(location, radius, depth, finish):
    bpy.ops.mesh.primitive_cylinder_add(vertices=28, radius=radius, depth=depth, location=location)
    obj = bpy.context.object
    obj.data.materials.append(finish)
    for face in obj.data.polygons:
        face.use_smooth = len(face.vertices) == 4


def export(name):
    bpy.ops.object.select_all(action="SELECT")
    if len(bpy.context.selected_objects) > 1:
        bpy.ops.object.join()
    obj = bpy.context.object
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    obj.name = name
    obj.data.name = name
    bpy.ops.export_scene.gltf(filepath=str(OUTPUT / f"{name}.glb"), export_format="GLB")
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)


def main():
    OUTPUT.mkdir(parents=True, exist_ok=True)
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    bronze = material("Brushed bronze", (0.28, 0.16, 0.07), 0.72, 0.38)
    steel = material("Powder coated steel", (0.043, 0.060, 0.066), 0.42, 0.46)
    diffuser = material("Opal diffuser", (0.97, 0.89, 0.73), roughness=0.24, emissive=1.25)
    oak = material("Smoked oak", (0.23, 0.12, 0.055), roughness=0.68)
    paper = material("Paper", (0.83, 0.79, 0.68), roughness=0.84)
    blue = material("Municipal blue", (0.048, 0.16, 0.27), roughness=0.66)
    iron = material("Deck fasteners", (0.13, 0.14, 0.15), 0.65, 0.50)

    cylinder((0, 0, 0.02), 0.086, 0.04, bronze)
    cylinder((0, 0, -0.135), 0.014, 0.27, bronze)
    cylinder((0, 0, -0.28), 0.20, 0.08, bronze)
    cylinder((0, 0, -0.36), 0.18, 0.10, diffuser)
    cylinder((0, 0, -0.417), 0.188, 0.014, bronze)
    export("SM_CountyPendant")

    box((0, 0, 0), (1.22, 0.31, 0.09), steel)
    for y in (-0.076, 0.076):
        box((0, y, -0.052), (1.16, 0.124, 0.026), diffuser, 0.008)
    for x in (-0.49, 0.49):
        box((x, 0, 0.065), (0.06, 0.15, 0.07), steel)
    export("SM_CountyLinearFixture")

    box((0, 0, 0), (1.12, 0.075, 0.77), oak)
    box((0, -0.045, 0), (1.04, 0.03, 0.69), blue)
    for x, z, width, height in ((-0.32, 0.13, 0.21, 0.29), (0.02, 0.02, 0.24, 0.33), (0.32, 0.13, 0.17, 0.23)):
        box((x, -0.064, z), (width, 0.008, height), paper, 0.002)
    export("SM_CountyNoticeboard")

    for i in range(19):
        x = i * 0.19
        box((x, 0, 0), (0.179, 1.85, 0.055), oak, 0.004)
        for y in (-0.71, 0.71):
            cylinder((x, y, 0.029), 0.012, 0.006, iron)
    for y in (-0.71, 0.71):
        box((1.70, y, -0.13), (3.57, 0.12, 0.23), oak)
        for x in (0.15, 3.30):
            box((x, y, -0.38), (0.16, 0.16, 0.84), oak)
    export("SM_CountyLakeLanding")

    _, basins = load_water_layout()
    for basin in basins:
        count = 192
        vertices = [(0.0, 0.0, 0.0)]
        for index in range(count):
            x, y = basin.shore_xy_m(index * math.tau / count)
            # Tuck the mesh just beneath the shoreline on the landscape grid.
            vertices.append((x * 1.025, -y * 1.025, 0.0))
        faces = [(0, 1 + (index + 1) % count, 1 + index) for index in range(count)]
        mesh = bpy.data.meshes.new(basin.key)
        mesh.from_pydata(vertices, [], faces)
        mesh.update()
        uvs = mesh.uv_layers.new(name="WaterPosition")
        for loop in mesh.loops:
            x, y, _ = mesh.vertices[loop.vertex_index].co
            uvs.data[loop.index].uv = (x * 0.25, y * 0.25)
        obj = bpy.data.objects.new(basin.key, mesh)
        bpy.context.collection.objects.link(obj)
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        export(f"SM_{basin.key}")


main()
