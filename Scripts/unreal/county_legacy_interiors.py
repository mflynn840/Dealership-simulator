"""Dress existing Buildings04 instances without replacing their shells or doors."""

from __future__ import annotations

import re
from typing import NamedTuple

import unreal


# Assign the shell variants a finish and a purpose for their ground-floor rooms.
# The four generated civic sites retain their individually authored floor plans.
PROFILES = {
    "01": ("Neighborhood Shop", "SM_CountyLinearFixture", "SM_WoodenShelf_01"),
    "02": ("Terrace Residence", "SM_CountyPendant", "SM_Couch"),
    "03": ("Corner Office", "SM_CountyLinearFixture", "SM_Table_01"),
    "04": ("Townhouse", "SM_CountyPendant", "SM_Chair_02"),
    "05": ("Community Office", "SM_CountyPendant", "SM_Table_02"),
    "06": ("Service Office", "SM_CountyLinearFixture", "SM_Chair_01"),
    "07": ("Brick Row Residence", "SM_CountyPendant", "SM_Couch"),
    "08": ("Market Annex", "SM_CountyLinearFixture", "SM_WoodenShelf_02"),
    "09": ("Ridge Residence", "SM_CountyPendant", "SM_Chair_02"),
    "10": ("Meeting House", "SM_CountyPendant", "SM_Table_02"),
}
SHELL = re.compile(r"Bp_Building(\d\d)", re.IGNORECASE)
PREFIX = "CountyLegacyInterior_"


def _asset_name(comp):
    mesh = comp.get_editor_property("static_mesh")
    return mesh.get_name().lower() if mesh else ""


def _world_point(component, x, y, z):
    return unreal.MathLibrary.transform_location(component.get_world_transform(), unreal.Vector(x, y, z))


def _door_distance_sq(point, doors):
    return min(((door.x - point.x) ** 2 + (door.y - point.y) ** 2 for door in doors), default=float("inf"))


class TraceContact(NamedTuple):
    distance: float
    impact_point: unreal.Vector
    impact_normal: unreal.Vector
    hit_actor: unreal.Actor


def _trace(actor, start, end):
    hit = unreal.SystemLibrary.line_trace_single(
        actor, start, end, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [],
        unreal.DrawDebugTrace.NONE, False,
    )
    if hit is None:
        return None
    # HitResult's Python tuple follows UGameplayStatics::BreakHitResult.
    blocking, initial_overlap, _, distance, _, impact_point, _, impact_normal, _, hit_actor, *_ = hit.to_tuple()
    if not blocking or initial_overlap:
        return None
    return TraceContact(distance, impact_point, impact_normal, hit_actor)


def _inside_shell(actor, point, minimum_clearance):
    sample = point + unreal.Vector(0, 0, 125)
    walls = []
    for direction in (actor.get_actor_forward_vector(), actor.get_actor_right_vector()):
        for side in (-1.0, 1.0):
            hit = _trace(actor, sample, sample + direction * side * 2_500.0)
            if hit is None or hit.hit_actor != actor:
                return False
            walls.append(hit.distance)
    return min(walls) >= minimum_clearance


def _ground_room(actor, doors):
    # The original Buildings04 Blueprints are shells and generally use the
    # level surface. Probe potential interior positions against actual collision.
    origin, extent = actor.get_actor_bounds(False, False)
    spawn_z = actor.get_actor_location().z
    east, north = actor.get_actor_forward_vector(), actor.get_actor_right_vector()
    for dx, dy in ((0, 0), (250, 0), (-250, 0), (0, 250), (0, -250), (250, 250), (-250, -250)):
        probe = unreal.Vector(origin.x, origin.y, spawn_z) + east * dx + north * dy
        if abs(probe.x - origin.x) >= extent.x or abs(probe.y - origin.y) >= extent.y:
            continue
        ground = _trace(actor, probe + unreal.Vector(0, 0, 180), probe - unreal.Vector(0, 0, 165))
        if ground is None or ground.impact_normal.z < 0.85:
            continue
        floor = ground.impact_point
        if not _inside_shell(actor, floor, 125):
            continue
        ceiling = _trace(actor, floor + unreal.Vector(0, 0, 190), floor + unreal.Vector(0, 0, 1_200))
        if ceiling is None or ceiling.hit_actor != actor:
            continue
        if ceiling.distance < 58:
            continue
        furniture = None
        for direction in (east, east * -1.0, north, north * -1.0):
            candidate = floor + direction * 170.0
            if _inside_shell(actor, candidate, 95) and _door_distance_sq(candidate, doors) > 185.0 ** 2:
                support = _trace(actor, candidate + unreal.Vector(0, 0, 45),
                                 candidate - unreal.Vector(0, 0, 45))
                if support is not None and support.impact_normal.z > 0.85:
                    furniture = support.impact_point
                    break
        return floor, min(ceiling.impact_point.z - 4, floor.z + 420), furniture
    return None


def _spawn_detail(actor_subsystem, mesh, point, yaw, label, collision=False):
    orientation = unreal.Rotator()
    orientation.yaw = yaw
    item = actor_subsystem.spawn_actor_from_object(mesh, point, orientation)
    if item is None:
        raise RuntimeError(f"Could not place {label}")
    item.set_actor_label(label)
    item.set_editor_property("tags", [unreal.Name("CountyWorldDecorV1")])
    component = item.get_component_by_class(unreal.StaticMeshComponent)
    if not collision:
        component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    return item


def dress_legacy_buildings(actor_subsystem, kit, load_asset):
    partition = unreal.WorldPartitionBlueprintLibrary
    descriptors = [
        desc for desc in (partition.get_actor_descs() or [])
        if SHELL.search(str(desc.label)) or SHELL.search(str(desc.get_editor_property("class")))
        or str(desc.label).startswith(PREFIX)
    ]
    for start in range(0, len(descriptors), 16):
        partition.pin_actors([desc.guid for desc in descriptors[start:start + 16]])

    actors = actor_subsystem.get_all_level_actors()
    for actor in actors:
        if actor.get_actor_label().startswith(PREFIX) and actor.actor_has_tag("CountyWorldDecorV1"):
            actor_subsystem.destroy_actor(actor)

    results = []
    loaded_names = set()
    for actor in actor_subsystem.get_all_level_actors():
        if actor is None:
            continue
        match = SHELL.search(actor.get_class().get_name())
        if not match:
            continue
        loaded_names.add(str(actor.get_name()))
        if actor.actor_has_tag("CountyWorldDecorV1"):
            continue

        code = match.group(1)
        location = actor.get_actor_location()
        report = {"id": str(actor.get_name()), "label": actor.get_actor_label(), "shell": code,
                  "location_cm": [location.x, location.y, location.z], "rooms": []}
        results.append(report)
        if code not in PROFILES:
            report["status"] = "unmapped_shell"
            continue
        profile, light_mesh, furniture_name = PROFILES[code]
        report["profile"] = profile
        furniture = load_asset(f"/Game/OldFurniturePack_01/Meshes/{furniture_name}", profile)
        components = actor.get_components_by_class(unreal.StaticMeshComponent)
        doors = [component.get_world_location() for component in components if "door" in _asset_name(component)]
        roof = [component.get_world_location().z for component in components if _asset_name(component).startswith("sm_roof")]
        yaw = actor.get_actor_rotation().yaw
        seen = set()
        rooms = []
        for component in components:
            if not _asset_name(component).startswith("sm_floor") or not component.is_visible():
                continue
            bounds = component.get_editor_property("static_mesh").get_bounding_box()
            width, depth = bounds.max.x - bounds.min.x, bounds.max.y - bounds.min.y
            if width < 220 or depth < 220:
                continue
            x = (bounds.min.x + bounds.max.x) * 0.5
            y = (bounds.min.y + bounds.max.y) * 0.5
            center = _world_point(component, x, y, bounds.max.z)
            if not any(248.0 <= top - center.z <= 750.0 for top in roof):
                continue
            if abs(center.z - _world_point(component, bounds.max.x, bounds.max.y, bounds.max.z).z) > 5:
                continue
            cell = (round(center.x / 100), round(center.y / 100), round(center.z / 100))
            if cell in seen:
                continue
            seen.add(cell)
            candidate = _world_point(component, bounds.min.x + width * 0.22, y, bounds.max.z)
            clear = width >= 350 and depth >= 310 and _door_distance_sq(candidate, doors) > 185.0 ** 2
            rooms.append((component.get_name(), center, center.z + 248.0, candidate if clear else None))
        if not rooms:
            ground_layout = _ground_room(actor, doors)
            if ground_layout is not None:
                rooms.append(("ground_collision", *ground_layout))
        for floor_source, center, ceiling, candidate in rooms:
            index = len(report["rooms"]) + 1
            prefix = f"{PREFIX}{actor.get_name()}_{index:02d}"
            _spawn_detail(actor_subsystem, kit[light_mesh], unreal.Vector(center.x, center.y, ceiling),
                          yaw, prefix + "_Fixture")
            bulb = actor_subsystem.spawn_actor_from_class(
                unreal.PointLight, unreal.Vector(center.x, center.y, ceiling - 43.0), unreal.Rotator())
            if bulb is None:
                raise RuntimeError(f"Could not place {prefix} light")
            bulb.set_actor_label(prefix + "_Light")
            bulb.set_editor_property("tags", [unreal.Name("CountyWorldDecorV1")])
            source = bulb.get_component_by_class(unreal.PointLightComponent)
            source.set_editor_property("intensity_units", unreal.LightUnits.LUMENS)
            source.set_editor_property("intensity", 260.0)
            source.set_editor_property("attenuation_radius", 410.0)
            source.set_editor_property("cast_shadows", False)
            source.set_editor_property("light_color", unreal.Color(255, 228, 190, 255))

            if candidate is not None:
                _spawn_detail(actor_subsystem, furniture, candidate, yaw + 90.0, prefix + "_Furniture", collision=True)
            report["rooms"].append({"floor": floor_source, "location_cm": [center.x, center.y, center.z],
                                    "furniture": furniture_name if candidate is not None else None})
        report["status"] = "dressed" if report["rooms"] else "needs_measured_floor"

    for desc in descriptors:
        if not str(desc.label).startswith(PREFIX) and str(desc.name) not in loaded_names:
            results.append({"id": str(desc.name), "label": str(desc.label), "status": "descriptor_not_loaded", "rooms": []})
    return sorted(results, key=lambda report: report["id"])
