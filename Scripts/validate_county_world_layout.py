#!/usr/bin/env python3
"""Validate the source-controlled Enterprise County layout before editor generation."""

from __future__ import annotations

import json
import math
import sys
from pathlib import Path
from typing import Any


ROOT = Path(__file__).resolve().parents[1]
DEFAULT_LAYOUT = ROOT / "Config/CountyWorld/county_layout_v1.json"


def load_layout(path: Path = DEFAULT_LAYOUT) -> dict[str, Any]:
    with path.open(encoding="utf-8") as layout_file:
        return json.load(layout_file)


def _point_in_bounds(point: list[float], bounds: dict[str, float]) -> bool:
    return (
        bounds["min_x"] <= point[0] <= bounds["max_x"]
        and bounds["min_y"] <= point[1] <= bounds["max_y"]
    )


def _polygon_area(points: list[list[float]]) -> float:
    return abs(
        sum(
            points[index][0] * points[(index + 1) % len(points)][1]
            - points[(index + 1) % len(points)][0] * points[index][1]
            for index in range(len(points))
        )
        / 2.0
    )


def _orientation(a: list[float], b: list[float], c: list[float]) -> float:
    return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])


def _proper_segments_intersect(
    a: list[float], b: list[float], c: list[float], d: list[float]
) -> bool:
    epsilon = 1e-8
    ab_c = _orientation(a, b, c)
    ab_d = _orientation(a, b, d)
    cd_a = _orientation(c, d, a)
    cd_b = _orientation(c, d, b)
    return ab_c * ab_d < -epsilon and cd_a * cd_b < -epsilon


def _point_strictly_inside_polygon(point: list[float], polygon: list[list[float]]) -> bool:
    inside = False
    x, y = point
    for index, start in enumerate(polygon):
        end = polygon[(index + 1) % len(polygon)]
        if (start[1] > y) != (end[1] > y):
            crossing_x = (end[0] - start[0]) * (y - start[1]) / (end[1] - start[1]) + start[0]
            if crossing_x > x:
                inside = not inside
    return inside


def _polygons_overlap_in_area(a: list[list[float]], b: list[list[float]]) -> bool:
    for index, start_a in enumerate(a):
        end_a = a[(index + 1) % len(a)]
        for other_index, start_b in enumerate(b):
            end_b = b[(other_index + 1) % len(b)]
            if _proper_segments_intersect(start_a, end_a, start_b, end_b):
                return True
    return any(_point_strictly_inside_polygon(point, b) for point in a) or any(
        _point_strictly_inside_polygon(point, a) for point in b
    )


def validate_layout(layout: dict[str, Any]) -> list[str]:
    errors: list[str] = []
    world = layout.get("world", {})
    bounds = world.get("bounds_local_m", {})
    if layout.get("schema_version") != 1:
        errors.append("schema_version must be 1")
    if layout.get("units") != "meters":
        errors.append("units must be meters")
    if world.get("width_m") != 5000 or world.get("length_m") != 5000:
        errors.append("initial county footprint must be 5,000 m by 5,000 m")
    if bounds != {"min_x": -2486, "max_x": 2514, "min_y": -2590, "max_y": 2410}:
        errors.append("local world bounds must describe the 5 km footprint centered near the map origin")
    if world.get("center_local_m") != [14, -90]:
        errors.append("world center must remain near the existing sandbox map origin")

    districts = layout.get("districts", [])
    district_ids = [district.get("district_id") for district in districts]
    if len(district_ids) != len(set(district_ids)):
        errors.append("district_id values must be unique")
    valid_districts: list[tuple[str, list[list[float]]]] = []
    for district in districts:
        polygon = district.get("boundary_local_m", [])
        if len(polygon) < 3 or _polygon_area(polygon) <= 1.0:
            errors.append(f"{district.get('district_id')} needs a non-degenerate boundary")
            continue
        if any(not _point_in_bounds(point, bounds) for point in polygon):
            errors.append(f"{district.get('district_id')} extends outside the county bounds")
        valid_districts.append((district.get("district_id", "<unnamed>"), polygon))
    for index, (district_id, polygon) in enumerate(valid_districts):
        for other_id, other_polygon in valid_districts[index + 1 :]:
            if _polygons_overlap_in_area(polygon, other_polygon):
                errors.append(f"{district_id} overlaps {other_id}")

    road_graph = layout.get("road_graph", {})
    nodes = road_graph.get("nodes", [])
    segments = road_graph.get("segments", [])
    node_by_id = {node.get("node_id"): node for node in nodes}
    segment_ids = [segment.get("road_id") for segment in segments]
    if len(node_by_id) != len(nodes):
        errors.append("road node IDs must be unique")
    if len(segment_ids) != len(set(segment_ids)):
        errors.append("road IDs must be unique")
    adjacency: dict[str, set[str]] = {node_id: set() for node_id in node_by_id}
    for segment in segments:
        road_id = segment.get("road_id", "<unnamed>")
        start_id = segment.get("start_node")
        end_id = segment.get("end_node")
        if start_id not in node_by_id or end_id not in node_by_id:
            errors.append(f"{road_id} references a missing endpoint node")
            continue
        if start_id == end_id:
            errors.append(f"{road_id} must connect two different nodes")
        adjacency[start_id].add(end_id)
        adjacency[end_id].add(start_id)
        if segment.get("lanes", 0) < 1 or segment.get("speed_limit_kph", 0) <= 0:
            errors.append(f"{road_id} needs positive lane count and speed limit")
        points = segment.get("points_local_m", [])
        if len(points) < 2:
            errors.append(f"{road_id} needs at least two centerline points")
            continue
        if points[0] != node_by_id[start_id].get("position_local_m"):
            errors.append(f"{road_id} first point must match its start node")
        if points[-1] != node_by_id[end_id].get("position_local_m"):
            errors.append(f"{road_id} last point must match its end node")
        if any(not _point_in_bounds(point, bounds) for point in points):
            errors.append(f"{road_id} leaves the playable county bounds")
        length = sum(
            math.dist(points[index], points[index + 1])
            for index in range(len(points) - 1)
        )
        if not math.isfinite(length) or length <= 0:
            errors.append(f"{road_id} has invalid centerline length")

    if node_by_id and adjacency:
        start = next(iter(adjacency))
        reached = {start}
        frontier = [start]
        while frontier:
            current = frontier.pop()
            for neighbor in adjacency[current] - reached:
                reached.add(neighbor)
                frontier.append(neighbor)
        if reached != set(adjacency):
            errors.append(f"road graph is disconnected at {sorted(set(adjacency) - reached)}")

    access_nodes = road_graph.get("highway_access_nodes", [])
    if len(set(access_nodes)) < 2 or any(node_id not in node_by_id for node_id in access_nodes):
        errors.append("road graph needs at least two distinct highway access nodes")
    elif any(node_by_id[node_id].get("kind") != "highway_interchange" for node_id in access_nodes):
        errors.append("highway access nodes must be tagged as highway_interchange")

    pois = layout.get("points_of_interest", [])
    poi_ids = [poi.get("poi_id") for poi in pois]
    if len(poi_ids) != len(set(poi_ids)):
        errors.append("POI IDs must be unique")
    for poi in pois:
        position = poi.get("local_position_m", [])
        if len(position) != 2 or not _point_in_bounds(position, bounds):
            errors.append(f"{poi.get('poi_id')} has an invalid or out-of-bounds location")

    anchor = layout.get("existing_anchor", {})
    if anchor.get("poi_id") not in poi_ids:
        errors.append("the existing spawn campus must also be registered as a POI")
    if anchor.get("local_position_m") != [0, 0]:
        errors.append("the county layout origin must remain at the existing spawn campus")

    return errors


def main() -> int:
    layout_path = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else DEFAULT_LAYOUT
    errors = validate_layout(load_layout(layout_path))
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    layout = load_layout(layout_path)
    print(
        "County layout source valid: "
        f"{layout['world']['width_m']} m × {layout['world']['length_m']} m, "
        f"{len(layout['districts'])} planned districts, "
        f"{len(layout['road_graph']['segments'])} planned road segments, "
        f"{len(layout['points_of_interest'])} POIs."
    )
    print("This validates layout data only; it does not generate or verify Unreal map content.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
