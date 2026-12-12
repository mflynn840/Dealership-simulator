#!/usr/bin/env bash
set -euo pipefail

PROJECT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
ENGINE_ROOT="${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9}"
EDITOR="$ENGINE_ROOT/Engine/Binaries/Linux/UnrealEditor"

if [[ ! -x "$EDITOR" ]]; then
	printf 'UnrealEditor is not built at %s\n' "$EDITOR" >&2
	exit 1
fi

exec "$EDITOR" "$PROJECT_DIR/EnterpriseCounty.uproject" -ModelContextProtocolStartServer "$@"
