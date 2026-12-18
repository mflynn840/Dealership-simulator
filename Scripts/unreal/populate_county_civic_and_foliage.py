"""Create civic exteriors/interiors and native instanced county foliage.

Run from UE 5.9 Editor Python with Lvl_CountyDrivingSandbox open. The script
only removes actors carrying its own CountyWorldDecorV1 tag and only resets the
project-authored FoliageType assets under /Game/County/FoliageTypes.
"""

from __future__ import annotations

import json
import math
import random
import sys
from collections import defaultdict
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(__file__).resolve().parents[2]
SCRIPTS_DIR = PROJECT_ROOT / "Scripts"
LAYOUT_PATH = PROJECT_ROOT / "Config/CountyWorld/county_layout_v1.json"
CORE_HEIGHTMAP_PATH = PROJECT_ROOT / "Saved/CountyWorld/softened_core_heightmap_cm.bin"
if not CORE_HEIGHTMAP_PATH.is_file():
    CORE_HEIGHTMAP_PATH = PROJECT_ROOT / "Saved/CountyWorld/core_heightmap_cm.bin"
RESULT_PATH = PROJECT_ROOT / "Saved/CountyWorld/civic_foliage_import_result.json"
EXPECTED_LEVEL = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
GENERATED_TAG = "CountyWorldDecorV1"
OPTIMIZED_FOLIAGE_FOLDER = "/Game/County/Environment/Meshes/OptimizedFoliage"
COUNTY_TREE_SOURCE_IDS = ("02", "04", "07", "09", "10", "11", "16", "19", "21", "23")
COUNTY_TREE_MATERIAL_FOLDER = "/Game/County/Environment/Materials/CountyTrees"
HISM_CELL_SIZE_CM = 50_000.0
GENERATED_DESCRIPTOR_PREFIXES = (
    "CivicV1_",
    "CountyLegacyInterior_",
    "PrefabV1_",
    "CountyWorldHISM_",
    "CountyWorldSkyAtmosphereV1",
    "Enterprise County",
)

sys.path.insert(0, str(SCRIPTS_DIR))
sys.path.insert(0, str(Path(__file__).resolve().parent))

from county_environment_detail import dress_room, import_detail_meshes, make_water_material, place_water  # noqa: E402
from county_legacy_interiors import dress_legacy_buildings  # noqa: E402

from county_world_setdressing import (  # noqa: E402
    _distance_to_segment,
    civic_approach_routes,
    generate_foliage_plan,
    prefab_approach_routes,
    tree_orientation_and_base,
)
from county_world_terrain import height_at_world_cm, read_core_heightmap  # noqa: E402


CIVIC_SITES = (
    {
        "poi_id": "county.town_hall",
        "display_name": "ENTERPRISE COUNTY TOWN HALL",
        "blueprint": "/Game/Buildings04/Buildings/Bp_Building10",
        "scale": 1.45,
        # This Blueprint's entrance faces local -X. Rotate it south toward the
        # civic street; authored facade details use local +Y at front_yaw 180.
        "yaw": 90.0,
        "front_yaw": 180.0,
        "interior": "town_hall",
    },
    {
        "poi_id": "county.police_station",
        "display_name": "ENTERPRISE COUNTY POLICE DEPARTMENT",
        "blueprint": "/Game/Buildings04/Buildings/Bp_Building06",
        "scale": 1.45,
        "yaw": 90.0,
        "front_yaw": 180.0,
        "interior": "police",
    },
    {
        "poi_id": "county.courthouse",
        "display_name": "ENTERPRISE COUNTY COURTHOUSE",
        "blueprint": "/Game/Buildings04/Buildings/Bp_Building05",
        "scale": 1.4,
        "yaw": 90.0,
        "front_yaw": 180.0,
        "interior": "courthouse",
    },
    {
        "poi_id": "county.jail",
        "display_name": "ENTERPRISE COUNTY JAIL",
        "blueprint": "/Game/Buildings04/Buildings/Bp_Building07",
        "scale": 1.4,
        "yaw": 90.0,
        "front_yaw": 180.0,
        "interior": "jail",
    },
)


INTERIOR_PROPS = {
    "town_hall": (
        # Keep the center aisle clear from the doors to the public counter.
        ("SM_Couch", -5.8, 2.4, 90.0, 1.05),
        ("SM_Chair_02", -5.8, 0.4, 90.0, 1.0),
        ("SM_Table_02", -4.7, 1.5, 90.0, 0.82),
        ("SM_Carpet_02", -5.6, 1.7, 90.0, 1.05),
        ("SM_WoodenShelf_01", 5.8, 3.0, 180.0, 1.0),
        ("SM_WoodenShelf_02", 5.8, 4.6, 180.0, 1.0),
        ("SM_Table_01", 5.0, -5.4, 90.0, 1.18),
        ("SM_Chair_01", 5.9, -5.4, 90.0, 1.0),
        ("SM_Chair_01", 4.1, -5.4, -90.0, 1.0),
        ("SM_Carpet_01", 5.1, -5.4, 90.0, 1.20),
    ),
    "police": (
        ("SM_Table_02", -3.0, -2.0, 0.0, 1.1),
        ("SM_Chair_01", -3.0, -4.0, 180.0, 1.2),
        ("SM_Chair_01", -1.0, -4.0, 180.0, 1.2),
        ("SM_Table_01", 3.0, 2.0, 90.0, 1.1),
        ("SM_Chair_02", 2.0, 4.0, 270.0, 1.1),
        ("SM_WoodenShelf_01", -5.0, 4.0, 0.0, 1.2),
        ("SM_WoodenShelf_02", 5.0, 4.0, 0.0, 1.2),
        ("SM_Couch", 0.0, -7.0, 0.0, 1.0),
        ("SM_Table_02", 0.0, -10.0, 0.0, 1.1),
        ("SM_Chair_01", -2.0, -12.0, 180.0, 1.0),
        ("SM_Chair_01", 2.0, -12.0, 180.0, 1.0),
        ("SM_Table_01", -6.0, -2.0, 90.0, 1.0),
        ("SM_Chair_02", -7.5, -2.0, 270.0, 1.0),
    ),
    "courthouse": (
        ("SM_Table_02", 0.0, 3.0, 0.0, 1.4),
        ("SM_Table_01", -3.0, -1.0, 0.0, 1.2),
        ("SM_Table_01", 3.0, -1.0, 0.0, 1.2),
        ("SM_Chair_01", -5.0, -5.0, 0.0, 1.15),
        ("SM_Chair_01", -2.5, -5.0, 0.0, 1.15),
        ("SM_Chair_01", 0.0, -5.0, 0.0, 1.15),
        ("SM_Chair_01", 2.5, -5.0, 0.0, 1.15),
        ("SM_Chair_01", 5.0, -5.0, 0.0, 1.15),
        ("SM_Carpet_01", 0.0, -8.0, 0.0, 1.8),
        ("SM_WoodenShelf_02", -5.0, 4.0, 0.0, 1.1),
        ("SM_Table_02", 0.0, -10.0, 0.0, 1.35),
        ("SM_Chair_02", -4.0, 2.0, 0.0, 1.1),
        ("SM_Chair_02", -2.0, 2.0, 0.0, 1.1),
        ("SM_Chair_02", 2.0, 2.0, 0.0, 1.1),
        ("SM_Chair_02", 4.0, 2.0, 0.0, 1.1),
    ),
    "jail": (
        ("SM_Table_02", 0.0, -4.0, 0.0, 1.1),
        ("SM_Chair_01", 0.0, -6.0, 180.0, 1.1),
        ("SM_Table_01", -4.0, 1.0, 90.0, 1.0),
        ("SM_Chair_02", -5.5, 1.0, 270.0, 1.05),
        ("SM_WoodenShelf_01", 5.0, 4.0, 0.0, 1.15),
        ("SM_WoodenShelf_02", -5.0, 4.0, 0.0, 1.15),
        ("SM_Couch", 0.0, 6.0, 0.0, 0.95),
        ("SM_Table_01", 0.0, -9.0, 0.0, 1.0),
        ("SM_Chair_01", -2.0, -11.0, 180.0, 1.0),
        ("SM_Chair_01", 2.0, -11.0, 180.0, 1.0),
    ),
}


def _load_asset(path: str, label: str) -> object:
    asset = unreal.load_asset(path)
    if asset is None:
        raise RuntimeError(f"Could not load {label}: {path}")
    return asset


def _ensure_content_directory(path: str) -> None:
    if unreal.EditorAssetLibrary.does_directory_exist(path):
        return
    unreal.EditorAssetLibrary.make_directory(path)
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        raise RuntimeError(f"Could not create Content Browser folder {path}")


def _world_position(
    local_x_m: float,
    local_y_m: float,
    anchor_cm: tuple[float, float, float],
    core: object,
    z_offset_cm: float = 0.0,
) -> unreal.Vector:
    x_cm = anchor_cm[0] + local_x_m * 100.0
    y_cm = anchor_cm[1] + local_y_m * 100.0
    z_cm = height_at_world_cm(core, x_cm, y_cm) + z_offset_cm
    return unreal.Vector(x_cm, y_cm, z_cm)


def _tag(actor: unreal.Actor, label: str, extra_tags: tuple[str, ...] = ()) -> None:
    tags = {str(value) for value in actor.get_editor_property("tags")}
    tags.add(GENERATED_TAG)
    tags.add(f"CountyWorldFeature_{label}")
    tags.update(extra_tags)
    actor.set_editor_property("tags", [unreal.Name(value) for value in sorted(tags)])


def _clean_generated_actors(actor_subsystem: unreal.EditorActorSubsystem) -> None:
    descriptors = unreal.WorldPartitionBlueprintLibrary.get_actor_descs() or []
    generated_guids = [
        descriptor.guid
        for descriptor in descriptors
        if str(descriptor.label).startswith(GENERATED_DESCRIPTOR_PREFIXES)
    ]
    for start in range(0, len(generated_guids), 16):
        unreal.WorldPartitionBlueprintLibrary.pin_actors(generated_guids[start : start + 16])
    if generated_guids:
        unreal.log(f"Pinned {len(generated_guids)} previous County World actors before idempotent cleanup in 16-actor batches.")
    to_remove = []
    for actor in actor_subsystem.get_all_level_actors():
        tags = {str(value) for value in actor.get_editor_property("tags")}
        if GENERATED_TAG in tags:
            to_remove.append(actor)
    for actor in to_remove:
        actor_subsystem.destroy_actor(actor)


def _spawn_mesh(
    actor_subsystem: unreal.EditorActorSubsystem,
    mesh: unreal.StaticMesh,
    location: unreal.Vector,
    yaw: float,
    scale: tuple[float, float, float],
    label: str,
    material: unreal.MaterialInterface | None = None,
    disable_collision: bool = False,
    pitch: float = 0.0,
    roll: float = 0.0,
) -> unreal.Actor:
    rotation = unreal.Rotator()
    rotation.yaw = yaw
    rotation.pitch = pitch
    rotation.roll = roll
    actor = actor_subsystem.spawn_actor_from_object(mesh, location, rotation)
    if actor is None:
        raise RuntimeError(f"Could not spawn mesh actor {label}")
    actor.set_actor_label(label)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    component = actor.get_component_by_class(unreal.StaticMeshComponent)
    if component is None:
        raise RuntimeError(f"Generated mesh actor {label} has no StaticMeshComponent")
    if material is not None:
        for slot in range(component.get_num_materials()):
            component.set_material(slot, material)
    if disable_collision:
        component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        component.set_editor_property("can_ever_affect_navigation", False)
    _tag(actor, label)
    return actor


def _spawn_box(
    actor_subsystem: unreal.EditorActorSubsystem,
    cube_mesh: unreal.StaticMesh,
    material: unreal.MaterialInterface,
    position: unreal.Vector,
    dimensions_cm: tuple[float, float, float],
    label: str,
    yaw: float = 0.0,
    pitch: float = 0.0,
    roll: float = 0.0,
) -> unreal.Actor:
    # The Engine BasicShapes cube is 100 cm on each axis.
    return _spawn_mesh(
        actor_subsystem,
        cube_mesh,
        position,
        yaw,
        tuple(max(value / 100.0, 0.01) for value in dimensions_cm),
        label,
        material,
        pitch=pitch,
        roll=roll,
    )


def _create_solid_material(
    asset_tools: unreal.AssetTools,
    name: str,
    color: unreal.LinearColor,
) -> unreal.MaterialInstanceConstant:
    path = f"/Game/County/Environment/Materials/{name}"
    material = unreal.load_asset(path)
    if material is None:
        factory = unreal.MaterialInstanceConstantFactoryNew()
        material = asset_tools.create_asset(
            name,
            "/Game/County/Environment/Materials",
            unreal.MaterialInstanceConstant,
            factory,
        )
    if material is None:
        raise RuntimeError(f"Could not create project material instance {path}")
    parent = _load_asset("/Engine/BasicShapes/BasicShapeMaterial", "basic-shape material")
    material.set_editor_property("parent", parent)
    unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(material, "Color", color)
    if not unreal.EditorAssetLibrary.save_asset(material.get_path_name()):
        raise RuntimeError(f"Could not save project material {path}")
    return material


def _local_offset(x_m: float, y_m: float, yaw_degrees: float) -> tuple[float, float]:
    angle = math.radians(yaw_degrees)
    return (
        x_m * math.cos(angle) - y_m * math.sin(angle),
        x_m * math.sin(angle) + y_m * math.cos(angle),
    )


def _site_world_position(
    location: unreal.Vector,
    local_x_m: float,
    local_y_m: float,
    yaw: float,
    z_offset_cm: float,
) -> unreal.Vector:
    offset_x, offset_y = _local_offset(local_x_m, local_y_m, yaw)
    return unreal.Vector(
        location.x + offset_x * 100.0,
        location.y + offset_y * 100.0,
        location.z + z_offset_cm,
    )


def _spawn_civic_frontage(
    actor_subsystem: unreal.EditorActorSubsystem,
    asset_tools: unreal.AssetTools,
    site: dict[str, object],
    location: unreal.Vector,
    bounds_origin: unreal.Vector,
    bounds_extent: unreal.Vector,
    ground_z: float,
    cube: unreal.StaticMesh,
    steps_mesh: unreal.StaticMesh,
    materials: dict[str, unreal.MaterialInterface],
) -> int:
    site_id = str(site["poi_id"])
    interior = str(site["interior"])
    yaw = float(site["front_yaw"])
    # The modular-house root pivot sits behind the south facade. Derive the
    # wall plane from the loaded mesh bounds so civic details stay outdoors.
    facade_local_y = (location.y - (bounds_origin.y - bounds_extent.y)) / 100.0
    frontage_width = min(max(bounds_extent.x * 1.48, 1_100.0), 1_500.0)
    column_x = frontage_width * 0.5
    count = 0

    # A broad stone portal, canopy, and glazed public entrance establish a
    # civic scale above the licensed modular building shell.
    for side in (-1.0, 1.0):
        position = _site_world_position(location, side * column_x / 100.0, facade_local_y + 0.42, yaw, 420.0)
        _spawn_box(actor_subsystem, cube, materials["stone"], position, (92.0, 88.0, 840.0), f"CivicV1_{interior}_stone_pier_{int(side)}", yaw)
        base = _site_world_position(location, side * column_x / 100.0, facade_local_y + 0.53, yaw, 28.0)
        _spawn_box(actor_subsystem, cube, materials["stone"], base, (100.0, 105.0, 56.0), f"CivicV1_{interior}_pier_base_{int(side)}", yaw)
        count += 2

    lintel = _site_world_position(location, 0.0, facade_local_y + 0.61, yaw, 850.0)
    _spawn_box(actor_subsystem, cube, materials["stone"], lintel, (frontage_width + 200.0, 120.0, 82.0), f"CivicV1_{interior}_portal_lintel", yaw)
    plaque = _site_world_position(location, 0.0, facade_local_y + 0.16, yaw, 935.0)
    _spawn_box(actor_subsystem, cube, materials["forest"], plaque, (frontage_width - 420.0, 28.0, 58.0), f"CivicV1_{interior}_identity_plaque", yaw)
    plaque_rule = _site_world_position(location, 0.0, facade_local_y + 0.18, yaw, 971.0)
    _spawn_box(actor_subsystem, cube, materials["gold"], plaque_rule, (frontage_width - 470.0, 34.0, 7.0), f"CivicV1_{interior}_identity_plaque_rule", yaw)
    _spawn_text_sign(
        actor_subsystem,
        str(site["display_name"]),
        # The text actor is oriented by its native +X face normal. Keep it just
        # proud of the plaque rather than embedded in the stone/metal box.
        _site_world_position(location, 0.0, facade_local_y + 0.34, yaw, 935.0),
        yaw,
        f"CivicV1_{interior}_identity_plaque_text",
        world_size=36.0,
        color=unreal.Color(242, 232, 207, 255),
    )
    canopy = _site_world_position(location, 0.0, facade_local_y + 0.9, yaw, 380.0)
    _spawn_box(actor_subsystem, cube, materials["roof"], canopy, (frontage_width + 260.0, 180.0, 28.0), f"CivicV1_{interior}_entry_canopy", yaw)
    count += 5

    # Warm canopy lighting provides a readable public entrance at dusk/night.
    # These are small, non-shadow-casting fixtures; they do not alter the
    # shared county lighting rig or the preserved vehicle-campus environment.
    for light_index, local_x in enumerate((-column_x / 100.0 + 1.0, 0.0, column_x / 100.0 - 1.0), start=1):
        light_location = _site_world_position(location, local_x, facade_local_y + 0.70, yaw, 365.0)
        light = actor_subsystem.spawn_actor_from_class(unreal.PointLight, light_location, unreal.Rotator())
        if light is None:
            raise RuntimeError(f"Could not create civic entry light {interior}:{light_index}")
        light.set_actor_label(f"CivicV1_{interior}_entry_light_{light_index}")
        light_component = light.get_component_by_class(unreal.PointLightComponent)
        if light_component is None:
            raise RuntimeError(f"Civic entry light {interior}:{light_index} has no light component")
        light_component.set_editor_property("intensity", 650.0)
        light_component.set_editor_property("attenuation_radius", 950.0)
        # Unreal's editor FColor bridge arrives in BGR order here.
        light_component.set_editor_property("light_color", unreal.Color(110, 190, 255, 255))
        light_component.set_editor_property("cast_shadows", False)
        _tag(light, f"CivicV1_{interior}_entry_light_{light_index}")
        count += 1

    for side in (-1.0, 1.0):
        glazing = _site_world_position(location, side * (column_x - 175.0) / 100.0, facade_local_y + 0.12, yaw, 270.0)
        _spawn_box(actor_subsystem, cube, materials["glazing"], glazing, (230.0, 20.0, 270.0), f"CivicV1_{interior}_entry_glazing_{int(side)}", yaw)
        count += 1

    # Use the licensed masonry stair mesh for real treads and risers. It ends
    # just outside the facade and rises to the authored door sill.
    stair_scale = (
        900.0 / 181.2811,
        500.0 / 183.1704,
        145.0 / 107.1274,
    )
    stair_start = _site_world_position(
        location, 0.0, facade_local_y, yaw, 0.0
    )
    _spawn_mesh(
        actor_subsystem,
        steps_mesh,
        stair_start,
        yaw,
        stair_scale,
        f"CivicV1_{interior}_entry_stair",
    )
    count += 1

    # ADA-style level approach and stainless handrails beside the steps.
    ramp_side = 1.0 if interior in {"police", "jail"} else -1.0
    ramp_x = ramp_side * (frontage_width / 100.0 * 0.5 + 2.0)
    ramp_length_cm = 17_400.0
    ramp_angle_degrees = math.degrees(math.atan2(145.0, ramp_length_cm))
    ramp_center_y = facade_local_y + ramp_length_cm / 200.0
    ramp = _site_world_position(location, ramp_x, ramp_center_y, yaw, 72.5)
    _spawn_box(actor_subsystem, cube, materials["sidewalk"], ramp, (190.0, ramp_length_cm, 18.0), f"CivicV1_{interior}_accessible_approach", yaw, roll=-ramp_angle_degrees)
    for rail_side in (-1.0, 1.0):
        rail = _site_world_position(location, ramp_x + rail_side * 0.98, ramp_center_y, yaw, 172.5)
        _spawn_box(actor_subsystem, cube, materials["metal"], rail, (8.0, ramp_length_cm, 8.0), f"CivicV1_{interior}_ramp_rail_{int(rail_side)}", yaw, roll=-ramp_angle_degrees)
    count += 3

    # A compact stone monument sign faces arriving traffic.
    monument = _site_world_position(location, 0.0, 21.5, yaw, 60.0)
    _spawn_box(actor_subsystem, cube, materials["stone"], monument, (470.0, 72.0, 120.0), f"CivicV1_{interior}_monument_base", yaw)
    sign_face = _site_world_position(location, 0.0, 21.45, yaw, 132.0)
    _spawn_box(actor_subsystem, cube, materials["forest"], sign_face, (440.0, 24.0, 115.0), f"CivicV1_{interior}_monument_face", yaw)
    _spawn_text_sign(
        actor_subsystem,
        str(site["display_name"]).replace("ENTERPRISE COUNTY ", "ENTERPRISE COUNTY\n"),
        _site_world_position(location, 0.0, 21.72, yaw, 138.0),
        yaw,
        f"CivicV1_{interior}_monument_text",
        world_size=20.0,
        color=unreal.Color(126, 207, 238, 255),
    )
    count += 2

    # Simple striped flag geometry keeps the civic campus readable at street
    # level while using project-owned material instances.
    flag_pole_x = -column_x / 100.0 - 3.0
    pole = _site_world_position(location, flag_pole_x, 3.8, yaw, 400.0)
    _spawn_box(actor_subsystem, cube, materials["metal"], pole, (12.0, 12.0, 800.0), f"CivicV1_{interior}_flag_pole", yaw)
    flag_center_x = flag_pole_x + 1.0
    flag_center_y = 3.8
    stripe_height = 10.0
    for stripe_index in range(13):
        stripe = _site_world_position(
            location,
            flag_center_x,
            flag_center_y,
            yaw,
            740.0 - stripe_index * stripe_height,
        )
        _spawn_box(
            actor_subsystem,
            cube,
            materials["flag_red"] if stripe_index % 2 == 0 else materials["flag_white"],
            stripe,
            (205.0, 5.0, stripe_height),
            f"CivicV1_{interior}_flag_stripe_{stripe_index + 1:02d}",
            yaw,
        )
        count += 1
    canton = _site_world_position(location, flag_center_x - 0.58, flag_center_y - 0.02, yaw, 716.0)
    _spawn_box(actor_subsystem, cube, materials["flag_blue"], canton, (88.0, 7.0, 56.0), f"CivicV1_{interior}_flag_canton", yaw)
    count += 2

    # Parking planters and bollards frame the drive without blocking the doors.
    for side in (-1.0, 1.0):
        planter = _site_world_position(location, side * 10.4, 17.0, yaw, 34.0)
        _spawn_box(actor_subsystem, cube, materials["stone"], planter, (260.0, 90.0, 68.0), f"CivicV1_{interior}_planter_{int(side)}", yaw)
        for bollard_index in range(2):
            bollard = _site_world_position(location, side * 8.0, 6.5 + bollard_index * 1.3, yaw, 42.0)
            _spawn_box(actor_subsystem, cube, materials["metal"], bollard, (18.0, 18.0, 84.0), f"CivicV1_{interior}_bollard_{int(side)}_{bollard_index + 1}", yaw)
        count += 3

    if interior == "jail":
        # Enclosed secure yard and a vehicle sally-port gate.
        fence_material = materials["metal"]
        fence_z = ground_z + 155.0
        for side in (-1.0, 1.0):
            for segment_index in range(7):
                x = side * 33.0
                y = -27.0 + segment_index * 9.0
                pos = _site_world_position(location, x, y, yaw, fence_z - location.z)
                _spawn_box(actor_subsystem, cube, fence_material, pos, (14.0, 900.0, 310.0), f"CivicV1_jail_secure_fence_side_{int(side)}_{segment_index + 1}", yaw)
                count += 1
        for side in (-1.0, 1.0):
            for segment_index in range(4):
                x = -27.0 + segment_index * 9.0
                if side < 0 and segment_index in (1, 2):
                    continue
                y = side * 27.0
                pos = _site_world_position(location, x, y, yaw, fence_z - location.z)
                _spawn_box(actor_subsystem, cube, fence_material, pos, (900.0, 14.0, 310.0), f"CivicV1_jail_secure_fence_end_{int(side)}_{segment_index + 1}", yaw)
                count += 1
        gate = _site_world_position(location, 0.0, -27.0, yaw, fence_z - location.z)
        _spawn_box(actor_subsystem, cube, materials["dark_metal"], gate, (1_800.0, 18.0, 310.0), "CivicV1_jail_sally_port_gate", yaw)
        count += 1
    return count


def _spawn_text_sign(
    actor_subsystem: unreal.EditorActorSubsystem,
    text: str,
    position: unreal.Vector,
    yaw: float,
    label: str,
    world_size: float = 58.0,
    color: unreal.Color | None = None,
) -> unreal.Actor:
    rotation = unreal.Rotator()
    # TextRender's local +X axis is its face normal, +Y is the baseline, and
    # +Z is glyph height. Turn the face from the house's south-facing local
    # +Y normal while keeping the baseline level and readable from the road.
    rotation.yaw = yaw + 90.0
    actor = actor_subsystem.spawn_actor_from_class(unreal.TextRenderActor, position, rotation)
    if actor is None:
        raise RuntimeError(f"Could not spawn sign {label}")
    actor.set_actor_label(label)
    component = actor.get_component_by_class(unreal.TextRenderComponent)
    if component is None:
        raise RuntimeError(f"Text sign {label} has no TextRenderComponent")
    component.set_text(unreal.Text(text))
    component.set_editor_property("world_size", world_size)
    component.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    component.set_editor_property(
        "text_render_color", color or unreal.Color(241, 224, 164, 255)
    )
    component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    _tag(actor, label)
    return actor


def _spawn_civic_interior_fitout(
    actor_subsystem: unreal.EditorActorSubsystem,
    site: dict[str, object],
    bounds_origin: unreal.Vector,
    ground_z: float,
    cube: unreal.StaticMesh,
    materials: dict[str, unreal.MaterialInterface],
    detail_meshes: dict[str, unreal.StaticMesh],
) -> int:
    """Add legible public-service, courtroom and secure-intake room cues."""
    interior = str(site["interior"])
    yaw = float(site["yaw"])
    anchor = unreal.Vector(bounds_origin.x, bounds_origin.y, ground_z)
    fixtures: dict[str, tuple[tuple[float, float, float, str], ...]] = {
        "town_hall": ((-3.8, 0.0, 1.0, "PUBLIC SERVICE COUNTER"),),
        "police": ((-3.5, 0.0, 1.0, "RECEPTION AND REPORTS"),),
        "courthouse": ((-3.8, 0.0, 1.0, "CLERK OF COURT"), (3.0, 0.0, 1.0, "COURTROOM")),
        "jail": ((-3.0, 0.0, 1.0, "VISITOR CHECK-IN"), (1.8, 0.0, 1.0, "BOOKING AND INTAKE")),
    }
    count = 0

    def add_box(
        local_x: float,
        local_y: float,
        z_offset: float,
        dimensions: tuple[float, float, float],
        material_key: str,
        suffix: str,
        box_yaw: float | None = None,
    ) -> None:
        nonlocal count
        position = _site_world_position(anchor, local_x, local_y, yaw, z_offset)
        _spawn_box(
            actor_subsystem,
            cube,
            materials[material_key],
            position,
            dimensions,
            f"CivicV1_{interior}_{suffix}",
            yaw if box_yaw is None else box_yaw,
        )
        count += 1

    # A public counter has a finished wood cap, darker transaction face and
    # accessible return space at one end. Its center aisle remains open.
    counter_x = -2.4 if interior != "courthouse" else -3.0
    add_box(counter_x, 0.0, 48.0, (70.0, 490.0, 86.0), "partition", "counter_base")
    add_box(counter_x, 0.0, 94.0, (96.0, 530.0, 12.0), "wood", "counter_top")
    add_box(counter_x, -2.2, 45.0, (76.0, 38.0, 80.0), "dark_metal", "counter_access_panel")

    if interior == "police":
        # Report terminal and secure records cabinets at the staff side of the lobby.
        add_box(1.8, 4.8, 92.0, (62.0, 68.0, 68.0), "dark_metal", "report_terminal")
        add_box(2.4, -4.6, 112.0, (90.0, 75.0, 215.0), "wood", "secure_records_cabinet")
        add_box(3.2, -4.6, 227.0, (96.0, 81.0, 8.0), "gold", "secure_records_cabinet_marker")
    elif interior == "courthouse":
        # A raised bench and witness stand make the courtroom direction clear.
        add_box(6.0, 0.0, 28.0, (260.0, 780.0, 36.0), "wood", "courtroom_dais")
        add_box(5.3, 0.0, 96.0, (110.0, 620.0, 100.0), "wood", "judge_bench")
        add_box(2.4, 0.0, 70.0, (70.0, 110.0, 110.0), "wood", "witness_stand")
        for row in range(3):
            for seat in range(5):
                y = -4.4 + seat * 2.2
                x = -0.7 - row * 1.35
                position = _site_world_position(anchor, x, y, yaw, 24.0)
                _spawn_box(
                    actor_subsystem,
                    cube,
                    materials["wood"],
                    position,
                    (92.0, 90.0, 48.0),
                    f"CivicV1_courthouse_gallery_bench_{row + 1}_{seat + 1}",
                    float(site["front_yaw"]),
                )
                count += 1
    elif interior == "jail":
        # A restrained barred intake/cell divider sits beyond a clear center aisle.
        for side in (-1.0, 1.0):
            for bar_index in range(7):
                y = side * (1.55 + bar_index * 0.43)
                if abs(y) < 2.2:
                    continue
                add_box(4.8, y, 112.0, (8.0, 8.0, 224.0), "dark_metal", f"cell_bar_{int(side)}_{bar_index + 1}")
            add_box(4.8, side * 2.9, 218.0, (10.0, 310.0, 10.0), "metal", f"cell_header_{int(side)}")
            add_box(4.8, side * 3.0, 34.0, (310.0, 205.0, 14.0), "partition", f"cell_bunk_{int(side)}", float(site["front_yaw"]))
        custody_position = _site_world_position(anchor, 5.6, 1.6, yaw, 105.0)
        custody_marker = actor_subsystem.spawn_actor_from_class(unreal.TargetPoint, custody_position, unreal.Rotator())
        if custody_marker is None:
            raise RuntimeError("Could not place the jail custody destination")
        custody_marker.set_actor_label("CivicV1_jail_quest_custody")
        _tag(custody_marker, "CivicV1_jail_quest_custody", ("CountyQuestCustody",))
        count += 1

    count += dress_room(
        actor_subsystem, detail_meshes, interior, anchor, yaw, _site_world_position,
        _spawn_mesh, _tag, _load_asset,
    )
    for index, (local_x, local_y, _, text) in enumerate(fixtures[interior], start=1):
        sign_position = _site_world_position(anchor, local_x + 1.1, local_y, yaw, 230.0)
        _spawn_text_sign(
            actor_subsystem,
            text,
            sign_position,
            float(site["front_yaw"]),
            f"CivicV1_{interior}_interior_wayfinding_{index}",
            world_size=28.0,
            color=unreal.Color(226, 230, 216, 255),
        )
        count += 1
    if interior == "town_hall":
        _spawn_text_sign(
            actor_subsystem, "MAYOR'S OFFICE",
            _site_world_position(anchor, 3.6, -5.4, yaw, 225.0),
            yaw, "CivicV1_town_hall_mayor_wayfinding", world_size=22.0,
        )
        count += 1
    if interior in ("town_hall", "jail"):
        speaker = "mayor" if interior == "town_hall" else "warden"
        local_x, local_y = (5.8, -6.6) if interior == "town_hall" else (1.8, 1.4)
        position = _site_world_position(anchor, local_x, local_y, yaw, 105.0)
        marker = actor_subsystem.spawn_actor_from_class(unreal.TargetPoint, position, unreal.Rotator())
        if marker is None:
            raise RuntimeError(f"Could not place story contact pin for {speaker}")
        marker.set_actor_label(f"CivicV1_{interior}_quest_{speaker}")
        _tag(marker, f"CivicV1_{interior}_quest_{speaker}", (f"CountyQuestContact_{speaker}",))
        count += 1
    return count


def _street_prop_material_for_slot(
    asset_key: str,
    slot_name: str,
    slot_index: int,
    materials: dict[str, unreal.MaterialInterface],
) -> unreal.MaterialInterface:
    slot = slot_name.lower()
    if asset_key == "bench":
        if "metal" in slot:
            return materials["dark_metal"]
        if "wood" in slot or slot_index == 0:
            return materials["wood"]
        return materials["stone"]
    if asset_key == "planter":
        return materials["stone"]
    if asset_key == "lantern":
        return materials["dark_metal"]
    if asset_key == "stop_sign":
        return materials["dark_metal"] if "metal" in slot else materials["stop_red"]
    if asset_key == "barrier":
        return materials["dark_metal"] if "metal" in slot else materials["gold"]
    raise ValueError(f"No County material mapping for street prop {asset_key}:{slot_name}")


def _prepare_street_prop_meshes(
    materials: dict[str, unreal.MaterialInterface],
) -> tuple[dict[str, unreal.StaticMesh], dict[str, list[str]]]:
    """Duplicate five CC-BY meshes and sever the unused vendor material graph."""
    source_root = "/Game/Street_Props_Pack_V1/Mesh"
    destination_root = "/Game/County/Environment/Meshes/StreetProps"
    _ensure_content_directory(destination_root)
    selected = {
        "bench": ("SM_Bench_2", "SM_CountyStreetBench"),
        "planter": ("SM_Flower_Pot", "SM_CountyStreetPlanter"),
        "lantern": ("SM_Lantern_1", "SM_CountyStreetLantern"),
        "stop_sign": ("SM_Sign_4", "SM_CountyStopSign"),
        "barrier": ("SM_Barrier", "SM_CountyJailVehicleBarrier"),
    }
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    dependency_options = unreal.AssetRegistryDependencyOptions(
        include_hard_package_references=True,
        include_soft_package_references=True,
        include_game_package_references=True,
        include_editor_only_package_references=True,
    )
    prepared: dict[str, unreal.StaticMesh] = {}
    dependencies: dict[str, list[str]] = {}
    for asset_key, (source_name, destination_name) in selected.items():
        source_path = f"{source_root}/{source_name}"
        destination_path = f"{destination_root}/{destination_name}"
        source = _load_asset(source_path, f"Fab street prop {source_name}")
        duplicate = unreal.EditorAssetLibrary.load_asset(destination_path)
        if duplicate is None:
            duplicate = unreal.EditorAssetLibrary.duplicate_asset(source_path, destination_path)
        if duplicate is None or not isinstance(duplicate, unreal.StaticMesh):
            raise RuntimeError(f"Could not prepare map-owned street mesh {destination_path}")

        original_slots = duplicate.get_editor_property("static_materials")
        mapped_slots = []
        for slot_index, original_slot in enumerate(original_slots):
            slot_name = str(original_slot.get_editor_property("material_slot_name"))
            material = _street_prop_material_for_slot(
                asset_key, slot_name, slot_index, materials
            )
            mapped_slots.append(
                unreal.StaticMaterial(
                    material_interface=material,
                    material_slot_name=original_slot.get_editor_property("material_slot_name"),
                    uv_channel_data=original_slot.get_editor_property("uv_channel_data"),
                )
            )
        duplicate.set_editor_property("static_materials", mapped_slots)
        if not unreal.EditorAssetLibrary.save_asset(destination_path):
            raise RuntimeError(f"Could not save map-owned street mesh {destination_path}")
        prepared[asset_key] = duplicate
        dependency_packages = registry.get_dependencies(
            unreal.Name(destination_path), dependency_options
        ) or []
        dependencies[destination_name] = sorted(str(item) for item in dependency_packages)
    return prepared, dependencies


PREFAB_SITES = (
    {
        "key": "car_dealer",
        "poi_id": "county.commercial_center",
        "layout": "car_dealer_layout.json",
        "source_root": "/Game/Car_Dealer/Meshes",
        "destination_folder": "/Game/County/Environment/Meshes/FabPrefabs/CarDealer",
        "label": "Enterprise County Auto Mall",
        # The showroom doors and business sign sit on the source scene's +Y
        # face. Rotate that public frontage toward the south parcel driveway.
        "yaw": 180.0,
    },
    {
        "key": "gas_station",
        "poi_id": "county.gas_station",
        "layout": "gas_station_layout.json",
        "source_root": "/Game/Modern_Gas_Station/Meshes",
        "destination_folder": "/Game/County/Environment/Meshes/FabPrefabs/GasStation",
        "label": "Enterprise County Gas and Market",
        "yaw": 180.0,
    },
    {
        "key": "factory",
        "poi_id": "county.industrial_logistics",
        "layout": "factory_layout.json",
        "source_root": "/Game/Factory_Pack_V1/Meshes",
        "destination_folder": "/Game/County/Environment/Meshes/FabPrefabs/Factory",
        "label": "Enterprise County Logistics Works",
        "yaw": 0.0,
    },
)


def _prefab_material_for_slot(
    asset_key: str,
    mesh_name: str,
    slot_name: str,
    source_material_name: str,
    materials: dict[str, unreal.MaterialInterface],
) -> unreal.MaterialInterface:
    """Replace Fab demo material graphs with the project's licensed materials."""
    token = f"{mesh_name} {slot_name} {source_material_name}".lower()
    if any(value in token for value in ("glass", "glazing", "window")):
        return materials["glazing"]
    if any(value in token for value in ("wood", "timber", "desk", "counter", "shelf")):
        return materials["wood"]
    if any(value in token for value in ("metal", "steel", "iron", "fence", "barrier")):
        return materials["dark_metal"]
    if any(value in token for value in ("roof", "asphalt", "road", "blacktop")):
        return materials["roof"]
    if any(value in token for value in ("floor", "tile", "carpet")):
        return materials["floor"]
    if any(value in token for value in ("plant", "flower", "grass")):
        return materials["stone"]
    if asset_key == "factory" and any(value in token for value in ("wall", "hall", "brick")):
        return materials["stone"]
    if asset_key == "gas_station" and any(value in token for value in ("pump", "station", "sign")):
        return materials["gold"] if "sign" in token else materials["metal"]
    if asset_key == "car_dealer" and any(value in token for value in ("display", "showroom")):
        return materials["floor"]
    return materials["stone"]


def _keep_original_prefab_materials(asset_key: str, mesh_name: str) -> bool:
    """Retain authored facade PBR on the dealership's principal shell meshes."""
    if asset_key != "car_dealer":
        return False
    token = mesh_name.casefold()
    return any(
        part in token
        for part in (
            "house_1",
            "house_floor",
            "house_wall",
            "house_window",
            "outsidefloor",
            "roof_",
            "door_",
            "doorframe",
            "door_frame",
            "curb",
            "ramp",
            "stair",
            "step",
            "garage_gate",
            "fence",
            "gate",
        )
    )


def _prepare_fab_prefab_meshes(
    materials: dict[str, unreal.MaterialInterface],
) -> dict[str, dict[str, unreal.StaticMesh]]:
    """Make County-owned mesh copies with no runtime dependency on Fab folders."""
    prepared: dict[str, dict[str, unreal.StaticMesh]] = {}
    for site in PREFAB_SITES:
        _ensure_content_directory(site["destination_folder"])
        layout = json.loads(
            (PROJECT_ROOT / "Config/CountyWorld/prefabs" / site["layout"]).read_text(
                encoding="utf-8"
            )
        )
        source_meshes = sorted({item["mesh"].split(".")[0] for item in layout["actors"]})
        site_meshes: dict[str, unreal.StaticMesh] = {}
        for source_path in source_meshes:
            source_name = source_path.rsplit("/", 1)[-1]
            destination_path = (
                f"{site['destination_folder']}/SM_County_{site['key']}_{source_name}"
            )
            source_asset = _load_asset(
                source_path,
                f"Fab prefab mesh {site['key']}:{source_name}",
            )
            if unreal.EditorAssetLibrary.does_asset_exist(destination_path):
                mesh = unreal.EditorAssetLibrary.load_asset(destination_path)
                if mesh is None:
                    raise RuntimeError(f"Could not load existing map-owned mesh {destination_path}")
            else:
                mesh = unreal.EditorAssetLibrary.duplicate_asset(
                    source_asset.get_path_name(), destination_path
                )
                if mesh is None:
                    raise RuntimeError(f"Could not duplicate selected Fab mesh {source_path}")
            if not isinstance(mesh, unreal.StaticMesh):
                raise RuntimeError(f"Fab prefab asset is not a StaticMesh: {source_path}")

            slots = []
            source_slots = source_asset.get_editor_property("static_materials")
            for slot_index, source_slot in enumerate(source_slots):
                source_material = source_slot.get_editor_property("material_interface")
                source_material_name = (
                    source_material.get_name() if source_material is not None else ""
                )
                original_slot_name = source_slot.get_editor_property("material_slot_name")
                replacement = (
                    source_material
                    if _keep_original_prefab_materials(site["key"], source_name)
                    else _prefab_material_for_slot(
                        site["key"],
                        source_name,
                        str(original_slot_name or slot_index),
                        source_material_name,
                        materials,
                    )
                )
                slots.append(
                    unreal.StaticMaterial(
                        material_interface=replacement,
                        material_slot_name=original_slot_name,
                        uv_channel_data=source_slot.get_editor_property("uv_channel_data"),
                    )
                )
            mesh.set_editor_property("static_materials", slots)
            if not unreal.EditorAssetLibrary.save_asset(destination_path):
                raise RuntimeError(f"Could not save project-owned mesh {destination_path}")
            site_meshes[source_path] = mesh
        prepared[site["key"]] = site_meshes
    return prepared


def _place_fab_prefabs(
    actor_subsystem: unreal.EditorActorSubsystem,
    layout: dict[str, object],
    core: object,
    anchor: tuple[float, float, float],
    prepared_meshes: dict[str, dict[str, unreal.StaticMesh]],
    detail_meshes: dict[str, unreal.StaticMesh],
) -> list[dict[str, object]]:
    """Rebuild the selected walkable Fab demo scenes at their county POIs."""
    positions = {
        poi["poi_id"]: tuple(float(value) for value in poi["local_position_m"])
        for poi in layout["points_of_interest"]
    }
    results = []
    for site in PREFAB_SITES:
        site_id = site["poi_id"]
        if site_id not in positions:
            raise RuntimeError(f"Fab prefab {site['key']} has no layout POI {site_id}")
        poi_x, poi_y = positions[site_id]
        base = _world_position(poi_x, poi_y, anchor, core)
        yaw = float(site["yaw"])
        c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        prefab_layout = json.loads(
            (PROJECT_ROOT / "Config/CountyWorld/prefabs" / site["layout"]).read_text(
                encoding="utf-8"
            )
        )
        mesh_map = prepared_meshes[site["key"]]
        placed = 0
        for index, item in enumerate(prefab_layout["actors"], start=1):
            source_mesh_path = item["mesh"].split(".")[0]
            mesh = mesh_map.get(source_mesh_path)
            if mesh is None:
                raise RuntimeError(
                    f"No County-owned mesh for {site['key']} prefab source {source_mesh_path}"
                )
            dx, dy, dz = item["translation_cm"]
            world_x = base.x + dx * c - dy * s
            world_y = base.y + dx * s + dy * c
            world_z = base.z + dz
            roll, pitch, source_yaw = item["rotation_deg"]
            actor_yaw = float(source_yaw) + yaw
            scale = tuple(float(value) for value in item["scale"])
            source_name = source_mesh_path.rsplit("/", 1)[-1]
            actor = _spawn_mesh(
                actor_subsystem,
                mesh,
                unreal.Vector(world_x, world_y, world_z),
                actor_yaw,
                scale,
                f"PrefabV1_{site['key']}_{index:03d}_{source_name}",
                pitch=float(pitch),
                roll=float(roll),
            )
            component = actor.get_component_by_class(unreal.StaticMeshComponent)
            if component is None:
                raise RuntimeError(f"Prefab actor {actor.get_actor_label()} has no mesh component")
            mesh_token = source_name.lower()
            if "door" in mesh_token or "slide" in mesh_token:
                component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
            _tag(actor, site_id, (f"CountyPOI_{site_id.replace('.', '_')}",))
            placed += 1
        room_details = dress_room(
            actor_subsystem, detail_meshes, site["key"], base, yaw, _site_world_position,
            _spawn_mesh, _tag, _load_asset,
        )
        results.append(
            {
                "poi_id": site_id,
                "room_detail_actor_count": room_details,
                "label": site["label"],
                "source_license": "CC-BY 4.0",
                "actor_count": placed,
                "unique_project_owned_mesh_count": len(mesh_map),
                "yaw_degrees": yaw,
                "walkable_shell": True,
                "source_materials": (
                    "authored facade PBR retained on selected dealership shell meshes; "
                    "project-owned/credited materials on secondary meshes"
                    if site["key"] == "car_dealer"
                    else "replaced with project-owned/credited map materials"
                ),
            }
        )
    return results


def _add_civic_street_props(
    actor_subsystem: unreal.EditorActorSubsystem,
    core: object,
    anchor: tuple[float, float, float],
    meshes: dict[str, unreal.StaticMesh],
) -> dict[str, int]:
    """Dress public approaches with benches, tree-side planters and lanterns."""
    counts = {name: 0 for name in meshes}
    for site in CIVIC_SITES:
        poi_x, poi_y = site["local_xy_m"]
        root_x, root_y = poi_x, poi_y - 8.0
        root = _world_position(root_x, root_y, anchor, core)
        yaw = float(site["front_yaw"])
        locations = {
            "bench": ((-9.0, 4.5), (9.0, 4.5)),
            "planter": ((-11.0, 6.5), (11.0, 6.5)),
            "lantern": ((-13.0, 3.0), (13.0, 3.0)),
        }
        for asset_key, offsets in locations.items():
            mesh = meshes[asset_key]
            for index, (local_x, local_y) in enumerate(offsets, start=1):
                xoff, yoff = _local_offset(local_x, local_y, yaw)
                x_cm = root.x + xoff * 100.0
                y_cm = root.y + yoff * 100.0
                z_cm = height_at_world_cm(core, x_cm, y_cm)
                if asset_key == "bench":
                    z_cm += 8.0
                _spawn_mesh(
                    actor_subsystem,
                    mesh,
                    unreal.Vector(x_cm, y_cm, z_cm),
                    yaw,
                    (1.0, 1.0, 1.0),
                    f"CivicV1_{site['interior']}_{asset_key}_{index}",
                )
                counts[asset_key] += 1

        if site["interior"] == "jail":
            # Keep the secure vehicle gate visually distinct from public parking.
            xoff, yoff = _local_offset(0.0, -27.0, yaw)
            barrier_location = _world_position(
                root_x + xoff,
                root_y + yoff,
                anchor,
                core,
                22.0,
            )
            _spawn_mesh(
                actor_subsystem,
                meshes["barrier"],
                barrier_location,
                yaw,
                (1.0, 1.0, 1.0),
                "CivicV1_jail_vehicle_sally_port_barrier",
            )
            counts["barrier"] += 1
        elif site["interior"] == "town_hall":
            # One marked stop sits on the public approach to the civic square.
            xoff, yoff = _local_offset(8.0, 27.0, yaw)
            sign_location = _world_position(
                root_x + xoff,
                root_y + yoff,
                anchor,
                core,
                0.0,
            )
            _spawn_mesh(
                actor_subsystem,
                meshes["stop_sign"],
                sign_location,
                yaw,
                (1.0, 1.0, 1.0),
                "CivicV1_downtown_civic_stop_sign",
            )
            counts["stop_sign"] += 1
    return counts


def _add_civic_approach_connections(
    actor_subsystem: unreal.EditorActorSubsystem,
    layout: dict[str, object],
    core: object,
    anchor: tuple[float, float, float],
    cube: unreal.StaticMesh,
    materials: dict[str, unreal.MaterialInterface],
) -> dict[str, object]:
    """Build gently sloped drive aisles and flanking sidewalks to road surfaces."""
    roads_by_id = {
        str(road["road_id"]): road
        for road in layout["road_graph"]["segments"]
    }
    road_width = {
        "highway": 16.0,
        "major_arterial": 14.0,
        "collector": 10.0,
        "rural": 8.0,
        "industrial": 10.0,
    }
    routes = []
    detail_count = 0
    access_routes = civic_approach_routes(layout) + prefab_approach_routes(layout)
    for index, (poi_id, start, end) in enumerate(access_routes, start=1):
        dx_m, dy_m = end[0] - start[0], end[1] - start[1]
        length_m = math.hypot(dx_m, dy_m)
        if length_m < 4.0:
            raise RuntimeError(f"Access drive for {poi_id} is too short to meet the road edge")
        yaw = math.degrees(math.atan2(dy_m, dx_m))
        start_x = anchor[0] + start[0] * 100.0
        start_y = anchor[1] + start[1] * 100.0
        end_x = anchor[0] + end[0] * 100.0
        end_y = anchor[1] + end[1] * 100.0
        start_z = height_at_world_cm(core, start_x, start_y)
        end_z = height_at_world_cm(core, end_x, end_y)
        midpoint_x, midpoint_y = (start_x + end_x) * 0.5, (start_y + end_y) * 0.5
        midpoint_z = height_at_world_cm(core, midpoint_x, midpoint_y)
        pitch = math.degrees(math.atan2(end_z - start_z, length_m * 100.0))
        center = unreal.Vector(midpoint_x, midpoint_y, midpoint_z + 8.0)
        label = poi_id.removeprefix("county.").replace(".", "_")
        drive = _spawn_box(
            actor_subsystem,
            cube,
            materials["asphalt"],
            center,
            (length_m * 100.0 + 120.0, 1_200.0, 18.0),
            f"CivicV1_{label}_road_driveway",
            yaw,
            pitch,
        )
        _tag(drive, f"{poi_id}_road_connection")
        detail_count += 1

        # Keep a continuous pedestrian path on both sides of vehicle traffic.
        for side in (-1.0, 1.0):
            offset_x, offset_y = _local_offset(0.0, side * 7.25, yaw)
            sidewalk_x, sidewalk_y = midpoint_x + offset_x * 100.0, midpoint_y + offset_y * 100.0
            sidewalk_z = height_at_world_cm(core, sidewalk_x, sidewalk_y) + 7.0
            sidewalk = _spawn_box(
                actor_subsystem,
                cube,
                materials["sidewalk"],
                unreal.Vector(sidewalk_x, sidewalk_y, sidewalk_z),
                (length_m * 100.0 + 100.0, 170.0, 14.0),
                f"CivicV1_{label}_approach_sidewalk_{int(side)}",
                yaw,
                pitch,
            )
            _tag(sidewalk, f"{poi_id}_road_connection")
            detail_count += 1

        nearest_road = min(
            roads_by_id.values(),
            key=lambda road: min(
                _distance_to_segment(end[0], end[1], start_point, end_point)
                for start_point, end_point in zip(
                    road["points_local_m"], road["points_local_m"][1:]
                )
            ),
        )
        routes.append(
            {
                "poi_id": poi_id,
                "start_local_m": list(start),
                "end_local_m": list(end),
                "road_id": nearest_road["road_id"],
                "driveway_width_m": 12.0,
                "sidewalk_count": 2,
                "length_m": round(length_m, 2),
            }
        )
    return {"route_count": len(routes), "routes": routes, "detail_actor_count": detail_count}


def _county_tree_mesh(index: int) -> unreal.StaticMesh:
    if not 0 <= index < len(COUNTY_TREE_SOURCE_IDS):
        raise RuntimeError(f"County tree index is outside the ten authored variants: {index}")
    asset_path = f"{OPTIMIZED_FOLIAGE_FOLDER}/SM_CountyTree_{index + 1:02d}"
    mesh = _load_asset(asset_path, f"green County tree variant {index + 1}")
    return mesh


def _county_tree_material(index: int) -> unreal.MaterialInterface:
    if not 0 <= index < len(COUNTY_TREE_SOURCE_IDS):
        raise RuntimeError(f"County tree material index is outside the ten authored variants: {index}")
    asset_path = f"{COUNTY_TREE_MATERIAL_FOLDER}/M_CountyTree_{index + 1:02d}"
    return _load_asset(asset_path, f"green County tree material {index + 1}")


def _tree_transform(
    mesh: unreal.StaticMesh,
    transform: unreal.Transform,
    yaw: float,
) -> None:
    bounds = mesh.get_bounding_box()
    pitch, roll, base_z = tree_orientation_and_base(
        (bounds.min.x, bounds.min.y, bounds.min.z),
        (bounds.max.x, bounds.max.y, bounds.max.z),
    )
    rotation = unreal.Rotator()
    rotation.yaw = yaw
    rotation.pitch = pitch
    rotation.roll = roll
    transform.rotation = rotation.quaternion()
    position = transform.translation
    transform.translation = unreal.Vector(position.x, position.y, position.z - base_z * transform.scale3d.z)


def _spawn_hism_clusters(
    actor_subsystem: unreal.EditorActorSubsystem,
    mesh: unreal.StaticMesh,
    transforms: list[unreal.Transform],
    name: str,
    min_cull: int,
    max_cull: int,
    material: unreal.MaterialInterface | None = None,
) -> int:
    """Create persisted HISM components in 500 m World Partition cells."""
    subobject_subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    casts_shadow = name.startswith(("FT_CountyTree_", "CountyTree_"))
    groups: dict[tuple[int, int], list[unreal.Transform]] = defaultdict(list)
    actor_centres: dict[tuple[int, int], tuple[float, float, float]] = {}
    for transform in transforms:
        world_position = transform.translation
        local_x = world_position.x - _ANCHOR[0]
        local_y = world_position.y - _ANCHOR[1]
        cell = (math.floor(local_x / HISM_CELL_SIZE_CM), math.floor(local_y / HISM_CELL_SIZE_CM))
        centre_x = _ANCHOR[0] + (cell[0] + 0.5) * HISM_CELL_SIZE_CM
        centre_y = _ANCHOR[1] + (cell[1] + 0.5) * HISM_CELL_SIZE_CM
        centre_z = height_at_world_cm(_CORE, centre_x, centre_y)
        actor_centres[cell] = (centre_x, centre_y, centre_z)
        local_transform = unreal.Transform()
        local_transform.translation = unreal.Vector(
            world_position.x - centre_x,
            world_position.y - centre_y,
            world_position.z - centre_z,
        )
        local_transform.rotation = transform.rotation
        local_transform.scale3d = transform.scale3d
        groups[cell].append(local_transform)

    for cell, cell_transforms in sorted(groups.items()):
        centre = actor_centres[cell]
        location = unreal.Vector(*centre)
        rotation = unreal.Rotator()
        actor = actor_subsystem.spawn_actor_from_class(unreal.StaticMeshActor, location, rotation)
        if actor is None:
            raise RuntimeError(f"Could not spawn HISM cluster {name} at cell {cell}")
        label = f"CountyWorldHISM_{name}_Cell_{cell[0]:+03d}_{cell[1]:+03d}"
        actor.set_actor_label(label)
        _tag(actor, label, ("CountyWorldHISM",))
        root = actor.get_component_by_class(unreal.StaticMeshComponent)
        if root is None:
            raise RuntimeError(f"Generated HISM host {label} has no root mesh component")
        root.set_editor_property("static_mesh", None)
        root.set_visibility(False, True)
        root.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        root.set_editor_property("can_ever_affect_navigation", False)

        handles = subobject_subsystem.k2_gather_subobject_data_for_instance(actor)
        if not handles:
            raise RuntimeError(f"Could not gather subobjects for HISM host {label}")
        params = unreal.AddNewSubobjectParams(
            parent_handle=handles[0],
            new_class=unreal.HierarchicalInstancedStaticMeshComponent,
            blueprint_context=None,
        )
        component_handle, fail_reason = subobject_subsystem.add_new_subobject(params)
        component_data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(component_handle)
        component = unreal.SubobjectDataBlueprintFunctionLibrary.get_object(component_data)
        if component is None:
            raise RuntimeError(f"Could not add HISM component to {label}: {fail_reason}")
        component.set_editor_property("static_mesh", mesh)
        if material is not None:
            for slot in range(component.get_num_materials()):
                component.set_material(slot, material)
        component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        component.set_editor_property("can_ever_affect_navigation", False)
        component.set_editor_property("instance_start_cull_distance", min_cull)
        component.set_editor_property("instance_end_cull_distance", max_cull)
        component.set_editor_property("cast_shadow", casts_shadow)
        component.set_editor_property("cast_dynamic_shadow", False)
        component.set_editor_property("cast_static_shadow", casts_shadow)
        try:
            component.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
        except (AttributeError, TypeError, ValueError):
            pass

        for transform in cell_transforms:
            if component.add_instance(transform, False) < 0:
                raise RuntimeError(f"HISM component rejected an instance for {label}")
        actual_count = component.get_instance_count()
        if actual_count != len(cell_transforms):
            raise RuntimeError(
                f"HISM cluster {label} has {actual_count} instances; expected {len(cell_transforms)}"
            )
    return len(transforms)


def _create_foliage(
    world: unreal.World,
    asset_tools: unreal.AssetTools,
    actor_subsystem: unreal.EditorActorSubsystem,
    plan: list[object],
) -> dict[str, int]:
    grouped: dict[tuple[str, int], list[object]] = defaultdict(list)
    for instance in plan:
        grouped[(instance.kind, instance.mesh_index)].append(instance)

    counts: dict[str, int] = {}
    for (kind, mesh_index), instances in sorted(grouped.items()):
        if kind == "tree":
            name = f"FT_CountyTree_{mesh_index + 1:02d}"
            min_cull, max_cull = 18_000, 42_000
        elif kind == "grass":
            path = "/Game/Fab/Game_ready_grass/game_ready_grass/StaticMeshes/game_ready_grass"
            name = "FT_CountyGrass_GLBCBY"
            min_cull, max_cull = 6_000, 10_000
        else:
            path = f"/Game/Foliage_Vol01/Meshs/SM_Bush_Flower{mesh_index + 1}"
            name = f"FT_CountyShrub_{mesh_index + 1:02d}"
            min_cull, max_cull = 11_000, 21_000
        if kind == "tree":
            mesh = _county_tree_mesh(mesh_index)
        else:
            mesh = _load_asset(path, f"{kind} mesh")
        unreal.log(
            f"Preparing partitioned HISM group {name}: {len(instances)} instances on {mesh.get_path_name()}"
        )
        transforms = []
        for instance in instances:
            x_cm = instance.x_m * 100.0
            y_cm = instance.y_m * 100.0
            z_cm = height_at_world_cm(
                _CORE,
                _ANCHOR[0] + x_cm,
                _ANCHOR[1] + y_cm,
            )
            transform = unreal.Transform()
            transform.translation = unreal.Vector(_ANCHOR[0] + x_cm, _ANCHOR[1] + y_cm, z_cm)
            rotation = unreal.Rotator()
            rotation.yaw = instance.yaw_degrees
            transform.rotation = rotation.quaternion()
            transform.scale3d = unreal.Vector(instance.scale, instance.scale, instance.scale)
            if kind == "tree":
                _tree_transform(mesh, transform, instance.yaw_degrees)
            transforms.append(transform)
        tree_material = _county_tree_material(mesh_index) if kind == "tree" else None
        _spawn_hism_clusters(
            actor_subsystem, mesh, transforms, name, min_cull, max_cull, tree_material
        )
        counts[name] = len(transforms)
    return counts


def _place_civic_sites(
    actor_subsystem: unreal.EditorActorSubsystem,
    core: object,
    anchor: tuple[float, float, float],
    meshes: dict[str, unreal.StaticMesh],
    materials: dict[str, unreal.MaterialInterface],
    detail_meshes: dict[str, unreal.StaticMesh],
) -> tuple[list[dict[str, object]], int]:
    building_results: list[dict[str, object]] = []
    detail_count = 0
    cube = meshes["cube"]
    asphalt = materials["asphalt"]
    interior_count = 0

    for site in CIVIC_SITES:
        poi_x, poi_y = site["local_xy_m"]
        bp = _load_asset(site["blueprint"], site["poi_id"])
        blueprint_class = bp.generated_class()
        # The pack's root pivot is at its public entrance. Its local -X entry
        # face points south at yaw 90, with the building mass behind it.
        root_x, root_y = poi_x, poi_y - 8.0
        location = _world_position(root_x, root_y, anchor, core)
        rotation = unreal.Rotator()
        rotation.yaw = site["yaw"]
        building = actor_subsystem.spawn_actor_from_class(blueprint_class, location, rotation)
        if building is None:
            raise RuntimeError(f"Could not spawn civic Blueprint {site['blueprint']}")
        building.set_actor_scale3d(unreal.Vector(site["scale"], site["scale"], site["scale"]))
        building.set_actor_label(site["display_name"].title())
        _tag(building, site["poi_id"], (f"CountyPOI_{site['poi_id'].replace('.', '_')}",))
        for component in building.get_components_by_class(unreal.StaticMeshComponent):
            component_mesh = component.get_editor_property("static_mesh")
            if component_mesh is not None and component_mesh.get_name().lower().startswith("sm_door"):
                # The doors are fixed static display meshes; clear their blocker
                # collision so the entrance openings remain usable on foot.
                component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
            if component_mesh is not None and "balcony" in component_mesh.get_name().lower():
                # These civic conversions use the residential pack as a shell;
                # its projecting house balcony reads poorly across an office frontage.
                component.set_visibility(False, True)
                component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        bounds_origin, bounds_extent = building.get_actor_bounds(False, True)
        ground_z = location.z
        # Remove the residential roof pieces from these civic conversions and
        # use their lower eave datum for a compact, flat roof hidden behind the
        # new parapet. Keep the source wall, windows, glass and doors intact.
        roof_eave_local_z = math.inf
        for component in building.get_components_by_class(unreal.StaticMeshComponent):
            mesh = component.get_editor_property("static_mesh")
            if mesh is None or "roof" not in mesh.get_name().lower():
                continue
            relative_location = component.get_editor_property("relative_location")
            roof_eave_local_z = min(roof_eave_local_z, float(relative_location.z))
            component.set_visibility(False, True)
            component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        if not math.isfinite(roof_eave_local_z):
            roof_eave_local_z = 700.0
        roof_top = location.z + roof_eave_local_z * float(site["scale"])
        roof_width = max(bounds_extent.x * 2.0 + 40.0, 600.0)
        roof_depth = max(bounds_extent.y * 2.0 + 40.0, 600.0)
        roof_cap = unreal.Vector(bounds_origin.x, bounds_origin.y, roof_top + 8.0)
        _spawn_box(
            actor_subsystem,
            cube,
            materials["roof"],
            roof_cap,
            (roof_width, roof_depth, 16.0),
            f"CivicV1_{site['interior']}_flat_roof_cap",
        )
        # Keep the parapet below one metre so the flat civic roofline does not
        # swallow the second storey from the public approach.
        parapet_height = 82.0
        parapet_z = roof_top + parapet_height * 0.5
        for side, offset in (("north", 1.0), ("south", -1.0)):
            _spawn_box(
                actor_subsystem,
                cube,
                materials["roof"],
                unreal.Vector(bounds_origin.x, bounds_origin.y + offset * (bounds_extent.y + 30.0), parapet_z),
                (roof_width, 38.0, parapet_height),
                f"CivicV1_{site['interior']}_roof_parapet_{side}",
            )
        for side, offset in (("east", 1.0), ("west", -1.0)):
            _spawn_box(
                actor_subsystem,
                cube,
                materials["roof"],
                unreal.Vector(bounds_origin.x + offset * (bounds_extent.x + 30.0), bounds_origin.y, parapet_z),
                (38.0, roof_depth, parapet_height),
                f"CivicV1_{site['interior']}_roof_parapet_{side}",
            )
        detail_count += 5

        detail_count += _spawn_civic_frontage(
            actor_subsystem,
            unreal.AssetToolsHelpers.get_asset_tools(),
            site,
            location,
            bounds_origin,
            bounds_extent,
            ground_z,
            cube,
            meshes["steps"],
            materials,
        )
        floor_depth_cm = 16.0
        floor = _spawn_box(
            actor_subsystem,
            cube,
            materials["wood"] if site["interior"] == "courthouse" else materials["floor"],
            unreal.Vector(bounds_origin.x, bounds_origin.y, ground_z - 2.0),
            (max(bounds_extent.x * 1.74, 600.0), max(bounds_extent.y * 1.72, 800.0), floor_depth_cm),
            f"CivicV1_{site['interior']}_walkable_floor",
        )
        _tag(floor, site["poi_id"] + "_floor")
        detail_count += 1

        # Room divisions keep a wide public aisle and leave 1.7 m door openings.
        # The public counters, furniture, and wayfinding sit inside those rooms.
        wall_mat = materials["partition"]
        partition_specs = (
            (-3.7, -1.7, 1.5, "side", -1), (-3.7, 1.7, 1.5, "side", -1),
            (3.7, -1.7, 1.5, "side", 1), (3.7, 1.7, 1.5, "side", 1),
            (-2.25, 3.4, 1.7, "rear", -1), (2.25, 3.4, 1.7, "rear", 1),
        )
        for part_index, (local_x, local_y, length_m, wall_kind, side) in enumerate(partition_specs, 1):
            offset_x, offset_y = _local_offset(local_x, local_y, site["yaw"])
            partition_position = unreal.Vector(
                bounds_origin.x + offset_x * 100.0,
                bounds_origin.y + offset_y * 100.0,
                ground_z + 145.0,
            )
            is_side_wall = wall_kind == "side"
            partition = _spawn_box(
                actor_subsystem,
                cube,
                wall_mat,
                partition_position,
                ((length_m if is_side_wall else 1.8) * 100.0,
                 (0.18 if is_side_wall else 0.18) * 100.0,
                 290.0),
                f"CivicV1_{site['interior']}_partition_{part_index}",
                yaw=site["yaw"] + (90.0 if is_side_wall else 0.0),
            )
            _tag(partition, site["poi_id"] + "_interior")
            detail_count += 1
            trim_material = materials["wood"] if site["interior"] in ("town_hall", "courthouse") else materials["dark_metal"]
            trim_yaw = site["yaw"] + (90.0 if is_side_wall else 0.0)
            for face in (-1.0, 1.0):
                dx, dy = _local_offset(0.0, 0.105 * face, trim_yaw)
                trim_location = unreal.Vector(partition_position.x + dx * 100.0,
                                              partition_position.y + dy * 100.0, ground_z + 17.0)
                _spawn_mesh(actor_subsystem, cube, trim_location, trim_yaw,
                            (length_m if is_side_wall else 1.80, 0.035, 0.13),
                            f"CivicV1_{site['interior']}_baseboard_{part_index}_{int(face)}",
                            material=trim_material, disable_collision=True)
                detail_count += 1

        # Add finished open-door jambs on the rear offices and public-service
        # wings. These are solid visual frames with no door leaf to obstruct play.
        for door_index, (local_x, local_y, orientation) in enumerate(
            ((-3.7, 0.0, "side"), (3.7, 0.0, "side"), (-0.9, 3.4, "rear"), (0.9, 3.4, "rear")),
            1,
        ):
            for jamb_side in (-1.0, 1.0):
                jamb_x = local_x if orientation == "side" else local_x
                jamb_y = local_y + jamb_side * 0.82 if orientation == "side" else local_y
                if orientation == "rear":
                    jamb_x = local_x + jamb_side * 0.82
                offset_x, offset_y = _local_offset(jamb_x, jamb_y, site["yaw"])
                jamb_position = unreal.Vector(
                    bounds_origin.x + offset_x * 100.0,
                    bounds_origin.y + offset_y * 100.0,
                    ground_z + 108.0,
                )
                jamb = _spawn_box(
                    actor_subsystem,
                    cube,
                    materials["wood"],
                    jamb_position,
                    (12.0, 16.0, 216.0),
                    f"CivicV1_{site['interior']}_door_{door_index}_jamb_{int(jamb_side)}",
                    yaw=site["yaw"],
                )
                _tag(jamb, site["poi_id"] + "_interior")
                detail_count += 1

        # A short return wall and glazed transaction opening make the service
        # side feel like a working public building without closing circulation.
        return_wall = _spawn_box(
            actor_subsystem,
            cube,
            wall_mat,
            _site_world_position(bounds_origin, -0.9, -2.6, site["yaw"], 132.0),
            (250.0, 18.0, 264.0),
            f"CivicV1_{site['interior']}_service_return_wall",
            yaw=site["yaw"],
        )
        _tag(return_wall, site["poi_id"] + "_interior")
        detail_count += 1

        for item_index, (mesh_name, local_x, local_y, local_yaw, item_scale) in enumerate(
            INTERIOR_PROPS[site["interior"]]
        ):
            mesh = _load_asset(
                f"/Game/OldFurniturePack_01/Meshes/{mesh_name}",
                f"{site['interior']} furnishing",
            )
            offset_x, offset_y = _local_offset(local_x, local_y, site["yaw"])
            furniture = _spawn_mesh(
                actor_subsystem,
                mesh,
                unreal.Vector(
                    bounds_origin.x + offset_x * 100.0,
                    bounds_origin.y + offset_y * 100.0,
                    ground_z + 12.0,
                ),
                site["yaw"] + local_yaw,
                (item_scale, item_scale, item_scale),
                f"CivicV1_{site['interior']}_interior_{item_index + 1:02d}_{mesh_name}",
            )
            detail_count += 1
            interior_count += 1

        detail_count += _spawn_civic_interior_fitout(
            actor_subsystem,
            site,
            bounds_origin,
            ground_z,
            cube,
            materials,
            detail_meshes,
        )

        # An asphalt arrival court and marked public parking connect each site
        # back to its local road without paving across the complete civic block.
        apron_x, apron_y = poi_x, poi_y - 23.0
        apron_position = _world_position(apron_x, apron_y, anchor, core, 4.0)
        apron = _spawn_box(
            actor_subsystem,
            cube,
            asphalt,
            apron_position,
            (2_800.0, 1_050.0, 18.0),
            f"CivicV1_{site['interior']}_arrival_apron",
        )
        _tag(apron, site["poi_id"] + "_arrival")
        detail_count += 1
        for stripe_index, stripe_x in enumerate((-10.0, -6.0, -2.0, 2.0, 6.0, 10.0)):
            offset_x, offset_y = _local_offset(stripe_x, 23.0, site["front_yaw"])
            stripe_z = height_at_world_cm(
                core,
                anchor[0] + (poi_x * 100.0 + offset_x * 100.0),
                anchor[1] + (poi_y * 100.0 + offset_y * 100.0),
            ) + 14.0
            stripe = _spawn_box(
                actor_subsystem,
                cube,
                materials["marking"],
                unreal.Vector(anchor[0] + poi_x * 100.0 + offset_x * 100.0, anchor[1] + poi_y * 100.0 + offset_y * 100.0, stripe_z),
                (15.0, 460.0, 2.0),
                f"CivicV1_{site['interior']}_parking_line_{stripe_index + 1}",
                yaw=site["front_yaw"],
            )
            _tag(stripe, site["poi_id"] + "_parking")
            detail_count += 1

        # Return the true footprint and mesh-component count for the review report.
        building_components = building.get_components_by_class(unreal.StaticMeshComponent)
        building_results.append(
            {
                "poi_id": site["poi_id"],
                "asset": site["blueprint"],
                "actor": building.get_path_name(),
                "world_location_cm": [location.x, location.y, location.z],
                "bounds_extent_cm": [bounds_extent.x, bounds_extent.y, bounds_extent.z],
                "static_mesh_component_count": len(building_components),
                "walkable_floor_added": True,
                "door_mesh_collision_disabled": True,
                "interior_furnishing_count": len(INTERIOR_PROPS[site["interior"]]),
            }
        )

    return building_results, detail_count


def _add_civic_garden_shrubs(
    world: unreal.World,
    actor_subsystem: unreal.EditorActorSubsystem,
    core: object,
    anchor: tuple[float, float, float],
) -> dict[str, int]:
    rng = random.Random(842_017_024)
    groups: dict[int, list[unreal.Transform]] = defaultdict(list)
    for site_index, site in enumerate(CIVIC_SITES):
        poi_x, poi_y = site["local_xy_m"]
        for plant_index in range(10):
            side = -1.0 if plant_index < 5 else 1.0
            along = (plant_index % 5) * 2.4 - 4.8
            local_x = side * 15.5
            # Keep the planting beds at the south-facing public entrance.
            local_y = along + 18.0
            xoff, yoff = _local_offset(local_x, local_y, site["front_yaw"])
            x_cm, y_cm = anchor[0] + poi_x * 100.0 + xoff * 100.0, anchor[1] + poi_y * 100.0 + yoff * 100.0
            mesh_index = rng.choice((2, 3, 4))
            z_cm = height_at_world_cm(core, x_cm, y_cm)
            transform = unreal.Transform()
            transform.translation = unreal.Vector(x_cm, y_cm, z_cm)
            rotation = unreal.Rotator()
            rotation.yaw = rng.uniform(0.0, 360.0)
            transform.rotation = rotation.quaternion()
            scale = rng.uniform(0.95, 1.2)
            transform.scale3d = unreal.Vector(scale, scale, scale)
            groups[mesh_index].append(transform)

    result: dict[str, int] = {}
    for mesh_index, transforms in sorted(groups.items()):
        path = f"/Game/Foliage_Vol01/Meshs/SM_Bush_Flower{mesh_index + 1}"
        mesh = _load_asset(path, "civic garden shrub")
        name = f"CountyCivicShrub_{mesh_index + 1:02d}"
        _spawn_hism_clusters(actor_subsystem, mesh, transforms, name, 9_000, 16_000)
        result[name] = len(transforms)
    return result


def _add_civic_garden_trees(
    actor_subsystem: unreal.EditorActorSubsystem,
    core: object,
    anchor: tuple[float, float, float],
) -> dict[str, int]:
    """Plant restrained ornamental tree rows around the four public approaches."""
    groups: dict[int, list[tuple[unreal.Transform, float]]] = defaultdict(list)
    for site_index, site in enumerate(CIVIC_SITES):
        poi_x, poi_y = site["local_xy_m"]
        yaw = float(site["front_yaw"])
        offsets = (
            (-20.0, 24.0), (-22.0, 32.0), (-24.0, 40.0), (-18.0, 47.0),
            (20.0, 24.0), (22.0, 32.0), (24.0, 40.0), (18.0, 47.0),
        )
        for plant_index, (local_x, local_y) in enumerate(offsets):
            xoff, yoff = _local_offset(local_x, local_y, yaw)
            x_cm = anchor[0] + poi_x * 100.0 + xoff * 100.0
            y_cm = anchor[1] + poi_y * 100.0 + yoff * 100.0
            mesh_index = (site_index * 3 + plant_index) % 10
            z_cm = height_at_world_cm(core, x_cm, y_cm)
            transform = unreal.Transform()
            transform.translation = unreal.Vector(x_cm, y_cm, z_cm)
            tree_yaw = (site_index * 47 + plant_index * 29) % 360
            scale = 0.62 + (plant_index % 3) * 0.06
            transform.scale3d = unreal.Vector(scale, scale, scale)
            groups[mesh_index].append((transform, tree_yaw))

    result: dict[str, int] = {}
    for mesh_index, placements in sorted(groups.items()):
        mesh = _county_tree_mesh(mesh_index)
        name = f"CountyCivicTree_{mesh_index + 1:02d}"
        transforms = []
        for transform, tree_yaw in placements:
            _tree_transform(mesh, transform, tree_yaw)
            transforms.append(transform)
        _spawn_hism_clusters(
            actor_subsystem,
            mesh,
            transforms,
            name,
            0,
            42_000,
            _county_tree_material(mesh_index),
        )
        result[name] = len(transforms)
    return result


def _dress_intro_intersections(
    actor_subsystem: unreal.EditorActorSubsystem,
    core: object,
    cube: unreal.StaticMesh,
    materials: dict[str, unreal.MaterialInterface],
) -> int:
    """Place signal heads and wayfinding along the live intro's legacy roads."""
    count = 0
    for name, x, y, yaw, destination in (
        ("enterprise", -9100.0, 10050.0, 180.0, "ENTERPRISE BLVD"),
        ("midtown", -10900.0, 14900.0, -90.0, "NORTH MIDTOWN"),
        ("civic", -21100.0, 900.0, 0.0, "TOWN HALL / CIVIC PLAZA"),
    ):
        ground = height_at_world_cm(core, x, y)
        label = f"CivicV1_intro_{name}"
        _spawn_box(actor_subsystem, cube, materials["dark_metal"], unreal.Vector(x, y, ground + 235.0),
                   (15.0, 15.0, 470.0), f"{label}_pole")
        _spawn_box(actor_subsystem, cube, materials["dark_metal"], unreal.Vector(x, y, ground + 450.0),
                   (28.0, 40.0, 102.0), f"{label}_signal_head", yaw)
        face_x = x + 16.0 * math.cos(math.radians(yaw))
        face_y = y + 16.0 * math.sin(math.radians(yaw))
        for lens, height in (("stop_red", 478.0), ("road_yellow", 450.0), ("signal_green", 422.0)):
            _spawn_box(actor_subsystem, cube, materials[lens], unreal.Vector(face_x, face_y, ground + height),
                       (4.0, 24.0, 22.0), f"{label}_{lens}", yaw)
        _spawn_box(actor_subsystem, cube, materials["forest"], unreal.Vector(x, y, ground + 315.0),
                   (16.0, 360.0, 55.0), f"{label}_sign_board", yaw)
        _spawn_text_sign(actor_subsystem, destination, unreal.Vector(face_x, face_y, ground + 315.0),
                         yaw - 90.0, f"{label}_wayfinding", world_size=29.0)
        count += 7
    return count


def _dress_roads(
    actor_subsystem: unreal.EditorActorSubsystem,
    layout: dict[str, object],
    core: object,
    anchor: tuple[float, float, float],
    cube: unreal.StaticMesh,
    materials: dict[str, unreal.MaterialInterface],
) -> tuple[int, int]:
    count = 0
    yellow_markings: list[unreal.Transform] = []
    white_markings: list[unreal.Transform] = []
    for road in layout["road_graph"]["segments"]:
        road_id = road["road_id"]
        if road_id not in {
            "road.arterial.campus_downtown",
            "road.arterial.downtown_commercial",
            "road.collector.north",
            "road.collector.northeast_civic",
            "road.connector.commercial_civic",
            "road.civic.southwest",
            "road.civic.southeast",
            "road.civic.cross_street",
            "road.civic.northwest",
            "road.civic.northeast",
        }:
            continue
        road_width = 14.0 if road["class"] == "major_arterial" else 10.0
        points = road["points_local_m"]
        for segment_index, (point_a, point_b) in enumerate(zip(points, points[1:])):
            ax, ay = anchor[0] + point_a[0] * 100.0, anchor[1] + point_a[1] * 100.0
            bx, by = anchor[0] + point_b[0] * 100.0, anchor[1] + point_b[1] * 100.0
            dx, dy = bx - ax, by - ay
            length = math.hypot(dx, dy)
            if length < 100.0:
                continue
            yaw = math.degrees(math.atan2(dy, dx))
            za = height_at_world_cm(core, ax, ay)
            zb = height_at_world_cm(core, bx, by)
            pitch = math.degrees(math.atan2(zb - za, length))
            nx, ny = -dy / length, dx / length
            midpoint_x, midpoint_y = (ax + bx) / 2.0, (ay + by) / 2.0
            z = height_at_world_cm(core, midpoint_x, midpoint_y) + 10.0
            for side in (-1.0, 1.0):
                offset = (road_width * 0.5 + 2.0) * 100.0 * side
                sidewalk = _spawn_box(
                    actor_subsystem,
                    cube,
                    materials["sidewalk"],
                    unreal.Vector(midpoint_x + nx * offset, midpoint_y + ny * offset, z),
                    (length, 220.0, 16.0),
                    f"CivicV1_sidewalk_{road_id.replace('.', '_')}_{segment_index}_{int(side)}",
                    yaw=yaw,
                    pitch=pitch,
                )
                _tag(sidewalk, "downtown_sidewalk")
                count += 1

            # Durable, collision-free paint gives the public roads a readable
            # lane layout. Double yellow centerlines are dashed through the
            # civic district; continuous white edge lines stay inside the curb.
            road_extent = road_width * 50.0
            for side in (-1.0, 1.0):
                edge_distance = max(road_extent - 45.0, 0.0)
                line_transform = unreal.Transform()
                line_transform.translation = unreal.Vector(
                    midpoint_x + nx * edge_distance * side,
                    midpoint_y + ny * edge_distance * side,
                    z - 6.0,
                )
                line_rotation = unreal.Rotator()
                line_rotation.yaw = yaw
                line_rotation.pitch = pitch
                line_transform.rotation = line_rotation.quaternion()
                line_transform.scale3d = unreal.Vector(length / 100.0, 0.12, 0.025)
                white_markings.append(line_transform)

            dash_length_cm = 420.0
            dash_spacing_cm = 900.0
            travelled_cm = 0.0
            while travelled_cm < length:
                current_dash = min(dash_length_cm, length - travelled_cm)
                centre_distance = travelled_cm + current_dash * 0.5
                centre_x = ax + dx * (centre_distance / length)
                centre_y = ay + dy * (centre_distance / length)
                centre_z = height_at_world_cm(core, centre_x, centre_y) + 4.0
                for side in (-1.0, 1.0):
                    transform = unreal.Transform()
                    transform.translation = unreal.Vector(
                        centre_x + nx * side * 10.0,
                        centre_y + ny * side * 10.0,
                        centre_z,
                    )
                    line_rotation = unreal.Rotator()
                    line_rotation.yaw = yaw
                    line_rotation.pitch = pitch
                    transform.rotation = line_rotation.quaternion()
                    transform.scale3d = unreal.Vector(current_dash / 100.0, 0.14, 0.02)
                    yellow_markings.append(transform)
                travelled_cm += dash_spacing_cm

    # Marked crossings tie the older Main Street node to the civic frontage.
    for crossing_id, local_x, local_y in (("downtown", 0.0, 520.0), ("civic", 2200.0, 1550.0)):
        crossing_x = anchor[0] + local_x * 100.0
        crossing_y = anchor[1] + local_y * 100.0
        z = height_at_world_cm(core, crossing_x, crossing_y) + 14.0
        for index in range(9):
            stripe = _spawn_box(
                actor_subsystem,
                cube,
                materials["marking"],
                unreal.Vector(crossing_x - 650.0 + index * 160.0, crossing_y, z),
                (90.0, 620.0, 2.0),
                f"CivicV1_{crossing_id}_crosswalk_{index + 1:02d}",
            )
            _tag(stripe, f"{crossing_id}_crosswalk")
            count += 1

    marking_mesh = cube
    if yellow_markings:
        _spawn_hism_clusters(
            actor_subsystem,
            marking_mesh,
            yellow_markings,
            "CountyRoadMarkings_DoubleYellow",
            0,
            0,
            materials["road_yellow"],
        )
    if white_markings:
        _spawn_hism_clusters(
            actor_subsystem,
            marking_mesh,
            white_markings,
            "CountyRoadMarkings_EdgeWhite",
            0,
            0,
            materials["marking"],
        )
    return count, len(yellow_markings) + len(white_markings)


def main() -> None:
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None or EXPECTED_LEVEL not in world.get_path_name():
        raise RuntimeError(f"Open {EXPECTED_LEVEL} before adding county civic sites")
    if not LAYOUT_PATH.is_file() or not CORE_HEIGHTMAP_PATH.is_file():
        raise RuntimeError("County layout or source heightmap is missing")

    layout = json.loads(LAYOUT_PATH.read_text(encoding="utf-8"))
    origin = layout["coordinate_frame"]["unreal_world_origin_cm"]
    anchor = (float(origin["x"]), float(origin["y"]), float(origin["z"]))
    core = read_core_heightmap(CORE_HEIGHTMAP_PATH)
    global _ANCHOR, _CORE
    _ANCHOR, _CORE = anchor, core

    detail_meshes = import_detail_meshes(PROJECT_ROOT, layout)
    water_material = make_water_material()
    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    _clean_generated_actors(actor_subsystem)

    directional_lights = [
        actor
        for actor in actor_subsystem.get_all_level_actors()
        if actor.get_class().get_name() == "DirectionalLight"
    ]
    if len(directional_lights) != 1:
        raise RuntimeError(
            f"Expected the existing county DirectionalLight, found {len(directional_lights)}"
        )
    # Keep the preserved lighting rig, but turn its sun toward the civic street
    # so the public entrances are lit and the plaza is not buried in shadow.
    # Assign named Rotator fields. The Python constructor's positional order is
    # roll, pitch, yaw, which previously aimed the sun upward with a large roll.
    sun_rotation = unreal.Rotator()
    directional_light = directional_lights[0]
    sun_rotation.pitch = -24.0
    sun_rotation.yaw = 67.0
    sun_rotation.roll = 0.0
    directional_light.set_actor_rotation(sun_rotation, False)
    directional_component = directional_light.get_component_by_class(unreal.DirectionalLightComponent)
    if directional_component is None:
        raise RuntimeError("The county DirectionalLight has no light component")
    directional_component.set_editor_property("intensity", 18_000.0)
    directional_component.set_editor_property("use_temperature", True)
    directional_component.set_editor_property("temperature", 5_200.0)

    # A sky atmosphere gives the preserved sandbox and outer terrain a readable
    # horizon. The existing movable directional and skylight remain the lighting
    # owners; no new rendering dependency is introduced.
    atmosphere_actors = [
        actor
        for actor in actor_subsystem.get_all_level_actors()
        if actor.get_class().get_name() == "SkyAtmosphere"
    ]
    if len(atmosphere_actors) > 1:
        raise RuntimeError(f"Expected at most one SkyAtmosphere, found {len(atmosphere_actors)}")
    if not atmosphere_actors:
        atmosphere = actor_subsystem.spawn_actor_from_class(
            unreal.SkyAtmosphere,
            unreal.Vector(0.0, 0.0, 0.0),
            unreal.Rotator(),
        )
        if atmosphere is None:
            raise RuntimeError("Could not create the county SkyAtmosphere")
        atmosphere.set_actor_label("CountyWorldSkyAtmosphereV1")
        _tag(atmosphere, "CountyWorldSkyAtmosphereV1")

    if not any(actor.get_class().get_name() == "ExponentialHeightFog"
               for actor in actor_subsystem.get_all_level_actors()):
        haze = actor_subsystem.spawn_actor_from_class(
            unreal.ExponentialHeightFog, unreal.Vector(0.0, 0.0, 900.0), unreal.Rotator(),
        )
        if haze is None:
            raise RuntimeError("Could not place county distance haze")
        haze.set_actor_label("CivicV1_CountyDistanceHaze")
        fog = haze.get_component_by_class(unreal.ExponentialHeightFogComponent)
        fog.set_editor_property("fog_density", 0.012)
        fog.set_editor_property("fog_height_falloff", 0.22)
        fog.set_editor_property("start_distance", 1_200.0)
        fog.set_editor_property("fog_max_opacity", 0.52)
        _tag(haze, "CivicV1_CountyDistanceHaze")

    sky_lights = [
        actor
        for actor in actor_subsystem.get_all_level_actors()
        if actor.get_class().get_name() == "SkyLight"
    ]
    if len(sky_lights) != 1:
        raise RuntimeError(f"Expected the existing county SkyLight, found {len(sky_lights)}")
    sky_component = sky_lights[0].get_component_by_class(unreal.SkyLightComponent)
    if sky_component is None:
        raise RuntimeError("The county SkyLight has no light component")
    # A fixed authored sky capture works with Lumen's real-time GI and avoids
    # the clipping warning emitted by real-time skylight capture in PIE.
    sky_component.set_editor_property("real_time_capture", False)
    sky_component.set_editor_property("lower_hemisphere_is_black", False)
    sky_component.set_editor_property(
        "lower_hemisphere_color", unreal.LinearColor(0.12, 0.14, 0.12, 1.0)
    )
    sky_component.set_editor_property("intensity", 0.8)
    sky_component.recapture_sky()

    _ensure_content_directory("/Game/County/Environment")
    _ensure_content_directory("/Game/County/Environment/Meshes")

    cube = _load_asset("/Engine/BasicShapes/Cube", "basic cube mesh")
    materials = {
        "asphalt": _load_asset(
            "/Game/SM_Roads_05/Materials/Roads_05/MT00036-Asphalt/MI_MT00036_Asphalt.MI_MT00036_Asphalt",
            "asphalt material",
        ),
        "floor": _load_asset("/Game/Buildings04/Mats/MI_PlasterTiled", "interior floor material"),
        "partition": _load_asset("/Game/Buildings04/Mats/MI_Plaster", "interior partition material"),
        "sidewalk": _load_asset("/Game/Buildings04/Mats/MI_PlasterWHite", "sidewalk material"),
        "marking": _load_asset("/Game/Buildings04/Mats/MI_PlasterWHite", "marking material"),
        "stone": _load_asset("/Game/Buildings04/Mats/MI_Wall03", "gray civic masonry material"),
        "wood": _load_asset("/Game/Buildings04/Mats/MI_Wood01", "civic wood finish"),
        "metal": _load_asset("/Game/Buildings04/Mats/MI_DirtyMetal", "civic metal material"),
        "glazing": _load_asset("/Game/Buildings04/Mats/MI_Glass", "civic glazing material"),
    }
    assets = unreal.AssetToolsHelpers.get_asset_tools()
    materials["dark_metal"] = _create_solid_material(
        assets, "M_CountyCivicCharcoal", unreal.LinearColor(0.025, 0.035, 0.05, 1.0)
    )
    materials["roof"] = _create_solid_material(
        assets, "M_CountyCivicRoofMetal", unreal.LinearColor(0.12, 0.14, 0.16, 1.0)
    )
    materials["forest"] = _create_solid_material(
        assets, "M_CountyCivicForest", unreal.LinearColor(0.025, 0.105, 0.075, 1.0)
    )
    materials["gold"] = _create_solid_material(
        assets, "M_CountyCivicGold", unreal.LinearColor(0.65, 0.40, 0.095, 1.0)
    )
    materials["flag_red"] = _create_solid_material(
        assets, "M_CountyFlagRed", unreal.LinearColor(0.60, 0.025, 0.04, 1.0)
    )
    materials["flag_blue"] = _create_solid_material(
        assets, "M_CountyFlagBlue", unreal.LinearColor(0.015, 0.04, 0.18, 1.0)
    )
    materials["flag_white"] = _create_solid_material(
        assets, "M_CountyFlagWhite", unreal.LinearColor(0.82, 0.82, 0.76, 1.0)
    )
    materials["road_yellow"] = _create_solid_material(
        assets, "M_CountyRoadCenterlineYellow", unreal.LinearColor(0.92, 0.63, 0.12, 1.0)
    )
    materials["stop_red"] = _create_solid_material(
        assets, "M_CountyStopSignRed", unreal.LinearColor(0.68, 0.035, 0.025, 1.0)
    )

    materials["signal_green"] = _create_solid_material(
        assets, "M_CountySignalGreen", unreal.LinearColor(0.04, 0.58, 0.18, 1.0)
    )

    civic_positions = {
        poi["poi_id"]: tuple(float(value) for value in poi["local_position_m"])
        for poi in layout["points_of_interest"]
        if poi["category"] == "civic"
    }
    for site in CIVIC_SITES:
        if site["poi_id"] not in civic_positions:
            raise RuntimeError(f"Civic site {site['poi_id']} has no layout POI")
        site["local_xy_m"] = civic_positions[site["poi_id"]]

    street_prop_meshes, street_prop_dependencies = _prepare_street_prop_meshes(materials)
    prefab_meshes = _prepare_fab_prefab_meshes(materials)

    foliage_plan = generate_foliage_plan(layout)
    foliage_counts = _create_foliage(world, assets, actor_subsystem, foliage_plan)
    steps_mesh = _load_asset("/Game/Buildings04/Meshes/Sm_Steps01", "masonry civic stair")
    site_results, civic_detail_count = _place_civic_sites(
        actor_subsystem,
        core,
        anchor,
        {"cube": cube, "steps": steps_mesh},
        materials,
        detail_meshes,
    )
    prefab_results = _place_fab_prefabs(
        actor_subsystem, layout, core, anchor, prefab_meshes, detail_meshes
    )
    water_results = place_water(actor_subsystem, detail_meshes, water_material, layout, core, anchor, _spawn_mesh, _tag)
    civic_garden_counts = _add_civic_garden_shrubs(world, actor_subsystem, core, anchor)
    civic_tree_counts = _add_civic_garden_trees(actor_subsystem, core, anchor)
    approach_connections = _add_civic_approach_connections(
        actor_subsystem, layout, core, anchor, cube, materials
    )
    street_prop_counts = _add_civic_street_props(
        actor_subsystem, core, anchor, street_prop_meshes
    )
    road_detail_count, road_marking_instance_count = _dress_roads(
        actor_subsystem, layout, core, anchor, cube, materials
    )

    intro_route_detail_count = _dress_intro_intersections(actor_subsystem, core, cube, materials)

    result = {
        "map": EXPECTED_LEVEL,
        "layout_id": layout["layout_id"],
        "level_saved": False,
        "foliage_method": "project-owned HISM components, grouped into 500 m World Partition cells",
        "foliage_instance_count": (
            len(foliage_plan) + sum(civic_garden_counts.values()) + sum(civic_tree_counts.values())
        ),
        "foliage_type_counts": foliage_counts,
        "civic_garden_type_counts": civic_garden_counts,
        "civic_tree_type_counts": civic_tree_counts,
        "foliage_collision": "disabled on decorative instances; no road/right-of-way instances",
        "optimized_tree_meshes": [
            f"{OPTIMIZED_FOLIAGE_FOLDER}/SM_CountyTree_{index:02d}"
            for index in range(1, 11)
        ],
        "tree_lods": "project-owned copies created; UE static-mesh LOD pass pending",
        "civic_sites": site_results,
        "legacy_buildings": dress_legacy_buildings(actor_subsystem, detail_meshes, _load_asset),
        "water_bodies": water_results,
        "fab_prefab_sites": prefab_results,
        "civic_detail_actor_count": civic_detail_count + road_detail_count + approach_connections["detail_actor_count"],
        "road_detail_actor_count": road_detail_count,
        "intro_route_detail_actor_count": intro_route_detail_count,
        "road_marking_instance_count": road_marking_instance_count,
        "civic_approach_connections": approach_connections,
        "street_prop_instance_counts": street_prop_counts,
        "street_prop_mesh_dependencies": street_prop_dependencies,
        "grass_pack": {
            "asset": "/Game/Fab/Game_ready_grass/game_ready_grass/StaticMeshes/game_ready_grass",
            "listing": "https://www.fab.com/listings/ce4a3934-00e7-4343-8553-8667d4c4bd1c",
            "format": "single GLB",
            "license": "CC-BY",
        },
        "visual_walkthrough_required": True,
    }
    RESULT_PATH.parent.mkdir(parents=True, exist_ok=True)
    RESULT_PATH.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    unreal.log(
        "County civic pass created: "
        f"sites={len(site_results)}, foliage={result['foliage_instance_count']}, "
        f"detail actors={result['civic_detail_actor_count']}. Level remains unsaved for review."
    )


main()
