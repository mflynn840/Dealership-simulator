from __future__ import annotations

import json
import sys
import unittest
from pathlib import Path


sys.path.insert(0, str(Path(__file__).resolve().parent))

from county_forest_expansion import generate_forest_expansion_plan  # noqa: E402
from county_world_setdressing import _point_in_polygon, _road_clearance  # noqa: E402
from county_world_water import basins_from_layout  # noqa: E402


PROJECT_ROOT = Path(__file__).resolve().parents[1]


class CountyForestExpansionTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.layout = json.loads(
            (PROJECT_ROOT / "Config/CountyWorld/county_layout_v1.json").read_text(encoding="utf-8")
        )
        cls.plan = generate_forest_expansion_plan(cls.layout)

    def test_plan_is_repeatable_and_expands_forest_and_town_greenery(self) -> None:
        self.assertEqual(self.plan, generate_forest_expansion_plan(self.layout))
        counts = {kind: len(placements) for kind, placements in self.plan.items()}
        self.assertGreater(counts["tree"], 20_000)
        self.assertLess(counts["tree"], 25_000)
        self.assertGreater(counts["grass"], 210_000)
        self.assertLess(counts["grass"], 250_000)
        self.assertGreater(counts["bush"], 6_000)
        self.assertLess(counts["bush"], 7_000)
        self.assertGreater(counts["rock"], 900)
        self.assertLess(counts["rock"], 1_300)

        trees = self.plan["tree"]
        grass = self.plan["grass"]
        self.assertGreater(sum(item.district_id == "county.north_forest" for item in trees), 14_000)
        self.assertGreater(sum(item.district_id == "county.north_residential" for item in trees), 3_000)
        self.assertGreater(sum(item.district_id == "county.downtown_civic" for item in trees), 90)
        self.assertGreater(sum(item.district_id == "county.downtown_civic" for item in grass), 2_000)
        self.assertGreater(
            sum(item.district_id == "county.downtown_civic" for item in self.plan["bush"]), 60
        )
        self.assertEqual({item.mesh_index for item in trees}, set(range(28)))
        self.assertEqual({item.mesh_index for item in grass}, set(range(3)))
        self.assertEqual({item.mesh_index for item in self.plan["bush"]}, set(range(3)))
        self.assertEqual({item.mesh_index for item in self.plan["rock"]}, set(range(3)))

    def test_all_placements_remain_inside_districts_and_clear_roads_water_and_access(self) -> None:
        boundaries = {row["district_id"]: row["boundary_local_m"] for row in self.layout["districts"]}
        roads = self.layout["road_graph"]["segments"]
        basins = basins_from_layout(self.layout)
        min_road_clearance = {"tree": 13.0, "grass": 7.5, "bush": 10.0, "rock": 25.0}
        min_water_ratio = {"tree": 1.12, "grass": 1.035, "bush": 1.04, "rock": 1.13}

        for kind, placements in self.plan.items():
            for item in placements:
                with self.subTest(kind=kind, district=item.district_id):
                    self.assertTrue(
                        _point_in_polygon(item.x_m, item.y_m, boundaries[item.district_id]), item
                    )
                    self.assertGreaterEqual(
                        _road_clearance(item.x_m, item.y_m, roads),
                        min_road_clearance[kind],
                    )
                    self.assertTrue(
                        all(
                            basin.shore_distance(item.x_m, item.y_m) >= min_water_ratio[kind]
                            for basin in basins
                        ),
                        item,
                    )
                    self.assertGreater(item.scale, 0.0)
                    self.assertTrue(0.0 <= item.yaw_degrees < 360.0)

    def test_dealership_showroom_apron_is_clear_of_generated_vegetation(self) -> None:
        showroom = next(
            row for row in self.layout["points_of_interest"]
            if row["poi_id"] == "county.vehicle_dealership_showroom"
        )
        center_x, center_y = showroom["local_position_m"]
        half_x, half_y = showroom["vegetation_exclusion_half_extents_m"]
        for kind, placements in self.plan.items():
            inside = [
                item for item in placements
                if abs(item.x_m - center_x) <= half_x and abs(item.y_m - center_y) <= half_y
            ]
            self.assertEqual(inside, [], f"{kind} entered the paved showroom clearing")


if __name__ == "__main__":
    unittest.main()
