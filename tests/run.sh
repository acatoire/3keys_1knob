#!/bin/bash
# Builds the firmware's pure code on this computer, with stand-ins for the hardware, and
# runs the tests:
#   test_store  src/mk_store.c against the messages ch57x-keyboard-tool sends
#   test_caps   src/caps.c, Caps Lock pressed 3 times (the way into the bootloader)
#   test_check  src/check/check_logic.c and check_report.c, the hardware check's logic
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
CC="cc -std=c99 -Wall -Wextra -Werror -D__xdata= -D__code= -Isrc -Isrc/check"
$CC tests/test_store.c src/mk_store.c -o build/test_store
$CC tests/test_caps.c src/caps.c -o build/test_caps
$CC tests/test_check.c src/check/check_logic.c src/check/check_report.c -o build/test_check
status=0
echo "== test_store"; build/test_store tests/k8890-messages.txt || status=1
echo "== test_caps";  build/test_caps || status=1
echo "== test_check"; build/test_check || status=1
exit $status
