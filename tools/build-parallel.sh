#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
: "${1:?Usage: build-parallel.sh 'your Arduino FQBN' [extra arduino-cli compile options]}"
FQBN=$1; shift
exec arduino-cli compile --fqbn "$FQBN" --jobs 0 --build-path "$ROOT/.build" "$@" "$ROOT/KodeckRacing"
