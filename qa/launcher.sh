#!/bin/sh
# Smoke-test the installed RPM through the launcher, independent of the QA build.
set -eu
ssh -o BatchMode=yes -o StrictHostKeyChecking=yes -o ConnectTimeout=5 jolla2 'sh -s' <<'REMOTE'
set -eu
rpm -q sailjail-manager
rpm -V sailjail-manager
if pgrep -f '^/usr/bin/sailjail-manager$' >/dev/null; then
    echo "Close the installed manager before the launcher test." >&2
    exit 1
fi
uid=$(id -u defaultuser)
since=$(date '+%Y-%m-%d %H:%M:%S')
runuser -u defaultuser -- env XDG_RUNTIME_DIR=/run/user/$uid \
    DBUS_SESSION_BUS_ADDRESS=unix:path=/run/user/$uid/dbus/user_bus_socket \
    invoker -s --type=silica-qt5 /usr/bin/sailjail-manager </dev/null >/dev/null 2>&1 &
for delay in 1 2 3 4 5 6 7 8 9 10; do
    sleep 1
    pid=$(pgrep -f '^/usr/bin/sailjail-manager$' | head -1)
    test -n "$pid" || continue
    logs=$(journalctl --since "$since" --no-pager "_PID=$pid")
    if echo "$logs" | grep -q 'SailJail applications loaded [1-9]'; then
        echo "$logs"
        grep -q "^Uid:[[:space:]]*$uid[[:space:]]" "/proc/$pid/status"
        journalctl --since "$since" --no-pager -t invoker | grep 'enforcing sandboxing.*sailjail-manager'
        if echo "$logs" | grep -Eq 'ReferenceError|TypeError|Binding loop|Cannot assign|Failed to load'; then exit 1; fi
        exit 0
    fi
done
echo "Launcher did not load the catalog" >&2
exit 1
REMOTE
