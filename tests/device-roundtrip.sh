#!/bin/sh
# Temporary desktop entry only. Never change grants of an existing app.
set -eu
ssh -F "$HOME/.ssh/config" -o BatchMode=yes -o StrictHostKeyChecking=yes -o ConnectTimeout=5 jolla2 'sh -s' <<'REMOTE'
set -eu
uid=$(id -u defaultuser)
test "$uid" -gt 0
app=sailjail-manager-test-$$
entry=/usr/share/applications/$app.desktop
service=org.sailfishos.sailjaild1
call() {
    method=$1
    shift
    gdbus call --system --dest "$service" --object-path /org/sailfishos/sailjaild1 --method "$service.$method" "$@"
}
grants() { call GetGrantedPermissions "$uid" "$app"; }
test ! -e "/etc/sailjail/applications/$app.desktop"
if call GetAppInfo "$app" >/dev/null 2>&1; then exit 1; fi
set -C
cat > "$entry" <<DESKTOP
[Desktop Entry]
Type=Application
Name=SailJail Manager test
Exec=/usr/bin/true
NoDisplay=true

[X-Sailjail]
OrganizationName=org.sailjailmanager
ApplicationName=Test$$
Permissions=Internet
DESKTOP
cleanup() {
    if [ "$changed" = yes ]; then
        call SetLaunchAllowed "$uid" "$app" 0 >/dev/null
        call SetGrantedPermissions "$uid" "$app" "[]" >/dev/null
        test "$(grants)" = "$original"
    fi
    rm -f "$entry"
}
changed=no
trap cleanup EXIT
trap 'exit 1' INT TERM
for i in 1 2 3 4 5; do
    if call GetAppInfo "$app" 2>/dev/null | grep -q Internet; then break; fi
    sleep 1
done
call GetAppInfo "$app" | grep Internet
original=$(grants)
test "$original" = "(@as [],)"
changed=yes
test "$(call GetLaunchAllowed "$uid" "$app")" = "(0,)"
call SetLaunchAllowed "$uid" "$app" 1
call SetGrantedPermissions "$uid" "$app" "['Internet']"
test "$(grants)" = "(['Internet'],)"
call SetGrantedPermissions "$uid" "$app" "[]"
test "$(grants)" = "$original"
call SetLaunchAllowed "$uid" "$app" 0
test "$(call GetLaunchAllowed "$uid" "$app")" = "(0,)"
test "$(grants)" = "$original"
changed=no
echo "Disposable grant and restore verified"
REMOTE
