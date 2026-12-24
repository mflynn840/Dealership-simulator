"""Replace only the county road GenLamp cylinder meshes with a real lamp post.

Run from the configured Windows UE 5.9 Editor with
Lvl_CountyDrivingSandbox open. The script matches exactly the 65 canonical
World Partition actor packages recorded from the WSL source checkout, verifies
their pre-swap package hashes and live cylinder state, then swaps only those
cylinders. It preserves each actor's XY location and yaw, anchors the model
base to the old pole base, and scales the lamp to 580 cm. The four Buildings04
tower prefabs and all GenMark actors are never selected.
"""

from __future__ import annotations

import hashlib
import json
from datetime import datetime, timezone
from pathlib import Path

import unreal  # type: ignore[import-not-found]


PROJECT_ROOT = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
EXPECTED_LEVEL = "/Game/County/Maps/Lvl_CountyDrivingSandbox"
TARGET_PREFIX = "GenLamp_"
EXPECTED_TARGET_COUNT = 65
OLD_MESH_PATH = "/Engine/BasicShapes/Cylinder.Cylinder"
NEW_MESH_PATH = "/Game/County/Environment/Meshes/StreetLights/lamp_post_01/StaticMeshes/SM_CountyLampPost01.SM_CountyLampPost01"
DARK_METAL_PATH = "/Game/County/Materials/MI_CountyDarkMetal"
SOURCE = PROJECT_ROOT / "outside_resources/cc0/buildings/base_meshes/models/lamp_post_01/lamp_post_01.glb"
EXPECTED_SOURCE_SHA256 = "01849760cdfd5337b99243f5e61b8194262d647d3a7b0fbd71d2fa38b871d9b3"
TARGET_HEIGHT_CM = 580.0
REPORT_PATH = PROJECT_ROOT / "Saved/CountyWorld/street_lamp_mesh_swap.json"
CONTENT_FOLDER = "/Game/County/Environment/Meshes/StreetLights"
ASSET_NAME = "SM_CountyLampPost01"
MAP_ACTOR_PACKAGE_PREFIX = "/Game/__ExternalActors__/County/Maps/Lvl_CountyDrivingSandbox/"
INVENTORY_PATH = PROJECT_ROOT / "Config/CountyWorld/genlamp_placement_inventory.json"


def _vector(value: object) -> dict[str, float]:
    return {axis: float(getattr(value, axis)) for axis in ("x", "y", "z")}


def _bounds(actor: unreal.Actor) -> tuple[object, object, float, dict[str, float]]:
    origin, extent = actor.get_actor_bounds(False, True)
    minimum, maximum = origin - extent, origin + extent
    return minimum, maximum, float(extent.z) * 2.0, _vector(extent)


def _write_report(report: dict[str, object]) -> None:
    REPORT_PATH.parent.mkdir(parents=True, exist_ok=True)
    REPORT_PATH.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


def _ensure_folder() -> None:
    if not unreal.EditorAssetLibrary.does_directory_exist(CONTENT_FOLDER):
        unreal.EditorAssetLibrary.make_directory(CONTENT_FOLDER)
    if not unreal.EditorAssetLibrary.does_directory_exist(CONTENT_FOLDER):
        raise RuntimeError(f"Could not create County street-lamp folder {CONTENT_FOLDER}")


def _load_or_import_lamp_mesh() -> tuple[unreal.StaticMesh, dict[str, float]]:
    if not SOURCE.is_file():
        raise FileNotFoundError(f"Missing CC0 lamp source asset: {SOURCE}")
    source_hash = hashlib.sha256(SOURCE.read_bytes()).hexdigest()
    if source_hash != EXPECTED_SOURCE_SHA256:
        raise RuntimeError(
            f"CC0 lamp source hash mismatch: expected {EXPECTED_SOURCE_SHA256}, got {source_hash}"
        )

    asset = unreal.EditorAssetLibrary.load_asset(NEW_MESH_PATH)
    if asset is None:
        _ensure_folder()
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", str(SOURCE))
        task.set_editor_property("destination_path", CONTENT_FOLDER)
        task.set_editor_property("destination_name", ASSET_NAME)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", False)
        task.set_editor_property("save", True)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        asset = unreal.EditorAssetLibrary.load_asset(NEW_MESH_PATH)
        if asset is None:
            imported = task.get_editor_property("imported_object_paths")
            raise RuntimeError(f"Lamp GLB import failed; Unreal reported {imported}")
        if not unreal.EditorAssetLibrary.save_asset(NEW_MESH_PATH):
            raise RuntimeError(f"Could not save the County lamp mesh {NEW_MESH_PATH}")

    if not isinstance(asset, unreal.StaticMesh):
        raise RuntimeError(f"County lamp path is not a StaticMesh: {NEW_MESH_PATH}")

    bounds = asset.get_bounding_box()
    dimensions = {
        "x": float(bounds.max.x - bounds.min.x),
        "y": float(bounds.max.y - bounds.min.y),
        "z": float(bounds.max.z - bounds.min.z),
    }
    if dimensions["z"] <= 0.0 or dimensions["z"] < max(dimensions["x"], dimensions["y"]):
        raise RuntimeError(
            f"Imported lamp is not upright in Unreal coordinates; mesh bounds are {dimensions}"
        )
    if max(dimensions.values()) <= 0.0:
        raise RuntimeError(f"Imported lamp has invalid bounds: {dimensions}")
    if len(asset.get_editor_property("static_materials")) < 1:
        raise RuntimeError(f"Imported lamp has no material slot: {NEW_MESH_PATH}")
    return asset, dimensions


def _load_inventory() -> dict[str, dict[str, object]]:
    if not INVENTORY_PATH.is_file():
        raise FileNotFoundError(f"Canonical GenLamp source inventory is missing: {INVENTORY_PATH}")
    document = json.loads(INVENTORY_PATH.read_text(encoding="utf-8"))
    if (
        document.get("map") != EXPECTED_LEVEL
        or document.get("canonical_actor_count") != EXPECTED_TARGET_COUNT
    ):
        raise RuntimeError(f"GenLamp source inventory has an unexpected map or count: {INVENTORY_PATH}")
    rows = document.get("placements")
    if not isinstance(rows, list) or len(rows) != EXPECTED_TARGET_COUNT:
        raise RuntimeError(
            f"GenLamp source inventory must contain exactly {EXPECTED_TARGET_COUNT} placements"
        )
    inventory: dict[str, dict[str, object]] = {}
    packages = set()
    for row in rows:
        if not isinstance(row, dict):
            raise RuntimeError("GenLamp source inventory contains a malformed placement")
        label = str(row.get("label", ""))
        package = str(row.get("actor_package", ""))
        package_hash = str(row.get("source_package_sha256", ""))
        if not label.startswith(TARGET_PREFIX) or not package.startswith(MAP_ACTOR_PACKAGE_PREFIX):
            raise RuntimeError(f"Invalid canonical GenLamp identity: {label} {package}")
        if len(package_hash) != 64 or any(
            character not in "0123456789abcdef" for character in package_hash
        ):
            raise RuntimeError(f"Invalid source package hash for {label}: {package_hash}")
        if label in inventory or package in packages:
            raise RuntimeError(f"Duplicate canonical GenLamp identity: {label} {package}")
        inventory[label] = row
        packages.add(package)
    return inventory


def _target_descriptors(inventory: dict[str, dict[str, object]]) -> list[object]:
    descriptors = unreal.WorldPartitionBlueprintLibrary.get_actor_descs() or []
    targets = [descriptor for descriptor in descriptors if str(descriptor.label).startswith(TARGET_PREFIX)]
    if len(targets) != EXPECTED_TARGET_COUNT:
        raise RuntimeError(
            f"Expected exactly {EXPECTED_TARGET_COUNT} {TARGET_PREFIX} actors, found {len(targets)}. "
            "Inspect source synchronization and the actor set before changing placements."
        )

    actual = {}
    for descriptor in targets:
        label = str(descriptor.label)
        native_class = descriptor.native_class
        actor_package = str(descriptor.actor_package)
        if not actor_package.startswith(MAP_ACTOR_PACKAGE_PREFIX):
            raise RuntimeError(f"{label} is outside the expected map package: {actor_package}")
        class_name = native_class.get_name() if native_class else ""
        if class_name != "StaticMeshActor":
            raise RuntimeError(f"{label} is not a StaticMeshActor: {class_name}")
        if label in actual:
            raise RuntimeError(f"Duplicate World Partition label for {label}")
        actual[label] = actor_package
    if actual != {label: str(row["actor_package"]) for label, row in inventory.items()}:
        missing = sorted(set(inventory) - set(actual))
        unexpected = sorted(set(actual) - set(inventory))
        wrong_packages = sorted(
            label for label in set(actual) & set(inventory)
            if actual[label] != str(inventory[label]["actor_package"])
        )
        raise RuntimeError(
            "Current World Partition GenLamp identities do not match the 65 WSL source packages; "
            f"missing={missing}, unexpected={unexpected}, package_mismatches={wrong_packages}"
        )
    return targets


def _source_package_path(actor_package: str) -> Path:
    relative_package = actor_package.removeprefix("/Game/")
    return PROJECT_ROOT / "Content" / f"{relative_package}.uasset"


def _verify_source_package_hashes(
    pairs: list[tuple[object, unreal.Actor]],
    inventory: dict[str, dict[str, object]],
    records: list[dict[str, object]],
) -> None:
    for (descriptor, _), record in zip(pairs, records):
        if record["mesh_path_before"] != OLD_MESH_PATH:
            continue
        label = str(descriptor.label)
        package = str(descriptor.actor_package)
        package_path = _source_package_path(package)
        if not package_path.is_file():
            raise FileNotFoundError(f"Canonical WSL actor package is missing for {label}: {package_path}")
        actual_hash = hashlib.sha256(package_path.read_bytes()).hexdigest()
        expected_hash = str(inventory[label]["source_package_sha256"])
        if actual_hash != expected_hash:
            raise RuntimeError(
                f"WSL source package hash mismatch for {label}: expected {expected_hash}, got {actual_hash}"
            )
        record["source_package_sha256_verified"] = actual_hash


def _load_target_actors(descriptors: list[object]) -> tuple[list[tuple[object, unreal.Actor]], list[object]]:
    partition = unreal.WorldPartitionBlueprintLibrary
    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    loaded_pairs: list[tuple[object, unreal.Actor]] = []
    newly_pinned: list[object] = []
    try:
        for start in range(0, len(descriptors), 16):
            batch = descriptors[start : start + 16]
            actors_before = actor_subsystem.get_actors_for_actor_descs(batch)
            batch_newly_pinned = [
                descriptor.guid
                for descriptor, actor in zip(batch, actors_before)
                if actor is None
            ]
            if batch_newly_pinned:
                partition.pin_actors(batch_newly_pinned)
                newly_pinned.extend(batch_newly_pinned)
            actors_after = actor_subsystem.get_actors_for_actor_descs(batch)
            for descriptor, actor in zip(batch, actors_after):
                if actor is None:
                    raise RuntimeError(
                        f"Could not load GenLamp actor {descriptor.label} after pinning its descriptor"
                    )
                loaded_pairs.append((descriptor, actor))
        return loaded_pairs, newly_pinned
    except Exception:
        if newly_pinned:
            partition.unpin_actors(newly_pinned)
        raise


def _actor_record(descriptor: object, actor: unreal.Actor) -> dict[str, object]:
    components = actor.get_components_by_class(unreal.StaticMeshComponent)
    if len(components) != 1:
        raise RuntimeError(
            f"Expected one mesh component on {descriptor.label}, found {len(components)}"
        )
    component = components[0]
    mesh = component.get_editor_property("static_mesh")
    if mesh is None:
        raise RuntimeError(f"GenLamp actor has no mesh: {descriptor.label}")
    mesh_path = mesh.get_path_name()
    if mesh_path not in (OLD_MESH_PATH, NEW_MESH_PATH):
        raise RuntimeError(
            f"Refusing to overwrite unexpected mesh on {descriptor.label}: {mesh_path}"
        )
    minimum, maximum, height_cm, extent = _bounds(actor)
    bound_size = {
        "x": float(maximum.x - minimum.x),
        "y": float(maximum.y - minimum.y),
        "z": float(maximum.z - minimum.z),
    }
    if mesh_path == OLD_MESH_PATH:
        if (
            not 550.0 <= bound_size["z"] <= 610.0
            or not 10.0 <= bound_size["x"] <= 20.0
            or not 10.0 <= bound_size["y"] <= 20.0
        ):
            raise RuntimeError(
                f"Unexpected cylinder dimensions on {descriptor.label}: {bound_size}"
            )
        actor_scale = actor.get_actor_scale3d()
        scale_vector = _vector(actor_scale)
        if not 0.10 <= scale_vector["x"] <= 0.18 or not 0.10 <= scale_vector["y"] <= 0.18:
            raise RuntimeError(
                f"Unexpected cylinder XY scale on {descriptor.label}: {scale_vector}"
            )
        if not 5.5 <= scale_vector["z"] <= 6.1:
            raise RuntimeError(
                f"Unexpected cylinder Z scale on {descriptor.label}: {scale_vector}"
            )
    elif abs(height_cm - TARGET_HEIGHT_CM) > 2.0:
        raise RuntimeError(
            f"Already replaced lamp has unexpected height {height_cm:.1f} cm: {descriptor.label}"
        )
    rotation = actor.get_actor_rotation()
    if abs(float(rotation.pitch)) > 0.1 or abs(float(rotation.roll)) > 0.1:
        raise RuntimeError(
            f"Unexpected GenLamp orientation for {descriptor.label}: {rotation}"
        )
    return {
        "label": str(descriptor.label),
        "actor_package": str(descriptor.actor_package),
        "actor_path": actor.get_path_name(),
        "actor_class": actor.get_class().get_path_name(),
        "mesh_path_before": mesh_path,
        "location_cm_before": _vector(actor.get_actor_location()),
        "rotation_degrees": {
            "pitch": float(rotation.pitch),
            "yaw": float(rotation.yaw),
            "roll": float(rotation.roll),
        },
        "actor_scale_before": _vector(actor.get_actor_scale3d()),
        "collision_enabled_before": str(component.get_collision_enabled()),
        "bounds_min_cm_before": _vector(minimum),
        "bounds_max_cm_before": _vector(maximum),
        "bounds_size_cm_before": bound_size,
        "height_cm_before": height_cm,
        "cylinder_axis_cm_before": max(bound_size.values()) if mesh_path == OLD_MESH_PATH else None,
        "status": "already_replaced" if mesh_path == NEW_MESH_PATH else "pending_swap",
    }


def main() -> None:
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None or EXPECTED_LEVEL not in world.get_path_name():
        raise RuntimeError(f"Open {EXPECTED_LEVEL} before replacing the road lamp meshes")

    inventory = _load_inventory()
    descriptors = _target_descriptors(inventory)
    pairs, newly_pinned = _load_target_actors(descriptors)
    report_actors: list[dict[str, object]] = []
    try:
        if len(pairs) != EXPECTED_TARGET_COUNT:
            raise RuntimeError(f"Loaded {len(pairs)} GenLamp actors, expected {EXPECTED_TARGET_COUNT}")
        for descriptor, actor in pairs:
            if actor.get_actor_label() != str(descriptor.label):
                raise RuntimeError(f"Actor label changed while loading {descriptor.label}")
            if actor.get_class().get_path_name() != "/Script/Engine.StaticMeshActor":
                raise RuntimeError(f"{descriptor.label} is not a StaticMeshActor")
            report_actors.append(_actor_record(descriptor, actor))

        pending = [
            (descriptor, actor, row)
            for (descriptor, actor), row in zip(pairs, report_actors)
            if row["status"] == "pending_swap"
        ]
        if not pending:
            current_mesh, mesh_dimensions = _load_or_import_lamp_mesh()
            _write_report({
                "status": "already_current",
                "map": EXPECTED_LEVEL,
                "created_utc": datetime.now(timezone.utc).isoformat(),
                "source_glb": str(SOURCE.relative_to(PROJECT_ROOT)),
                "source_sha256": EXPECTED_SOURCE_SHA256,
                "source_inventory": str(INVENTORY_PATH.relative_to(PROJECT_ROOT)),
                "canonical_source_actor_count": EXPECTED_TARGET_COUNT,
                "project_mesh": current_mesh.get_path_name(),
                "project_mesh_dimensions_cm": mesh_dimensions,
                "target_height_cm": TARGET_HEIGHT_CM,
                "target_count": len(report_actors),
                "actors": report_actors,
                "map_changed": False,
                "map_saved": False,
            })
            unreal.log(f"County street lamps already use the County mesh; report={REPORT_PATH}")
            return

        _verify_source_package_hashes(pairs, inventory, report_actors)
        mesh, mesh_dimensions = _load_or_import_lamp_mesh()
        material = unreal.EditorAssetLibrary.load_asset(DARK_METAL_PATH)
        if material is None or not isinstance(material, unreal.MaterialInterface):
            raise RuntimeError(f"County lamp finish is missing: {DARK_METAL_PATH}")

        local_bounds = mesh.get_bounding_box()
        local_height = float(local_bounds.max.z - local_bounds.min.z)
        uniform_scale = TARGET_HEIGHT_CM / local_height

        _write_report({
            "status": "swap_in_progress",
            "map": EXPECTED_LEVEL,
            "created_utc": datetime.now(timezone.utc).isoformat(),
            "source_glb": str(SOURCE.relative_to(PROJECT_ROOT)),
            "source_sha256": EXPECTED_SOURCE_SHA256,
            "source_inventory": str(INVENTORY_PATH.relative_to(PROJECT_ROOT)),
            "canonical_source_actor_count": EXPECTED_TARGET_COUNT,
            "project_mesh": NEW_MESH_PATH,
            "project_mesh_dimensions_cm": mesh_dimensions,
            "target_height_cm": TARGET_HEIGHT_CM,
            "target_count": len(report_actors),
            "actors": report_actors,
            "map_changed": False,
            "map_saved": False,
        })

        for descriptor, actor, row in pending:
            component = actor.get_components_by_class(unreal.StaticMeshComponent)[0]
            location = actor.get_actor_location()
            original_rotation = actor.get_actor_rotation()
            old_base_z = float(location.z) - TARGET_HEIGHT_CM * 0.5
            new_location = unreal.Vector(
                location.x,
                location.y,
                old_base_z - float(local_bounds.min.z) * uniform_scale,
            )
            actor.modify()
            component.modify()
            if not component.set_static_mesh(mesh):
                raise RuntimeError(f"Could not assign County lamp mesh to {descriptor.label}")
            actor.set_actor_scale3d(unreal.Vector(uniform_scale, uniform_scale, uniform_scale))
            actor.set_actor_location(new_location, False, False)
            upright_rotation = unreal.Rotator()
            upright_rotation.pitch = 0.0
            upright_rotation.yaw = float(original_rotation.yaw)
            upright_rotation.roll = 0.0
            actor.set_actor_rotation(upright_rotation, False)
            for slot in range(component.get_num_materials()):
                component.set_material(slot, material)

            new_minimum, new_maximum, new_height, _ = _bounds(actor)
            if abs(new_height - TARGET_HEIGHT_CM) > 1.0:
                raise RuntimeError(
                    f"Replacement lamp height failed on {descriptor.label}: {new_height:.2f} cm"
                )
            if abs(float(new_minimum.z) - old_base_z) > 1.0:
                raise RuntimeError(
                    f"Replacement lamp base moved on {descriptor.label}: "
                    f"{old_base_z:.2f} -> {float(new_minimum.z):.2f} cm"
                )
            new_location = actor.get_actor_location()
            if (
                abs(float(new_location.x) - float(location.x)) > 0.1
                or abs(float(new_location.y) - float(location.y)) > 0.1
            ):
                raise RuntimeError(f"Replacement changed XY placement on {descriptor.label}")
            new_rotation = actor.get_actor_rotation()
            yaw_before = float(row["rotation_degrees"]["yaw"])
            if abs(float(new_rotation.yaw) - yaw_before) > 0.1:
                raise RuntimeError(f"Replacement changed yaw on {descriptor.label}")
            if abs(float(new_rotation.pitch)) > 0.1 or abs(float(new_rotation.roll)) > 0.1:
                raise RuntimeError(f"Replacement did not make {descriptor.label} upright")
            if str(component.get_collision_enabled()) != row["collision_enabled_before"]:
                raise RuntimeError(f"Replacement changed collision-enabled state on {descriptor.label}")
            row.update({
                "mesh_path_after": mesh.get_path_name(),
                "location_cm_after": _vector(new_location),
                "rotation_degrees_after": {
                    "pitch": float(new_rotation.pitch),
                    "yaw": float(new_rotation.yaw),
                    "roll": float(new_rotation.roll),
                },
                "actor_scale_after": _vector(actor.get_actor_scale3d()),
                "collision_enabled_after": str(component.get_collision_enabled()),
                "bounds_min_cm_after": _vector(new_minimum),
                "bounds_max_cm_after": _vector(new_maximum),
                "height_cm_after": new_height,
                "status": "replaced",
            })

        save_ok = unreal.EditorLoadingAndSavingUtils.save_current_level()
        if not save_ok:
            _write_report({
                "status": "swapped_but_map_save_failed",
                "map": EXPECTED_LEVEL,
                "created_utc": datetime.now(timezone.utc).isoformat(),
                "source_glb": str(SOURCE.relative_to(PROJECT_ROOT)),
                "source_sha256": EXPECTED_SOURCE_SHA256,
                "source_inventory": str(INVENTORY_PATH.relative_to(PROJECT_ROOT)),
                "canonical_source_actor_count": EXPECTED_TARGET_COUNT,
                "project_mesh": NEW_MESH_PATH,
                "project_mesh_dimensions_cm": mesh_dimensions,
                "target_height_cm": TARGET_HEIGHT_CM,
                "target_count": len(report_actors),
                "actors": report_actors,
                "error": "The Editor did not confirm saving the current level.",
                "map_changed": True,
                "map_saved": False,
            })
            raise RuntimeError("Lamp meshes were changed in memory, but the current level did not save")

        _write_report({
            "status": "swapped_and_saved",
            "map": EXPECTED_LEVEL,
            "created_utc": datetime.now(timezone.utc).isoformat(),
            "source_glb": str(SOURCE.relative_to(PROJECT_ROOT)),
            "source_sha256": EXPECTED_SOURCE_SHA256,
            "source_license": "CC0-1.0",
            "source_inventory": str(INVENTORY_PATH.relative_to(PROJECT_ROOT)),
            "canonical_source_actor_count": EXPECTED_TARGET_COUNT,
            "project_mesh": NEW_MESH_PATH,
            "project_mesh_dimensions_cm": mesh_dimensions,
            "target_height_cm": TARGET_HEIGHT_CM,
            "target_count": len(report_actors),
            "replacements_this_run": len(pending),
            "actors": report_actors,
            "excluded_buildings": [
                "GenBldg_DT_EastTower",
                "GenBldg_GrandTower_Sky1",
                "GenBldg_EastMain_Tower",
                "GenBldg_CivicTower_Sky2",
            ],
            "map_changed": bool(pending),
            "map_saved": True,
        })
        unreal.log_warning(
            f"Replaced {len(pending)} of {len(report_actors)} County GenLamp meshes; "
            f"map saved. Report: {REPORT_PATH}"
        )
    finally:
        if newly_pinned:
            unreal.WorldPartitionBlueprintLibrary.unpin_actors(newly_pinned)


main()
