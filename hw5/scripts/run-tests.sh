#!/usr/bin/env bash
set -euo pipefail

project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd -- "$project_dir"

cmake --preset debug
cmake --build --preset debug --parallel "${BUILD_JOBS:-3}"
npm ci --ignore-scripts --no-audit --no-fund

compose=(docker compose -p "qa-hw3-$$" -f "$project_dir/compose.yml")
cleanup() {
  "${compose[@]}" down --remove-orphans >/dev/null 2>&1 || true
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
"${compose[@]}" up -d

export WEBDRIVER_URL="http://127.0.0.1:${WEBDRIVER_PORT:-4444}"
export ALLURE_RESULTS_DIR="$project_dir/allure-results"
if [[ -z "${ACCEPT_INSECURE_CERTS+x}" ]]; then
  site_origin="${SITE_URL:-http://www.uitestingplayground.com}"
  site_origin="${site_origin%/}"
  case "$site_origin" in
    http://www.uitestingplayground.com|https://www.uitestingplayground.com)
      export ACCEPT_INSECURE_CERTS=true
      ;;
  esac
fi
ready=false
for ((attempt = 0; attempt < 60; ++attempt)); do
  if curl --noproxy '*' --connect-timeout 1 --max-time 2 --fail --silent "$WEBDRIVER_URL/status" |
    grep -Eq '"ready"[[:space:]]*:[[:space:]]*true'; then
    ready=true
    break
  fi
  sleep 1
done
if [[ "$ready" != true ]]; then
  "${compose[@]}" logs browser
  printf 'WebDriver did not become ready at %s\n' "$WEBDRIVER_URL" >&2
  exit 2
fi

cmake -E rm -rf "$project_dir/allure-results"
test_status=0
ctest --preset all || test_status=$?
npm run report
exit "$test_status"
