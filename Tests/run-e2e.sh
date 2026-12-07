#!/usr/bin/env bash
# Run Playwright E2E regression tests against a served WebGL demo build.
# Usage: DEMO_URL=http://localhost:8080 ./Tests/run-e2e.sh
set -u
HERE="$(cd "$(dirname "$0")/e2e" && pwd)"
export DEMO_URL="${DEMO_URL:-http://localhost:8080}"

cd "$HERE"

if [ ! -d node_modules ]; then
  echo "Installing Playwright dependencies..."
  npm install --no-audit --no-fund || exit 1
fi

if [ ! -d "$HOME/.cache/ms-playwright" ]; then
  echo "Installing Chromium for Playwright..."
  npx playwright install chromium || exit 1
fi

echo "Running E2E tests against $DEMO_URL ..."
npx playwright test