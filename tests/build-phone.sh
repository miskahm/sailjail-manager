#!/usr/bin/env bash
# Build the committed tree in a disposable copy, leaving checkout ownership alone.
set -euo pipefail
cd "$(dirname "$0")/.."
ssh -F "$HOME/.ssh/config" -o BatchMode=yes -o StrictHostKeyChecking=yes \
    -o ConnectTimeout=5 jolla2 'rpm -q sailjail' ||
    echo "Phone probe failed. Continuing with the local build." >&2
image=coderus/sailfishos-platform-sdk
podman info >/dev/null
work=$(mktemp -d)
mount="$work:/home/mersdk/project"
cleanup() {
    podman run --rm -u root -v "$mount" "$image" chown -R 0:0 /home/mersdk/project ||
        { echo "Temporary build retained in $work" >&2; return 1; }
    rm -rf -- "$work"
}
git archive HEAD | tar -x -C "$work"
trap cleanup EXIT
podman run --rm -u root -v "$mount" "$image" chown -R 100000:100000 /home/mersdk/project
podman run --rm -v "$mount" -w /home/mersdk/project "$image" \
    bash -ec 'mb2 -t SailfishOS-5.2.0.15-aarch64 build-init
              mb2 -t SailfishOS-5.2.0.15-aarch64 build'
mkdir -p RPMS
podman run --rm -u root -v "$mount" "$image" chown -R 0:0 /home/mersdk/project
cp -R "$work/RPMS/." RPMS/
find RPMS -name '*.rpm'
