#!/usr/bin/env bash
set -euo pipefail

PROJECT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
ENGINE_ROOT="${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9}"
BUILD_SCRIPT="$ENGINE_ROOT/Engine/Build/BatchFiles/Linux/Build.sh"
TARGET_KIND="${1:-game}"
BUILD_CONFIGURATION="${UE_BUILD_CONFIGURATION:-Development}"

if [[ -n "${UE_BUILD_JOBS:-}" ]]; then
	BUILD_JOBS="$UE_BUILD_JOBS"
	AVAILABLE_KIB=""
else
	AVAILABLE_KIB="$(awk '/^MemAvailable:/ {print $2}' /proc/meminfo)"
	RESERVED_KIB=$((3 * 1024 * 1024))
	KIB_PER_ACTION=$((3 * 1024 * 1024 / 2))
	BUILD_JOBS=$(((AVAILABLE_KIB - RESERVED_KIB) / KIB_PER_ACTION))
	(( BUILD_JOBS < 1 )) && BUILD_JOBS=1
	(( BUILD_JOBS > 8 )) && BUILD_JOBS=8
fi

case "$TARGET_KIND" in
	editor) TARGET="EnterpriseCountyEditor" ;;
	game) TARGET="EnterpriseCounty" ;;
	server) TARGET="EnterpriseCountyServer" ;;
	*)
		printf 'Usage: %s [game|editor|server] [additional UBT arguments...]\n' "$0" >&2
		exit 2
		;;
esac

if [[ ! -x "$BUILD_SCRIPT" ]]; then
	printf 'Unreal Linux build script is not available at %s\n' "$BUILD_SCRIPT" >&2
	exit 1
fi

if [[ ! "$BUILD_JOBS" =~ ^[1-9][0-9]*$ ]]; then
	printf 'UE_BUILD_JOBS must be a positive integer, got: %s\n' "$BUILD_JOBS" >&2
	exit 2
fi

if [[ -n "$AVAILABLE_KIB" ]]; then
	printf 'Using %s build action(s); %.1f GiB is currently available, reserving 3 GiB for WSL/editor and budgeting 1.5 GiB per action.\n' \
		"$BUILD_JOBS" "$(awk -v kib="$AVAILABLE_KIB" 'BEGIN {print kib / 1048576}')"
else
	printf 'Using %s build action(s) from UE_BUILD_JOBS.\n' "$BUILD_JOBS"
fi

shift || true
"$BUILD_SCRIPT" ShaderCompileWorker Linux Development \
	-WaitMutex -MaxParallelActions="$BUILD_JOBS"

exec "$BUILD_SCRIPT" "$TARGET" Linux "$BUILD_CONFIGURATION" \
	-Project="$PROJECT_DIR/EnterpriseCounty.uproject" \
	-WaitMutex -MaxParallelActions="$BUILD_JOBS" "$@"
