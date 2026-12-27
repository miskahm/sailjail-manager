#!/usr/bin/env bash
# Read-only. SSH probes run as root, permission queries target defaultuser.
set -euo pipefail
cd "$(dirname "$0")"
phone=(ssh -F "$HOME/.ssh/config" -o BatchMode=yes -o StrictHostKeyChecking=yes -o ConnectTimeout=5 jolla2)
"${phone[@]}" 'gdbus introspect --system --xml --dest org.sailfishos.sailjaild1 --object-path /org/sailfishos/sailjaild1' | python3 check-api.py
"${phone[@]}" 'sh -s' <<'REMOTE'
set -eu
rpm -q sailjail
service=org.sailfishos.sailjaild1
path=/org/sailfishos/sailjaild1
uid=$(id -u defaultuser)
test "$uid" -gt 0
echo "Phone account UID $uid"
call() {
    method=$1
    shift
    gdbus call --system --dest "$service" --object-path "$path" --method "$service.$method" "$@"
}
apps=$(call GetApplications)
if printf '%s\n' "$apps" | grep -q "'sailjail-manager'"; then
    call GetAppInfo sailjail-manager
    call GetGrantedPermissions "$uid" sailjail-manager
elif test -f /usr/share/applications/sailjail-manager.desktop; then
    echo "Manager installed but missing from sailjaild" >&2
    exit 1
else
    echo "Manager not installed. Skipped per-app checks."
fi
REMOTE
