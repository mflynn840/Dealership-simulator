"""Validation for selected, licensed Fab scene extracts used by County World."""

from __future__ import annotations

import json
import math
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
LAYOUT = ROOT / "Config/CountyWorld/county_layout_v1.json"
PREFABS = ROOT / "Config/CountyWorld/prefabs"

SCENES = {
    "car_dealer_layout.json": ("county.commercial_center", "/Game/Car_Dealer/Meshes/"),
    "gas_station_layout.json": ("county.gas_station", "/Game/Modern_Gas_Station/Meshes/"),
    "factory_layout.json": ("county.industrial_logistics", "/Game/Factory_Pack_V1/Meshes/"),
}


class CountyWorldPrefabTests(unittest.TestCase):
    def test_each_scene_is_cc_by_and_uses_its_expected_source(self) -> None:
        for filename, (_, source_root) in SCENES.items():
            with self.subTest(filename=filename):
                scene = json.loads((PREFABS / filename).read_text(encoding="utf-8"))
                self.assertEqual(scene["source_license"], "CC-BY 4.0")
                self.assertGreater(scene["actor_count"], 0)
                self.assertTrue(scene["mesh_paths"])
                self.assertTrue(all(path.startswith(source_root) for path in scene["mesh_paths"]))

    def test_layouts_reference_every_mesh_and_have_finite_transforms(self) -> None:
        for filename, (_, source_root) in SCENES.items():
            with self.subTest(filename=filename):
                scene = json.loads((PREFABS / filename).read_text(encoding="utf-8"))
                actors = scene["actors"]
                actor_meshes = {actor["mesh"] for actor in actors}
                declared_meshes = set(scene["mesh_paths"])
                self.assertEqual(actor_meshes, declared_meshes)
                self.assertEqual(len(actors), scene["actor_count"])
                for actor in actors:
                    self.assertTrue(actor["mesh"].startswith(source_root))
                    values = (
                        *actor["translation_cm"],
                        *actor["rotation_deg"],
                        *actor["scale"],
                    )
                    self.assertTrue(all(math.isfinite(value) for value in values))
                    self.assertTrue(all(value > 0.0 for value in actor["scale"]))

    def test_scene_sites_are_registered_in_the_county_layout(self) -> None:
        layout = json.loads(LAYOUT.read_text(encoding="utf-8"))
        pois = {poi["poi_id"]: poi for poi in layout["points_of_interest"]}
        for filename, (poi_id, _) in SCENES.items():
            with self.subTest(filename=filename):
                self.assertIn(poi_id, pois)
                self.assertIn(pois[poi_id]["category"], {"commercial", "industrial"})


if __name__ == "__main__":
    unittest.main()
