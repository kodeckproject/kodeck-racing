#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
BIN=$(mktemp)
trap 'rm -f "$BIN"' EXIT
c++ -std=c++11 -O2 -Wall -Wextra -I"$ROOT/tests" -I"$ROOT/KodeckRacing" "$ROOT/tests/benchmark.cpp" "$ROOT/KodeckRacing/K3DMeshes.cpp" -o "$BIN"
"$BIN"
