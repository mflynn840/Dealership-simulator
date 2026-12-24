#!/usr/bin/env python3
"""Render authored County dialogue to local Qwen3-TTS WAV sources.

Input is Markdown in Docs/storyline/dialogue plus the canonical orientation
script. This is an authoring tool only; it has no Unreal runtime dependency.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
from dataclasses import dataclass
from datetime import datetime, timezone
from importlib.metadata import version
from pathlib import Path
from typing import Iterable

ROOT = Path(__file__).resolve().parents[1]
DIALOGUE = ROOT / "Docs/storyline/dialogue"
TUTORIAL = ROOT / "Docs/plan/tutorial/introductory_script.md"
PROFILES_PATH = ROOT / "Scripts/data/quest_voice_profiles.json"
OUTPUT = ROOT / "Assets/Source/GameAudio/Voice"
MODEL_ID = "Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign"
LINE_HEADER = re.compile(r"^###\s+\[([^]]+)\]\s+([a-z0-9_-]+)\s*\|\s*(.*?)\s*$", re.I)
SPEECH_LINE = re.compile(r"^\*\*([^*]+):\*\*\s*(.+?)\s*$")
TABLE_ROW = re.compile(r"^\|\s*(.*?)\s*\|\s*(.*?)\s*\|\s*$")
SAFE = re.compile(r"[^A-Za-z0-9_-]+")


@dataclass(frozen=True)
class Line:
    line_id: str
    speaker: str
    direction: str
    text: str
    source: str
    kind: str
    output: str
    asset_name: str


def safe_name(value: str) -> str:
    return SAFE.sub("_", value.strip()).strip("_")


def quest_lines(path: Path) -> Iterable[Line]:
    campaign = path.parent.name
    quest_id = path.stem
    in_dialogue = False
    current: tuple[str, str, str] | None = None
    body: list[str] = []
    line_number = 0

    def flush() -> Line | None:
        if current is None:
            return None
        line_id, speaker, direction = current
        text = " ".join(part.strip() for part in body if part.strip())
        if not text:
            return None
        filename = f"VO_{safe_name(line_id).lower().replace('-', '_')}.wav"
        rel = Path("Quest") / campaign / quest_id / filename
        return Line(line_id, speaker.lower(), direction, text, f"{path.relative_to(ROOT)}:{line_number}", "quest", rel.as_posix(), filename[:-4])

    for line_number, raw in enumerate(path.read_text(encoding="utf-8").splitlines(), start=1):
        if raw.strip() == "## Dialogue":
            in_dialogue = True
            continue
        if raw.startswith("## ") and in_dialogue:
            break
        if not in_dialogue:
            continue
        match = LINE_HEADER.match(raw)
        if match:
            previous = flush()
            if previous:
                yield previous
            current = (match.group(1), match.group(2), match.group(3))
            body = []
        elif current is not None and raw.strip() and not raw.startswith("<!--"):
            body.append(raw.strip())
        elif current is not None and not raw.strip() and body:
            body.append("")
    final = flush()
    if final:
        yield final


def structured_lines(path: Path, kind: str, group: str) -> Iterable[Line]:
    current: tuple[str, str, str, int] | None = None
    body: list[str] = []
    line_number = 0

    def flush() -> Line | None:
        if current is None:
            return None
        line_id, speaker, direction, source_line = current
        text = " ".join(part.strip() for part in body if part.strip())
        if not text:
            return None
        asset_name = line_id
        rel = Path(group) / f"{asset_name}.wav"
        return Line(line_id, speaker.lower(), direction, text, f"{path.relative_to(ROOT)}:{source_line}", kind, rel.as_posix(), asset_name)

    for line_number, raw in enumerate(path.read_text(encoding="utf-8").splitlines(), start=1):
        if raw.startswith("## "):
            continue
        match = LINE_HEADER.match(raw)
        if match:
            previous = flush()
            if previous:
                yield previous
            current = (match.group(1), match.group(2), match.group(3), line_number)
            body = []
        elif current is not None and raw.strip() and not raw.startswith("<!--"):
            body.append(raw.strip())
        elif current is not None and not raw.strip() and body:
            body.append("")
    final = flush()
    if final:
        yield final


def tutorial_lines() -> Iterable[Line]:
    text = TUTORIAL.read_text(encoding="utf-8").splitlines()
    section = "opening"
    section_counts: dict[str, int] = {}
    in_context = False
    for line_number, raw in enumerate(text, start=1):
        heading = re.match(r"^#{2,3}\s+(.+?)\s*$", raw)
        if heading:
            section = safe_name(heading.group(1).split("|")[-1].strip(" `()" )).lower() or "tutorial"
            in_context = section == "contextual_dialogue_library"
            continue
        if in_context:
            row = TABLE_ROW.match(raw)
            if row and row.group(1).strip().lower() not in {"situation", "---"}:
                situation, utterance = row.group(1).strip(), row.group(2).strip()
                if not utterance or utterance.startswith("---"):
                    continue
                stem = f"Alex_Context_{safe_name(situation)}"
                rel = Path("Tutorial") / f"{stem}.wav"
                yield Line(stem, "alex", "natural contextual response, concise and friendly", utterance, f"{TUTORIAL.relative_to(ROOT)}:{line_number}", "tutorial", rel.as_posix(), stem)
            continue
        match = SPEECH_LINE.match(raw)
        if not match:
            continue
        actor, utterance = match.group(1).strip(), match.group(2).strip()
        base_actor = actor.split(",", 1)[0].strip().lower()
        if base_actor != "alex":
            continue  # Player-selected, typed, or microphone replies are never synthesized.
        branch = safe_name(actor.partition(",")[2]).lower() if "," in actor else ""
        key = f"{section}_{branch}".strip("_")
        section_counts[key] = section_counts.get(key, 0) + 1
        stem = f"Alex_{safe_name(key)}_{section_counts[key]:02d}"
        rel = Path("Tutorial") / f"{stem}.wav"
        yield Line(stem, "alex", "natural orientation-guide delivery; conversational pace, clear and unhurried", utterance, f"{TUTORIAL.relative_to(ROOT)}:{line_number}", "tutorial", rel.as_posix(), stem)


def collect_lines(args: argparse.Namespace) -> list[Line]:
    lines: list[Line] = []
    for path in sorted(DIALOGUE.rglob("*.md")):
        if path.name.lower() == "readme.md":
            continue
        if path.parent.name != "interactions":
            # Quest material is intentionally discovered recursively so
            # future business, civic, support-role, and scenario campaigns
            # remain ordinary Markdown sources rather than hard-coded cases.
            parsed = list(quest_lines(path))
            if args.only_quest and path.stem != args.only_quest:
                continue
            lines.extend(parsed)
        elif path.parent.name == "interactions":
            if not args.exclude_interactions and not args.only_quest:
                group = {
                    "radio-broadcasts.md": "Radio",
                    "business-mentor.md": "Tutorial",
                    "opening.md": "Opening",
                }.get(path.name, "Interactions")
                lines.extend(structured_lines(path, "radio" if group == "Radio" else "interaction", group))
    if not args.exclude_tutorial and not args.only_quest:
        lines.extend(tutorial_lines())
    return lines


def validate(lines: list[Line], profiles: dict[str, str]) -> None:
    seen: set[str] = set()
    files: set[str] = set()
    quest_asset_names: set[str] = set()
    missing_profiles: set[str] = set()
    for line in lines:
        identity = f"{line.kind}:{line.line_id}"
        if identity in seen:
            raise ValueError(f"Duplicate transcript ID: {identity}")
        seen.add(identity)
        output = line.output.casefold()
        if output in files:
            raise ValueError(f"Duplicate output WAV path: {line.output}")
        files.add(output)
        if line.kind == "quest":
            if line.asset_name.casefold() in quest_asset_names:
                raise ValueError(f"Quest voice IDs must be unique in Unreal's flat QuestVoice folder: {line.asset_name}")
            quest_asset_names.add(line.asset_name.casefold())
        if line.speaker not in profiles:
            missing_profiles.add(line.speaker)
        if not line.text.strip():
            raise ValueError(f"Empty spoken text: {identity}")
    if missing_profiles:
        raise ValueError(f"No fictional voice profiles for: {', '.join(sorted(missing_profiles))}")


def write_wav(path: Path, samples, sample_rate: int) -> None:
    import numpy as np
    import soundfile as sf

    audio = np.asarray(samples, dtype=np.float32).squeeze()
    if audio.ndim != 1 or audio.size < int(sample_rate * 0.2):
        raise RuntimeError(f"Qwen returned invalid/short audio for {path}")
    if not np.isfinite(audio).all() or float(np.max(np.abs(audio))) < 1.0e-4:
        raise RuntimeError(f"Qwen returned silent or non-finite audio for {path}")
    path.parent.mkdir(parents=True, exist_ok=True)
    sf.write(path, audio, sample_rate, subtype="PCM_16")


def loaded_revision() -> str | None:
    try:
        from huggingface_hub import scan_cache_dir

        for repo in scan_cache_dir().repos:
            if repo.repo_id == MODEL_ID and repo.refs.get("main"):
                revision = repo.refs["main"]
                return getattr(revision, "commit_hash", str(revision))
    except Exception:
        pass
    return None


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dry-run", action="store_true", help="validate transcripts and list output paths without loading the model")
    parser.add_argument("--limit", type=int, help="render only the first N transcript lines")
    parser.add_argument("--only-quest", help="render one quest by filename stem, for example first-key")
    parser.add_argument("--only-line", action="append", help="render a transcript line by its stable ID; repeatable")
    parser.add_argument("--offline", action="store_true", help="load the model from the local cache without contacting the Hub")
    parser.add_argument("--exclude-tutorial", action="store_true", help="skip the orientation guide speech")
    parser.add_argument("--exclude-interactions", action="store_true", help="skip business mentor and radio speech")
    parser.add_argument("--overwrite", action="store_true", help="replace existing takes")
    parser.add_argument("--output-dir", type=Path, default=OUTPUT, help="voice source directory")
    args = parser.parse_args()

    profiles = json.loads(PROFILES_PATH.read_text(encoding="utf-8"))
    lines = collect_lines(args)
    validate(lines, profiles)
    if args.only_line:
        requested = set(args.only_line)
        lines = [line for line in lines if line.line_id in requested]
        if sorted(line.line_id for line in lines) != sorted(requested):
            parser.error("each --only-line must identify exactly one transcript line")
    if args.limit is not None:
        if args.limit < 1:
            parser.error("--limit must be a positive integer")
        lines = lines[: args.limit]
    print(f"Transcript lines: {len(lines)}")
    print(f"Speakers: {', '.join(sorted({line.speaker for line in lines}))}")
    for line in lines:
        print(f"{line.kind:11} {line.line_id:38} {line.output}")
    if args.dry_run:
        return 0

    try:
        import torch
        from qwen_tts import Qwen3TTSModel
    except ImportError as exc:
        raise SystemExit("Qwen voice environment is missing. Run Scripts/setup_quest_voice_env.sh") from exc

    if not torch.cuda.is_available():
        raise SystemExit("Qwen3-TTS recording requires CUDA for the configured local GPU workflow.")
    dtype = torch.bfloat16 if torch.cuda.is_bf16_supported() else torch.float16
    print(f"Loading {MODEL_ID} on {torch.cuda.get_device_name(0)} ({dtype})", flush=True)
    model_path = MODEL_ID
    if args.offline:
        from huggingface_hub import snapshot_download

        model_path = snapshot_download(MODEL_ID, local_files_only=True)
    model = Qwen3TTSModel.from_pretrained(model_path, device_map="cuda:0", dtype=dtype)
    package_version = version("qwen-tts")
    rendered = 0
    skipped = 0
    manifest_path = args.output_dir / "recording_manifest.json"
    manifest: dict = {
        "created_utc": datetime.now(timezone.utc).isoformat(),
        "purpose": "fictional game dialogue and original sound audio for Enterprise County",
        "model": MODEL_ID,
        "model_revision": loaded_revision(),
        "model_license": "Apache-2.0 (per official Qwen Hugging Face model card)",
        "package": "qwen-tts",
        "package_version": package_version,
        "operator": "local project authoring workflow",
        "generation_mode": "local CUDA VoiceDesign; no remote TTS service",
        "identity_basis": "fictional profiles authored in Scripts/data/quest_voice_profiles.json; no real-person voice samples or cloning",
        "prompt_hash_algorithm": "SHA-256",
        "human_review": "pending: pronunciation, acting, clipping, consistency, subtitle timing, accessibility and licensing review",
        "voice_coverage": {},
        "recordings": [],
    }
    if manifest_path.exists() and not args.overwrite:
        try:
            prior = json.loads(manifest_path.read_text(encoding="utf-8"))
            manifest["recordings"] = prior.get("recordings", [])
        except (json.JSONDecodeError, OSError):
            pass
    existing_ids = {entry.get("id") for entry in manifest["recordings"]}
    prior_by_id = {entry.get("id"): entry for entry in manifest["recordings"]}

    for index, line in enumerate(lines, start=1):
        destination = args.output_dir / line.output
        profile = profiles.get(line.speaker, profiles["default"])
        instruction = f"{profile} Delivery for this line: {line.direction}. Use natural conversational English with smooth phrasing, clear consonants, and no added words."
        seed = int(hashlib.sha256(line.line_id.encode("utf-8")).hexdigest()[:8], 16)
        prompt_hash = hashlib.sha256(instruction.encode("utf-8")).hexdigest()
        text_hash = hashlib.sha256(line.text.encode("utf-8")).hexdigest()
        prior = prior_by_id.get(line.line_id)
        if destination.exists() and not args.overwrite and prior:
            same_source = (
                prior.get("text_sha256") == text_hash
                and prior.get("voice_instruction_sha256") == prompt_hash
                and prior.get("file") == destination.relative_to(ROOT).as_posix()
            )
            same_file = not prior.get("sha256") or hashlib.sha256(destination.read_bytes()).hexdigest() == prior.get("sha256")
            if same_source and same_file:
                skipped += 1
                print(f"[{index}/{len(lines)}] exists, skip {destination}", flush=True)
                continue
        torch.manual_seed(seed)
        torch.cuda.manual_seed_all(seed)
        wavs, sample_rate = model.generate_voice_design(
            text=line.text,
            language="English",
            instruct=instruction,
            do_sample=True,
            temperature=0.72,
            top_p=0.88,
            repetition_penalty=1.05,
        )
        write_wav(destination, wavs[0], sample_rate)
        entry = {
            "id": line.line_id,
            "speaker": line.speaker,
            "kind": line.kind,
            "source": line.source,
            "spoken_text": line.text,
            "text_sha256": text_hash,
            "voice_instruction_sha256": prompt_hash,
            "seed": seed,
            "file": destination.relative_to(ROOT).as_posix(),
            "sha256": hashlib.sha256(destination.read_bytes()).hexdigest(),
            "sample_rate_hz": sample_rate,
            "channels": 1,
            "encoding": "PCM_16",
            "human_review": "pending",
        }
        if line.line_id in existing_ids:
            manifest["recordings"] = [row for row in manifest["recordings"] if row.get("id") != line.line_id]
        manifest["recordings"].append(entry)
        manifest["voice_coverage"][line.speaker] = manifest["voice_coverage"].get(line.speaker, 0) + 1
        existing_ids.add(line.line_id)
        prior_by_id[line.line_id] = entry
        manifest_path.parent.mkdir(parents=True, exist_ok=True)
        manifest_path.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        rendered += 1
        print(f"[{index}/{len(lines)}] rendered {destination} ({sample_rate} Hz)", flush=True)

    coverage: dict[str, int] = {}
    for entry in manifest["recordings"]:
        coverage[entry.get("speaker", "unknown")] = coverage.get(entry.get("speaker", "unknown"), 0) + 1
    manifest["voice_coverage"] = coverage
    manifest["selected_transcript_lines"] = len(lines)
    manifest["recordings_written_this_run"] = rendered
    manifest["existing_recordings_skipped_this_run"] = skipped
    manifest_path.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"Finished: {rendered} rendered, {skipped} existing WAVs skipped; manifest: {manifest_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
