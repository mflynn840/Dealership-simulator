"""Bundle real Windows gameplay evidence for the configured LocalLLM video MCP."""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import shutil
import struct
from datetime import datetime, timezone
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SCENARIOS = {
    "drive-in": "Show the live drive from first shot through parking and player control. Check framing, route, pedestrians and signals.",
    "quest-phone": "Open the phone, pin and unpin a quest, verify the HUD objective and view the dialogue history.",
    "side-quest": "Show a minimap question mark, speak to each contact and confirm the journal entry completes.",
    "dealership-mastery": "Show the business operations under test and the corresponding quest objective. Correlate progression and profit with recorded assertions.",
    "mayor-finale": "Show the mastery objective, approach Town Hall, enter, find the mayor and finish the dialogue.",
    "underworld-ending": "Show the jail intake approach, the final interaction and the resulting custody arrival. Compare checkpoints with the report.",
    "dialogue-audio": "Record the speaker, subtitles, dialogue playback, and visible facial motion. Flag missing audio only if the capture has working game audio.",
    "building-interior": "Walk around the named building, enter and exit, and sample all accessible rooms. Check doors, lighting, stair and aisle clearance, props, and camera collision.",
    "lake": "Approach Northwood Lake by road and on foot. Show shore seams, landing access, plants and animated reflections.",
    "pond": "Approach Mill Pond and walk the shore. Check dry banks, water seams, reflections and vegetation.",
    "minimap": "Drive along all four edges of the radar view, then toggle the full map. Check roads stay clipped and HUD and quest markers remain readable.",
}
QA_INSTRUCTIONS = (
    "Review only what is visible or audible. For each reproducible defect include exact start and end "
    "timestamps, category, severity, confidence, direct evidence, expected and observed behavior. "
    "Label any inferred cause. Correlate observations with test assertions and logs. "
    "Return no finding for ambiguous or unsupported claims."
)


def _identifier(value: str) -> str:
    if not re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9._-]{0,119}", value):
        raise ValueError(f"Invalid evidence identifier: {value}")
    return value


def _mp4_structure(path: Path) -> None:
    """Check the recording is a complete container. The MCP decodes the media."""
    if path.suffix.lower() != ".mp4":
        raise ValueError("The recording must be an MP4")
    total = path.stat().st_size
    boxes = set()
    with path.open("rb") as stream:
        offset = 0
        while offset < total:
            stream.seek(offset)
            header = stream.read(8)
            if len(header) != 8:
                raise ValueError("Truncated MP4 box header")
            size, kind = struct.unpack(">I4s", header)
            header_size = 8
            if size == 1:
                extended = stream.read(8)
                if len(extended) != 8:
                    raise ValueError("Truncated MP4 extended size")
                size = struct.unpack(">Q", extended)[0]
                header_size = 16
            elif size == 0:
                size = total - offset
            if size < header_size or offset + size > total:
                raise ValueError("Invalid or truncated MP4 box")
            if size > header_size:
                boxes.add(kind)
            offset += size
    if not {b"ftyp", b"moov", b"mdat"}.issubset(boxes):
        raise ValueError("MP4 must contain type, movie metadata and media data")


def _write_json(path: Path, payload: dict) -> None:
    path.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")


def _sha256(path: Path) -> str:
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def prepare(args: argparse.Namespace) -> Path:
    scenario = args.scenario
    run_id = _identifier(args.run_id)
    if scenario == "building-interior" and not args.location:
        raise ValueError("Building clips require the location ID from the world inventory")
    if not re.fullmatch(r"[0-9a-fA-F]{40}", args.commit):
        raise ValueError("Provide the Windows build's complete Git commit")
    _mp4_structure(args.video)
    sources = [("recording.mp4", args.video), ("test-report.json", args.report)]
    report = json.loads(args.report.read_text(encoding="utf-8"))
    if not isinstance(report, dict) or not report:
        raise ValueError("The test report must be a non-empty JSON object")
    sources.extend((f"log-{index:02d}{path.suffix}", path) for index, path in enumerate(args.log, 1))
    telemetry = [(f"telemetry-{index:02d}{path.suffix}", path) for index, path in enumerate(args.telemetry, 1)]
    sources.extend(telemetry)
    for _, path in sources:
        if not path.is_file() or path.stat().st_size == 0:
            raise ValueError(f"Evidence missing or empty: {path}")

    output = ROOT / "Saved" / "GameplayVideoQA" / run_id
    output.mkdir(parents=True, exist_ok=False)
    try:
        files = []
        for name, source in sources:
            destination = output / name
            shutil.copyfile(source, destination)
            files.append({"file": name, "sha256": _sha256(destination)})
        _write_json(output / "manifest.json", {
            "project": "EnterpriseCounty", "run_id": run_id, "scenario": scenario,
            "commit": args.commit, "engine_build": args.engine_build, "map": args.map,
            "capture_source": args.capture_source, "location": args.location, "seed": args.seed,
            "created_utc": datetime.now(timezone.utc).isoformat(), "files": files,
        })
        _write_json(output / "analyze_gameplay.json", {
            "project_id": "EnterpriseCounty", "session_id": run_id, "workflow_id": scenario,
            "git_commit": args.commit, "video_path": str(output / "recording.mp4"),
            "telemetry_paths": [str(output / "test-report.json"), *(str(output / name) for name, _ in telemetry)],
            "instructions": f"{QA_INSTRUCTIONS}\n{SCENARIOS[scenario]}\nLocation: {args.location or 'See report'}",
        })
    except BaseException:
        shutil.rmtree(output)
        raise
    return output


def retain_review(run_id: str, submission_path: Path, result_path: Path) -> Path:
    output = ROOT / "Saved" / "GameplayVideoQA" / _identifier(run_id)
    if not (output / "manifest.json").is_file():
        raise ValueError(f"Unknown evidence run: {run_id}")
    submission = json.loads(submission_path.read_text(encoding="utf-8"))
    review = json.loads(result_path.read_text(encoding="utf-8"))
    job = review["job"]
    if job["id"] != submission["job"]["id"] or job["video_id"] != submission["video_id"]:
        raise ValueError("The status response belongs to a different video analysis")
    status = job["status"]
    if status not in {"completed", "failed", "cancelled"}:
        raise ValueError("Save a terminal get_analysis_status response")
    if job["job_type"] != "analysis":
        raise ValueError("Save the scenario analysis response")
    destination = output / f"mcp-analysis-{_identifier(job['id'])}.json"
    with destination.open("x", encoding="utf-8") as stream:
        json.dump({"submission": submission, "result": review}, stream, indent=2)
        stream.write("\n")
    return destination


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    bundle = commands.add_parser("prepare")
    bundle.add_argument("--scenario", required=True, choices=SCENARIOS)
    for name in ("run-id", "commit", "engine-build", "map", "seed"):
        bundle.add_argument(f"--{name}", required=True)
    bundle.add_argument("--capture-source", required=True, choices=("windows-editor", "windows-package"))
    bundle.add_argument("--location")
    for name in ("video", "report"):
        bundle.add_argument(f"--{name}", required=True, type=Path)
    for name in ("log", "telemetry"):
        bundle.add_argument(f"--{name}", required=True, action="append", type=Path)

    review = commands.add_parser("retain-review")
    review.add_argument("--run-id", required=True)
    review.add_argument("--submission", required=True, type=Path)
    review.add_argument("--result", required=True, type=Path)
    args = parser.parse_args()
    try:
        print(prepare(args) if args.command == "prepare" else retain_review(args.run_id, args.submission, args.result))
    except (ValueError, KeyError, OSError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
