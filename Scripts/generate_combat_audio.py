#!/usr/bin/env python3
"""Generate all currently referenced original County game sound-effect WAVs.

The sounds are deterministic synthetic game effects, not field recordings or
recordings of real firearms. Sources are kept with the generated voice tracks
under Assets/Source/GameAudio/SFX/ and imported through the Windows Editor.
"""

from __future__ import annotations

import argparse
import math
import random
import struct
import wave
from pathlib import Path

SAMPLE_RATE = 24000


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


def tone(samples: list[float], start: float, duration: float, hz: float, gain: float, decay: float = 16.0, end_hz: float | None = None) -> None:
    begin = max(0, int(start * SAMPLE_RATE))
    finish = min(len(samples), begin + int(duration * SAMPLE_RATE))
    for index in range(begin, finish):
        t = (index - begin) / SAMPLE_RATE
        alpha = t / max(duration, 1.0e-4)
        frequency = hz + ((end_hz - hz) * alpha if end_hz is not None else 0.0)
        fade = math.exp(-decay * t) * min(1.0, t / 0.004)
        samples[index] += math.sin(2.0 * math.pi * frequency * t) * gain * fade


def noise_burst(samples: list[float], start: float, duration: float, gain: float, decay: float, color: float = 0.0, seed: int = 1) -> None:
    rng = random.Random(seed)
    low = 0.0
    begin = max(0, int(start * SAMPLE_RATE))
    finish = min(len(samples), begin + int(duration * SAMPLE_RATE))
    for index in range(begin, finish):
        t = (index - begin) / SAMPLE_RATE
        white = rng.uniform(-1.0, 1.0)
        low = low * 0.84 + white * 0.16
        samples[index] += (white * (1.0 - color) + low * color) * gain * math.exp(-decay * t)


def finish_effect(samples: list[float], peak: float = 0.82) -> list[float]:
    maximum = max((abs(sample) for sample in samples), default=1.0)
    scale = min(peak / max(maximum, 1.0e-6), 1.0)
    return [max(-0.98, min(0.98, sample * scale)) for sample in samples]


def render_general(name: str, seed: int) -> list[float]:
    durations = {
        "SFX_AmbientCountyBirds": 8.0,
        "SFX_CarEngine_Loop": 4.0,
        "SFX_TireRoad_Loop": 4.0,
        "SFX_Footstep_Asphalt_01": 0.34,
        "SFX_Footstep_Asphalt_02": 0.34,
        "SFX_Footstep_Asphalt_03": 0.34,
        "SFX_Footstep_Grass_01": 0.38,
        "SFX_Footstep_Grass_02": 0.38,
        "SFX_Footstep_Wood_01": 0.36,
        "SFX_DoorOpen": 0.78,
        "SFX_DoorClose": 0.44,
        "SFX_CashRegister": 0.85,
        "SFX_PhoneClick": 0.18,
        "SFX_MachineReady": 0.72,
        "SFX_BuildHammer": 0.42,
    }
    count = int(SAMPLE_RATE * durations[name])
    samples = [0.0] * count

    if name.startswith("SFX_Footstep_"):
        variant = int(name.rsplit("_", 1)[-1]) if name.rsplit("_", 1)[-1].isdigit() else 1
        surface = "Grass" if "Grass" in name else "Wood" if "Wood" in name else "Asphalt"
        noise_burst(samples, 0.0, 0.30, 0.20 if surface == "Grass" else 0.30, 35.0, 0.65 if surface == "Grass" else 0.28, seed + variant)
        tone(samples, 0.0, 0.11, 84 if surface == "Grass" else 118 if surface == "Asphalt" else 105, 0.34, 28.0)
        if surface == "Wood":
            tone(samples, 0.018, 0.24, 215, 0.13, 13.0)
        if surface == "Grass":
            noise_burst(samples, 0.025, 0.23, 0.16, 18.0, 0.88, seed + 22)
        if variant == 3:
            tone(samples, 0.045, 0.14, 148, 0.05, 22.0)
    elif name == "SFX_DoorOpen":
        tone(samples, 0.0, 0.12, 92, 0.27, 28.0)
        noise_burst(samples, 0.11, 0.58, 0.08, 1.9, 0.78, seed)
        tone(samples, 0.14, 0.53, 310, 0.09, 1.8, end_hz=118)
        tone(samples, 0.70, 0.08, 1420, 0.11, 35.0)
    elif name == "SFX_DoorClose":
        noise_burst(samples, 0.04, 0.28, 0.25, 17.0, 0.35, seed)
        tone(samples, 0.0, 0.12, 105, 0.38, 32.0)
        tone(samples, 0.10, 0.22, 680, 0.12, 21.0)
    elif name == "SFX_CashRegister":
        noise_burst(samples, 0.0, 0.16, 0.12, 24.0, 0.15, seed)
        tone(samples, 0.07, 0.66, 1480, 0.27, 3.4)
        tone(samples, 0.095, 0.56, 2218, 0.12, 4.6)
        tone(samples, 0.28, 0.31, 1860, 0.12, 7.0)
        noise_burst(samples, 0.34, 0.21, 0.045, 13.0, 0.1, seed + 1)
    elif name == "SFX_PhoneClick":
        tone(samples, 0.0, 0.045, 940, 0.20, 85.0)
        noise_burst(samples, 0.005, 0.07, 0.16, 74.0, 0.15, seed)
        tone(samples, 0.074, 0.08, 430, 0.08, 48.0)
    elif name == "SFX_MachineReady":
        noise_burst(samples, 0.0, 0.12, 0.13, 40.0, 0.2, seed)
        tone(samples, 0.16, 0.22, 660, 0.17, 9.0)
        tone(samples, 0.34, 0.25, 880, 0.18, 8.0)
        tone(samples, 0.52, 0.27, 1175, 0.16, 7.0)
    elif name == "SFX_BuildHammer":
        noise_burst(samples, 0.0, 0.23, 0.32, 25.0, 0.18, seed)
        tone(samples, 0.0, 0.30, 174, 0.30, 13.0)
        tone(samples, 0.01, 0.34, 760, 0.14, 8.0)
        tone(samples, 0.045, 0.24, 1190, 0.08, 11.0)
    elif name == "SFX_CarEngine_Loop":
        for index in range(count):
            t = index / SAMPLE_RATE
            phase = 2.0 * math.pi * 53.0 * t
            pulse = 0.78 + 0.22 * math.sin(2.0 * math.pi * 2.0 * t)
            samples[index] = pulse * (0.23 * math.sin(phase) + 0.13 * math.sin(phase * 2.0) + 0.07 * math.sin(phase * 3.0) + 0.035 * math.sin(phase * 5.0))
        noise_burst(samples, 0.0, durations[name], 0.018, 0.0, 0.95, seed)
    elif name == "SFX_TireRoad_Loop":
        rng = random.Random(seed)
        low = 0.0
        for index in range(count):
            t = index / SAMPLE_RATE
            white = rng.uniform(-1.0, 1.0)
            low = low * 0.965 + white * 0.035
            texture = 0.72 + 0.18 * math.sin(2.0 * math.pi * 2.0 * t) + 0.10 * math.sin(2.0 * math.pi * 13.0 * t)
            samples[index] = texture * (0.20 * low + 0.035 * white)
    elif name == "SFX_AmbientCountyBirds":
        rng = random.Random(seed)
        noise_burst(samples, 0.0, durations[name], 0.018, 0.0, 0.92, seed)
        for chirp in range(22):
            start = rng.uniform(0.10, durations[name] - 0.55)
            base = rng.uniform(1750.0, 3300.0)
            length = rng.uniform(0.09, 0.21)
            tone(samples, start, length, base, rng.uniform(0.035, 0.075), 9.0, end_hz=base * rng.uniform(1.04, 1.29))
            if chirp % 3 == 0:
                tone(samples, start + length + 0.045, length * 0.72, base * 1.08, 0.032, 13.0, end_hz=base * 1.18)

    result = finish_effect(samples, peak=0.72 if "Loop" in name or "Birds" in name else 0.82)
    if "Loop" in name or "Birds" in name:
        fade = int(0.04 * SAMPLE_RATE)
        for index in range(fade):
            alpha = index / max(1, fade)
            start_sample = result[index]
            end_sample = result[-fade + index]
            blend = start_sample * alpha + end_sample * (1.0 - alpha)
            result[index] = blend
            result[-fade + index] = blend
    return result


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
    parser.add_argument("--output-dir", type=Path, default=Path("Assets/Source/GameAudio/SFX"))
    args = parser.parse_args()
    for index, (name, profile) in enumerate(PROFILES.items(), start=1):
        path = args.output_dir / "Combat" / f"{name}.wav"
        write_wav(path, render(profile, seed=20261213 + index))
        print(path)
    general_names = (
        "SFX_AmbientCountyBirds", "SFX_CarEngine_Loop", "SFX_TireRoad_Loop",
        "SFX_Footstep_Asphalt_01", "SFX_Footstep_Asphalt_02", "SFX_Footstep_Asphalt_03",
        "SFX_Footstep_Grass_01", "SFX_Footstep_Grass_02", "SFX_Footstep_Wood_01",
        "SFX_DoorOpen", "SFX_DoorClose", "SFX_CashRegister", "SFX_PhoneClick",
        "SFX_MachineReady", "SFX_BuildHammer",
    )
    for index, name in enumerate(general_names, start=len(PROFILES) + 1):
        path = args.output_dir / "County" / f"{name}.wav"
        write_wav(path, render_general(name, seed=20261213 + index))
        print(path)


if __name__ == "__main__":
    main()
