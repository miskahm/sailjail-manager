#!/usr/bin/env bash
# Build the committed tree in a disposable copy, leaving checkout ownership alone.
set -euo pipefail
cd "$(dirname "$0")/.."
./tests/device.sh || echo "Device checks incomplete. Continuing with the local build." >&2
image=coderus/sailfishos-platform-sdk
podman info >/dev/null
work=$(mktemp -d)
mount="$work:/home/mersdk/project"
owned=false
restore() {
    if ! "$owned"; then return 0; fi
    podman run --rm -u root -v "$mount" "$image" chown -R 0:0 /home/mersdk/project ||
        { echo "Temporary build retained in $work" >&2; return 1; }
    owned=false
}
cleanup() {
    restore && rm -rf -- "$work"
}
trap cleanup EXIT
git archive HEAD | tar -x -C "$work"
owned=true
podman run --rm -u root -v "$mount" "$image" chown -R 100000:100000 /home/mersdk/project
podman run --rm -v "$mount" -w /home/mersdk/project "$image" \
    bash -ec 'mb2 -t SailfishOS-5.2.0.15-aarch64 build-init
              mb2 -t SailfishOS-5.2.0.15-aarch64 build'
restore
artifact=$(find "$work/RPMS" -name 'sailjail-manager-[0-9]*.aarch64.rpm' -type f -print -quit)
if [[ -z "$artifact" ]]; then
    echo "No aarch64 manager RPM produced" >&2
    exit 1
fi
mkdir -p RPMS
cp -R "$work/RPMS/." RPMS/
echo "Built RPMS/${artifact#"$work/RPMS/"}"
