#!/usr/bin/env bash
set -euo pipefail

PROJECT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
ENGINE_ROOT="${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9}"
EDITOR="$ENGINE_ROOT/Engine/Binaries/Linux/UnrealEditor"
DZN_ROOT="${UE_WSL_DZN_ROOT:-$HOME/.local/opt/mesa-wsl-dzn/26.3.2}"
DZN_ICD="$DZN_ROOT/share/vulkan/icd.d/dzn_icd.x86_64.json"

if [[ ! -x "$EDITOR" ]]; then
	printf 'UnrealEditor is not built at %s\n' "$EDITOR" >&2
	exit 1
fi

if [[ ! -r "$DZN_ICD" ]]; then
	printf 'WSL Vulkan GPU driver is not installed at %s\n' "$DZN_ICD" >&2
	printf 'Run Scripts/setup_wsl_gpu.sh before launching the editor.\n' >&2
	exit 1
fi

# WSL exposes the Windows D3D12 runtime to Linux through /usr/lib/wsl/lib.
# Mesa Dozen (DZN) translates Unreal's Vulkan SM5 renderer to that runtime.
export VK_DRIVER_FILES="$DZN_ICD"
export VK_ICD_FILENAMES="$DZN_ICD"
export LD_LIBRARY_PATH="/usr/lib/wsl/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export DZN_DEBUG="${DZN_DEBUG:-nobindless}"

exec "$EDITOR" "$PROJECT_DIR/EnterpriseCounty.uproject" -ModelContextProtocolStartServer "$@"
