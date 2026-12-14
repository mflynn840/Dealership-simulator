#!/usr/bin/env python3
"""Tests for deterministic outer terrain generation and Landscape tiling."""

from __future__ import annotations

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
    terrain_tile_specs,
    write_core_heightmap,
)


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

    def test_heightmap_generation_is_deterministic_and_matches_component_resolution(self) -> None:
        source = self._plane_heightmap()
        small = TerrainTileSpec("test", -50400, -50400, 50400, 50400, 8, 8, 200)
        first = generate_tile_r16(source, small)
        second = generate_tile_r16(source, small)
        self.assertEqual(505 * 505, len(first))
        self.assertEqual(first.tolist(), second.tolist())
        self.assertTrue(all(0 <= value <= 65535 for value in first))


if __name__ == "__main__":
    unittest.main()
