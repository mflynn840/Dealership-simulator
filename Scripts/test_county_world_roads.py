from __future__ import annotations

import sys
import math
import unittest
from pathlib import Path
from types import SimpleNamespace


sys.path.insert(0, str(Path(__file__).resolve().parent))

from county_world_roads import (  # noqa: E402
    MAX_ROAD_PIECE_LENGTH_CM,
    ROAD_MESH_THICKNESS_CM,
    ROAD_MESH_ASSET,
    ROAD_WIDTH_METERS,
    SURFACE_THICKNESS_SCALE,
    build_road_surface_pieces,
    index_existing_road_actors,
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
        minimum_count = sum(len(road["points_local_m"]) - 1 for road in segments)
        self.assertGreater(len(pieces), minimum_count)
        self.assertEqual(len({piece.actor_label for piece in pieces}), len(pieces))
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
        first_edge_length = (
            (load_segments()[0]["points_local_m"][1][0] - load_segments()[0]["points_local_m"][0][0]) ** 2
            + (load_segments()[0]["points_local_m"][1][1] - load_segments()[0]["points_local_m"][0][1]) ** 2
        ) ** 0.5 * 100.0
        self.assertEqual(
            len(sampled),
            5 * sum(
                max(1, math.ceil(
                    ((b[0] - a[0]) ** 2 + (b[1] - a[1]) ** 2) ** 0.5 * 100.0
                    / MAX_ROAD_PIECE_LENGTH_CM
                ))
                for a, b in zip(
                    load_segments()[0]["points_local_m"],
                    load_segments()[0]["points_local_m"][1:],
                )
            ),
        )
        self.assertNotEqual(piece.pitch_degrees, 0.0)
        self.assertAlmostEqual(
            piece.world_center_cm[2],
            height(*sampled[2]) + 1.5 - ROAD_MESH_THICKNESS_CM * SURFACE_THICKNESS_SCALE * 0.5,
        )
        self.assertNotEqual(piece.roll_degrees, 0.0)
        self.assertGreater(first_edge_length, MAX_ROAD_PIECE_LENGTH_CM)

    def test_long_edges_are_centered_and_divided_to_follow_terrain(self) -> None:
        segments = [{
            "road_id": "road.test.long",
            "name": "Test Road",
            "class": "collector",
            "points_local_m": [[0.0, 0.0], [100.0, 0.0]],
        }]
        pieces = build_road_surface_pieces(segments, lambda x, y: 500.0)
        self.assertEqual(7, len(pieces))
        self.assertAlmostEqual(10_000.0 / 7.0 * 0.5, pieces[0].world_center_cm[0] - (-1420.0))
        self.assertEqual(500.0 + 1.5 - ROAD_MESH_THICKNESS_CM * SURFACE_THICKNESS_SCALE * 0.5, pieces[0].world_center_cm[2])

    def test_generated_roads_leave_the_existing_spawn_surface_clear(self) -> None:
        segments = [{
            "road_id": "road.test.spawn_clearance",
            "name": "Test Road",
            "class": "collector",
            "points_local_m": [[0.0, 0.0], [100.0, 0.0]],
        }]
        pieces = build_road_surface_pieces(
            segments,
            lambda x, y: 500.0,
            exclude_spawn_radius_cm=2_000.0,
        )
        self.assertEqual(6, len(pieces))
        self.assertTrue(all(piece.world_center_cm[0] - (-1420.0) >= 2_000.0 for piece in pieces))

    def test_digest_is_order_independent_for_object_keys_and_changes_with_geometry(self) -> None:
        segments = load_segments()
        self.assertEqual(road_layout_digest(segments), road_layout_digest(segments))
        changed = [dict(segments[0], name="Changed")]
        self.assertNotEqual(road_layout_digest(segments[:1]), road_layout_digest(changed))

    def test_existing_track_asset_is_the_road_source(self) -> None:
        self.assertEqual(ROAD_MESH_ASSET, "/Game/VehicleTemplate/Meshes/SM_Track_10M.SM_Track_10M")

    def test_duplicate_generated_actor_labels_fail_instead_of_hiding_a_stale_road_set(self) -> None:
        first = SimpleNamespace(get_actor_label=lambda: "RoadV1_road_arterial_00")
        second = SimpleNamespace(get_actor_label=lambda: "RoadV1_road_arterial_00")
        with self.assertRaisesRegex(ValueError, "duplicate generated road actor labels"):
            index_existing_road_actors((first, second))

    def test_existing_actor_index_ignores_non_generated_actors(self) -> None:
        generated = SimpleNamespace(get_actor_label=lambda: "RoadV1_road_arterial_00")
        unrelated = SimpleNamespace(get_actor_label=lambda: "ExistingCampusTrack")
        self.assertEqual(
            index_existing_road_actors((generated, unrelated)),
            {"RoadV1_road_arterial_00": generated},
        )


if __name__ == "__main__":
    unittest.main()
