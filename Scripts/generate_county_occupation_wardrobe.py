#!/usr/bin/env python3
"""Build rigged occupation garment variants from the checked-in CC0 MakeHuman meshes.

Run with `python3 Scripts/generate_county_occupation_wardrobe.py`. The script
creates its authored texture source maps, then invokes the locally installed
Blender build tool to make glTF skeletal meshes. All added vertices inherit the
nearest garment/body triangle's weights and shape-key deltas before export.
"""

from __future__ import annotations

import os
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
BLENDER_CANDIDATES = [
    Path(os.environ.get("BLENDER_BINARY", "")) if os.environ.get("BLENDER_BINARY") else None,
    Path.home() / ".local/opt/blender-4.5.17/blender",
    Path.home() / "AI/LocalLLM/tools/blender-4.2.5-linux-x64/blender",
]


def locate_blender() -> Path:
    for path in BLENDER_CANDIDATES:
        if path and path.is_file() and os.access(path, os.X_OK):
            return path
    raise SystemExit("Blender was not found. Set BLENDER_BINARY to a local Blender executable.")


try:
    import bpy  # type: ignore
    from mathutils import Vector  # type: ignore
except ImportError:
    from generate_county_occupation_textures import main as generate_textures

    generate_textures()
    command = [str(locate_blender()), "-b", "--python", str(Path(__file__).resolve())]
    result = subprocess.run(command, cwd=ROOT, check=False, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True)
    print(result.stdout, end="")
    if result.returncode:
        raise SystemExit(result.returncode)
    if "Occupation wardrobe source meshes generated." not in result.stdout:
        raise SystemExit("Blender did not complete the occupation wardrobe generation script")
    from prepare_character_assets import prepare_occupation_wardrobe_glb

    wardrobe = ROOT / "Content/County/Characters/MakeHuman/ImportSources/CountyWardrobe"
    reports = [prepare_occupation_wardrobe_glb(path) for path in sorted(wardrobe.glob("SK_County*.glb"))]
    if len(reports) != 4:
        raise SystemExit(f"Expected four generated occupation garments, prepared {len(reports)}")
    print("Prepared complete Unreal-compatible morph catalogs:")
    for report in reports:
        print(report)
    raise SystemExit(0)


SOURCE = ROOT / "Content/County/Characters/MakeHuman/ImportSources"
WARDROBE = SOURCE / "CountyWardrobe"
TEXTURES = WARDROBE / "Textures"
INPUTS = {
    "police": SOURCE / "SK_CountyHumanShirt.glb",
    "paramedic": SOURCE / "SK_CountyHumanPolo.glb",
    "judge": SOURCE / "SK_CountyHumanJacket.glb",
    "criminal": SOURCE / "SK_CountyHumanHoodie.glb",
    "wool_pants": SOURCE / "SK_CountyHumanWoolPants.glb",
}


def reset_and_import(path: Path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(path))
    meshes = [obj for obj in bpy.context.scene.objects if obj.type == "MESH" and obj.name != "Icosphere"]
    if len(meshes) != 1:
        raise RuntimeError(f"Expected one skinned garment mesh in {path.name}; got {[obj.name for obj in meshes]}")
    garment = meshes[0]
    armature = next((modifier.object for modifier in garment.modifiers if modifier.type == "ARMATURE"), None)
    if armature is None:
        armature = next((obj for obj in bpy.context.scene.objects if obj.type == "ARMATURE"), None)
    if armature is None:
        raise RuntimeError(f"No armature in {path.name}")
    garment.data.calc_loop_triangles()
    return garment, armature


def material_from_texture(name: str, texture_name: str, metallic: float = 0.0, roughness: float = 0.78):
    texture_path = TEXTURES / texture_name
    image = bpy.data.images.load(str(texture_path), check_existing=False)
    image.file_format = "PNG"
    image.pack()
    material = bpy.data.materials.new(name)
    material.use_nodes = True
    nodes = material.node_tree.nodes
    nodes.clear()
    output = nodes.new("ShaderNodeOutputMaterial")
    shader = nodes.new("ShaderNodeBsdfPrincipled")
    tex = nodes.new("ShaderNodeTexImage")
    tex.image = image
    shader.inputs["Metallic"].default_value = metallic
    shader.inputs["Roughness"].default_value = roughness
    material.node_tree.links.new(tex.outputs["Color"], shader.inputs["Base Color"])
    material.node_tree.links.new(shader.outputs["BSDF"], output.inputs["Surface"])
    return material


def barycentric(point, a, b, c):
    v0, v1, v2 = b - a, c - a, point - a
    d00, d01, d11 = v0.dot(v0), v0.dot(v1), v1.dot(v1)
    d20, d21 = v2.dot(v0), v2.dot(v1)
    denominator = d00 * d11 - d01 * d01
    if abs(denominator) < 1.0e-12:
        return (1.0, 0.0, 0.0)
    v = (d11 * d20 - d01 * d21) / denominator
    w = (d00 * d21 - d01 * d20) / denominator
    return (1.0 - v - w, v, w)


def hit_sample(source, x: float, z: float, side: str, y_origin: float | None = None):
    origin_y = (-0.9 if side == "front" else 0.9) if y_origin is None else y_origin
    direction = Vector((0.0, 1.0 if side == "front" else -1.0, 0.0))
    hit = False
    location = normal = None
    face_index = -1
    for correction in (0.0, -0.006, 0.006, -0.012, 0.012, -0.020, 0.020):
        hit, location, normal, face_index = source.ray_cast(Vector((x + correction, origin_y, z)), direction, distance=2.0)
        if hit:
            break
    if not hit:
        return None
    polygon = source.data.polygons[face_index]
    if len(polygon.vertices) < 3:
        return None
    indices = tuple(polygon.vertices[:3])
    basis = source.data.shape_keys.key_blocks["Basis"].data if source.data.shape_keys else None
    points = tuple(basis[index].co.copy() if basis else source.data.vertices[index].co.copy() for index in indices)
    weights = barycentric(location, *points)
    normal.normalize()
    if normal.dot(direction) > 0.0:
        normal.negate()
    return location.copy(), normal.copy(), indices, weights


def create_projected_mesh(
    name: str,
    source,
    target_armature,
    panels: list[dict],
    material,
    material_slot: int,
):
    """Create skinned/morphable surface patches sampled directly from a garment/body."""
    vertices = []
    faces = []
    face_uvs = []
    face_samples = []
    vertex_samples = []
    vertex_normals = []
    group_names = [group.name for group in source.vertex_groups]

    for panel in panels:
        cols = panel.get("cols", 12)
        rows = panel.get("rows", 14)
        panel_start = len(vertices)
        for row in range(rows + 1):
            v = row / rows
            z = panel["top"] + (panel["bottom"] - panel["top"]) * v
            for col in range(cols + 1):
                u = col / cols
                x = panel["left"](v, u) if callable(panel.get("left")) else panel["left"] + (panel["right"] - panel["left"]) * u
                sample = hit_sample(source, x, z, panel.get("side", "front"))
                if sample is None:
                    # A narrow overlap at the hip and knee hides isolated projection misses.
                    sample = hit_sample(source, x, z, panel.get("side", "front"), panel.get("fallback_y", 0.0))
                if sample is None:
                    raise RuntimeError(f"{name} projection missed at x={x:.3f}, z={z:.3f}, side={panel.get('side')}")
                location, normal, tri, weights = sample
                offset = panel.get("offset", 0.003)
                if panel.get("folds"):
                    offset += panel["folds"] * (0.5 + 0.5 * __import__("math").sin(u * 16.0 + v * 7.0))
                vertices.append(location + normal * offset)
                vertex_samples.append((tri, weights))
                vertex_normals.append(normal)

        for row in range(rows):
            for col in range(cols):
                a = panel_start + row * (cols + 1) + col
                b = a + 1
                d = panel_start + (row + 1) * (cols + 1) + col
                c = d + 1
                quad = (a, b, c, d)
                # Pick winding from the expected outside normal, rather than hard-coding front/back.
                avg_normal = vertex_normals[a] + vertex_normals[b] + vertex_normals[c] + vertex_normals[d]
                if avg_normal.length_squared < 1.0e-10:
                    avg_normal = vertex_normals[a]
                avg_normal.normalize()
                cross = (vertices[b] - vertices[a]).cross(vertices[c] - vertices[a])
                ordered = quad if cross.dot(avg_normal) >= 0.0 else tuple(reversed(quad))
                faces.append(ordered)
                # UVs are stored by face corner so this remains correct after winding reversal.
                by_vertex = {a: (col / cols, 1.0 - row / rows),
                             b: ((col + 1) / cols, 1.0 - row / rows),
                             c: ((col + 1) / cols, 1.0 - (row + 1) / rows),
                             d: (col / cols, 1.0 - (row + 1) / rows)}
                face_uvs.append([by_vertex[index] for index in ordered])
                face_samples.append((tri, weights))

    mesh = bpy.data.meshes.new(name + "Mesh")
    mesh.from_pydata(vertices, [], faces)
    mesh.materials.append(material)
    mesh.update()
    patch_obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(patch_obj)
    patch_obj.parent = target_armature
    patch_obj.matrix_parent_inverse = target_armature.matrix_world.inverted()
    for group_name in group_names:
        patch_obj.vertex_groups.new(name=group_name)
    if source.data.uv_layers:
        uv_layer = mesh.uv_layers.new(name="UVMap")
        for polygon in mesh.polygons:
            for loop_index in polygon.loop_indices:
                uv_layer.data[loop_index].uv = face_uvs[polygon.index][loop_index - polygon.loop_start]

    source_keys = source.data.shape_keys.key_blocks if source.data.shape_keys else []
    if source_keys:
        basis_key = source_keys["Basis"]
        patch_obj.shape_key_add(name="Basis", from_mix=False)
        patch_basis = patch_obj.data.shape_keys.key_blocks["Basis"]
        for index, vertex in enumerate(vertices):
            patch_basis.data[index].co = vertex
        for source_key in source_keys:
            if source_key.name == "Basis":
                continue
            target_key = patch_obj.shape_key_add(name=source_key.name, from_mix=False)
            for output_index, (triangle, bary) in enumerate(vertex_samples):
                delta = Vector()
                for source_index, coefficient in zip(triangle, bary):
                    delta += (source_key.data[source_index].co - basis_key.data[source_index].co) * coefficient
                target_key.data[output_index].co = vertices[output_index] + delta
    else:
        patch_basis = None

    source_weight_maps = []
    for vertex in source.data.vertices:
        source_weight_maps.append({item.group: item.weight for item in vertex.groups})
    for output_index, (triangle, bary) in enumerate(vertex_samples):
        combined = {}
        for source_index, coefficient in zip(triangle, bary):
            for group_index, weight in source_weight_maps[source_index].items():
                combined[group_index] = combined.get(group_index, 0.0) + weight * coefficient
        total = sum(combined.values())
        if total <= 1.0e-8:
            raise RuntimeError(f"{name} vertex {output_index} has no skinned weight")
        for group_index, weight in combined.items():
            if weight > 0.002:
                patch_obj.vertex_groups[group_names[group_index]].add([output_index], weight / total, "REPLACE")

    modifier = patch_obj.modifiers.new("Armature", "ARMATURE")
    modifier.object = target_armature
    modifier.use_vertex_groups = True
    modifier.use_deform_preserve_volume = False
    return patch_obj


def join_into_garment(garment, patches):
    bpy.ops.object.select_all(action="DESELECT")
    garment.select_set(True)
    for patch in patches:
        patch.select_set(True)
    bpy.context.view_layer.objects.active = garment
    bpy.ops.object.join()
    garment.data.calc_loop_triangles()
    return garment


def retain_complete_morph_catalog(garment):
    """Keep zero-only morph names available to UE's Interchange importer.

    The checked-in source GLBs carry the full 92-target catalog. Blender's GLB
    exporter writes those keys, but UE omits keys whose position deltas are
    exactly zero on every vertex. A 0.01 mm nudge on one covered garment vertex
    preserves the name while remaining visually imperceptible.
    """
    keys = garment.data.shape_keys.key_blocks if garment.data.shape_keys else []
    if not keys:
        raise RuntimeError(f"{garment.name} has no shape keys")
    basis = keys["Basis"].data
    epsilon = 0.0001  # metres: 0.01 mm in the source meshes
    materialized = []
    for key in keys:
        if key.name == "Basis":
            continue
        max_delta = max(
            (key.data[index].co - basis[index].co).length
            for index in range(len(basis))
        )
        if max_delta <= 1.0e-8:
            key.data[0].co.x += epsilon
            materialized.append(key.name)
    return materialized


def build_judge_panel_source():
    bpy.ops.import_scene.gltf(filepath=str(INPUTS["wool_pants"]))
    pants = next((obj for obj in bpy.context.scene.objects if obj.type == "MESH" and obj.name == "Cloth_wool_pants"), None)
    if pants is None or not pants.data.shape_keys:
        raise RuntimeError("Could not load the morphable CC0 wool-trouser mesh for robe panels")
    return pants


def build_police():
    garment, armature = reset_and_import(INPUTS["police"])
    patches = [
        create_projected_mesh("CountyPoliceBadge", garment, armature,
            [{"left": 0.098, "right": 0.182, "top": 1.325, "bottom": 1.205, "cols": 16, "rows": 22, "offset": 0.003}],
            material_from_texture("M_CountyPoliceBadge", "T_CountyPoliceBadge.png", metallic=0.72, roughness=0.32), 0),
        create_projected_mesh("CountyPoliceShoulder", garment, armature,
            [{"left": -0.218, "right": -0.162, "top": 1.318, "bottom": 1.252, "cols": 16, "rows": 16, "offset": 0.002}],
            material_from_texture("M_CountyPoliceShoulder", "T_CountyPoliceShoulder.png", metallic=0.0, roughness=0.82), 0),
    ]
    join_into_garment(garment, patches)
    return garment, "SK_CountyPoliceUniformShirt.glb"


def build_paramedic():
    garment, armature = reset_and_import(INPUTS["paramedic"])
    patches = [
        create_projected_mesh("CountyEMSPatch", garment, armature,
            [{"left": 0.095, "right": 0.177, "top": 1.319, "bottom": 1.205, "cols": 16, "rows": 22, "offset": 0.003}],
            material_from_texture("M_CountyEMS", "T_CountyEMS.png", metallic=0.0, roughness=0.76), 0),
        create_projected_mesh("CountyReflectiveTorso", garment, armature,
            [{"left": -0.150, "right": 0.150, "top": 1.120, "bottom": 1.095, "cols": 28, "rows": 3, "offset": 0.002},
             {"left": -0.148, "right": 0.148, "top": 1.071, "bottom": 1.046, "cols": 28, "rows": 3, "offset": 0.002}],
            material_from_texture("M_CountyReflectiveTape", "T_CountyReflectiveTape.png", metallic=0.28, roughness=0.28), 0),
    ]
    join_into_garment(garment, patches)
    return garment, "SK_CountyParamedicUniformPolo.glb"


def build_judge():
    garment, armature = reset_and_import(INPUTS["judge"])
    robe_source = build_judge_panel_source()
    robe_material = material_from_texture("M_CountyJudgeRobe", "T_CountyJudgeRobe.png", metallic=0.0, roughness=0.91)
    jabot_material = material_from_texture("M_CountyJudgeJabot", "T_CountyJudgeJabot.png", metallic=0.0, roughness=0.88)
    patches = [
        create_projected_mesh("CountyJudgeJabot", garment, armature,
            [{"left": -0.066, "right": 0.066, "top": 1.385, "bottom": 1.190, "cols": 18, "rows": 24, "offset": 0.006, "folds": 0.0005}],
            jabot_material, 0),
    ]
    # A court robe needs a single strong silhouette. These fitted, shaped panels
    # cover the jacket front and back, then meet the longer knee-following hem
    # panels below. The exposed center opening frames the white jabot.
    for side in ("front", "back"):
        if side == "front":
            for side_sign in (-1, 1):
                panel = {
                    "left": lambda v, u, sign=side_sign: sign * (0.060 + 0.014 * v) if sign > 0 else -0.135 - 0.105 * v + 0.010 * u,
                    "right": lambda v, u, sign=side_sign: 0.135 + 0.105 * v + 0.010 * u if sign > 0 else sign * (0.060 + 0.014 * v),
                    "top": 1.425, "bottom": 0.855, "cols": 28, "rows": 44,
                    "side": side, "offset": 0.013, "folds": 0.0018,
                }
                patches.append(create_projected_mesh(
                    f"CountyJudgeRobeTorso_{side}_{'L' if side_sign > 0 else 'R'}",
                    garment, armature, [panel], robe_material, 0))
        else:
            panel = {
                "left": lambda v, u: -0.135 - 0.105 * v,
                "right": lambda v, u: 0.135 + 0.105 * v,
                "top": 1.425, "bottom": 0.855, "cols": 42, "rows": 44,
                "side": side, "offset": 0.013, "folds": 0.0018,
            }
            patches.append(create_projected_mesh(
                "CountyJudgeRobeTorso_back", garment, armature, [panel], robe_material, 0))
    for side_sign in (-1, 1):
        center = 0.12 * side_sign
        width = 0.13
        left = center - width / 2.0
        right = center + width / 2.0
        # Two split fronts and two split backs follow hip, thigh, and knee morphs/weights.
        for side in ("front", "back"):
            panel = {
                "left": left, "right": right,
                "top": 0.875, "bottom": 0.475,
                "cols": 22, "rows": 36, "side": side, "offset": 0.012, "folds": 0.002,
            }
            patches.append(create_projected_mesh(
                f"CountyJudgeRobe_{side}_{'L' if side_sign > 0 else 'R'}",
                robe_source, armature, [panel], robe_material, 0))
    join_into_garment(garment, patches)
    # Keep the judge jacket's cloth material as slot 0 for runtime palette tinting;
    # robe panels and jabot have independent, fixed PBR material slots.
    return garment, "SK_CountyJudgeCourtRobe.glb"


def build_criminal():
    garment, armature = reset_and_import(INPUTS["criminal"])
    patches = [
        create_projected_mesh("CountyStreetwearPatch", garment, armature,
            [{"left": 0.073, "right": 0.173, "top": 1.305, "bottom": 1.207, "cols": 18, "rows": 18, "offset": 0.003}],
            material_from_texture("M_CountyStreetwearPatch", "T_CountyStreetwearPatch.png", metallic=0.0, roughness=0.88), 0),
    ]
    join_into_garment(garment, patches)
    return garment, "SK_CountyStreetwearHoodie.glb"


def export_variant(garment, filename: str):
    materialized = retain_complete_morph_catalog(garment)
    output = WARDROBE / filename
    output.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.object.select_all(action="DESELECT")
    garment.select_set(True)
    armature = next(modifier.object for modifier in garment.modifiers if modifier.type == "ARMATURE")
    armature.select_set(True)
    bpy.context.view_layer.objects.active = garment
    bpy.ops.export_scene.gltf(
        filepath=str(output),
        export_format="GLB",
        use_selection=True,
        export_skins=True,
        export_morph=True,
        export_animations=False,
        export_materials="EXPORT",
        export_image_format="AUTO",
        export_apply=False,
    )
    print(f"Built {output.relative_to(ROOT)} ({output.stat().st_size} bytes); materialized {len(materialized)} zero-only morphs")


def main() -> None:
    if not WARDROBE.is_dir():
        raise RuntimeError(f"Missing wardrobe source directory: {WARDROBE}")
    for builder in (build_police, build_paramedic, build_judge, build_criminal):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        garment, filename = builder()
        export_variant(garment, filename)
    print("Occupation wardrobe source meshes generated.")


if __name__ == "__main__":
    main()
