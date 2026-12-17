#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
env_dir="$repo_root/.venv/quest-voice"

python3 -m venv "$env_dir"
"$env_dir/bin/python" -m pip install --upgrade pip
"$env_dir/bin/python" -m pip install "qwen-tts==0.1.1"
"$env_dir/bin/python" - <<'PY'
import torch
import qwen_tts
import soundfile

print("torch:", torch.__version__)
print("CUDA available:", torch.cuda.is_available())
if torch.cuda.is_available():
    print("GPU:", torch.cuda.get_device_name(0))
print("qwen_tts:", getattr(qwen_tts, "__version__", "installed"))
print("soundfile:", soundfile.__version__)
PY
