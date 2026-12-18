"""Generate the original County phone prop with Blender's bundled glTF exporter."""

import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector


def material(name, color, metallic, roughness):
    result = bpy.data.materials.new(name)
    result.diffuse_color = (*color, 1.0)
    result.use_nodes = True
    shader = result.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1.0)
    shader.inputs["Metallic"].default_value = metallic
    shader.inputs["Roughness"].default_value = roughness
    return result


def plate(name, width, length, thickness, radius, center, surface):
    # Rounded footprint with a small bevel on the extrusion edges.
    perimeter = [
        (x + radius * math.cos(angle), y + radius * math.sin(angle))
        for x, y, angle_offset in (
            (width / 2 - radius, length / 2 - radius, 0),
            (-width / 2 + radius, length / 2 - radius, 90),
            (-width / 2 + radius, -length / 2 + radius, 180),
            (width / 2 - radius, -length / 2 + radius, 270),
        )
        for step in range(7)
        for angle in [math.radians(angle_offset + 15 * step)]
    ]
    count = len(perimeter)
    vertices = [(x, y, z) for z in (-thickness / 2, thickness / 2) for x, y in perimeter]
    faces = [tuple(reversed(range(count))), tuple(range(count, count * 2))]
    faces.extend((i, (i + 1) % count, (i + 1) % count + count, i + count) for i in range(count))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.location = center
    obj.data.materials.append(surface)
    bevel = obj.modifiers.new("Edge bevel", "BEVEL")
    bevel.width = min(thickness * 0.2, 0.0006)
    bevel.segments = 3
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.modifier_apply(modifier=bevel.name)
    return obj


def lens(name, radius, depth, center, surface):
    bpy.ops.mesh.primitive_cylinder_add(vertices=28, radius=radius, depth=depth, location=center)
    obj = bpy.context.object
    obj.name = name
    obj.data.materials.append(surface)
    return obj


def main():
    output = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)

    frame = material("CountyPhone_Frame", (0.071, 0.103, 0.108), 0.75, 0.3)
    polymer = material("CountyPhone_Back", (0.037, 0.071, 0.064), 0.12, 0.35)
    bezel = material("CountyPhone_Bezel", (0.009, 0.011, 0.012), 0.2, 0.27)
    glass = material("CountyPhone_Glass", (0.023, 0.041, 0.053), 0.3, 0.14)
    buttons = material("CountyPhone_Controls", (0.18, 0.22, 0.23), 0.8, 0.25)
    optic = material("CountyPhone_Lens", (0.020, 0.028, 0.06), 0.44, 0.1)

    phone = plate("CountyPhone", .074, .154, .0076, .011, (0, 0, 0), frame)
    plate("Back", .072, .152, .0009, .010, (0, 0, -.004), polymer)
    plate("FrontBezel", .072, .152, .0012, .010, (0, 0, .004), bezel)
    plate("Glass", .066, .143, .0006, .008, (0, -.001, .00465), glass)
    plate("Earpiece", .013, .0012, .00045, .00045, (0, .073, .0048), bezel)
    plate("Power", .0016, .019, .002, .00055, (.037, .021, 0), buttons)
    plate("Volume", .0016, .027, .002, .00055, (-.037, .024, 0), buttons)
    plate("CameraIsland", .025, .035, .0018, .005, (-.019, .051, -.005), frame)
    for y in (.043, .058):
        lens("LensRing", .0049, .0015, (-.020, y, -.00615), buttons)
        lens("LensGlass", .0039, .0007, (-.020, y, -.0069), optic)
    lens("SelfieLens", .0016, .0004, (0, .066, .00507), optic)

    bpy.ops.object.select_all(action="SELECT")
    bpy.context.view_layer.objects.active = phone
    bpy.ops.object.join()
    phone.name = "SM_CountyPhone"
    phone.location = Vector((0.0, 0.0, 0.0))
    bpy.ops.export_scene.gltf(filepath=str(output), export_format="GLB", export_yup=True)
    print("County phone dimensions in meters:", tuple(round(dimension, 5) for dimension in phone.dimensions))


if __name__ == "__main__":
    main()
