#!/usr/bin/env bash
# Standalone CASM x86-16 compiler test runner (fixtures + 71 TypeScript unit/e2e suites).
# Usage: bash tools/casm/tests/run.sh
set -euo pipefail

CASM_DIR="$(cd "$(dirname "$0")/.." && pwd)"
TESTS_DIR="$CASM_DIR/tests"
FIX="$TESTS_DIR/fixtures"
NODE="node --experimental-strip-types"
CASM="$NODE $CASM_DIR/casm.ts"
JOBS="${CASM_TEST_JOBS:-8}"

PASS=0
FAIL=0

check_diff() {
  local name="$1" expected="$2" actual="$3"
  if diff -u --strip-trailing-cr "$expected" "$actual" >/dev/null 2>&1; then
    printf "  PASS %s\n" "$name"
    PASS=$((PASS + 1))
  else
    printf "  FAIL %s\n" "$name"
    diff -u --strip-trailing-cr "$expected" "$actual" || true
    FAIL=$((FAIL + 1))
  fi
}

run_asm() {
  local name="$1" expected="$2"; shift 2
  local tmp; tmp=$(mktemp)
  $CASM "$@" --asm "$tmp" --no-artifacts -o /dev/null 2>/dev/null || true
  check_diff "$name" "$expected" "$tmp"
  rm -f "$tmp"
}

echo "=== CASM fixture tests ==="
run_asm "01_func"       "$FIX/01_func.expected.asm"       "$FIX/01_func.casm"
run_asm "02_call"       "$FIX/02_call.expected.asm"       "$FIX/02_call.casm"
run_asm "03_call_named" "$FIX/03_call_named.expected.asm" "$FIX/01_func.casm" "$FIX/03_call_named.casm"
run_asm "04_while"      "$FIX/04_while.expected.asm"      "$FIX/04_while.casm"
run_asm "05_arr"        "$FIX/05_arr.expected.asm"        "$FIX/05_arr.casm"

echo "=== CASM TypeScript compiler suites ==="
TMPDIR_RUN="$(mktemp -d)"
trap 'rm -rf "$TMPDIR_RUN"' EXIT

pids=()
names=()
logs=()

collect_one() {
  local pid="${pids[0]}" name="${names[0]}" log="${logs[0]}"
  pids=("${pids[@]:1}")
  names=("${names[@]:1}")
  logs=("${logs[@]:1}")
  if wait "$pid"; then
    printf "  PASS %s\n" "$name"
    PASS=$((PASS + 1))
  else
    printf "  FAIL %s\n" "$name"
    cat "$log" >&2 || true
    FAIL=$((FAIL + 1))
  fi
}

for t in "$TESTS_DIR"/test_*.ts; do
  name="$(basename "$t" .ts)"
  log="$TMPDIR_RUN/$name.log"
  $NODE "$t" >"$log" 2>&1 &
  pids+=("$!")
  names+=("$name")
  logs+=("$log")
  if [ "${#pids[@]}" -ge "$JOBS" ]; then
    collect_one
  fi
done

while [ "${#pids[@]}" -gt 0 ]; do
  collect_one
done

echo ""
printf "=== CASM tests: %d passed, %d failed ===\n" "$PASS" "$FAIL"
[ "$FAIL" -eq 0 ]
