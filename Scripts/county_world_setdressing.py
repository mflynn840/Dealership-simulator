"""Deterministic, road-aware environment placement for Enterprise County."""

from __future__ import annotations

import math
import random
from dataclasses import dataclass
from typing import Iterable

from county_world_water import basins_from_layout


COUNTY_TREE_MESH_PATHS = tuple(
    f"/Game/County/Environment/Trees/Meshes/SM_CountyFabTree_{family}{index:02d}"
    for family in ("PineTree", "JuniperTree")
    for index in range(1, 6)
)


@dataclass(frozen=True)
class FoliageInstance:
    kind: str
    mesh_index: int
    x_m: float
    y_m: float
    yaw_degrees: float
    scale: float
    district_id: str


def _point_in_polygon(x: float, y: float, polygon: list[list[float]]) -> bool:
    inside = False
    previous = polygon[-1]
    for current in polygon:
        x1, y1 = previous
        x2, y2 = current
        if (y1 > y) != (y2 > y):
            crossing_x = x1 + (y - y1) * (x2 - x1) / (y2 - y1)
            if x < crossing_x:
                inside = not inside
        previous = current
    return inside


def _distance_to_segment(x: float, y: float, start: list[float], end: list[float]) -> float:
    sx, sy = start
    ex, ey = end
    dx, dy = ex - sx, ey - sy
    length_squared = dx * dx + dy * dy
    if length_squared <= 0.000001:
        return math.hypot(x - sx, y - sy)
    t = min(max(((x - sx) * dx + (y - sy) * dy) / length_squared, 0.0), 1.0)
    return math.hypot(x - (sx + t * dx), y - (sy + t * dy))


def _road_clearance(x: float, y: float, roads: Iterable[dict[str, object]]) -> float:
    nearest = math.inf
    for road in roads:
        points = road["points_local_m"]
        if not isinstance(points, list):
            continue
        for start, end in zip(points, points[1:]):
            nearest = min(nearest, _distance_to_segment(x, y, start, end))
            if nearest <= 3.0:
                return nearest
    return nearest


def _nearest_road_projection(
    x: float,
    y: float,
    roads: Iterable[dict[str, object]],
) -> tuple[float, float]:
    """Return the nearest point on any road centerline to a local-space point."""
    nearest: tuple[float, float] | None = None
    nearest_distance = math.inf
    for road in roads:
        points = road["points_local_m"]
        if not isinstance(points, list):
            continue
        for start, end in zip(points, points[1:]):
            sx, sy = start
            ex, ey = end
            dx, dy = ex - sx, ey - sy
            length_squared = dx * dx + dy * dy
            if length_squared <= 0.000001:
                projection = (float(sx), float(sy))
            else:
                t = min(max(((x - sx) * dx + (y - sy) * dy) / length_squared, 0.0), 1.0)
                projection = (sx + t * dx, sy + t * dy)
            distance = math.hypot(x - projection[0], y - projection[1])
            if distance < nearest_distance:
                nearest, nearest_distance = projection, distance
    if nearest is None:
        raise ValueError("cannot route a civic approach without road centerlines")
    return round(float(nearest[0]), 2), round(float(nearest[1]), 2)


def civic_approach_routes(layout: dict[str, object]) -> list[tuple[str, tuple[float, float], tuple[float, float]]]:
    """Connect each civic parking apron to the nearest road centerline."""
    roads = layout["road_graph"]["segments"]
    routes = []
    for poi in layout["points_of_interest"]:
        if poi["category"] != "civic":
            continue
        poi_x, poi_y = (float(value) for value in poi["local_position_m"])
        # The public facade and arrival apron both face south. Starting at the
        # apron edge prevents vegetation from growing through the driveway.
        start = (poi_x, poi_y - 28.75)
        end = _nearest_road_projection(*start, roads)
        routes.append((str(poi["poi_id"]), start, end))
    return routes


def prefab_approach_routes(
    layout: dict[str, object],
) -> list[tuple[str, tuple[float, float], tuple[float, float]]]:
    """Route each Fab lot from its buildable perimeter to the nearest road."""
    site_radius_m = {
        "county.commercial_center": 23.0,
        "county.gas_station": 20.0,
        "county.industrial_logistics": 35.0,
    }
    roads = layout["road_graph"]["segments"]
    routes = []
    for poi in layout["points_of_interest"]:
        poi_id = str(poi["poi_id"])
        if poi_id not in site_radius_m:
            continue
        x, y = (float(value) for value in poi["local_position_m"])
        end = _nearest_road_projection(x, y, roads)
        distance = math.dist((x, y), end)
        radius = site_radius_m[poi_id]
        if distance <= radius + 8.0:
            raise ValueError(
                f"prefab lot {poi_id} needs at least 8 m of driveway beyond its {radius:g} m shell"
            )
        start = (
            round(x + (end[0] - x) * radius / distance, 2),
            round(y + (end[1] - y) * radius / distance, 2),
        )
        routes.append((poi_id, start, end))
    return routes


def generate_foliage_plan(
    layout: dict[str, object],
    *,
    seed: int | None = None,
) -> list[FoliageInstance]:
    """Create stable tree and shrub sites inside districts and off road surfaces."""
    seed = int(layout.get("world", {}).get("generation_seed", 0)) if seed is None else seed
    rng = random.Random(seed)
    districts = layout["districts"]
    roads = layout["road_graph"]["segments"]
    building_sites = [
        tuple(float(value) for value in poi["local_position_m"])
        for poi in layout["points_of_interest"]
        if poi["category"] in {"civic", "commercial", "industrial"}
    ]
    result: list[FoliageInstance] = []

    # The protected north forest gets a connected, naturally varied canopy.
    for district in districts:
        district_id = str(district["district_id"])
        boundary = district["boundary_local_m"]
        district_type = str(district["type"])
        if district_type not in {"protected_natural", "residential", "agricultural", "commercial"}:
            continue
        if district_type == "protected_natural":
            spacing, probability, clearance, tree_scale = 22.0, 0.50, 15.0, (0.82, 1.20)
        elif district_type == "residential":
            spacing, probability, clearance, tree_scale = 38.0, 0.22, 20.0, (0.78, 1.12)
        elif district_type == "commercial":
            spacing, probability, clearance, tree_scale = 25.0, 0.42, 18.0, (0.82, 1.08)
        else:
            # Keep field interiors open and place trees as rural hedgerows.
            spacing, probability, clearance, tree_scale = 58.0, 0.07, 24.0, (0.80, 1.05)

        min_x = math.floor(min(point[0] for point in boundary) / spacing) * spacing
        max_x = math.ceil(max(point[0] for point in boundary) / spacing) * spacing
        min_y = math.floor(min(point[1] for point in boundary) / spacing) * spacing
        max_y = math.ceil(max(point[1] for point in boundary) / spacing) * spacing
        y = min_y
        row = 0
        while y <= max_y:
            x = min_x
            while x <= max_x:
                candidate_x = x + rng.uniform(-spacing * 0.24, spacing * 0.24)
                candidate_y = y + rng.uniform(-spacing * 0.24, spacing * 0.24)
                if (
                    _point_in_polygon(candidate_x, candidate_y, boundary)
                    and rng.random() <= probability
                    and _road_clearance(candidate_x, candidate_y, roads) >= clearance + 0.25
                    and all(
                        math.hypot(candidate_x - site_x, candidate_y - site_y) >= 38.0
                        for site_x, site_y in building_sites
                    )
                ):
                    result.append(
                        FoliageInstance(
                            "tree",
                            rng.randrange(10),
                            round(candidate_x, 2),
                            round(candidate_y, 2),
                            round(rng.uniform(0.0, 360.0), 2),
                            round(rng.uniform(*tree_scale), 3),
                            district_id,
                        )
                    )
                x += spacing
            y += spacing
            row += 1

    # Fab's single-file grass GLB supplies visible natural ground cover. The
    # world still uses a terrain material underneath to avoid bare patches.
    for district in districts:
        district_id = str(district["district_id"])
        district_type = str(district["type"])
        if district_type not in {"protected_natural", "residential", "agricultural", "commercial"}:
            continue
        boundary = district["boundary_local_m"]
        spacing = {
            "protected_natural": 9.0,
            "residential": 10.0,
            "agricultural": 14.0,
            "commercial": 7.0,
        }[district_type]
        probability = {
            "protected_natural": 0.48,
            "residential": 0.34,
            "agricultural": 0.20,
            "commercial": 0.20,
        }[district_type]
        min_x = math.floor(min(point[0] for point in boundary) / spacing) * spacing
        max_x = math.ceil(max(point[0] for point in boundary) / spacing) * spacing
        min_y = math.floor(min(point[1] for point in boundary) / spacing) * spacing
        max_y = math.ceil(max(point[1] for point in boundary) / spacing) * spacing
        y = min_y
        while y <= max_y:
            x = min_x
            while x <= max_x:
                candidate_x = x + rng.uniform(-spacing * 0.3, spacing * 0.3)
                candidate_y = y + rng.uniform(-spacing * 0.3, spacing * 0.3)
                if (
                    _point_in_polygon(candidate_x, candidate_y, boundary)
                    and rng.random() <= probability
                    and _road_clearance(candidate_x, candidate_y, roads) >= 7.25
                    and all(
                        math.hypot(candidate_x - site_x, candidate_y - site_y) >= 24.0
                        for site_x, site_y in building_sites
                    )
                ):
                    result.append(
                        FoliageInstance(
                            "grass",
                            0,
                            round(candidate_x, 2),
                            round(candidate_y, 2),
                            round(rng.uniform(0.0, 360.0), 2),
                            round(rng.uniform(0.72, 1.05), 3),
                            district_id,
                        )
                    )
                x += spacing
            y += spacing

    # Flowering low shrubs dress public-space transitions without blocking routes.
    downtown = next(
        district for district in districts if district["district_id"] == "county.downtown_civic"
    )
    civic_boundary = downtown["boundary_local_m"]
    civic_pois = [
        poi["local_position_m"]
        for poi in layout["points_of_interest"]
        if poi["category"] == "civic"
    ]
    civic_box = (
        min(point[0] for point in civic_boundary),
        max(point[0] for point in civic_boundary),
        min(point[1] for point in civic_boundary),
        max(point[1] for point in civic_boundary),
    )
    for _ in range(160):
        for _attempt in range(50):
            x = rng.uniform(civic_box[0], civic_box[1])
            y = rng.uniform(civic_box[2], civic_box[3])
            if (
                _point_in_polygon(x, y, civic_boundary)
                and _road_clearance(x, y, roads) >= 14.25
                and all(math.hypot(x - px, y - py) > 28.0 for px, py in civic_pois)
            ):
                result.append(
                    FoliageInstance(
                        "shrub",
                        rng.choice((2, 3, 4)),
                        round(x, 2),
                        round(y, 2),
                        round(rng.uniform(0.0, 360.0), 2),
                        round(rng.uniform(0.9, 1.28), 3),
                        "county.downtown_civic",
                    )
                )
                break

    # Install landscape beds and street trees around the dealership and market,
    # outside their building shells and vehicle access clearances.
    prefab_pois = [
        poi
        for poi in layout["points_of_interest"]
        if poi["poi_id"] in {"county.commercial_center", "county.gas_station"}
    ]
    approach_routes = prefab_approach_routes(layout)
    for poi_index, poi in enumerate(prefab_pois):
        px, py = (float(value) for value in poi["local_position_m"])
        poi_id = str(poi["poi_id"])
        for shrub_index in range(36):
            for _attempt in range(48):
                angle = rng.uniform(0.0, math.tau)
                radius = rng.uniform(25.0, 46.0)
                x, y = px + math.cos(angle) * radius, py + math.sin(angle) * radius
                if _road_clearance(x, y, roads) < 14.25:
                    continue
                if any(
                    _distance_to_segment(x, y, list(start), list(end)) < 9.0
                    for route_id, start, end in approach_routes
                    if route_id == poi_id
                ):
                    continue
                result.append(
                    FoliageInstance(
                        "shrub",
                        rng.choice((2, 3, 4)),
                        round(x, 2),
                        round(y, 2),
                        round(rng.uniform(0.0, 360.0), 2),
                        round(rng.uniform(0.86, 1.18), 3),
                        "county.commercial_corridor",
                    )
                )
                break

    approaches = civic_approach_routes(layout) + approach_routes
    result = [
        instance
        for instance in result
        if all(
            _distance_to_segment(
                instance.x_m,
                instance.y_m,
                [start[0], start[1]],
                [end[0], end[1]],
            )
            >= 9.0
            for _, start, end in approaches
        )
    ]

    basins = basins_from_layout(layout)
    for basin in basins:
        for index in range(40):
            # Leave the east landing route clear and leave breaks between groups.
            if index % 5 in (0, 1):
                continue
            angle = math.tau * index / 40
            sx, sy = basin.shore_xy_m(angle)
            x = basin.center_m[0] + sx * 1.14
            y = basin.center_m[1] + sy * 1.14
            if _road_clearance(x, y, roads) < 18.0:
                continue
            district = next(
                (d["district_id"] for d in districts if _point_in_polygon(x, y, d["boundary_local_m"])),
                None,
            )
            if district:
                result.append(FoliageInstance("shrub", index % 3 + 2, x, y, math.degrees(angle),
                                              1.0 + 0.08 * (index % 4), district))
    return [
        item for item in result
        if all(basin.shore_distance(item.x_m, item.y_m) > 1.10 for basin in basins)
    ]


def tree_orientation_and_base(
    lower: tuple[float, float, float],
    upper: tuple[float, float, float],
) -> tuple[float, float, float]:
    """Return pitch, roll and the lowest rotated vertex bound before scaling.

    Only swing a mesh upright when its dominant axis is horizontal and its
    pivot clearly lies toward one end of that axis. Leave broad or ambiguous
    crowns alone.
    """
    width, depth, height = (high - low for low, high in zip(lower, upper))
    if width > 1.5 * max(depth, height):
        center_x = (lower[0] + upper[0]) / 2.0
        if abs(center_x) > 0.25 * width:
            return (90.0, 0.0, lower[0]) if center_x > 0.0 else (-90.0, 0.0, -upper[0])
    if depth > 1.5 * max(width, height):
        center_y = (lower[1] + upper[1]) / 2.0
        if abs(center_y) > 0.25 * depth:
            return (0.0, -90.0, lower[1]) if center_y > 0.0 else (0.0, 90.0, -upper[1])
    return 0.0, 0.0, lower[2]
