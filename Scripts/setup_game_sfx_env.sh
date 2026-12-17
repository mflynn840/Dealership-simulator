#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
audio_repo="$repo_root/.cache/stable-audio-3"
audio_env="$repo_root/.venv/game-sfx"
bootstrap_env="$repo_root/.venv/audio-bootstrap"
audio_commit="4007b6f2987bcb760626c2b4ae3e3541753984e9"

if [[ ! -d "$audio_repo/.git" ]]; then
  mkdir -p "$(dirname "$audio_repo")"
  git clone https://github.com/Stability-AI/stable-audio-3.git "$audio_repo"
fi
git -C "$audio_repo" fetch --depth 1 origin "$audio_commit"
git -C "$audio_repo" checkout --detach "$audio_commit"

python3 -m venv "$bootstrap_env"
"$bootstrap_env/bin/python" -m pip install --upgrade pip uv
UV_PROJECT_ENVIRONMENT="$audio_env" "$bootstrap_env/bin/uv" sync \
  --project "$audio_repo" \
  --python 3.10 \
  --no-install-package torch \
  --no-install-package torchaudio \
  --no-dev
"$bootstrap_env/bin/uv" pip install --python "$audio_env/bin/python" \
  torch==2.7.1 torchaudio==2.7.1 \
  --index-url https://download.pytorch.org/whl/cu128

"$audio_env/bin/python" - <<'PY'
import torch
from stable_audio_3 import StableAudioModel
import stable_audio_3

print("torch:", torch.__version__)
print("CUDA available:", torch.cuda.is_available())
if torch.cuda.is_available():
    print("GPU:", torch.cuda.get_device_name(0))
print("stable_audio_3:", getattr(stable_audio_3, "__version__", "installed"))
print("Stable Audio 3 Medium is ready to load. Model weights are downloaded on first generation.")
PY
