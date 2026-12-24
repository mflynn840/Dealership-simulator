"""Generate high-quality Taxi, Greyhound Coach Bus, and Regional Airliner GLBs with Blender 4.5.

All output meshes use Unreal-ready proportions in meters with +X forward, +Z up,
and ground contact at Z = 0.0 (except SM_CountyTaxi_Wheel, centered at its axle).
"""

from __future__ import annotations

import math
from pathlib import Path

try:
    import bpy  # type: ignore
    import bmesh  # type: ignore
    from mathutils import Vector  # type: ignore
    IN_BLENDER = True
except ImportError:
    IN_BLENDER = False

ROOT = Path(__file__).resolve().parents[1]
OUT_DIR = ROOT / "Assets" / "Source" / "CountyOpeningVehicles"
PREVIEW_DIR = OUT_DIR / "previews"


def make_mat(name: str, color: tuple[float, float, float, float], metallic: float = 0.0,
             roughness: float = 0.4, emission: tuple[float, float, float, float] | None = None,
             emission_strength: float = 0.0):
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
        if "Coat Weight" in bsdf.inputs and metallic < 0.5 and roughness < 0.35:
            bsdf.inputs["Coat Weight"].default_value = 0.65
            bsdf.inputs["Coat Roughness"].default_value = 0.08
        if emission and "Emission Color" in bsdf.inputs:
            bsdf.inputs["Emission Color"].default_value = emission
            bsdf.inputs["Emission Strength"].default_value = emission_strength
    return mat


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def add_bevel(obj, width: float = 0.03, segments: int = 2):
    mod = obj.modifiers.new(name="Bevel", type="BEVEL")
    mod.width = width
    mod.segments = segments
    mod.limit_method = "ANGLE"
    mod.angle_limit = math.radians(32)
    return mod


def assign_mat(obj, mat):
    if len(obj.data.materials) == 0:
        obj.data.materials.append(mat)
    else:
        obj.data.materials[0] = mat


def shade_smooth(obj):
    for poly in obj.data.polygons:
        poly.use_smooth = True


def add_box(name: str, loc: tuple[float, float, float], dims: tuple[float, float, float],
            mat, rot: tuple[float, float, float] = (0, 0, 0), bevel: float = 0.02, segments: int = 2):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=loc, rotation=rot)
    obj = bpy.context.active_object
    obj.name = name
    obj.scale = (dims[0], dims[1], dims[2])
    bpy.ops.object.transform_apply(scale=True)
    if bevel > 0:
        add_bevel(obj, width=bevel, segments=segments)
        bpy.ops.object.modifier_apply(modifier="Bevel")
    assign_mat(obj, mat)
    shade_smooth(obj)
    return obj


def add_cyl(name: str, loc: tuple[float, float, float], radius: float, depth: float,
            mat, rot: tuple[float, float, float] = (0, 0, 0), verts: int = 32, bevel: float = 0.0):
    bpy.ops.mesh.primitive_cylinder_add(vertices=verts, radius=radius, depth=depth, location=loc, rotation=rot)
    obj = bpy.context.active_object
    obj.name = name
    if bevel > 0:
        add_bevel(obj, width=bevel, segments=2)
        bpy.ops.object.modifier_apply(modifier="Bevel")
    assign_mat(obj, mat)
    shade_smooth(obj)
    return obj


def create_loft_mesh(name: str, profiles: list[tuple[float, list[tuple[float, float]]]], mat,
                     cap_ends: bool = True, smooth: bool = True):
    """Create a closed lofted mesh along X axis from a list of (x, [(y, z), ...]) rings."""
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()
    rings = [[bm.verts.new((x, y, z)) for (y, z) in pts] for x, pts in profiles]
    n = len(rings[0])
    for i in range(len(rings) - 1):
        r0, r1 = rings[i], rings[i + 1]
        for j in range(n):
            jn = (j + 1) % n
            bm.faces.new((r0[j], r1[j], r1[jn], r0[jn]))
    if cap_ends:
        bm.faces.new(reversed(rings[0]))
        bm.faces.new(rings[-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    assign_mat(obj, mat)
    if smooth:
        shade_smooth(obj)
    return obj


def rounded_rect_ring(half_w: float, z_bot: float, z_top: float, r: float, segs: int = 4) -> list[tuple[float, float]]:
    r = min(r, half_w * 0.85, (z_top - z_bot) * 0.45)
    corners = [
        (half_w - r, z_bot + r, -math.pi / 2, 0.0),
        (half_w - r, z_top - r, 0.0, math.pi / 2),
        (-half_w + r, z_top - r, math.pi / 2, math.pi),
        (-half_w + r, z_bot + r, math.pi, 1.5 * math.pi),
    ]
    pts = []
    for cy, cz, a0, a1 in corners:
        for k in range(segs):
            a = a0 + (a1 - a0) * (k / segs)
            pts.append((cy + math.cos(a) * r, cz + math.sin(a) * r))
    return pts


def build_wheel_objects(prefix: str, loc: tuple[float, float, float], radius: float, width: float,
                        tire_mat, rim_mat, hub_mat, dual: bool = False) -> list:
    objs = []
    offsets = [(-width * 0.56), (width * 0.56)] if dual else [0.0]
    side_sign = 1.0 if loc[1] >= 0 else -1.0
    for idx, oy in enumerate(offsets):
        wy = loc[1] + oy
        tire = add_cyl(f"{prefix}_Tire_{idx}", (loc[0], wy, loc[2]), radius, width, tire_mat,
                       rot=(math.pi / 2, 0, 0), verts=36, bevel=width * 0.14)
        objs.append(tire)
        rim = add_cyl(f"{prefix}_Rim_{idx}", (loc[0], wy + side_sign * width * 0.05, loc[2]),
                      radius * 0.62, width * 0.96, rim_mat, rot=(math.pi / 2, 0, 0), verts=28, bevel=0.015)
        objs.append(rim)
        hub = add_cyl(f"{prefix}_Hub_{idx}", (loc[0], wy + side_sign * width * 0.42, loc[2]),
                      radius * 0.22, width * 0.26, hub_mat, rot=(math.pi / 2, 0, 0), verts=20, bevel=0.008)
        objs.append(hub)
        for s in range(5):
            ang = s * (2 * math.pi / 5)
            sy = wy + side_sign * width * 0.48
            sx = loc[0] + math.cos(ang) * radius * 0.34
            sz = loc[2] + math.sin(ang) * radius * 0.34
            spoke = add_box(f"{prefix}_Spoke_{idx}_{s}", (sx, sy, sz),
                            (radius * 0.48, 0.03, radius * 0.11), rim_mat,
                            rot=(0, -ang, 0), bevel=0.006, segments=1)
            objs.append(spoke)
    return objs


def join_objects(objs: list, name: str):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.join()
    joined = bpy.context.active_object
    joined.name = name
    return joined


def export_glb(obj, path: Path):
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


def render_preview(obj, path: Path, cam_loc: tuple[float, float, float], target: tuple[float, float, float]):
    path.parent.mkdir(parents=True, exist_ok=True)
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "MATERIAL"
    scene.display.shading.show_cavity = True
    scene.display.shading.show_shadows = True
    scene.render.resolution_x = 960
    scene.render.resolution_y = 540
    scene.render.image_settings.file_format = "PNG"
    scene.world = bpy.data.worlds.new("PreviewWorld")
    scene.world.color = (0.72, 0.78, 0.86)

    cam_data = bpy.data.cameras.new("Cam")
    cam_data.lens = 42
    cam_obj = bpy.data.objects.new("Cam", cam_data)
    scene.collection.objects.link(cam_obj)
    cam_obj.location = Vector(cam_loc)
    direction = Vector(target) - Vector(cam_loc)
    cam_obj.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    scene.camera = cam_obj
    scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)
    bpy.data.objects.remove(cam_obj, do_unlink=True)
    bpy.data.cameras.remove(cam_data)


def build_taxi():
    clear_scene()
    m_yellow = make_mat("Taxi_Paint_Yellow", (0.95, 0.67, 0.05, 1.0), metallic=0.22, roughness=0.22)
    m_glass = make_mat("Taxi_Glass_Dark", (0.04, 0.07, 0.11, 1.0), metallic=0.1, roughness=0.06)
    m_trim = make_mat("Taxi_Trim_Black", (0.06, 0.06, 0.07, 1.0), metallic=0.15, roughness=0.55)
    m_chrome = make_mat("Taxi_Chrome", (0.82, 0.85, 0.88, 1.0), metallic=0.95, roughness=0.12)
    m_tire = make_mat("Taxi_Tire_Rubber", (0.05, 0.05, 0.055, 1.0), metallic=0.0, roughness=0.88)
    m_rim = make_mat("Taxi_Alloy_Rim", (0.72, 0.74, 0.77, 1.0), metallic=0.85, roughness=0.22)
    m_head = make_mat("Taxi_Headlight", (1.0, 0.96, 0.86, 1.0), metallic=0.0, roughness=0.08,
                      emission=(1.0, 0.95, 0.82, 1.0), emission_strength=3.0)
    m_tail = make_mat("Taxi_Taillight", (0.85, 0.04, 0.03, 1.0), metallic=0.0, roughness=0.15,
                      emission=(0.95, 0.06, 0.03, 1.0), emission_strength=2.2)
    m_sign = make_mat("Taxi_RoofSign", (0.99, 0.88, 0.35, 1.0), metallic=0.0, roughness=0.22,
                      emission=(1.0, 0.88, 0.42, 1.0), emission_strength=1.8)
    m_white = make_mat("Taxi_Checker_White", (0.92, 0.92, 0.92, 1.0), metallic=0.05, roughness=0.35)
    m_plate = make_mat("Taxi_LicensePlate", (0.88, 0.88, 0.82, 1.0), metallic=0.1, roughness=0.38)
    m_amber = make_mat("Taxi_TurnAmber", (0.95, 0.42, 0.02, 1.0), metallic=0.0, roughness=0.18,
                       emission=(0.95, 0.45, 0.04, 1.0), emission_strength=1.2)

    parts = []
    lower_profiles = [
        (-2.36, rounded_rect_ring(0.84, 0.24, 0.78, 0.14)),
        (-2.12, rounded_rect_ring(0.92, 0.22, 0.90, 0.14)),
        (-1.40, rounded_rect_ring(0.93, 0.21, 0.94, 0.13)),
        (0.00,  rounded_rect_ring(0.93, 0.21, 0.93, 0.13)),
        (1.30,  rounded_rect_ring(0.92, 0.21, 0.90, 0.13)),
        (2.08,  rounded_rect_ring(0.88, 0.22, 0.80, 0.15)),
        (2.36,  rounded_rect_ring(0.79, 0.25, 0.68, 0.16)),
    ]
    parts.append(create_loft_mesh("Taxi_LowerBody", lower_profiles, m_yellow))

    # Sculpted greenhouse cabin loft — keep slightly inside the glass band on the sloped ends
    # so the dark raked windshield & rear window show cleanly.
    cabin_profiles = [
        (-1.60, rounded_rect_ring(0.79, 0.88, 0.94, 0.08)),
        (-1.12, rounded_rect_ring(0.74, 0.90, 1.38, 0.13)),
        (-0.35, rounded_rect_ring(0.74, 0.91, 1.44, 0.14)),
        (0.42,  rounded_rect_ring(0.74, 0.91, 1.43, 0.14)),
        (0.98,  rounded_rect_ring(0.77, 0.89, 0.97, 0.10)),
        (1.16,  rounded_rect_ring(0.80, 0.86, 0.92, 0.08)),
    ]
    parts.append(create_loft_mesh("Taxi_Cabin", cabin_profiles, m_yellow))

    glass_profiles = [
        (-1.46, rounded_rect_ring(0.75, 0.95, 1.07, 0.06)),
        (-1.05, rounded_rect_ring(0.77, 0.96, 1.37, 0.08)),
        (-0.35, rounded_rect_ring(0.775, 0.96, 1.39, 0.08)),
        (0.45,  rounded_rect_ring(0.775, 0.96, 1.38, 0.08)),
        (0.96,  rounded_rect_ring(0.78, 0.96, 1.08, 0.06)),
    ]
    parts.append(create_loft_mesh("Taxi_GlassBand", glass_profiles, m_glass))
    # Crisp flush front & rear windshield glass panes
    parts.append(add_box("Taxi_WindshieldF", (0.71, 0.0, 1.19), (0.04, 1.38, 0.56), m_glass, rot=(0, -0.82, 0), bevel=0.015))
    parts.append(add_box("Taxi_WindshieldR", (-1.33, 0.0, 1.18), (0.04, 1.36, 0.52), m_glass, rot=(0, 0.78, 0), bevel=0.015))

    for side in (-1.0, 1.0):
        parts.append(add_box(f"Taxi_BPillar_{side}", (-0.10, side * 0.77, 1.17), (0.10, 0.035, 0.43), m_trim, bevel=0.006))
        parts.append(add_box(f"Taxi_MirrorStalk_{side}", (0.62, side * 0.88, 0.96), (0.06, 0.14, 0.04), m_trim, bevel=0.006))
        parts.append(add_box(f"Taxi_MirrorCap_{side}", (0.60, side * 0.97, 0.98), (0.11, 0.16, 0.09), m_yellow, bevel=0.02))
        parts.append(add_box(f"Taxi_HandleF_{side}", (0.18, side * 0.935, 0.82), (0.16, 0.03, 0.04), m_chrome, bevel=0.006))
        parts.append(add_box(f"Taxi_HandleR_{side}", (-0.78, side * 0.935, 0.82), (0.16, 0.03, 0.04), m_chrome, bevel=0.006))
        parts.append(add_box(f"Taxi_SideTrim_{side}", (-0.05, side * 0.932, 0.56), (2.30, 0.025, 0.045), m_trim, bevel=0.005))
        for i in range(18):
            cx = -1.05 + i * 0.125
            for row in (0, 1):
                mat_c = m_trim if (i + row) % 2 == 0 else m_white
                parts.append(add_box(f"Taxi_Check_{side}_{i}_{row}",
                                     (cx, side * 0.936, 0.655 + row * 0.055),
                                     (0.115, 0.014, 0.05), mat_c, bevel=0.0))
        # Open top fender brow lips (never occluding the alloy wheels/spokes!)
        for wx in (-1.38, 1.44):
            parts.append(add_box(f"Taxi_Brow_{side}_{wx}", (wx, side * 0.925, 0.72), (0.76, 0.05, 0.065), m_trim, bevel=0.015))
            parts.append(add_box(f"Taxi_BrowF_{side}_{wx}", (wx + 0.36, side * 0.925, 0.58), (0.07, 0.05, 0.30), m_trim, bevel=0.012))
            parts.append(add_box(f"Taxi_BrowR_{side}_{wx}", (wx - 0.36, side * 0.925, 0.58), (0.07, 0.05, 0.30), m_trim, bevel=0.012))

    parts.append(add_box("Taxi_BumperF", (2.31, 0.0, 0.33), (0.24, 1.80, 0.20), m_trim, bevel=0.04))
    parts.append(add_box("Taxi_BumperFChrome", (2.40, 0.0, 0.35), (0.06, 1.72, 0.045), m_chrome, bevel=0.01))
    parts.append(add_box("Taxi_GrilleFrame", (2.35, 0.0, 0.56), (0.08, 0.84, 0.20), m_chrome, bevel=0.015))
    parts.append(add_box("Taxi_GrilleMesh", (2.37, 0.0, 0.56), (0.06, 0.78, 0.16), m_trim, bevel=0.008))
    for g in range(-3, 4):
        parts.append(add_box(f"Taxi_GrilleBar_{g}", (2.39, g * 0.10, 0.56), (0.04, 0.018, 0.14), m_chrome, bevel=0.003))
    for side in (-1.0, 1.0):
        parts.append(add_box(f"Taxi_Headlight_{side}", (2.32, side * 0.62, 0.59), (0.12, 0.30, 0.14), m_head, bevel=0.02))
        parts.append(add_box(f"Taxi_TurnF_{side}", (2.29, side * 0.81, 0.58), (0.10, 0.10, 0.12), m_amber, bevel=0.015))
        parts.append(add_box(f"Taxi_Taillight_{side}", (-2.33, side * 0.60, 0.66), (0.12, 0.34, 0.16), m_tail, bevel=0.02))
        parts.append(add_box(f"Taxi_TurnR_{side}", (-2.32, side * 0.80, 0.66), (0.10, 0.10, 0.15), m_amber, bevel=0.015))

    parts.append(add_box("Taxi_BumperR", (-2.32, 0.0, 0.34), (0.24, 1.82, 0.22), m_trim, bevel=0.04))
    parts.append(add_box("Taxi_BumperRChrome", (-2.41, 0.0, 0.36), (0.06, 1.74, 0.045), m_chrome, bevel=0.01))
    parts.append(add_box("Taxi_PlateF", (2.43, 0.0, 0.32), (0.02, 0.32, 0.15), m_plate, bevel=0.005))
    parts.append(add_box("Taxi_PlateR", (-2.37, 0.0, 0.60), (0.03, 0.32, 0.15), m_plate, bevel=0.005))
    parts.append(add_cyl("Taxi_Exhaust", (-2.38, -0.52, 0.20), 0.04, 0.24, m_chrome, rot=(0, math.pi / 2, 0), verts=18))

    parts.append(add_box("Taxi_HoodCrease", (1.60, 0.0, 0.875), (1.10, 0.92, 0.028), m_yellow, rot=(0, 0.075, 0), bevel=0.012))
    parts.append(add_box("Taxi_WiperL", (1.02, -0.26, 0.93), (0.03, 0.44, 0.02), m_trim, rot=(0, 0, 0.15), bevel=0.003))
    parts.append(add_box("Taxi_WiperR", (1.02, 0.28, 0.93), (0.03, 0.44, 0.02), m_trim, rot=(0, 0, 0.12), bevel=0.003))

    parts.append(add_box("Taxi_SignBase", (0.04, 0.0, 1.46), (0.30, 0.82, 0.05), m_trim, bevel=0.012))
    parts.append(add_box("Taxi_SignBox", (0.04, 0.0, 1.56), (0.24, 0.72, 0.16), m_sign, bevel=0.025))
    for side in (-1.0, 1.0):
        parts.append(add_box(f"Taxi_SignCap_{side}", (0.04, side * 0.365, 1.56), (0.25, 0.03, 0.17), m_trim, bevel=0.01))

    # Wheel alone exported separately
    wheel_alone = join_objects(build_wheel_objects("TaxiWheel", (0, 0, 0), 0.35, 0.22, m_tire, m_rim, m_chrome), "SM_CountyTaxi_Wheel")
    export_glb(wheel_alone, OUT_DIR / "SM_CountyTaxi_Wheel.glb")
    bpy.data.objects.remove(wheel_alone, do_unlink=True)

    # Full taxi with 4 upright wheels clearly seated inside the arches
    for wx in (-1.38, 1.44):
        for wy in (-0.86, 0.86):
            parts.extend(build_wheel_objects(f"TaxiW_{wx}_{wy}", (wx, wy, 0.35), 0.35, 0.22, m_tire, m_rim, m_chrome))

    taxi = join_objects(parts, "SM_CountyTaxi")
    export_glb(taxi, OUT_DIR / "SM_CountyTaxi.glb")
    render_preview(taxi, PREVIEW_DIR / "taxi_preview.png", (4.8, -4.6, 2.3), (0.0, 0.0, 0.72))


def build_bus():
    clear_scene()
    m_white = make_mat("Bus_Body_White", (0.91, 0.92, 0.94, 1.0), metallic=0.18, roughness=0.22)
    m_navy = make_mat("Bus_Livery_Navy", (0.05, 0.14, 0.34, 1.0), metallic=0.25, roughness=0.24)
    m_red = make_mat("Bus_Stripe_Red", (0.76, 0.09, 0.11, 1.0), metallic=0.15, roughness=0.28)
    m_glass = make_mat("Bus_Window_Tint", (0.03, 0.05, 0.09, 1.0), metallic=0.12, roughness=0.05)
    m_trim = make_mat("Bus_Trim_Dark", (0.07, 0.07, 0.08, 1.0), metallic=0.1, roughness=0.52)
    m_chrome = make_mat("Bus_Chrome", (0.80, 0.83, 0.86, 1.0), metallic=0.92, roughness=0.15)
    m_tire = make_mat("Bus_Tire", (0.045, 0.045, 0.05, 1.0), metallic=0.0, roughness=0.88)
    m_rim = make_mat("Bus_Rim", (0.72, 0.74, 0.78, 1.0), metallic=0.86, roughness=0.24)
    m_head = make_mat("Bus_Headlight", (1.0, 0.97, 0.86, 1.0), metallic=0.0, roughness=0.08,
                      emission=(1.0, 0.96, 0.84, 1.0), emission_strength=3.0)
    m_tail = make_mat("Bus_Taillight", (0.88, 0.05, 0.04, 1.0), metallic=0.0, roughness=0.15,
                      emission=(0.95, 0.06, 0.04, 1.0), emission_strength=2.2)
    m_led = make_mat("Bus_DestLED", (0.98, 0.56, 0.05, 1.0), metallic=0.0, roughness=0.25,
                     emission=(1.0, 0.58, 0.08, 1.0), emission_strength=2.4)

    parts = []
    coach_profiles = [
        (-6.05, rounded_rect_ring(1.20, 0.42, 3.28, 0.20, 4)),
        (-5.70, rounded_rect_ring(1.27, 0.36, 3.42, 0.22, 4)),
        (4.80,  rounded_rect_ring(1.27, 0.36, 3.42, 0.22, 4)),
        (5.65,  rounded_rect_ring(1.24, 0.36, 3.30, 0.24, 4)),
        (6.05,  rounded_rect_ring(1.16, 0.42, 2.98, 0.26, 4)),
    ]
    parts.append(create_loft_mesh("Bus_Hull", coach_profiles, m_white))

    for side in (-1.0, 1.0):
        parts.append(add_box(f"Bus_SkirtNavy_{side}", (-0.10, side * 1.265, 0.90), (11.30, 0.04, 1.00), m_navy, bevel=0.015))
        parts.append(add_box(f"Bus_StripeRed_{side}", (-0.10, side * 1.278, 1.44), (11.30, 0.025, 0.11), m_red, bevel=0.005))
        parts.append(add_box(f"Bus_BeltChrome_{side}", (-0.10, side * 1.280, 1.54), (11.30, 0.02, 0.045), m_chrome, bevel=0.004))
        parts.append(add_box(f"Bus_WindowStrip_{side}", (-0.08, side * 1.258, 2.38), (10.70, 0.06, 1.28), m_glass, bevel=0.02))
        for m in range(9):
            mx = -5.2 + m * 1.28
            parts.append(add_box(f"Bus_Mullion_{side}_{m}", (mx, side * 1.280, 2.38), (0.09, 0.03, 1.32), m_trim, bevel=0.006))
        for b in range(3):
            bx = -0.7 + b * 1.78
            parts.append(add_box(f"Bus_Bay_{side}_{b}", (bx, side * 1.282, 0.90), (1.64, 0.02, 0.82), m_navy, bevel=0.01))
            parts.append(add_box(f"Bus_BayLatch_{side}_{b}", (bx, side * 1.296, 0.64), (0.14, 0.02, 0.05), m_chrome, bevel=0.004))
        parts.append(add_box(f"Bus_MirrorArm_{side}", (5.88, side * 1.32, 2.38), (0.42, 0.34, 0.06), m_trim, bevel=0.01))
        parts.append(add_box(f"Bus_MirrorHousing_{side}", (6.05, side * 1.52, 2.18), (0.16, 0.14, 0.56), m_trim, bevel=0.025))
        for lx in (-5.0, -1.6, 1.8, 4.9):
            parts.append(add_box(f"Bus_Marker_{side}_{lx}", (lx, side * 1.285, 0.52), (0.12, 0.02, 0.05), m_led, bevel=0.005))

    parts.append(add_box("Bus_FrontGlass", (6.00, 0.0, 2.24), (0.20, 2.34, 1.38), m_glass, rot=(0, -0.09, 0), bevel=0.02))
    parts.append(add_box("Bus_DestBox", (5.88, 0.0, 3.04), (0.16, 1.80, 0.24), m_trim, rot=(0, -0.12, 0), bevel=0.015))
    parts.append(add_box("Bus_DestLED", (5.96, 0.0, 3.04), (0.04, 1.58, 0.14), m_led, rot=(0, -0.12, 0), bevel=0.006))
    parts.append(add_box("Bus_FrontNavy", (6.04, 0.0, 0.96), (0.12, 2.40, 0.92), m_navy, bevel=0.02))
    parts.append(add_box("Bus_FrontBumper", (6.09, 0.0, 0.48), (0.22, 2.48, 0.28), m_trim, bevel=0.04))
    parts.append(add_box("Bus_RearBumper", (-6.08, 0.0, 0.48), (0.22, 2.48, 0.28), m_trim, bevel=0.04))
    parts.append(add_box("Bus_RearNavy", (-6.04, 0.0, 1.15), (0.10, 2.40, 1.20), m_navy, bevel=0.02))
    parts.append(add_box("Bus_RearWindow", (-6.03, 0.0, 2.46), (0.08, 1.96, 0.72), m_glass, bevel=0.015))
    for v in range(6):
        parts.append(add_box(f"Bus_Vent_{v}", (-6.09, 0.0, 0.85 + v * 0.12), (0.04, 1.32, 0.05), m_trim, bevel=0.004))

    for side in (-1.0, 1.0):
        parts.append(add_box(f"Bus_Headlight_{side}", (6.08, side * 0.88, 0.88), (0.10, 0.38, 0.18), m_head, bevel=0.02))
        parts.append(add_box(f"Bus_Fog_{side}", (6.11, side * 0.88, 0.50), (0.08, 0.22, 0.12), m_head, bevel=0.015))
        parts.append(add_box(f"Bus_Taillight_{side}", (-6.08, side * 0.92, 1.22), (0.10, 0.26, 0.48), m_tail, bevel=0.02))

    parts.append(add_box("Bus_DoorFrame", (4.55, -1.275, 1.46), (0.98, 0.04, 2.18), m_trim, bevel=0.01))
    parts.append(add_box("Bus_DoorGlass", (4.55, -1.288, 1.72), (0.76, 0.03, 1.46), m_glass, bevel=0.01))

    for ax in (-2.4, 1.2, 3.6):
        parts.append(add_box(f"Bus_AC_{ax}", (ax, 0.0, 3.52), (1.75, 1.42, 0.22), m_white, bevel=0.05))
        parts.append(add_box(f"Bus_ACGrille_{ax}", (ax, 0.0, 3.635), (1.20, 0.98, 0.025), m_trim, bevel=0.008))

    wheel_r = 0.51
    for side in (-1.0, 1.0):
        parts.extend(build_wheel_objects(f"BusW_F_{side}", (3.65, side * 1.18, wheel_r), wheel_r, 0.30, m_tire, m_rim, m_chrome))
        parts.extend(build_wheel_objects(f"BusW_D_{side}", (-2.55, side * 1.08, wheel_r), wheel_r, 0.26, m_tire, m_rim, m_chrome, dual=True))
        parts.extend(build_wheel_objects(f"BusW_T_{side}", (-4.05, side * 1.18, wheel_r), wheel_r, 0.28, m_tire, m_rim, m_chrome))

    bus = join_objects(parts, "SM_CountyGreyhoundBus")
    export_glb(bus, OUT_DIR / "SM_CountyGreyhoundBus.glb")
    render_preview(bus, PREVIEW_DIR / "bus_preview.png", (10.5, -10.5, 4.0), (0.0, 0.0, 1.7))


def circle_ring(ry: float, rz: float, zc: float, verts: int = 32) -> list[tuple[float, float]]:
    return [(math.cos(2 * math.pi * i / verts) * ry, zc + math.sin(2 * math.pi * i / verts) * rz) for i in range(verts)]


def create_wing_half(name: str, side: float, z_root: float, mat):
    def airfoil_pts(x_lead: float, chord: float, thick: float, y: float, z_mid: float):
        u = [0.0, 0.12, 0.32, 0.62, 0.88, 1.0, 0.88, 0.62, 0.32, 0.12]
        t = [0.0, 0.50, 0.62, 0.42, 0.14, 0.0, -0.10, -0.26, -0.34, -0.28]
        return [(x_lead - chord * ui, y, z_mid + thick * ti) for ui, ti in zip(u, t)]

    stations = [
        airfoil_pts(2.40, 4.65, 0.58, side * 1.05, z_root),
        airfoil_pts(0.65, 3.25, 0.38, side * 5.20, z_root + 0.38),
        airfoil_pts(-1.55, 1.95, 0.22, side * 10.60, z_root + 0.90),
    ]
    mesh = bpy.data.meshes.new(name)
    bm = bmesh.new()
    rings = [[bm.verts.new(p) for p in st] for st in stations]
    n = len(rings[0])
    for i in range(len(rings) - 1):
        r0, r1 = rings[i], rings[i + 1]
        for j in range(n):
            jn = (j + 1) % n
            bm.faces.new((r0[j], r1[j], r1[jn], r0[jn]) if side > 0 else (r0[jn], r1[jn], r1[j], r0[j]))
    bm.faces.new(reversed(rings[0]) if side > 0 else rings[0])
    bm.faces.new(rings[-1] if side > 0 else reversed(rings[-1]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    assign_mat(obj, mat)
    shade_smooth(obj)
    return obj


def build_airliner():
    clear_scene()
    m_white = make_mat("Air_Fuselage_White", (0.94, 0.95, 0.96, 1.0), metallic=0.18, roughness=0.18)
    m_blue = make_mat("Air_Livery_Blue", (0.06, 0.21, 0.48, 1.0), metallic=0.30, roughness=0.22)
    m_gold = make_mat("Air_Livery_Gold", (0.86, 0.64, 0.14, 1.0), metallic=0.55, roughness=0.26)
    m_silver = make_mat("Air_Metal_Silver", (0.76, 0.79, 0.83, 1.0), metallic=0.90, roughness=0.20)
    m_dark = make_mat("Air_Engine_Dark", (0.08, 0.09, 0.11, 1.0), metallic=0.55, roughness=0.40)
    m_glass = make_mat("Air_Glass_Dark", (0.03, 0.06, 0.10, 1.0), metallic=0.15, roughness=0.05)
    m_tire = make_mat("Air_Tire", (0.05, 0.05, 0.055, 1.0), metallic=0.0, roughness=0.88)

    parts = []
    zc = 2.65
    fuse_profiles = [
        (-12.20, circle_ring(0.14, 0.16, zc + 0.42)),
        (-11.40, circle_ring(0.45, 0.50, zc + 0.34)),
        (-9.80,  circle_ring(0.92, 0.98, zc + 0.20)),
        (-7.20,  circle_ring(1.42, 1.48, zc + 0.05)),
        (-5.20,  circle_ring(1.56, 1.62, zc)),
        (6.40,   circle_ring(1.56, 1.62, zc)),
        (7.70,   circle_ring(1.48, 1.52, zc - 0.02)),
        (8.90,   circle_ring(1.26, 1.28, zc - 0.08)),
        (10.00,  circle_ring(0.88, 0.86, zc - 0.18)),
        (10.85,  circle_ring(0.44, 0.42, zc - 0.26)),
        (11.35,  circle_ring(0.10, 0.10, zc - 0.30)),
    ]
    parts.append(create_loft_mesh("Air_Fuselage", fuse_profiles, m_white))

    belly_profiles = [
        (-3.20, rounded_rect_ring(1.10, zc - 1.72, zc - 0.90, 0.30)),
        (-1.20, rounded_rect_ring(1.58, zc - 1.82, zc - 0.70, 0.35)),
        (1.60,  rounded_rect_ring(1.56, zc - 1.82, zc - 0.70, 0.35)),
        (3.20,  rounded_rect_ring(1.05, zc - 1.70, zc - 0.90, 0.30)),
    ]
    parts.append(create_loft_mesh("Air_BellyFairing", belly_profiles, m_silver))

    # Crisp dark wrap-around cockpit windshield visor sitting cleanly on the forward fuselage curve
    cockpit_profiles = [
        (7.70, rounded_rect_ring(1.42, zc + 0.36, zc + 0.86, 0.22)),
        (8.40, rounded_rect_ring(1.30, zc + 0.34, zc + 0.82, 0.20)),
        (9.10, rounded_rect_ring(1.06, zc + 0.28, zc + 0.70, 0.18)),
        (9.45, rounded_rect_ring(0.84, zc + 0.22, zc + 0.54, 0.16)),
    ]
    parts.append(create_loft_mesh("Air_CockpitGlass", cockpit_profiles, m_glass))

    for side in (-1.0, 1.0):
        parts.append(add_box(f"Air_StripeBlue_{side}", (-0.10, side * 1.565, zc - 0.08), (11.80, 0.04, 0.24), m_blue, bevel=0.005))
        parts.append(add_box(f"Air_StripeGold_{side}", (-0.10, side * 1.572, zc + 0.08), (11.80, 0.03, 0.07), m_gold, bevel=0.003))
        for w in range(15):
            wx = -5.0 + w * 0.78
            parts.append(add_box(f"Air_Win_{side}_{w}", (wx, side * 1.565, zc + 0.34), (0.28, 0.05, 0.38),
                                 m_glass, bevel=0.06, segments=2))

        parts.append(create_wing_half(f"Air_Wing_{side}", side, zc - 1.05, m_white))
        parts.append(add_box(f"Air_Winglet_{side}", (-2.85, side * 10.75, zc + 0.85),
                             (1.45, 0.14, 1.95), m_blue, rot=(side * -0.18, -0.45, 0), bevel=0.03))
        # Flap track fairings mounted cleanly UNDER the swept trailing edge
        for fy, fx, fl in [(3.4, -2.1, 1.4), (6.0, -3.1, 1.15), (8.2, -3.8, 0.90)]:
            parts.append(add_cyl(f"Air_Flap_{side}_{fy}", (fx, side * fy, zc - 1.38 + fy * 0.095),
                                 0.14, fl, m_silver, rot=(0, math.pi / 2, 0), verts=14))
        ey = side * 4.25
        ez = zc - 1.62
        parts.append(add_box(f"Air_Pylon_{side}", (0.85, ey, ez + 0.85), (2.35, 0.24, 0.82), m_silver, bevel=0.03))
        parts.append(add_cyl(f"Air_Nacelle_{side}", (1.15, ey, ez), 0.78, 2.75, m_blue, rot=(0, math.pi / 2, 0), verts=32, bevel=0.08))
        parts.append(add_cyl(f"Air_IntakeLip_{side}", (2.48, ey, ez), 0.76, 0.24, m_silver, rot=(0, math.pi / 2, 0), verts=32, bevel=0.04))
        parts.append(add_cyl(f"Air_IntakeCore_{side}", (2.38, ey, ez), 0.64, 0.18, m_dark, rot=(0, math.pi / 2, 0), verts=28))
        parts.append(add_cyl(f"Air_Spinner_{side}", (2.45, ey, ez), 0.19, 0.42, m_silver, rot=(0, math.pi / 2, 0), verts=20))
        parts.append(add_cyl(f"Air_Exhaust_{side}", (-0.32, ey, ez), 0.56, 0.78, m_dark, rot=(0, math.pi / 2, 0), verts=24))
        parts.append(add_cyl(f"Air_ExhaustCone_{side}", (-0.75, ey, ez), 0.24, 0.65, m_silver, rot=(0, math.pi / 2, 0), verts=18))
        parts.append(add_box(f"Air_HStab_{side}", (-9.85, side * 2.35, zc + 0.48),
                             (1.85, 4.15, 0.16), m_white, rot=(side * -0.05, 0, side * 0.48), bevel=0.04))

    tail_profiles = [
        (-7.60, rounded_rect_ring(0.18, zc + 1.05, zc + 1.45, 0.08)),
        (-8.65, rounded_rect_ring(0.17, zc + 0.90, zc + 3.40, 0.08)),
        (-9.95, rounded_rect_ring(0.15, zc + 0.65, zc + 5.20, 0.07)),
        (-11.20, rounded_rect_ring(0.11, zc + 0.45, zc + 5.20, 0.06)),
        (-11.55, rounded_rect_ring(0.08, zc + 0.45, zc + 3.10, 0.05)),
        (-11.60, rounded_rect_ring(0.10, zc + 0.45, zc + 1.05, 0.05)),
    ]
    parts.append(create_loft_mesh("Air_VTail", tail_profiles, m_blue))
    parts.append(add_box("Air_TailStripe", (-10.05, 0.0, zc + 3.65), (2.35, 0.34, 0.26), m_gold, rot=(0, 0.56, 0), bevel=0.02))

    parts.append(add_cyl("Air_NoseStrut", (7.65, 0.0, 0.90), 0.09, 1.30, m_silver, verts=16))
    parts.extend(build_wheel_objects("Air_NoseW", (7.65, 0.0, 0.36), 0.36, 0.20, m_tire, m_silver, m_dark, dual=True))
    for side in (-1.0, 1.0):
        parts.append(add_cyl(f"Air_MainStrut_{side}", (-0.55, side * 2.55, 1.02), 0.13, 1.45, m_silver, verts=18))
        parts.extend(build_wheel_objects(f"Air_MainW_{side}", (-0.55, side * 2.55, 0.48), 0.48, 0.26, m_tire, m_silver, m_dark, dual=True))

    plane = join_objects(parts, "SM_CountyAirliner")
    export_glb(plane, OUT_DIR / "SM_CountyAirliner.glb")
    render_preview(plane, PREVIEW_DIR / "airliner_preview.png", (18.5, -20.5, 9.5), (-0.5, 0.0, 2.2))


def main():
    if not IN_BLENDER:
        import subprocess
        blender = "/home/michael/.local/opt/blender-4.5.17/blender"
        cmd = [blender, "--background", "--python", str(Path(__file__).resolve())]
        raise SystemExit(subprocess.call(cmd))
    build_taxi()
    build_bus()
    build_airliner()
    print(f"Generated GLBs and previews in {OUT_DIR}")


if __name__ == "__main__":
    main()
