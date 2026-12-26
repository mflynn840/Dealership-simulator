"""Wave 7 Track F: Import road prop GLBs, clear road foliage, expand grounded forests,
populate the real road network with signs/signals, and verify ACountyRegionalAirport placement.

Run on Windows UE 5.9 Editor:
  UnrealEditor-Cmd.exe <project> -ExecutePythonScript=Scripts/unreal/populate_roads_and_clean_foliage.py

Outputs:
  /Game/County/Environment/RoadProps/SM_*
  Saved/CountyWorld/wave7_roads_and_foliage_report.json
"""

from __future__ import annotations

import json
import math
import random
from collections import Counter, defaultdict
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
MAP_PATH = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
LAYOUT_PATH = PROJECT_ROOT / "Config/CountyWorld/county_layout_v1.json"
GLB_DIR = PROJECT_ROOT / "Assets/Source/CountyRoadProps"
ROAD_PROP_DEST = "/Game/County/Environment/RoadProps"
REPORT_PATH = PROJECT_ROOT / "Saved/CountyWorld/wave7_roads_and_foliage_report.json"

DEFAULT_ANCHOR_CM = (-1420.0, 9021.0, 568.0)
ROAD_WIDTH_METERS = {
    "highway": 16.0,
    "major_arterial": 14.0,
    "collector": 10.0,
    "rural": 8.0,
    "industrial": 10.0,
}

PROP_NAMES = (
    "SM_TrafficLight_Pole",
    "SM_Sign_Stop",
    "SM_Sign_SpeedLimit_25",
    "SM_Sign_SpeedLimit_35",
    "SM_Sign_SpeedLimit_45",
    "SM_Sign_Street_Main",
    "SM_Sign_Street_Enterprise",
    "SM_Sign_Street_Airport",
    "SM_Sign_Street_TownHall",
)

TREE_ROOT = "/Game/County/Environment/Trees/Meshes"
FALLBACK_FOLIAGE_ROOT = "/Game/County/Foliage"
TREE_ASSET_NAMES = tuple(
    [f"SM_CountyFabTree_Acacia{i:02d}" for i in range(1, 7)]
    + [f"SM_CountyFabTree_JuniperTree{i:02d}" for i in range(1, 6)]
    + [f"SM_CountyFabTree_PineTree{i:02d}" for i in range(1, 6)]
    + [f"SM_CountyGermanForest_Tree{t}_{s}" for t in range(1, 5) for s in ("Big", "Mid", "Small")]
)

OWNED_PROP_TAG = "Wave7RoadPropV1"
OWNED_FOREST_TAG = "Wave7ForestExpansionV1"
OWNED_FOREST_PREFIX = "CountyWorldHISM_Wave7Forest"

WORLD_STATIC_TYPES = [unreal.ObjectTypeQuery.ECC_WORLD_STATIC]

PIN_KEYWORDS = (
    "tree",
    "foliage",
    "bush",
    "grass",
    "forest",
    "landscape",
    "roadv1",
    "countyworldhism",
    "wave7",
    "airport",
    "townhall",
    "dealership",
    "genbldg",
    "building",
    "house",
    "commercial",
    "civic",
)

ROAD_KEYWORDS = (
    "roadv1_",
    "sm_track_",
    "asphalt",
    "highway",
    "countyroad",
    "mi_mt00036",
)

TREE_KEYWORDS = (
    "tree",
    "pine",
    "oak",
    "birch",
    "maple",
    "spruce",
    "acacia",
    "juniper",
    "forest",
)

GRASS_KEYWORDS = (
    "grass",
    "fern",
    "weed",
    "flower",
)

BUSH_KEYWORDS = (
    "bush",
    "shrub",
    "hedge",
)

# Airport footprint from Source/TP_VehicleAdv/Opening/CountyRegionalAirport.cpp (local cm)
# Terminal: X [-900, 900], Y [0, 3000]
# Apron:    X [-2600, 2600], Y [2400, 4200]
# Runway:   X [-16500, 9500], Y [4030, 5430]
AIRPORT_LOCAL_MIN_X = -17500.0
AIRPORT_LOCAL_MAX_X = 10500.0
AIRPORT_LOCAL_MIN_Y = -600.0
AIRPORT_LOCAL_MAX_Y = 6200.0

SIGNALIZED_NODES = {
    "road.commercial",
    "road.downtown",
    "road.campus",
    "road.north_residential",
    "road.civic.north",
    "road.industrial",
}

STREET_SIGN_ASSIGNMENTS = {
    "road.downtown": "SM_Sign_Street_Main",
    "road.campus": "SM_Sign_Street_Main",
    "road.commercial": "SM_Sign_Street_Main",
    "road.north_residential": "SM_Sign_Street_Enterprise",
    "road.civic.northeast": "SM_Sign_Street_Enterprise",
    "road.civic.east": "SM_Sign_Street_Enterprise",
    "road.civic.west": "SM_Sign_Street_TownHall",
    "road.civic.south": "SM_Sign_Street_TownHall",
    "road.civic.middle.west": "SM_Sign_Street_TownHall",
    "road.civic.north": "SM_Sign_Street_TownHall",
}


# ---------------------------------------------------------------------------
# Generic Unreal helpers
# ---------------------------------------------------------------------------

def _get_editor_world():
    editor_sub = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = editor_sub.get_editor_world()
    if world is None or world.get_name() != "Lvl_CountyDrivingSandbox":
        unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(MAP_PATH)
        world = editor_sub.get_editor_world()
    if world is None or world.get_name() != "Lvl_CountyDrivingSandbox":
        raise RuntimeError(f"Could not load expected map {MAP_PATH}")
    return world


def _pin_relevant_actors() -> int:
    partition = unreal.WorldPartitionBlueprintLibrary
    descs = partition.get_actor_descs() or []
    guids = []
    for desc in descs:
        label = str(desc.label).lower()
        name = str(desc.name).lower()
        actor_class = ""
        try:
            actor_class = str(desc.get_editor_property("class")).lower()
        except Exception:
            pass
        combined = f"{label} {name} {actor_class}"
        if any(kw in combined for kw in PIN_KEYWORDS):
            guids.append(desc.guid)
    for start in range(0, len(guids), 16):
        partition.pin_actors(guids[start : start + 16])
    return len(guids)


def _tag_strings(actor: unreal.Actor | None) -> set[str]:
    if actor is None:
        return set()
    try:
        return {str(t).lower() for t in (actor.get_editor_property("tags") or ())}
    except Exception:
        return set()


def _mesh_name_for_comp(comp) -> str:
    if comp is None:
        return ""
    try:
        mesh = comp.static_mesh
        if mesh is not None:
            return mesh.get_name().lower()
    except Exception:
        pass
    try:
        mesh = comp.get_editor_property("static_mesh")
        if mesh is not None:
            return mesh.get_name().lower()
    except Exception:
        pass
    return ""


def _actor_label_low(actor: unreal.Actor | None) -> str:
    if actor is None:
        return ""
    try:
        return actor.get_actor_label().lower()
    except Exception:
        return ""


def _classify_foliage_name(text: str) -> str | None:
    low = text.lower()
    if any(kw in low for kw in GRASS_KEYWORDS):
        return "grass"
    if any(kw in low for kw in BUSH_KEYWORDS):
        return "bush"
    if any(kw in low for kw in TREE_KEYWORDS):
        return "tree"
    return None


def _is_road_hit(hit_actor, hit_comp) -> bool:
    if hit_actor is None:
        return False
    label = _actor_label_low(hit_actor)
    if any(kw in label for kw in ROAD_KEYWORDS):
        return True
    tags = _tag_strings(hit_actor)
    if "countyroadsurfacev1" in tags or any(t.startswith("countyroadid_") for t in tags):
        return True
    if hit_comp is not None:
        mesh_name = _mesh_name_for_comp(hit_comp)
        if any(kw in mesh_name for kw in ROAD_KEYWORDS):
            return True
    return False


def _is_landscape_or_terrain(hit_actor) -> bool:
    if hit_actor is None:
        return False
    cls_name = hit_actor.get_class().get_name().lower()
    if "landscape" in cls_name:
        return True
    label = _actor_label_low(hit_actor)
    return "landscape" in label or "terrain" in label


def _is_ignorable_for_ground_trace(actor) -> bool:
    if actor is None:
        return True
    cls_name = actor.get_class().get_name().lower()
    if any(k in cls_name for k in ("character", "pawn", "vehicle", "instancedfoliage", "countytownhall", "countyquestcontact")):
        return True
    tags = _tag_strings(actor)
    if OWNED_PROP_TAG.lower() in tags or OWNED_FOREST_TAG.lower() in tags:
        return True
    label = _actor_label_low(actor)
    if label.startswith("countyworldhism_"):
        return True
    if isinstance(actor, unreal.StaticMeshActor):
        smc = actor.static_mesh_component
        if smc is not None and _classify_foliage_name(f"{label} {_mesh_name_for_comp(smc)}") is not None:
            return True
    return False


def _trace_ground_at(
    world,
    x: float,
    y: float,
    start_z: float = 12000.0,
    end_z: float = -4000.0,
    ignore_actors: list | None = None,
) -> tuple[float | None, bool, bool, float, str]:
    """Return (impact_z, is_road, is_landscape, normal_z, hit_label)."""
    start = unreal.Vector(float(x), float(y), float(start_z))
    end = unreal.Vector(float(x), float(y), float(end_z))
    active_ignore = list(ignore_actors) if ignore_actors and len(ignore_actors) <= 128 else []
    extra_ignored = []

    for _attempt in range(3):
        hits = None
        try:
            hits = unreal.SystemLibrary.line_trace_multi_for_objects(
                world,
                start,
                end,
                WORLD_STATIC_TYPES,
                False,
                active_ignore,
                unreal.DrawDebugTrace.NONE,
                False,
            )
        except Exception:
            hits = None

        if hits:
            best_ground = None
            saw_road = False
            road_z = None
            blocker_to_skip = None
            for hit in hits:
                ht = hit.to_tuple()
                if not ht or not ht[0]:
                    continue
                impact_z = float(ht[5].z)
                normal_z = float(ht[7].z)
                hit_actor = ht[9]
                hit_comp = ht[10]
                if _is_ignorable_for_ground_trace(hit_actor):
                    if blocker_to_skip is None and hit_actor is not None:
                        blocker_to_skip = hit_actor
                    continue
                if _is_road_hit(hit_actor, hit_comp):
                    saw_road = True
                    if road_z is None or impact_z > road_z:
                        road_z = impact_z
                    continue
                if normal_z < 0.25:
                    continue
                is_land = _is_landscape_or_terrain(hit_actor)
                candidate = (is_land, impact_z, normal_z, _actor_label_low(hit_actor))
                if best_ground is None:
                    best_ground = candidate
                elif is_land and not best_ground[0] and impact_z >= best_ground[1] - 150.0:
                    best_ground = candidate
                elif best_ground[0] == is_land and impact_z > best_ground[1]:
                    best_ground = candidate
                elif not is_land and best_ground[0] and impact_z > best_ground[1] + 150.0:
                    best_ground = candidate

            if saw_road and (best_ground is None or (road_z is not None and road_z >= best_ground[1] - 45.0)):
                return (road_z if road_z is not None else best_ground[1], True, False, 1.0, "road")
            if best_ground is not None:
                return (best_ground[1], False, best_ground[0], best_ground[2], best_ground[3])
            if blocker_to_skip is not None and blocker_to_skip not in extra_ignored:
                extra_ignored.append(blocker_to_skip)
                active_ignore.append(blocker_to_skip)
                continue
        break

    # Single-trace fallback
    hit = unreal.SystemLibrary.line_trace_single_for_objects(
        world, start, end, WORLD_STATIC_TYPES, False, active_ignore, unreal.DrawDebugTrace.NONE, False
    )
    if not hit:
        return (None, False, False, 0.0, "")
    ht = hit.to_tuple()
    if not ht or not ht[0]:
        return (None, False, False, 0.0, "")
    hit_actor = ht[9]
    hit_comp = ht[10]
    if _is_ignorable_for_ground_trace(hit_actor):
        return (None, False, False, 0.0, "")
    return (
        float(ht[5].z),
        _is_road_hit(hit_actor, hit_comp),
        _is_landscape_or_terrain(hit_actor),
        float(ht[7].z),
        _actor_label_low(hit_actor),
    )


def _dist_point_to_segment_2d(px: float, py: float, ax: float, ay: float, bx: float, by: float) -> float:
    dx = bx - ax
    dy = by - ay
    denom = dx * dx + dy * dy
    if denom <= 1e-6:
        return math.hypot(px - ax, py - ay)
    t = max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / denom))
    cx = ax + t * dx
    cy = ay + t * dy
    return math.hypot(px - cx, py - cy)


def _point_in_polygon(px: float, py: float, poly: list[list[float]]) -> bool:
    inside = False
    n = len(poly)
    j = n - 1
    for i in range(n):
        xi, yi = float(poly[i][0]), float(poly[i][1])
        xj, yj = float(poly[j][0]), float(poly[j][1])
        intersects = ((yi > py) != (yj > py)) and (
            px < (xj - xi) * (py - yi) / ((yj - yi) + 1e-12) + xi
        )
        if intersects:
            inside = not inside
        j = i
    return inside


def _build_road_geometry(layout: dict[str, Any]) -> tuple[tuple[float, float, float], list[dict[str, Any]], dict[str, dict[str, Any]]]:
    origin = layout["coordinate_frame"]["unreal_world_origin_cm"]
    anchor = (float(origin["x"]), float(origin["y"]), float(origin["z"]))

    segments = []
    for seg in layout["road_graph"]["segments"]:
        pts_world = [
            (anchor[0] + float(p[0]) * 100.0, anchor[1] + float(p[1]) * 100.0)
            for p in seg["points_local_m"]
        ]
        road_class = str(seg.get("class", "collector"))
        width_cm = ROAD_WIDTH_METERS.get(road_class, 10.0) * 100.0
        segments.append({
            "road_id": str(seg["road_id"]),
            "name": str(seg.get("name", "")),
            "class": road_class,
            "width_cm": width_cm,
            "half_width_cm": width_cm * 0.5,
            "points_cm": pts_world,
        })

    nodes: dict[str, dict[str, Any]] = {}
    for node in layout["road_graph"]["nodes"]:
        nid = str(node["node_id"])
        px, py = float(node["position_local_m"][0]), float(node["position_local_m"][1])
        nodes[nid] = {
            "node_id": nid,
            "kind": str(node.get("kind", "")),
            "x": anchor[0] + px * 100.0,
            "y": anchor[1] + py * 100.0,
            "approaches": [],  # list of (unit_dx_away_from_node, unit_dy_away_from_node, seg_info)
        }

    # Attach incident segment departure vectors to each matching node
    for seg in segments:
        pts = seg["points_cm"]
        if len(pts) < 2:
            continue
        start_pt, start_next = pts[0], pts[1]
        end_pt, end_prev = pts[-1], pts[-2]
        for nid, ninfo in nodes.items():
            nx, ny = ninfo["x"], ninfo["y"]
            if math.hypot(start_pt[0] - nx, start_pt[1] - ny) < 120.0:
                dx, dy = start_next[0] - start_pt[0], start_next[1] - start_pt[1]
                ln = math.hypot(dx, dy)
                if ln > 1.0:
                    ninfo["approaches"].append((dx / ln, dy / ln, seg))
            if math.hypot(end_pt[0] - nx, end_pt[1] - ny) < 120.0:
                dx, dy = end_prev[0] - end_pt[0], end_prev[1] - end_pt[1]
                ln = math.hypot(dx, dy)
                if ln > 1.0:
                    ninfo["approaches"].append((dx / ln, dy / ln, seg))

    return anchor, segments, nodes


def _min_edge_clearance_cm(x: float, y: float, segments: list[dict[str, Any]]) -> float:
    """Distance in cm from point (x, y) to the nearest asphalt road EDGE (negative = on road)."""
    best = 1e12
    for seg in segments:
        hw = seg["half_width_cm"]
        pts = seg["points_cm"]
        for (ax, ay), (bx, by) in zip(pts, pts[1:]):
            d = _dist_point_to_segment_2d(x, y, ax, ay, bx, by) - hw
            if d < best:
                best = d
    return best


def _local_to_world_rot(origin_x: float, origin_y: float, yaw_deg: float, lx: float, ly: float) -> tuple[float, float]:
    rad = math.radians(yaw_deg)
    c, s = math.cos(rad), math.sin(rad)
    return origin_x + lx * c - ly * s, origin_y + lx * s + ly * c


def _airport_footprint_rect_hits_roads(
    ax: float,
    ay: float,
    yaw_deg: float,
    segments: list[dict[str, Any]],
    extra_pad_cm: float = 1400.0,
) -> bool:
    """Conservative oriented-box check: sample perimeter + interior grid against road edges."""
    xs = [AIRPORT_LOCAL_MIN_X + i * 2500.0 for i in range(int((AIRPORT_LOCAL_MAX_X - AIRPORT_LOCAL_MIN_X) // 2500.0) + 1)]
    xs.append(AIRPORT_LOCAL_MAX_X)
    ys = [AIRPORT_LOCAL_MIN_Y, 1200.0, 3000.0, 4600.0, AIRPORT_LOCAL_MAX_Y]
    for lx in xs:
        for ly in ys:
            wx, wy = _local_to_world_rot(ax, ay, yaw_deg, lx, ly)
            if _min_edge_clearance_cm(wx, wy, segments) < extra_pad_cm:
                return True
    return False


def _point_in_airport_footprint(wx: float, wy: float, airport_pose: tuple[float, float, float] | None, pad_cm: float = 1600.0) -> bool:
    if airport_pose is None:
        return False
    ax, ay, yaw_deg = airport_pose
    rad = math.radians(-yaw_deg)
    dx, dy = wx - ax, wy - ay
    lx = dx * math.cos(rad) - dy * math.sin(rad)
    ly = dx * math.sin(rad) + dy * math.cos(rad)
    return (
        AIRPORT_LOCAL_MIN_X - pad_cm <= lx <= AIRPORT_LOCAL_MAX_X + pad_cm
        and AIRPORT_LOCAL_MIN_Y - pad_cm <= ly <= AIRPORT_LOCAL_MAX_Y + pad_cm
    )


# ---------------------------------------------------------------------------
# Step A: Import GLB road props
# ---------------------------------------------------------------------------

def import_road_props() -> dict[str, dict[str, Any]]:
    unreal.EditorAssetLibrary.make_directory(ROAD_PROP_DEST)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    imported_info: dict[str, dict[str, Any]] = {}

    for name in PROP_NAMES:
        source = GLB_DIR / f"{name}.glb"
        if not source.is_file():
            raise RuntimeError(f"Missing road prop GLB: {source}")

        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(source))
        task.set_editor_property("destination_path", ROAD_PROP_DEST)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", True)
        asset_tools.import_asset_tasks([task])

        meshes = [obj for obj in task.get_objects() if isinstance(obj, unreal.StaticMesh)]
        if not meshes:
            raise RuntimeError(
                f"No StaticMesh imported from {source}; paths={task.get_editor_property('imported_object_paths')}"
            )
        mesh = meshes[0]
        target_path = f"{ROAD_PROP_DEST}/{name}"
        target_obj = f"{target_path}.{name}"
        if mesh.get_path_name() != target_obj:
            if unreal.EditorAssetLibrary.does_asset_exist(target_path):
                unreal.EditorAssetLibrary.delete_asset(target_path)
            if not unreal.EditorAssetLibrary.rename_asset(mesh.get_path_name(), target_path):
                raise RuntimeError(f"Could not rename {mesh.get_path_name()} -> {target_path}")
            mesh = unreal.load_asset(target_path)

        # Ensure sensible collision (use complex as simple for thin poles/posts if no simple shapes exist)
        body_setup = mesh.get_editor_property("body_setup")
        if body_setup is not None:
            try:
                agg = body_setup.get_editor_property("agg_geom")
                has_simple = bool(
                    agg and (
                        len(agg.get_editor_property("box_elems") or ()) > 0
                        or len(agg.get_editor_property("sphere_elems") or ()) > 0
                        or len(agg.get_editor_property("sphyl_elems") or ()) > 0
                        or len(agg.get_editor_property("convex_elems") or ()) > 0
                    )
                )
                if not has_simple:
                    body_setup.set_editor_property(
                        "collision_trace_flag",
                        unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE,
                    )
            except Exception:
                pass

        bbox = mesh.get_bounding_box()
        size = bbox.max - bbox.min
        center_y = (float(bbox.min.y) + float(bbox.max.y)) * 0.5
        arm_dir_y = 1.0 if center_y >= 0.0 else -1.0
        imported_info[name] = {
            "mesh": mesh,
            "path": mesh.get_path_name(),
            "min_cm": [round(float(bbox.min.x), 2), round(float(bbox.min.y), 2), round(float(bbox.min.z), 2)],
            "max_cm": [round(float(bbox.max.x), 2), round(float(bbox.max.y), 2), round(float(bbox.max.z), 2)],
            "size_cm": [round(float(size.x), 2), round(float(size.y), 2), round(float(size.z), 2)],
            "base_z_cm": float(bbox.min.z),
            "arm_dir_y": arm_dir_y,
            "sections": int(mesh.get_num_sections(0)),
        }
        unreal.log(
            f"[roadprops] Imported {name}: size_cm={imported_info[name]['size_cm']} "
            f"base_z={imported_info[name]['base_z_cm']:.2f} arm_dir_y={arm_dir_y}"
        )

    unreal.EditorAssetLibrary.save_directory(ROAD_PROP_DEST)
    return imported_info


# ---------------------------------------------------------------------------
# Step B: Remove ALL trees, bushes, and grass sitting on/inside roads
# ---------------------------------------------------------------------------

def _is_point_on_road_robust(
    world,
    x: float,
    y: float,
    ref_z: float,
    segments: list[dict[str, Any]],
    kind: str,
) -> bool:
    # Fast geometric corridor check first
    edge_buf = 230.0 if kind == "tree" else 130.0 if kind == "bush" else 110.0
    if _min_edge_clearance_cm(x, y, segments) < edge_buf:
        return True

    # Downward line-trace right under instance center
    _gz, is_road, _is_land, _nz, _lbl = _trace_ground_at(world, x, y, ref_z + 600.0, ref_z - 900.0)
    if is_road:
        return True

    # For trees, also probe 8 points around trunk collar so canopies/trunks never clip road edge
    if kind == "tree":
        for deg in range(0, 360, 45):
            rad = math.radians(deg)
            px = x + math.cos(rad) * 160.0
            py = y + math.sin(rad) * 160.0
            _pgz, p_is_road, _pland, _pnz, _plbl = _trace_ground_at(world, px, py, ref_z + 600.0, ref_z - 900.0)
            if p_is_road:
                return True
    return False


def clear_road_foliage(
    world,
    all_actors: list[unreal.Actor],
    segments: list[dict[str, Any]],
    actor_sub: unreal.EditorActorSubsystem,
) -> dict[str, int]:
    stats = {
        "hism_components_scanned": 0,
        "instances_scanned": 0,
        "removed_tree_instances": 0,
        "removed_grass_instances": 0,
        "removed_bush_instances": 0,
        "removed_static_foliage_actors": 0,
    }

    actors_to_destroy = []
    for actor in all_actors:
        if actor is None:
            continue
        tags = _tag_strings(actor)
        label = _actor_label_low(actor)
        cls_name = actor.get_class().get_name().lower()
        if OWNED_PROP_TAG.lower() in tags or label.startswith("roadv1_"):
            continue

        # Instanced meshes (HISM / ISM / InstancedFoliageActor)
        inst_comps = []
        try:
            inst_comps.extend(actor.get_components_by_class(unreal.HierarchicalInstancedStaticMeshComponent) or [])
        except Exception:
            pass
        try:
            for c in actor.get_components_by_class(unreal.InstancedStaticMeshComponent) or []:
                if c not in inst_comps:
                    inst_comps.append(c)
        except Exception:
            pass

        for comp in inst_comps:
            mesh_name = _mesh_name_for_comp(comp)
            kind = _classify_foliage_name(f"{label} {comp.get_name()} {mesh_name}")
            if kind is None:
                continue
            stats["hism_components_scanned"] += 1
            count = int(comp.get_instance_count())
            stats["instances_scanned"] += count
            to_remove = []
            for idx in range(count):
                tx = comp.get_instance_transform(idx, True)
                pos = tx.translation
                # Pre-filter with cheap geometric road margin before raytracing
                max_probe_dist = 420.0 if kind == "tree" else 220.0
                if _min_edge_clearance_cm(float(pos.x), float(pos.y), segments) <= max_probe_dist:
                    if _is_point_on_road_robust(world, float(pos.x), float(pos.y), float(pos.z), segments, kind):
                        to_remove.append(idx)
            if to_remove:
                comp.modify()
                for idx in sorted(to_remove, reverse=True):
                    comp.remove_instance(idx)
                try:
                    comp.mark_render_state_dirty()
                except Exception:
                    pass
                stats[f"removed_{kind}_instances"] += len(to_remove)

        # Standalone static tree/grass/bush actors
        if isinstance(actor, unreal.StaticMeshActor) and not inst_comps:
            smc = actor.static_mesh_component
            mesh_name = _mesh_name_for_comp(smc)
            kind = _classify_foliage_name(f"{label} {mesh_name}")
            if kind is not None and "instancedfoliage" not in cls_name:
                loc = actor.get_actor_location()
                if _is_point_on_road_robust(world, float(loc.x), float(loc.y), float(loc.z), segments, kind):
                    actors_to_destroy.append(actor)

    for actor in actors_to_destroy:
        if actor_sub.destroy_actor(actor):
            stats["removed_static_foliage_actors"] += 1

    unreal.log(f"[roadclear] {json.dumps(stats)}")
    return stats


# ---------------------------------------------------------------------------
# Step E (site check runs before Step C so no new trees land on the airport!)
# ---------------------------------------------------------------------------

def ensure_regional_airport(
    world,
    all_actors: list[unreal.Actor],
    layout: dict[str, Any],
    anchor: tuple[float, float, float],
    segments: list[dict[str, Any]],
    actor_sub: unreal.EditorActorSubsystem,
) -> dict[str, Any]:
    existing = None
    for actor in all_actors:
        if actor is None:
            continue
        if "countyregionalairport" in actor.get_class().get_name().lower():
            existing = actor
            break

    if existing is not None:
        loc = existing.get_actor_location()
        rot = existing.get_actor_rotation()
        overlaps = _airport_footprint_rect_hits_roads(float(loc.x), float(loc.y), float(rot.yaw), segments, extra_pad_cm=1000.0)
        if not overlaps:
            return {
                "status": "verified_existing_offroad",
                "actor_label": existing.get_actor_label(),
                "location_cm": [round(float(loc.x), 1), round(float(loc.y), 1), round(float(loc.z), 1)],
                "yaw_deg": round(float(rot.yaw), 1),
                "overlaps_road": False,
            }

    # Build building/POI exclusion points & water basins
    pois_cm = [
        (anchor[0] + float(p["local_position_m"][0]) * 100.0, anchor[1] + float(p["local_position_m"][1]) * 100.0)
        for p in layout.get("points_of_interest", [])
    ]
    waters = layout.get("water_bodies", [])

    # Search flat off-road regions across outer county reserve quadrants (east/south/west/north plains)
    candidates_local_m = [
        (1650.0, -900.0, 90.0),
        (1700.0, -250.0, 90.0),
        (1550.0, 800.0, 0.0),
        (1200.0, 1150.0, 0.0),
        (750.0, -1700.0, 0.0),
        (250.0, -1850.0, 0.0),
        (-950.0, -1650.0, 0.0),
        (-1350.0, -1100.0, 90.0),
        (-1750.0, -50.0, 90.0),
        (-1100.0, 950.0, 0.0),
        (-750.0, 1950.0, 0.0),
        (850.0, 1750.0, 0.0),
        (1900.0, -1450.0, 90.0),
        (-550.0, -1800.0, 0.0),
        (1050.0, -1050.0, 0.0),
        (1150.0, -150.0, 90.0),
    ]
    # Expand with a structured grid across the whole 4km x 4km band outside downtown
    for lx in range(-1900, 2000, 320):
        for ly in range(-1900, 2000, 320):
            if math.hypot(lx - 150.0, ly - 150.0) < 700.0:
                continue
            candidates_local_m.append((float(lx), float(ly), 0.0))
            candidates_local_m.append((float(lx), float(ly), 90.0))

    best = None
    sample_xs = [-15500.0, -9000.0, -2500.0, 0.0, 4500.0, 8500.0]
    sample_ys = [600.0, 2800.0, 4730.0]

    for lx_m, ly_m, yaw_deg in candidates_local_m:
        cx = anchor[0] + lx_m * 100.0
        cy = anchor[1] + ly_m * 100.0
        if _airport_footprint_rect_hits_roads(cx, cy, yaw_deg, segments, extra_pad_cm=1400.0):
            continue
        # Reject if near any POI or water body
        too_close = False
        for px, py in pois_cm:
            if _point_in_airport_footprint(px, py, (cx, cy, yaw_deg), pad_cm=6000.0):
                too_close = True
                break
        if too_close:
            continue
        for wb in waters:
            wx = anchor[0] + float(wb["center_m"][0]) * 100.0
            wy = anchor[1] + float(wb["center_m"][1]) * 100.0
            rx, ry = float(wb["radii_m"][0]) * 100.0, float(wb["radii_m"][1]) * 100.0
            if _point_in_airport_footprint(wx, wy, (cx, cy, yaw_deg), pad_cm=max(rx, ry) + 4000.0):
                too_close = True
                break
        if too_close:
            continue

        # Sample terrain elevation & flatness
        zs = []
        valid = True
        for sx in sample_xs:
            for sy in sample_ys:
                wx, wy = _local_to_world_rot(cx, cy, yaw_deg, sx, sy)
                gz, is_road, _is_land, nz, _lbl = _trace_ground_at(world, wx, wy)
                if gz is None or is_road or nz < 0.72:
                    valid = False
                    break
                zs.append(gz)
            if not valid:
                break
        if not valid or not zs:
            continue
        relief = max(zs) - min(zs)
        avg_z = sum(zs) / len(zs)
        dist_from_town = math.hypot(lx_m - 200.0, ly_m - 200.0)
        # Prefer very flat sites reasonably accessible from town
        score = relief * 3.0 + dist_from_town * 0.08
        if best is None or score < best[0]:
            best = (score, cx, cy, avg_z, yaw_deg, relief)

    if best is None:
        return {
            "status": "no_flat_offroad_site_found",
            "existing_found": existing is not None,
        }

    _score, ax, ay, az, yaw_deg, relief = best
    # Seat base slightly above lowest runway area so nothing clips underground
    spawn_loc = unreal.Vector(ax, ay, az + 12.0)
    spawn_rot = unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw_deg)

    if existing is not None:
        existing.modify()
        existing.set_actor_location_and_rotation(spawn_loc, spawn_rot, False, False)
        return {
            "status": "relocated_existing_offroad",
            "actor_label": existing.get_actor_label(),
            "location_cm": [round(ax, 1), round(ay, 1), round(az + 12.0, 1)],
            "yaw_deg": yaw_deg,
            "terrain_relief_cm": round(relief, 1),
            "overlaps_road": False,
        }

    airport_cls = None
    try:
        airport_cls = unreal.load_class(None, "/Script/TP_VehicleAdv.CountyRegionalAirport")
    except Exception:
        airport_cls = None

    if airport_cls is None:
        return {
            "status": "class_not_loaded_site_selected",
            "recommended_location_cm": [round(ax, 1), round(ay, 1), round(az + 12.0, 1)],
            "recommended_yaw_deg": yaw_deg,
            "terrain_relief_cm": round(relief, 1),
            "overlaps_road": False,
        }

    spawned = actor_sub.spawn_actor_from_class(airport_cls, spawn_loc, spawn_rot)
    if spawned is None:
        return {
            "status": "spawn_failed",
            "recommended_location_cm": [round(ax, 1), round(ay, 1), round(az + 12.0, 1)],
        }
    spawned.set_actor_label("CountyRegionalAirport_OffRoad")
    return {
        "status": "spawned_new_offroad",
        "actor_label": spawned.get_actor_label(),
        "location_cm": [round(ax, 1), round(ay, 1), round(az + 12.0, 1)],
        "yaw_deg": yaw_deg,
        "terrain_relief_cm": round(relief, 1),
        "overlaps_road": False,
    }


# ---------------------------------------------------------------------------
# Step C: Add dense grounded perimeter & open-grass forest trees
# ---------------------------------------------------------------------------

def _load_tree_meshes() -> list[tuple[unreal.StaticMesh, float, float]]:
    """Return list of (mesh, base_z_cm, scale_factor_to_nominal_height)."""
    catalog = []
    seen = set()
    for name in TREE_ASSET_NAMES:
        path = f"{TREE_ROOT}/{name}"
        mesh = unreal.load_asset(path)
        if not isinstance(mesh, unreal.StaticMesh):
            continue
        bbox = mesh.get_bounding_box()
        h = float(bbox.max.z) - float(bbox.min.z)
        if h < 100.0 or h > 3000.0:
            continue
        # Prefer lush full-canopy leafy species (skip dead/twig sticks!)
        if "juniper" in name.lower():
            continue
        width = max(float(bbox.max.x) - float(bbox.min.x), float(bbox.max.y) - float(bbox.min.y))
        if width < h * 0.35:
            continue
        target_h = random.uniform(980.0, 1380.0) if "Big" in name else 1080.0 if "Pine" in name else 960.0
        catalog.append((mesh, float(bbox.min.z), target_h / h))
        seen.add(path)

    # Also pick up any SM_CountyForest_* / SM_CountyFabTree_* under /Game/County/Foliage if present
    for root in (TREE_ROOT, FALLBACK_FOLIAGE_ROOT):
        if not unreal.EditorAssetLibrary.does_directory_exist(root):
            continue
        for asset_path in unreal.EditorAssetLibrary.list_assets(root, recursive=True) or []:
            low = str(asset_path).lower()
            if "tree" not in low or "grass" in low or "bush" in low:
                continue
            clean = str(asset_path).split(".")[0]
            if clean in seen:
                continue
            mesh = unreal.load_asset(clean)
            if not isinstance(mesh, unreal.StaticMesh):
                continue
            bbox = mesh.get_bounding_box()
            h = float(bbox.max.z) - float(bbox.min.z)
            if 100.0 <= h <= 3000.0:
                if "juniper" in low:
                    continue
                width = max(float(bbox.max.x) - float(bbox.min.x), float(bbox.max.y) - float(bbox.min.y))
                if width < h * 0.35:
                    continue
                catalog.append((mesh, float(bbox.min.z), 1050.0 / h))
                seen.add(clean)
    return catalog


def _remove_previous_wave7_actors(actor_sub: unreal.EditorActorSubsystem, tag: str) -> int:
    removed = 0
    for actor in list(actor_sub.get_all_level_actors() or []):
        if actor is None:
            continue
        if tag.lower() in _tag_strings(actor):
            if actor_sub.destroy_actor(actor):
                removed += 1
    return removed


def _collect_building_boxes_2d(all_actors: list[unreal.Actor]) -> list[tuple[float, float, float, float]]:
    boxes = []
    for actor in all_actors:
        if actor is None:
            continue
        label = _actor_label_low(actor)
        cls_name = actor.get_class().get_name().lower()
        if any(k in label or k in cls_name for k in ("genbldg_", "countytownhall", "dealership", "building", "courthouse", "police", "jail", "house")):
            try:
                origin, extent = actor.get_actor_bounds(False)
                pad = 650.0
                boxes.append((
                    float(origin.x - extent.x - pad),
                    float(origin.y - extent.y - pad),
                    float(origin.x + extent.x + pad),
                    float(origin.y + extent.y + pad),
                ))
            except Exception:
                pass
    return boxes


def _inside_any_box(x: float, y: float, boxes: list[tuple[float, float, float, float]]) -> bool:
    for min_x, min_y, max_x, max_y in boxes:
        if min_x <= x <= max_x and min_y <= y <= max_y:
            return True
    return False


def expand_grounded_forest(
    world,
    all_actors: list[unreal.Actor],
    layout: dict[str, Any],
    anchor: tuple[float, float, float],
    segments: list[dict[str, Any]],
    airport_pose: tuple[float, float, float] | None,
    actor_sub: unreal.EditorActorSubsystem,
) -> dict[str, Any]:
    removed_prev = _remove_previous_wave7_actors(actor_sub, OWNED_FOREST_TAG)
    tree_catalog = _load_tree_meshes()
    if not tree_catalog:
        return {"status": "no_tree_meshes_found", "added_trees": 0, "removed_prev_actors": removed_prev}

    rng = random.Random(7072026)
    waters = layout.get("water_bodies", [])
    pois_cm = [
        (anchor[0] + float(p["local_position_m"][0]) * 100.0, anchor[1] + float(p["local_position_m"][1]) * 100.0)
        for p in layout.get("points_of_interest", [])
    ]
    bldg_boxes = _collect_building_boxes_2d(all_actors)
    # Compute REAL loaded LandscapeStreamingProxy XY bounds so 100% of tree candidates hit ground!
    land_min_x = float("inf")
    land_max_x = float("-inf")
    land_min_y = float("inf")
    land_max_y = float("-inf")
    for a in all_actors:
        if "landscape" in a.get_class().get_name().lower():
            org, ext = a.get_actor_bounds(False)
            if ext.x > 500.0 and ext.y > 500.0:
                land_min_x = min(land_min_x, float(org.x - ext.x))
                land_max_x = max(land_max_x, float(org.x + ext.x))
                land_min_y = min(land_min_y, float(org.y - ext.y))
                land_max_y = max(land_max_y, float(org.y + ext.y))

    if land_min_x < land_max_x and land_min_y < land_max_y:
        # Inset 35m from outer Landscape cliff edge
        min_xm = (land_min_x + 3500.0 - anchor[0]) / 100.0
        max_xm = (land_max_x - 3500.0 - anchor[0]) / 100.0
        min_ym = (land_min_y + 3500.0 - anchor[1]) / 100.0
        max_ym = (land_max_y - 3500.0 - anchor[1]) / 100.0
    else:
        bounds_m = layout["world"]["bounds_local_m"]
        min_xm, max_xm = float(bounds_m["min_x"]) + 60.0, float(bounds_m["max_x"]) - 60.0
        min_ym, max_ym = float(bounds_m["min_y"]) + 60.0, float(bounds_m["max_y"]) - 60.0
    center_xm = (min_xm + max_xm) * 0.5
    center_ym = (min_ym + max_ym) * 0.5

    def valid_xy(wx: float, wy: float, road_clearance_cm: float) -> bool:
        if _min_edge_clearance_cm(wx, wy, segments) < road_clearance_cm:
            return False
        if _point_in_airport_footprint(wx, wy, airport_pose, pad_cm=2600.0):
            return False
        # Keep Town Hall front plaza & civic apron completely clear of trees
        if -26800.0 <= wx <= -20600.0 and -2600.0 <= wy <= 2200.0:
            return False
        if _inside_any_box(wx, wy, bldg_boxes):
            return False
        for px, py in pois_cm:
            if math.hypot(wx - px, wy - py) < 2800.0:
                return False
        for wb in waters:
            wcx = anchor[0] + float(wb["center_m"][0]) * 100.0
            wcy = anchor[1] + float(wb["center_m"][1]) * 100.0
            rx = float(wb["radii_m"][0]) * 100.0 + 1400.0
            ry = float(wb["radii_m"][1]) * 100.0 + 1400.0
            if ((wx - wcx) / rx) ** 2 + ((wy - wcy) / ry) ** 2 < 1.0:
                return False
        return True

    # Build candidate (wx, wy) across dense perimeter forest + lush interior grass groves
    candidates: list[tuple[float, float]] = []

    # 1. Dense lush woodland ring framing the ENTIRE real 2km x 2km Landscape
    perim_step_m = 22.0
    ym = min_ym
    while ym <= max_ym:
        xm = min_xm
        while xm <= max_xm:
            edge_dist = min(xm - min_xm, max_xm - xm, ym - min_ym, max_ym - ym)
            if edge_dist <= 360.0:
                if rng.random() < 0.85:
                    wx = anchor[0] + (xm + rng.uniform(-8.0, 8.0)) * 100.0
                    wy = anchor[1] + (ym + rng.uniform(-8.0, 8.0)) * 100.0
                    if valid_xy(wx, wy, road_clearance_cm=1000.0):
                        candidates.append((wx, wy))
            xm += perim_step_m
        ym += perim_step_m

    # 2. Lush open grass groves & parkway trees across the entire interior
    interior_step_m = 24.0
    ym = min_ym + 360.0
    while ym <= max_ym - 360.0:
        xm = min_xm + 360.0
        while xm <= max_xm - 360.0:
            if math.hypot(xm - 150.0, ym - 150.0) >= 160.0:
                if rng.random() < 0.68:
                    wx = anchor[0] + (xm + rng.uniform(-9.0, 9.0)) * 100.0
                    wy = anchor[1] + (ym + rng.uniform(-9.0, 9.0)) * 100.0
                    if valid_xy(wx, wy, road_clearance_cm=1050.0):
                        candidates.append((wx, wy))
            xm += interior_step_m
        ym += interior_step_m

    rng.shuffle(candidates)
    max_new_trees = 4200
    candidates = candidates[:max_new_trees]

    # Ground EVERY single tree via downward line trace and bucket by (mesh_idx, cell)
    subobj_sub = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    cell_size_cm = 50_000.0
    grouped: dict[tuple[int, int, int], list[unreal.Transform]] = defaultdict(list)
    skipped_trace = 0
    added = 0

    for wx, wy in candidates:
        gz, is_road, is_land, nz, _lbl = _trace_ground_at(world, wx, wy)
        if gz is None or is_road or not is_land or nz < 0.65:
            skipped_trace += 1
            continue
        mesh_idx = rng.randrange(len(tree_catalog))
        _mesh, base_z, base_scale = tree_catalog[mesh_idx]
        scale = base_scale * rng.uniform(0.95, 1.48)
        tx = unreal.Transform()
        # Sink roots 18 cm below hit point so ZERO trees ever float on slopes
        tx.translation = unreal.Vector(wx, wy, gz - base_z * scale - 18.0)
        tx.rotation = unreal.Rotator(roll=0.0, pitch=0.0, yaw=rng.uniform(0.0, 359.9)).quaternion()
        tx.scale3d = unreal.Vector(scale, scale, scale * rng.uniform(0.95, 1.08))
        cx = math.floor((wx - anchor[0]) / cell_size_cm)
        cy = math.floor((wy - anchor[1]) / cell_size_cm)
        grouped[(mesh_idx, cx, cy)].append(tx)
        added += 1

    cluster_actors = 0
    for (mesh_idx, cx, cy), transforms in sorted(grouped.items()):
        mesh, _base_z, _base_scale = tree_catalog[mesh_idx]
        centre_x = anchor[0] + (cx + 0.5) * cell_size_cm
        centre_y = anchor[1] + (cy + 0.5) * cell_size_cm
        centre_z = anchor[2]
        actor = actor_sub.spawn_actor_from_class(
            unreal.StaticMeshActor,
            unreal.Vector(centre_x, centre_y, centre_z),
            unreal.Rotator(),
        )
        if actor is None:
            continue
        label = f"{OWNED_FOREST_PREFIX}_{mesh_idx + 1:02d}_Cell_{cx:+03d}_{cy:+03d}"
        actor.set_actor_label(label)
        actor.set_editor_property("tags", [
            unreal.Name("CountyWorldDecorV1"),
            unreal.Name("CountyWorldHISM"),
            unreal.Name(OWNED_FOREST_TAG),
        ])
        root = actor.get_component_by_class(unreal.StaticMeshComponent)
        root.set_editor_property("static_mesh", None)
        root.set_visibility(False, True)
        root.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        root.set_editor_property("can_ever_affect_navigation", False)

        handles = subobj_sub.k2_gather_subobject_data_for_instance(actor)
        params = unreal.AddNewSubobjectParams(
            parent_handle=handles[0],
            new_class=unreal.HierarchicalInstancedStaticMeshComponent,
            blueprint_context=None,
        )
        comp_handle, _fail = subobj_sub.add_new_subobject(params)
        comp_data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(comp_handle)
        comp = unreal.SubobjectDataBlueprintFunctionLibrary.get_object(comp_data)
        if comp is None:
            continue
        comp.set_editor_property("static_mesh", mesh)
        comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        comp.set_editor_property("can_ever_affect_navigation", False)
        comp.set_editor_property("instance_start_cull_distance", 20_000)
        comp.set_editor_property("instance_end_cull_distance", 65_000)
        comp.set_editor_property("cast_shadow", True)
        comp.set_editor_property("cast_dynamic_shadow", False)
        try:
            comp.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
        except Exception:
            pass

        for tx in transforms:
            ltx = unreal.Transform()
            ltx.translation = unreal.Vector(
                tx.translation.x - centre_x,
                tx.translation.y - centre_y,
                tx.translation.z - centre_z,
            )
            ltx.rotation = tx.rotation
            ltx.scale3d = tx.scale3d
            comp.add_instance(ltx, False)
        cluster_actors += 1

    res = {
        "status": "complete",
        "removed_prev_wave7_forest_actors": removed_prev,
        "tree_variants_used": len(tree_catalog),
        "candidates_tested": len(candidates),
        "skipped_by_trace_or_slope": skipped_trace,
        "added_trees": added,
        "cluster_actors_spawned": cluster_actors,
    }
    unreal.log(f"[forest] {json.dumps(res)}")
    return res


# ---------------------------------------------------------------------------
# Step D: Populate the real road network with traffic lights & signs
# ---------------------------------------------------------------------------

def _speed_limit_prop_for_segment(seg: dict[str, Any]) -> str:
    rclass = seg["class"]
    rid = seg["road_id"]
    if rid.startswith("road.civic."):
        return "SM_Sign_SpeedLimit_25"
    if rclass in ("highway", "rural"):
        return "SM_Sign_SpeedLimit_45"
    if rclass in ("major_arterial", "collector", "industrial"):
        return "SM_Sign_SpeedLimit_35"
    return "SM_Sign_SpeedLimit_35"


def populate_road_props(
    world,
    segments: list[dict[str, Any]],
    nodes: dict[str, dict[str, Any]],
    prop_assets: dict[str, dict[str, Any]],
    airport_pose: tuple[float, float, float] | None,
    actor_sub: unreal.EditorActorSubsystem,
) -> dict[str, Any]:
    removed_prev = _remove_previous_wave7_actors(actor_sub, OWNED_PROP_TAG)
    placed_xy: list[tuple[float, float, str]] = []
    counts: Counter[str] = Counter()
    skipped_ungrounded = 0
    skipped_overlap = 0

    arm_dir_y = float(prop_assets["SM_TrafficLight_Pole"]["arm_dir_y"])

    def try_spawn(prop_name: str, x: float, y: float, yaw_deg: float, min_sep_cm: float, sink_cm: float = 5.0, require_off_road: bool = True) -> bool:
        nonlocal skipped_ungrounded, skipped_overlap
        for px, py, _pname in placed_xy:
            if math.hypot(x - px, y - py) < min_sep_cm:
                skipped_overlap += 1
                return False
        if require_off_road and _min_edge_clearance_cm(x, y, segments) < 85.0:
            # Nudge outward slightly if barely touching asphalt edge
            return False
        gz, is_road, _is_land, nz, _lbl = _trace_ground_at(world, x, y)
        if gz is None or (require_off_road and is_road) or nz < 0.45:
            skipped_ungrounded += 1
            return False
        info = prop_assets[prop_name]
        spawn_z = gz - float(info["base_z_cm"]) - sink_cm
        actor = actor_sub.spawn_actor_from_class(
            unreal.StaticMeshActor,
            unreal.Vector(x, y, spawn_z),
            unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw_deg),
        )
        if actor is None:
            return False
        idx = counts[prop_name] + 1
        actor.set_actor_label(f"{prop_name}_{idx:03d}")
        actor.set_editor_property("tags", [
            unreal.Name(OWNED_PROP_TAG),
            unreal.Name("CountyRoadProp"),
            unreal.Name(prop_name),
        ])
        smc = actor.static_mesh_component
        smc.set_editor_property("static_mesh", info["mesh"])
        smc.set_collision_profile_name("BlockAll")
        try:
            smc.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
        except Exception:
            pass
        placed_xy.append((x, y, prop_name))
        counts[prop_name] += 1
        return True

    def place_on_right_shoulder(prop_name: str, node_x: float, node_y: float, out_dx: float, out_dy: float,
                              setback_along_cm: float, offset_from_edge_cm: float, half_width_cm: float,
                              min_sep_cm: float = 420.0, sink_cm: float = 5.0) -> bool:
        # Incoming driver travels FROM (out_dx, out_dy) TOWARD the node (-out_dx, -out_dy).
        # In UE left-handed XY (+Z up), RIGHT of travel vector (tx, ty) = (-ty, tx).
        tx, ty = -out_dx, -out_dy
        right_x, right_y = -ty, tx
        lateral = half_width_cm + offset_from_edge_cm
        px = node_x + out_dx * setback_along_cm + right_x * lateral
        py = node_y + out_dy * setback_along_cm + right_y * lateral
        # Sign front (+X) faces oncoming driver (i.e. along out_dx, out_dy!)
        yaw_deg = math.degrees(math.atan2(out_dy, out_dx))
        return try_spawn(prop_name, px, py, yaw_deg, min_sep_cm=min_sep_cm, sink_cm=sink_cm)

    # 1. Traffic Lights at major signalized intersections
    # Check which shoulder side makes the mast arm cantilever OVER the roadway!
    for nid in sorted(SIGNALIZED_NODES):
        ninfo = nodes.get(nid)
        if not ninfo or not ninfo["approaches"]:
            continue
        approaches = ninfo["approaches"]
        # Pick up to 4 distinct cardinal approaches
        selected = approaches[:4]
        for out_dx, out_dy, seg in selected:
            # Travel vector toward node is (-out_dx, -out_dy)
            # Front (+X) faces (out_dx, out_dy) => local +Y points to (-out_dy, out_dx)
            # We want the mast arm (arm_dir_y * local_Y) to point TOWARD the road center from the pole!
            tx, ty = -out_dx, -out_dy
            right_x, right_y = -ty, tx  # driver's RIGHT side
            local_y_x, local_y_y = -out_dy, out_dx
            arm_world_x = arm_dir_y * local_y_x
            arm_world_y = arm_dir_y * local_y_y
            # If arm points in same direction as driver's RIGHT, pole must be on driver's LEFT; otherwise RIGHT!
            if (arm_world_x * right_x + arm_world_y * right_y) > 0.0:
                shoulder_x, shoulder_y = -right_x, -right_y
            else:
                shoulder_x, shoulder_y = right_x, right_y
            lateral = seg["half_width_cm"] + 215.0
            setback = max(seg["half_width_cm"] + 360.0, 920.0)
            px = ninfo["x"] + out_dx * setback + shoulder_x * lateral
            py = ninfo["y"] + out_dy * setback + shoulder_y * lateral
            yaw_deg = math.degrees(math.atan2(out_dy, out_dx))
            try_spawn("SM_TrafficLight_Pole", px, py, yaw_deg, min_sep_cm=700.0, sink_cm=8.0)

    # 2. Stop Signs at secondary junctions (skip signalized intersections!)
    for nid, ninfo in sorted(nodes.items()):
        if nid in SIGNALIZED_NODES:
            continue
        approaches = ninfo["approaches"]
        if len(approaches) < 2:
            continue
        for out_dx, out_dy, seg in approaches[:4]:
            setback = max(seg["half_width_cm"] + 540.0, 1020.0)
            place_on_right_shoulder(
                "SM_Sign_Stop",
                ninfo["x"],
                ninfo["y"],
                out_dx,
                out_dy,
                setback_along_cm=setback,
                offset_from_edge_cm=195.0,
                half_width_cm=seg["half_width_cm"],
                min_sep_cm=450.0,
                sink_cm=5.0,
            )

    # 3. Street Name Signs at named intersections (+ Airport Rd sign at nearest node to airport!)
    street_assignments = dict(STREET_SIGN_ASSIGNMENTS)
    if airport_pose is not None:
        ax, ay, _ayaw = airport_pose
        nearest_nid = min(nodes.keys(), key=lambda k: math.hypot(nodes[k]["x"] - ax, nodes[k]["y"] - ay))
        street_assignments[nearest_nid] = "SM_Sign_Street_Airport"
        # Also place an Airport Rd directional sign on the highway interchange closest to airport
        best_alt = min(
            [k for k in nodes.keys() if k != nearest_nid],
            key=lambda k: math.hypot(nodes[k]["x"] - ax, nodes[k]["y"] - ay),
        )
        street_assignments[best_alt] = "SM_Sign_Street_Airport"

    for nid, prop_name in sorted(street_assignments.items()):
        ninfo = nodes.get(nid)
        if not ninfo or not ninfo["approaches"]:
            continue
        out_dx, out_dy, seg = ninfo["approaches"][0]
        # Place on opposite diagonal corner from traffic lights/stop signs for maximum visibility
        setback = max(seg["half_width_cm"] + 290.0, 680.0)
        place_on_right_shoulder(
            prop_name,
            ninfo["x"],
            ninfo["y"],
            out_dx,
            out_dy,
            setback_along_cm=setback,
            offset_from_edge_cm=310.0,
            half_width_cm=seg["half_width_cm"],
            min_sep_cm=360.0,
            sink_cm=5.0,
        )

    # 4. Speed Limit Signs (25 / 35 / 45) along straight roadside shoulders
    all_node_pts = [(n["x"], n["y"]) for n in nodes.values()]
    for seg in segments:
        prop_name = _speed_limit_prop_for_segment(seg)
        pts = seg["points_cm"]
        total_len = sum(math.hypot(b[0] - a[0], b[1] - a[1]) for a, b in zip(pts, pts[1:]))
        if total_len < 7500.0:
            continue
        spacing_cm = 30000.0 if seg["class"] in ("highway", "rural") else 18000.0
        dist_accum = spacing_cm * 0.42
        seg_traveled = 0.0
        for (ax, ay), (bx, by) in zip(pts, pts[1:]):
            edge_len = math.hypot(bx - ax, by - ay)
            if edge_len < 100.0:
                continue
            ux, uy = (bx - ax) / edge_len, (by - ay) / edge_len
            while dist_accum <= seg_traveled + edge_len:
                local_t = (dist_accum - seg_traveled) / edge_len
                mx = ax + (bx - ax) * local_t
                my = ay + (by - ay) * local_t
                # Keep well clear of intersections
                if all(math.hypot(mx - nx, my - ny) >= 2600.0 for nx, ny in all_node_pts):
                    # Right shoulder for forward direction (ux, uy) facing incoming drivers (-ux, -uy)
                    rx, ry = -uy, ux
                    lateral = seg["half_width_cm"] + 215.0
                    px = mx + rx * lateral
                    py = my + ry * lateral
                    yaw_deg = math.degrees(math.atan2(-uy, -ux))
                    try_spawn(prop_name, px, py, yaw_deg, min_sep_cm=1800.0, sink_cm=5.0)
                    # On highways/arterials, also add the opposing direction sign slightly staggered
                    if seg["class"] in ("highway", "major_arterial") and local_t + 0.12 <= 1.0:
                        mx2 = mx + ux * 1600.0
                        my2 = my + uy * 1600.0
                        if all(math.hypot(mx2 - nx, my2 - ny) >= 2600.0 for nx, ny in all_node_pts):
                            px2 = mx2 - rx * lateral
                            py2 = my2 - ry * lateral
                            yaw2 = math.degrees(math.atan2(uy, ux))
                            try_spawn(prop_name, px2, py2, yaw2, min_sep_cm=1800.0, sink_cm=5.0)
                dist_accum += spacing_cm
            seg_traveled += edge_len

    res = {
        "removed_prev_props": removed_prev,
        "total_props_placed": sum(counts.values()),
        "counts_by_prop": dict(sorted(counts.items())),
        "skipped_ungrounded": skipped_ungrounded,
        "skipped_overlap": skipped_overlap,
    }
    unreal.log(f"[roadprops] {json.dumps(res)}")
    return res


def main() -> None:
    world = _get_editor_world()
    if not LAYOUT_PATH.is_file():
        raise RuntimeError(f"Missing county layout JSON: {LAYOUT_PATH}")
    layout = json.loads(LAYOUT_PATH.read_text(encoding="utf-8"))
    anchor, segments, nodes = _build_road_geometry(layout)

    pinned_count = _pin_relevant_actors()
    unreal.log(f"[wave7f] Pinned {pinned_count} World Partition actors.")

    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    all_actors = list(actor_sub.get_all_level_actors() or [])

    # Step A: Import road prop GLBs
    prop_assets = import_road_props()

    # Step B: Clear ALL trees, bushes, and grass on/inside roads
    road_clear_stats = clear_road_foliage(world, all_actors, segments, actor_sub)

    # Step E: Verify/ensure ACountyRegionalAirport on a flat off-road area
    airport_info = ensure_regional_airport(world, all_actors, layout, anchor, segments, actor_sub)
    airport_pose = None
    if "location_cm" in airport_info:
        loc = airport_info["location_cm"]
        airport_pose = (float(loc[0]), float(loc[1]), float(airport_info.get("yaw_deg", 0.0)))
    elif "recommended_location_cm" in airport_info:
        loc = airport_info["recommended_location_cm"]
        airport_pose = (float(loc[0]), float(loc[1]), float(airport_info.get("recommended_yaw_deg", 0.0)))

    # Step C: Add dense grounded perimeter & open-grass trees (avoiding roads, buildings, water, airport)
    forest_stats = expand_grounded_forest(world, all_actors, layout, anchor, segments, airport_pose, actor_sub)

    # Step D: Populate the real road network with Traffic Lights, Stop, Speed Limit & Street Signs
    road_prop_stats = populate_road_props(world, segments, nodes, prop_assets, airport_pose, actor_sub)

    # Save modified packages cleanly
    saved = bool(unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True))

    report = {
        "timestamp_utc": datetime.now(timezone.utc).isoformat(),
        "map": MAP_PATH,
        "pinned_actors": pinned_count,
        "imported_road_props": {
            k: {key: val for key, val in v.items() if key != "mesh"}
            for k, v in prop_assets.items()
        },
        "road_foliage_cleanup": road_clear_stats,
        "airport": airport_info,
        "forest_expansion": forest_stats,
        "road_props_placement": road_prop_stats,
        "saved": saved,
    }
    REPORT_PATH.parent.mkdir(parents=True, exist_ok=True)
    REPORT_PATH.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    unreal.log(
        "[wave7f] COMPLETE: "
        f"props_imported={len(prop_assets)}, "
        f"road_tree_removed={road_clear_stats['removed_tree_instances']}, "
        f"road_grass_removed={road_clear_stats['removed_grass_instances']}, "
        f"trees_added={forest_stats.get('added_trees', 0)}, "
        f"road_props_placed={road_prop_stats['total_props_placed']}, "
        f"airport={airport_info.get('status')}, "
        f"saved={saved}"
    )
    if not saved:
        raise RuntimeError("Failed to save dirty packages after Wave 7 Track F population.")


if __name__ == "__main__":
    main()
