#!/usr/bin/env python3
"""Generate original, stylized range audio sources for the County combat prototype.

The sounds are intentionally synthetic game effects and do not reproduce real firearms.
Run this before importing with Unreal's SoundWaveToolset.ImportFile.
"""

from __future__ import annotations

import argparse
import math
import random
import struct
import wave
from pathlib import Path

SAMPLE_RATE = 22050


def envelope(t: float, decay: float) -> float:
    return math.exp(-t / decay) if t >= 0.0 else 0.0


def render(profile: dict[str, float], seed: int) -> list[float]:
    rng = random.Random(seed)
    count = int(SAMPLE_RATE * profile["duration"])
    samples = [0.0] * count
    low_noise = 0.0

    for index in range(count):
        t = index / SAMPLE_RATE
        white = rng.uniform(-1.0, 1.0)
        low_noise = low_noise * 0.88 + white * 0.12
        snap = white * profile.get("snap", 0.0) * envelope(t, profile.get("snap_decay", 0.025))
        body = low_noise * profile.get("body_noise", 0.0) * envelope(t, profile.get("body_decay", 0.12))
        bass_frequency = profile.get("bass_frequency", 0.0)
        bass = math.sin(2.0 * math.pi * bass_frequency * t) * profile.get("bass", 0.0) * envelope(t, profile.get("bass_decay", 0.2))
        ring_frequency = profile.get("ring_frequency", 0.0)
        ring = math.sin(2.0 * math.pi * ring_frequency * t) * profile.get("ring", 0.0) * envelope(t, profile.get("ring_decay", 0.08))
        echo = 0.0
        for delay, gain in profile.get("echoes", []):
            echo += white * gain * envelope(t - delay, 0.035)
        samples[index] = snap + body + bass + ring + echo

    peak = max((abs(sample) for sample in samples), default=1.0)
    scale = 0.92 / max(peak, 1.0e-6)
    return [max(-1.0, min(1.0, sample * scale)) for sample in samples]


def write_wav(path: Path, samples: list[float]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "wb") as output:
        output.setnchannels(1)
        output.setsampwidth(2)
        output.setframerate(SAMPLE_RATE)
        output.writeframes(b"".join(struct.pack("<h", int(sample * 32767.0)) for sample in samples))


PROFILES = {
    "County_Handgun_Fire": {"duration": 0.28, "snap": 0.92, "snap_decay": 0.018, "body_noise": 0.28, "body_decay": 0.10, "bass_frequency": 112, "bass": 0.40, "bass_decay": 0.12, "ring_frequency": 820, "ring": 0.06, "ring_decay": 0.035},
    "County_Shotgun_Fire": {"duration": 0.46, "snap": 0.75, "snap_decay": 0.034, "body_noise": 0.55, "body_decay": 0.20, "bass_frequency": 58, "bass": 0.72, "bass_decay": 0.28, "ring_frequency": 260, "ring": 0.13, "ring_decay": 0.11},
    "County_Rifle_Fire": {"duration": 0.32, "snap": 0.98, "snap_decay": 0.015, "body_noise": 0.28, "body_decay": 0.095, "bass_frequency": 128, "bass": 0.34, "bass_decay": 0.12, "ring_frequency": 520, "ring": 0.08, "ring_decay": 0.055},
    "County_Precision_Fire": {"duration": 0.62, "snap": 0.90, "snap_decay": 0.02, "body_noise": 0.44, "body_decay": 0.28, "bass_frequency": 52, "bass": 0.54, "bass_decay": 0.34, "ring_frequency": 360, "ring": 0.11, "ring_decay": 0.16, "echoes": [(0.13, 0.18), (0.27, 0.08)]},
    "County_Automatic_Fire": {"duration": 0.25, "snap": 1.0, "snap_decay": 0.013, "body_noise": 0.22, "body_decay": 0.08, "bass_frequency": 96, "bass": 0.33, "bass_decay": 0.10, "ring_frequency": 640, "ring": 0.05, "ring_decay": 0.04},
    "County_Reload_Handgun": {"duration": 0.52, "snap": 0.22, "snap_decay": 0.013, "body_noise": 0.16, "body_decay": 0.05, "bass_frequency": 142, "bass": 0.12, "bass_decay": 0.07, "ring_frequency": 1250, "ring": 0.10, "ring_decay": 0.035, "echoes": [(0.16, 0.20), (0.34, 0.12)]},
    "County_Reload_Shotgun": {"duration": 0.72, "snap": 0.18, "snap_decay": 0.02, "body_noise": 0.22, "body_decay": 0.08, "bass_frequency": 76, "bass": 0.22, "bass_decay": 0.14, "ring_frequency": 740, "ring": 0.08, "ring_decay": 0.05, "echoes": [(0.13, 0.16), (0.42, 0.21)]},
    "County_Reload_Rifle": {"duration": 0.58, "snap": 0.20, "snap_decay": 0.013, "body_noise": 0.17, "body_decay": 0.06, "bass_frequency": 118, "bass": 0.14, "bass_decay": 0.08, "ring_frequency": 980, "ring": 0.08, "ring_decay": 0.04, "echoes": [(0.12, 0.18), (0.30, 0.13)]},
    "County_Weapon_Empty": {"duration": 0.16, "snap": 0.16, "snap_decay": 0.01, "body_noise": 0.12, "body_decay": 0.045, "bass_frequency": 180, "bass": 0.06, "bass_decay": 0.04, "ring_frequency": 1450, "ring": 0.12, "ring_decay": 0.035, "echoes": [(0.065, 0.20)]},
    "County_Impact_Metal": {"duration": 0.42, "snap": 0.22, "snap_decay": 0.01, "body_noise": 0.08, "body_decay": 0.07, "bass_frequency": 210, "bass": 0.08, "bass_decay": 0.07, "ring_frequency": 1180, "ring": 0.54, "ring_decay": 0.28},
    "County_Impact_Concrete": {"duration": 0.18, "snap": 0.56, "snap_decay": 0.012, "body_noise": 0.24, "body_decay": 0.045, "bass_frequency": 125, "bass": 0.11, "bass_decay": 0.065},
    "County_Impact_Wood": {"duration": 0.22, "snap": 0.32, "snap_decay": 0.014, "body_noise": 0.26, "body_decay": 0.07, "bass_frequency": 94, "bass": 0.17, "bass_decay": 0.085},
    "County_Impact_Paper": {"duration": 0.12, "snap": 0.42, "snap_decay": 0.007, "body_noise": 0.23, "body_decay": 0.034, "bass_frequency": 220, "bass": 0.04, "bass_decay": 0.03},
    "County_Impact_Glass": {"duration": 0.48, "snap": 0.28, "snap_decay": 0.009, "body_noise": 0.10, "body_decay": 0.06, "bass_frequency": 420, "bass": 0.05, "bass_decay": 0.08, "ring_frequency": 2350, "ring": 0.44, "ring_decay": 0.31},
}


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--output-dir", type=Path, default=Path("Saved/CombatAudioSource"))
    args = parser.parse_args()
    for index, (name, profile) in enumerate(PROFILES.items(), start=1):
        path = args.output_dir / f"{name}.wav"
        write_wav(path, render(profile, seed=20261213 + index))
        print(path)


if __name__ == "__main__":
    main()
