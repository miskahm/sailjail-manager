#!/bin/sh
# Exercise the installed helper on a private session bus with disposable data.
set -eu
ssh -o BatchMode=yes -o StrictHostKeyChecking=yes jolla2 \
    'runuser -u defaultuser -- env XDG_RUNTIME_DIR=/run/user/$(id -u defaultuser) dbus-run-session -- sh -s' <<'REMOTE'
set -eu
umask 077
export XDG_DATA_HOME=$(mktemp -d)
dir=$XDG_DATA_HOME/org.sailjailmanager/Manager/activity
mkdir -p "$dir"
cd "$dir"
cleanup() {
    if [ -n "${player:-}" ]; then kill "$player" 2>/dev/null || true; fi
    if [ -n "${worker:-}" ]; then kill -KILL "$worker" 2>/dev/null || true; fi
    if [ -n "${recorder:-}" ]; then kill "$recorder" 2>/dev/null || true; fi
    if [ -n "${server:-}" ]; then kill "$server" 2>/dev/null || true; wait "$server" || true; fi
    rm -rf "$XDG_DATA_HOME"
}
trap cleanup EXIT
# This private PulseAudio server has no physical devices.
export PULSE_RUNTIME_PATH=$XDG_DATA_HOME PULSE_SERVER=unix:$XDG_DATA_HOME/test
pulseaudio -n --use-pid-file=no --exit-idle-time=-1 --daemonize=no \
    --load="module-native-protocol-unix socket=$XDG_DATA_HOME/test" \
    --load="module-null-sink sink_name=sink.null" \
    --load="module-pipe-source source_name=sjm.test file=$XDG_DATA_HOME/input source_properties=device.class=sound" \
    >server.log 2>&1 &
server=$!
sleep 1
pactl -f json list sources | grep -q '"device.class":"sound"'
binary=/usr/libexec/sailjail-manager-activity
"$binary"
test ! -e history.json
configure() {
    echo "$1" >next
    mv next settings.json
}
configure '{"enabled":true,"days":1}'
"$binary" &
worker=$!
sleep 1
gdbus call --session --dest org.sailjailmanager.Activity --object-path /Activity --method org.freedesktop.DBus.Peer.Ping
grep -q '"warning":""' history.json
pacat --playback --device=sink.null --raw </dev/zero >/dev/null 2>&1 &
player=$!
sleep 2
grep -q '"app":"pacat","kind":"Audio"' history.json
echo 'Silent playback detected'
kill "$player"
player=
sleep 1
grep -q '"app":"pacat","end":[0-9]*,"kind":"Audio"' history.json
pacat --record --device=sjm.test --raw >/dev/null 2>&1 &
recorder=$!
sleep 1
grep -q '"app":"pacat","kind":"Microphone"' history.json
kill "$recorder"
recorder=
sleep 1
grep -q '"app":"pacat","end":[0-9]*,"kind":"Microphone"' history.json
echo 'Synthetic microphone stream and stop detected'
# A method call to a nonexistent object cannot return a position.
gdbus call --session --dest org.sailjailmanager.Activity --object-path /qa \
    --method org.freedesktop.Geoclue.Position.GetPosition 2>/dev/null || true
sleep 1
grep -q '"kind":"Location"' history.json
echo 'Stream end and synthetic location request detected'
configure "{\"enabled\":true,\"clear\":$(date +%s)000}"
sleep 1
! grep -qE '"app":"pacat"|"kind":"Location"' history.json || exit 1
configure '{"enabled":false}'
sleep 1
if kill -0 "$worker" 2>/dev/null; then exit 1; fi
wait "$worker"
worker=
echo 'Clear and shutdown passed'
REMOTE
