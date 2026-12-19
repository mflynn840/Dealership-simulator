#!/usr/bin/env python3
"""Record live Unreal MCP game-viewport frames to MP4 for local visual QA.

This fallback captures real rendered frames from a running PIE world. It keeps
every PNG frame beside the MP4 for screenshot review. Unreal MCP viewport
capture has no audio stream; the manifest records that limitation explicitly.
"""

from __future__ import annotations

import argparse
import base64
import hashlib
import json
import shutil
import struct
import subprocess
import sys
import time
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Scripts"))
from capture_vehicle_review import UnrealMCP  # noqa: E402

LIST_WORLDS = "SceneCaptureToolset.SceneCaptureToolset.ListWorlds"
CAPTURE_VIEWPORT = "SceneCaptureToolset.SceneCaptureToolset.CaptureGameViewport"
PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"


class CaptureError(RuntimeError):
    """The requested live gameplay capture could not be completed."""


def png_dimensions(image: bytes) -> tuple[int, int]:
    if len(image) < 24 or image[:8] != PNG_SIGNATURE or image[12:16] != b"IHDR":
        raise CaptureError("Unreal MCP returned an invalid PNG frame")
    width, height = struct.unpack(">II", image[16:24])
    if width < 320 or height < 180:
        raise CaptureError(f"Unreal MCP returned an undersized frame: {width}x{height}")
    return width, height


def find_pie_world(mcp: UnrealMCP) -> str | None:
    worlds = mcp.value(mcp.call(LIST_WORLDS)) or []
    if isinstance(worlds, str):
        try:
            worlds = json.loads(worlds)
        except json.JSONDecodeError as error:
            raise CaptureError(f"Unreal MCP returned an invalid world list: {worlds}") from error
    if not isinstance(worlds, list):
        raise CaptureError(f"Unreal MCP returned a non-list world collection: {worlds!r}")
    for entry in worlds:
        if not isinstance(entry, dict):
            continue
        if entry.get("worldType") == "PIE" and isinstance(entry.get("world"), dict):
            ref = entry["world"].get("refPath")
            if isinstance(ref, str) and ref:
                return ref
    return None


class ViewportVideoRecorder:
    """Collects rendered game frames and encodes them without synthesizing content."""

    def __init__(self, mcp: UnrealMCP, world_ref: str, output_dir: Path,
                 fps: int = 5, resolution: int = 1280) -> None:
        if not world_ref:
            raise ValueError("world_ref is required")
        if not 1 <= fps <= 30:
            raise ValueError("fps must be between 1 and 30")
        if not 640 <= resolution <= 3840:
            raise ValueError("resolution must be between 640 and 3840")
        self.mcp = mcp
        self.world_ref = world_ref
        self.output_dir = output_dir
        self.frames_dir = output_dir / "frames"
        self.fps = fps
        self.resolution = resolution
        self.frames: list[Path] = []
        self.frame_timestamps_seconds: list[float] = []
        self.frame_dimensions: tuple[int, int] | None = None
        self.started_at_utc: str | None = None
        self._clock_started_at: float | None = None
        self.recorded_duration_seconds: float | None = None

    def _capture_duration(self) -> float:
        if self.recorded_duration_seconds is not None and self.recorded_duration_seconds > 0:
            return self.recorded_duration_seconds
        if self.frame_timestamps_seconds:
            # Keep a non-zero final frame interval when a test or caller writes
            # the manifest without running the live PIE stop watcher.
            return max(self.frame_timestamps_seconds[-1] + 1.0 / self.fps,
                       len(self.frames) / self.fps)
        raise CaptureError("Cannot determine capture duration without recorded frames")

    def start_clock(self, monotonic_time: float | None = None) -> None:
        self._clock_started_at = time.monotonic() if monotonic_time is None else monotonic_time
        self.started_at_utc = datetime.now(timezone.utc).isoformat()

    def finish_clock(self, monotonic_time: float | None = None) -> None:
        if self._clock_started_at is None:
            raise CaptureError("Capture clock was not started")
        ended_at = time.monotonic() if monotonic_time is None else monotonic_time
        self.recorded_duration_seconds = max(0.0, ended_at - self._clock_started_at)

    def capture_frame(self) -> Path:
        if self._clock_started_at is None:
            self.start_clock()
        frame_timestamp = max(0.0, time.monotonic() - self._clock_started_at)
        result = self.mcp.call(CAPTURE_VIEWPORT, {
            "world": {"refPath": self.world_ref},
            "maxResolution": self.resolution,
        })
        image_block = next((block for block in result.get("content", [])
                            if block.get("type") == "image"), None)
        if not image_block or not image_block.get("data"):
            raise CaptureError(f"Viewport capture returned no image: {self.mcp.value(result)}")
        try:
            image = base64.b64decode(image_block["data"], validate=True)
        except (ValueError, TypeError) as error:
            raise CaptureError("Unreal MCP returned malformed image data") from error
        dimensions = png_dimensions(image)
        if self.frame_dimensions and dimensions != self.frame_dimensions:
            raise CaptureError(
                f"Viewport dimensions changed during capture: {self.frame_dimensions} -> {dimensions}"
            )
        self.frame_dimensions = dimensions
        self.frames_dir.mkdir(parents=True, exist_ok=True)
        path = self.frames_dir / f"frame_{len(self.frames):06d}.png"
        path.write_bytes(image)
        self.frames.append(path)
        self.frame_timestamps_seconds.append(frame_timestamp)
        return path

    def encode(self, output_path: Path, ffmpeg: str | None = None) -> Path:
        if len(self.frames) < 2:
            raise CaptureError("At least two real viewport frames are required to create a video")
        executable = ffmpeg or shutil.which("ffmpeg")
        if not executable:
            raise CaptureError("FFmpeg is unavailable; install or configure the local FFmpeg executable")
        duration = self._capture_duration()
        encoded_fps = len(self.frames) / duration
        output_path.parent.mkdir(parents=True, exist_ok=True)
        command = [
            executable, "-hide_banner", "-loglevel", "error", "-y",
            "-framerate", f"{encoded_fps:.6f}",
            "-i", str(self.frames_dir / "frame_%06d.png"),
            # H.264 yuv420p requires even dimensions; preserve every captured
            # pixel and pad only the right/bottom edge when the viewport is odd.
            "-vf", "pad=ceil(iw/2)*2:ceil(ih/2)*2",
            "-an", "-c:v", "libx264", "-pix_fmt", "yuv420p",
            "-movflags", "+faststart", str(output_path),
        ]
        try:
            subprocess.run(command, check=True, capture_output=True, text=True)
        except subprocess.CalledProcessError as error:
            details = (error.stderr or error.stdout or "").strip()
            raise CaptureError(f"FFmpeg failed to encode the viewport recording: {details}") from error
        if not output_path.is_file() or output_path.stat().st_size == 0:
            raise CaptureError("FFmpeg completed without producing an MP4")
        return output_path

    def write_manifest(self, video_path: Path) -> Path:
        if not self.frames or not self.frame_dimensions:
            raise CaptureError("Cannot write a capture manifest before recording frames")
        duration = self._capture_duration()
        manifest = {
            "capture_source": "Unreal MCP SceneCaptureToolset.CaptureGameViewport",
            "world_ref": self.world_ref,
            "started_at_utc": self.started_at_utc,
            "target_frame_rate": self.fps,
            "encoded_frame_rate": len(self.frames) / duration,
            "frame_count": len(self.frames),
            "frame_dimensions": {
                "width": self.frame_dimensions[0],
                "height": self.frame_dimensions[1],
            },
            "encoding_padding_pixels": {
                "right": self.frame_dimensions[0] % 2,
                "bottom": self.frame_dimensions[1] % 2,
            },
            "duration_seconds": duration,
            "frame_timestamps_seconds": self.frame_timestamps_seconds,
            "video_path": str(video_path),
            "video_sha256": hashlib.sha256(video_path.read_bytes()).hexdigest(),
            "frames_directory": str(self.frames_dir),
            "audio_included": False,
            "limitations": ["No gameplay audio is included in this MCP viewport capture."],
        }
        manifest_path = self.output_dir / "capture_manifest.json"
        manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
        return manifest_path


def record_live_pie(mcp: UnrealMCP, output_dir: Path, *, fps: int, resolution: int,
                    start_timeout: float, max_duration: float,
                    stop_grace_seconds: float = 1.5) -> ViewportVideoRecorder:
    """Wait for PIE, sample its actual viewport, and finish when PIE stops."""
    deadline = time.monotonic() + start_timeout
    world_ref = None
    while time.monotonic() < deadline:
        world_ref = find_pie_world(mcp)
        if world_ref:
            break
        time.sleep(0.25)
    if not world_ref:
        raise CaptureError(f"No PIE world appeared within {start_timeout:g} seconds")

    recorder = ViewportVideoRecorder(mcp, world_ref, output_dir, fps, resolution)
    started = time.monotonic()
    recorder.start_clock(started)
    next_capture = started
    pie_missing_since: float | None = None
    while time.monotonic() - started < max_duration:
        current_world = find_pie_world(mcp)
        now = time.monotonic()
        if current_world != world_ref:
            if pie_missing_since is None:
                pie_missing_since = now
            if now - pie_missing_since >= stop_grace_seconds:
                break
            time.sleep(0.1)
            continue
        pie_missing_since = None
        if now >= next_capture:
            recorder.capture_frame()
            next_capture = max(next_capture + 1.0 / fps, time.monotonic())
        else:
            time.sleep(min(next_capture - now, 0.1))
    recorder.finish_clock()
    if len(recorder.frames) < 2:
        raise CaptureError(f"PIE ended after only {len(recorder.frames)} captured frame(s)")
    return recorder


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=8001, help="Loopback Unreal MCP port")
    parser.add_argument("--output", type=Path, required=True, help="Output directory for MP4 and retained frames")
    parser.add_argument("--fps", type=int, default=5, help="Viewport samples per second, from 1 to 30")
    parser.add_argument("--resolution", type=int, default=1280, help="Longest viewport edge")
    parser.add_argument("--start-timeout", type=float, default=120.0, help="Seconds to wait for PIE to start")
    parser.add_argument("--max-duration", type=float, default=180.0, help="Maximum PIE recording duration")
    args = parser.parse_args()
    if args.start_timeout <= 0 or args.max_duration <= 0:
        parser.error("--start-timeout and --max-duration must be positive")

    output_dir = args.output if args.output.is_absolute() else ROOT / args.output
    output_dir.mkdir(parents=True, exist_ok=True)
    mcp = UnrealMCP(args.port)
    try:
        mcp.initialize()
        recorder = record_live_pie(
            mcp, output_dir, fps=args.fps, resolution=args.resolution,
            start_timeout=args.start_timeout, max_duration=args.max_duration,
        )
        video = recorder.encode(output_dir / "gameplay.mp4")
        manifest = recorder.write_manifest(video)
        print(json.dumps({
            "status": "passed",
            "video": str(video),
            "manifest": str(manifest),
            "frames": len(recorder.frames),
            "screenshots_directory": str(recorder.frames_dir),
            "audio_included": False,
        }, indent=2))
        return 0
    except (CaptureError, OSError, RuntimeError, ValueError) as error:
        print(f"Gameplay video capture failed: {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
