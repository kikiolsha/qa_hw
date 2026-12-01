#!/usr/bin/env bash
set -euo pipefail

project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd -- "$project_dir"

cmake --preset debug
cmake --build --preset debug --parallel "${BUILD_JOBS:-3}"
npm ci --ignore-scripts --no-audit --no-fund

compose=(docker compose -p "pizza-api-tests-$$" -f "$project_dir/compose.test.yml")
cleanup() {
  "${compose[@]}" down --volumes --remove-orphans >/dev/null
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
"${compose[@]}" up -d --build

export API_BASE_URL="http://127.0.0.1:${TEST_API_PORT:-18081}"
export ALLURE_RESULTS_DIR="$project_dir/allure-results"
ready=false
for ((attempt = 0; attempt < 60; ++attempt)); do
  if curl --noproxy '*' --connect-timeout 1 --max-time 2 --fail --silent --output /dev/null "$API_BASE_URL/orders"; then
    ready=true
    break
  fi
  sleep 1
done
if [[ "$ready" != true ]]; then
  "${compose[@]}" logs app
  echo "API did not become ready at $API_BASE_URL" >&2
  exit 2
fi

cmake -E rm -rf "$project_dir/allure-results"
test_status=0
ctest --preset "${TEST_PRESET:-all}" || test_status=$?
npm run report
exit "$test_status"
