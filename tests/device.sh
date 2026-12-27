#!/bin/sh
# Read-only probe. Run over SSH as root, query grants for the phone user.
set -eu
ssh -F "$HOME/.ssh/config" -o BatchMode=yes -o StrictHostKeyChecking=yes -o ConnectTimeout=5 jolla2 'sh -s' <<'REMOTE'
set -eu
rpm -q sailjail
service=org.sailfishos.sailjaild1
path=/org/sailfishos/sailjaild1
uid=$(id -u defaultuser)
test "$uid" -gt 0
api=$(gdbus introspect --system --dest "$service" --object-path "$path")
for method in GetApplications GetAppInfo GetGrantedPermissions SetGrantedPermissions; do
    echo "$api" | grep -F "$method("
done
call() {
    method=$1
    shift
    gdbus call --system --dest "$service" --object-path "$path" --method "$service.$method" "$@"
}
call GetApplications | grep -q "'sailjail-manager'"
call GetAppInfo sailjail-manager
call GetGrantedPermissions "$uid" sailjail-manager
REMOTE
