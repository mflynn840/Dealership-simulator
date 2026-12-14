#!/usr/bin/env python3
"""Render the campus-centered layout source as a reviewable SVG plan."""

from __future__ import annotations

import html
from pathlib import Path
from typing import Any

from validate_county_world_layout import DEFAULT_LAYOUT, load_layout


ROOT = Path(__file__).resolve().parents[1]
DEFAULT_OUTPUT = ROOT / "Docs/plan/county_layout_v1.svg"

CANVAS_WIDTH = 1480
CANVAS_HEIGHT = 1400
MAP_LEFT = 180
MAP_TOP = 190
MAP_SIZE = 1000
LEGEND_LEFT = 1210
COLORS = {
    "government_public": ("#d5a84b", "#78511a"),
    "commercial": ("#e38b55", "#9a4c28"),
    "residential": ("#86a96e", "#486c3b"),
    "industrial": ("#989da3", "#50565d"),
    "agricultural": ("#d8c776", "#86722d"),
    "protected_natural": ("#719985", "#365d4e"),
    "undeveloped_rural": ("#b6b2a1", "#6c695f"),
}
ROAD_COLORS = {
    "highway": "#30343b",
    "major_arterial": "#b44e3e",
    "collector": "#d17a44",
    "industrial": "#765e54",
    "rural": "#7f6b4c",
}
DISTRICT_LABEL_POSITIONS = {
    "county.training_vehicle_campus": [-200, -170],
    "county.downtown_civic": [-250, 400],
    "county.commercial_corridor": [1000, 650],
    "county.southeast_industrial": [1500, -240],
}
DISTRICT_LABELS = {
    "county.training_vehicle_campus": "Training Campus",
    "county.downtown_civic": "Civic District",
    "county.commercial_corridor": "Commercial",
    "county.southeast_industrial": "Industry",
}


def _svg_point(point: list[float], bounds: dict[str, float]) -> tuple[float, float]:
    x = MAP_LEFT + (point[0] - bounds["min_x"]) / (bounds["max_x"] - bounds["min_x"]) * MAP_SIZE
    y = MAP_TOP + (bounds["max_y"] - point[1]) / (bounds["max_y"] - bounds["min_y"]) * MAP_SIZE
    return x, y


def _line(points: list[list[float]], bounds: dict[str, float]) -> str:
    return " ".join(f"{x:.1f},{y:.1f}" for x, y in (_svg_point(point, bounds) for point in points))


def _polygon_label_point(points: list[list[float]], bounds: dict[str, float]) -> tuple[float, float]:
    return _svg_point(
        [sum(point[0] for point in points) / len(points), sum(point[1] for point in points) / len(points)],
        bounds,
    )


def _text(x: float, y: float, value: str, css: str = "label", anchor: str = "middle") -> str:
    return (
        f'<text x="{x:.1f}" y="{y:.1f}" class="{css}" text-anchor="{anchor}">'
        f"{html.escape(value)}</text>"
    )


def render_svg(layout: dict[str, Any]) -> str:
    bounds = layout["world"]["bounds_local_m"]
    elements = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{CANVAS_WIDTH}" height="{CANVAS_HEIGHT}" '
        f'viewBox="0 0 {CANVAS_WIDTH} {CANVAS_HEIGHT}">',
        """<style>
        text { font-family: Inter, Arial, sans-serif; fill: #26302d; }
        .title { font-size: 30px; font-weight: 700; }
        .subtitle { font-size: 15px; fill: #5c6764; }
        .label { font-size: 12px; font-weight: 700; fill: #26302d; }
        .small { font-size: 11px; fill: #52605a; }
        .legend { font-size: 14px; }
        .marker-text { font-size: 10px; font-weight: 700; fill: white; text-anchor: middle; dominant-baseline: central; }
        .roadlabel { font-size: 10px; fill: #3b4244; paint-order: stroke; stroke: white; stroke-width: 3px; }
        </style>""",
        '<rect width="100%" height="100%" fill="#f4f3ed"/>',
        _text(180, 76, "ENTERPRISE COUNTY · INITIAL WORLD LAYOUT", "title", "start"),
        _text(180, 108, "5 km × 5 km · north up · distances in meters relative to the existing spawn campus", "subtitle", "start"),
        f'<rect x="{MAP_LEFT}" y="{MAP_TOP}" width="{MAP_SIZE}" height="{MAP_SIZE}" fill="#e8e7de" stroke="#29332f" stroke-width="3"/>',
    ]

    for tick in range(-2000, 2500, 1000):
        for y_value in (tick,):
            x, _ = _svg_point([y_value, 0], bounds)
            _, y = _svg_point([0, y_value], bounds)
            elements.append(f'<line x1="{x:.1f}" y1="{MAP_TOP}" x2="{x:.1f}" y2="{MAP_TOP + MAP_SIZE}" class="grid"/>')
            elements.append(f'<line x1="{MAP_LEFT}" y1="{y:.1f}" x2="{MAP_LEFT + MAP_SIZE}" y2="{y:.1f}" class="grid"/>')
            elements.append(_text(x, MAP_TOP + MAP_SIZE + 22, f"{tick / 1000:+.0f} km", "small"))
            elements.append(_text(MAP_LEFT - 18, y + 4, f"{tick / 1000:+.0f}", "small", "end"))
    elements.append("<style>.grid { stroke: #aeb4aa; stroke-width: 1; stroke-dasharray: 3 7; opacity: .65; }</style>")

    district_labels: list[str] = []
    for district in layout["districts"]:
        fill, stroke = COLORS[district["type"]]
        points = district["boundary_local_m"]
        elements.append(
            f'<polygon points="{_line(points, bounds)}" fill="{fill}" fill-opacity=".57" '
            f'stroke="{stroke}" stroke-width="2" stroke-dasharray="8 5"/>'
        )
        label_x, label_y = (
            _svg_point(DISTRICT_LABEL_POSITIONS[district["district_id"]], bounds)
            if district["district_id"] in DISTRICT_LABEL_POSITIONS
            else _polygon_label_point(points, bounds)
        )
        short_name = DISTRICT_LABELS.get(
            district["district_id"],
            district["district_id"].removeprefix("county.").replace("_", " ").title(),
        )
        district_labels.append(_text(label_x, label_y, short_name, "label"))

    # This outline comes from the existing Landscape bounds. It is shown as a
    # reference only: the current map's hilly test terrain is not regenerated.
    anchor = layout["coordinate_frame"]["unreal_world_origin_cm"]
    anchor_x_m = anchor["x"] / 100.0
    anchor_y_m = anchor["y"] / 100.0
    left, top = _svg_point([-1008.0 - anchor_x_m, 1008.0 - anchor_y_m], bounds)
    right, bottom = _svg_point([1008.0 - anchor_x_m, -1008.0 - anchor_y_m], bounds)
    elements.append(
        f'<rect x="{left:.1f}" y="{top:.1f}" width="{right - left:.1f}" height="{bottom - top:.1f}" '
        'fill="none" stroke="#257b93" stroke-width="4" stroke-dasharray="13 8"/>'
    )

    nodes = {node["node_id"]: node for node in layout["road_graph"]["nodes"]}
    for road in layout["road_graph"]["segments"]:
        color = ROAD_COLORS[road["class"]]
        width = {"highway": 8, "major_arterial": 6, "collector": 4, "industrial": 4, "rural": 3}[road["class"]]
        dash = ' stroke-dasharray="11 5"' if road["class"] == "rural" else ""
        elements.append(
            f'<polyline points="{_line(road["points_local_m"], bounds)}" fill="none" stroke="#fffdf5" '
            f'stroke-width="{width + 4}" stroke-linecap="round" stroke-linejoin="round"/>'
        )
        elements.append(
            f'<polyline points="{_line(road["points_local_m"], bounds)}" fill="none" stroke="{color}" '
            f'stroke-width="{width}" stroke-linecap="round" stroke-linejoin="round"{dash}/>'
        )

    for node in nodes.values():
        x, y = _svg_point(node["position_local_m"], bounds)
        elements.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="5" fill="#fffdf5" stroke="#30343b" stroke-width="2"/>')

    elements.extend(district_labels)

    poi_keys: list[tuple[str, dict[str, Any]]] = []
    for poi_index, poi in enumerate(layout["points_of_interest"]):
        x, y = _svg_point(poi["local_position_m"], bounds)
        if poi["category"] == "existing_spawn":
            code, color = "S", "#28785b"
        else:
            code = str(poi_index)
            color = "#b43e33" if poi["category"] == "civic" else "#263d49"
        elements.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="10" fill="{color}" stroke="white" stroke-width="2"/>')
        elements.append(f'<text x="{x:.1f}" y="{y:.1f}" class="marker-text">{code}</text>')
        poi_keys.append((code, poi))

    # Compass and scale bar.
    elements.extend([
        '<path d="M 1148 290 L 1161 320 L 1148 314 L 1135 320 Z" fill="#26302d"/>',
        _text(1148, 280, "N", "label"),
        '<line x1="180" y1="1245" x2="380" y2="1245" stroke="#26302d" stroke-width="5"/>',
        '<line x1="180" y1="1238" x2="180" y2="1252" stroke="#26302d" stroke-width="3"/>',
        '<line x1="380" y1="1238" x2="380" y2="1252" stroke="#26302d" stroke-width="3"/>',
        _text(280, 1270, "1 km", "small"),
        _text(180, 1325, "Planning layout only. Planned roads, districts and POIs are not yet generated in Unreal.", "subtitle", "start"),
        _text(LEGEND_LEFT, 190, "LEGEND", "title", "start"),
    ])

    legend_y = 228
    for category, (fill, stroke) in COLORS.items():
        label = category.replace("_", " ").title()
        elements.append(f'<rect x="{LEGEND_LEFT}" y="{legend_y}" width="18" height="18" fill="{fill}" fill-opacity=".7" stroke="{stroke}"/>')
        elements.append(_text(LEGEND_LEFT + 30, legend_y + 14, label, "legend", "start"))
        legend_y += 30
    legend_y += 20
    for road_class, color in ROAD_COLORS.items():
        label = road_class.replace("_", " ").title()
        elements.append(f'<line x1="{LEGEND_LEFT}" y1="{legend_y + 8}" x2="{LEGEND_LEFT + 25}" y2="{legend_y + 8}" stroke="{color}" stroke-width="5"/>')
        elements.append(_text(LEGEND_LEFT + 38, legend_y + 13, label, "legend", "start"))
        legend_y += 30
    legend_y += 25
    elements.append(f'<rect x="{LEGEND_LEFT}" y="{legend_y}" width="22" height="17" fill="none" stroke="#257b93" stroke-width="3" stroke-dasharray="7 4"/>')
    elements.append(_text(LEGEND_LEFT + 34, legend_y + 13, "Existing sandbox bounds", "small", "start"))
    legend_y += 34
    elements.append(f'<circle cx="{LEGEND_LEFT + 11}" cy="{legend_y + 8}" r="6" fill="#263d49" stroke="white" stroke-width="2"/>')
    elements.append(_text(LEGEND_LEFT + 34, legend_y + 13, "Planned POI", "small", "start"))
    legend_y += 42
    elements.append(_text(LEGEND_LEFT, legend_y, "KEY LOCATIONS", "legend", "start"))
    legend_y += 24
    for code, poi in poi_keys:
        color = "#28785b" if code == "S" else "#b43e33" if poi["category"] == "civic" else "#263d49"
        elements.append(f'<circle cx="{LEGEND_LEFT + 8}" cy="{legend_y - 4}" r="8" fill="{color}"/>')
        elements.append(f'<text x="{LEGEND_LEFT + 8}" y="{legend_y - 4}" class="marker-text">{code}</text>')
        label = poi["poi_id"].removeprefix("county.").replace("_", " ").title()
        status = "existing spawn" if code == "S" else "planned"
        if poi["status"] == "planned_interaction_not_implemented":
            status = "planned · interaction pending"
        elements.append(_text(LEGEND_LEFT + 25, legend_y, f"{label} · {status}", "small", "start"))
        legend_y += 22

    elements.append("</svg>")
    return "\n".join(elements)


def main() -> int:
    import argparse

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--layout", type=Path, default=DEFAULT_LAYOUT)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    args = parser.parse_args()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(render_svg(load_layout(args.layout)), encoding="utf-8")
    print(f"Wrote county layout diagram to {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
