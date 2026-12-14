"""Deterministic tiled terrain helpers for the campus-centered county map."""

from __future__ import annotations

import hashlib
import math
import struct
import sys
from array import array
from dataclasses import dataclass
from pathlib import Path


CORE_MIN_X_CM = -100_800
CORE_MIN_Y_CM = -100_800
CORE_VERTICES_X = 2017
CORE_VERTICES_Y = 2017
CORE_SPACING_CM = 100

TERRAIN_QUADS_PER_COMPONENT = 63
OUTER_TERRAIN_QUAD_SPACING_CM = 200
HEIGHTMAP_CENTER_Z_CM = 500
HEIGHTMAP_SCALE_Z_CM = 100

CORE_HEIGHTMAP_MAGIC = b"ECWHM01\0"
CORE_HEIGHTMAP_HEADER = struct.Struct("<8sIIiii")

# The original 1 m Landscape remains untouched. Eight outer tiles use 2 m
# quads, aligned to every other vertex at the core edge. Their 63-quad
# components span 126 m and extend the total Landscape bounds to 5.04 km,
# leaving a 20 m apron around the 5 km playable square.
AXIS_TILE_INTERVALS = (
    (-252_000, -100_800, 12, OUTER_TERRAIN_QUAD_SPACING_CM),
    (-100_800, 100_800, 16, OUTER_TERRAIN_QUAD_SPACING_CM),
    (100_800, 252_000, 12, OUTER_TERRAIN_QUAD_SPACING_CM),
)
CORE_AXIS_INTERVAL = (-100_800, 100_800)


@dataclass(frozen=True)
class CoreHeightmap:
    width: int
    height: int
    min_x_cm: int
    min_y_cm: int
    spacing_cm: int
    values_cm: array

    def __post_init__(self) -> None:
        if self.width < 2 or self.height < 2 or self.spacing_cm <= 0:
            raise ValueError("core heightmap dimensions and spacing must be positive")
        if self.values_cm.typecode != "f":
            raise ValueError("core heightmap values must be 32-bit floats")
        if len(self.values_cm) != self.width * self.height:
            raise ValueError("core heightmap value count does not match its dimensions")

    @property
    def max_x_cm(self) -> int:
        return self.min_x_cm + (self.width - 1) * self.spacing_cm

    @property
    def max_y_cm(self) -> int:
        return self.min_y_cm + (self.height - 1) * self.spacing_cm

    def sample(self, x_cm: float, y_cm: float) -> float:
        grid_x = min(max((x_cm - self.min_x_cm) / self.spacing_cm, 0.0), self.width - 1.0)
        grid_y = min(max((y_cm - self.min_y_cm) / self.spacing_cm, 0.0), self.height - 1.0)
        x0 = int(grid_x)
        y0 = int(grid_y)
        x1 = min(x0 + 1, self.width - 1)
        y1 = min(y0 + 1, self.height - 1)
        tx = grid_x - x0
        ty = grid_y - y0
        a = self.values_cm[y0 * self.width + x0]
        b = self.values_cm[y0 * self.width + x1]
        c = self.values_cm[y1 * self.width + x0]
        d = self.values_cm[y1 * self.width + x1]
        return (a * (1.0 - tx) + b * tx) * (1.0 - ty) + (c * (1.0 - tx) + d * tx) * ty


@dataclass(frozen=True)
class TerrainTileSpec:
    tile_id: str
    min_x_cm: int
    min_y_cm: int
    max_x_cm: int
    max_y_cm: int
    components_x: int
    components_y: int
    spacing_cm: int = OUTER_TERRAIN_QUAD_SPACING_CM

    def __post_init__(self) -> None:
        if self.spacing_cm <= 0:
            raise ValueError("terrain tile spacing must be positive")
        if self.max_x_cm - self.min_x_cm != self.components_x * TERRAIN_QUADS_PER_COMPONENT * self.spacing_cm:
            raise ValueError("terrain tile X bounds do not match its component grid")
        if self.max_y_cm - self.min_y_cm != self.components_y * TERRAIN_QUADS_PER_COMPONENT * self.spacing_cm:
            raise ValueError("terrain tile Y bounds do not match its component grid")

    @property
    def vertices_x(self) -> int:
        return self.components_x * TERRAIN_QUADS_PER_COMPONENT + 1

    @property
    def vertices_y(self) -> int:
        return self.components_y * TERRAIN_QUADS_PER_COMPONENT + 1

    @property
    def center_x_cm(self) -> float:
        return (self.min_x_cm + self.max_x_cm) / 2.0

    @property
    def center_y_cm(self) -> float:
        return (self.min_y_cm + self.max_y_cm) / 2.0


def write_core_heightmap(path: Path, heightmap: CoreHeightmap) -> None:
    if sys.byteorder != "little":
        raise RuntimeError("county terrain interchange currently requires a little-endian host")
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("wb") as output:
        output.write(
            CORE_HEIGHTMAP_HEADER.pack(
                CORE_HEIGHTMAP_MAGIC,
                heightmap.width,
                heightmap.height,
                heightmap.min_x_cm,
                heightmap.min_y_cm,
                heightmap.spacing_cm,
            )
        )
        output.write(heightmap.values_cm.tobytes())


def read_core_heightmap(path: Path) -> CoreHeightmap:
    if sys.byteorder != "little":
        raise RuntimeError("county terrain interchange currently requires a little-endian host")
    data = path.read_bytes()
    if len(data) < CORE_HEIGHTMAP_HEADER.size:
        raise ValueError("core heightmap file is truncated")
    magic, width, height, min_x_cm, min_y_cm, spacing_cm = CORE_HEIGHTMAP_HEADER.unpack_from(data)
    if magic != CORE_HEIGHTMAP_MAGIC:
        raise ValueError("core heightmap has an unsupported file signature")
    values_data = data[CORE_HEIGHTMAP_HEADER.size :]
    values = array("f")
    values.frombytes(values_data)
    return CoreHeightmap(width, height, min_x_cm, min_y_cm, spacing_cm, values)


def terrain_tile_specs() -> list[TerrainTileSpec]:
    specs: list[TerrainTileSpec] = []
    for y_index, (min_y, max_y, components_y, spacing_y) in enumerate(AXIS_TILE_INTERVALS):
        for x_index, (min_x, max_x, components_x, spacing_x) in enumerate(AXIS_TILE_INTERVALS):
            if (min_x, max_x) == CORE_AXIS_INTERVAL and (min_y, max_y) == CORE_AXIS_INTERVAL:
                continue
            if spacing_x != spacing_y:
                raise ValueError("terrain tile X/Y quad spacings must match")
            tile_id = f"CountyTerrain_x{x_index:02d}_y{y_index:02d}"
            specs.append(
                TerrainTileSpec(
                    tile_id,
                    min_x,
                    min_y,
                    max_x,
                    max_y,
                    components_x,
                    components_y,
                    spacing_x,
                )
            )
    return specs


def _smoothstep(value: float) -> float:
    t = min(max(value, 0.0), 1.0)
    return t * t * (3.0 - 2.0 * t)


def _rolling_target_height_cm(x_cm: float, y_cm: float) -> float:
    x_m = x_cm / 100.0
    y_m = y_cm / 100.0
    return (
        1_800.0
        + 1_900.0 * math.sin((x_m + 260.0) / 710.0) * math.cos((y_m - 110.0) / 830.0)
        + 700.0 * math.sin((x_m + y_m) / 570.0)
        + 500.0 * math.cos((2.0 * x_m - y_m) / 1_310.0)
    )


def height_at_world_cm(core: CoreHeightmap, x_cm: float, y_cm: float) -> float:
    """Sample the untouched core and blend smooth, rolling terrain outward."""
    if core.min_x_cm <= x_cm <= core.max_x_cm and core.min_y_cm <= y_cm <= core.max_y_cm:
        return core.sample(x_cm, y_cm)

    edge_x = min(max(x_cm, core.min_x_cm), core.max_x_cm)
    edge_y = min(max(y_cm, core.min_y_cm), core.max_y_cm)
    edge_height = core.sample(edge_x, edge_y)
    distance_cm = math.hypot(x_cm - edge_x, y_cm - edge_y)
    blend = _smoothstep(distance_cm / 120_000.0)
    target_height = _rolling_target_height_cm(x_cm, y_cm)
    return edge_height + blend * (target_height - edge_height)


def _height_to_r16(height_cm: float) -> int:
    stored = round(32768.0 + (height_cm - HEIGHTMAP_CENTER_Z_CM) * 128.0 / HEIGHTMAP_SCALE_Z_CM)
    return min(max(stored, 0), 65535)


def generate_tile_r16(core: CoreHeightmap, spec: TerrainTileSpec) -> array:
    values = array("H")
    for y_index in range(spec.vertices_y):
        y_cm = spec.min_y_cm + y_index * spec.spacing_cm
        for x_index in range(spec.vertices_x):
            x_cm = spec.min_x_cm + x_index * spec.spacing_cm
            values.append(_height_to_r16(height_at_world_cm(core, x_cm, y_cm)))
    return values


def write_terrain_tiles(core: CoreHeightmap, output_dir: Path) -> list[dict[str, object]]:
    if sys.byteorder != "little":
        raise RuntimeError("R16 heightmap output currently requires a little-endian host")
    output_dir.mkdir(parents=True, exist_ok=True)
    manifest: list[dict[str, object]] = []
    for spec in terrain_tile_specs():
        heights = generate_tile_r16(core, spec)
        path = output_dir / f"{spec.tile_id}.r16"
        tile_bytes = heights.tobytes()
        path.write_bytes(tile_bytes)
        manifest.append(
            {
                "tile_id": spec.tile_id,
                "path": str(path),
                "heightmap_sha256": hashlib.sha256(tile_bytes).hexdigest(),
                "bounds_cm": [spec.min_x_cm, spec.min_y_cm, spec.max_x_cm, spec.max_y_cm],
                "center_cm": [spec.center_x_cm, spec.center_y_cm],
                "component_count": [spec.components_x, spec.components_y],
                "resolution": [spec.vertices_x, spec.vertices_y],
                "location_z_cm": HEIGHTMAP_CENTER_Z_CM,
                "scale_cm": [spec.spacing_cm, spec.spacing_cm, HEIGHTMAP_SCALE_Z_CM],
                "quads_per_section": TERRAIN_QUADS_PER_COMPONENT,
            }
        )
    return manifest
