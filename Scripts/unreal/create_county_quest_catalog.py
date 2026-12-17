"""Create the sandbox quest catalog through Unreal's Python editor tooling.

Run with UnrealEditor-Cmd -run=pythonscript -script=<absolute path>.
The native story seeds the progression gates. Markdown supplies dialogue.
Existing catalog edits are preserved unless COUNTY_REBUILD_QUEST_CATALOG=1.
"""

from __future__ import annotations

import os
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "Scripts"))
from record_quest_voice import DIALOGUE, quest_lines

ASSET_DIR = "/Game/County/Quests"
ASSET_NAME = "DA_CountyQuestCatalog"
TEXT_VALUE = re.compile(r'TEXT\("([^"\\]*)"\)')


def rows(native: str, array_name: str) -> list[tuple[list[str], str | None]]:
    section = native.split(f" {array_name} = {{", 1)[1].split("\n};", 1)[0]
    entries = []
    for row in re.findall(r"\{([^{}]+)\}", section):
        gate = re.search(r"EGate::(\w+)", row)
        entries.append((TEXT_VALUE.findall(row), gate.group(1) if gate else None))
    return entries


def source_lines(folder: str) -> dict[str, list]:
    result = {}
    for path in sorted((DIALOGUE / folder).glob("[0-9]*.md")):
        text = path.read_text(encoding="utf-8")
        quest_id = re.search(r"^\*\*Quest ID:\*\* `([^`]+)`", text, re.MULTILINE)[1]
        if quest_id in result:
            raise ValueError(f"Duplicate quest ID {quest_id} in {folder}")
        result[quest_id] = list(quest_lines(path))
    return result


def build_records() -> dict[str, list[dict]]:
    native = (ROOT / "Source/TP_ThirdPerson/Quests/CountyQuestStory.inl").read_text(encoding="utf-8")
    result = {}
    for folder, array_name in (("dealership", "DefaultDealership"), ("underworld", "DefaultUnderworld"),
                               ("side-stories", "DefaultSideStories")):
        authored = source_lines(folder)
        records = []
        for fields, gate in rows(native, array_name):
            quest_id = fields[0]
            lines = authored.pop(quest_id)
            if gate:
                _, title, speaker, objective, _ = fields
                first, *follow_up = lines
                if first.line_id != quest_id or first.speaker != speaker:
                    raise ValueError(f"{quest_id}: chapter contact or voice ID differs from its native seed")
                records.append(dict(id=quest_id, title=title, speaker=speaker, gate=gate,
                                    objective=objective, line=first.text, follow_up=follow_up))
                continue
            _, title, start, middle, end, *_ = fields
            record = dict(id=quest_id, title=title, start=start, middle=middle, end=end)
            anchors = [next(i for i, line in enumerate(lines) if line.line_id == f"{quest_id}_{n}")
                       for n in range(3)]
            if anchors[0] != 0 or anchors != sorted(anchors):
                raise ValueError(f"{quest_id}: side story voice anchors are out of order")
            for key, begin, finish in zip(("start", "middle", "end"), anchors, [*anchors[1:], len(lines)]):
                first, *follow_up = lines[begin:finish]
                if first.speaker != record[key]:
                    raise ValueError(f"{quest_id}: {key} contact differs from its native seed")
                record[f"{key}_line"] = first.text
                record[f"{key}_follow_up"] = follow_up
            records.append(record)
        if authored:
            raise ValueError(f"{folder}: quest scripts without a native seed: {list(authored)}")
        result[folder.replace("-", "_")] = records
    return result


def main() -> None:
    import unreal

    def make_struct(kind, properties):
        value = kind()
        for key, prop in properties.items():
            value.set_editor_property(key, prop)
        return value

    data = build_records()
    asset_path = f"{ASSET_DIR}/{ASSET_NAME}"
    catalog = unreal.EditorAssetLibrary.load_asset(asset_path) if unreal.EditorAssetLibrary.does_asset_exist(asset_path) else None
    if catalog is not None and os.getenv("COUNTY_REBUILD_QUEST_CATALOG") != "1":
        unreal.log(f"Preserved existing asset {asset_path}")
        return
    typed = {}
    for chain, records in data.items():
        values = []
        for record in records:
            properties = {}
            for key, value in record.items():
                if key.endswith("follow_up"):
                    value = [make_struct(unreal.CountyQuestLine, dict(
                        voice_id=line.line_id, speaker=line.speaker, text=line.text)) for line in value]
                elif key == "gate":
                    enum_name = re.sub(r"(?<!^)(?=[A-Z])", "_", value).upper()
                    value = getattr(unreal.CountyQuestBusinessGate, enum_name)
                properties[key] = value
            kind = unreal.CountySideQuest if chain == "side_stories" else unreal.CountyQuestChapter
            values.append(make_struct(kind, properties))
        typed[chain] = values
    if catalog is None:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.CountyQuestCatalog)
        catalog = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            ASSET_NAME, ASSET_DIR, unreal.CountyQuestCatalog, factory)
    if not catalog:
        raise RuntimeError(f"Could not create {asset_path}")
    for chain, values in typed.items():
        catalog.set_editor_property(chain, values)
    if not unreal.EditorAssetLibrary.save_loaded_asset(catalog, only_if_is_dirty=False):
        raise RuntimeError(f"Could not save {asset_path}")
    unreal.log(f"Saved {sum(map(len, data.values()))} quests to {asset_path}")


if __name__ == "__main__":
    main()
