#!/bin/sh
# Configure, build and test from a clean build directory. The same steps CI runs.
set -eu

root="$(cd "$(dirname "$0")/.." && pwd)"
build="${1:-$root/build-ci}"

cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_COMPILE_WARNING_AS_ERROR=ON
cmake --build "$build"
ctest --test-dir "$build" --output-on-failure
DESTDIR="$build/stage" cmake --install "$build"
