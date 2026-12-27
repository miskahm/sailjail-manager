# SailJail Manager

A Sailfish OS permission editor with a Qt Quick desktop demo. Search application IDs, select an app, and review the sandbox mode and requested permissions. Tap a row to stage a grant or revocation. Apply writes the reviewed list. Undo stages the previous grants for review until you refresh or leave the detail screen.

## Run locally

Install CMake, a C++17 compiler, Qt 5 and Qt 6 Core, Concurrent, DBus and Test development packages, plus Qt 6 Quick and its QML modules. From this repository run

```sh
./tests/run.sh
./build6/sailjail-manager
```

The desktop executable always uses in-memory examples. Changes disappear when it closes. The script runs backend tests on Qt 5 and repeats them on Qt 6 with an offscreen GUI test. The GUI test clicks through filtering, revoking, applying, staging an undo, discarding it, reopening and restoring the original grants. The harness replaces D-Bus calls at the method boundary. It does not exercise wire serialization, Silica or phone authorization.

## Sailfish OS

On the workstation, `./tests/build-phone.sh` probes the phone and uses Podman to build a disposable copy of the latest Git commit. It reports the new aarch64 RPM under `RPMS/` and continues building if the phone is unavailable. The host suite checks this workflow with mock commands.

In an initialized Sailfish SDK with an installed aarch64 target, run from this directory, substituting the installed target name if necessary

```sh
mb2 -t SailfishOS-5.2.0.15-aarch64 build
```

The default build uses Qt 5, sailfishapp, a Silica page and the system bus. The RPM spec uses a proprietary placeholder pending a license decision. Packaging and phone behavior still need device validation.

Before or after installation, run `./tests/device.sh` from the workstation. It uses the configured jolla2 SSH alias, validates the four D-Bus signatures with Python 3, and after installation reads this manager's info and grants for defaultuser. That probe runs as the SSH user. Check the GUI separately under the ordinary phone account.

The backend follows the [SailJail service interface](https://github.com/sailfishos/sailjail/blob/master/daemon/service.h) and [daemon access checks](https://github.com/sailfishos/sailjail/blob/master/daemon/service.c). It uses the calling user's UID. Editing is limited to Normal mode and a process already in the privileged group. The RPM does not grant that group or install a privileged helper. Expect read-only operation on an ordinary account. No desktop overrides or launch settings are changed.

For an authorized device test, use a disposable app. Record its grants, change one, apply, reopen and check the result, then restore and verify the original grants. Restart the affected app to test sandbox effects. The editor checks for changed grants and declarations before writing and reads back afterward. These calls are separate, so simultaneous edits can still race. On an error refresh before retrying.
