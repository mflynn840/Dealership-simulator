"""Ground all floating trees/bushes (StaticMeshActor + HISM/ISM/InstancedFoliageActor)
and clear blocking static door meshes in Town Hall's front entrance portals.

Intended for the configured Windows UE 5.9 Editor with Lvl_CountyDrivingSandbox open
(or auto-loaded). Uses modern UnrealEditorSubsystem.get_editor_world(),
hit.to_tuple(), and batched World Partition pinning.

Outputs:
  Saved/CountyWorld/floating_trees_and_doors_report.json
"""

from __future__ import annotations

import json
import math
from datetime import datetime, timezone
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(__file__).resolve().parents[2]
MAP_PATH = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
REPORT_PATH = PROJECT_ROOT / "Saved/CountyWorld/floating_trees_and_doors_report.json"

# Town Hall coordinates from Scripts/unreal/fit_out_town_hall.py
TOWNHALL_PIVOT_X = -25675.0
TOWNHALL_PIVOT_Y = -393.25
TOWNHALL_FLOOR_Z = 704.0
TOWNHALL_PORTAL_WORLD_X = TOWNHALL_PIVOT_X + 733.0  # -24942.0
TOWNHALL_PORTAL_OFFSETS_Y = (-675.0, 0.0, 675.0)
TOWNHALL_DOOR_CLEAR_RADIUS_CM = 1400.0
TOWNHALL_SHELL_LABELS = (
    "GenBldg_TownHall_Center",
    "GenBldg_TownHall_WingN",
    "GenBldg_TownHall_WingS",
)

# Snapping & foliage classification thresholds
FLOAT_GAP_THRESHOLD_CM = 15.0
TREE_BUSH_ROOT_SINK_CM = 8.0
SHORT_FOLIAGE_SINK_CM = 2.0
SHORT_FOLIAGE_MAX_HEIGHT_CM = 55.0

PIN_KEYWORDS = (
    "tree",
    "foliage",
    "bush",
    "forest",
    "townhall",
    "door",
    "genbldg_townhall",
    "landscape",
    "roadv1",
)

FOLIAGE_KEYWORDS = (
    "tree",
    "pine",
    "oak",
    "birch",
    "maple",
    "spruce",
    "bush",
    "shrub",
    "foliage",
    "acacia",
    "juniper",
    "forest",
)

GROUNDCOVER_KEYWORDS = (
    "grass",
    "fern",
    "weed",
    "flower",
    "plant",
    "hedge",
)

ROAD_KEYWORDS = (
    "roadv1_",
    "sm_track_",
    "asphalt",
    "highway",
    "countyroad",
    "mi_mt00036",
)

BLOCKING_DOOR_NAMES = {
    "sm_door01",
    "sm_door03",
    "sm_doorbase02",
}

ROAD_NUDGE_RADII_CM = (220.0, 360.0, 520.0, 720.0, 960.0)
ROAD_NUDGE_ANGLES = tuple(math.radians(deg) for deg in range(0, 360, 45))

WORLD_STATIC_TYPES = [unreal.ObjectTypeQuery.ECC_WORLD_STATIC]


def _get_editor_world():
    editor_subsystem = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    world = editor_subsystem.get_editor_world()
    if world is None or world.get_name() != "Lvl_CountyDrivingSandbox":
        unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(MAP_PATH)
        world = editor_subsystem.get_editor_world()
    if world is None or world.get_name() != "Lvl_CountyDrivingSandbox":
        raise RuntimeError(f"Could not open expected map {MAP_PATH}")
    return world


def _vec_dict(v: unreal.Vector) -> dict[str, float]:
    return {"x": round(float(v.x), 2), "y": round(float(v.y), 2), "z": round(float(v.z), 2)}


def _tag_strings(actor: unreal.Actor) -> set[str]:
    try:
        return {str(t).lower() for t in (actor.get_editor_property("tags") or ())}
    except Exception:
        return set()


def _safe_disable_nav(comp: unreal.ActorComponent) -> None:
    try:
        comp.set_editor_property("can_ever_affect_navigation", False)
    except Exception:
        pass


def _pin_relevant_actors() -> int:
    partition = unreal.WorldPartitionBlueprintLibrary
    descriptors = partition.get_actor_descs() or []
    guids = []
    for desc in descriptors:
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
    # Pin in batches of 16 matching existing repository scripts.
    for start in range(0, len(guids), 16):
        partition.pin_actors(guids[start : start + 16])
    return len(guids)


def _mesh_name_for_comp(comp) -> str:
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


def _is_foliage_name(text: str, include_groundcover: bool = False) -> bool:
    low = text.lower()
    if any(kw in low for kw in FOLIAGE_KEYWORDS):
        return True
    if include_groundcover and any(kw in low for kw in GROUNDCOVER_KEYWORDS):
        return True
    return False


def _is_road_hit(hit_actor, hit_comp) -> bool:
    if hit_actor is None:
        return False
    label = ""
    try:
        label = hit_actor.get_actor_label().lower()
    except Exception:
        pass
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


def _is_foliage_actor(actor: unreal.Actor) -> bool:
    if actor is None:
        return False
    cls_name = actor.get_class().get_name().lower()
    if "instancedfoliageactor" in cls_name:
        return True
    label = ""
    try:
        label = actor.get_actor_label().lower()
    except Exception:
        pass
    if label.startswith("countyworldhism_"):
        return True
    if isinstance(actor, unreal.StaticMeshActor):
        smc = actor.static_mesh_component
        mesh_name = _mesh_name_for_comp(smc) if smc else ""
        if _is_foliage_name(f"{label} {mesh_name}", include_groundcover=True):
            return True
    return False


def _is_landscape_or_terrain(actor: unreal.Actor) -> bool:
    if actor is None:
        return False
    cls_name = actor.get_class().get_name().lower()
    if "landscape" in cls_name:
        return True
    label = ""
    try:
        label = actor.get_actor_label().lower()
    except Exception:
        pass
    return "terrain" in label or "landscape" in label


def _is_blocking_ignore_actor(actor: unreal.Actor) -> bool:
    if actor is None:
        return True
    cls_name = actor.get_class().get_name().lower()
    if any(k in cls_name for k in ("character", "pawn", "vehicle", "instancedfoliage", "countytownhall", "countyquestcontact")):
        return True
    return _is_foliage_actor(actor)


def _build_blocking_ignore_actors(all_actors: list) -> list:
    """Keep only blocking foliage/dynamic actors so Unreal traces stay fast."""
    ignore = []
    for actor in all_actors:
        if not _is_blocking_ignore_actor(actor):
            continue
        if isinstance(actor, unreal.StaticMeshActor):
            smc = actor.static_mesh_component
            if smc is None:
                continue
            try:
                if smc.get_collision_enabled() == unreal.CollisionEnabled.NO_COLLISION:
                    continue
            except Exception:
                pass
            ignore.append(actor)
    return ignore


def _trace_ground_at(world, x: float, y: float, start_z: float, end_z: float, ignore_actors: list):
    """Return (hit_z, is_road, is_landscape, hit_label) or (None, False, False, '')."""
    start = unreal.Vector(x, y, start_z)
    end = unreal.Vector(x, y, end_z)

    # Prefer multi-trace so overlapping non-blocking geometry never hides terrain.
    # If the ray stops on a blocking foliage/character actor not already in ignore_actors,
    # retry once ignoring that actor (fast path avoids passing huge ignore arrays).
    active_ignore = ignore_actors if len(ignore_actors) <= 128 else []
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
                if _is_blocking_ignore_actor(hit_actor):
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
                candidate = (is_land, impact_z, hit_actor.get_actor_label() if hit_actor else "")
                if best_ground is None:
                    best_ground = candidate
                else:
                    # Prefer landscape if within 120 cm of another surface; else pick highest valid ground.
                    if is_land and not best_ground[0] and impact_z >= best_ground[1] - 120.0:
                        best_ground = candidate
                    elif best_ground[0] == is_land and impact_z > best_ground[1]:
                        best_ground = candidate
                    elif not is_land and best_ground[0] and impact_z > best_ground[1] + 150.0:
                        best_ground = candidate
            if saw_road and (best_ground is None or (road_z is not None and road_z >= best_ground[1] - 40.0)):
                return (road_z if road_z is not None else best_ground[1], True, False, "road")
            if best_ground is not None:
                return (best_ground[1], False, best_ground[0], best_ground[2])
            if blocker_to_skip is not None and blocker_to_skip not in extra_ignored:
                extra_ignored.append(blocker_to_skip)
                active_ignore = list(active_ignore) + [blocker_to_skip]
                continue
        break

    # Fallback single trace if multi-trace returned nothing or was unavailable.
    hit = unreal.SystemLibrary.line_trace_single_for_objects(
        world,
        start,
        end,
        WORLD_STATIC_TYPES,
        False,
        active_ignore,
        unreal.DrawDebugTrace.NONE,
        False,
    )
    if not hit:
        return (None, False, False, "")
    ht = hit.to_tuple()
    if not ht or not ht[0]:
        return (None, False, False, "")
    hit_actor = ht[9]
    hit_comp = ht[10]
    if _is_blocking_ignore_actor(hit_actor):
        return (None, False, False, "")
    impact_z = float(ht[5].z)
    is_road = _is_road_hit(hit_actor, hit_comp)
    is_land = _is_landscape_or_terrain(hit_actor)
    return (impact_z, is_road, is_land, hit_actor.get_actor_label() if hit_actor else "")


def _find_road_shoulder(world, x: float, y: float, ref_z: float, ignore_actors: list):
    """Search outward from a road surface hit for the nearest non-road ground point."""
    for radius in ROAD_NUDGE_RADII_CM:
        best = None
        for angle in ROAD_NUDGE_ANGLES:
            nx = x + math.cos(angle) * radius
            ny = y + math.sin(angle) * radius
            gz, is_road, is_land, _ = _trace_ground_at(
                world, nx, ny, ref_z + 450.0, ref_z - 900.0, ignore_actors
            )
            if gz is None or is_road:
                continue
            # Prefer landscape shoulder closest to original elevation.
            score = (0 if is_land else 1, abs(gz - ref_z))
            if best is None or score < best[0]:
                best = (score, nx, ny, gz)
        if best is not None:
            return (best[1], best[2], best[3])
    return None


def _transformed_mesh_bottom_and_height(mesh: unreal.StaticMesh, tx: unreal.Transform) -> tuple[float, float]:
    """Compute world-space bottom Z and height of a static mesh under Transform."""
    bbox = mesh.get_bounding_box()
    lo = bbox.min
    hi = bbox.max
    xs = (float(lo.x), float(hi.x))
    ys = (float(lo.y), float(hi.y))
    zs = (float(lo.z), float(hi.z))
    rot = tx.rotation
    scale = tx.scale3d
    trans = tx.translation
    min_z = None
    max_z = None
    for cx in xs:
        for cy in ys:
            for cz in zs:
                local_pt = unreal.Vector(cx * scale.x, cy * scale.y, cz * scale.z)
                world_pt = rot.rotate_vector(local_pt) + trans
                wz = float(world_pt.z)
                if min_z is None or wz < min_z:
                    min_z = wz
                if max_z is None or wz > max_z:
                    max_z = wz
    return float(min_z), float(max_z - min_z)


def _fix_static_trees(world, all_actors: list, ignore_actors: list) -> dict:
    scanned = 0
    snapped = 0
    nudged = 0
    max_gap = 0.0
    samples = []

    for actor in all_actors:
        if not isinstance(actor, unreal.StaticMeshActor):
            continue
        label = actor.get_actor_label()
        if label.startswith("CountyWorldHISM_"):
            continue
        smc = actor.static_mesh_component
        if smc is None or smc.static_mesh is None:
            continue
        mesh_name = smc.static_mesh.get_name()
        if not _is_foliage_name(f"{label} {mesh_name}", include_groundcover=False):
            continue

        scanned += 1
        origin, extent = actor.get_actor_bounds(False, True)
        bottom_z = float(origin.z - extent.z)
        height_cm = float(extent.z * 2.0)
        sink_cm = SHORT_FOLIAGE_SINK_CM if height_cm < SHORT_FOLIAGE_MAX_HEIGHT_CM else TREE_BUSH_ROOT_SINK_CM

        gz, is_road, _, hit_label = _trace_ground_at(
            world, float(origin.x), float(origin.y), bottom_z + 220.0, bottom_z - 3500.0, ignore_actors
        )
        if gz is None:
            # Retry with a taller search column in case the tree floats far above terrain.
            gz, is_road, _, hit_label = _trace_ground_at(
                world, float(origin.x), float(origin.y), float(origin.z) + 2500.0, float(origin.z) - 8000.0, ignore_actors
            )
        if gz is None:
            continue

        actor_loc = actor.get_actor_location()
        new_x = float(actor_loc.x)
        new_y = float(actor_loc.y)
        new_z = float(actor_loc.z)
        did_nudge = False
        did_snap = False
        gap = bottom_z - gz

        if is_road:
            shoulder = _find_road_shoulder(world, float(origin.x), float(origin.y), gz, ignore_actors)
            if shoulder is not None:
                sx, sy, sgz = shoulde
                new_x += sx - float(origin.x)
                new_y += sy - float(origin.y)
                new_z = float(actor_loc.z) - (bottom_z - (sgz - sink_cm))
                nudged += 1
                did_nudge = True
                gap = max(0.0, bottom_z - sgz)
                gz = sgz

        if not did_nudge and gap > FLOAT_GAP_THRESHOLD_CM:
            new_z = float(actor_loc.z) - (gap + sink_cm)
            did_snap = True

        if did_snap or did_nudge:
            actor.modify()
            actor.set_actor_location(unreal.Vector(new_x, new_y, new_z), False, False)
            _safe_disable_nav(smc)
            if did_snap:
                snapped += 1
            if gap > max_gap:
                max_gap = gap
            if len(samples) < 20:
                samples.append({
                    "kind": "static_mesh_actor",
                    "label": label,
                    "mesh": mesh_name,
                    "old_bottom_z": round(bottom_z, 2),
                    "ground_z": round(gz, 2),
                    "gap_cm": round(gap, 2),
                    "road_nudged": did_nudge,
                    "hit": hit_label,
                })

    return {
        "static_trees_scanned": scanned,
        "static_trees_snapped": snapped,
        "static_road_nudged": nudged,
        "static_max_gap_cm": round(max_gap, 2),
        "samples": samples,
    }


def _fix_instanced_foliage(world, all_actors: list, ignore_actors: list) -> dict:
    comps_scanned = 0
    inst_scanned = 0
    inst_snapped = 0
    inst_nudged = 0
    max_gap = 0.0
    samples = []
    seen_comp_paths = set()

    for actor in all_actors:
        actor_cls = actor.get_class().get_name().lower()
        actor_label = actor.get_actor_label()
        is_ifa = "instancedfoliageactor" in actor_cls
        ism_comps = list(actor.get_components_by_class(unreal.InstancedStaticMeshComponent) or [])
        hism_comps = list(actor.get_components_by_class(unreal.HierarchicalInstancedStaticMeshComponent) or [])

        for comp in ism_comps + hism_comps:
            comp_path = comp.get_path_name()
            if comp_path in seen_comp_paths:
                continue
            seen_comp_paths.add(comp_path)

            mesh = None
            try:
                mesh = comp.static_mesh
            except Exception:
                pass
            if mesh is None:
                continue
            mesh_name = mesh.get_name()
            count = int(comp.get_instance_count())
            if count <= 0:
                continue

            combined = f"{actor_label} {comp.get_name()} {mesh_name}".lower()
            is_tree_or_bush = _is_foliage_name(combined, include_groundcover=False)
            is_groundcover = _is_foliage_name(combined, include_groundcover=True)
            if not is_ifa and not is_groundcover and "countyworldhism_" not in combined:
                continue

            comps_scanned += 1
            _safe_disable_nav(comp)
            pending_updates = []

            for i in range(count):
                inst_scanned += 1
                tx = comp.get_instance_transform(i, True)
                pos = tx.translation
                bottom_z, height_cm = _transformed_mesh_bottom_and_height(mesh, tx)
                sink_cm = SHORT_FOLIAGE_SINK_CM if height_cm < SHORT_FOLIAGE_MAX_HEIGHT_CM else TREE_BUSH_ROOT_SINK_CM

                gz, is_road, _, hit_label = _trace_ground_at(
                    world, float(pos.x), float(pos.y), bottom_z + 180.0, bottom_z - 3000.0, ignore_actors
                )
                if gz is None and is_tree_or_bush:
                    gz, is_road, _, hit_label = _trace_ground_at(
                        world, float(pos.x), float(pos.y), float(pos.z) + 2500.0, float(pos.z) - 8000.0, ignore_actors
                    )
                if gz is None:
                    continue

                gap = bottom_z - gz
                new_x = float(pos.x)
                new_y = float(pos.y)
                new_z = float(pos.z)
                did_nudge = False
                did_snap = False

                if is_road and is_tree_or_bush:
                    shoulder = _find_road_shoulder(world, float(pos.x), float(pos.y), gz, ignore_actors)
                    if shoulder is not None:
                        sx, sy, sgz = shoulde
                        new_x = sx
                        new_y = sy
                        new_z = float(pos.z) - (bottom_z - (sgz - sink_cm))
                        inst_nudged += 1
                        did_nudge = True
                        gap = max(0.0, bottom_z - sgz)
                        gz = sgz

                if not did_nudge and gap > FLOAT_GAP_THRESHOLD_CM:
                    new_z = float(pos.z) - (gap + sink_cm)
                    did_snap = True

                if did_snap or did_nudge:
                    new_tx = unreal.Transform()
                    new_tx.translation = unreal.Vector(new_x, new_y, new_z)
                    new_tx.rotation = tx.rotation
                    new_tx.scale3d = tx.scale3d
                    pending_updates.append((i, new_tx))
                    if did_snap:
                        inst_snapped += 1
                    if gap > max_gap:
                        max_gap = gap
                    if len(samples) < 20:
                        samples.append({
                            "kind": "hism_or_ism",
                            "actor": actor_label,
                            "mesh": mesh_name,
                            "instance_index": i,
                            "old_bottom_z": round(bottom_z, 2),
                            "ground_z": round(gz, 2),
                            "gap_cm": round(gap, 2),
                            "road_nudged": did_nudge,
                            "hit": hit_label,
                        })

            if pending_updates:
                actor.modify()
                comp.modify()
                last_idx = len(pending_updates) - 1
                for step, (inst_idx, new_tx) in enumerate(pending_updates):
                    comp.update_instance_transform(
                        inst_idx,
                        new_tx,
                        True,
                        step == last_idx,
                        True,
                    )
                try:
                    comp.mark_render_state_dirty()
                except Exception:
                    pass
                unreal.log(
                    f"[worldfix] {actor_label}/{comp.get_name()} ({mesh_name}): updated {len(pending_updates)}/{count} instances"
                )

    return {
        "hism_components_scanned": comps_scanned,
        "hism_instances_scanned": inst_scanned,
        "hism_instances_snapped": inst_snapped,
        "hism_road_nudged": inst_nudged,
        "hism_max_gap_cm": round(max_gap, 2),
        "samples": samples,
    }


def _inspect_and_clear_townhall_doors(all_actors: list) -> dict:
    pivot_xy = (TOWNHALL_PIVOT_X, TOWNHALL_PIVOT_Y)
    removed_doors = []
    townhall_bounds = {
        "pivot": {"x": TOWNHALL_PIVOT_X, "y": TOWNHALL_PIVOT_Y, "z": TOWNHALL_FLOOR_Z},
        "expected_portals": [
            {
                "index": idx,
                "name": name,
                "world_center": {
                    "x": TOWNHALL_PORTAL_WORLD_X,
                    "y": TOWNHALL_PIVOT_Y + offset_y,
                    "z": TOWNHALL_FLOOR_Z,
                },
                "clear_width_cm": 287.0,
                "clear_height_cm": 345.0,
            }
            for idx, (name, offset_y) in enumerate(
                zip(("South_Council", "Center_Lobby", "North_MainEntrance"), TOWNHALL_PORTAL_OFFSETS_Y)
            )
        ],
        "shells": {},
        "facade_portal_frames": {},
        "resident_registration_actor": None,
        "desk_location_cpp_ref": {"x": -25250.0, "y": -400.0, "z": 710.0},
    }

    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actors_to_destroy = []

    for actor in all_actors:
        label = actor.get_actor_label()
        if label in TOWNHALL_SHELL_LABELS:
            origin, extent = actor.get_actor_bounds(False, True)
            townhall_bounds["shells"][label] = {
                "location": _vec_dict(actor.get_actor_location()),
                "rotation_yaw": round(float(actor.get_actor_rotation().yaw), 2),
                "min": _vec_dict(origin - extent),
                "max": _vec_dict(origin + extent),
                "center": _vec_dict(origin),
                "extent": _vec_dict(extent),
            }
        elif label.startswith("TownHall_Facade_Portal_"):
            origin, extent = actor.get_actor_bounds(False, True)
            townhall_bounds["facade_portal_frames"][label] = {
                "min": _vec_dict(origin - extent),
                "max": _vec_dict(origin + extent),
                "center": _vec_dict(origin),
            }
        elif label == "TownHall_Resident_Registration" or "countytownhall" in actor.get_class().get_name().lower():
            townhall_bounds["resident_registration_actor"] = {
                "label": label,
                "class": actor.get_class().get_name(),
                "location": _vec_dict(actor.get_actor_location()),
                "rotation_yaw": round(float(actor.get_actor_rotation().yaw), 2),
            }

        # Never touch dynamic C++ ACountyTownHall sliding door components.
        if "countytownhall" in actor.get_class().get_name().lower():
            continue

        actor_loc = actor.get_actor_location()
        dist_2d = math.hypot(float(actor_loc.x) - pivot_xy[0], float(actor_loc.y) - pivot_xy[1])
        # Check building shells even if their pivot is slightly farther away.
        if dist_2d > TOWNHALL_DOOR_CLEAR_RADIUS_CM and label not in TOWNHALL_SHELL_LABELS:
            continue

        smcs = list(actor.get_components_by_class(unreal.StaticMeshComponent) or [])
        door_hits_on_actor = 0
        for comp in smcs:
            comp_name = comp.get_name().lower()
            if comp_name.startswith(("thdoor_", "townhallautodoor")):
                continue
            mesh_name = _mesh_name_for_comp(comp)
            is_target_door = mesh_name in BLOCKING_DOOR_NAMES or (
                mesh_name.startswith("sm_door") and "frame" not in mesh_name
            )
            if not is_target_door:
                continue
            comp_loc = comp.get_world_location()
            comp_dist_2d = math.hypot(float(comp_loc.x) - pivot_xy[0], float(comp_loc.y) - pivot_xy[1])
            if comp_dist_2d > TOWNHALL_DOOR_CLEAR_RADIUS_CM:
                continue
            # Only clear ground-floor doors obstructing the entrance openings.
            if float(comp_loc.z) >= 1100.0:
                continue

            comp.modify()
            comp.set_visibility(False, False)
            comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
            _safe_disable_nav(comp)
            door_hits_on_actor += 1
            removed_doors.append({
                "actor": label,
                "component": comp.get_name(),
                "mesh": mesh_name,
                "world_location": _vec_dict(comp_loc),
                "action": "hidden_and_collision_disabled",
            })

        # If this is a standalone single-mesh static door actor, destroy it cleanly.
        if (
            isinstance(actor, unreal.StaticMeshActor)
            and label not in TOWNHALL_SHELL_LABELS
            and len(smcs) == 1
            and door_hits_on_actor == 1
        ):
            actors_to_destroy.append((actor, label))

    for actor, label in actors_to_destroy:
        if actor_subsystem.destroy_actor(actor):
            for rec in removed_doors:
                if rec["actor"] == label:
                    rec["action"] = "destroyed_actor"

    return {
        "static_doors_removed": len(removed_doors),
        "removed_door_details": removed_doors,
        "townhall_bounds": townhall_bounds,
    }


def main() -> None:
    world = _get_editor_world()
    pinned_count = _pin_relevant_actors()
    unreal.log(f"[worldfix] Pinned {pinned_count} World Partition actors for grounding and Town Hall door cleanup.")

    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    all_actors = list(actor_subsystem.get_all_level_actors() or [])
    ignore_actors = _build_blocking_ignore_actors(all_actors)
    unreal.log(f"[worldfix] Scanning {len(all_actors)} loaded actors ({len(ignore_actors)} blocking foliage actors in trace ignore list).")

    static_res = _fix_static_trees(world, all_actors, ignore_actors)
    hism_res = _fix_instanced_foliage(world, all_actors, ignore_actors)
    door_res = _inspect_and_clear_townhall_doors(all_actors)

    saved = bool(unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True))

    report = {
        "timestamp_utc": datetime.now(timezone.utc).isoformat(),
        "map": MAP_PATH,
        "pinned_actors": pinned_count,
        "static_trees_scanned": static_res["static_trees_scanned"],
        "static_trees_snapped": static_res["static_trees_snapped"],
        "hism_components_scanned": hism_res["hism_components_scanned"],
        "hism_instances_scanned": hism_res["hism_instances_scanned"],
        "hism_instances_snapped": hism_res["hism_instances_snapped"],
        "road_foliage_nudged": static_res["static_road_nudged"] + hism_res["hism_road_nudged"],
        "static_doors_removed": door_res["static_doors_removed"],
        "max_gap_fixed_cm": round(max(static_res["static_max_gap_cm"], hism_res["hism_max_gap_cm"]), 2),
        "sample_snapped_trees": (static_res["samples"] + hism_res["samples"])[:20],
        "removed_door_details": door_res["removed_door_details"],
        "townhall_bounds": door_res["townhall_bounds"],
        "saved": saved,
    }

    REPORT_PATH.parent.mkdir(parents=True, exist_ok=True)
    REPORT_PATH.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")

    unreal.log(
        "[worldfix] COMPLETE: "
        f"static_trees_snapped={report['static_trees_snapped']}, "
        f"hism_instances_snapped={report['hism_instances_snapped']}, "
        f"road_foliage_nudged={report['road_foliage_nudged']}, "
        f"static_doors_removed={report['static_doors_removed']}, "
        f"max_gap_fixed_cm={report['max_gap_fixed_cm']}, "
        f"saved={saved}"
    )
    if townhall_bounds := report.get("townhall_bounds"):
        unreal.log(f"[worldfix] Town Hall bounds & portals: {json.dumps(townhall_bounds)}")
    if not saved:
        raise RuntimeError("Failed to save dirty packages after grounding foliage and clearing Town Hall doors.")


if __name__ == "__main__":
    main()
