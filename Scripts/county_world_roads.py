"""Road-surface blockout geometry derived from the county road graph."""

from __future__ import annotations

import hashlib
import json
import math
from dataclasses import dataclass
from typing import Callable, Iterable


ROAD_MESH_LENGTH_CM = 1_000.0
ROAD_MESH_WIDTH_CM = 995.2836303710938
ROAD_MESH_THICKNESS_CM = 24.63434600830078
ROAD_MESH_ASSET = "/Game/VehicleTemplate/Meshes/SM_Track_10M.SM_Track_10M"
ROAD_MATERIAL_ASSET = "/Game/SM_Roads_05/Materials/Roads_05/MT00036-Asphalt/MI_MT00036_Asphalt.MI_MT00036_Asphalt"
ROAD_WIDTH_METERS = {
    "highway": 16.0,
    "major_arterial": 14.0,
    "collector": 10.0,
    "rural": 8.0,
    "industrial": 10.0,
}
WORLD_ANCHOR_CM = (-1_420.0, 9_021.0, 568.0)
SURFACE_CLEARANCE_CM = 1.5
SURFACE_THICKNESS_SCALE = 0.1
MAX_ROAD_PIECE_LENGTH_CM = 1_500.0


@dataclass(frozen=True)
class RoadSurfacePiece:
    road_id: str
    road_name: str
    piece_index: int
    world_center_cm: tuple[float, float, float]
    yaw_degrees: float
    pitch_degrees: float
    roll_degrees: float
    scale: tuple[float, float, float]
    width_m: float

    @property
    def actor_label(self) -> str:
        return f"RoadV1_{self.road_id.replace('.', '_')}_{self.piece_index:02d}"


def road_layout_digest(segments: Iterable[dict[str, object]]) -> str:
    payload = json.dumps(list(segments), sort_keys=True, separators=(",", ":"))
    return hashlib.sha256(payload.encode("utf-8")).hexdigest()[:16]


def index_existing_road_actors(actors: Iterable[object]) -> dict[str, object]:
    """Index generated road actors without hiding duplicate labels.

    A duplicate usually means a previous editor pass left a second actor set in
    the World Partition. Silently keeping the last actor makes the next import
    nondeterministic and can preserve the incorrectly rotated copy.
    """
    result: dict[str, object] = {}
    duplicates: set[str] = set()
    for actor in actors:
        label = str(actor.get_actor_label())
        if not label.startswith("RoadV1_"):
            continue
        if label in result:
            duplicates.add(label)
        else:
            result[label] = actor
    if duplicates:
        examples = ", ".join(sorted(duplicates)[:12])
        raise ValueError(
            f"duplicate generated road actor labels ({len(duplicates)}): {examples}; "
            "remove the stale set before regenerating"
        )
    return result


def _world_position(
    local_xy_m: Iterable[float],
    sample_height_cm: Callable[[float, float], float],
    anchor_cm: tuple[float, float, float],
) -> tuple[float, float, float]:
    local_x_m, local_y_m = local_xy_m
    world_x_cm = anchor_cm[0] + float(local_x_m) * 100.0
    world_y_cm = anchor_cm[1] + float(local_y_m) * 100.0
    ground_z_cm = float(sample_height_cm(world_x_cm, world_y_cm))
    return world_x_cm, world_y_cm, ground_z_cm + SURFACE_CLEARANCE_CM


def build_road_surface_pieces(
    segments: Iterable[dict[str, object]],
    sample_height_cm: Callable[[float, float], float],
    anchor_cm: tuple[float, float, float] = WORLD_ANCHOR_CM,
    exclude_spawn_radius_cm: float = 0.0,
) -> list[RoadSurfacePiece]:
    """Map each road centerline edge to one scaled, terrain-aligned track slab."""
    if exclude_spawn_radius_cm < 0.0:
        raise ValueError("spawn surface exclusion radius must be non-negative")
    result: list[RoadSurfacePiece] = []
    seen_ids: set[str] = set()
    for road in segments:
        road_id = str(road["road_id"])
        if road_id in seen_ids:
            raise ValueError(f"duplicate road id: {road_id}")
        seen_ids.add(road_id)
        road_class = str(road["class"])
        if road_class not in ROAD_WIDTH_METERS:
            raise ValueError(f"unsupported road class {road_class!r} for {road_id}")
        points = road["points_local_m"]
        if not isinstance(points, list) or len(points) < 2:
            raise ValueError(f"road {road_id} needs at least two centerline points")

        width_m = ROAD_WIDTH_METERS[road_class]
        piece_index = 0
        for edge_index, (point_a, point_b) in enumerate(zip(points, points[1:])):
            ax, ay = (float(value) for value in point_a)
            bx, by = (float(value) for value in point_b)
            world_ax = anchor_cm[0] + ax * 100.0
            world_ay = anchor_cm[1] + ay * 100.0
            world_bx = anchor_cm[0] + bx * 100.0
            world_by = anchor_cm[1] + by * 100.0
            horizontal_edge_length = math.hypot(world_bx - world_ax, world_by - world_ay)
            if horizontal_edge_length <= 1.0:
                raise ValueError(f"road {road_id} has a zero-length centerline edge at {edge_index}")
            subpiece_count = max(1, math.ceil(horizontal_edge_length / MAX_ROAD_PIECE_LENGTH_CM))
            for subpiece in range(subpiece_count):
                t0 = subpiece / subpiece_count
                t1 = (subpiece + 1) / subpiece_count
                point0 = (ax + (bx - ax) * t0, ay + (by - ay) * t0)
                point1 = (ax + (bx - ax) * t1, ay + (by - ay) * t1)
                midpoint_x = anchor_cm[0] + (point0[0] + point1[0]) * 50.0
                midpoint_y = anchor_cm[1] + (point0[1] + point1[1]) * 50.0
                if math.hypot(midpoint_x - anchor_cm[0], midpoint_y - anchor_cm[1]) < exclude_spawn_radius_cm:
                    piece_index += 1
                    continue
                start = _world_position(point0, sample_height_cm, anchor_cm)
                end = _world_position(point1, sample_height_cm, anchor_cm)
                dx, dy, dz = (end[i] - start[i] for i in range(3))
                horizontal_length = math.hypot(dx, dy)
                length = math.hypot(horizontal_length, dz)
                if length <= 1.0:
                    raise ValueError(f"road {road_id} has a zero-length centerline edge at {edge_index}")
                center_z = (start[2] + end[2]) * 0.5 - ROAD_MESH_THICKNESS_CM * SURFACE_THICKNESS_SCALE * 0.5
                center_x = (start[0] + end[0]) * 0.5
                center_y = (start[1] + end[1]) * 0.5
                center_ground_z = float(sample_height_cm(center_x, center_y))
                center_z = center_ground_z + SURFACE_CLEARANCE_CM - ROAD_MESH_THICKNESS_CM * SURFACE_THICKNESS_SCALE * 0.5
                half_width_cm = width_m * 50.0
                cross_x = -dy / horizontal_length
                cross_y = dx / horizontal_length
                left_ground_z = float(
                    sample_height_cm(center_x - cross_x * half_width_cm, center_y - cross_y * half_width_cm)
                )
                right_ground_z = float(
                    sample_height_cm(center_x + cross_x * half_width_cm, center_y + cross_y * half_width_cm)
                )
                roll = math.degrees(math.atan2(right_ground_z - left_ground_z, width_m * 100.0))
                center = (center_x, center_y, center_z)
                result.append(
                    RoadSurfacePiece(
                        road_id=road_id,
                        road_name=str(road["name"]),
                        piece_index=piece_index,
                        world_center_cm=center,
                        yaw_degrees=math.degrees(math.atan2(dy, dx)),
                        pitch_degrees=math.degrees(math.atan2(dz, horizontal_length)),
                        roll_degrees=roll,
                        scale=(
                            (length + 1.0) / ROAD_MESH_LENGTH_CM,
                            width_m * 100.0 / ROAD_MESH_WIDTH_CM,
                            SURFACE_THICKNESS_SCALE,
                        ),
                        width_m=width_m,
                    )
                )
                piece_index += 1
    labels = [piece.actor_label for piece in result]
    if len(labels) != len(set(labels)):
        raise ValueError("road surface actor labels are not unique")
    return result

