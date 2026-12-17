from __future__ import annotations

import json
import math
import sys
import unittest
from pathlib import Path


sys.path.insert(0, str(Path(__file__).resolve().parent))

from county_world_setdressing import (  # noqa: E402
    _distance_to_segment,
    _road_clearance,
    civic_approach_routes,
    generate_foliage_plan,
    prefab_approach_routes,
    tree_orientation_and_base,
)


PROJECT_ROOT = Path(__file__).resolve().parents[1]


class CountyWorldSetdressingTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.layout = json.loads(
            (PROJECT_ROOT / "Config/CountyWorld/county_layout_v1.json").read_text(encoding="utf-8")
        )

    def test_laid_over_tree_trunks_rotate_from_their_pivot_end(self) -> None:
        self.assertEqual(tree_orientation_and_base((-20, -50, -50), (600, 60, 60)), (90.0, 0.0, -20))
        self.assertEqual(tree_orientation_and_base((-600, -50, -50), (20, 60, 60)), (-90.0, 0.0, -20))
        self.assertEqual(tree_orientation_and_base((-60, -20, -50), (60, 600, 50)), (0.0, -90.0, -20))
        self.assertEqual(tree_orientation_and_base((-60, -600, -50), (60, 20, 50)), (0.0, 90.0, -20))

    def test_broad_or_centered_tree_bounds_keep_their_original_orientation(self) -> None:
        self.assertEqual(tree_orientation_and_base((-325, -320, -30), (330, 320, 455)), (0.0, 0.0, -30))
        self.assertEqual(tree_orientation_and_base((-330, -80, -25), (335, 75, 170)), (0.0, 0.0, -25))

    def test_plan_is_repeatable_and_contains_county_forest_and_civic_gardens(self) -> None:
        first = generate_foliage_plan(self.layout)
        second = generate_foliage_plan(self.layout)
        self.assertEqual(first, second)
        self.assertGreater(sum(item.kind == "tree" for item in first), 500)
        self.assertGreater(
            sum(item.kind == "tree" and item.district_id == "county.north_forest" for item in first),
            500,
        )
        self.assertGreater(sum(item.kind == "shrub" for item in first), 100)
        self.assertTrue(any(item.district_id == "county.north_forest" for item in first))
        self.assertTrue(any(item.district_id == "county.downtown_civic" for item in first))

    def test_sites_stay_inside_districts_and_clear_of_road_right_of_way(self) -> None:
        from county_world_setdressing import _point_in_polygon, _road_clearance

        boundaries = {item["district_id"]: item["boundary_local_m"] for item in self.layout["districts"]}
        roads = self.layout["road_graph"]["segments"]
        for instance in generate_foliage_plan(self.layout):
            self.assertTrue(
                _point_in_polygon(instance.x_m, instance.y_m, boundaries[instance.district_id]),
                instance,
            )
            required = 7.0 if instance.kind == "grass" else 14.0 if instance.kind == "shrub" else {
                "county.north_forest": 15.0,
                "county.north_residential": 20.0,
                "county.east_residential": 20.0,
                "county.west_agriculture": 24.0,
                "county.south_agriculture": 24.0,
                "county.southwest_rural": 0.0,
                "county.east_expansion_reserve": 0.0,
            }.get(instance.district_id, 0.0)
            self.assertGreaterEqual(_road_clearance(instance.x_m, instance.y_m, roads), required)

    def test_cc_by_grass_ground_cover_is_instanced_at_visible_scale(self) -> None:
        instances = [item for item in generate_foliage_plan(self.layout) if item.kind == "grass"]
        self.assertGreater(len(instances), 15_000)
        self.assertLess(len(instances), 40_000)
        self.assertTrue(all(0.7 <= item.scale <= 1.1 for item in instances))

    def test_civic_driveways_reach_nearest_road_and_keep_approaches_clear(self) -> None:
        routes = civic_approach_routes(self.layout)
        self.assertEqual(len(routes), 4)
        roads = self.layout["road_graph"]["segments"]
        instances = generate_foliage_plan(self.layout)
        for poi_id, start, end in routes:
            self.assertLessEqual(_road_clearance(end[0], end[1], roads), 0.02, poi_id)
            self.assertGreater(math.dist(start, end), 15.0, poi_id)
            self.assertLess(math.dist(start, end), 80.0, poi_id)
            for instance in instances:
                self.assertGreaterEqual(
                    _distance_to_segment(
                        instance.x_m,
                        instance.y_m,
                        list(start),
                        list(end),
                    ),
                    9.0,
                    f"{poi_id}: {instance}",
                )

    def test_fab_sites_are_off_road_and_get_perimeter_driveways(self) -> None:
        radii = {
            "county.commercial_center": 23.0,
            "county.gas_station": 20.0,
            "county.industrial_logistics": 35.0,
        }
        routes = prefab_approach_routes(self.layout)
        self.assertEqual({route[0] for route in routes}, set(radii))
        pois = {poi["poi_id"]: poi for poi in self.layout["points_of_interest"]}
        roads = self.layout["road_graph"]["segments"]
        for poi_id, start, end in routes:
            with self.subTest(poi_id=poi_id):
                center = pois[poi_id]["local_position_m"]
                distance = _road_clearance(*center, roads)
                self.assertGreaterEqual(distance, 35.0)
                self.assertLessEqual(distance, 110.0)
                self.assertAlmostEqual(math.dist(center, start), radii[poi_id], delta=0.02)
                self.assertLessEqual(_road_clearance(*end, roads), 0.02)
                self.assertGreater(math.dist(start, end), 8.0)

    def test_commercial_landscape_uses_clear_buildable_sites(self) -> None:
        instances = generate_foliage_plan(self.layout)
        commercial_trees = [
            item
            for item in instances
            if item.kind == "tree" and item.district_id == "county.commercial_corridor"
        ]
        commercial_shrubs = [
            item
            for item in instances
            if item.kind == "shrub" and item.district_id == "county.commercial_corridor"
        ]
        self.assertGreater(len(commercial_trees), 5)
        self.assertGreaterEqual(len(commercial_shrubs), 50)
        routes = prefab_approach_routes(self.layout)
        roads = self.layout["road_graph"]["segments"]
        for item in commercial_trees + commercial_shrubs:
            self.assertGreaterEqual(_road_clearance(item.x_m, item.y_m, roads), 12.0 if item.kind == "shrub" else 18.0)
            for poi in self.layout["points_of_interest"]:
                if poi["poi_id"] in {
                    "county.commercial_center",
                    "county.gas_station",
                    "county.industrial_logistics",
                }:
                    self.assertGreaterEqual(
                        math.dist((item.x_m, item.y_m), poi["local_position_m"]),
                        25.0 if item.kind == "shrub" else 38.0,
                    )
        for item in instances:
            for poi_id, start, end in routes:
                self.assertGreaterEqual(
                    _distance_to_segment(item.x_m, item.y_m, list(start), list(end)),
                    9.0,
                    f"{poi_id}: {item}",
                )


if __name__ == "__main__":
    unittest.main()
