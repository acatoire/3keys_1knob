#!/bin/bash
# Builds include/mk_store.c on this computer with stand-ins for the hardware and runs
# tests/test_store.c against the messages ch57x-keyboard-tool sends.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
cc -std=c99 -Wall -Wextra -Werror -D__xdata= -D__code= -Iinclude \
  tests/test_store.c include/mk_store.c -o build/test_store
build/test_store tests/k8890-messages.txt
