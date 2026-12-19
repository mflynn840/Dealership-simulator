"""Deterministic, road-aware forest and town greenery for the County map."""

from __future__ import annotations

import math
import random
from dataclasses import dataclass

from county_world_setdressing import (
    _distance_to_segment,
    _point_in_polygon,
    _road_clearance,
    civic_approach_routes,
    prefab_approach_routes,
)
from county_world_water import basins_from_layout


TREE_VARIANTS_PER_CELL = 8
TREE_VARIANT_COUNT = 28
TREE_CELL_SIZE_M = 500.0


@dataclass(frozen=True)
class ForestPlacement:
    kind: str
    mesh_index: int
    x_m: float
    y_m: float
    yaw_degrees: float
    scale: float
    district_id: str


def _near_route(x: float, y: float, routes: list[tuple[str, tuple[float, float], tuple[float, float]]], clearance: float) -> bool:
    return any(
        _distance_to_segment(x, y, list(start), list(end)) < clearance
        for _, start, end in routes
    )


def _random_yaw(rng: random.Random) -> float:
    # Round to hundredths while keeping the normalized rotator below 360 degrees.
    return min(round(rng.random() * 360.0, 2), 359.99)


def _inside_vegetation_exclusion(layout: dict[str, object], x: float, y: float) -> bool:
    for poi in layout["points_of_interest"]:
        half_extents = poi.get("vegetation_exclusion_half_extents_m")
        if not half_extents:
            continue
        center_x, center_y = (float(value) for value in poi["local_position_m"])
        half_x, half_y = (float(value) for value in half_extents)
        if abs(x - center_x) <= half_x and abs(y - center_y) <= half_y:
            return True
    return False


def _sample_district(
    layout: dict[str, object],
    *,
    seed: int,
    kind: str,
) -> list[ForestPlacement]:
    rng = random.Random(seed)
    districts = layout["districts"]
    roads = layout["road_graph"]["segments"]
    pois = layout["points_of_interest"]
    basins = basins_from_layout(layout)
    building_sites = [
        tuple(float(value) for value in poi["local_position_m"])
        for poi in pois
        if poi["category"] in {"civic", "commercial", "industrial"}
        and not poi.get("vegetation_exclusion_half_extents_m")
    ]
    routes = civic_approach_routes(layout) + prefab_approach_routes(layout)
    result: list[ForestPlacement] = []

    for district in districts:
        district_id = str(district["district_id"])
        district_type = str(district["type"])
        boundary = district["boundary_local_m"]

        if kind == "tree":
            settings = {
                "protected_natural": (9.5, 0.82, 25.0, 34.0, 12.0),
                "residential": (13.0, 0.70, 20.0, 31.0, 10.0),
                "commercial": (17.0, 0.56, 19.0, 30.0, 10.0),
                "agricultural": (30.0, 0.20, 24.0, 36.0, 12.0),
                "undeveloped_rural": (25.0, 0.32, 25.0, 36.0, 12.0),
                "government_public": (11.0, 0.50, 13.0, 27.0, 10.0),
            }
            if district_type not in settings:
                continue
            spacing, probability, road_margin, building_margin, route_margin = settings[district_type]
            if district_id == "county.training_vehicle_campus":
                # Preserve the active vehicle practice area around its spawn campus.
                candidate_sites = [*building_sites, (0.0, 0.0)]
                building_margin = max(building_margin, 70.0)
            else:
                candidate_sites = building_sites if district_type in {"commercial", "government_public"} else []
            local = _sample_grid(rng, boundary, spacing, probability, candidate_sites, building_margin,
                                 roads, road_margin, routes, route_margin, basins, 1.12)
            for x, y in local:
                cell_x = math.floor(x / TREE_CELL_SIZE_M)
                cell_y = math.floor(y / TREE_CELL_SIZE_M)
                palette_start = (cell_x * 7 + cell_y * 11) % TREE_VARIANT_COUNT
                mesh_index = (palette_start + rng.randrange(TREE_VARIANTS_PER_CELL)) % TREE_VARIANT_COUNT
                result.append(ForestPlacement(
                    "tree", mesh_index, x, y,
                    _random_yaw(rng), round(rng.uniform(0.68, 1.08), 3), district_id,
                ))
        elif kind == "grass":
            settings = {
                "protected_natural": (3.5, 0.80, 8.0, 10.0, 7.5),
                "residential": (3.8, 0.72, 7.5, 9.0, 7.5),
                "commercial": (4.0, 0.60, 7.5, 13.0, 8.0),
                "agricultural": (8.0, 0.48, 8.0, 8.0, 7.5),
                "undeveloped_rural": (7.0, 0.40, 9.0, 8.0, 8.0),
                "government_public": (3.2, 0.75, 7.5, 22.0, 9.0),
            }
            if district_type not in settings:
                continue
            spacing, probability, road_margin, building_margin, route_margin = settings[district_type]
            if district_id == "county.training_vehicle_campus":
                candidate_sites = [*building_sites, (0.0, 0.0)]
                building_margin = max(building_margin, 52.0)
            else:
                candidate_sites = building_sites if district_type in {"commercial", "government_public"} else []
            local = _sample_grid(rng, boundary, spacing, probability, candidate_sites, building_margin,
                                 roads, road_margin, routes, route_margin, basins, 1.035)
            for x, y in local:
                result.append(ForestPlacement(
                    "grass", rng.randrange(3), x, y,
                    _random_yaw(rng), round(rng.uniform(0.58, 0.92), 3), district_id,
                ))
        elif kind == "bush":
            settings = {
                "protected_natural": (15.0, 0.40, 12.0, 28.0, 12.0),
                "residential": (15.0, 0.35, 12.0, 25.0, 10.0),
                "commercial": (10.0, 0.50, 10.0, 20.0, 10.0),
                "agricultural": (28.0, 0.08, 24.0, 36.0, 12.0),
                "undeveloped_rural": (26.0, 0.15, 24.0, 36.0, 12.0),
                "government_public": (8.5, 0.22, 10.0, 24.0, 9.0),
            }
            if district_type not in settings:
                continue
            spacing, probability, road_margin, building_margin, route_margin = settings[district_type]
            if district_id == "county.training_vehicle_campus":
                candidate_sites = [*building_sites, (0.0, 0.0)]
                building_margin = max(building_margin, 66.0)
            else:
                candidate_sites = building_sites if district_type in {"commercial", "government_public"} else []
            local = _sample_grid(rng, boundary, spacing, probability, candidate_sites, building_margin,
                                 roads, road_margin, routes, route_margin, basins, 1.04)
            for x, y in local:
                result.append(ForestPlacement(
                    "bush", rng.randrange(3), x, y,
                    _random_yaw(rng), round(rng.uniform(0.56, 0.92), 3), district_id,
                ))
        elif kind == "rock":
            if district_type not in {"protected_natural", "agricultural", "undeveloped_rural"}:
                continue
            probability = 0.40 if district_type == "protected_natural" else 0.18
            local = _sample_grid(rng, boundary, 36.0, probability, building_sites, 45.0,
                                 roads, 25.0, routes, 16.0, basins, 1.13)
            for x, y in local:
                # Favor edges and sloped woodland shoulders; rocks stay low and non-colliding.
                result.append(ForestPlacement(
                    "rock", rng.randrange(3), x, y,
                    _random_yaw(rng), round(rng.uniform(0.45, 1.05), 3), district_id,
                ))
    return result


def _sample_grid(
    rng: random.Random,
    boundary: list[list[float]],
    spacing: float,
    probability: float,
    building_sites: list[tuple[float, float]],
    building_clearance: float,
    roads: list[dict[str, object]],
    road_clearance: float,
    routes: list[tuple[str, tuple[float, float], tuple[float, float]]],
    route_clearance: float,
    basins: tuple[object, ...],
    shore_clearance: float,
) -> list[tuple[float, float]]:
    min_x = math.floor(min(point[0] for point in boundary) / spacing) * spacing
    max_x = math.ceil(max(point[0] for point in boundary) / spacing) * spacing
    min_y = math.floor(min(point[1] for point in boundary) / spacing) * spacing
    max_y = math.ceil(max(point[1] for point in boundary) / spacing) * spacing
    result = []
    y = min_y
    while y <= max_y:
        x = min_x
        while x <= max_x:
            candidate_x = x + rng.uniform(-spacing * 0.28, spacing * 0.28)
            candidate_y = y + rng.uniform(-spacing * 0.28, spacing * 0.28)
            if (
                _point_in_polygon(candidate_x, candidate_y, boundary)
                and rng.random() <= probability
                and _road_clearance(candidate_x, candidate_y, roads) >= road_clearance
                and all(
                    math.hypot(candidate_x - site_x, candidate_y - site_y) >= building_clearance
                    for site_x, site_y in building_sites
                )
                and not _near_route(candidate_x, candidate_y, routes, route_clearance)
                and all(basin.shore_distance(candidate_x, candidate_y) >= shore_clearance for basin in basins)
            ):
                result.append((candidate_x, candidate_y))
            x += spacing
        y += spacing
    return result


def generate_forest_expansion_plan(
    layout: dict[str, object], *, seed: int | None = None
) -> dict[str, list[ForestPlacement]]:
    """Return reproducible woodland and town greenery outside authored clearings."""
    base_seed = int(layout.get("world", {}).get("generation_seed", 0)) if seed is None else int(seed)
    return {
        kind: [
            placement
            for placement in _sample_district(layout, seed=base_seed + offset, kind=kind)
            if not _inside_vegetation_exclusion(layout, placement.x_m, placement.y_m)
        ]
        for kind, offset in (("tree", 101), ("grass", 211), ("bush", 251), ("rock", 307))
    }
