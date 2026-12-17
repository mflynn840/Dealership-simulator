import unittest

from unreal.create_county_quest_catalog import build_records, source_lines


class CountyQuestCatalogTests(unittest.TestCase):
    def test_authored_voice_lines_have_unique_cooked_asset_paths(self):
        lines = [
            line
            for folder in ("dealership", "side-stories", "underworld")
            for transcript in source_lines(folder).values()
            for line in transcript
        ]
        self.assertEqual(len(lines), len({line.asset_name for line in lines}))

    def test_progression_anchors_preserve_authored_dialogue_order(self):
        records = build_records()
        self.assertEqual({key: len(value) for key, value in records.items()},
                         {"dealership": 26, "underworld": 5, "side_stories": 10})
        for folder, key in (("dealership", "dealership"), ("underworld", "underworld"),
                            ("side-stories", "side_stories")):
            transcripts = source_lines(folder)
            for record in records[key]:
                with self.subTest(quest=record["id"]):
                    if key == "side_stories":
                        text = []
                        for contact in ("start", "middle", "end"):
                            text.append(record[f"{contact}_line"])
                            text.extend(line.text for line in record[f"{contact}_follow_up"])
                    else:
                        text = [record["line"], *(line.text for line in record["follow_up"])]
                    self.assertEqual(text, [line.text for line in transcripts[record["id"]]])


if __name__ == "__main__":
    unittest.main()
