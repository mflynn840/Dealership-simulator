#!/usr/bin/env python3
"""Verify the private Windows Unreal MCP without starting PIE or gameplay."""

from __future__ import annotations

import argparse
import base64
import json
import sys
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Scripts"))
from capture_vehicle_review import UnrealMCP  # noqa: E402


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=8001)
    parser.add_argument(
        "--output-dir", type=Path,
        default=ROOT / "Saved" / "UnrealMCPSmoke",
    )
    args = parser.parse_args()

    mcp = UnrealMCP(args.port)
    mcp.initialize()
    # UE 5.9 may expose toolsets through the search meta-tools without putting
    # every name in the default listing. Verify the intended editor capability
    # by making a safe read call directly instead of treating that list as a gate.
    level = UnrealMCP.value(mcp.call("EditorToolset.LevelToolset.GetCurrentLevel"))
    if not isinstance(level, str) or not level.strip():
        raise RuntimeError(f"Editor returned no current level: {level!r}")

    capture = mcp.call("EditorToolset.EditorAppToolset.CaptureEditorImage")
    image = next((part for part in capture.get("content", []) if part.get("type") == "image"), None)
    if not image or not image.get("data"):
        raise RuntimeError("Editor screenshot tool returned no image data.")

    args.output_dir.mkdir(parents=True, exist_ok=True)
    image_path = args.output_dir / "editor.png"
    image_path.write_bytes(base64.b64decode(image["data"], validate=True))
    report = {
        "status": "passed",
        "gameplay_started": False,
        "mcp_url": f"http://127.0.0.1:{args.port}/mcp",
        "editor_toolset_call_succeeded": True,
        "current_level": level,
        "editor_image": str(image_path),
        "created_utc": datetime.now(timezone.utc).isoformat(),
    }
    report_path = args.output_dir / "report.json"
    report_path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as error:
        raise SystemExit(f"Unreal MCP smoke test failed: {error}") from error
