from __future__ import annotations

import base64
import json
import struct
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import mcp_gameplay_video as capture


def png_frame(width: int = 640, height: int = 360) -> bytes:
    header = capture.PNG_SIGNATURE + struct.pack(">I", 13) + b"IHDR"
    return header + struct.pack(">II", width, height) + b"\x08\x02\x00\x00\x00"


class FakeMCP:
    def __init__(self, image: bytes | None = None) -> None:
        self.image = image or png_frame()
        self.calls = []

    def call(self, tool: str, arguments: dict) -> dict:
        self.calls.append((tool, arguments))
        return {"content": [{"type": "image", "data": base64.b64encode(self.image).decode()}]}

    @staticmethod
    def value(_result: dict) -> None:
        return None


class McpGameplayVideoTests(unittest.TestCase):
    def setUp(self) -> None:
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.mcp = FakeMCP()
        self.recorder = capture.ViewportVideoRecorder(
            self.mcp, "/PIE/Lvl_CountyDrivingSandbox", self.root / "run", fps=2
        )

    def test_captures_real_viewport_pngs_at_stable_resolution(self) -> None:
        first = self.recorder.capture_frame()
        second = self.recorder.capture_frame()
        self.assertTrue(first.is_file())
        self.assertTrue(second.is_file())
        self.assertEqual((640, 360), self.recorder.frame_dimensions)
        self.assertEqual(2, len(self.mcp.calls))
        self.assertEqual("SceneCaptureToolset.SceneCaptureToolset.CaptureGameViewport", self.mcp.calls[0][0])

    def test_rejects_bad_or_changing_viewport_frames(self) -> None:
        self.mcp.image = b"not a png"
        with self.assertRaisesRegex(capture.CaptureError, "invalid PNG"):
            self.recorder.capture_frame()
        self.mcp.image = png_frame(800, 450)
        self.recorder.capture_frame()
        self.mcp.image = png_frame(1024, 576)
        with self.assertRaisesRegex(capture.CaptureError, "dimensions changed"):
            self.recorder.capture_frame()

    def test_requires_multiple_frames_before_encoding(self) -> None:
        self.recorder.capture_frame()
        with self.assertRaisesRegex(capture.CaptureError, "At least two"):
            self.recorder.encode(self.root / "run" / "gameplay.mp4", ffmpeg="ffmpeg")

    def test_encodes_video_and_records_audio_limitation_and_hash(self) -> None:
        self.recorder.capture_frame()
        self.recorder.capture_frame()
        output = self.root / "run" / "gameplay.mp4"

        def fake_ffmpeg(command: list[str], **_kwargs) -> None:
            self.assertIn("-an", command)
            output.write_bytes(b"encoded-mp4-fixture")

        with patch.object(capture.subprocess, "run", side_effect=fake_ffmpeg):
            self.recorder.encode(output, ffmpeg="ffmpeg")
        manifest_path = self.recorder.write_manifest(output)
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        self.assertFalse(manifest["audio_included"])
        self.assertEqual(2, manifest["frame_count"])
        self.assertEqual((640, 360), tuple(manifest["frame_dimensions"].values()))
        self.assertEqual({"right": 0, "bottom": 0}, manifest["encoding_padding_pixels"])
        self.assertGreater(manifest["duration_seconds"], 0)
        self.assertGreater(manifest["encoded_frame_rate"], 0)
        self.assertEqual(capture.hashlib.sha256(output.read_bytes()).hexdigest(), manifest["video_sha256"])

    def test_pads_odd_viewport_dimensions_for_h264(self) -> None:
        self.mcp.image = png_frame(1280, 723)
        self.recorder.capture_frame()
        self.recorder.capture_frame()
        output = self.root / "run" / "gameplay.mp4"
        commands = []

        def fake_ffmpeg(command: list[str], **_kwargs) -> None:
            commands.append(command)
            output.write_bytes(b"encoded-mp4-fixture")

        with patch.object(capture.subprocess, "run", side_effect=fake_ffmpeg):
            self.recorder.encode(output, ffmpeg="ffmpeg")
        manifest = json.loads(self.recorder.write_manifest(output).read_text(encoding="utf-8"))
        command = commands[0]
        self.assertEqual("pad=ceil(iw/2)*2:ceil(ih/2)*2", command[command.index("-vf") + 1])
        self.assertEqual({"width": 1280, "height": 723}, manifest["frame_dimensions"])
        self.assertEqual({"right": 0, "bottom": 1}, manifest["encoding_padding_pixels"])

    def test_manifest_uses_elapsed_recording_duration(self) -> None:
        self.recorder.start_clock(monotonic_time=10.0)
        with patch.object(capture.time, "monotonic", side_effect=[11.0, 12.0]):
            self.recorder.capture_frame()
            self.recorder.capture_frame()
        self.recorder.finish_clock(monotonic_time=12.5)
        output = self.root / "run" / "gameplay.mp4"
        output.write_bytes(b"encoded-mp4-fixture")

        manifest = json.loads(self.recorder.write_manifest(output).read_text(encoding="utf-8"))
        self.assertEqual(2.5, manifest["duration_seconds"])
        self.assertEqual(0.8, manifest["encoded_frame_rate"])

    def test_find_pie_world_resolves_editor_world_reference(self) -> None:
        class WorldsMCP:
            @staticmethod
            def value(_result):
                return [{"worldType": "Editor", "world": {"refPath": "/Editor/Map"}},
                        {"worldType": "PIE", "world": {"refPath": "/PIE/Map"}}]

            @staticmethod
            def call(_tool, _arguments=None):
                return {}

        self.assertEqual("/PIE/Map", capture.find_pie_world(WorldsMCP()))

    def test_find_pie_world_rejects_invalid_collection(self) -> None:
        class InvalidWorldsMCP:
            @staticmethod
            def value(_result):
                return {"worldType": "PIE"}

            @staticmethod
            def call(_tool, _arguments=None):
                return {}

        with self.assertRaisesRegex(capture.CaptureError, "non-list world collection"):
            capture.find_pie_world(InvalidWorldsMCP())


if __name__ == "__main__":
    unittest.main()
