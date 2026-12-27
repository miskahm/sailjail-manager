#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
sdk=${SDK_CONTAINER:-sfbuild}
target=${SDK_TARGET:-SailfishOS-5.2.0.15-aarch64}
run=(podman exec -u mersdk "$sdk")
dir=$("${run[@]}" mktemp -d /home/mersdk/sjm-qa.XXXXXXXX)
trap '"${run[@]}" rm -rf -- "$dir"' EXIT
tar cf - qa src tests/fixture.h | podman exec -i -u mersdk "$sdk" tar xf - -C "$dir"
podman exec -w "$dir/qa" -u mersdk "$sdk" sb2 -t "$target" -m sdk-build sh -ec 'qmake qa.pro && make -j3'
mkdir -p build-qa
podman cp "$sdk:$dir/qa/sjm-qa" build-qa/sjm-qa
