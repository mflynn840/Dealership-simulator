#!/usr/bin/env python3
"""Generate the complete current-and-planned game SFX catalog with Stable Audio 3 Medium.

The model runs locally on CUDA. Cue prompts, durations and stable seeds are
maintained in Scripts/data/game_sfx_cues.json; source WAVs and a provenance
manifest are written under Assets/Source/GameAudio/SFX/.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import sys
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / "Scripts/data/game_sfx_cues.json"
DEFAULT_OUTPUT = ROOT / "Assets/Source/GameAudio/SFX"


def load_catalog() -> dict:
    catalog = json.loads(CATALOG.read_text(encoding="utf-8"))
    seen: set[str] = set()
    files: set[str] = set()
    for cue in catalog["cues"]:
        if cue["id"] in seen:
            raise ValueError(f"duplicate SFX cue ID: {cue['id']}")
        if cue["file"].casefold() in files:
            raise ValueError(f"duplicate SFX source path: {cue['file']}")
        seen.add(cue["id"])
        files.add(cue["file"].casefold())
        if cue["duration_seconds"] <= 0 or not cue["prompt"].strip():
            raise ValueError(f"invalid SFX cue definition: {cue['id']}")
    return catalog


def peak_limit(audio, target_dbfs: float):
    import numpy as np

    peak = float(np.max(np.abs(audio))) if audio.size else 0.0
    if not math.isfinite(peak) or peak < 1.0e-6:
        raise RuntimeError("Stable Audio returned silent or non-finite output")
    target = 10.0 ** (target_dbfs / 20.0)
    audio = audio * (target / peak)
    return np.clip(audio, -0.999, 0.999).astype(np.float32, copy=False)


def prepare_audio(output, sample_rate: int, cue: dict):
    import numpy as np
    import soundfile as sf

    audio = output.detach().to(dtype=__import__("torch").float32).cpu().squeeze(0).numpy()
    if audio.ndim == 1:
        audio = np.repeat(audio[:, None], 2, axis=1)
    elif audio.ndim == 2 and audio.shape[0] in {1, 2}:
        audio = audio.T
    if audio.ndim != 2 or audio.shape[1] not in {1, 2}:
        raise RuntimeError(f"Unexpected Stable Audio tensor shape: {audio.shape}")
    if audio.shape[1] == 1:
        audio = np.repeat(audio, 2, axis=1)
    if cue.get("loop"):
        fade_frames = min(int(sample_rate * 0.025), audio.shape[0] // 10)
        if fade_frames > 1:
            fade = np.linspace(0.0, 1.0, fade_frames, dtype=np.float32)[:, None]
            audio[:fade_frames] *= fade
            audio[-fade_frames:] *= fade[::-1]
    audio = peak_limit(audio, float(cue.get("target_peak_dbfs", -3.0)))
    return audio


def load_pinned_model(catalog: dict):
    """Load the medium checkpoint and its text encoder from one pinned HF revision."""
    from huggingface_hub import snapshot_download
    from stable_audio_3 import StableAudioModel
    from stable_audio_3.loading_utils import load_diffusion_cond

    model_id = catalog["model"]["id"]
    revision = catalog["model"]["model_revision"]
    snapshot = Path(snapshot_download(
        repo_id=model_id,
        revision=revision,
        allow_patterns=["model_config.json", "model.safetensors", "t5gemma-b-b-ul2/**"],
    ))
    config_path = snapshot / "model_config.json"
    checkpoint_path = snapshot / "model.safetensors"
    model_config = json.loads(config_path.read_text(encoding="utf-8"))

    # Stable Audio 3's public loader resolves the T5Gemma subfolder from the
    # repository's moving main ref. Point it at this exact snapshot instead.
    def pin_text_encoder(value):
        if isinstance(value, dict):
            for key, child in value.items():
                if key == "repo_id" and child == model_id:
                    value[key] = str(snapshot)
                else:
                    pin_text_encoder(child)
        elif isinstance(value, list):
            for child in value:
                pin_text_encoder(child)

    pin_text_encoder(model_config)
    diffusion = load_diffusion_cond(model_config, str(checkpoint_path), device="cuda", model_half=True)
    diffusion.use_lora = False
    diffusion.lora_names = []
    return StableAudioModel(diffusion, model_config, "cuda", True)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dry-run", action="store_true", help="list/validate all cues without loading the model")
    parser.add_argument("--only", action="append", dest="only_ids", help="generate only this cue ID; repeatable")
    parser.add_argument("--current-only", action="store_true", help="omit future-design cues")
    parser.add_argument("--overwrite", action="store_true", help="regenerate files that already exist")
    parser.add_argument("--output-dir", type=Path, default=DEFAULT_OUTPUT)
    args = parser.parse_args()

    catalog = load_catalog()
    cues = catalog["cues"]
    if args.current_only:
        cues = [cue for cue in cues if cue["status"] == "current"]
    if args.only_ids:
        requested = set(args.only_ids)
        known = {cue["id"] for cue in catalog["cues"]}
        unknown = sorted(requested - known)
        if unknown:
            parser.error("unknown cue ID(s): " + ", ".join(unknown))
        cues = [cue for cue in cues if cue["id"] in requested]

    print(f"Stable Audio 3 Medium cues: {len(cues)}")
    print(f"Model revision: {catalog['model']['model_revision']}")
    for cue in cues:
        print(f"{cue['status']:7} {cue['id']:32} {cue['duration_seconds']:>5}s  {cue['file']}")
    if args.dry_run:
        return 0

    try:
        import numpy as np
        import soundfile as sf
        import torch
        from stable_audio_3 import StableAudioModel
    except ImportError as exc:
        raise SystemExit("Stable Audio environment is missing. Run Scripts/setup_game_sfx_env.sh") from exc
    if not torch.cuda.is_available():
        raise SystemExit("Stable Audio 3 Medium is configured for local CUDA generation; no CUDA GPU is available.")

    print(f"Loading Stable Audio 3 Medium on {torch.cuda.get_device_name(0)}", flush=True)
    model = load_pinned_model(catalog)
    sample_rate = int(model.model.sample_rate)
    manifest_path = args.output_dir / "sfx_manifest.json"
    manifest = {
        "created_utc": datetime.now(timezone.utc).isoformat(),
        "purpose": "current and planned original sound effects for Enterprise County",
        "generator": "Scripts/generate_game_sfx.py",
        "model": catalog["model"]["id"],
        "model_revision": catalog["model"]["model_revision"],
        "library": catalog["model"]["library"],
        "library_commit": catalog["model"]["library_commit"],
        "license": catalog["model"]["license"],
        "generation": {"steps": catalog["model"]["steps"], "cfg_scale": catalog["model"]["cfg_scale"], "sample_rate_hz": sample_rate, "channels": 2, "encoding": "PCM_16"},
        "identity_basis": "text prompts only; no third-party audio reference samples",
        "human_review": "pending: listen to each take, check material character, transient clarity, loops, mix levels and license terms",
        "recordings": [],
    }
    if manifest_path.exists() and not args.overwrite:
        try:
            previous = json.loads(manifest_path.read_text(encoding="utf-8"))
            manifest["recordings"] = previous.get("recordings", [])
        except (OSError, json.JSONDecodeError):
            pass

    existing_files = {entry.get("file") for entry in manifest["recordings"]}
    for index, cue in enumerate(cues, start=1):
        destination = args.output_dir / cue["file"]
        if destination.is_file() and not args.overwrite:
            print(f"[{index}/{len(cues)}] exists, skip {destination}", flush=True)
            continue
        print(f"[{index}/{len(cues)}] generating {cue['id']} ({cue['duration_seconds']} s)", flush=True)
        generated = model.generate(
            prompt=cue["prompt"],
            negative_prompt="music, song, speech, dialogue, singing, distorted clipping, unrelated simultaneous sounds",
            duration=float(cue["duration_seconds"]),
            steps=int(catalog["model"]["steps"]),
            cfg_scale=float(catalog["model"]["cfg_scale"]),
            seed=int(cue["seed"]),
        )
        audio = prepare_audio(generated, sample_rate, cue)
        if audio.shape[0] < sample_rate // 3 or not np.isfinite(audio).all():
            raise RuntimeError(f"invalid audio generated for {cue['id']}")
        destination.parent.mkdir(parents=True, exist_ok=True)
        sf.write(destination, audio, sample_rate, subtype="PCM_16")
        digest = hashlib.sha256(destination.read_bytes()).hexdigest()
        entry = {
            "id": cue["id"],
            "category": cue["category"],
            "status": cue["status"],
            "prompt": cue["prompt"],
            "prompt_sha256": hashlib.sha256(cue["prompt"].encode("utf-8")).hexdigest(),
            "seed": cue["seed"],
            "duration_seconds": cue["duration_seconds"],
            "loop": cue.get("loop", False),
            "file": destination.relative_to(ROOT).as_posix(),
            "sha256": digest,
            "sample_rate_hz": sample_rate,
            "channels": int(audio.shape[1]),
            "encoding": "PCM_16",
            "human_review": "pending",
        }
        manifest["recordings"] = [row for row in manifest["recordings"] if row.get("id") != cue["id"]]
        manifest["recordings"].append(entry)
        existing_files.add(entry["file"])
        manifest_path.parent.mkdir(parents=True, exist_ok=True)
        manifest_path.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        del generated, audio
        if torch.cuda.is_available():
            torch.cuda.empty_cache()
    print(f"Finished Stable Audio SFX generation; manifest: {manifest_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
