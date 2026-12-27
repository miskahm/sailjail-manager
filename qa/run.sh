#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
umask 077
if [[ ${1:-} != --reuse ]]; then ./qa/build.sh; fi
phone=(ssh -o BatchMode=yes -o StrictHostKeyChecking=yes -o ConnectTimeout=5 jolla2)
dir=$("${phone[@]}" 'runuser -u defaultuser -- mktemp -d /tmp/sjm-qa.XXXXXX')
[[ $dir =~ ^/tmp/sjm-qa\.[a-zA-Z0-9]+$ ]]
trap '"${phone[@]}" "runuser -u defaultuser -- rm -rf -- $dir"' EXIT
out=$(mktemp -d build-qa/run.XXXXXX)
echo "QA output $out"
tar cf - qml -C build-qa sjm-qa | "${phone[@]}" "runuser -u defaultuser -- tar xf - -C $dir"
status=0
for mode in gallery live fixture; do
    timeout 50 "${phone[@]}" "runuser -u defaultuser -- sh -s -- $dir --$mode" >"$out/$mode.log" 2>&1 <<'REMOTE' || status=1
set -eu
cd "$1"
export XDG_DATA_HOME=$PWD/data XDG_CONFIG_HOME=$PWD/config XDG_CACHE_HOME=$PWD/cache
export XDG_RUNTIME_DIR=/run/user/$(id -u)
export QT_QPA_PLATFORM=wayland WAYLAND_DISPLAY=../../display/wayland-0 QT_WAYLAND_DISABLE_WINDOWDECORATION=1 QT_LOGGING_TO_CONSOLE=1
ulimit -c 0
export DBUS_SESSION_BUS_ADDRESS=unix:path=$XDG_RUNTIME_DIR/dbus/user_bus_socket
chmod +x sjm-qa
exec ./sjm-qa "$2"
REMOTE
    grep -E 'QA |Error:|\.qml:' "$out/$mode.log" || true
    grep -q 'QA SUMMARY .*failures 0' "$out/$mode.log" || status=1
    if grep -Eq 'ReferenceError:|TypeError:|Binding loop|Cannot assign' "$out/$mode.log"; then status=1; fi
done
"${phone[@]}" "runuser -u defaultuser -- sh -c 'cd $dir && tar cf - *.png'" | tar xf - -C "$out"
for name in activity gallery-activity gallery-observations gallery-apps gallery-review gallery-undo gallery-permissions gallery-risk apps permissions sort granted risk search matches detail empty compatibility unsandboxed draft saved; do
    if [[ ! -s "$out/$name.png" ]]; then echo "Missing $name.png" >&2; status=1; fi
done
exit "$status"
