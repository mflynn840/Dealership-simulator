#!/usr/bin/env bash
# Run PineRidge EditMode unit tests via Unity batchmode.
# NOTE: The Unity Editor must be CLOSED before running (batchmode takes a project lock).
# The user's Editor is currently open on this project, so execution may be blocked —
# close the Editor first or use the Unity MCP run_tests tool if a session is connected.
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
UNITY_EDITOR="${UNITY_EDITOR:-/home/michael/Unity/Hub/Editor/6000.0.85f2/Editor/Unity}"

if [ ! -x "$UNITY_EDITOR" ]; then
  echo "Unity editor not found at $UNITY_EDITOR (set UNITY_EDITOR to override)" >&2
  exit 1
fi

"$UNITY_EDITOR" \
  -projectpath "$ROOT" \
  -batchmode \
  -runTests \
  -testPlatform EditMode \
  -testResults "$ROOT/Tests/results.xml" \
  -logFile "$ROOT/Tests/editmode.log" \
  -acceptSoftwareTermsForThisRunOnly

STATUS=$?
if [ $STATUS -eq 0 ]; then
  echo "EditMode tests passed. Results: $ROOT/Tests/results.xml"
elif [ $STATUS -eq 2 ]; then
  echo "EditMode tests completed with failures. See $ROOT/Tests/results.xml and $ROOT/Tests/editmode.log"
else
  echo "Unity exited with status $STATUS (possible project lock if Editor is open). See $ROOT/Tests/editmode.log"
fi
exit $STATUS