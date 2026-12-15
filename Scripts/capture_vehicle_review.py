#!/usr/bin/env python3
"""Run a reproducible offscreen UE vehicle drive and save screenshots + telemetry."""

from __future__ import annotations

import argparse
import base64
import json
import math
import re
import sys
import time
import urllib.error
import urllib.request
from datetime import datetime, timezone
from pathlib import Path
from typing import Any


PROJECT_ROOT = Path(__file__).resolve().parents[1]
DEFAULT_MAP = "/Game/County/Maps/Lvl_CountyDrivingSandbox.Lvl_CountyDrivingSandbox"
STEERING_ACTION = "/Game/VehicleTemplate/Input/Actions/IA_Steering.IA_Steering"
LOOK_AROUND_ACTION = "/Game/VehicleTemplate/Input/Actions/IA_LookAround.IA_LookAround"
MOVE_ACTION = "/Game/Input/Actions/IA_Move.IA_Move"
VEHICLE_ACTORS = {
    "buggy": ("BP_CountyStarterCar_C_0", "County starter buggy"),
    "van": ("CountyCargoVanPawn_0", "County cargo van"),
}


def make_pie_map_prefix(map_path: str) -> str:
    """Build the PIE object path for any project map passed to this harness."""
    package_path = map_path.split(".", 1)[0]
    directory, _, map_name = package_path.rpartition("/")
    if not map_name:
        raise ValueError(f"Expected a project map object path, got {map_path!r}")
    return f"{directory}/UEDPIE_0_{map_name}.{map_name}:PersistentLevel."


def peak_grounded_forward_speed_mph(state_rows: list[dict[str, Any]]) -> float:
    """Return the highest forward-phase speed sample with every wheel grounded."""
    return max(
        (
            float(row["speed_mph"])
            for row in state_rows
            if row.get("phase") == "forward_throttle"
            and row.get("direction") == "forward"
            and int(row.get("wheel_count", 0)) > 0
            and int(row.get("grounded_wheels", 0)) == int(row.get("wheel_count", 0))
        ),
        default=0.0,
    )


VEHICLE_CLASSES = {
    "buggy": "/Game/County/Vehicles/BP_CountyStarterCar.BP_CountyStarterCar_C",
    "van": "/Script/TP_VehicleAdv.CountyCargoVanPawn",
}
# Resolve any character that implements the shared occupant contract and any
# Unreal player-controller subclass. The county sandbox uses a Blueprint
# controller, while vehicle tests can use the native vehicle-template controller.
CHARACTER_CLASS = "/Script/CountyGameplayContracts.CountyVehicleOccupantInterface"
PLAYER_CONTROLLER_CLASS = "/Script/Engine.PlayerController"


class UnrealMCP:
    def __init__(self, port: int) -> None:
        self.url = f"http://127.0.0.1:{port}/mcp"
        self.session_id: str | None = None
        self.request_id = 0
        self.capture_sources: dict[str, str] = {}
        self.capture_warnings: dict[str, str] = {}
        self.pie_map_prefix = make_pie_map_prefix(DEFAULT_MAP)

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
        for attempt in range(31):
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
                # Editor slow tasks explicitly report that the tool did not run,
                # so retrying is safe and lets world-partition/render tasks drain.
                if "Not run: the Unreal Editor is running a slow task" in detail and attempt < 30:
                    time.sleep(1.0)
                    continue
                raise RuntimeError(f"{tool} failed: {detail}")
            return result
        raise RuntimeError(f"{tool} failed after waiting for the editor slow task to finish")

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
        fallback_reason = ""
        result: dict[str, Any] = {}
        try:
            result = self.call(
                "SceneCaptureToolset.SceneCaptureToolset.CaptureGameViewport",
                {"world": {"refPath": world}, "maxResolution": max_resolution},
            )
        except RuntimeError as error:
            if "no drawable area" not in str(error).lower():
                raise
            fallback_reason = str(error)
        for block in result.get("content", []):
            if block.get("type") == "image":
                image_data = base64.b64decode(block["data"])
                if len(image_data) >= 24 and image_data[:8] == b"\x89PNG\r\n\x1a\n":
                    image_width = int.from_bytes(image_data[16:20], "big")
                    image_height = int.from_bytes(image_data[20:24], "big")
                    if image_height >= max_resolution // 2 and image_width >= max_resolution // 2:
                        output_path.write_bytes(image_data)
                        self.capture_sources[output_path.name] = "GameViewport"
                        return self.value(result) or {}
                    fallback_reason = (
                        f"GameViewport returned an undersized {image_width}x{image_height} frame"
                    )
                else:
                    fallback_reason = "GameViewport returned an invalid PNG frame"
                break

        if not fallback_reason:
            raise RuntimeError(f"Capture returned no PNG image block: {self.value(result)}")

        # A true RenderOffscreen editor can run PIE without a presentable Slate
        # viewport. Some versions return a thin partial frame instead of an
        # explicit no-drawable-area error. Capture the live player camera through
        # Unreal's renderer-backed SceneCapture path; it does not open a desktop
        # window. SceneCapture excludes UMG, which the report records below.
        views = self.value(
            self.call("SceneCaptureToolset.SceneCaptureToolset.ListViews", {"world": {"refPath": world}})
        ) or []
        player_view = next((view for view in views if view.get("source") == "PlayerCamera"), None)
        if not player_view or not isinstance(player_view.get("camera"), dict):
            raise RuntimeError(f"No live player camera available for headless SceneCapture fallback: {views}")
        self.capture_camera(
            world,
            player_view["camera"],
            output_path,
            max_resolution,
            max(1, max_resolution * 9 // 16),
            mode="Lit",
        )
        self.capture_sources[output_path.name] = "offscreen SceneCapture from PlayerCamera; world only, no UMG"
        return {"source": self.capture_sources[output_path.name], "fallback_reason": fallback_reason}

    def capture_camera(
        self,
        world: str,
        camera: dict[str, Any],
        output_path: Path,
        width: int,
        height: int,
        mode: str = "Lit",
    ) -> dict[str, Any]:
        result = self.call(
            "SceneCaptureToolset.SceneCaptureToolset.Capture",
            {
                "world": {"refPath": world},
                "camera": camera,
                "mode": mode,
                "options": {"width": width, "height": height, "screenPercentage": 1.0},
            },
        )
        for block in result.get("content", []):
            if block.get("type") == "image":
                output_path.write_bytes(base64.b64decode(block["data"]))
                self.capture_sources[output_path.name] = f"offscreen SceneCapture ({mode})"
                return self.value(result) or {}
        raise RuntimeError(f"Custom camera capture returned no PNG image block: {self.value(result)}")

    def capture_slate_window(self, output_path: Path) -> dict[str, Any] | None:
        """Capture a visible PIE window, recording when offscreen mode has no Slate window."""
        try:
            windows_value = self.value(
                self.call("SlateInspectorToolset.SlateInspectorToolset.Windows", {"action": "list"})
            ) or []
        except (RuntimeError, urllib.error.URLError, TimeoutError) as error:
            self.capture_warnings[output_path.name] = str(error)
            return None
        if isinstance(windows_value, str):
            try:
                windows_value = json.loads(windows_value)
            except json.JSONDecodeError as error:
                self.capture_warnings[output_path.name] = f"Slate window listing was not JSON: {windows_value}"
                return None
        if not isinstance(windows_value, list):
            self.capture_warnings[output_path.name] = f"Slate window listing has an unexpected value: {windows_value}"
            return None

        pie_window = next(
            (window for window in windows_value
             if window.get("regular") and "pie" in str(window.get("title", "")).lower()),
            None,
        )
        target_window = pie_window or next(
            (window for window in windows_value if window.get("regular") and window.get("active")),
            None,
        )
        if not target_window:
            self.capture_warnings[output_path.name] = f"Slate reported no visible PIE or editor window: {windows_value}"
            return None

        try:
            result = self.call(
                "SlateInspectorToolset.SlateInspectorToolset.Screenshot",
                {"ref": target_window.get("ref", "")},
            )
        except (RuntimeError, urllib.error.URLError, TimeoutError) as error:
            self.capture_warnings[output_path.name] = str(error)
            return None
        for block in result.get("content", []):
            if block.get("type") != "image":
                continue
            image_data = base64.b64decode(block["data"])
            if len(image_data) < 24 or image_data[:8] != b"\x89PNG\r\n\x1a\n":
                raise RuntimeError("Slate window screenshot returned an invalid PNG image")
            output_path.write_bytes(image_data)
            width = int.from_bytes(image_data[16:20], "big")
            height = int.from_bytes(image_data[20:24], "big")
            title = str(target_window.get("title") or "untitled window")
            self.capture_sources[output_path.name] = (
                f"SlateInspector window screenshot ({title}); includes on-screen UMG when visible"
            )
            return {"window": target_window, "width": width, "height": height}
        self.capture_warnings[output_path.name] = f"Slate screenshot returned no PNG image: {self.value(result)}"
        return None


MAX_INPUT_HOLD_SECONDS = 12.0


def hold_key(mcp: UnrealMCP, world: str, key: str, seconds: float) -> dict[str, Any]:
    """Hold a key for a long scenario without exceeding an MCP input-call timeout.

    InputToolset releases each input when a call ends. Longer scenarios are sent in
    bounded chunks so the editor keeps processing input and the automation can save
    telemetry after each multi-minute drive. Each call releases input before the next;
    the report stores the requested total hold time, while telemetry remains the source
    of truth for actual gameplay duration and speed.
    """
    remaining = max(0.0, seconds)
    last_result: dict[str, Any] = {}
    while remaining > 0.0:
        duration = min(MAX_INPUT_HOLD_SECONDS, remaining)
        last_result = mcp.call(
            "InputToolset.InputToolset.ApplyInput",
            {
                "request": {
                    "entries": [{"key": {"keyName": key}, "value": {"x": 1, "y": 0, "z": 0}}],
                    "durationSeconds": duration,
                    "world": {"refPath": world},
                }
            },
        )
        remaining -= duration
    return last_result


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


def hold_move_forward(mcp: UnrealMCP, world: str, seconds: float) -> dict[str, Any]:
    """Drive the production on-foot Enhanced Input move action forward."""
    return mcp.call(
        "InputToolset.InputToolset.ApplyInput",
        {
            "request": {
                "entries": [{"action": {"refPath": MOVE_ACTION}, "value": {"x": 0, "y": 1, "z": 0}}],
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
            "pattern": r"VehicleTelemetry: .* (automatic|gear|state)",
                "maxEntries": 0,
                "maxCharsPerEntry": 500,
            },
        )
    )
    return value if isinstance(value, list) else []


def get_actor_transform(mcp: UnrealMCP, actor_name: str) -> dict[str, Any]:
    value = mcp.value(
        mcp.call(
            "EditorToolset.ActorToolset.GetActorTransform",
            {"actor": {"refPath": mcp.pie_map_prefix + actor_name}},
        )
    )
    if not isinstance(value, dict) or "translation" not in value:
        raise RuntimeError(f"Could not read the live transform for {actor_name}: {value}")
    return value


def is_empty_object_reference(value: Any) -> bool:
    if value is None or value is False or value == "":
        return True
    if isinstance(value, str):
        return value.strip().lower() in {"none", "null", "nullptr", ""}
    if isinstance(value, dict):
        if "Occupant" in value:
            return is_empty_object_reference(value["Occupant"])
        reference = value.get("refPath", value.get("path", value.get("value")))
        if reference is None:
            return not value
        return is_empty_object_reference(reference)
    return False


def find_live_character_actor(mcp: UnrealMCP, vehicle_actor: str | None = None) -> str | None:
    actors = mcp.value(
        mcp.call(
            "EditorToolset.LevelToolset.FindActors",
            {"filter": {"ActorType": {"refPath": CHARACTER_CLASS}, "bLoadedOnly": True}},
        )
    ) or []
    names = []
    for actor in actors:
        actor_path = actor.get("actorPath", "")
        if actor_path.startswith(mcp.pie_map_prefix):
            name = actor_path.split(":PersistentLevel.", 1)[-1]
            if name.startswith("BP_ThirdPersonCharacter_C_"):
                suffix = name.rsplit("_", 1)[-1]
                names.append((int(suffix) if suffix.isdigit() else -1, name))
    if vehicle_actor:
        for _, name in names:
            parent_actor = get_attached_parent_actor(mcp, name)
            if is_attached_to_vehicle(parent_actor, vehicle_actor):
                return name

    # The sandbox has an idle duplicate character. Actor suffix order is not a
    # possession contract, so resolve the controlled pawn by proximity to the
    # live player controller when it is not attached to a vehicle.
    controllers = mcp.value(
        mcp.call(
            "EditorToolset.LevelToolset.FindActors",
            {"filter": {"ActorType": {"refPath": PLAYER_CONTROLLER_CLASS}, "bLoadedOnly": True}},
        )
    ) or []
    controller_path = next(
        (actor.get("actorPath", "") for actor in controllers
         if actor.get("actorPath", "").startswith(mcp.pie_map_prefix)),
        None,
    )
    if controller_path and names:
        controller_name = controller_path.split(":PersistentLevel.", 1)[-1]
        try:
            controller_location = get_actor_transform(mcp, controller_name)["translation"]
            return min(
                names,
                key=lambda item: sum(
                    (float(get_actor_transform(mcp, item[1])["translation"][axis])
                     - float(controller_location[axis])) ** 2
                    for axis in ("x", "y", "z")
                ),
            )[1]
        except (KeyError, RuntimeError, TypeError, ValueError):
            pass
    return names[0][1] if len(names) == 1 else None


def get_attached_parent_actor(mcp: UnrealMCP, actor_name: str) -> Any:
    """Resolve the actor attached above the character root, if it has one."""
    actor_ref = mcp.pie_map_prefix + actor_name
    root_component = mcp.value(
        mcp.call("EditorToolset.ActorToolset.GetRootComponent", {"actor": {"refPath": actor_ref}})
    )
    if is_empty_object_reference(root_component):
        return None
    parent_component = mcp.value(
        mcp.call(
            "EditorToolset.ActorToolset.GetParentComponent",
            {"component": root_component},
        )
    )
    if is_empty_object_reference(parent_component):
        return None
    return mcp.value(
        mcp.call(
            "EditorToolset.ActorToolset.GetComponentActor",
            {"component": parent_component},
        )
    )


def is_attached_to_vehicle(parent_actor: Any, vehicle_actor: str) -> bool:
    if is_empty_object_reference(parent_actor) or not isinstance(parent_actor, dict):
        return False
    ref_path = str(parent_actor.get("refPath", ""))
    actor_path = ref_path.split(":PersistentLevel.", 1)[-1]
    return actor_path == vehicle_actor or actor_path.startswith(vehicle_actor + ".")


def actor_translation_distance(first: dict[str, Any], second: dict[str, Any]) -> float:
    a = first["translation"]
    b = second["translation"]
    return math.sqrt(sum((float(a[axis]) - float(b[axis])) ** 2 for axis in ("x", "y", "z")))


def actor_horizontal_distance(first: dict[str, Any], second: dict[str, Any]) -> float:
    """Measure horizontal egress distance without vehicle suspension height."""
    a = first["translation"]
    b = second["translation"]
    return math.hypot(float(a["x"]) - float(b["x"]), float(a["y"]) - float(b["y"]))


def is_reasonable_exit_distance(distance_cm: float) -> bool:
    """Allow sub-centimeter frame-origin/physics rounding at the 600 cm fallback cap."""
    return math.isfinite(distance_cm) and 0.0 <= distance_cm <= 600.5


def verify_exit_and_walk(mcp: UnrealMCP, world: str, vehicle_actor: str,
                         output_dir: Path, resolution: int) -> dict[str, Any]:
    """Exercise the live exit path, then prove both the car and player state recover."""
    result: dict[str, Any] = {"attempted": True, "exited": False, "walked_after_exit": False}
    character_actor = find_live_character_actor(mcp, vehicle_actor)
    if not character_actor:
        result["failure"] = "could not resolve the controlled seated character before exit"
        return result
    parent_before_exit = get_attached_parent_actor(mcp, character_actor)
    result["parent_actor_before_exit"] = parent_before_exit
    if not is_attached_to_vehicle(parent_before_exit, vehicle_actor):
        result["failure"] = "the resolved controlled character was not attached to the selected vehicle"
        return result
    hold_key(mcp, world, "E", 0.1)
    deadline = time.monotonic() + 20.0
    parent_actor = get_attached_parent_actor(mcp, character_actor)
    while is_attached_to_vehicle(parent_actor, vehicle_actor) and time.monotonic() < deadline:
        time.sleep(0.25)
        parent_actor = get_attached_parent_actor(mcp, character_actor)
    result["parent_actor_after_exit_request"] = parent_actor
    result["exited"] = not is_attached_to_vehicle(parent_actor, vehicle_actor)
    if not result["exited"]:
        result["failure"] = "driver remained in the seat after the 20 second safe-exit window"
        return result

    result["vehicle_actor"] = vehicle_actor
    vehicle_before_settle = get_actor_transform(mcp, vehicle_actor)
    time.sleep(1.0)
    vehicle_after_settle = get_actor_transform(mcp, vehicle_actor)
    result["vehicle_drift_after_exit_cm"] = actor_translation_distance(vehicle_before_settle, vehicle_after_settle)
    result["vehicle_stayed_parked"] = result["vehicle_drift_after_exit_cm"] <= 50.0

    result["on_foot_character_actor"] = character_actor
    try:
        cockpit_frame_after_settle = get_vehicle_mesh_transform(mcp, vehicle_actor)
    except RuntimeError:
        cockpit_frame_after_settle = vehicle_after_settle
    result["exit_distance_from_vehicle_cm"] = actor_horizontal_distance(
        get_actor_transform(mcp, character_actor), cockpit_frame_after_settle
    )
    result["exit_location_reasonable"] = is_reasonable_exit_distance(result["exit_distance_from_vehicle_cm"])
    character_before_walk = get_actor_transform(mcp, character_actor)
    hold_move_forward(mcp, world, 0.75)
    character_after_walk = get_actor_transform(mcp, character_actor)
    result["on_foot_walk_distance_cm"] = actor_translation_distance(character_before_walk, character_after_walk)
    result["walked_after_exit"] = result["on_foot_walk_distance_cm"] >= 50.0
    result["passed"] = (result["exited"] and result["vehicle_stayed_parked"]
                        and result["exit_location_reasonable"] and result["walked_after_exit"])
    mcp.capture(world, output_dir / "08-on-foot-after-exit.png", resolution)
    mcp.capture_slate_window(output_dir / "08-on-foot-after-exit-slate.png")
    return result


def set_actor_transform(mcp: UnrealMCP, actor_name: str, transform: dict[str, Any]) -> None:
    """Set a PIE actor's translation and rotation without changing its scale."""
    mcp.call(
        "EditorToolset.ActorToolset.SetActorTransform",
        {
            "actor": {"refPath": mcp.pie_map_prefix + actor_name},
            "translation": transform["translation"],
            "rotation": transform["rotation"],
        },
    )


def find_live_vehicle_actors(mcp: UnrealMCP, vehicle: str) -> list[str]:
    """List matching PIE pawn paths, newest actor instance first.

    The player controller may replace a destroyed vehicle, which changes the
    actor suffix from `_0` to `_1`. Resolve by class in the active PIE level so
    later captures and telemetry don't keep querying a dead object path.
    """
    actor_prefix, _ = VEHICLE_ACTORS[vehicle]
    actor_prefix = actor_prefix.rsplit("_", 1)[0]
    actors = mcp.value(
        mcp.call(
            "EditorToolset.LevelToolset.FindActors",
            {"filter": {"ActorType": {"refPath": VEHICLE_CLASSES[vehicle]}, "bLoadedOnly": True}},
        )
    ) or []
    matches: list[tuple[int, str]] = []
    for actor in actors:
        actor_path = actor.get("actorPath", "")
        if not actor_path.startswith(mcp.pie_map_prefix):
            continue
        name = actor_path.split(":PersistentLevel.", 1)[-1]
        if not name.startswith(actor_prefix + "_"):
            continue
        suffix = name.rsplit("_", 1)[-1]
        matches.append((int(suffix) if suffix.isdigit() else -1, name))
    return [name for _, name in sorted(matches, reverse=True)]


def resolve_live_vehicle(mcp: UnrealMCP, vehicle: str) -> tuple[str | None, dict[str, Any] | None]:
    """Return the newest still-valid vehicle transform, tolerating async destruction."""
    base_name = VEHICLE_ACTORS[vehicle][0]
    actor_prefix = base_name.rsplit("_", 1)[0]
    for attempt in range(5):
        candidates = set(find_live_vehicle_actors(mcp, vehicle))
        # LevelToolset actor search can lag while PIE is replacing an actor.
        # The telemetry emitted by the replacement includes its fresh instance
        # name; use that to query the newly spawned object directly.
        for line in vehicle_telemetry_lines(mcp, vehicle):
            match = re.search(r"VehicleTelemetry: ([A-Za-z0-9_]+) ", line)
            if match and match.group(1).startswith(actor_prefix + "_"):
                candidates.add(match.group(1))
        if attempt == 0:
            candidates.add(base_name)
        for actor_name in sorted(
            candidates,
            key=lambda name: int(name.rsplit("_", 1)[-1]) if name.rsplit("_", 1)[-1].isdigit() else -1,
            reverse=True,
        ):
            try:
                return actor_name, get_actor_transform(mcp, actor_name)
            except RuntimeError as error:
                if not any(token in str(error).lower() for token in (
                    "has been destroyed", "could not resolve", "not found", "no object",
                    "not valid actor",
                )):
                    raise
        if attempt < 4:
            time.sleep(0.25)
    return None, None


def is_stale_actor_error(error: RuntimeError) -> bool:
    message = str(error).lower()
    return any(token in message for token in (
        "has been destroyed", "could not resolve", "not found", "no object",
        "not valid actor", "not valid object",
    ))


def get_vehicle_mesh_transform(mcp: UnrealMCP, actor_name: str) -> dict[str, Any]:
    """Read the live physics mesh transform used by seat profiles and diagnostics."""
    value = mcp.value(
        mcp.call(
            "EditorToolset.ActorToolset.GetComponentTransform",
            {"component": {"refPath": mcp.pie_map_prefix + actor_name + ".VehicleMesh"}},
        )
    )
    if not isinstance(value, dict) or "translation" not in value:
        raise RuntimeError(f"Could not read the live vehicle mesh transform for {actor_name}: {value}")
    return value


def prepare_vehicle_selection(mcp: UnrealMCP, vehicle: str) -> None:
    target_name = VEHICLE_ACTORS[vehicle][0]
    other_vehicle = "van" if vehicle == "buggy" else "buggy"
    other_name = VEHICLE_ACTORS[other_vehicle][0]
    character_name = find_live_character_actor(mcp)
    if not character_name:
        raise RuntimeError("Could not resolve the controlled on-foot character for vehicle staging")
    target = get_actor_transform(mcp, target_name)
    reference = get_actor_transform(mcp, other_name)
    character = get_actor_transform(mcp, character_name)
    target_location = target["translation"]
    reference_location = reference["translation"]
    dx = target_location["x"] - reference_location["x"]
    dy = target_location["y"] - reference_location["y"]
    distance = max((dx * dx + dy * dy) ** 0.5, 1.0)
    # Stage the actual controlled pawn on the outside of the vehicle pair, within
    # the controller's 650 cm interaction radius. This makes buggy and van review
    # deterministic even when map spawn placement or actor suffixes change.
    location = {
        "x": target_location["x"] + dx / distance * 400.0,
        "y": target_location["y"] + dy / distance * 400.0,
        "z": character["translation"]["z"],
    }
    set_actor_transform(
        mcp,
        character_name,
        {"translation": location, "rotation": target["rotation"]},
    )


def vehicle_telemetry_lines(mcp: UnrealMCP, vehicle: str) -> list[str]:
    actor_prefix, _ = VEHICLE_ACTORS[vehicle]
    actor_prefix = actor_prefix.rsplit("_", 1)[0] + "_"
    return [line for line in telemetry_lines(mcp) if actor_prefix in line]


def seat_pose_telemetry_lines(mcp: UnrealMCP, actor_name: str, sample_count: int = 1) -> list[str]:
    value = mcp.value(
        mcp.call(
            "Engine.LogSubsystem.GetLogEntries",
            {
                "pattern": r"VehicleSeatPoseDiagnostics: vehicle=.*",
                "maxEntries": 0,
                "maxCharsPerEntry": 2400,
            },
        )
    )
    needle = f"VehicleSeatPoseDiagnostics: vehicle={actor_name} "
    matching_lines = [line for line in value if needle in line] if isinstance(value, list) else []
    # GetLogEntries returns oldest-to-newest. Keep the current capture's pose,
    # not the first stale sample left by an earlier PIE review in this editor.
    return matching_lines[-max(sample_count, 1):] if matching_lines else []


def parse_driver_hand_samples(log_lines: list[str]) -> list[dict[str, list[float]]]:
    """Extract both vehicle-local hand points from the opt-in seat diagnostics."""
    samples: list[dict[str, list[float]]] = []
    vector_pattern = r"V\(X=(-?[\d.]+), Y=(-?[\d.]+), Z=(-?[\d.]+)\)"
    for line in log_lines:
        sample: dict[str, list[float]] = {}
        for log_name, report_name in (("leftHand", "left"), ("rightHand", "right")):
            match = re.search(rf"{log_name}={vector_pattern}", line)
            if match:
                sample[report_name] = [float(value) for value in match.groups()]
        if len(sample) == 2:
            samples.append(sample)
    return samples


def get_steering_wheel_transform(mcp: UnrealMCP, actor_name: str, vehicle: str) -> Any:
    component_name = "VanSteeringWheelPivot" if vehicle == "van" else "SteeringWheelVisual"
    return mcp.value(
        mcp.call(
            "EditorToolset.ActorToolset.GetComponentTransform",
            {"component": {"refPath": mcp.pie_map_prefix + actor_name + "." + component_name}},
        )
    )


def set_seat_pose_logging(mcp: UnrealMCP, actor_name: str, enabled: bool) -> None:
    mcp.call(
        "EditorToolset.ObjectToolset.SetProperties",
        {
            "instance": {"refPath": mcp.pie_map_prefix + actor_name + ".DriverSeat"},
            "values": json.dumps({"bLogSeatPoseDiagnostics": enabled}),
        },
    )


def component_hidden_state(mcp: UnrealMCP, component_ref: str) -> bool:
    result = mcp.value(
        mcp.call(
            "EditorToolset.ObjectToolset.GetProperties",
            {"instance": {"refPath": component_ref}, "properties": ["bHiddenInGame"]},
        )
    )
    if isinstance(result, str):
        result = json.loads(result)
    return bool(result["bHiddenInGame"])


def set_actor_rendering_hidden(mcp: UnrealMCP, actor_name: str, hidden: bool) -> dict[str, bool]:
    """Temporarily hide an actor's primitive components without stopping gameplay."""
    actor_ref = mcp.pie_map_prefix + actor_name
    try:
        components = mcp.value(
            mcp.call(
                "EditorToolset.ActorToolset.GetComponents",
                {
                    "actor": {"refPath": actor_ref},
                    "componentType": {"refPath": "/Script/Engine.PrimitiveComponent"},
                },
            )
        ) or []
    except RuntimeError as error:
        # PIE can replace a pawn while this diagnostic pass is collecting
        # references. A missing secondary vehicle has nothing to hide.
        if is_stale_actor_error(error):
            return {}
        raise
    previous: dict[str, bool] = {}
    for component in components:
        ref = component["refPath"]
        try:
            prior_hidden = component_hidden_state(mcp, ref)
            previous[ref] = prior_hidden
            if hidden and not prior_hidden:
                mcp.call(
                    "EditorToolset.ObjectToolset.SetProperties",
                    {"instance": component, "values": json.dumps({"bHiddenInGame": True})},
                )
        except RuntimeError as error:
            # Transient components (camera proxies in particular) can be
            # destroyed and recreated between GetComponents and GetProperties.
            # They are neither visible render geometry nor required gameplay
            # state, so skip only the stale reference and retain strict errors
            # for every other MCP failure.
            if not is_stale_actor_error(error):
                raise
    return previous


def restore_component_rendering(mcp: UnrealMCP, previous: dict[str, bool]) -> None:
    for ref, was_hidden in previous.items():
        try:
            mcp.call(
                "EditorToolset.ObjectToolset.SetProperties",
                {"instance": {"refPath": ref}, "values": json.dumps({"bHiddenInGame": was_hidden})},
            )
        except RuntimeError as error:
            if not is_stale_actor_error(error):
                raise


def stop_pie_and_wait(mcp: UnrealMCP, timeout_seconds: float = 15.0) -> None:
    """Stop PIE and wait until the editor has completed asynchronous teardown."""
    is_running = "EditorToolset.EditorAppToolset.IsPIERunning"
    if not mcp.value(mcp.call(is_running)):
        return
    mcp.call("EditorToolset.EditorAppToolset.StopPIE")
    deadline = time.monotonic() + timeout_seconds
    while time.monotonic() < deadline:
        time.sleep(0.1)
        if not mcp.value(mcp.call(is_running)):
            return
    raise RuntimeError(f"Unreal Editor did not stop PIE within {timeout_seconds:.1f} seconds")


def hide_named_components(mcp: UnrealMCP, actor_name: str, component_names: tuple[str, ...]) -> dict[str, bool]:
    previous: dict[str, bool] = {}
    for component_name in component_names:
        ref = mcp.pie_map_prefix + actor_name + "." + component_name
        prior_hidden = component_hidden_state(mcp, ref)
        previous[ref] = prior_hidden
        if not prior_hidden:
            mcp.call(
                "EditorToolset.ObjectToolset.SetProperties",
                {"instance": {"refPath": ref}, "values": json.dumps({"bHiddenInGame": True})},
            )
    return previous


def set_seated_animation_pose_time(mcp: UnrealMCP, actor_name: str, pose_time: float) -> None:
    if pose_time < 0.0:
        raise ValueError("Seated animation pose time must be non-negative")
    mcp.call(
        "EditorToolset.ObjectToolset.SetProperties",
        {
            "instance": {"refPath": mcp.pie_map_prefix + actor_name + ".DriverSeat"},
            "values": json.dumps({"SeatedDriverPoseTimeSeconds": pose_time}),
        },
    )


def set_seated_animation_asset(mcp: UnrealMCP, actor_name: str, animation_asset: str) -> None:
    if not animation_asset.startswith("/Game/") or "." not in animation_asset:
        raise ValueError("Seated animation asset must be a project object path such as /Game/Folder/Asset.Asset")
    mcp.call(
        "EditorToolset.ObjectToolset.SetProperties",
        {
            "instance": {"refPath": mcp.pie_map_prefix + actor_name + ".DriverSeat"},
            "values": json.dumps({"SeatedDriverAnimation": {"refPath": animation_asset}}),
        },
    )


def set_vehicle_review_zoom(mcp: UnrealMCP, actor_name: str, arm_length: float) -> None:
    mcp.call(
        "EditorToolset.ObjectToolset.SetProperties",
        {
            "instance": {"refPath": mcp.pie_map_prefix + actor_name + ".Back Spring Arm"},
            "values": json.dumps({"TargetArmLength": arm_length}),
        },
    )


def capture_pose_diagnostics(mcp: UnrealMCP) -> dict[str, Any]:
    character_ref = mcp.pie_map_prefix + "BP_ThirdPersonCharacter_C_0"
    components = mcp.value(
        mcp.call("EditorToolset.ActorToolset.GetComponents", {"actor": {"refPath": character_ref}})
    ) or []
    result: dict[str, Any] = {}
    for component in components:
        component_ref = component.get("refPath", "")
        if not any(token in component_ref for token in ("PoseableMeshComponent", "SkeletalMeshComponent")):
            continue
        transform = mcp.value(
            mcp.call(
                "EditorToolset.ActorToolset.GetComponentTransform",
                {"component": {"refPath": component_ref}},
            )
        )
        properties: dict[str, Any] = {}
        for property_name in ("bVisible", "bHiddenInGame", "SkinnedAsset", "SkeletalMesh"):
            try:
                value = mcp.value(
                    mcp.call(
                        "EditorToolset.ObjectToolset.GetProperties",
                        {"instance": {"refPath": component_ref}, "properties": [property_name]},
                    )
                )
                if isinstance(value, str):
                    try:
                        value = json.loads(value)
                    except json.JSONDecodeError:
                        pass
                properties[property_name] = value
            except RuntimeError as error:
                properties[property_name] = str(error)
        result[component_ref.rsplit(".", 1)[-1]] = {"transform": transform, "properties": properties}
    return result


WARDROBE_COMPONENT_NAMES = (
    "CountyAppearanceShirt",
    "CountyAppearancePants",
    "CountyAppearanceShoes",
    "CountyAppearanceHat",
)
REQUIRED_WARDROBE_COMPONENT_NAMES = WARDROBE_COMPONENT_NAMES[:3]


def decode_property_payload(value: Any) -> Any:
    if isinstance(value, str):
        try:
            return json.loads(value)
        except json.JSONDecodeError:
            return value
    return value


def capture_character_wardrobe_diagnostics(mcp: UnrealMCP, actor_name: str) -> dict[str, Any]:
    """Read live garment visibility, asset, and shared Leader Pose source."""
    actor_ref = mcp.pie_map_prefix + actor_name
    components = mcp.value(
        mcp.call("EditorToolset.ActorToolset.GetComponents", {"actor": {"refPath": actor_ref}})
    ) or []
    component_refs = {
        entry.get("refPath", "").rsplit(".", 1)[-1]: entry.get("refPath", "")
        for entry in components
    }
    result: dict[str, Any] = {
        "presentation_mesh_ref": component_refs.get("CountyAppearanceMesh"),
        "garments": {},
    }
    for component_name in WARDROBE_COMPONENT_NAMES:
        component_ref = component_refs.get(component_name)
        garment: dict[str, Any] = {"component_ref": component_ref}
        if component_ref:
            for property_name in ("bVisible", "bHiddenInGame", "SkinnedAsset", "LeaderPoseComponent"):
                try:
                    values = decode_property_payload(
                        mcp.value(
                            mcp.call(
                                "EditorToolset.ObjectToolset.GetProperties",
                                {"instance": {"refPath": component_ref}, "properties": [property_name]},
                            )
                        )
                    )
                    if isinstance(values, dict):
                        garment.update(values)
                except RuntimeError as error:
                    garment[f"{property_name}_error"] = str(error)
        result["garments"][component_name] = garment

    presentation_ref = result["presentation_mesh_ref"]
    for component_name, garment in result["garments"].items():
        asset = garment.get("SkinnedAsset")
        leader = garment.get("LeaderPoseComponent")
        asset_ref = asset.get("refPath") if isinstance(asset, dict) else None
        leader_ref = leader.get("refPath") if isinstance(leader, dict) else None
        garment["asset_ref"] = asset_ref
        garment["leader_pose_ref"] = leader_ref
        garment["follows_presentation_mesh"] = bool(presentation_ref and leader_ref == presentation_ref)
        garment["required"] = component_name in REQUIRED_WARDROBE_COMPONENT_NAMES
        garment["valid"] = (
            bool(
                garment.get("component_ref")
                and garment.get("bVisible") is True
                and garment.get("bHiddenInGame") is False
                and garment["follows_presentation_mesh"]
            )
            if garment["required"] or asset_ref
            else True
        )

    result["required_garments_follow_presentation"] = bool(presentation_ref) and all(
        result["garments"][name]["valid"] for name in REQUIRED_WARDROBE_COMPONENT_NAMES
    )
    result["all_visible_garments_follow_presentation"] = bool(presentation_ref) and all(
        garment["valid"]
        for garment in result["garments"].values()
        if garment.get("asset_ref")
    )
    return result


def validate_wardrobe_pose_diagnostics(states: dict[str, Any]) -> dict[str, Any]:
    """Require shirt, pants, and shoes to stay rendered on the same leader pose."""
    stages = ("on_foot", "seated", "after_exit_walk")
    stage_results = {
        stage: bool(
            isinstance(states.get(stage), dict)
            and states[stage].get("required_garments_follow_presentation")
            and states[stage].get("all_visible_garments_follow_presentation")
        )
        for stage in stages
    }
    assets_by_stage = {
        stage: {
            name: states.get(stage, {}).get("garments", {}).get(name, {}).get("asset_ref")
            for name in REQUIRED_WARDROBE_COMPONENT_NAMES
        }
        for stage in stages
    }
    asset_sets_match = all(
        assets_by_stage[stage] == assets_by_stage[stages[0]] for stage in stages[1:]
    )
    return {
        "passed": all(stage_results.values()) and asset_sets_match,
        "stage_results": stage_results,
        "same_garment_assets_across_stages": asset_sets_match,
        "required_garments": list(REQUIRED_WARDROBE_COMPONENT_NAMES),
    }


def capture_vehicle_component_transforms(mcp: UnrealMCP, actor_name: str) -> dict[str, Any]:
    actor_ref = mcp.pie_map_prefix + actor_name
    components = mcp.value(
        mcp.call("EditorToolset.ActorToolset.GetComponents", {"actor": {"refPath": actor_ref}})
    ) or []
    result: dict[str, Any] = {}
    for component in components:
        component_ref = component.get("refPath", "")
        component_name = component_ref.rsplit(".", 1)[-1]
        if not any(token in component_name.lower() for token in (
            "mesh", "chassis", "vanbody", "vaninterior", "steeringwheel", "spring arm"
        )):
            continue
        try:
            transform = mcp.value(
                mcp.call(
                    "EditorToolset.ActorToolset.GetComponentTransform",
                    {"component": {"refPath": component_ref}},
                )
            )
            result[component_name] = {"refPath": component_ref, "transform": transform}
        except RuntimeError as error:
            result[component_name] = {"refPath": component_ref, "error": str(error)}
    return result


def capture_seat_runtime_properties(mcp: UnrealMCP, actor_name: str) -> dict[str, Any]:
    seat_ref = mcp.pie_map_prefix + actor_name + ".DriverSeat"
    # Keep this diagnostic aligned with the shared layout contract. Read one
    # reflected field at a time so an optional field from a future UE version
    # cannot discard the rest of the review report.
    properties: dict[str, Any] = {}
    for property_name in (
        "CockpitLayout",
        "MaximumSeatTransitionSpeed",
        "SeatedDriverAnimation",
        "SeatedDriverPoseTimeSeconds",
        "bDrawSeatPoseDebug",
        "bLogSeatPoseDiagnostics",
        "bDriverPoseTargetsReachable",
    ):
        try:
            value = mcp.value(
                mcp.call(
                    "EditorToolset.ObjectToolset.GetProperties",
                    {"instance": {"refPath": seat_ref}, "properties": [property_name]},
                )
            )
            if isinstance(value, str):
                try:
                    value = json.loads(value)
                except json.JSONDecodeError:
                    pass
            properties[property_name] = value
        except RuntimeError as error:
            properties[property_name] = {"unavailable": str(error)}
    return properties


def occupant_side_camera(transform: dict[str, Any], vehicle: str, width: int, height: int) -> dict[str, Any]:
    yaw = math.radians(transform["rotation"]["yaw"])
    origin = transform["translation"]
    if vehicle == "van":
        camera_local = (140.0, -390.0, 212.0)
        target_local = (130.0, -55.0, 176.0)
    else:
        # Front-quarter view looks through the cockpit opening instead of
        # placing a side-cage rail across the driver's face and hands.
        camera_local = (450.0, -220.0, 300.0)
        target_local = (0.0, -5.0, 120.0)

    def world(local: tuple[float, float, float]) -> dict[str, float]:
        x, y, z = local
        return {
            "x": origin["x"] + x * math.cos(yaw) - y * math.sin(yaw),
            "y": origin["y"] + x * math.sin(yaw) + y * math.cos(yaw),
            "z": origin["z"] + z,
        }

    camera_location = world(camera_local)
    target = world(target_local)
    dx = target["x"] - camera_location["x"]
    dy = target["y"] - camera_location["y"]
    dz = target["z"] - camera_location["z"]
    horizontal = max(math.hypot(dx, dy), 0.001)
    return {
        "location": camera_location,
        "rotation": {
            "pitch": math.degrees(math.atan2(dz, horizontal)),
            "yaw": math.degrees(math.atan2(dy, dx)),
            "roll": 0.0,
        },
        "projectionMode": "Perspective",
        "fOV": 55.0,
        "orthoWidth": 1536.0,
    }


def occupant_detail_camera(transform: dict[str, Any], vehicle: str) -> dict[str, Any]:
    """Close side cutaway centered on the driver from head through footwell."""
    yaw = math.radians(transform["rotation"]["yaw"])
    origin = transform["translation"]
    if vehicle == "van":
        camera_local = (160.0, -390.0, 145.0)
        target_local = (170.0, -55.0, 122.0)
    else:
        camera_local = (25.0, -380.0, 115.0)
        target_local = (45.0, -30.0, 105.0)

    def world(local: tuple[float, float, float]) -> dict[str, float]:
        x, y, z = local
        return {
            "x": origin["x"] + x * math.cos(yaw) - y * math.sin(yaw),
            "y": origin["y"] + x * math.sin(yaw) + y * math.cos(yaw),
            "z": origin["z"] + z,
        }

    camera_location = world(camera_local)
    target = world(target_local)
    dx = target["x"] - camera_location["x"]
    dy = target["y"] - camera_location["y"]
    dz = target["z"] - camera_location["z"]
    horizontal = max(math.hypot(dx, dy), 0.001)
    return {
        "location": camera_location,
        "rotation": {
            "pitch": math.degrees(math.atan2(dz, horizontal)),
            "yaw": math.degrees(math.atan2(dy, dx)),
            "roll": 0.0,
        },
        "projectionMode": "Perspective",
        "fOV": 48.0,
        "orthoWidth": 900.0,
    }


def occupant_interior_camera(transform: dict[str, Any], vehicle: str) -> dict[str, Any]:
    yaw = math.radians(transform["rotation"]["yaw"])
    origin = transform["translation"]
    if vehicle == "van":
        camera_local = (90.0, 65.0, 165.0)
        target_local = (130.0, -55.0, 160.0)
    else:
        camera_local = (-25.0, 35.0, 105.0)
        target_local = (10.0, -30.0, 92.0)

    def world(local: tuple[float, float, float]) -> dict[str, float]:
        x, y, z = local
        return {
            "x": origin["x"] + x * math.cos(yaw) - y * math.sin(yaw),
            "y": origin["y"] + x * math.sin(yaw) + y * math.cos(yaw),
            "z": origin["z"] + z,
        }

    camera_location = world(camera_local)
    target = world(target_local)
    dx = target["x"] - camera_location["x"]
    dy = target["y"] - camera_location["y"]
    dz = target["z"] - camera_location["z"]
    horizontal = max(math.hypot(dx, dy), 0.001)
    return {
        "location": camera_location,
        "rotation": {
            "pitch": math.degrees(math.atan2(dz, horizontal)),
            "yaw": math.degrees(math.atan2(dy, dx)),
            "roll": 0.0,
        },
        "projectionMode": "Perspective",
        "fOV": 60.0,
        "orthoWidth": 1536.0,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=8002, help="Loopback Unreal MCP HTTP port")
    parser.add_argument("--map", default=DEFAULT_MAP, help="Unreal map object path")
    parser.add_argument("--vehicle", choices=sorted(VEHICLE_ACTORS), default="buggy", help="Which sandbox vehicle to enter and test")
    parser.add_argument("--drive-seconds", type=float, default=16.0, help="How long to hold W in PIE")
    parser.add_argument("--brake-seconds", type=float, default=12.0, help="How long to hold S after forward driving")
    parser.add_argument("--pose-time", type=float, default=0.5, help="Fixed time in the authored seated animation clip to use for the driver pose")
    parser.add_argument("--animation-asset", default="", help="Optional seated animation object path for candidate-pose review")
    parser.add_argument("--steering-input", type=float, default=0.0, help="Steering axis held during the W drive")
    parser.add_argument("--steering-key", choices=("A", "D"), help="Exercise the configured keyboard mapping while driving")
    parser.add_argument("--resolution", type=int, default=1280, help="Longest screenshot edge")
    parser.add_argument(
        "--output",
        type=Path,
        default=PROJECT_ROOT / "Saved" / "VehicleReview",
        help="Output directory (defaults to ignored Saved/VehicleReview)",
    )
    parser.add_argument("--allow-no-upshift", action="store_true", help="Save evidence without failing on gear 1")
    parser.add_argument("--require-all-forward-gears", action="store_true", help="Fail unless gears 1 through 6 are observed during the W test")
    parser.add_argument("--require-reverse", action="store_true", help="Fail unless S produces reverse gear and reverse movement")
    parser.add_argument("--require-top-speed", action="store_true", help="Fail unless measured forward speed reaches the configured target with every wheel grounded")
    parser.add_argument("--require-exit-walk", action="store_true", help="Fail unless E exits safely, the car remains stopped, and W moves the on-foot character")
    parser.add_argument("--require-wardrobe-follow", action="store_true", help="Fail unless the visible clothing keeps its presentation-mesh Leader Pose on foot, in the seat, and after vehicle exit")
    parser.add_argument("--max-reverse-speed-mph", type=float, default=20.0, help="Maximum allowed reverse speed for the reverse acceptance gate")
    args = parser.parse_args()
    if args.steering_key and abs(args.steering_input) > 0.001:
        parser.error("choose either --steering-key or --steering-input")

    output_dir = args.output if args.output.is_absolute() else PROJECT_ROOT / args.output
    output_dir.mkdir(parents=True, exist_ok=True)
    mcp = UnrealMCP(args.port)
    mcp.pie_map_prefix = make_pie_map_prefix(args.map)
    try:
        mcp.initialize()
    except (urllib.error.URLError, TimeoutError, RuntimeError) as error:
        print(
            f"Cannot connect to Unreal MCP at 127.0.0.1:{args.port}: {error}\n"
            "The Linux Unreal Editor path is disabled. Start or reconnect the configured Windows Editor through the LocalLLM stack, "
            "then use its OpenHands MCP connection; this capture script has not been validated against that Windows Editor.",
            file=sys.stderr,
        )
        return 2

    pie_started = False
    images: dict[str, str] = {}
    wardrobe_pose_diagnostics: dict[str, Any] = {}
    hidden_other_vehicle_components: dict[str, bool] = {}
    hidden_cutaway_components: dict[str, bool] = {}
    try:
        stop_pie_and_wait(mcp)
        mcp.call(
            "EditorToolset.LevelToolset.LoadLevel",
            {"levelPath": args.map, "unsavedChangesPolicy": "Fail"},
        )
        mcp.call(
            "EditorToolset.EditorAppToolset.StartPIE",
            {"options": {"bSimulate": False, "playMode": "PlayMode_InEditorFloating", "warmupSeconds": 4}},
        )
        pie_started = True

        worlds = mcp.value(mcp.call("SceneCaptureToolset.SceneCaptureToolset.ListWorlds")) or []
        world = next((entry["world"]["refPath"] for entry in worlds if entry.get("worldType") == "PIE"), None)
        if not world:
            raise RuntimeError(f"PIE started without a capturable world: {worlds}")

        actor_name, vehicle_display_name = VEHICLE_ACTORS[args.vehicle]
        other_vehicle = "van" if args.vehicle == "buggy" else "buggy"
        other_actor_name = VEHICLE_ACTORS[other_vehicle][0]
        prepare_vehicle_selection(mcp, args.vehicle)
        on_foot_character = find_live_character_actor(mcp)
        if not on_foot_character:
            raise RuntimeError("Could not resolve the controlled character for wardrobe pose diagnostics")
        wardrobe_pose_diagnostics["on_foot"] = capture_character_wardrobe_diagnostics(mcp, on_foot_character)
        if args.animation_asset:
            set_seated_animation_asset(mcp, actor_name, args.animation_asset)
        set_seated_animation_pose_time(mcp, actor_name, args.pose_time)
        vehicle_component_transforms = capture_vehicle_component_transforms(mcp, actor_name)
        vehicle_mesh_component = next(
            (entry.get("transform") for name, entry in vehicle_component_transforms.items()
             if name.lower() in {"mesh", "vehiclemesh"} and isinstance(entry.get("transform"), dict)),
            None,
        )
        camera_frame = vehicle_mesh_component or get_actor_transform(mcp, actor_name)

        for filename in ("01-on-foot.png",):
            mcp.capture(world, output_dir / filename, args.resolution)
            images[filename] = "on-foot spawn"
        if mcp.capture_slate_window(output_dir / "01-on-foot-slate.png"):
            images["01-on-foot-slate.png"] = "on-foot gameplay window with UMG HUD"

        hidden_other_vehicle_components = set_actor_rendering_hidden(mcp, other_actor_name, True)
        hold_key(mcp, world, "E", 0.1)
        seated_character = find_live_character_actor(mcp, actor_name)
        if seated_character:
            wardrobe_pose_diagnostics["seated"] = capture_character_wardrobe_diagnostics(mcp, seated_character)
        seated_vehicle_transform = get_actor_transform(mcp, actor_name)
        # Seat targets are authored in the live physics mesh's local frame.
        # Re-read it after entry because the Chaos mesh can settle relative to
        # the pawn root; static and moving occupant views must share that frame.
        camera_frame = get_vehicle_mesh_transform(mcp, actor_name)
        mcp.capture(world, output_dir / "02-chase-entered.png", args.resolution)
        images["02-chase-entered.png"] = f"{vehicle_display_name}, chase camera"
        if mcp.capture_slate_window(output_dir / "02-chase-entered-slate.png"):
            images["02-chase-entered-slate.png"] = f"{vehicle_display_name}, seated HUD prompt in PIE window"
        default_arm_length = 740.0 if args.vehicle == "van" else 500.0
        review_arm_length = 480.0 if args.vehicle == "van" else 330.0
        set_vehicle_review_zoom(mcp, actor_name, review_arm_length)
        hold_action(mcp, world, LOOK_AROUND_ACTION, 12.0, 0.75)
        mcp.capture(world, output_dir / "02b-chase-close-orbit.png", args.resolution)
        images["02b-chase-close-orbit.png"] = (
            f"{vehicle_display_name}, live chase camera after orbit input, temporarily zoomed for seat review"
        )
        hold_action(mcp, world, LOOK_AROUND_ACTION, -12.0, 0.75)
        set_vehicle_review_zoom(mcp, actor_name, default_arm_length)
        pose_diagnostics = capture_pose_diagnostics(mcp)
        set_seat_pose_logging(mcp, actor_name, True)
        time.sleep(1.1)
        pose_bone_telemetry = seat_pose_telemetry_lines(mcp, actor_name)
        steering_wheel_transform_before_drive = get_steering_wheel_transform(mcp, actor_name, args.vehicle)
        side_camera = occupant_side_camera(
            camera_frame, args.vehicle, args.resolution, args.resolution * 9 // 16
        )
        mcp.capture_camera(
            world, side_camera, output_dir / "03-occupant-side.png", args.resolution, args.resolution * 9 // 16
        )
        images["03-occupant-side.png"] = f"{vehicle_display_name}, diagnostic driver-side view"
        mcp.capture_camera(
            world,
            side_camera,
            output_dir / "03-occupant-side-unlit.png",
            args.resolution,
            args.resolution * 9 // 16,
            mode="Unlit",
        )
        images["03-occupant-side-unlit.png"] = (
            f"{vehicle_display_name}, unlit geometry diagnostic; not a lighting or final-art review"
        )
        cutaway_names = (
            ("VanBody", "VanInterior", "VanDriverSideGlass", "VanPassengerSideGlass", "VanWindshield")
            if args.vehicle == "van" else ("Chassis",)
        )
        hidden_cutaway_components = hide_named_components(mcp, actor_name, cutaway_names)
        try:
            mcp.capture_camera(
                world,
                side_camera,
                output_dir / "03b-occupant-cutaway-unlit.png",
                args.resolution,
                args.resolution * 9 // 16,
                mode="Unlit",
            )
            mcp.capture_camera(
                world,
                occupant_detail_camera(camera_frame, args.vehicle),
                output_dir / "03c-occupant-fit-cutaway-lit.png",
                args.resolution,
                args.resolution * 9 // 16,
                mode="Lit",
            )
        finally:
            restore_component_rendering(mcp, hidden_cutaway_components)
            hidden_cutaway_components = {}
        images["03b-occupant-cutaway-unlit.png"] = (
            f"{vehicle_display_name}, unlit cabin cutaway with the body/interior hidden temporarily; not in-game appearance"
        )
        images["03c-occupant-fit-cutaway-lit.png"] = (
            f"{vehicle_display_name}, close lit anatomy view with shell/interior hidden temporarily; not in-game appearance"
        )
        mcp.capture_camera(
            world,
            occupant_interior_camera(camera_frame, args.vehicle),
            output_dir / "04-occupant-interior.png",
            args.resolution,
            args.resolution * 9 // 16,
        )
        images["04-occupant-interior.png"] = f"{vehicle_display_name}, diagnostic cabin view from passenger side"
        hold_key(mcp, world, "C", 0.1)
        mcp.capture(world, output_dir / "05-cockpit.png", args.resolution)
        images["05-cockpit.png"] = "cockpit camera"
        if mcp.capture_slate_window(output_dir / "05-cockpit-slate.png"):
            images["05-cockpit-slate.png"] = f"{vehicle_display_name}, cockpit gameplay window with UMG HUD"
        hold_key(mcp, world, "C", 0.1)
        restore_component_rendering(mcp, hidden_other_vehicle_components)
        hidden_other_vehicle_components = {}

        baseline_logs = set(vehicle_telemetry_lines(mcp, args.vehicle))
        drive_entries = [
            {"key": {"keyName": "W"}, "value": {"x": 1, "y": 0, "z": 0}},
        ]
        if args.steering_key:
            drive_entries.append(
                {"key": {"keyName": args.steering_key}, "value": {"x": 1, "y": 0, "z": 0}}
            )
        elif abs(args.steering_input) > 0.001:
            drive_entries.append(
                {"action": {"refPath": STEERING_ACTION}, "value": {"x": args.steering_input, "y": 0, "z": 0}}
            )
        vehicle_actor_transform_before_drive = get_actor_transform(mcp, actor_name)
        steering_input = mcp.call(
            "InputToolset.InputToolset.ApplyInput",
            {
                "request": {
                    "entries": drive_entries,
                    "durationSeconds": args.drive_seconds,
                    "world": {"refPath": world},
                }
            },
        )
        active_actor_name, vehicle_actor_transform_after_drive = resolve_live_vehicle(mcp, args.vehicle)
        if active_actor_name:
            steering_pose_bone_telemetry = seat_pose_telemetry_lines(mcp, active_actor_name, sample_count=5)
            try:
                steering_wheel_transform_after_drive = get_steering_wheel_transform(mcp, active_actor_name, args.vehicle)
                set_seat_pose_logging(mcp, active_actor_name, False)
            except RuntimeError as error:
                if not is_stale_actor_error(error):
                    raise
                steering_wheel_transform_after_drive = None
        else:
            steering_pose_bone_telemetry = seat_pose_telemetry_lines(mcp, actor_name, sample_count=5)
            steering_wheel_transform_after_drive = None
        mcp.capture(world, output_dir / "06-driving-hud.png", args.resolution)
        has_driving_slate = mcp.capture_slate_window(output_dir / "06-driving-hud-slate.png") is not None
        steering_description = (
            f"keyboard {args.steering_key}" if args.steering_key else f"axis {args.steering_input:.2f}"
        )
        images["06-driving-hud.png"] = f"sustained throttle, steering {steering_description}"
        if has_driving_slate:
            images["06-driving-hud-slate.png"] = f"sustained driving HUD, steering {steering_description}"
        if (args.steering_key or abs(args.steering_input) > 0.001) and active_actor_name:
            # The Chaos skeletal mesh can move relative to the pawn root while
            # suspension and steering are active. Frame occupant captures from
            # the same mesh transform that owns the seat and hand IK, not the
            # root transform, or the driver appears detached from the vehicle.
            try:
                driving_transform = get_vehicle_mesh_transform(mcp, active_actor_name)
            except RuntimeError as error:
                if not is_stale_actor_error(error):
                    raise
                driving_transform = None
            if driving_transform:
                steering_side_camera = occupant_side_camera(
                    driving_transform, args.vehicle, args.resolution, args.resolution * 9 // 16
                )
                mcp.capture_camera(
                    world,
                    steering_side_camera,
                    output_dir / "06b-occupant-steering-side.png",
                    args.resolution,
                    args.resolution * 9 // 16,
                )
                mcp.capture_camera(
                    world,
                    steering_side_camera,
                    output_dir / "06c-occupant-steering-cutaway-unlit.png",
                    args.resolution,
                    args.resolution * 9 // 16,
                    mode="Unlit",
                )
                images["06b-occupant-steering-side.png"] = (
                    f"{vehicle_display_name}, occupied exterior view during sustained steering input"
                )
                images["06c-occupant-steering-cutaway-unlit.png"] = (
                    f"{vehicle_display_name}, unlit geometry diagnostic during steering input; not final appearance"
                )

        forward_logs = [line for line in vehicle_telemetry_lines(mcp, args.vehicle) if line not in baseline_logs]
        reverse_input = hold_key(mcp, world, "S", args.brake_seconds)
        mcp.capture(world, output_dir / "07-braking-reverse-hud.png", args.resolution)
        has_reverse_slate = mcp.capture_slate_window(output_dir / "07-braking-reverse-hud-slate.png") is not None
        images["07-braking-reverse-hud.png"] = "S brake, automatic reverse and reverse drive"
        if has_reverse_slate:
            images["07-braking-reverse-hud-slate.png"] = "reverse-driving HUD and interaction prompt"
        active_actor_after_reverse, _ = resolve_live_vehicle(mcp, args.vehicle)
        seat_runtime_properties = (
            capture_seat_runtime_properties(mcp, active_actor_after_reverse)
            if active_actor_after_reverse
            else {"status": "vehicle was destroyed and no replacement is present after reverse test"}
        )
        drive_logs = [line for line in vehicle_telemetry_lines(mcp, args.vehicle) if line not in baseline_logs]
        automatic_profile_line = next((line for line in baseline_logs if " automatic " in line), None)
        profile_match = re.search(
            r"automatic (\d+)-speed profile, first ([\d.]+)/top ([\d.]+), final ([\d.]+), reverse ([\d.]+), "
            r"shift up/down ([\d.]+)/([\d.]+) RPM, authored/effective redline ([\d.]+)/([\d.]+) RPM, "
            r"peak-power RPM ([\d.]+), target ([\d.]+) MPH, wheel radius ([\d.]+) cm",
            automatic_profile_line or "",
        )
        configured_profile = (
            {
                "forward_gear_count": int(profile_match.group(1)),
                "first_gear_ratio": float(profile_match.group(2)),
                "top_gear_ratio": float(profile_match.group(3)),
                "final_drive_ratio": float(profile_match.group(4)),
                "reverse_gear_ratio": float(profile_match.group(5)),
                "upshift_rpm": float(profile_match.group(6)),
                "downshift_rpm": float(profile_match.group(7)),
                "authored_redline_rpm": float(profile_match.group(8)),
                "effective_redline_rpm": float(profile_match.group(9)),
                "peak_power_rpm": float(profile_match.group(10)),
                "target_top_speed_mph": float(profile_match.group(11)),
                "wheel_radius_cm": float(profile_match.group(12)),
            }
            if profile_match else None
        )
        state_rows: list[dict[str, float | int | str]] = []
        gear_events: list[int] = []
        forward_log_set = set(forward_logs)
        for line in drive_logs:
            state = re.search(
                r"state speed (-?[\d.]+) MPH, gear (-?\d+)/(-?\d+), direction (forward|reverse|stationary), engine ([\d.]+)/([\d.]+) RPM, torque ([\d.]+) Nm, throttle ([\d.]+), brake ([\d.]+), steer (-?[\d.]+), parked (yes|no), grounded (\d+)/(\d+), wheel-brake ([\d.]+) Nm",
                line,
            )
            if state:
                state_rows.append(
                    {
                        "speed_mph": float(state.group(1)),
                        "current_gear": int(state.group(2)),
                        "target_gear": int(state.group(3)),
                        "direction": state.group(4),
                        "engine_rpm": float(state.group(5)),
                        "max_rpm": float(state.group(6)),
                        "estimated_torque_nm": float(state.group(7)),
                        "throttle_input": float(state.group(8)),
                        "brake_input": float(state.group(9)),
                        "steering_input": float(state.group(10)),
                        "parked": state.group(11) == "yes",
                        "grounded_wheels": int(state.group(12)),
                        "wheel_count": int(state.group(13)),
                        "applied_wheel_brake_torque_nm": float(state.group(14)),
                        "phase": "forward_throttle" if line in forward_log_set else "braking_reverse",
                    }
                )
            gear = re.search(r"gear (-?\d+) \(target (-?\d+)\)", line)
            if gear:
                gear_events.append(int(gear.group(1)))

        max_speed = max(
            (float(row["speed_mph"]) for row in state_rows if row["phase"] == "forward_throttle"),
            default=0.0,
        )
        grounded_peak_speed = peak_grounded_forward_speed_mph(state_rows)
        braking_phase_peak_speed = max(
            (float(row["speed_mph"]) for row in state_rows if row["phase"] == "braking_reverse"),
            default=0.0,
        )
        braking_rows = [row for row in state_rows if row["phase"] == "braking_reverse"]
        braking_speed_start = float(braking_rows[0]["speed_mph"]) if braking_rows else 0.0
        braking_speed_end = float(braking_rows[-1]["speed_mph"]) if braking_rows else 0.0
        braking_speed_drop = braking_speed_start - braking_speed_end
        braking_rows_with_input = [row for row in braking_rows if float(row["brake_input"]) >= 0.9]
        max_brake_torque = max(
            (float(row["applied_wheel_brake_torque_nm"]) for row in braking_rows_with_input),
            default=0.0,
        )
        minimum_grounded_wheels = min(
            (int(row["grounded_wheels"]) for row in braking_rows_with_input),
            default=0,
        )
        forward_gears = sorted({gear for gear in gear_events if gear > 0} | {int(row["current_gear"]) for row in state_rows if int(row["current_gear"]) > 0})
        max_gear = max(forward_gears + [0])
        shifted = max_gear >= 2
        all_forward_gears = forward_gears == list(range(1, 7))
        reverse_observed = any(gear < 0 for gear in gear_events) or any(int(row["current_gear"]) < 0 for row in state_rows)
        reverse_motion_observed = any(row["direction"] == "reverse" for row in state_rows)
        reverse_peak_speed = max(
            (abs(float(row["speed_mph"])) for row in state_rows
             if row["phase"] == "braking_reverse" and row["direction"] == "reverse"),
            default=0.0,
        )
        exit_walk_check = None
        if args.require_exit_walk:
            if active_actor_after_reverse:
                exit_walk_check = verify_exit_and_walk(
                    mcp, world, active_actor_after_reverse, output_dir, args.resolution
                )
                exited_character = exit_walk_check.get("on_foot_character_actor")
                if exit_walk_check.get("exited") and exited_character:
                    wardrobe_pose_diagnostics["after_exit_walk"] = capture_character_wardrobe_diagnostics(
                        mcp, exited_character
                    )
                if exit_walk_check.get("exited"):
                    images["08-on-foot-after-exit.png"] = "on-foot movement restored after vehicle exit"
            else:
                exit_walk_check = {
                    "attempted": False,
                    "passed": False,
                    "failure": "no live vehicle actor remained after the drive scenario",
                }
        wardrobe_follow_check = validate_wardrobe_pose_diagnostics(wardrobe_pose_diagnostics)
        for filename, source in mcp.capture_sources.items():
            if "no UMG" in source and filename in images:
                images[filename] += "; offscreen fallback excludes UMG/HUD"
        report = {
            "captured_at_utc": datetime.now(timezone.utc).isoformat(),
            "map": args.map,
            "vehicle": vehicle_display_name,
            "target_top_speed_mph": configured_profile["target_top_speed_mph"] if configured_profile else 95.0,
            "configured_transmission_profile": configured_profile,
            "measured_peak_speed_mph": max_speed,
            "measured_peak_speed_kmh": max_speed * 1.609344,
            "measured_peak_grounded_speed_mph": grounded_peak_speed,
            "braking_phase_peak_speed_mph": braking_phase_peak_speed,
            "braking_speed_start_mph": braking_speed_start,
            "braking_speed_end_mph": braking_speed_end,
            "braking_speed_drop_mph": braking_speed_drop,
            "maximum_applied_wheel_brake_torque_nm": max_brake_torque,
            "minimum_grounded_wheels_during_braking": minimum_grounded_wheels,
            "hud_speed_unit": "mph",
            "highest_forward_gear_observed": max_gear,
            "forward_gears_observed": forward_gears,
            "upshift_observed": shifted,
            "all_six_forward_gears_observed": all_forward_gears,
            "automatic_reverse_gear_observed": reverse_observed,
            "reverse_motion_observed": reverse_motion_observed,
            "reverse_peak_speed_mph": reverse_peak_speed,
            "exit_walk_check": exit_walk_check,
            "wardrobe_pose_diagnostics": wardrobe_pose_diagnostics,
            "wardrobe_follow_check": wardrobe_follow_check,
            "drive_hold_seconds": args.drive_seconds,
            "seated_animation_pose_time_seconds": args.pose_time,
            "seated_animation_asset": seat_runtime_properties.get("SeatedDriverAnimation"),
            "telemetry": state_rows,
            "gear_events": gear_events,
            "raw_telemetry_log": drive_logs,
            "inputs": {
                "forward": mcp.value(steering_input),
                "brake_reverse": mcp.value(reverse_input),
                "steering": args.steering_input,
                "steering_key": args.steering_key,
            },
            "selected_vehicle_actor": actor_name,
            "active_vehicle_actor_after_forward_drive": active_actor_name,
            "active_vehicle_actor_after_brake_reverse": active_actor_after_reverse,
            "vehicle_actor_transform_after_entry": seated_vehicle_transform,
            "occupant_capture_staging": {
                "vehicle_transform_changed_for_capture": False,
                "changes_saved_map": False,
            },
            "vehicle_actor_transform_before_drive": vehicle_actor_transform_before_drive,
            "vehicle_actor_transform_after_drive": vehicle_actor_transform_after_drive,
            "occupant_pose_component_transforms": pose_diagnostics,
            "vehicle_component_transforms": vehicle_component_transforms,
            "seat_runtime_properties": seat_runtime_properties,
            "occupant_pose_bone_telemetry_vehicle_local_cm": pose_bone_telemetry,
            "steering_pose_bone_telemetry_vehicle_local_cm": steering_pose_bone_telemetry,
            "seat_center_hand_positions_vehicle_local_cm": parse_driver_hand_samples(pose_bone_telemetry),
            "steering_hand_positions_vehicle_local_cm": parse_driver_hand_samples(steering_pose_bone_telemetry),
            "steering_wheel_transform_before_drive": steering_wheel_transform_before_drive,
            "steering_wheel_transform_after_drive": steering_wheel_transform_after_drive,
            "screenshots": images,
            "capture_sources": mcp.capture_sources,
            "capture_warnings": mcp.capture_warnings,
            "screenshot_directory": str(output_dir),
        }
        (output_dir / "vehicle-review.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
        print(json.dumps({k: report[k] for k in ("target_top_speed_mph", "measured_peak_speed_mph", "measured_peak_grounded_speed_mph", "highest_forward_gear_observed", "forward_gears_observed", "all_six_forward_gears_observed", "automatic_reverse_gear_observed", "reverse_motion_observed", "reverse_peak_speed_mph", "braking_speed_drop_mph", "maximum_applied_wheel_brake_torque_nm", "minimum_grounded_wheels_during_braking", "exit_walk_check", "wardrobe_follow_check", "screenshot_directory")}, indent=2))
        for name in images:
            print(f"Saved {output_dir / name}")
        if not shifted and not args.allow_no_upshift:
            print(f"FAIL: sustained W did not produce an observed automatic upshift in {vehicle_display_name}", file=sys.stderr)
            return 1
        if args.require_all_forward_gears and not all_forward_gears:
            print(f"FAIL: sustained W did not observe all six forward gears in {vehicle_display_name}", file=sys.stderr)
            return 1
        if args.require_reverse and not (reverse_observed and reverse_motion_observed):
            print(f"FAIL: held S did not verify both automatic reverse selection and reverse movement in {vehicle_display_name}", file=sys.stderr)
            return 1
        if args.require_reverse and reverse_peak_speed > args.max_reverse_speed_mph:
            print(
                f"FAIL: reverse speed {reverse_peak_speed:.1f} mph exceeds the {args.max_reverse_speed_mph:.1f} mph acceptance limit",
                file=sys.stderr,
            )
            return 1
        if args.require_exit_walk and not exit_walk_check.get("passed", False):
            print(f"FAIL: vehicle exit/walk regression check failed: {exit_walk_check}", file=sys.stderr)
            return 1
        if args.require_wardrobe_follow and not wardrobe_follow_check["passed"]:
            print(f"FAIL: clothing did not stay on the presentation mesh through pose changes: {wardrobe_follow_check}", file=sys.stderr)
            return 1
        target_top_speed = configured_profile["target_top_speed_mph"] if configured_profile else 95.0
        if args.require_top_speed and grounded_peak_speed < target_top_speed:
            print(
                f"FAIL: grounded forward speed {grounded_peak_speed:.1f} mph did not reach the {target_top_speed:.1f} mph design target",
                file=sys.stderr,
            )
            return 1
        return 0
    finally:
        if hidden_cutaway_components:
            try:
                restore_component_rendering(mcp, hidden_cutaway_components)
            except Exception as error:
                print(f"Warning: cutaway visibility restore failed: {error}", file=sys.stderr)
        if hidden_other_vehicle_components:
            try:
                restore_component_rendering(mcp, hidden_other_vehicle_components)
            except Exception as error:
                print(f"Warning: secondary vehicle visibility restore failed: {error}", file=sys.stderr)
        if pie_started:
            try:
                stop_pie_and_wait(mcp)
            except Exception as error:  # keep the captured review if PIE shutdown itself fails
                print(f"Warning: PIE cleanup failed: {error}", file=sys.stderr)


if __name__ == "__main__":
    raise SystemExit(main())
