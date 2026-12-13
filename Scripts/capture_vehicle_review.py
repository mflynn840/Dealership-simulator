#!/usr/bin/env python3
"""Run a reproducible offscreen UE vehicle drive and save screenshots + telemetry."""

from __future__ import annotations

import argparse
import base64
import json
import re
import sys
import urllib.error
import urllib.request
from datetime import datetime, timezone
from pathlib import Path
from typing import Any


PROJECT_ROOT = Path(__file__).resolve().parents[1]
DEFAULT_MAP = "/Game/County/Maps/Lvl_CountyDrivingSandbox.Lvl_CountyDrivingSandbox"
STARTER_CAR = "/Game/VehicleTemplate/Input/Actions/IA_Steering.IA_Steering"


class UnrealMCP:
    def __init__(self, port: int) -> None:
        self.url = f"http://127.0.0.1:{port}/mcp"
        self.session_id: str | None = None
        self.request_id = 0

    def _post(self, payload: dict[str, Any]) -> tuple[dict[str, Any], str | None]:
        headers = {
            "Accept": "application/json, text/event-stream",
            "Content-Type": "application/json",
        }
        if self.session_id:
            headers["Mcp-Session-Id"] = self.session_id
        request = urllib.request.Request(
            self.url, data=json.dumps(payload).encode("utf-8"), headers=headers
        )
        with urllib.request.urlopen(request, timeout=180) as response:
            body = response.read()
            # MCP notifications (notably notifications/initialized) commonly
            # acknowledge with HTTP 202 and an empty body.
            result = json.loads(body) if body else {}
            return result, response.headers.get("Mcp-Session-Id")

    def initialize(self) -> None:
        response, session_id = self._post(
            {
                "jsonrpc": "2.0",
                "id": 1,
                "method": "initialize",
                "params": {
                    "protocolVersion": "2025-03-26",
                    "capabilities": {},
                    "clientInfo": {"name": "enterprise-county-review", "version": "1.0"},
                },
            }
        )
        if "error" in response or not response.get("result"):
            raise RuntimeError(f"Unreal MCP initialization failed: {response}")
        self.session_id = session_id
        self._post({"jsonrpc": "2.0", "method": "notifications/initialized", "params": {}})

    def call(self, tool: str, arguments: dict[str, Any] | None = None) -> dict[str, Any]:
        toolset, _, short_name = tool.rpartition(".")
        self.request_id += 1
        response, _ = self._post(
            {
                "jsonrpc": "2.0",
                "id": self.request_id + 1,
                "method": "tools/call",
                "params": {
                    "name": "call_tool",
                    "arguments": {
                        "toolset_name": toolset,
                        "tool_name": short_name,
                        "arguments": arguments or {},
                    },
                },
            }
        )
        result = response.get("result", {})
        if "error" in response:
            raise RuntimeError(f"MCP request failed: {response['error']}")
        if result.get("isError"):
            detail = "\n".join(block.get("text", "") for block in result.get("content", []))
            raise RuntimeError(f"{tool} failed: {detail}")
        return result

    @staticmethod
    def value(result: dict[str, Any]) -> Any:
        structured = result.get("structuredContent")
        if isinstance(structured, dict) and "returnValue" in structured:
            return structured["returnValue"]
        for block in result.get("content", []):
            if block.get("type") == "text":
                try:
                    decoded = json.loads(block["text"])
                    if isinstance(decoded, dict) and "returnValue" in decoded:
                        return decoded["returnValue"]
                    return decoded
                except json.JSONDecodeError:
                    return block["text"]
        return None

    def capture(self, world: str, output_path: Path, max_resolution: int) -> dict[str, Any]:
        result = self.call(
            "SceneCaptureToolset.SceneCaptureToolset.CaptureGameViewport",
            {"world": {"refPath": world}, "maxResolution": max_resolution},
        )
        for block in result.get("content", []):
            if block.get("type") == "image":
                output_path.write_bytes(base64.b64decode(block["data"]))
                return self.value(result) or {}
        raise RuntimeError(f"Capture returned no PNG image block: {self.value(result)}")


def hold_key(mcp: UnrealMCP, world: str, key: str, seconds: float) -> dict[str, Any]:
    return mcp.call(
        "InputToolset.InputToolset.ApplyInput",
        {
            "request": {
                "entries": [{"key": {"keyName": key}, "value": {"x": 1, "y": 0, "z": 0}}],
                "durationSeconds": seconds,
                "world": {"refPath": world},
            }
        },
    )


def hold_action(mcp: UnrealMCP, world: str, action: str, x: float, seconds: float) -> dict[str, Any]:
    return mcp.call(
        "InputToolset.InputToolset.ApplyInput",
        {
            "request": {
                "entries": [{"action": {"refPath": action}, "value": {"x": x, "y": 0, "z": 0}}],
                "durationSeconds": seconds,
                "world": {"refPath": world},
            }
        },
    )


def telemetry_lines(mcp: UnrealMCP) -> list[str]:
    value = mcp.value(
        mcp.call(
            "Engine.LogSubsystem.GetLogEntries",
            {
                "pattern": r"VehicleTelemetry: BP_CountyStarterCar_C_0 (gear|state)",
                "maxEntries": 0,
                "maxCharsPerEntry": 500,
            },
        )
    )
    return value if isinstance(value, list) else []


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=8002, help="Loopback Unreal MCP HTTP port")
    parser.add_argument("--map", default=DEFAULT_MAP, help="Unreal map object path")
    parser.add_argument("--drive-seconds", type=float, default=16.0, help="How long to hold W in PIE")
    parser.add_argument("--resolution", type=int, default=1280, help="Longest screenshot edge")
    parser.add_argument(
        "--output",
        type=Path,
        default=PROJECT_ROOT / "Saved" / "VehicleReview",
        help="Output directory (defaults to ignored Saved/VehicleReview)",
    )
    parser.add_argument("--allow-no-upshift", action="store_true", help="Save evidence without failing on gear 1")
    args = parser.parse_args()

    output_dir = args.output if args.output.is_absolute() else PROJECT_ROOT / args.output
    output_dir.mkdir(parents=True, exist_ok=True)
    mcp = UnrealMCP(args.port)
    try:
        mcp.initialize()
    except (urllib.error.URLError, TimeoutError, RuntimeError) as error:
        print(
            f"Cannot connect to Unreal MCP at 127.0.0.1:{args.port}: {error}\n"
            "Start the editor headlessly with:\n"
            f"  Scripts/run_editor.sh -ModelContextProtocolPort={args.port} -RenderOffscreen -unattended -nosplash",
            file=sys.stderr,
        )
        return 2

    pie_started = False
    images: dict[str, str] = {}
    try:
        active_pie = mcp.value(mcp.call("EditorToolset.EditorAppToolset.IsPIERunning"))
        if active_pie:
            mcp.call("EditorToolset.EditorAppToolset.StopPIE")
        mcp.call(
            "EditorToolset.LevelToolset.LoadLevel",
            {"levelPath": args.map, "unsavedChangesPolicy": "Fail"},
        )
        previous_logs = set(telemetry_lines(mcp))
        mcp.call(
            "EditorToolset.EditorAppToolset.StartPIE",
            {"options": {"bSimulate": False, "playMode": "PlayMode_InEditorFloating", "warmupSeconds": 4}},
        )
        pie_started = True

        worlds = mcp.value(mcp.call("SceneCaptureToolset.SceneCaptureToolset.ListWorlds")) or []
        world = next((entry["world"]["refPath"] for entry in worlds if entry.get("worldType") == "PIE"), None)
        if not world:
            raise RuntimeError(f"PIE started without a capturable world: {worlds}")

        for filename in ("01-on-foot.png",):
            mcp.capture(world, output_dir / filename, args.resolution)
            images[filename] = "on-foot spawn"

        hold_key(mcp, world, "E", 0.1)
        mcp.capture(world, output_dir / "02-chase-entered.png", args.resolution)
        images["02-chase-entered.png"] = "driver entered, chase camera"

        hold_key(mcp, world, "C", 0.1)
        mcp.capture(world, output_dir / "03-cockpit.png", args.resolution)
        images["03-cockpit.png"] = "cockpit camera"

        baseline_logs = set(telemetry_lines(mcp))
        steering_input = mcp.call(
            "InputToolset.InputToolset.ApplyInput",
            {
                "request": {
                    "entries": [
                        {"key": {"keyName": "W"}, "value": {"x": 1, "y": 0, "z": 0}},
                        {"action": {"refPath": STARTER_CAR}, "value": {"x": 0.12, "y": 0, "z": 0}},
                    ],
                    "durationSeconds": args.drive_seconds,
                    "world": {"refPath": world},
                }
            },
        )
        mcp.capture(world, output_dir / "04-driving-hud.png", args.resolution)
        images["04-driving-hud.png"] = "sustained throttle, slight steering correction"

        drive_logs = [line for line in telemetry_lines(mcp) if line not in baseline_logs]
        state_rows: list[dict[str, float | int]] = []
        gear_events: list[int] = []
        for line in drive_logs:
            state = re.search(
                r"state speed ([\d.]+) MPH, gear (-?\d+)/(-?\d+), engine ([\d.]+)/([\d.]+) RPM, torque ([\d.]+) Nm",
                line,
            )
            if state:
                state_rows.append(
                    {
                        "speed_mph": float(state.group(1)),
                        "current_gear": int(state.group(2)),
                        "target_gear": int(state.group(3)),
                        "engine_rpm": float(state.group(4)),
                        "max_rpm": float(state.group(5)),
                        "estimated_torque_nm": float(state.group(6)),
                    }
                )
            gear = re.search(r"gear (-?\d+) \(target (-?\d+)\)", line)
            if gear:
                gear_events.append(int(gear.group(1)))

        max_speed = max((row["speed_mph"] for row in state_rows), default=0.0)
        max_gear = max([row["current_gear"] for row in state_rows] + gear_events + [0])
        shifted = max_gear >= 2
        report = {
            "captured_at_utc": datetime.now(timezone.utc).isoformat(),
            "map": args.map,
            "vehicle": "County starter buggy",
            "target_top_speed_mph": 150.0,
            "measured_peak_speed_mph": max_speed,
            "highest_forward_gear_observed": max_gear,
            "upshift_observed": shifted,
            "drive_hold_seconds": args.drive_seconds,
            "telemetry": state_rows,
            "gear_events": gear_events,
            "raw_telemetry_log": drive_logs,
            "inputs": mcp.value(steering_input),
            "screenshots": images,
            "screenshot_directory": str(output_dir),
        }
        (output_dir / "vehicle-review.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        print(json.dumps({k: report[k] for k in ("target_top_speed_mph", "measured_peak_speed_mph", "highest_forward_gear_observed", "upshift_observed", "screenshot_directory")}, indent=2))
        for name in images:
            print(f"Saved {output_dir / name}")
        if not shifted and not args.allow_no_upshift:
            print("FAIL: sustained W did not produce an observed 1-to-2 automatic upshift", file=sys.stderr)
            return 1
        return 0
    finally:
        if pie_started:
            try:
                mcp.call("EditorToolset.EditorAppToolset.StopPIE")
            except Exception as error:  # keep the captured review if PIE shutdown itself fails
                print(f"Warning: PIE cleanup failed: {error}", file=sys.stderr)


if __name__ == "__main__":
    raise SystemExit(main())
