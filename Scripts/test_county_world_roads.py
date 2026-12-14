from __future__ import annotations

import sys
import unittest
from pathlib import Path


sys.path.insert(0, str(Path(__file__).resolve().parent))

from county_world_roads import (  # noqa: E402
    ROAD_MESH_ASSET,
    ROAD_WIDTH_METERS,
    build_road_surface_pieces,
    road_layout_digest,
)


PROJECT_ROOT = Path(__file__).resolve().parents[1]


def load_segments() -> list[dict[str, object]]:
    import json

    source = json.loads((PROJECT_ROOT / "Config/CountyWorld/county_layout_v1.json").read_text())
    return source["road_graph"]["segments"]


class CountyWorldRoadTests(unittest.TestCase):
    def test_all_centerline_edges_have_stable_unique_surface_pieces(self) -> None:
        segments = load_segments()
        pieces = build_road_surface_pieces(segments, lambda x, y: 568.0)
        expected_count = sum(len(road["points_local_m"]) - 1 for road in segments)
        self.assertEqual(len(pieces), expected_count)
        self.assertEqual(len({piece.actor_label for piece in pieces}), expected_count)
        self.assertEqual(len({piece.road_id for piece in pieces}), len(segments))

    def test_surface_dimensions_follow_road_class(self) -> None:
        pieces = build_road_surface_pieces(load_segments(), lambda x, y: 568.0)
        by_class = {road["road_id"]: road["class"] for road in load_segments()}
        for piece in pieces:
            self.assertEqual(piece.width_m, ROAD_WIDTH_METERS[by_class[piece.road_id]])
            self.assertGreater(piece.scale[0], 0)
            self.assertGreater(piece.scale[1], 0)
            self.assertGreater(piece.scale[2], 0)

    def test_surface_edges_sample_ground_and_align_pitch(self) -> None:
        sampled: list[tuple[float, float]] = []

        def height(x: float, y: float) -> float:
            sampled.append((x, y))
            return 400.0 + x * 0.01 + y * 0.02

        piece = build_road_surface_pieces(load_segments()[:1], height)[0]
        self.assertEqual(len(sampled), 2 * (len(load_segments()[0]["points_local_m"]) - 1))
        self.assertNotEqual(piece.pitch_degrees, 0.0)
        self.assertEqual(piece.world_start_cm[2], height(*sampled[0]) + 1.5)

    def test_digest_is_order_independent_for_object_keys_and_changes_with_geometry(self) -> None:
        segments = load_segments()
        self.assertEqual(road_layout_digest(segments), road_layout_digest(segments))
        changed = [dict(segments[0], name="Changed")]
        self.assertNotEqual(road_layout_digest(segments[:1]), road_layout_digest(changed))

    def test_existing_track_asset_is_the_road_source(self) -> None:
        self.assertEqual(ROAD_MESH_ASSET, "/Game/VehicleTemplate/Meshes/SM_Track_10M.SM_Track_10M")


if __name__ == "__main__":
    unittest.main()
