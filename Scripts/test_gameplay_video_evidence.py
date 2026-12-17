from __future__ import annotations

import argparse
import json
import struct
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import gameplay_video_evidence as evidence


def box(kind: bytes, payload: bytes) -> bytes:
    return struct.pack(">I4s", 8 + len(payload), kind) + payload


class GameplayVideoEvidenceTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        override = patch.object(evidence, "ROOT", self.root)
        override.start()
        self.addCleanup(override.stop)
        video = self.root / "input.mp4"
        # Minimal container fixture. Live decoding is owned by gameplay-video-mcp.
        video.write_bytes(box(b"ftyp", b"isom") + box(b"mdat", b"frames") + box(b"moov", b"index"))
        report = self.root / "test.json"
        report.write_text('{"assertions": ["door opened"]}', encoding="utf-8")
        log = self.root / "editor.log"
        log.write_text("Editor log\n", encoding="utf-8")
        self.args = argparse.Namespace(
            scenario="building-interior", run_id="office-qa", location="Bp_Building03_1",
            commit="a" * 40, engine_build="UE 5.9 Windows", map="County Sandbox",
            capture_source="windows-editor", seed="42", video=video, report=report,
            log=[log], telemetry=[report],
        )

    def test_bundle_preserves_input_and_prepares_the_local_mcp_request(self):
        output = evidence.prepare(self.args)
        manifest = json.loads((output / "manifest.json").read_text())
        request = json.loads((output / "analyze_gameplay.json").read_text())
        self.assertEqual(self.args.location, manifest["location"])
        self.assertEqual(self.args.run_id, request["session_id"])
        self.assertEqual("building-interior", request["workflow_id"])
        self.assertEqual(self.args.video.read_bytes(), Path(request["video_path"]).read_bytes())
        self.assertEqual(evidence._sha256(self.args.video), manifest["files"][0]["sha256"])
        self.assertEqual(2, len(request["telemetry_paths"]))
        with self.assertRaises(FileExistsError):
            evidence.prepare(self.args)

    def test_incomplete_mp4_is_rejected_before_creating_a_run(self):
        self.args.video.write_bytes(box(b"ftyp", b"isom") + box(b"mdat", b"frames")[:-1])
        with self.assertRaisesRegex(ValueError, "truncated"):
            evidence.prepare(self.args)
        self.assertFalse((self.root / "Saved").exists())

    def test_terminal_review_matches_submission_video_and_job(self):
        output = evidence.prepare(self.args)
        submission = self.root / "submission.json"
        result = self.root / "result.json"
        submission.write_text('{"video_id":"video-a","job":{"id":"job-a"}}', encoding="utf-8")
        job = {"video_id": "video-b", "id": "job-a", "status": "completed", "job_type": "analysis"}
        result.write_text(json.dumps({"job": job, "annotations": []}), encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "different video"):
            evidence.retain_review(self.args.run_id, submission, result)
        job["video_id"] = "video-a"
        result.write_text(json.dumps({"job": job, "annotations": []}), encoding="utf-8")
        self.assertEqual(output / "mcp-analysis-job-a.json",
                         evidence.retain_review(self.args.run_id, submission, result))


if __name__ == "__main__":
    unittest.main()
