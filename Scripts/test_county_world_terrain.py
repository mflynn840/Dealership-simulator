#!/usr/bin/env python3
"""Tests for deterministic outer terrain generation and Landscape tiling."""

from __future__ import annotations

import json
import math
import tempfile
import unittest
from array import array
from pathlib import Path

from county_world_terrain import (
    CoreHeightmap,
    TerrainTileSpec,
    generate_tile_r16,
    height_at_world_cm,
    read_core_heightmap,
    raw_heightmap_metadata,
    resolve_terrain_heightmap_path,
    soften_core_heightmap,
    terrain_tile_specs,
    water_surface_height_cm,
    write_core_heightmap,
    write_landscape_r16,
)

from county_world_setdressing import _road_clearance, generate_foliage_plan
from county_world_water import load_water_layout


class CountyWorldTerrainTests(unittest.TestCase):
    def _plane_heightmap(self) -> CoreHeightmap:
        values = array(
            "f",
            [
                500.0,
                510.0,
                520.0,
                520.0,
                530.0,
                540.0,
                540.0,
                550.0,
                560.0,
            ],
        )
        return CoreHeightmap(3, 3, 0, 0, 100, values)

    def test_inland_water_has_dry_banks_and_the_configured_depths(self) -> None:
        source_path = Path(__file__).resolve().parents[1] / "Content/County/Heightmaps/CoreHeightmap_Flat.bin"
        core = read_core_heightmap(source_path)
        (origin_x, origin_y), basins = load_water_layout()
        self.assertEqual({"NorthwoodLake", "MillPond"}, {basin.key for basin in basins})
        for basin in basins:
            with self.subTest(water=basin.key):
                cx = origin_x + basin.center_m[0] * 100
                cy = origin_y + basin.center_m[1] * 100
                level = water_surface_height_cm(core, basin)
                self.assertAlmostEqual(level - basin.depth_m * 100, height_at_world_cm(core, cx, cy))
                for index in range(48):
                    dx, dy = basin.shore_xy_m(math.tau * index / 48.0)
                    self.assertAlmostEqual(level, height_at_world_cm(core, cx + dx * 100, cy + dy * 100), places=5)
                    self.assertGreater(height_at_world_cm(core, cx + dx * 110, cy + dy * 110), level + 70)
                    self.assertFalse(
                        core.min_x_cm <= cx + dx * 125 <= core.max_x_cm
                        and core.min_y_cm <= cy + dy * 125 <= core.max_y_cm
                    )

    def test_inland_water_avoids_roads_and_dry_land_foliage(self) -> None:
        path = Path(__file__).resolve().parents[1] / "Config/CountyWorld/county_layout_v1.json"
        layout = json.loads(path.read_text(encoding="utf-8"))
        roads = layout["road_graph"]["segments"]
        foliage = generate_foliage_plan(layout)
        _, basins = load_water_layout()
        for basin in basins:
            with self.subTest(water=basin.key):
                max_radius = max(basin.radii_m) * (1.0 + 0.095 + 0.045) * 1.25
                self.assertGreater(_road_clearance(*basin.center_m, roads), max_radius + 16)
                self.assertTrue(all(basin.shore_distance(plant.x_m, plant.y_m) > 1.10 for plant in foliage))

    def test_outer_tiles_use_seam_aligned_two_meter_components(self) -> None:
        specs = terrain_tile_specs()
        self.assertEqual(8, len(specs))
        self.assertEqual(504_000, max(spec.max_x_cm for spec in specs) - min(spec.min_x_cm for spec in specs))
        self.assertEqual(504_000, max(spec.max_y_cm for spec in specs) - min(spec.min_y_cm for spec in specs))
        for spec in specs:
            self.assertEqual(spec.components_x * 63 + 1, spec.vertices_x)
            self.assertEqual(spec.components_y * 63 + 1, spec.vertices_y)
            self.assertEqual(200, spec.spacing_cm)
            self.assertEqual(spec.components_x * 63 * spec.spacing_cm, spec.max_x_cm - spec.min_x_cm)
            self.assertEqual(spec.components_y * 63 * spec.spacing_cm, spec.max_y_cm - spec.min_y_cm)
            self.assertLessEqual(spec.components_x, 16)
            self.assertLessEqual(spec.components_y, 16)
        self.assertNotIn("CountyTerrain_x01_y01", {spec.tile_id for spec in specs})

    def test_outer_landscape_edges_sample_existing_core_vertices(self) -> None:
        for spec in terrain_tile_specs():
            self.assertEqual(2, spec.spacing_cm // 100)
            for coordinate in (spec.min_x_cm, spec.max_x_cm):
                self.assertEqual(0, (coordinate - (-100_800)) % 100)
            for coordinate in (spec.min_y_cm, spec.max_y_cm):
                self.assertEqual(0, (coordinate - (-100_800)) % 100)

    def test_source_heightmap_round_trips_with_its_world_coordinates(self) -> None:
        source = self._plane_heightmap()
        with tempfile.TemporaryDirectory() as temp_dir:
            path = Path(temp_dir) / "core.bin"
            write_core_heightmap(path, source)
            result = read_core_heightmap(path)
        self.assertEqual((3, 3, 0, 0, 100), (result.width, result.height, result.min_x_cm, result.min_y_cm, result.spacing_cm))
        self.assertEqual(source.values_cm.tolist(), result.values_cm.tolist())

    def test_softening_preserves_spawn_pad_and_reduces_hill_height_outside_it(self) -> None:
        source = CoreHeightmap(
            3,
            3,
            -100_000,
            -100_000,
            100_000,
            array("f", [1_500.0, 1_500.0, 1_500.0, 1_500.0, 500.0, 1_500.0, 1_500.0, 1_500.0, 1_500.0]),
        )
        softened = soften_core_heightmap(source, (0.0, 0.0))
        self.assertEqual(500.0, softened.sample(0.0, 0.0))
        self.assertAlmostEqual(550.0, softened.sample(100_000.0, 0.0))
        self.assertLess(
            max(softened.values_cm) - min(softened.values_cm),
            max(source.values_cm) - min(source.values_cm),
        )

    def test_landscape_r16_encoding_round_trips_world_height_origin(self) -> None:
        source = self._plane_heightmap()
        with tempfile.TemporaryDirectory() as temp_dir:
            path = Path(temp_dir) / "core.r16"
            write_landscape_r16(path, source)
            encoded = path.read_bytes()
        self.assertEqual(2 * len(source.values_cm), len(encoded))
        self.assertEqual((32768).to_bytes(2, "little"), encoded[:2])

    def test_core_terrain_is_sampled_without_modification(self) -> None:
        source = self._plane_heightmap()
        self.assertEqual(530.0, height_at_world_cm(source, 100, 100))
        self.assertEqual(560.0, height_at_world_cm(source, 200, 200))

    def test_outer_terrain_blends_smoothly_from_the_existing_edge(self) -> None:
        source = self._plane_heightmap()
        edge_height = height_at_world_cm(source, 200, 100)
        just_outside = height_at_world_cm(source, 201, 100)
        self.assertEqual(540.0, edge_height)
        self.assertLess(abs(just_outside - edge_height), 0.01)
        far_outside = height_at_world_cm(source, 120200, 100)
        self.assertNotEqual(edge_height, far_outside)

    def test_development_site_pads_are_flat_without_changing_the_source_heightmap(self) -> None:
        import json

        layout_path = Path(__file__).resolve().parents[1] / "Config/CountyWorld/county_layout_v1.json"
        layout = json.loads(layout_path.read_text(encoding="utf-8"))
        origin = layout["coordinate_frame"]["unreal_world_origin_cm"]
        source = CoreHeightmap(
            201,
            201,
            int(origin["x"]) - 100_000,
            int(origin["y"]) - 100_000,
            1_000,
            array("f", (500.0 + x * 0.2 + y * 0.1 for y in range(201) for x in range(201))),
        )
        development_sites = [
            (
                float(origin["x"]) + poi["local_position_m"][0] * 100.0,
                float(origin["y"]) + poi["local_position_m"][1] * 100.0,
            )
            for poi in layout["points_of_interest"]
            if poi["category"] in {"civic", "commercial", "industrial"}
        ]
        softened = soften_core_heightmap(
            source,
            (float(origin["x"]), float(origin["y"])),
            flattened_sites_world_xy_cm=development_sites,
        )
        development_pois = [
            poi for poi in layout["points_of_interest"]
            if poi["category"] in {"civic", "commercial", "industrial"}
        ]
        for poi, (center_x, center_y) in zip(development_pois, development_sites):
            pad_samples = [
                softened.sample(center_x + dx * 100.0, center_y + dy * 100.0)
                for dx in (-20.0, 0.0, 20.0)
                for dy in (-20.0, 0.0, 20.0)
            ]
            self.assertLess(max(pad_samples) - min(pad_samples), 0.01, poi["poi_id"])
        self.assertEqual(530.0, height_at_world_cm(source, int(origin["x"]), int(origin["y"])))

    def test_heightmap_generation_is_deterministic_and_matches_component_resolution(self) -> None:
        source = self._plane_heightmap()
        small = TerrainTileSpec("test", -50400, -50400, 50400, 50400, 8, 8, 200)
        first = generate_tile_r16(source, small)
        second = generate_tile_r16(source, small)
        self.assertEqual(505 * 505, len(first))
        self.assertEqual(first.tolist(), second.tolist())
        self.assertTrue(all(0 <= value <= 65535 for value in first))

    def test_raw_import_metadata_describes_nonsquare_landscape_tiles(self) -> None:
        north_center = next(spec for spec in terrain_tile_specs() if spec.tile_id == "CountyTerrain_x01_y02")
        self.assertEqual(1009, north_center.vertices_x)
        self.assertEqual(757, north_center.vertices_y)
        self.assertEqual({"width": 1009, "height": 757, "bpp": 16}, raw_heightmap_metadata(north_center))

    def test_manifest_heightmap_path_resolves_portably_from_tile_id(self) -> None:
        with tempfile.TemporaryDirectory() as temp_dir:
            tile_dir = Path(temp_dir) / "TerrainTiles"
            tile_dir.mkdir()
            tile = {
                "tile_id": "CountyTerrain_x01_y02",
                "path": r"/home/old/work/Saved/CountyWorld/TerrainTiles/CountyTerrain_x01_y02.r16",
            }
            expected = tile_dir / "CountyTerrain_x01_y02.r16"
            self.assertEqual(expected, resolve_terrain_heightmap_path(tile, tile_dir))
            tile["path"] = r"D:\\old\\work\\Saved\\CountyWorld\\TerrainTiles\\CountyTerrain_x01_y02.r16"
            self.assertEqual(expected, resolve_terrain_heightmap_path(tile, tile_dir))


if __name__ == "__main__":
    unittest.main()
