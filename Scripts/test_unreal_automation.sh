#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ENGINE_ROOT="${UE_ROOT:-$HOME/.local/opt/UnrealEngine-5.9}"
EDITOR_CMD="$ENGINE_ROOT/Engine/Binaries/Linux/UnrealEditor-Cmd"
LOG="${UE_AUTOMATION_LOG:-${TMPDIR:-/tmp}/enterprise-county-automation.log}"
MCP_PORT="${UE_AUTOMATION_MCP_PORT:-8006}"

if [[ ! -x "$EDITOR_CMD" ]]; then
	echo "UnrealEditor-Cmd was not found at $EDITOR_CMD. Set UE_ROOT to the UE 5.9 source install." >&2
	exit 2
fi

mkdir -p "$(dirname "$LOG")"
set +e
"$EDITOR_CMD" "$ROOT/EnterpriseCounty.uproject" \
	-unattended -nop4 -nosplash -nullrhi \
	-ModelContextProtocolPort="$MCP_PORT" \
	-ExecCmds="Automation RunTests EnterpriseCounty" \
	-TestExit="Automation Test Queue Empty" \
	-abslog="$LOG" >"$LOG.stdout" 2>&1
EDITOR_EXIT=$?
set -e

PASSED=$(rg -c 'Test Completed\. Result=\{Success\} Name=.* Path=\{EnterpriseCounty\.' "$LOG" || true)
FAILED=$(rg -c 'Test Completed\. Result=\{Fail\} Name=.* Path=\{EnterpriseCounty\.' "$LOG" || true)
QUEUE_EMPTY=$(rg -c "TestExit: Automation Test Queue Empty" "$LOG" || true)
EXPECTED=10

if [[ "$EDITOR_EXIT" -gt 1 || "${PASSED:-0}" -ne "$EXPECTED" || "${FAILED:-0}" -ne 0 || "${QUEUE_EMPTY:-0}" -ne 1 ]]; then
	echo "Unreal automation failed (exit=$EDITOR_EXIT, passed=${PASSED:-0}/$EXPECTED, failed=${FAILED:-0})." >&2
	echo "Log: $LOG" >&2
	tail -n 100 "$LOG" >&2
	exit 1
fi

echo "Unreal automation passed: $PASSED/$EXPECTED tests."
rg 'Test Completed\. Result=\{Success\} Name=.* Path=\{EnterpriseCounty\.' "$LOG"
echo "Log: $LOG"
