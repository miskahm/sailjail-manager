#!/usr/bin/env bash
# Exercise the workstation scripts without a phone, SDK or real RPM output.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
export TMPDIR="$tmp/work" PATH="$tmp/bin:$PATH"
mkdir -p "$TMPDIR" "$tmp/bin" "$tmp/tests"
cp tests/{device.sh,check-api.py,build-phone.sh} "$tmp/tests/"
cat > "$tmp/bin/ssh" <<'MOCK'
#!/bin/bash
case "${!#}" in
  *introspect*)
    cat <<XML
<node><interface name="org.sailfishos.sailjaild1">
<method name="GetApplications"><arg direction="out" type="as"/></method>
<method name="GetAppInfo"><arg type="s"/><arg direction="out" type="a{sv}"/></method>
<method name="GetGrantedPermissions"><arg type="u"/><arg type="s"/><arg direction="out" type="as"/></method>
<method name="GetLaunchAllowed"><arg type="u"/><arg type="s"/><arg direction="out" type="i"/></method>
<method name="SetGrantedPermissions"><arg type="${UID_TYPE:-u}"/><arg type="s"/><arg type="as"/></method>
</interface></node>
XML
    ;;
  'sh -s') sh -s ;;
  *) exit 2 ;;
esac
MOCK
cat > "$tmp/bin/gdbus" <<'MOCK'
#!/bin/bash
case "$*" in
  *GetApplications*) echo "(['sailjail-manager'],)" ;;
  *GetAppInfo*) echo "Normal" ;;
  *"GetGrantedPermissions 100000 sailjail-manager") echo "Grants queried" ;;
  *) exit 3 ;;
esac
MOCK
echo -e '#!/bin/sh\necho 100000' > "$tmp/bin/id"
echo -e '#!/bin/sh\necho sailjail' > "$tmp/bin/rpm"
cat > "$tmp/bin/podman" <<'MOCK'
#!/bin/bash
set -eu
[[ $1 == info ]] && exit 0
while [[ $1 != -v ]]; do shift; done
work=${2%%:*}
[[ "$work" == "$TMPDIR/"* && -f "$work/tracked" ]]
case "$*" in
  *"chown -R 0:0"*) echo restored >> "$TMPDIR/../log" ;;
  *chown*) ;;
  *mb2*)
    mkdir "$work/RPMS"
    case "$SCENARIO" in
      error) exit 7 ;;
      empty) ;;
      success) touch "$work/RPMS/sailjail-manager-1.aarch64.rpm" ;;
    esac ;;
  *) exit 4 ;;
esac
MOCK
chmod +x "$tmp/bin/"*
cd "$tmp"
git init -q
touch tracked
git add tracked
git -c user.name=Tester -c user.email=test@example.invalid commit -qm fixture
./tests/device.sh | grep -q 'Grants queried'
if UID_TYPE=i ./tests/device.sh > output 2>&1; then exit 1; fi
grep -q 'SetGrantedPermissions expected' output
for scenario in error empty success; do
    status=0
    SCENARIO=$scenario ./tests/build-phone.sh > output 2>&1 || status=$?
    case "$scenario" in
        error) test "$status" = 7 ;;
        empty) test "$status" = 1 && grep -q 'No aarch64' output || exit 1 ;;
        success) test "$status" = 0; test -f RPMS/sailjail-manager-1.aarch64.rpm ;;
    esac
    test -z "$(ls -A "$TMPDIR")"
done
test "$(wc -l < log)" = 3
echo 'Workstation script tests passed'
