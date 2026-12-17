"""Deterministic tiled terrain helpers for the campus-centered county map."""

from __future__ import annotations

import hashlib
import json
import math
import struct
import sys
from functools import lru_cache
from array import array
from dataclasses import dataclass
from pathlib import Path

from county_world_water import WaterBasin, load_water_layout


CORE_MIN_X_CM = -100_800
CORE_MIN_Y_CM = -100_800
CORE_VERTICES_X = 2017
CORE_VERTICES_Y = 2017
CORE_SPACING_CM = 100

TERRAIN_QUADS_PER_COMPONENT = 63
OUTER_TERRAIN_QUAD_SPACING_CM = 200
HEIGHTMAP_CENTER_Z_CM = 500
HEIGHTMAP_SCALE_Z_CM = 100
TERRAIN_GENERATION_VERSION = "campus-centered-low-relief-with-lake-and-pond-v6"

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


def soften_core_heightmap(
    heightmap: CoreHeightmap,
    anchor_world_xy_cm: tuple[float, float],
    preserved_radius_cm: float = 1_000.0,
    flattened_radius_cm: float = 15_000.0,
    outside_height_scale: float = 0.05,
    flattened_sites_world_xy_cm: Iterable[tuple[float, float]] = (),
    site_pad_radius_cm: float = 5_000.0,
    site_blend_radius_cm: float = 8_000.0,
) -> CoreHeightmap:
    """Lower core relief, preserve the spawn campus and level developed site pads."""
    if preserved_radius_cm < 0.0 or flattened_radius_cm <= preserved_radius_cm:
        raise ValueError("terrain softening radii must increase from the preserved campus radius")
    if not 0.0 < outside_height_scale <= 1.0:
        raise ValueError("outside terrain height scale must be in (0, 1]")
    if site_pad_radius_cm < 0.0 or site_blend_radius_cm <= site_pad_radius_cm:
        raise ValueError("site pad blend radius must extend beyond the flat pad radius")
    anchor_x, anchor_y = anchor_world_xy_cm
    baseline = heightmap.sample(anchor_x, anchor_y)
    softened_values = array("f")
    for y_index in range(heightmap.height):
        world_y = heightmap.min_y_cm + y_index * heightmap.spacing_cm
        for x_index in range(heightmap.width):
            world_x = heightmap.min_x_cm + x_index * heightmap.spacing_cm
            distance = math.hypot(world_x - anchor_x, world_y - anchor_y)
            if distance <= preserved_radius_cm:
                scale = 1.0
            else:
                blend = _smoothstep(
                    (distance - preserved_radius_cm)
                    / (flattened_radius_cm - preserved_radius_cm)
                )
                scale = 1.0 + (outside_height_scale - 1.0) * blend
            source_height = heightmap.values_cm[y_index * heightmap.width + x_index]
            softened_values.append(baseline + (source_height - baseline) * scale)

    softened = CoreHeightmap(
        heightmap.width,
        heightmap.height,
        heightmap.min_x_cm,
        heightmap.min_y_cm,
        heightmap.spacing_cm,
        softened_values,
    )
    sites = [
        (float(site_x), float(site_y), softened.sample(float(site_x), float(site_y)))
        for site_x, site_y in flattened_sites_world_xy_cm
    ]
    if not sites:
        return softened

    values = array("f")
    for y_index in range(heightmap.height):
        world_y = heightmap.min_y_cm + y_index * heightmap.spacing_cm
        for x_index in range(heightmap.width):
            world_x = heightmap.min_x_cm + x_index * heightmap.spacing_cm
            source_height = softened_values[y_index * heightmap.width + x_index]
            pad_weight = 0.0
            pad_height = source_height
            for site_x, site_y, site_height in sites:
                distance = math.hypot(world_x - site_x, world_y - site_y)
                if distance <= site_pad_radius_cm:
                    weight = 1.0
                elif distance >= site_blend_radius_cm:
                    continue
                else:
                    blend = _smoothstep(
                        (distance - site_pad_radius_cm)
                        / (site_blend_radius_cm - site_pad_radius_cm)
                    )
                    weight = 1.0 - blend
                if weight > pad_weight:
                    pad_weight = weight
                    pad_height = site_height
            values.append(source_height + (pad_height - source_height) * pad_weight)
    return CoreHeightmap(
        heightmap.width,
        heightmap.height,
        heightmap.min_x_cm,
        heightmap.min_y_cm,
        heightmap.spacing_cm,
        values,
    )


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
        500.0
        + 360.0 * math.sin((x_m + 260.0) / 1_100.0) * math.cos((y_m - 110.0) / 1_240.0)
        + 140.0 * math.sin((x_m + y_m) / 910.0)
        + 90.0 * math.cos((2.0 * x_m - y_m) / 1_650.0)
    )


def _base_height_at_world_cm(core: CoreHeightmap, x_cm: float, y_cm: float) -> float:
    if core.min_x_cm <= x_cm <= core.max_x_cm and core.min_y_cm <= y_cm <= core.max_y_cm:
        return core.sample(x_cm, y_cm)

    edge_x = min(max(x_cm, core.min_x_cm), core.max_x_cm)
    edge_y = min(max(y_cm, core.min_y_cm), core.max_y_cm)
    edge_height = core.sample(edge_x, edge_y)
    distance_cm = math.hypot(x_cm - edge_x, y_cm - edge_y)
    blend = _smoothstep(distance_cm / 120_000.0)
    target_height = _rolling_target_height_cm(x_cm, y_cm)
    return edge_height + blend * (target_height - edge_height)


@lru_cache(maxsize=1)
def _civic_pad_centers_world_cm() -> tuple[tuple[float, float], ...]:
    layout_path = Path(__file__).resolve().parents[1] / "Config/CountyWorld/county_layout_v1.json"
    if not layout_path.is_file():
        return ()
    layout = json.loads(layout_path.read_text(encoding="utf-8"))
    origin = layout["coordinate_frame"]["unreal_world_origin_cm"]
    anchor_x, anchor_y = float(origin["x"]), float(origin["y"])
    return tuple(
        (anchor_x + float(poi["local_position_m"][0]) * 100.0,
         anchor_y + float(poi["local_position_m"][1]) * 100.0)
        for poi in layout["points_of_interest"]
        if poi["category"] == "civic"
    )


def water_surface_height_cm(core: CoreHeightmap, basin: WaterBasin) -> float:
    (origin_x, origin_y), _ = load_water_layout()
    site_x, site_y = basin.center_m
    return _base_height_at_world_cm(core, origin_x + site_x * 100.0, origin_y + site_y * 100.0) - 75.0


def height_at_world_cm(core: CoreHeightmap, x_cm: float, y_cm: float) -> float:
    """Sample preserved core, blended hills, and engineered civic building pads."""
    height = _base_height_at_world_cm(core, x_cm, y_cm)
    for center_x, center_y in _civic_pad_centers_world_cm():
        # Maintain a level 56 m by 68 m building pad, then ease back into the
        # rolling grade over a 36 m landscape transition. The POIs are outside
        # the original campus Landscape, so no legacy terrain is edited.
        dx_m, dy_m = abs(x_cm - center_x) / 100.0, abs(y_cm - center_y) / 100.0
        radius = max(dx_m / 28.0, dy_m / 34.0)
        if radius >= 2.3:
            continue
        target = _base_height_at_world_cm(core, center_x, center_y)
        blend = _smoothstep((radius - 1.0) / 1.3)
        height = target + (height - target) * blend
    # Water sites sit entirely in the generated outer tiles.
    if not (core.min_x_cm <= x_cm <= core.max_x_cm and core.min_y_cm <= y_cm <= core.max_y_cm):
        (origin_x, origin_y), basins = load_water_layout()
        local_x, local_y = (x_cm - origin_x) / 100.0, (y_cm - origin_y) / 100.0
        for basin in basins:
            if (abs(local_x - basin.center_m[0]) > basin.radii_m[0] * 1.45
                or abs(local_y - basin.center_m[1]) > basin.radii_m[1] * 1.45):
                continue
            distance = basin.shore_distance(local_x, local_y)
            if distance >= 1.25:
                continue
            surface = water_surface_height_cm(core, basin)
            if distance <= 1.0:
                height = surface - basin.depth_m * 100.0 * (1.0 - _smoothstep(distance))
            else:
                shore = surface + 100.0 * _smoothstep((distance - 1.0) / 0.10)
                blend = _smoothstep((distance - 1.09) / 0.16)
                height = shore + (height - shore) * blend
    return height


def _height_to_r16(height_cm: float) -> int:
    stored = round(32768.0 + (height_cm - HEIGHTMAP_CENTER_Z_CM) * 128.0 / HEIGHTMAP_SCALE_Z_CM)
    return min(max(stored, 0), 65535)


def write_landscape_r16(path: Path, heightmap: CoreHeightmap) -> None:
    """Write world-space heights using the aligned Landscape import encoding."""
    if sys.byteorder != "little":
        raise RuntimeError("county terrain interchange currently requires a little-endian host")
    path.parent.mkdir(parents=True, exist_ok=True)
    values = array("H", (_height_to_r16(value) for value in heightmap.values_cm))
    with path.open("wb") as output:
        output.write(values.tobytes())


def generate_tile_r16(core: CoreHeightmap, spec: TerrainTileSpec) -> array:
    values = array("H")
    for y_index in range(spec.vertices_y):
        y_cm = spec.min_y_cm + y_index * spec.spacing_cm
        for x_index in range(spec.vertices_x):
            x_cm = spec.min_x_cm + x_index * spec.spacing_cm
            values.append(_height_to_r16(height_at_world_cm(core, x_cm, y_cm)))
    return values


def raw_heightmap_metadata(spec: TerrainTileSpec) -> dict[str, int]:
    """Describe a non-square R16 tile for Unreal's Landscape raw importer."""
    return {"width": spec.vertices_x, "height": spec.vertices_y, "bpp": 16}


def resolve_terrain_heightmap_path(tile: dict[str, object], tile_dir: Path) -> Path:
    """Resolve a tile within the selected project regardless of manifest host."""
    tile_id = str(tile["tile_id"])
    expected_name = f"{tile_id}.r16"
    recorded = str(tile.get("path", expected_name)).replace("\\", "/").rsplit("/", 1)[-1]
    if recorded != expected_name:
        raise ValueError(f"Unexpected heightmap filename for {tile_id}: {recorded}")
    return tile_dir / expected_name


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
        path.with_suffix(".json").write_text(
            json.dumps(raw_heightmap_metadata(spec), indent=2) + "\n",
            encoding="utf-8",
        )
        manifest.append(
            {
                "tile_id": spec.tile_id,
                # Keep the manifest portable between Windows and Linux editors.
                "path": path.name,
                "heightmap_sha256": hashlib.sha256(tile_bytes).hexdigest(),
                "bounds_cm": [spec.min_x_cm, spec.min_y_cm, spec.max_x_cm, spec.max_y_cm],
                "center_cm": [spec.center_x_cm, spec.center_y_cm],
                "component_count": [spec.components_x, spec.components_y],
                "resolution": [spec.vertices_x, spec.vertices_y],
                "bpp": 16,
                "location_z_cm": HEIGHTMAP_CENTER_Z_CM,
                "scale_cm": [spec.spacing_cm, spec.spacing_cm, HEIGHTMAP_SCALE_Z_CM],
                "quads_per_section": TERRAIN_QUADS_PER_COMPONENT,
            }
        )
    return manifest
