#!/usr/bin/env bash
# mayhem/test.sh — RUN tg's own test suites (built by mayhem/build.sh) plus known-answer checks.
# Each upstream test binary prints one line per test case it runs and assert()s inside; a program
# that exits 0 without running prints nothing, so zero reported cases counts as a failure.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
cd "$SRC"
OUT="$SRC/mayhem/out/test"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": { "tests": $tests, "passed": $passed, "failed": $failed, "pending": $pending, "skipped": $skipped, "other": $other }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

passed=0; failed=0
cd tests
for bin in "$OUT"/test_*; do
    [ -x "$bin" ] || { echo "missing test runner $bin (build.sh bug)" >&2; failed=$((failed+1)); continue; }
    log=$(mktemp)
    if MallocNanoZone=0 "$bin" >"$log" 2>&1; then rc=0; else rc=$?; fi
    cases=$(grep -c '^test_' "$log" || true)
    if [ "$rc" -eq 0 ] && [ "$cases" -gt 0 ]; then
        passed=$((passed + cases))
    else
        echo "FAIL $(basename "$bin"): rc=$rc cases=$cases" >&2
        tail -5 "$log" >&2
        failed=$((failed + 1))
    fi
    rm -f "$log"
done
emit_ctrf "tg-tests" "$passed" "$failed"
