"""Author the playable Town Hall in the County Driving Sandbox with Windows Editor Python.

Use COUNTY_VERIFY_TOWN_HALL=1 with -ExecutePythonScript to check a saved map
after the Windows viewport and World Partition have ticked. If a commandlet
leaves deleted World Partition packages behind, the superseded-package report
identifies the external actor files to retire after the Editor closes.
"""

from __future__ import annotations

import json
import math
import os
import time
from pathlib import Path

import unreal

MAP = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
CONTENT = "/Game/County/Environment/TownHall"
ROOT = Path(__file__).resolve().parents[2]
PREFIX = "TownHall_"
ROTATED = "CountyTownHallRotated"
PIVOT_X, PIVOT_Y = -25675.0, -393.25
FLOOR = 704.0
SHELLS = ("GenBldg_TownHall_Center", "GenBldg_TownHall_WingN", "GenBldg_TownHall_WingS")
OLD_FLOORS = ("GenInt_Floor_16", "GenInt_Floor_47", "GenInt_Floor_62")
OLD_LIGHTS = ("GenInt_Light_16", "GenInt_Light_47", "GenInt_Light_62")
ACTORS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
LEVELS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


def point(x, y, z):
    return unreal.Vector(PIVOT_X + x, PIVOT_Y + y, z)


def require(value, message):
    if value is None or value is False:
        raise RuntimeError(message)
    return value


def asset(path):
    return require(unreal.load_asset(path), f"Missing Town Hall asset {path}")


def rotation(yaw=0, pitch=0):
    result = unreal.Rotator()
    result.yaw = yaw
    result.pitch = pitch
    return result


def load_actors():
    def relevant(label):
        return label in (*SHELLS, *OLD_FLOORS, *OLD_LIGHTS, "GenSign_TownHall") or label.startswith(
            (PREFIX, "GenInt_TownHallStep_", "CountyCitizen_TownHall_")
        )

    partition = unreal.WorldPartitionBlueprintLibrary
    descriptors = (partition.get_actor_descs() or [])
    guids = [desc.guid for desc in descriptors if relevant(str(desc.label))
             and str(desc.actor_package).startswith("/Game/__ExternalActors__/County/Maps/Lvl_CountyDrivingSandbox/")]
    partition.pin_actors(guids)
    return [actor for actor in ACTORS.get_all_level_actors() if relevant(actor.get_actor_label())]


def material(name, rgb):
    name = "MI_TownHall_" + name
    path = f"{CONTENT}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return asset(path)
    result = require(unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, CONTENT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()
    ), f"Could not create {name}")
    result.set_editor_property("parent", asset("/Engine/BasicShapes/BasicShapeMaterial"))
    unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(
        result, "Color", unreal.LinearColor(*rgb, 1.0)
    )
    return result


def fixture_mesh(name):
    path = f"{CONTENT}/Fixtures/{name}/StaticMeshes/{name}"
    if not unreal.EditorAssetLibrary.does_asset_exist(path):
        task = unreal.AssetImportTask()
        task.filename = str(ROOT / "Assets" / "Source" / "TownHall" / f"{name}.glb")
        task.destination_path = f"{CONTENT}/Fixtures"
        task.automated = True
        task.save = False
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        meshes = [obj for obj in task.get_objects() if isinstance(obj, unreal.StaticMesh)]
        if len(meshes) != 1:
            raise RuntimeError(f"Expected one static mesh for {name}, found {len(meshes)}")
        return meshes[0]
    return asset(path)


class Fitout:
    def __init__(self):
        self.cube = asset(f"{CONTENT}/SM_TownHallStructure")
        self.materials = {
            "stone": material("Limestone", (0.53, 0.46, 0.36)),
            "plaster": material("Plaster", (0.72, 0.68, 0.59)),
            "white": material("Porcelain", (0.80, 0.84, 0.86)),
            "wood": material("Walnut", (0.22, 0.105, 0.052)),
            "trim": material("DarkBronze", (0.075, 0.052, 0.031)),
            "green": material("CivicGreen", (0.037, 0.115, 0.081)),
            "gold": material("Brass", (0.60, 0.36, 0.09)),
            "tile": asset("/Game/County/Materials/MI_CountyInteriorFloor"),
        }
        self.furniture = {name: asset(f"/Game/OldFurniturePack_01/Meshes/SM_{name}") for name in (
            "Chair_01", "Chair_02", "Couch", "Table_01", "Table_02", "WoodenShelf_01",
            "WoodenShelf_02", "Carpet_01", "Carpet_02",
        )}

    def spawn(self, actor_class, label, x, y, z, yaw=0):
        actor = require(ACTORS.spawn_actor_from_class(actor_class, point(x, y, z), rotation(yaw)), label)
        actor.set_actor_label(PREFIX + label)
        return actor

    def mesh(self, label, mesh, x, y, z, yaw=0, scale=(1, 1, 1), finish=None,
             collision=True, pitch=0):
        actor = require(ACTORS.spawn_actor_from_class(unreal.StaticMeshActor, point(x, y, z), rotation(yaw, pitch)), label)
        actor.set_actor_label(PREFIX + label)
        actor.set_actor_scale3d(unreal.Vector(*scale))
        component = actor.static_mesh_component
        component.set_static_mesh(mesh)
        if finish:
            for slot in range(component.get_num_materials()):
                component.set_material(slot, self.materials[finish])
        if not collision:
            component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        return actor

    def box(self, label, x, y, z, size, finish, yaw=0, collision=True, pitch=0):
        return self.mesh(label, self.cube, x, y, z, yaw, tuple(d / 100 for d in size),
                         finish, collision, pitch)

    def furniture_at(self, label, name, x, y, floor=FLOOR, yaw=0):
        mesh = self.furniture[name]
        bounds = mesh.get_bounding_box()
        # Align imported mesh bounds to the floor even when its authored pivot is centered.
        return self.mesh(label, mesh, x, y, floor - bounds.min.z + 0.5, yaw,
                         collision=not name.startswith("Carpet"))

    def sign(self, label, message, x, y, z, yaw, size=24, width=230):
        self.box(label + "_Backplate", x, y, z, (4, width, size*2.3), "green", yaw, False)
        angle = math.radians(yaw)
        actor = self.spawn(unreal.TextRenderActor, label, x+3.5*math.cos(angle),
                           y+3.5*math.sin(angle), z, yaw)
        component = actor.get_component_by_class(unreal.TextRenderComponent)
        component.set_text(unreal.Text(message))
        component.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
        component.set_vertical_alignment(unreal.VerticalTextAligment.EVRTA_TEXT_CENTER)
        component.set_editor_property("world_size", size)
        component.set_editor_property("text_render_color", unreal.Color(245, 233, 202, 255))

    def wall(self, label, x, y, length, yaw=0, finish="plaster"):
        self.box(label, x, y, FLOOR + 165, (length, 14, 330), finish, yaw)
        # Each face gets skirting, clear of doorways and floor collision.
        for side in (-1, 1):
            a = math.radians(yaw)
            self.box(f"{label}_Skirting_{side}", x-9*side*math.sin(a), y+9*side*math.cos(a),
                     FLOOR+6, (length, 5, 12), "wood", yaw, False)

    def partition(self, label, center, start, end, opening, along_y=False, width=175):
        left, right = opening-width/2, opening+width/2
        def xy(longitudinal):
            return (center, longitudinal) if along_y else (longitudinal, center)

        yaw = 90 if along_y else 0
        for suffix, lo, hi in (("A", start, left), ("B", right, end)):
            if hi > lo:
                self.wall(label+"_"+suffix, *xy((lo+hi)/2), hi-lo, yaw)
        for i, edge in enumerate((left, right)):
            self.box(f"{label}_Jamb_{i}", *xy(edge), FLOOR+113, (9, 20, 226), "wood", yaw)
        self.box(label+"_Lintel", *xy(opening), FLOOR+278, (width, 14, 104), "plaster", yaw)
        self.box(label+"_HeaderTrim", *xy(opening), FLOOR+229, (width+8, 22, 9), "wood", yaw)

    def light(self, label, x, y, ceiling, intensity, existing=None, radius=510):
        self.box(label+"_Housing", x, y, ceiling-6, (74, 40, 12), "trim", collision=False)
        self.box(label+"_Diffuser", x, y, ceiling-13, (65, 32, 6), "white", collision=False)
        actor = existing or self.spawn(unreal.PointLight, label, x, y, ceiling-65)
        if existing:
            actor.modify()
            actor.root_component.set_editor_property("relative_location", point(x, y, ceiling-38))
        component = actor.get_component_by_class(unreal.PointLightComponent)
        component.set_editor_property("intensity_units", unreal.LightUnits.LUMENS)
        component.set_editor_property("intensity", intensity if existing else intensity*0.42)
        component.set_editor_property("attenuation_radius", radius)
        component.set_editor_property("light_color", unreal.Color(255, 235, 208, 255))
        component.set_editor_property("source_radius", 22.0)
        component.set_editor_property("volumetric_scattering_intensity", 0.0)
        component.set_editor_property("cast_shadows", True)


def update_shell(actor, offset_y):
    if not actor.actor_has_tag(ROTATED):
        actor.modify()
        p = actor.get_actor_location()
        actor.set_actor_location(unreal.Vector(2*PIVOT_X-p.x, 2*PIVOT_Y-p.y+offset_y, p.z), False, False)
        actor.set_actor_rotation(rotation(actor.get_actor_rotation().yaw+180), False)
        actor.set_editor_property("tags", [*actor.tags, unreal.Name(ROTATED)])

    center = actor.get_actor_label() == SHELLS[0]
    for component in actor.get_components_by_class(unreal.StaticMeshComponent):
        mesh = component.static_mesh
        if not mesh:
            continue
        name = mesh.get_name().lower()
        p = component.get_world_location()
        # The old exterior steps overlap the new landings. The fitted entrance
        # keeps open passage through the ground-floor door bays.
        if name.startswith("sm_steps") or (
            name in {"sm_door01", "sm_door03", "sm_doorbase02"} and p.z < 900
        ) or (center and "balcony" in name and p.x > PIVOT_X):
            component.modify()
            component.set_visibility(False, False)
            component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        # Fill the old low sill with the interior floor. Remove the piece only
        # at the three entrance bays, leaving the surrounding masonry intact.
        box_center, extent, _ = unreal.SystemLibrary.get_component_bounds(component)
        if center and name == "sm_wall01c02" and p.x > PIVOT_X+600 and box_center.z < 700:
            if min(abs(box_center.y-PIVOT_Y-y) for y in (-675, 0, 675)) < 30:
                component.modify()
                component.set_visibility(False, False)
                component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)


def build_main_hall(f, relocated_light):
    f.box("Hall_Floor", 0, 0, FLOOR-9, (1458, 3035, 18), "tile")
    f.box("Hall_Ceiling", 0, 0, FLOOR+338, (1450, 3035, 16), "plaster")

    # A central aisle connects east doors to the council chamber, public
    # records, the mayor's office, and the restroom. West rooms have 1.75 m portals.
    f.partition("Council_Wall", -530, -720, 720, -80, width=205)
    f.partition("Records_Wall", -230, -520, 215, -115, along_y=True)
    f.partition("Mayor_Wall", -230, 215, 885, 505, along_y=True)
    f.partition("Restroom_Wall", -230, 885, 1510, 1145, along_y=True)
    for y, label in ((215, "Records_Mayor"), (885, "Mayor_Restroom")):
        f.wall(label, -475, y, 480)
    f.wall("Restroom_Privacy_Screen", -418, 1280, 160, 90, "green")
    f.sign("Council_Sign", "COUNCIL CHAMBER", -80, -519, FLOOR+270, 90, 25, 285)
    f.sign("Records_Sign", "RECORDS & PERMITS", -219, -115, FLOOR+267, 0, 23, 286)
    f.sign("Mayor_Sign", "MAYOR'S OFFICE", -219, 505, FLOOR+267, 0, 23, 250)
    f.sign("Restroom_Sign", "PUBLIC RESTROOM", -219, 1145, FLOOR+267, 0, 23, 255)
    f.sign("Directory", "COUNTY SERVICES", 475, 1435, FLOOR+203, -90, 25, 265)

    desk_class = require(unreal.load_class(None, "/Script/TP_ThirdPerson.CountyTownHall"),
                         "Could not load the resident registration actor")
    desk = f.spawn(desk_class, "Resident_Registration", 450, 1000, FLOOR, -90)
    desk.set_editor_property("is_spatially_loaded", False)
    # A placed copy requires saved materials rather than the actor constructor's
    # transient defaults, which are designed for the runtime fallback desk.
    finishes = {"ReceptionDeskMesh": "wood", "PlaqueMesh": "green"}
    for component in desk.get_components_by_class(unreal.StaticMeshComponent):
        component.set_material(0, f.materials[finishes[component.get_name()]])
    f.furniture_at("Lobby_Sofa", "Couch", 590, -340, yaw=180)
    f.furniture_at("Lobby_Waiting_Chair", "Chair_02", 582, 260, yaw=180)
    f.furniture_at("Lobby_Runner", "Carpet_02", 370, -16, yaw=90)
    f.furniture_at("Lobby_Console", "Table_02", 585, 445, yaw=90)
    f.box("Lobby_Noticeboard", 682, 390, FLOOR+183, (7, 185, 88), "wood", collision=False)
    f.sign("Lobby_Posting", "PUBLIC MEETINGS\nREGISTRATION AT RECEPTION", 677, 390,
           FLOOR+184, 180, 12, 178)

    for room, y in (("Records", -188), ("Mayor", 660)):
        f.furniture_at(room+"_Desk", "Table_01", -487, y, yaw=90)
        guest_y = y-126 if room == "Records" else y+126
        f.furniture_at(room+"_Guest_Chair", "Chair_01", -355, guest_y, yaw=180)
        f.furniture_at(room+"_Clerk_Chair", "Chair_02", -637, y, yaw=0)
    f.furniture_at("Records_Files_A", "WoodenShelf_01", -630, -425, yaw=0)
    f.furniture_at("Records_Files_B", "WoodenShelf_02", -625, 110, yaw=0)
    f.furniture_at("Mayor_Bookcase", "WoodenShelf_02", -627, 350, yaw=0)
    f.furniture_at("Mayor_Rug", "Carpet_01", -479, 675)
    mayor = f.spawn(unreal.TargetPoint, "Mayor_Quest_Anchor", -385, 400, FLOOR+92)
    mayor.set_editor_property("tags", [unreal.Name("CountyQuestContact_mayor")])
    mayor.set_editor_property("is_spatially_loaded", False)

    # Council dais and three rows retain a central aisle and space beside each end.
    f.box("Council_Dais", -12, -1370, FLOOR+9, (920, 215, 18), "wood")
    f.box("Council_Bench_Base", -12, -1384, FLOOR+61, (660, 55, 92), "green")
    f.box("Council_Bench_Top", -12, -1384, FLOOR+110, (700, 85, 12), "wood")
    f.box("Council_Seal_Wall", -12, -1488, FLOOR+161, (950, 19, 322), "plaster")
    f.box("Council_Seal_Brass_Line", -12, -1476, FLOOR+191, (460, 4, 5), "gold", collision=False)
    f.sign("Council_Seal", "ENTERPRISE COUNTY", -12, -1475, FLOOR+235, 90, 38, 580)
    for i, x in enumerate((-245, 0, 245)):
        f.furniture_at(f"Council_Member_{i}", "Chair_01", x, -1446, floor=FLOOR+18, yaw=90)
    for row, y in enumerate((-1090, -940, -790)):
        for column, x in enumerate((-440, -293, 173, 320)):
            f.furniture_at(f"Council_Seat_{row}_{column}", "Chair_01", x, y, yaw=-90)
    f.furniture_at("Council_Podium", "Table_02", 565, -1040, yaw=90)

    f.box("Restroom_Tile", -467, 1197, FLOOR+0.5, (468, 610, 1), "stone", collision=False)
    f.mesh("Restroom_Toilet", fixture_mesh("SM_TownHallToilet"), -630, 1385, FLOOR, -90)
    f.mesh("Restroom_Basin", fixture_mesh("SM_TownHallBasin"), -639, 1020, FLOOR, 0)
    for y in (1373, 1470):
        f.box(f"Restroom_Grab_Rail_{y}", -689, y, FLOOR+76, (8, 72, 8), "trim", collision=False)
    f.box("Restroom_Mirror_Frame", -694, 1020, FLOOR+141, (5, 64, 82), "trim", collision=False)
    f.box("Restroom_Mirror", -690, 1020, FLOOR+141, (4, 54, 72), "white", collision=False)

    for label, x, y, intensity in (
        ("Entry_Wash", 470, 542, 290), ("Lobby_Waiting", 495, -235, 380),
        ("Service_Counter", 410, 1250, 310), ("Records", -482, -105, 340),
        ("Mayor", -478, 600, 335), ("Restroom", -444, 1200, 300),
        ("Council_Dais", -49, -1280, 470), ("Council_Gallery", -395, -843, 320),
        ("Council_Gallery_East", 410, -842, 320),
    ):
        f.light(label+"_Light", x, y, FLOOR+330, intensity)

    # The original hot light becomes a shielded exterior source above the main entrance.
    f.light("Relocated_Entrance_Light", 770, 675, 1005, 420, relocated_light, 430)
    f.sign("Facade_Identity", "ENTERPRISE COUNTY TOWN HALL", 781, 0, 1194, 0, 39, 1020)
    f.box("Facade_Stone_Sign_Surround", 753, 0, 1194, (48, 1100, 113), "stone", collision=False)
    f.box("Facade_Canopy", 860, 0, 1100, (318, 1795, 26), "trim")
    f.box("Facade_Canopy_Fascia", 1017, 0, 1075, (22, 1805, 45), "green")
    f.box("Facade_Canopy_Brass_Rule", 1029, 0, 1070, (4, 1765, 4), "gold", collision=False)
    for side in (-1, 1):
        y = side*866
        f.box(f"Facade_Pier_{side}", 1008, y, 891, (42, 46, 374), "stone")
        f.box(f"Facade_Pier_Plinth_{side}", 1008, y, 726, (64, 68, 44), "stone")
        f.box(f"Facade_Pier_Cap_{side}", 1008, y, 1076, (65, 69, 26), "stone")

    for i, y in enumerate((-675, 0, 675)):
        for side in (-1, 1):
            f.box(f"Facade_Portal_{i}_Jamb_{side}", 733, y+side*152, 881,
                  (53, 17, 354), "trim")
        f.box(f"Facade_Portal_{i}_Head", 734, y, 1057, (52, 321, 16), "trim")

    f.box("Entry_Terrace", 881, -5, FLOOR-19, (322, 1910, 38), "stone")
    # 1:12 ramp parallel to the facade, from the north terrace to the parking approach.
    run, rise = 1452, 121
    angle = math.degrees(math.atan2(rise, run))
    f.box("Entry_Ramp", 921, 950+run/2, FLOOR-rise/2-9, (math.hypot(run, rise), 241, 18),
          "stone", 90, pitch=-angle)
    for i, x in enumerate((807, 1035)):
        f.box(f"Ramp_Rail_{i}", x, 950+run/2, FLOOR-rise/2+92,
              (math.hypot(run, rise), 6, 6), "trim", 90, pitch=-angle)
        for post, fraction in enumerate((0.06, 0.47, 0.92)):
            f.box(f"Ramp_Post_{i}_{post}", x, 950+run*fraction, FLOOR-rise*fraction+44,
                  (8, 8, 95), "trim")
    for i in range(6):
        upper = FLOOR-(i+1)*20
        f.box(f"South_Terrace_Step_{i}", 879, -985-i*36, upper-16, (318, 38, 32), "stone")
    f.box("Parking_Walk", 1130, 2450, 587, (660, 190, 12), "stone")


def build_wings(f):
    for name, y, doors in (("Community", 2440, (2296, 2583)), ("Administration", -2440, (-2584, -2296))):
        z = 585
        f.box(name+"_Floor", -450, y, z-9, (1142, 1713, 18), "tile")
        f.box(name+"_Ceiling", -450, y, z+319, (1142, 1713, 16), "plaster")
        for door, door_y in enumerate(doors):
            f.box(f"{name}_Entrance_{door}", 215, door_y, z-4, (245, 273, 15), "stone")
        f.sign(name+"_Sign", "COMMUNITY ROOM" if name == "Community" else "COUNTY ADMINISTRATION",
               136, y, z+278, 0, 23, 368)
        f.furniture_at(name+"_Entry_Bench", "Couch", -30, y+467, z, yaw=180)
        for index, dy in enumerate((-477, 280)):
            f.furniture_at(f"{name}_Table_{index}", "Table_01", -478, y+dy, z, yaw=90)
            for seat, x in enumerate((-650, -311)):
                f.furniture_at(f"{name}_Seat_{index}_{seat}", "Chair_01", x, y+dy, z,
                               yaw=0 if seat == 0 else 180)
            f.light(f"{name}_Fixture_{index}", -422, y+dy, z+311, 360)
        for shelf, dy in enumerate((-720, 700)):
            f.furniture_at(f"{name}_Cabinet_{shelf}", "WoodenShelf_02", -873, y+dy, z)
        walkway_x = 580
        f.box(name+"_Path", walkway_x, y, 588, (645, 185, 12), "stone")
        if y < 0:
            f.box(name+"_Path_Return", 780, (y-1220)/2, 588, (185, -y-1220, 12), "stone")


def paths_to_check():
    return {
        "main_entrance": ((1010, 675, FLOOR), (503, 675, FLOOR)),
        "council_entry": ((500, -675, FLOOR), (158, -675, FLOOR)),
        "council_portal": ((-80, -390, FLOOR), (-80, -760, FLOOR)),
        "records": ((-50, -115, FLOOR), (-310, -115, FLOOR)),
        "mayor": ((-48, 505, FLOOR), (-296, 505, FLOOR)),
        "restroom": ((-47, 1145, FLOOR), (-348, 1145, FLOOR)),
        "community": ((346, 2583, 585), (-205, 2583, 585)),
        "administration": ((346, -2296, 585), (-205, -2296, 585)),
    }


def walkable_surface(world, x, y, height):
    hit = unreal.SystemLibrary.line_trace_single_for_objects(
        world, point(x, y, height+40), point(x, y, height-30),
        [unreal.ObjectTypeQuery.ECC_WORLD_STATIC], True, [], unreal.DrawDebugTrace.NONE, False
    )
    fields = hit.to_tuple() if hit else ()
    return bool(fields and fields[0] and abs(fields[5].z-height) < 16 and fields[7].z > 0.90)


def verify(actors):
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    by_label = {}
    for actor in actors:
        by_label.setdefault(actor.get_actor_label(), []).append(actor)
    for label, group in by_label.items():
        if label.startswith(PREFIX) and len(group) != 1:
            raise RuntimeError(f"Duplicate Town Hall placement: {label}")
    for label in SHELLS:
        shell, = by_label[label]
        assert abs(abs(shell.get_actor_rotation().yaw)-180) < 0.01
        visible_meshes = [
            c.static_mesh.get_name().lower()
            for c in shell.get_components_by_class(unreal.StaticMeshComponent)
            if c.static_mesh and c.is_visible()
        ]
        assert any("roof" in name for name in visible_meshes), f"{label} has no visible roof"
        assert sum("wall" in name or "window" in name for name in visible_meshes) >= 5, (
            f"{label} has no visible exterior"
        )
    desk = by_label[PREFIX+"Resident_Registration"][0]
    mayor = by_label[PREFIX+"Mayor_Quest_Anchor"][0]
    assert not desk.get_editor_property("is_spatially_loaded")
    assert not mayor.get_editor_property("is_spatially_loaded")
    assert mayor.actor_has_tag("CountyQuestContact_mayor")
    assert len(by_label[OLD_LIGHTS[0]]) == 1
    light = by_label[OLD_LIGHTS[0]][0].get_component_by_class(unreal.PointLightComponent)
    assert abs(light.intensity-420) < 0.01
    assert (by_label[OLD_LIGHTS[0]][0].get_actor_location()-point(770, 675, 967)).length() < 1.0
    assert all(label not in by_label for label in (*OLD_FLOORS, *OLD_LIGHTS[1:]))
    results = {}
    for label, (start, end) in paths_to_check().items():
        a = point(start[0], start[1], start[2]+97)
        b = point(end[0], end[1], end[2]+97)
        hit = unreal.SystemLibrary.capsule_trace_single_for_objects(
            world, a, b, 42.0, 88.0, [unreal.ObjectTypeQuery.ECC_WORLD_STATIC], False, [],
            unreal.DrawDebugTrace.NONE, False
        )
        # Save named trace results for the room inspection, including any blocker.
        fields = hit.to_tuple() if hit else ()
        if fields and fields[0]:
            owner = fields[9].get_actor_label()
            component = fields[10].get_name()
            results[label] = f"{owner}.{component}"
        elif not walkable_surface(world, *end):
            results[label] = "missing walkable floor"
        else:
            results[label] = "clear"
    for y in (1030, 1310, 1580, 1860, 2110, 2340):
        z = FLOOR-(y-950)*121/1452
        results[f"ramp_{y}"] = "clear" if walkable_surface(world, 921, y, z) else "missing ramp surface"
    report = {"rotation_degrees": 180, "relocated_light_lumens": light.intensity,
              "authored_actors": sum(len(v) for k, v in by_label.items() if k.startswith(PREFIX)),
              "capsule_traces": results}
    report_path = ROOT / "Saved" / "TownHall" / "geometry.json"
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text(json.dumps(report, indent=2)+"\n", encoding="utf-8")
    return results


def verify_routes(actors):
    results = verify(actors)
    if any(result != "clear" for result in results.values()):
        raise RuntimeError("Town Hall circulation has blocked routes. See geometry.json.")


def verify_saved_map(actors):
    # Loaded World Partition collision completes registration on Editor ticks.
    unreal.EditorPythonScripting.set_keep_python_script_alive(True)
    started = time.monotonic()

    def after_editor_tick(_delta):
        if time.monotonic()-started < 3.0:
            return
        unreal.unregister_slate_post_tick_callback(handle)
        try:
            verify_routes(actors)
            unreal.log("Town Hall saved collision checks passed")
        finally:
            unreal.EditorPythonScripting.set_keep_python_script_alive(False)

    handle = unreal.register_slate_post_tick_callback(after_editor_tick)


def main():
    require(LEVELS.load_level(MAP), f"Could not open {MAP}")
    actors = load_actors()
    if os.getenv("COUNTY_VERIFY_TOWN_HALL"):
        verify_saved_map(actors)
        return

    descriptors = unreal.WorldPartitionBlueprintLibrary.get_actor_descs() or []
    packages = {str(desc.actor_path): str(desc.actor_package) for desc in descriptors}
    deleted_packages = []

    by_label = {label: [a for a in actors if a.get_actor_label() == label] for label in SHELLS}
    for label, group in by_label.items():
        if len(group) != 1:
            raise RuntimeError(f"Expected exactly one {label}, found {len(group)}")

    legacy_lights = sorted((a for a in actors if a.get_actor_label() == OLD_LIGHTS[0]),
                           key=lambda a: a.get_path_name())
    if not legacy_lights:
        raise RuntimeError("The original center light was not found")
    relocated_light = legacy_lights[0]

    offsets = (0, 53.25, 733.25)
    for label, offset in zip(SHELLS, offsets):
        update_shell(by_label[label][0], offset)
    for actor in actors:
        label = actor.get_actor_label()
        if actor == relocated_light:
            continue
        if label.startswith((PREFIX, "GenInt_TownHallStep_")) or label in (
            *OLD_FLOORS, *OLD_LIGHTS, "GenSign_TownHall"
        ):
            package = packages.get(actor.get_path_name())
            if package:
                deleted_packages.append(package)
            require(ACTORS.destroy_actor(actor), f"Could not remove previous {label}")

    f = Fitout()
    build_main_hall(f, relocated_light)
    build_wings(f)
    require(unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True), "Town Hall save failed")
    report_dir = ROOT / "Saved" / "TownHall"
    report_dir.mkdir(parents=True, exist_ok=True)
    (report_dir / "superseded_actor_packages.json").write_text(
        json.dumps(sorted(set(deleted_packages)), indent=2)+"\n", encoding="utf-8"
    )
    verify_routes(ACTORS.get_all_level_actors())


if __name__ == "__main__":
    main()
