#!/usr/bin/env python3
"""Source-data checks for the initial campus-centered county layout."""

from __future__ import annotations

import math
import unittest

from validate_county_world_layout import DEFAULT_LAYOUT, load_layout, validate_layout
from render_county_world_layout import render_svg


class CountyWorldLayoutTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.layout = load_layout(DEFAULT_LAYOUT)

    def test_layout_data_passes_structural_validation(self) -> None:
        self.assertEqual([], validate_layout(self.layout))

    def test_existing_sandbox_is_the_layout_origin(self) -> None:
        anchor = self.layout["existing_anchor"]
        self.assertEqual("/Game/County/Maps/Lvl_CountyDrivingSandbox", anchor["map_asset"])
        self.assertEqual([0, 0], anchor["local_position_m"])
        self.assertTrue(anchor["preserve_existing_landscape_and_test_roads"])
        self.assertEqual(
            {"x": -1420, "y": 9021, "z": 568, "basis": "approximate centroid of the four saved PlayerStarts"},
            self.layout["coordinate_frame"]["unreal_world_origin_cm"],
        )

    def test_county_bounds_are_five_kilometers_around_the_sandbox_origin(self) -> None:
        world = self.layout["world"]
        self.assertEqual((5000, 5000), (world["width_m"], world["length_m"]))
        self.assertEqual([14, -90], world["center_local_m"])
        self.assertEqual(
            {"min_x": -2486, "max_x": 2514, "min_y": -2590, "max_y": 2410},
            world["bounds_local_m"],
        )

    def test_primary_road_graph_has_two_highway_access_points(self) -> None:
        graph = self.layout["road_graph"]
        self.assertEqual(2, len(graph["highway_access_nodes"]))
        self.assertTrue(
            all(
                self._node_by_id(node_id)["kind"] == "highway_interchange"
                for node_id in graph["highway_access_nodes"]
            )
        )

    def test_civic_pois_are_reserved_in_the_campus_adjacent_public_district(self) -> None:
        pois = {poi["poi_id"]: poi for poi in self.layout["points_of_interest"]}
        civic_boundary = next(
            district["boundary_local_m"]
            for district in self.layout["districts"]
            if district["district_id"] == "county.downtown_civic"
        )
        from county_world_setdressing import _point_in_polygon

        for poi_id in (
            "county.town_hall",
            "county.police_station",
            "county.courthouse",
            "county.jail",
        ):
            self.assertEqual(
                "planned_v1_walkable_civic_building",
                pois[poi_id]["status"],
            )
            self.assertLess(math.dist(pois[poi_id]["local_position_m"], (0.0, 0.0)), 500.0)
            self.assertTrue(_point_in_polygon(*pois[poi_id]["local_position_m"], civic_boundary))

    def test_every_authored_building_site_is_within_500_m_of_spawn(self) -> None:
        building_categories = {"civic", "commercial", "industrial"}
        for poi in self.layout["points_of_interest"]:
            if poi["category"] not in building_categories:
                continue
            self.assertLessEqual(
                math.dist(poi["local_position_m"], (0.0, 0.0)),
                500.0,
                poi["poi_id"],
            )

    def test_runtime_gameplay_is_not_claimed_for_planned_sites(self) -> None:
        pois = {poi["poi_id"]: poi for poi in self.layout["points_of_interest"]}
        self.assertEqual(
            "planned_interaction_not_implemented",
            pois["county.gas_station"]["status"],
        )

    def test_layout_diagram_is_deterministic_and_marks_unbuilt_content(self) -> None:
        first = render_svg(self.layout)
        self.assertEqual(first, render_svg(self.layout))
        self.assertIn("not yet generated in Unreal", first)
        self.assertIn("Training Campus", first)

    def _node_by_id(self, node_id: str) -> dict[str, object]:
        return next(
            node
            for node in self.layout["road_graph"]["nodes"]
            if node["node_id"] == node_id
        )


if __name__ == "__main__":
    unittest.main()
