#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
for version in 5 6; do
    core=OFF
    if [ "$version" = 5 ]; then core=ON; fi
    dir=build$version
    cmake -S . -B "$dir" -DHOST_TESTS=ON -DCORE_ONLY="$core"
    cmake --build "$dir" -j 3
    ctest --test-dir "$dir" --output-on-failure
done
./tests/workstation.sh
