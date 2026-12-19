"""Shared editor-only utilities for map-owned HISM foliage clusters."""

from __future__ import annotations

import math
from collections import defaultdict
from typing import Callable

import unreal  # type: ignore[import-not-found]


def spawn_hism_clusters(
    actor_subsystem: unreal.EditorActorSubsystem,
    mesh: unreal.StaticMesh,
    transforms: list[unreal.Transform],
    name: str,
    min_cull: int,
    max_cull: int,
    *,
    anchor_cm: tuple[float, float, float],
    core: object,
    height_at_world_cm: Callable[[object, float, float], float],
    cell_size_cm: float = 50_000.0,
    material: unreal.MaterialInterface | None = None,
    extra_tags: tuple[str, ...] = (),
    casts_shadow: bool | None = None,
) -> int:
    """Persist local-space HISM actors whose extents fit manageable world cells."""
    subobject_subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    if casts_shadow is None:
        casts_shadow = name.startswith(("FT_CountyTree_", "CountyTree_"))
    groups: dict[tuple[int, int], list[unreal.Transform]] = defaultdict(list)
    actor_centres: dict[tuple[int, int], tuple[float, float, float]] = {}
    for transform in transforms:
        world_position = transform.translation
        local_x = world_position.x - anchor_cm[0]
        local_y = world_position.y - anchor_cm[1]
        cell = (math.floor(local_x / cell_size_cm), math.floor(local_y / cell_size_cm))
        centre_x = anchor_cm[0] + (cell[0] + 0.5) * cell_size_cm
        centre_y = anchor_cm[1] + (cell[1] + 0.5) * cell_size_cm
        centre_z = height_at_world_cm(core, centre_x, centre_y)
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
        tags = {str(value) for value in actor.get_editor_property("tags")}
        tags.update(("CountyWorldDecorV1", "CountyWorldHISM", f"CountyWorldFeature_{label}"))
        tags.update(extra_tags)
        actor.set_editor_property("tags", [unreal.Name(value) for value in sorted(tags)])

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
