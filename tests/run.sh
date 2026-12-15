#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
BIN=$(mktemp)
trap 'rm -f "$BIN"' EXIT
c++ -std=c++11 -O2 -Wall -Wextra -pthread -DK3D_TEST_THREADS -DK3D_TEST_RAW -I"$ROOT/tests" -I"$ROOT/KodeckRacing" "$ROOT/tests/test.cpp" "$ROOT/KodeckRacing/K3DMeshes.cpp" -o "$BIN"
"$BIN" "$@"

for test in story_test story_run duel_test video_test showroom_test geometry_test rival_test; do
  c++ -std=c++11 -O2 -Wall -Wextra -DK3D_TEST_RAW -I"$ROOT/tests" -I"$ROOT/KodeckRacing" "$ROOT/tests/$test.cpp" "$ROOT/KodeckRacing/K3DMeshes.cpp" -o "$BIN"
  "$BIN"
done

for test in music_test surface_test; do
  c++ -std=c++11 -O2 -Wall -Wextra -DK3D_TEST_RAW -I"$ROOT/tests" -I"$ROOT/KodeckRacing" "$ROOT/tests/$test.cpp" -o "$BIN"
  "$BIN"
done

c++ -std=c++11 -O2 -Wall -Wextra -I"$ROOT/KodeckRacing" "$ROOT/tests/net_test.cpp" -o "$BIN"
"$BIN"

c++ -std=c++11 -O2 -Wall -Wextra -DARDUINO_ARCH_ESP32 -I"$ROOT/tests/dma_mock" -I"$ROOT/KodeckRacing" "$ROOT/tests/dma_test.cpp" -o "$BIN"
"$BIN"
