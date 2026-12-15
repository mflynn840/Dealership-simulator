#!/usr/bin/env bash
set -euo pipefail

printf '%s\n' 'The WSL Unreal GPU/Editor path is disabled at the user'\''s request. Use the configured Windows Editor instead; do not rebuild or install the WSL Dozen driver.' >&2
exit 78
