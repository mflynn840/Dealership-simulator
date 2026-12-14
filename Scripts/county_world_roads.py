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


@dataclass(frozen=True)
class RoadSurfacePiece:
    road_id: str
    road_name: str
    piece_index: int
    world_start_cm: tuple[float, float, float]
    yaw_degrees: float
    pitch_degrees: float
    scale: tuple[float, float, float]
    width_m: float

    @property
    def actor_label(self) -> str:
        return f"RoadV1_{self.road_id.replace('.', '_')}_{self.piece_index:02d}"


def road_layout_digest(segments: Iterable[dict[str, object]]) -> str:
    payload = json.dumps(list(segments), sort_keys=True, separators=(",", ":"))
    return hashlib.sha256(payload.encode("utf-8")).hexdigest()[:16]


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
) -> list[RoadSurfacePiece]:
    """Map each road centerline edge to one scaled, terrain-aligned track slab."""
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
        for index, (point_a, point_b) in enumerate(zip(points, points[1:])):
            start = _world_position(point_a, sample_height_cm, anchor_cm)
            end = _world_position(point_b, sample_height_cm, anchor_cm)
            dx, dy, dz = (end[i] - start[i] for i in range(3))
            horizontal_length = math.hypot(dx, dy)
            length = math.hypot(horizontal_length, dz)
            if length <= 1.0:
                raise ValueError(f"road {road_id} has a zero-length centerline edge at {index}")
            result.append(
                RoadSurfacePiece(
                    road_id=road_id,
                    road_name=str(road["name"]),
                    piece_index=index,
                    world_start_cm=start,
                    yaw_degrees=math.degrees(math.atan2(dy, dx)),
                    pitch_degrees=math.degrees(math.atan2(dz, horizontal_length)),
                    scale=(
                        length / ROAD_MESH_LENGTH_CM,
                        width_m * 100.0 / ROAD_MESH_WIDTH_CM,
                        SURFACE_THICKNESS_SCALE,
                    ),
                    width_m=width_m,
                )
            )
    labels = [piece.actor_label for piece in result]
    if len(labels) != len(set(labels)):
        raise ValueError("road surface actor labels are not unique")
    return result

