"""Editor-only assets and site-specific room dressing for County World V1."""

from __future__ import annotations

import hashlib

import unreal

from county_world_terrain import height_at_world_cm, water_surface_height_cm
from county_world_water import basins_from_layout


PENDANT = "SM_CountyPendant"
LINEAR = "SM_CountyLinearFixture"
BOARD = "SM_CountyNoticeboard"
LANDING = "SM_CountyLakeLanding"

# Local offsets from each shell's existing authored origin. The final two
# values are fixture height in metres and light output in lumens.
ROOM_LIGHTS = {
    "town_hall": ((PENDANT, 0, -2.7, 3.2, 420), (PENDANT, -5.3, 1.9, 3.2, 290), (PENDANT, 5.0, -5.4, 3.2, 335)),
    "police": ((LINEAR, -2.4, -2.2, 3.0, 375), (LINEAR, 2.4, -3.7, 3.0, 400), (LINEAR, 2.0, 2.7, 3.0, 365)),
    "courthouse": ((PENDANT, 5.0, 0.0, 3.55, 510), (PENDANT, -1.5, -3.4, 3.45, 335), (PENDANT, -1.5, 3.4, 3.45, 335)),
    "jail": ((LINEAR, -2.7, -2.4, 3.0, 325), (LINEAR, 1.8, 1.0, 3.0, 460), (LINEAR, 5.2, 0.0, 3.0, 305)),
    "car_dealer": ((LINEAR, -3.8, 6.1, 4.8, 650), (LINEAR, 3.8, 6.1, 4.8, 650), (PENDANT, -2.4, -0.9, 2.9, 380)),
    "gas_station": ((LINEAR, -2.7, -4.2, 3.1, 530), (LINEAR, 0.0, -7.0, 3.1, 530), (LINEAR, 3.0, -3.7, 3.1, 450)),
    "factory": ((LINEAR, -8.0, 4.0, 5.0, 920), (LINEAR, 0.0, 4.0, 5.0, 920), (LINEAR, 8.0, 4.0, 5.0, 920)),
}

# Each board is next to an authored service or staff area, outside the center aisle.
NOTICEBOARDS = {
    "town_hall": (-3.60, -1.85, 180),
    "police": (-3.60, -1.85, 180),
    "courthouse": (-3.60, -1.85, 180),
    "jail": (-3.60, -1.85, 180),
}

PREFAB_SEATING = {
    "car_dealer": (("SM_Carpet_01", -6.0, 5.0, 0, 0.9), ("SM_Couch", -6.0, 5.6, 90, 0.9)),
    "gas_station": (("SM_Chair_01", -3.6, -2.15, 0, 0.9), ("SM_Chair_01", -4.65, -2.15, 0, 0.9)),
    "factory": (("SM_Table_02", -5.7, -1.5, 90, 0.9), ("SM_Chair_01", -5.7, -2.1, 180, 0.9)),
}


def import_detail_meshes(project_root, layout):
    assets = unreal.AssetToolsHelpers.get_asset_tools()
    library = unreal.EditorAssetLibrary
    result = {}
    basins = {f"SM_{basin.key}": basin for basin in basins_from_layout(layout)}
    names = (PENDANT, LINEAR, BOARD, LANDING, *basins)
    for name in names:
        folder = f"/Game/County/Environment/Meshes/CountyDetail/{name}"
        paths = library.list_assets(folder, recursive=False) if library.does_directory_exist(folder) else []
        existing = [library.load_asset(path) for path in paths]
        meshes = [asset for asset in existing if isinstance(asset, unreal.StaticMesh)]
        source = project_root / "Assets/Source/CountyEnvironment" / f"{name}.glb"
        if not source.is_file():
            raise RuntimeError(f"Missing Blender environment mesh: {source}")
        digest = hashlib.sha256(source.read_bytes()).hexdigest()
        current = len(meshes) == 1 and library.get_metadata_tag(meshes[0], "CountySourceSHA256") == digest
        if not current:
            task = unreal.AssetImportTask()
            task.filename = str(source)
            task.destination_path = folder
            task.automated = True
            task.replace_existing = True
            task.save = True
            assets.import_asset_tasks([task])
            meshes = [asset for asset in task.get_objects() if isinstance(asset, unreal.StaticMesh)]
        if len(meshes) != 1:
            raise RuntimeError(f"Expected one static mesh for {name}, found {len(meshes)}")
        mesh = meshes[0]
        if name in basins:
            bounds = mesh.get_bounding_box()
            expected_x = basins[name].radii_m[0] * 200.0
            expected_y = basins[name].radii_m[1] * 200.0
            if not (0.80 < (bounds.max.x - bounds.min.x) / expected_x < 1.22
                    and 0.80 < (bounds.max.y - bounds.min.y) / expected_y < 1.22
                    and abs(bounds.max.z - bounds.min.z) < 1.0):
                raise RuntimeError(f"Unexpected imported shore size or axes for {name}")
        if not current:
            library.set_metadata_tag(mesh, "CountySourceSHA256", digest)
            if not library.save_loaded_asset(mesh):
                raise RuntimeError(f"Could not save the reimported mesh {name}")
        result[name] = mesh
    return result


def make_water_material():
    folder = "/Game/County/Environment/Materials"
    name = "M_CountyInlandWater"
    existing = unreal.load_asset(f"{folder}/{name}")
    if existing is not None:
        return existing
    assets = unreal.AssetToolsHelpers.get_asset_tools()
    graph = unreal.MaterialEditingLibrary
    material = assets.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        raise RuntimeError("Could not create the county water material")
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
    material.set_editor_property("tangent_space_normal", False)

    output = graph.create_material_expression(material, unreal.MaterialExpressionSingleLayerWaterMaterialOutput, 0, 350)
    inputs = {pin.replace(" ", "").lower(): pin for pin in graph.get_material_expression_input_names(output)}

    for index, (pin, rgb) in enumerate((
        ("scatteringcoefficients", (0.0012, 0.0024, 0.0027)),
        ("absorptioncoefficients", (0.009, 0.0034, 0.0028)),
        ("colorscalebehindwater", (0.84, 0.96, 0.98)),
    )):
        value = graph.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -400, 350 + 100 * index)
        value.set_editor_property("constant", unreal.LinearColor(*rgb, 1.0))
        if not graph.connect_material_expressions(value, "", output, inputs[pin]):
            raise RuntimeError(f"Could not connect the water material's {pin}")

    for index, (pin, value) in enumerate((
        (unreal.MaterialProperty.MP_OPACITY, 0.09),
        (unreal.MaterialProperty.MP_ROUGHNESS, 0.125),
    )):
        node = graph.create_material_expression(material, unreal.MaterialExpressionConstant, -400, -200 + index * 95)
        node.set_editor_property("r", value)
        if not graph.connect_material_property(node, "", pin):
            raise RuntimeError(f"Could not connect the water material's {pin}")

    ripple = graph.create_material_expression(material, unreal.MaterialExpressionCustom, 0, 50)
    ripple.set_editor_property("description", "Two crossing wind ripples")
    ripple.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    water_uv_input = unreal.CustomInput()
    water_uv_input.set_editor_property("input_name", unreal.Name("WaterUV"))
    seconds_input = unreal.CustomInput()
    seconds_input.set_editor_property("input_name", unreal.Name("Seconds"))
    ripple.set_editor_property("inputs", [water_uv_input, seconds_input])
    ripple.set_editor_property("code", """
        float2 p = WaterUV * 8.4;
        float a = dot(p, float2(0.93, 0.36)) + Seconds * 1.18;
        float b = dot(p, float2(-0.48, 0.88)) * 2.2 - Seconds * 1.73;
        return normalize(float3(0.070 * cos(a) - 0.022 * cos(b),
                                0.028 * cos(a) + 0.046 * cos(b), 1.0));
    """)
    uv = graph.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -400, 80)
    time = graph.create_material_expression(material, unreal.MaterialExpressionTime, -400, 195)
    if not (
        graph.connect_material_expressions(uv, "", ripple, "WaterUV")
        and graph.connect_material_expressions(time, "", ripple, "Seconds")
        and graph.connect_material_property(ripple, "", unreal.MaterialProperty.MP_NORMAL)
    ):
        raise RuntimeError("Could not wire the county water ripple shader")
    compile_errors = graph.recompile_material(material)
    if compile_errors:
        raise RuntimeError(f"County water material compile errors: {compile_errors}")
    if not unreal.EditorAssetLibrary.save_loaded_asset(material):
        raise RuntimeError("Could not save the county water material")
    return material


def dress_room(actor_subsystem, meshes, site, base, yaw, position_at, spawn_mesh, tag, load_asset):
    count = 0
    for index, (key, x, y, z, lumens) in enumerate(ROOM_LIGHTS[site], 1):
        position = position_at(base, x, y, yaw, z * 100.0)
        label = f"CivicV1_{site}_room_light_{index:02d}"
        spawn_mesh(actor_subsystem, meshes[key], position, yaw, (1.0, 1.0, 1.0), label, disable_collision=True)
        position.z -= 48.0 if key == PENDANT else 15.0
        light = actor_subsystem.spawn_actor_from_class(unreal.PointLight, position, unreal.Rotator())
        if light is None:
            raise RuntimeError(f"Could not place {label}")
        light.set_actor_label(label + "_source")
        component = light.get_component_by_class(unreal.PointLightComponent)
        component.set_editor_property("intensity_units", unreal.LightUnits.LUMENS)
        component.set_editor_property("intensity", lumens)
        component.set_editor_property("attenuation_radius", 840.0 if site == "factory" else 550.0)
        component.set_editor_property("source_radius", 18.0 if key == LINEAR else 8.0)
        component.set_editor_property("light_color", unreal.Color(255, 230, 194) if key == PENDANT else unreal.Color(225, 237, 255))
        component.set_editor_property("cast_shadows", False)
        tag(light, label)
        count += 2
    if site in NOTICEBOARDS:
        x, y, rotation = NOTICEBOARDS[site]
        position = position_at(base, x, y, yaw, 163.0)
        spawn_mesh(actor_subsystem, meshes[BOARD], position, yaw + rotation, (1.0, 1.0, 1.0),
                   f"CivicV1_{site}_noticeboard", disable_collision=True)
        count += 1
    for index, (name, x, y, rotation, scale) in enumerate(PREFAB_SEATING.get(site, ()), 1):
        mesh = load_asset(f"/Game/OldFurniturePack_01/Meshes/{name}", "prefab interior furnishings")
        spawn_mesh(actor_subsystem, mesh, position_at(base, x, y, yaw, 10.0), yaw + rotation,
                   (scale, scale, scale), f"PrefabV1_{site}_seating_{index:02d}", disable_collision="Carpet" in name)
        count += 1
    return count


def place_water(actor_subsystem, meshes, material, layout, core, anchor, spawn_mesh, tag):
    results = []
    for basin in basins_from_layout(layout):
        x = anchor[0] + basin.center_m[0] * 100.0
        y = anchor[1] + basin.center_m[1] * 100.0
        z = water_surface_height_cm(core, basin)
        surface = spawn_mesh(actor_subsystem, meshes[f"SM_{basin.key}"], unreal.Vector(x, y, z),
                             0.0, (1.0, 1.0, 1.0), f"CivicV1_water_{basin.key}",
                             material=material, disable_collision=True)
        surface.get_component_by_class(unreal.StaticMeshComponent).set_editor_property("cast_shadow", False)
        tag(surface, basin.key, ("CountyInlandWater",))
        results.append({"name": basin.label, "surface_z_cm": z, "depth_m": basin.depth_m})
        if basin.key == "NorthwoodLake":
            offset_x, offset_y = basin.shore_xy_m(0.0)
            shore_x = x + offset_x * 100.0
            shore_y = y + offset_y * 100.0
            land_z = height_at_world_cm(core, shore_x + 120.0, shore_y)
            spawn_mesh(actor_subsystem, meshes[LANDING], unreal.Vector(shore_x + 120.0, shore_y, land_z + 4.0),
                       180.0, (1.0, 1.0, 1.0), "CivicV1_water_NorthwoodLanding")
    return results
