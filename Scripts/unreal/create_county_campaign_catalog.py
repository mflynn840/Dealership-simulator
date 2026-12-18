"""Build the runtime campaign catalog from native gates and authored Markdown.

Run from the Windows UE 5.9 Editor command line with this project open:
  UnrealEditor-Cmd.exe EnterpriseCounty.uproject -run=pythonscript -script=<this file>

The native campaign source remains authoritative for progression gates and choices;
Docs/storyline/dialogue/campaigns is authoritative for spoken lines and voice IDs.
Set COUNTY_REBUILD_CAMPAIGN_CATALOG=1 to replace an existing generated asset.
"""

from __future__ import annotations

import os
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "Scripts"))
from record_quest_voice import quest_lines

ASSET_DIR = "/Game/County/Quests"
ASSET_NAME = "DA_CountyCampaignCatalog"
TEXT_VALUE = re.compile(r'TEXT\("([^"\\]*)"\)')


def enum_python_name(native_name: str) -> str:
    return re.sub(r"([a-z0-9])([A-Z])", r"\1_\2", native_name).upper()


def native_chapters() -> list[dict]:
    source = (ROOT / "Source/TP_ThirdPerson/Quests/CountyCampaignStory.inl").read_text(encoding="utf-8")
    result = []
    for row in re.findall(r"\{([^{}]+)\}", source):
        if "ECountyCampaignDomain::" not in row:
            continue
        strings = TEXT_VALUE.findall(row)
        domain = re.search(r"ECountyCampaignDomain::(\w+)", row)
        business = re.search(r"ECountyBusinessType::(\w+)", row)
        loops = re.search(r"ECountyBusinessType::\w+\s*,\s*(\d+)\s*$", row)
        if len(strings) != 10 or not domain or not business or not loops:
            raise ValueError(f"Could not parse campaign metadata row: {row}")
        result.append({
            "chapter_id": strings[0],
            "campaign_id": strings[1],
            "campaign_title": strings[2],
            "chapter_title": strings[3],
            "contact_name": strings[4],
            "location": strings[5],
            "objective": strings[6],
            "choice_a": strings[7],
            "choice_b": strings[8],
            "consequence_summary": strings[9],
            "domain": domain.group(1),
            "business_type": business.group(1),
            "required_loops": int(loops.group(1)),
        })
    if len(result) != 81 or len({row["chapter_id"] for row in result}) != 81:
        raise ValueError(f"Expected 81 unique native campaign chapters, found {len(result)}")
    return result


def authored_dialogue() -> dict[str, list]:
    folder = ROOT / "Docs/storyline/dialogue/campaigns"
    result = {}
    for path in sorted(folder.rglob("[0-9]*.md")):
        text = path.read_text(encoding="utf-8")
        match = re.search(r"^- Quest ID:\s*`?([^`\r\n]+)`?\s*$", text, re.MULTILINE)
        if not match:
            raise ValueError(f"Campaign script has no Quest ID: {path.relative_to(ROOT)}")
        chapter_id = match.group(1)
        if chapter_id in result:
            raise ValueError(f"Duplicate campaign script ID: {chapter_id}")
        lines = list(quest_lines(path))
        if len(lines) != 4:
            raise ValueError(f"{chapter_id}: expected 4 dialogue lines, found {len(lines)}")
        for index, line in enumerate(lines, start=1):
            if line.line_id != f"{chapter_id}-{index:02d}":
                raise ValueError(f"{chapter_id}: expected voice ID {chapter_id}-{index:02d}, got {line.line_id}")
        result[chapter_id] = lines
    if len(result) != 81:
        raise ValueError(f"Expected 81 authored campaign scripts, found {len(result)}")
    return result


def build_records() -> list[dict]:
    dialogue = authored_dialogue()
    records = native_chapters()
    used_voices = set()
    for record in records:
        chapter_id = record["chapter_id"]
        lines = dialogue.pop(chapter_id, None)
        if lines is None:
            raise ValueError(f"No authored Markdown dialogue for native chapter {chapter_id}")
        record["dialogue"] = [
            {"voice_id": line.line_id, "speaker": line.speaker, "text": line.text}
            for line in lines
        ]
        for line in lines:
            voice_path = line.asset_name.lower().replace("-", "_")
            if voice_path in used_voices:
                raise ValueError(f"Duplicate QuestVoice asset ID: {voice_path}")
            used_voices.add(voice_path)
    if dialogue:
        raise ValueError(f"Campaign scripts without native progression rows: {sorted(dialogue)}")
    return records


def dry_run(records: list[dict]) -> None:
    campaigns: dict[str, int] = {}
    for record in records:
        campaigns[record["campaign_id"]] = campaigns.get(record["campaign_id"], 0) + 1
    print(f"Campaign records: {len(records)} across {len(campaigns)} campaigns")
    print(f"Dialogue lines: {sum(len(record['dialogue']) for record in records)}")
    print(f"Unique voice assets: {sum(len(record['dialogue']) for record in records)}")
    missing = []
    for record in records:
        for line in record["dialogue"]:
            asset_name = "VO_" + line["voice_id"].lower().replace("-", "_")
            path = ROOT / "Content/County/Audio/QuestVoice" / f"{asset_name}.uasset"
            if not path.is_file():
                missing.append(path.relative_to(ROOT).as_posix())
    if missing:
        raise FileNotFoundError(f"{len(missing)} campaign SoundWave assets are missing; first: {missing[0]}")
    print("Imported campaign SoundWaves: 324/324 present")
    for campaign_id, count in campaigns.items():
        print(f"{campaign_id}: {count} chapters")


def main() -> None:
    records = build_records()
    if "--dry-run" in sys.argv:
        dry_run(records)
        return

    import unreal

    asset_path = f"{ASSET_DIR}/{ASSET_NAME}"
    exists = unreal.EditorAssetLibrary.does_asset_exist(asset_path)
    if exists and os.getenv("COUNTY_REBUILD_CAMPAIGN_CATALOG") != "1":
        unreal.log_warning(f"Preserved existing asset {asset_path}; set COUNTY_REBUILD_CAMPAIGN_CATALOG=1 to rebuild it.")
        return

    values = []
    for record in records:
        props = dict(record)
        props["domain"] = getattr(unreal.CountyCampaignDomain, enum_python_name(record["domain"]))
        props["business_type"] = getattr(unreal.CountyBusinessType, enum_python_name(record["business_type"]))
        props["dialogue"] = []
        for line in record["dialogue"]:
            typed_line = unreal.CountyQuestLine()
            typed_line.set_editor_property("voice_id", line["voice_id"])
            typed_line.set_editor_property("speaker", line["speaker"])
            typed_line.set_editor_property("text", line["text"])
            props["dialogue"].append(typed_line)
        chapter = unreal.CountyCampaignChapterDef()
        for name, value in props.items():
            chapter.set_editor_property(name, value)
        values.append(chapter)

    catalog = unreal.EditorAssetLibrary.load_asset(asset_path) if exists else None
    if catalog is None:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.CountyCampaignCatalog)
        catalog = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            ASSET_NAME, ASSET_DIR, unreal.CountyCampaignCatalog, factory)
    if not catalog:
        raise RuntimeError(f"Could not create {asset_path}")
    catalog.set_editor_property("chapters", values)
    if not unreal.EditorAssetLibrary.save_loaded_asset(catalog, only_if_is_dirty=False):
        raise RuntimeError(f"Could not save {asset_path}")
    unreal.log(f"Saved {len(records)} campaign chapters and 324 dialogue lines to {asset_path}")


if __name__ == "__main__":
    main()
