#!/usr/bin/env python3
"""Build crisp, MUTCD-inspired County road prop GLBs and Pillow textures with Blender 4.5.17 LTS.

Outputs (relative to repo root):
  Assets/Source/CountyRoadProps/tex_*.png
  Assets/Source/CountyRoadProps/SM_TrafficLight_Pole.glb
  Assets/Source/CountyRoadProps/SM_Sign_Stop.glb
  Assets/Source/CountyRoadProps/SM_Sign_SpeedLimit_25.glb
  Assets/Source/CountyRoadProps/SM_Sign_SpeedLimit_35.glb
  Assets/Source/CountyRoadProps/SM_Sign_SpeedLimit_45.glb
  Assets/Source/CountyRoadProps/SM_Sign_Street_Main.glb
  Assets/Source/CountyRoadProps/SM_Sign_Street_Enterprise.glb
  Assets/Source/CountyRoadProps/SM_Sign_Street_Airport.glb
  Assets/Source/CountyRoadProps/SM_Sign_Street_TownHall.glb

Also renders a studio EEVEE contact sheet PNG to:
  /mnt/c/Users/micha/.gemini/antigravity/brain/a8cb6161-2717-4faa-a635-1b8c2610c8ce/scratch/road_props_sheet.png

Run:
  /home/michael/.local/opt/blender-4.5.17/blender --background --python Scripts/blender/build_road_props.py

Convention:
  Meters, +Z up, ground contact at Z = 0.0, front readable/lens face pointing +X.
  Traffic light mast arm sweeps along Blender -Y (Unreal +Y after glTF Y-flip).
"""

from __future__ import annotations

import math
import os
import random
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT_DIR = ROOT / "Assets" / "Source" / "CountyRoadProps"
CONTACT_SHEET_PATH = Path(
    "/mnt/c/Users/micha/.gemini/antigravity/brain/a8cb6161-2717-4faa-a635-1b8c2610c8ce/scratch/road_props_sheet.png"
)

STREET_SIGNS = [
    ("SM_Sign_Street_Main", "MAIN ST", "COMMERCE AVE", "tex_sign_street_main_a.png", "tex_sign_street_main_b.png"),
    ("SM_Sign_Street_Enterprise", "ENTERPRISE AVE", "MAPLE ST", "tex_sign_street_enterprise_a.png", "tex_sign_street_enterprise_b.png"),
    ("SM_Sign_Street_Airport", "AIRPORT RD", "COUNTY RTE 1", "tex_sign_street_airport_a.png", "tex_sign_street_airport_b.png"),
    ("SM_Sign_Street_TownHall", "TOWN HALL WAY", "MAIN ST", "tex_sign_street_townhall_a.png", "tex_sign_street_townhall_b.png"),
]

# ---------------------------------------------------------------------------
# Pillow texture generation (runs directly under system python3 if needed)
# ---------------------------------------------------------------------------

def _find_font_path(candidates: list[str]) -> str | None:
    for path in candidates:
        if os.path.isfile(path):
            return path
    return None


def _add_subtle_grain(img, amount: int = 5, seed: int = 7):
    rng = random.Random(seed)
    px = img.load()
    w, h = img.size
    # Sample coarse 2x2 blocks for speed and subtle retroreflective bead look.
    for y in range(0, h, 2):
        for x in range(0, w, 2):
            d = rng.randint(-amount, amount)
            r, g, b = px[x, y][:3]
            nr = max(0, min(255, r + d))
            ng = max(0, min(255, g + d))
            nb = max(0, min(255, b + d))
            for dy in (0, 1):
                for dx in (0, 1):
                    if x + dx < w and y + dy < h:
                        px[x + dx, y + dy] = (nr, ng, nb, 255)


def generate_textures(out_dir: Path) -> None:
    from PIL import Image, ImageDraw, ImageFont  # type: ignore

    out_dir.mkdir(parents=True, exist_ok=True)
    condensed_bold = _find_font_path([
        "/usr/share/texmf/fonts/opentype/public/tex-gyre/texgyreheroscn-bold.otf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf",
        "/usr/share/texmf/fonts/opentype/public/tex-gyre/texgyreheros-bold.otf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    ])
    regular_bold = _find_font_path([
        "/usr/share/texmf/fonts/opentype/public/tex-gyre/texgyreheros-bold.otf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/lato/Lato-Heavy.ttf",
    ])

    def load_font(path: str | None, size: int):
        if path:
            return ImageFont.truetype(path, size)
        return ImageFont.load_default()

    def draw_centered_text(draw, box_cx: float, box_cy: float, text: str, font, fill):
        bbox = draw.textbbox((0, 0), text, font=font)
        tw = bbox[2] - bbox[0]
        th = bbox[3] - bbox[1]
        tx = box_cx - tw * 0.5 - bbox[0]
        ty = box_cy - th * 0.5 - bbox[1]
        draw.text((tx, ty), text, font=font, fill=fill)

    # 1. STOP sign (512x512)
    stop_size = 512
    img = Image.new("RGBA", (stop_size, stop_size), (192, 22, 28, 255))
    draw = ImageDraw.Draw(img)
    cx = cy = stop_size * 0.5
    # Regular octagon inscribed to match 3D octagon face (flat edges at top/bottom/left/right)
    def oct_pts(radius: float):
        pts = []
        for i in range(8):
            ang = math.radians(22.5 + i * 45.0)
            pts.append((cx + math.cos(ang) * radius, cy + math.sin(ang) * radius))
        return pts

    r_outer = (stop_size * 0.5) / math.cos(math.radians(22.5))
    draw.polygon(oct_pts(r_outer * 0.965), fill=(246, 246, 242, 255))
    draw.polygon(oct_pts(r_outer * 0.905), fill=(192, 22, 28, 255))
    _add_subtle_grain(img, amount=4, seed=101)
    # Re-stroke crisp white border & text after grain so edges stay razor sharp.
    draw = ImageDraw.Draw(img)
    draw.polygon(oct_pts(r_outer * 0.965), outline=(248, 248, 245, 255), width=16)
    stop_font = load_font(condensed_bold, 198)
    draw_centered_text(draw, cx, cy, "STOP", stop_font, (250, 250, 248, 255))
    img.convert("RGB").save(out_dir / "tex_sign_stop.png", "PNG")

    # 2. SPEED LIMIT 25 / 35 / 45 (512x512)
    for speed in (25, 35, 45):
        s = 512
        img = Image.new("RGBA", (s, s), (242, 243, 239, 255))
        _add_subtle_grain(img, amount=3, seed=200 + speed)
        draw = ImageDraw.Draw(img)
        # Outer black rounded border inside thin white rim
        pad = 22
        draw.rounded_rectangle(
            [pad, pad, s - pad, s - pad],
            radius=40,
            outline=(18, 20, 22, 255),
            width=18,
        )
        # Small top/bottom mounting bolt marks
        for by in (56, s - 56):
            draw.ellipse([s // 2 - 7, by - 7, s // 2 + 7, by + 7], fill=(175, 178, 180, 255), outline=(120, 124, 128, 255), width=2)
        f_top = load_font(regular_bold, 76)
        f_num = load_font(condensed_bold, 228)
        draw_centered_text(draw, s * 0.5, 124, "SPEED", f_top, (16, 18, 20, 255))
        draw_centered_text(draw, s * 0.5, 206, "LIMIT", f_top, (16, 18, 20, 255))
        draw_centered_text(draw, s * 0.5, 356, str(speed), f_num, (16, 18, 20, 255))
        img.convert("RGB").save(out_dir / f"tex_sign_speed_{speed}.png", "PNG")

    # 3. Street name blades (1024x256 for super sharp lettering)
    def make_street_blade(text: str, filename: str, seed: int):
        w, h = 1024, 256
        img = Image.new("RGBA", (w, h), (13, 94, 58, 255))
        _add_subtle_grain(img, amount=4, seed=seed)
        draw = ImageDraw.Draw(img)
        draw.rounded_rectangle([14, 14, w - 14, h - 14], radius=26, outline=(246, 248, 245, 255), width=11)
        # Fit font cleanly within width
        font_size = 132
        while font_size >= 64:
            font = load_font(condensed_bold, font_size)
            bbox = draw.textbbox((0, 0), text, font=font)
            if (bbox[2] - bbox[0]) <= w - 96:
                break
            font_size -= 6
        draw_centered_text(draw, w * 0.5, h * 0.5, text, font, (249, 250, 248, 255))
        img.convert("RGB").save(out_dir / filename, "PNG")

    for idx, (_name, text_a, text_b, file_a, file_b) in enumerate(STREET_SIGNS):
        make_street_blade(text_a, file_a, 300 + idx * 10)
        make_street_blade(text_b, file_b, 305 + idx * 10)

    # 4. Pedestrian crosswalk signal face texture (256x256)
    p = 256
    ped = Image.new("RGBA", (p, p), (10, 10, 12, 255))
    pd = ImageDraw.Draw(ped)
    # Raised hand (orange-red) on left half, walking silhouette (crisp white) subtle off? Show classic illuminated orange hand
    orange = (255, 104, 18, 255)
    # Palm
    pd.rounded_rectangle([88, 118, 168, 206], radius=20, fill=orange)
    # Fingers
    for fx, fy1, fy2 in [(92, 54, 124), (112, 38, 124), (132, 42, 124), (150, 62, 124)]:
        pd.rounded_rectangle([fx, fy1, fx + 15, fy2], radius=7, fill=orange)
    # Thumb
    pd.polygon([(88, 156), (56, 120), (70, 108), (102, 144)], fill=orange)
    # Frame line
    pd.rectangle([6, 6, p - 6, p - 6], outline=(35, 38, 42, 255), width=6)
    ped.convert("RGB").save(out_dir / "tex_ped_hand.png", "PNG")

    # 5. Pedestrian push-button plaque (256x320)
    bw, bh = 256, 320
    plaque = Image.new("RGBA", (bw, bh), (242, 192, 20, 255))
    bd = ImageDraw.Draw(plaque)
    bd.rounded_rectangle([10, 10, bw - 10, bh - 10], radius=18, outline=(18, 20, 22, 255), width=10)
    pf = load_font(condensed_bold, 38)
    draw_centered_text(bd, bw * 0.5, 58, "PUSH BUTTON", pf, (16, 18, 20, 255))
    draw_centered_text(bd, bw * 0.5, 102, "TO CROSS", pf, (16, 18, 20, 255))
    # Bidirectional / right arrow bar
    bd.rectangle([66, 250, 174, 270], fill=(16, 18, 20, 255))
    bd.polygon([(164, 226), (206, 260), (164, 294)], fill=(16, 18, 20, 255))
    plaque.convert("RGB").save(out_dir / "tex_ped_button_sign.png", "PNG")


if "--generate-textures-only" in sys.argv:
    generate_textures(OUT_DIR)
    print(f"[textures] Generated PNG textures in {OUT_DIR}")
    sys.exit(0)


# ---------------------------------------------------------------------------
# Blender stage
# ---------------------------------------------------------------------------

try:
    import bpy  # type: ignore
    import bmesh  # type: ignore
    from mathutils import Matrix, Vector  # type: ignore
except ImportError:
    print("Run this script via Blender: blender --background --python Scripts/blender/build_road_props.py")
    sys.exit(1)

# Ensure textures exist (invoke system python3 automatically if Blender lacks PIL)
def ensure_textures() -> None:
    try:
        import PIL  # noqa: F401
        generate_textures(OUT_DIR)
    except ImportError:
        env = dict(os.environ)
        res = subprocess.run(
            ["python3", str(Path(__file__).resolve()), "--generate-textures-only"],
            env=env,
            check=True,
            capture_output=True,
            text=True,
        )
        print(res.stdout.strip())


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(
    name: str,
    color: tuple[float, float, float, float],
    *,
    metallic: float = 0.0,
    roughness: float = 0.4,
    clearcoat: float = 0.0,
    emission: tuple[float, float, float, float] | None = None,
    emission_strength: float = 0.0,
):
    if name in bpy.data.materials:
        return bpy.data.materials[name]
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    mat.diffuse_color = color
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = color
        bsdf.inputs["Metallic"].default_value = metallic
        bsdf.inputs["Roughness"].default_value = roughness
        if clearcoat > 0.0 and "Coat Weight" in bsdf.inputs:
            bsdf.inputs["Coat Weight"].default_value = clearcoat
            bsdf.inputs["Coat Roughness"].default_value = 0.1
        if emission and "Emission Color" in bsdf.inputs:
            bsdf.inputs["Emission Color"].default_value = emission
            bsdf.inputs["Emission Strength"].default_value = emission_strength
    return mat


def make_image_mat(
    name: str,
    image_path: Path,
    *,
    roughness: float = 0.28,
    metallic: float = 0.08,
    clearcoat: float = 0.45,
    emission_strength: float = 0.0,
):
    if name in bpy.data.materials:
        return bpy.data.materials[name]
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    nt = mat.node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    tex = nt.nodes.new("ShaderNodeTexImage")
    img = bpy.data.images.load(str(image_path), check_existing=True)
    img.pack()
    tex.image = img
    tex.extension = "EXTEND"
    nt.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = roughness
    bsdf.inputs["Metallic"].default_value = metallic
    if "Coat Weight" in bsdf.inputs and clearcoat > 0.0:
        bsdf.inputs["Coat Weight"].default_value = clearcoat
        bsdf.inputs["Coat Roughness"].default_value = 0.12
    if emission_strength > 0.0 and "Emission Color" in bsdf.inputs:
        nt.links.new(tex.outputs["Color"], bsdf.inputs["Emission Color"])
        bsdf.inputs["Emission Strength"].default_value = emission_strength
    return mat


def link_obj(obj):
    if obj.name not in bpy.context.scene.collection.objects:
        bpy.context.scene.collection.objects.link(obj)
    return obj


def set_smooth(obj, smooth: bool = True):
    mesh = obj.data
    if not isinstance(mesh, bpy.types.Mesh):
        return
    mesh.polygons.foreach_set("use_smooth", [smooth] * len(mesh.polygons))
    mesh.update()


def assign_mat(obj, mat):
    obj.data.materials.clear()
    obj.data.materials.append(mat)


def add_box(name: str, size: tuple[float, float, float], loc: tuple[float, float, float], mat, bevel: float = 0.0):
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Diagonal((size[0], size[1], size[2], 1.0)))
    if bevel > 0.0:
        bmesh.ops.bevel(bm, geom=list(bm.edges), offset=bevel, segments=2, affect="EDGES", clamp_overlap=True)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    obj.location = loc
    link_obj(obj)
    assign_mat(obj, mat)
    set_smooth(obj, bevel > 0.0)
    return obj


def add_cyl(
    name: str,
    r1: float,
    r2: float,
    height: float,
    loc: tuple[float, float, float],
    mat,
    *,
    segs: int = 20,
    rot: tuple[float, float, float] = (0.0, 0.0, 0.0),
    smooth: bool = True,
):
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()
    bmesh.ops.create_cone(
        bm,
        cap_ends=True,
        cap_tris=False,
        segments=segs,
        radius1=r1,
        radius2=r2,
        depth=height,
    )
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    obj.location = loc
    obj.rotation_euler = rot
    link_obj(obj)
    assign_mat(obj, mat)
    set_smooth(obj, smooth)
    return obj


def add_uv_sphere(name: str, radius: float, loc: tuple[float, float, float], mat, scale=(1.0, 1.0, 1.0), segs=18, rings=12):
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=segs, v_segments=rings, radius=radius)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    obj.location = loc
    obj.scale = scale
    link_obj(obj)
    assign_mat(obj, mat)
    set_smooth(obj, True)
    return obj


def add_tube_along_points(name: str, points: list[tuple[Vector, float]], mat, segs: int = 20):
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()
    rings = []
    for i, (pt, rad) in enumerate(points):
        if i == 0:
            tangent = (points[1][0] - pt).normalized()
        elif i == len(points) - 1:
            tangent = (pt - points[i - 1][0]).normalized()
        else:
            tangent = (points[i + 1][0] - points[i - 1][0]).normalized()
        ref = Vector((1.0, 0.0, 0.0))
        if abs(tangent.dot(ref)) > 0.9:
            ref = Vector((0.0, 0.0, 1.0))
        side_u = tangent.cross(ref).normalized()
        side_v = tangent.cross(side_u).normalized()
        ring = []
        for s in range(segs):
            ang = 2.0 * math.pi * s / segs
            v = bm.verts.new(pt + (side_u * math.cos(ang) + side_v * math.sin(ang)) * rad)
            ring.append(v)
        rings.append(ring)

    for r0, r1 in zip(rings, rings[1:]):
        for s in range(segs):
            ns = (s + 1) % segs
            bm.faces.new((r0[s], r0[ns], r1[ns], r1[s]))
    bm.faces.new(list(reversed(rings[0])))
    bm.faces.new(rings[-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    link_obj(obj)
    assign_mat(obj, mat)
    set_smooth(obj, True)
    return obj


def add_visor_hood(name: str, radius: float, length: float, center: tuple[float, float, float], mat, segs: int = 18):
    """Half-plus-slightly-more curved tunnel visor pointing +X over a signal lens."""
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()
    thick = 0.011
    start_ang = math.radians(-22.0)   # wraps past horizontal slightly on right
    end_ang = math.radians(202.0)     # wraps past horizontal slightly on left
    cx, cy, cz = center
    inner_front, inner_back, outer_front, outer_back = [], [], [], []
    for i in range(segs + 1):
        t = i / segs
        ang = start_ang + (end_ang - start_ang) * t
        dy = math.cos(ang)
        dz = math.sin(ang)
        # Taper front edge downward slightly for authentic cutaway tunnel visor look
        front_x = cx + length * (0.55 + 0.45 * max(0.0, dz))
        inner_back.append(bm.verts.new((cx, cy + dy * radius, cz + dz * radius)))
        inner_front.append(bm.verts.new((front_x, cy + dy * radius, cz + dz * radius)))
        outer_back.append(bm.verts.new((cx, cy + dy * (radius + thick), cz + dz * (radius + thick))))
        outer_front.append(bm.verts.new((front_x, cy + dy * (radius + thick), cz + dz * (radius + thick))))

    for i in range(segs):
        bm.faces.new((outer_back[i], outer_front[i], outer_front[i + 1], outer_back[i + 1]))
        bm.faces.new((inner_back[i + 1], inner_front[i + 1], inner_front[i], inner_back[i]))
        bm.faces.new((inner_front[i], inner_front[i + 1], outer_front[i + 1], outer_front[i]))
        bm.faces.new((outer_back[i], outer_back[i + 1], inner_back[i + 1], inner_back[i]))
    bm.faces.new((inner_back[0], outer_back[0], outer_front[0], inner_front[0]))
    bm.faces.new((inner_front[-1], outer_front[-1], outer_back[-1], inner_back[-1]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    link_obj(obj)
    assign_mat(obj, mat)
    set_smooth(obj, True)
    return obj


def add_extruded_sign_plate(
    name: str,
    poly_yz: list[tuple[float, float]],
    thickness: float,
    center: tuple[float, float, float],
    front_mat,
    back_mat,
    *,
    double_sided: bool = False,
):
    """Create an extruded thin sign plate centered at `center` with front face at +X.

    UVs on front face map poly YZ linearly to [0,1]x[0,1] so text faces +X right-side-up
    and left-to-right when viewed from +X looking toward the origin.
    """
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()
    uv_layer = bm.loops.layers.uv.new("UVMap")
    cx, cy, cz = center
    hx = thickness * 0.5
    ys = [p[0] for p in poly_yz]
    zs = [p[1] for p in poly_yz]
    min_y, max_y = min(ys), max(ys)
    min_z, max_z = min(zs), max(zs)
    span_y = max(1e-6, max_y - min_y)
    span_z = max(1e-6, max_z - min_z)

    v_front = [bm.verts.new((cx + hx, cy + py, cz + pz)) for py, pz in poly_yz]
    v_back = [bm.verts.new((cx - hx, cy + py, cz + pz)) for py, pz in poly_yz]

    # Front face (+X normal): viewed from +X looking toward origin, +Y is to the RIGHT, +Z is UP.
    f_front = bm.faces.new(v_front)
    f_front.material_index = 0
    for loop in f_front.loops:
        ly = loop.vert.co.y - cy
        lz = loop.vert.co.z - cz
        loop[uv_layer].uv = ((ly - min_y) / span_y, (lz - min_z) / span_z)

    # Back face (-X normal): viewed from -X looking toward origin, -Y is to the RIGHT, +Z is UP.
    f_back = bm.faces.new(list(reversed(v_back)))
    f_back.material_index = 0 if double_sided else 1
    for loop in f_back.loops:
        ly = loop.vert.co.y - cy
        lz = loop.vert.co.z - cz
        u = 1.0 - (ly - min_y) / span_y if double_sided else (ly - min_y) / span_y
        loop[uv_layer].uv = (u, (lz - min_z) / span_z)

    n = len(poly_yz)
    for i in range(n):
        ni = (i + 1) % n
        side = bm.faces.new((v_front[ni], v_front[i], v_back[i], v_back[ni]))
        side.material_index = 1
        for loop in side.loops:
            loop[uv_layer].uv = (0.02, 0.02)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    link_obj(obj)
    obj.data.materials.append(front_mat)
    obj.data.materials.append(back_mat)
    set_smooth(obj, False)
    return obj


def rounded_rect_poly(width: float, height: float, radius: float, corner_segs: int = 5) -> list[tuple[float, float]]:
    hw = width * 0.5
    hh = height * 0.5
    r = min(radius, hw * 0.45, hh * 0.45)
    corners = [
        (hw - r, hh - r, 0.0),
        (-hw + r, hh - r, 90.0),
        (-hw + r, -hh + r, 180.0),
        (hw - r, -hh + r, 270.0),
    ]
    pts = []
    for ox, oz, start_deg in corners:
        for i in range(corner_segs + 1):
            ang = math.radians(start_deg + 90.0 * (i / corner_segs))
            pts.append((ox + math.cos(ang) * r, oz + math.sin(ang) * r))
    return pts


def octagon_poly(flat_to_flat: float) -> list[tuple[float, float]]:
    r = (flat_to_flat * 0.5) / math.cos(math.radians(22.5))
    return [
        (math.cos(math.radians(22.5 + i * 45.0)) * r, math.sin(math.radians(22.5 + i * 45.0)) * r)
        for i in range(8)
    ]


def join_objects(objs: list, name: str):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.join()
    joined = bpy.context.view_layer.objects.active
    joined.name = name
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    return joined


def export_glb(obj, path: Path) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.gltf(
        filepath=str(path),
        export_format="GLB",
        use_selection=True,
        export_apply=True,
        export_yup=True,
        export_materials="EXPORT",
    )


def build_shared_materials() -> dict:
    return {
        "galv": make_mat("M_GalvanizedSteel", (0.56, 0.58, 0.61, 1.0), metallic=0.88, roughness=0.33),
        "fluted": make_mat("M_FlutedPost", (0.49, 0.51, 0.54, 1.0), metallic=0.86, roughness=0.38),
        "dark_hw": make_mat("M_DarkSteelHardware", (0.16, 0.17, 0.19, 1.0), metallic=0.88, roughness=0.30),
        "alum_back": make_mat("M_AluminumBack", (0.70, 0.72, 0.74, 1.0), metallic=0.82, roughness=0.40),
        "concrete": make_mat("M_ConcretePlinth", (0.52, 0.50, 0.47, 1.0), metallic=0.0, roughness=0.88),
        "sig_yellow": make_mat("M_SignalYellow", (0.94, 0.67, 0.04, 1.0), metallic=0.14, roughness=0.26, clearcoat=0.55),
        "sig_black": make_mat("M_SignalBlack", (0.045, 0.048, 0.055, 1.0), metallic=0.20, roughness=0.46),
        "lens_red": make_mat("M_LensRed", (0.90, 0.01, 0.01, 1.0), metallic=0.0, roughness=0.08, clearcoat=0.85,
                             emission=(1.0, 0.015, 0.005, 1.0), emission_strength=2.3),
        "lens_amber": make_mat("M_LensAmber", (0.92, 0.36, 0.0, 1.0), metallic=0.0, roughness=0.08, clearcoat=0.85,
                               emission=(1.0, 0.34, 0.0, 1.0), emission_strength=0.95),
        "lens_green": make_mat("M_LensGreen", (0.01, 0.72, 0.14, 1.0), metallic=0.0, roughness=0.08, clearcoat=0.85,
                               emission=(0.01, 0.88, 0.18, 1.0), emission_strength=1.15),
        "ped_box": make_mat("M_PedBox", (0.20, 0.22, 0.24, 1.0), metallic=0.55, roughness=0.38),
        "ped_yellow": make_mat("M_PedButtonYellow", (0.95, 0.72, 0.05, 1.0), metallic=0.12, roughness=0.30),
        "street_post": make_mat("M_StreetPostGreen", (0.07, 0.16, 0.11, 1.0), metallic=0.72, roughness=0.30, clearcoat=0.35),
        "brass_ring": make_mat("M_StreetBrassAccent", (0.76, 0.62, 0.30, 1.0), metallic=0.92, roughness=0.28),
        "bolt": make_mat("M_StainlessBolt", (0.78, 0.80, 0.82, 1.0), metallic=0.95, roughness=0.22),
        "ped_hand": make_image_mat("M_PedHandFace", OUT_DIR / "tex_ped_hand.png", roughness=0.16, clearcoat=0.6, emission_strength=3.6),
        "ped_sign": make_image_mat("M_PedButtonSign", OUT_DIR / "tex_ped_button_sign.png", roughness=0.32),
    }


def add_fluted_galv_post(parts: list, mats: dict, total_height: float, base_collar_h: float = 0.24):
    """Galvanized fluted/ribbed square breakaway sign post with base collar & anchor bolts."""
    # Breakaway base collar & plinth plate
    parts.append(add_box("BaseFlange", (0.22, 0.22, 0.022), (0.0, 0.0, 0.011), mats["dark_hw"], bevel=0.004))
    for bx in (-0.078, 0.078):
        for by in (-0.078, 0.078):
            parts.append(add_cyl("AnchorBolt", 0.012, 0.012, 0.026, (bx, by, 0.028), mats["bolt"], segs=6, smooth=False))
    parts.append(add_box("BreakawaySleeve", (0.088, 0.088, base_collar_h), (0.0, 0.0, base_collar_h * 0.5 + 0.018), mats["galv"], bevel=0.005))
    parts.append(add_box("CollarLip", (0.102, 0.102, 0.026), (0.0, 0.0, base_collar_h + 0.018), mats["dark_hw"], bevel=0.004))

    # Main square fluted post (core + 4 raised corner ribs so fluting catches highlights cleanly)
    post_h = total_height - 0.02
    parts.append(add_box("PostCore", (0.056, 0.056, post_h), (0.0, 0.0, post_h * 0.5 + 0.02), mats["fluted"], bevel=0.004))
    for rx in (-0.029, 0.029):
        for ry in (-0.029, 0.029):
            parts.append(add_box("PostRib", (0.011, 0.011, post_h - 0.04), (rx, ry, post_h * 0.5 + 0.02), mats["galv"], bevel=0.002))
    # Cap
    parts.append(add_box("PostCap", (0.068, 0.068, 0.022), (0.0, 0.0, total_height + 0.005), mats["dark_hw"], bevel=0.005))


def add_signal_head(parts: list, mats: dict, cx: float, cy: float, cz: float, scale: float = 1.0):
    """Vertical 3-aspect yellow traffic signal head with dark backplate, visors & vivid lenses."""
    bw = 0.39 * scale
    bd = 0.26 * scale
    bh = 1.06 * scale
    # High-visibility black backplate positioned cleanly behind housing so yellow body pops forward
    parts.append(add_box("SigBackplate", (0.020 * scale, bw + 0.14 * scale, bh + 0.14 * scale),
                         (cx - bd * 0.30, cy, cz), mats["sig_black"], bevel=0.008 * scale))
    # Main vibrant highway yellow housing body (clearly visible from front and side!)
    parts.append(add_box("SigHousing", (bd, bw, bh), (cx, cy, cz), mats["sig_yellow"], bevel=0.022 * scale))
    # Thin horizontal seam ribs separating red/amber/green compartments
    for dz in (-0.17 * scale, 0.17 * scale):
        parts.append(add_box("SigSeam", (bd + 0.012 * scale, bw + 0.012 * scale, 0.016 * scale),
                             (cx, cy, cz + dz), mats["sig_black"], bevel=0.003 * scale))
    # Recessed dark inner lens face leaving a crisp yellow outer frame bezel visible
    face_x = cx + bd * 0.5
    parts.append(add_box("SigFrontFace", (0.014 * scale, bw - 0.075 * scale, bh - 0.08 * scale),
                         (face_x + 0.002 * scale, cy, cz), mats["sig_black"], bevel=0.004 * scale))

    lens_r = 0.118 * scale
    for dz, lmat in [
        (0.325 * scale, mats["lens_red"]),
        (0.0, mats["lens_amber"]),
        (-0.325 * scale, mats["lens_green"]),
    ]:
        # Circular bezel ring
        parts.append(add_cyl("LensBezel", lens_r + 0.017 * scale, lens_r + 0.017 * scale, 0.024 * scale,
                             (face_x + 0.011 * scale, cy, cz + dz), mats["sig_black"],
                             rot=(0.0, math.pi * 0.5, 0.0), segs=24))
        # Convex glowing lens dome
        parts.append(add_uv_sphere("Lens", lens_r, (face_x + 0.014 * scale, cy, cz + dz), lmat,
                                   scale=(0.35, 1.0, 1.0), segs=20, rings=10))
        # Tunnel visor hood
        parts.append(add_visor_hood("LensVisor", lens_r + 0.013 * scale, 0.27 * scale,
                                    (face_x + 0.009 * scale, cy, cz + dz), mats["sig_black"], segs=18))


def build_traffic_light_pole(mats: dict):
    parts = []
    # Concrete pedestal foundation collar (Z=0..0.14)
    parts.append(add_cyl("ConcreteBase", 0.34, 0.31, 0.14, (0.0, 0.0, 0.07), mats["concrete"], segs=8, smooth=False))
    # Bolted steel base flange plate (Z=0.14..0.176)
    parts.append(add_box("BaseFlange", (0.52, 0.52, 0.036), (0.0, 0.0, 0.158), mats["galv"], bevel=0.006))
    # 8 anchor bolts + washers around perimeter
    bolt_coords = [(-0.20, -0.20), (-0.20, 0.0), (-0.20, 0.20), (0.0, -0.20), (0.0, 0.20), (0.20, -0.20), (0.20, 0.0), (0.20, 0.20)]
    for bx, by in bolt_coords:
        parts.append(add_cyl("Washer", 0.028, 0.028, 0.008, (bx, by, 0.180), mats["dark_hw"], segs=16))
        parts.append(add_cyl("BoltNut", 0.020, 0.020, 0.032, (bx, by, 0.198), mats["bolt"], segs=6, smooth=False))
    # 4 base gusset stiffeners
    for gx, gy, rot_z in [(0.16, 0.0, 0.0), (-0.16, 0.0, math.pi), (0.0, 0.16, math.pi * 0.5), (0.0, -0.16, -math.pi * 0.5)]:
        g = add_box("Gusset", (0.09, 0.022, 0.19), (gx, gy, 0.27), mats["galv"], bevel=0.003)
        g.rotation_euler = (0.0, 0.0, rot_z)
        parts.append(g)

    # Vertical tapered galvanized steel pole (Z=0.17..6.25)
    parts.append(add_cyl("MainPole", 0.135, 0.094, 6.08, (0.0, 0.0, 3.21), mats["galv"], segs=24))
    parts.append(add_cyl("PoleCapBase", 0.106, 0.102, 0.04, (0.0, 0.0, 6.26), mats["dark_hw"], segs=20))
    parts.append(add_uv_sphere("PoleFinial", 0.098, (0.0, 0.0, 6.32), mats["galv"], scale=(1.0, 1.0, 0.55), segs=20, rings=10))

    # Electrical service handhole door on pole base
    parts.append(add_box("HandholePlate", (0.022, 0.14, 0.26), (-0.132, 0.0, 0.72), mats["dark_hw"], bevel=0.005))
    parts.append(add_box("HandholeLatch", (0.015, 0.032, 0.055), (-0.144, 0.04, 0.72), mats["bolt"], bevel=0.002))

    # Heavy mast-arm collar & gusset clamp at Z=5.32
    parts.append(add_cyl("MastCollar", 0.132, 0.132, 0.44, (0.0, 0.0, 5.32), mats["dark_hw"], segs=20))
    parts.append(add_box("MastFlangePlate", (0.28, 0.045, 0.46), (0.0, -0.145, 5.32), mats["dark_hw"], bevel=0.006))

    # Curved/swept tapered horizontal mast arm extending along Blender -Y (Unreal +Y!)
    arm_pts = [
        (Vector((0.0, -0.14, 5.26)), 0.096),
        (Vector((0.0, -0.85, 5.56)), 0.088),
        (Vector((0.0, -1.75, 5.76)), 0.080),
        (Vector((0.0, -2.85, 5.84)), 0.070),
        (Vector((0.0, -3.95, 5.86)), 0.060),
        (Vector((0.0, -4.95, 5.86)), 0.052),
    ]
    parts.append(add_tube_along_points("MastArm", arm_pts, mats["galv"], segs=20))
    parts.append(add_uv_sphere("MastEndCap", 0.055, (0.0, -4.96, 5.86), mats["dark_hw"], segs=14, rings=8))

    # Upper structural gusset/luminaire-style tie brace near pole shoulder
    brace_pts = [
        (Vector((0.0, -0.11, 5.66)), 0.026),
        (Vector((0.0, -1.45, 5.72)), 0.024),
    ]
    parts.append(add_tube_along_points("MastBrace", brace_pts, mats["dark_hw"], segs=12))

    # Two overhead signal heads suspended cleanly from the mast arm
    for arm_y, arm_z in [(-2.55, 5.82), (-4.25, 5.86)]:
        parts.append(add_cyl("ArmClamp", 0.092, 0.092, 0.14, (0.0, arm_y, arm_z), mats["dark_hw"],
                             rot=(math.pi * 0.5, 0.0, 0.0), segs=16))
        parts.append(add_cyl("DropPipe", 0.032, 0.032, 0.36, (0.0, arm_y, arm_z - 0.18), mats["dark_hw"], segs=14))
        add_signal_head(parts, mats, 0.04, arm_y, arm_z - 0.84, scale=1.0)

    # Secondary lower pole-mounted signal head facing oncoming traffic (+X)
    parts.append(add_box("SideBracketTop", (0.20, 0.05, 0.05), (0.14, 0.0, 3.74), mats["dark_hw"], bevel=0.004))
    parts.append(add_box("SideBracketBot", (0.20, 0.05, 0.05), (0.14, 0.0, 2.98), mats["dark_hw"], bevel=0.004))
    add_signal_head(parts, mats, 0.31, 0.0, 3.36, scale=0.86)

    # Pedestrian crosswalk countdown/signal box mounted on the pole facing +X (slightly offset to side)
    ped_x, ped_y, ped_z = 0.24, -0.32, 2.48
    parts.append(add_box("PedArm", (0.12, 0.28, 0.055), (0.10, -0.17, ped_z), mats["dark_hw"], bevel=0.005))
    parts.append(add_box("PedHousing", (0.22, 0.38, 0.38), (ped_x, ped_y, ped_z), mats["ped_box"], bevel=0.015))
    parts.append(add_box("PedHoodTop", (0.14, 0.39, 0.016), (ped_x + 0.15, ped_y, ped_z + 0.185), mats["sig_black"]))
    parts.append(add_box("PedHoodLeft", (0.12, 0.016, 0.36), (ped_x + 0.14, ped_y - 0.188, ped_z), mats["sig_black"]))
    parts.append(add_box("PedHoodRight", (0.12, 0.016, 0.36), (ped_x + 0.14, ped_y + 0.188, ped_z), mats["sig_black"]))
    # Illuminated pedestrian hand graphic plate
    parts.append(add_extruded_sign_plate(
        "PedFace",
        rounded_rect_poly(0.32, 0.32, 0.015, corner_segs=2),
        0.012,
        (ped_x + 0.112, ped_y, ped_z),
        mats["ped_hand"],
        mats["sig_black"],
        double_sided=False,
    ))

    # Pedestrian crosswalk push-button panel at reachable height (Z=1.12m)
    btn_x, btn_y, btn_z = 0.145, 0.0, 1.12
    parts.append(add_box("PedBtnHousing", (0.075, 0.15, 0.26), (btn_x, btn_y, btn_z), mats["ped_yellow"], bevel=0.008))
    parts.append(add_extruded_sign_plate(
        "PedBtnPlaque",
        rounded_rect_poly(0.135, 0.18, 0.01, corner_segs=2),
        0.008,
        (btn_x + 0.038, btn_y, btn_z + 0.03),
        mats["ped_sign"],
        mats["ped_yellow"],
        double_sided=False,
    ))
    parts.append(add_cyl("PedBtnCollar", 0.034, 0.036, 0.022, (btn_x + 0.044, btn_y, btn_z - 0.078),
                         mats["dark_hw"], rot=(0.0, math.pi * 0.5, 0.0), segs=18))
    parts.append(add_cyl("PedBtnCap", 0.022, 0.020, 0.022, (btn_x + 0.056, btn_y, btn_z - 0.078),
                         mats["bolt"], rot=(0.0, math.pi * 0.5, 0.0), segs=16))

    obj = join_objects(parts, "SM_TrafficLight_Pole")
    export_glb(obj, OUT_DIR / "SM_TrafficLight_Pole.glb")
    return obj


def build_stop_sign(mats: dict):
    parts = []
    add_fluted_galv_post(parts, mats, total_height=2.66, base_collar_h=0.24)
    stop_tex = make_image_mat("M_SignStopFace", OUT_DIR / "tex_sign_stop.png", roughness=0.26, clearcoat=0.55)
    cz = 2.28
    # Octagonal plate (0.78m flat-to-flat)
    parts.append(add_extruded_sign_plate(
        "StopPlate",
        octagon_poly(0.78),
        0.015,
        (0.044, 0.0, cz),
        stop_tex,
        mats["alum_back"],
        double_sided=False,
    ))
    # Rear Z-channel mounting brackets + front hex bolts
    for bz in (cz - 0.21, cz + 0.21):
        parts.append(add_box("SignRail", (0.018, 0.42, 0.036), (0.030, 0.0, bz), mats["dark_hw"], bevel=0.002))
        parts.append(add_box("SignClamp", (0.078, 0.076, 0.044), (0.0, 0.0, bz), mats["dark_hw"], bevel=0.003))
        parts.append(add_cyl("SignBolt", 0.011, 0.011, 0.016, (0.054, 0.0, bz), mats["bolt"],
                             rot=(0.0, math.pi * 0.5, 0.0), segs=6, smooth=False))

    obj = join_objects(parts, "SM_Sign_Stop")
    export_glb(obj, OUT_DIR / "SM_Sign_Stop.glb")
    return obj


def build_speed_limit_sign(speed: int, mats: dict):
    parts = []
    add_fluted_galv_post(parts, mats, total_height=2.64, base_collar_h=0.24)
    face_mat = make_image_mat(f"M_SignSpeed{speed}Face", OUT_DIR / f"tex_sign_speed_{speed}.png", roughness=0.26, clearcoat=0.55)
    cz = 2.26
    parts.append(add_extruded_sign_plate(
        f"SpeedPlate_{speed}",
        rounded_rect_poly(0.64, 0.78, 0.045, corner_segs=5),
        0.015,
        (0.044, 0.0, cz),
        face_mat,
        mats["alum_back"],
        double_sided=False,
    ))
    for bz in (cz - 0.25, cz + 0.25):
        parts.append(add_box("SignRail", (0.018, 0.40, 0.036), (0.030, 0.0, bz), mats["dark_hw"], bevel=0.002))
        parts.append(add_box("SignClamp", (0.078, 0.076, 0.044), (0.0, 0.0, bz), mats["dark_hw"], bevel=0.003))
        parts.append(add_cyl("SignBolt", 0.011, 0.011, 0.016, (0.054, 0.0, bz), mats["bolt"],
                             rot=(0.0, math.pi * 0.5, 0.0), segs=6, smooth=False))

    name = f"SM_Sign_SpeedLimit_{speed}"
    obj = join_objects(parts, name)
    export_glb(obj, OUT_DIR / f"{name}.glb")
    return obj


def build_street_sign(name: str, tex_a: str, tex_b: str, mats: dict):
    parts = []
    # Ornamental dark green fluted post
    parts.append(add_cyl("PlinthBase", 0.145, 0.135, 0.09, (0.0, 0.0, 0.045), mats["street_post"], segs=8, smooth=False))
    parts.append(add_cyl("PlinthRing", 0.118, 0.092, 0.16, (0.0, 0.0, 0.16), mats["street_post"], segs=16))
    parts.append(add_cyl("SkirtBell", 0.088, 0.056, 0.34, (0.0, 0.0, 0.40), mats["street_post"], segs=16))
    parts.append(add_cyl("SkirtCollar", 0.068, 0.068, 0.035, (0.0, 0.0, 0.57), mats["brass_ring"], segs=18))
    # Fluted upper shaft terminates cleanly BELOW blades so zero letters are ever occluded!
    parts.append(add_cyl("FlutedShaft", 0.046, 0.042, 2.04, (0.0, 0.0, 1.59), mats["street_post"], segs=16))
    for i in range(8):
        ang = math.radians(i * 45.0)
        fx = math.cos(ang) * 0.042
        fy = math.sin(ang) * 0.042
        parts.append(add_cyl("FluteRib", 0.008, 0.007, 1.98, (fx, fy, 1.59), mats["street_post"], segs=8))
    parts.append(add_cyl("UpperRing", 0.062, 0.056, 0.045, (0.0, 0.0, 2.61), mats["brass_ring"], segs=18))

    # Cross-mounted double-sided green reflective street blades stacked cleanly ABOVE post cap
    mat_a = make_image_mat(f"M_{name}_A", OUT_DIR / tex_a, roughness=0.25, clearcoat=0.55)
    mat_b = make_image_mat(f"M_{name}_B", OUT_DIR / tex_b, roughness=0.25, clearcoat=0.55)

    # Lower saddle bracket + primary blade (BladeA at Z=2.79 facing +/-X, completely unobstructed!)
    parts.append(add_box("SaddleA", (0.048, 0.14, 0.036), (0.0, 0.0, 2.648), mats["dark_hw"], bevel=0.004))
    parts.append(add_extruded_sign_plate(
        "BladeA",
        rounded_rect_poly(1.08, 0.25, 0.022, corner_segs=3),
        0.022,
        (0.0, 0.0, 2.79),
        mat_a,
        mats["alum_back"],
        double_sided=True,
    ))
    # Cross-bracket spacer between blades
    parts.append(add_box("CrossSpacer", (0.064, 0.064, 0.048), (0.0, 0.0, 2.936), mats["brass_ring"], bevel=0.005))
    # Secondary perpendicular blade (BladeB at Z=3.085 facing +/-Y, completely unobstructed!)
    blade_b = add_extruded_sign_plate(
        "BladeB",
        rounded_rect_poly(1.08, 0.25, 0.022, corner_segs=3),
        0.022,
        (0.0, 0.0, 3.085),
        mat_b,
        mats["alum_back"],
        double_sided=True,
    )
    blade_b.rotation_euler = (0.0, 0.0, math.pi * 0.5)
    parts.append(blade_b)

    # Decorative acorn/ball finial cap mounted neatly on top of BladeB
    parts.append(add_box("TopSaddle", (0.088, 0.052, 0.026), (0.0, 0.0, 3.22), mats["dark_hw"], bevel=0.004))
    parts.append(add_cyl("FinialNeck", 0.046, 0.028, 0.05, (0.0, 0.0, 3.255), mats["street_post"], segs=16))
    parts.append(add_uv_sphere("FinialBall", 0.056, (0.0, 0.0, 3.33), mats["street_post"], scale=(1.0, 1.0, 1.15), segs=18, rings=12))
    parts.append(add_cyl("FinialTip", 0.018, 0.003, 0.08, (0.0, 0.0, 3.42), mats["brass_ring"], segs=12))

    obj = join_objects(parts, name)
    export_glb(obj, OUT_DIR / f"{name}.glb")
    return obj


def render_contact_sheet(props: dict[str, object]) -> None:
    """Render a clean studio lineup of all generated road props with Blender EEVEE."""
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_EEVEE_NEXT"
    scene.render.resolution_x = 1920
    scene.render.resolution_y = 1080
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.exposure = 0.25

    # Position props neatly facing camera (+X forward toward camera at +X, slight angle for 3D depth)
    # Camera looks from +X toward origin. Traffic light mast arm sweeps to Blender -Y (screen LEFT from +X).
    # Camera at +X looks along -X: +Y is screen RIGHT, -Y is screen LEFT, +Z is UP.
    # Spread all 9 props clearly with zero occlusion:
    # - Left/center front row: Stop + Speed Limit 25/35/45
    # - Right/center back row: 4 Street Signs (double-sided cross blades)
    # - Far right sweeping across top center: Traffic Light Pole & curved mast arm (Z=5.8m)
    placements = {
        "SM_TrafficLight_Pole":      ((-1.4,  4.95, 0.0), math.radians(-16.0)),
        "SM_Sign_Stop":              (( 0.2, -4.45, 0.0), math.radians(8.0)),
        "SM_Sign_SpeedLimit_25":     (( 0.2, -3.50, 0.0), math.radians(5.0)),
        "SM_Sign_SpeedLimit_35":     (( 0.2, -2.58, 0.0), math.radians(2.0)),
        "SM_Sign_SpeedLimit_45":     (( 0.2, -1.66, 0.0), math.radians(0.0)),
        "SM_Sign_Street_Main":       ((-0.2, -0.45, 0.0), math.radians(28.0)),
        "SM_Sign_Street_Enterprise": ((-0.2,  0.80, 0.0), math.radians(-26.0)),
        "SM_Sign_Street_Airport":    ((-0.2,  2.05, 0.0), math.radians(28.0)),
        "SM_Sign_Street_TownHall":   ((-0.2,  3.30, 0.0), math.radians(-26.0)),
    }

    for name, (loc, yaw) in placements.items():
        if name in props:
            obj = props[name]
            obj.location = loc
            obj.rotation_euler = (0.0, 0.0, yaw)

    # Studio asphalt/concrete floor plane
    floor_mat = make_mat("M_StudioFloor", (0.19, 0.21, 0.24, 1.0), metallic=0.0, roughness=0.82)
    bpy.ops.mesh.primitive_plane_add(size=40.0, location=(0.0, 0.0, 0.0))
    floor = bpy.context.active_object
    floor.name = "StudioFloor"
    assign_mat(floor, floor_mat)

    # Soft daylight world sky backdrop
    world = bpy.data.worlds.new("StudioWorld")
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get("Background")
    if bg:
        bg.inputs["Color"].default_value = (0.52, 0.64, 0.78, 1.0)
        bg.inputs["Strength"].default_value = 0.85

    # Key sun + soft cool fill + warm rim
    sun_data = bpy.data.lights.new("KeySun", type="SUN")
    sun_data.energy = 3.2
    sun_data.angle = math.radians(3.5)
    sun = bpy.data.objects.new("KeySun", sun_data)
    sun.rotation_euler = (math.radians(52.0), math.radians(12.0), math.radians(58.0))
    link_obj(sun)

    fill_data = bpy.data.lights.new("FillArea", type="AREA")
    fill_data.energy = 280.0
    fill_data.size = 10.0
    fill_data.color = (0.86, 0.92, 1.0)
    fill = bpy.data.objects.new("FillArea", fill_data)
    fill.location = (8.5, -6.0, 5.2)
    direction = Vector((-1.0, 0.0, 2.2)) - fill.location
    fill.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    link_obj(fill)

    rim_data = bpy.data.lights.new("RimArea", type="AREA")
    rim_data.energy = 240.0
    rim_data.size = 8.0
    rim_data.color = (1.0, 0.95, 0.86)
    rim = bpy.data.objects.new("RimArea", rim_data)
    rim.location = (-7.5, 4.0, 6.0)
    direction = Vector((-1.0, 0.0, 2.6)) - rim.location
    rim.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    link_obj(rim)

    # Camera framed cleanly on full lineup
    cam_data = bpy.data.cameras.new("SheetCam")
    cam_data.lens = 34.0
    cam = bpy.data.objects.new("SheetCam", cam_data)
    cam.location = (12.6, 0.25, 2.95)
    target = Vector((-0.6, 0.25, 2.85))
    cam.rotation_euler = (target - cam.location).to_track_quat("-Z", "Y").to_euler()
    link_obj(cam)
    scene.camera = cam

    CONTACT_SHEET_PATH.parent.mkdir(parents=True, exist_ok=True)
    scene.render.filepath = str(CONTACT_SHEET_PATH)
    bpy.ops.render.render(write_still=True)
    print(f"[render] Saved contact sheet PNG to {CONTACT_SHEET_PATH}")


def main() -> None:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    ensure_textures()
    clear_scene()
    mats = build_shared_materials()

    props = {}
    props["SM_TrafficLight_Pole"] = build_traffic_light_pole(mats)
    props["SM_Sign_Stop"] = build_stop_sign(mats)
    for speed in (25, 35, 45):
        props[f"SM_Sign_SpeedLimit_{speed}"] = build_speed_limit_sign(speed, mats)
    for name, _ta, _tb, file_a, file_b in STREET_SIGNS:
        props[name] = build_street_sign(name, file_a, file_b, mats)

    for name, obj in props.items():
        glb = OUT_DIR / f"{name}.glb"
        size_kb = glb.stat().st_size / 1024.0 if glb.exists() else 0.0
        dims = obj.dimensions
        print(f"[glb] {glb.name:34s} {size_kb:7.1f} KB  dims=({dims.x:.2f}, {dims.y:.2f}, {dims.z:.2f}) m")

    render_contact_sheet(props)
    print("[done] All road prop GLBs, textures, and contact sheet generated.")


if __name__ == "__main__":
    main()
