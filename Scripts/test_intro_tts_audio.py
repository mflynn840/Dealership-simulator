#!/usr/bin/env python3
"""Verify every recorded voice line used by the opening and taxi radio."""

from __future__ import annotations

import hashlib
import json
import unittest
import wave
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MANIFEST_PATH = ROOT / "Assets/Source/GameAudio/Voice/recording_manifest.json"
REQUIRED_OPENING_IDS = {
    "VO_FuneralEulogy",
    "VO_LawyerInheritance",
    "VO_OpeningAccidentCall",
    "VO_OpeningFatherDrive",
    "VO_OpeningMotherDrive",
    "VO_mara_startup_call",
    "VO_mayor_startup_greeting",
}
REQUIRED_RADIO_IDS = {f"EC987_Seg{index:02}" for index in range(1, 7)}
EXPECTED_MODEL = "Qwen/Qwen3-TTS-12Hz-1.7B-VoiceDesign"


class IntroTtsAudioTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.manifest = json.loads(MANIFEST_PATH.read_text(encoding="utf-8"))
        cls.recordings = {recording["id"]: recording for recording in cls.manifest["recordings"]}

    def test_opening_and_radio_speech_is_generated_by_project_tts(self) -> None:
        self.assertEqual(self.manifest["model"], EXPECTED_MODEL)
        expected = REQUIRED_OPENING_IDS | REQUIRED_RADIO_IDS
        self.assertTrue(expected.issubset(self.recordings), f"Missing manifest records: {sorted(expected - self.recordings.keys())}")
        for recording_id in sorted(expected):
            recording = self.recordings[recording_id]
            expected_kind = "radio" if recording_id in REQUIRED_RADIO_IDS else "interaction"
            self.assertEqual(recording["kind"], expected_kind, recording_id)
            self.assertTrue(recording.get("spoken_text", "").strip(), recording_id)
            self.assertTrue(recording.get("speaker"), recording_id)
            self.assertRegex(recording.get("sha256", ""), r"^[0-9a-f]{64}$", recording_id)

    def test_opening_and_radio_wavs_match_the_manifest(self) -> None:
        expected = REQUIRED_OPENING_IDS | REQUIRED_RADIO_IDS
        for recording_id in sorted(expected):
            recording = self.recordings[recording_id]
            wav_path = ROOT / recording["file"]
            self.assertTrue(wav_path.is_file(), f"Missing WAV: {wav_path}")
            digest = hashlib.sha256(wav_path.read_bytes()).hexdigest()
            self.assertEqual(digest, recording["sha256"], recording_id)
            with wave.open(str(wav_path), "rb") as source:
                self.assertEqual(source.getnchannels(), 1, recording_id)
                self.assertEqual(source.getsampwidth(), 2, recording_id)
                self.assertGreater(source.getnframes(), 0, recording_id)


if __name__ == "__main__":
    unittest.main()
