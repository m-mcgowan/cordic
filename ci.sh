#!/bin/bash
# Local CI build for Cordic library

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

VERBOSE=false

while [[ $# -gt 0 ]]; do
    case $1 in
        --verbose) VERBOSE=true; shift ;;
        -h|--help) echo "Usage: $(basename "$0") [--verbose]"; exit 0 ;;
        *) echo "Unknown option: $1"; exit 1 ;;
    esac
done

VERBOSE_FLAG=""
if $VERBOSE; then VERBOSE_FLAG="-v"; fi

FAILED=0
STEPS_RUN=0
STEPS_PASSED=0
STEPS_FAILED=0

run_step() {
    local name="$1"
    shift
    STEPS_RUN=$((STEPS_RUN + 1))
    echo ""
    echo "--- $name ---"
    echo "    Command: $*"
    if "$@"; then
        echo "--- $name: PASSED ---"
        STEPS_PASSED=$((STEPS_PASSED + 1))
    else
        echo "--- $name: FAILED (exit $?) ---"
        STEPS_FAILED=$((STEPS_FAILED + 1))
        FAILED=1
    fi
}

# Native tests
run_step "Native Tests" pio test -e native $VERBOSE_FLAG

echo ""
echo "=== Cordic CI: $STEPS_PASSED/$STEPS_RUN passed ==="
exit $FAILED
