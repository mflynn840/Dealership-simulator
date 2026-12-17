"""Shared shoreline geometry for terrain sampling, foliage, and Blender."""

from __future__ import annotations

import json
import math
from dataclasses import dataclass
from functools import lru_cache
from pathlib import Path


@dataclass(frozen=True)
class WaterBasin:
    key: str
    label: str
    center_m: tuple[float, float]
    radii_m: tuple[float, float]
    depth_m: float
    phase: float

    def shoreline_scale(self, angle: float) -> float:
        return 1.0 + 0.095 * math.sin(3.0 * angle + self.phase) + 0.045 * math.cos(5.0 * angle)

    def shore_xy_m(self, angle: float) -> tuple[float, float]:
        scale = self.shoreline_scale(angle)
        return self.radii_m[0] * scale * math.cos(angle), self.radii_m[1] * scale * math.sin(angle)

    def shore_distance(self, local_x_m: float, local_y_m: float) -> float:
        x = (local_x_m - self.center_m[0]) / self.radii_m[0]
        y = (local_y_m - self.center_m[1]) / self.radii_m[1]
        return math.hypot(x, y) / self.shoreline_scale(math.atan2(y, x))


def basins_from_layout(layout: dict) -> tuple[WaterBasin, ...]:
    return tuple(
        WaterBasin(row["key"], row["label"], tuple(row["center_m"]), tuple(row["radii_m"]),
                   row["depth_m"], row["phase"])
        for row in layout.get("water_bodies", [])
    )


@lru_cache(maxsize=1)
def load_water_layout() -> tuple[tuple[float, float], tuple[WaterBasin, ...]]:
    path = Path(__file__).resolve().parents[1] / "Config/CountyWorld/county_layout_v1.json"
    layout = json.loads(path.read_text(encoding="utf-8"))
    origin = layout["coordinate_frame"]["unreal_world_origin_cm"]
    return (origin["x"], origin["y"]), basins_from_layout(layout)
