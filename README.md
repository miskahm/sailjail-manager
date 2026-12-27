# SailJail Manager

Review and change SailJail permissions on Sailfish OS. Find apps that request a permission, see which ones have it, and review sensitive grants across the device.

| Apps | Permissions | High risk | Review changes |
| :-: | :-: | :-: | :-: |
| <img src="screenshots/apps.png" width="220" alt="Apps tab with launcher icons, grant counts and risk indicators"> | <img src="screenshots/permissions.png" width="220" alt="Permissions sorted by number of requesting apps"> | <img src="screenshots/risk.png" width="220" alt="Sensitive grants grouped by permission"> | <img src="screenshots/review.png" width="220" alt="Advanced Camera with Location staged for revocation"> |

Captured on Sailfish OS 5.2 with sample grants and a dark preview background. The phone UI uses [Sailfish Silica](https://sailfishos.org/develop/docs/silica/) and follows the device ambience.

## Change a permission

1. Open an app in **Apps** or select it from a permission’s list.
2. Toggle a permission switch. Review the changes, then choose **Apply changes** or **Discard changes**.
3. Choose **Authorize** in the phone’s Polkit prompt. Fully quit and reopen the affected app to start a new sandbox.

**Undo last change** stages the previous grants for review until you refresh or leave the detail screen. Applying the reversal requires authorization again.

Tested on Sailfish OS 5.2.0.23 with SailJail 1.2.0. In the on-device UI test, manual authorization succeeded and the daemon confirmed that Advanced Camera’s Location grant was removed. The other four grants stayed intact. The original grants were restored over SSH. This test verified saved permissions, not runtime location access.

## Browse permissions

- **Apps** searches by displayed name, application ID or permission. The icon comes from the Sailfish theme, with a letter fallback. Choose Requested, Granted or Not granted from the filter menu.
- **Permissions** groups matching apps by permission. Sort by name, app count or risk, then tap a permission to see the apps. Swipe right to return to your search.
- **High risk** counts grants, not observed use. It highlights access to personal files, messages, contacts, sensors such as the camera and microphone, and sensitive system capabilities. The review list and descriptions live in `qml/Catalog.js`. This is a local classification, independent of SailJail. Totals cover all known grants even when searching.
- The summary separates unsandboxed, compatibility and unknown apps from the normal-mode grant counts. Pull down and select **Refresh** to reload the list. Grants outside the requested list are shown read-only.

## Run locally

Install CMake, a C++17 compiler, Qt 5 and Qt 6 Core, Concurrent, DBus and Test development packages, plus Qt 6 Quick and its QML modules. From this repository run

```sh
./tests/run.sh
./build6/sailjail-manager
```

The Qt 6 desktop demo uses separate Qt Quick controls and in-memory examples. It shares the permission model and filtering logic with the native Qt 5.6 phone UI. Changes disappear when it closes. The script runs backend tests on Qt 5 and repeats them on Qt 6 with an offscreen GUI test. The GUI test clicks through filtering, revoking, applying, staging an undo, discarding it, reopening and restoring the original grants. The harness replaces D-Bus calls at the method boundary. It does not exercise wire serialization, Silica or phone authorization.

## Sailfish OS

On the workstation, `./tests/build-phone.sh` probes the phone and uses Podman to build a disposable copy of the latest Git commit. It reports the new aarch64 RPM under `RPMS/` and continues building if the phone is unavailable. The host suite checks this workflow with mock commands.

In an initialized Sailfish SDK with an installed aarch64 target, run from this directory, substituting the installed target name if necessary

```sh
mb2 -t SailfishOS-5.2.0.15-aarch64 build
```

The default build uses Qt 5, sailfishapp, a Silica page and the system bus. The RPM spec uses a proprietary placeholder pending a license decision.

Before or after installation, run `./tests/device.sh` from the workstation. It uses the configured jolla2 SSH alias, validates the five D-Bus signatures with Python 3, and after installation reads this manager's info and grants for defaultuser. That probe runs as the SSH user. Check the GUI separately under the ordinary phone account.

The backend follows the [SailJail service interface](https://github.com/sailfishos/sailjail/blob/master/daemon/service.h) and [daemon access checks](https://github.com/sailfishos/sailjail/blob/master/daemon/service.c). It uses the calling user's UID. Editing requires Normal sandbox mode and existing launch approval. The sandboxed GUI submits changes to a system bus helper. The helper derives the UID from the caller, requires active-session Polkit authentication for each change, then rechecks the grants and validates the edit against the app's requested permissions. It never writes launch settings or desktop overrides.

## Device testing

Run `./tests/device-roundtrip.sh` to create a disposable desktop entry with a unique ID over SSH. This test temporarily approves launch, checks the daemon's grant and revocation behavior and verifies the installed helper rejects stale requests, restores the initial state, and removes the entry. It uses root over SSH, so it cannot establish that the graphical Polkit prompt works.

For a manual authorization test use a disposable app with launch approval. Stage one change, cancel authentication and refresh to check that the original grants remain. Repeat and authenticate, reopen the detail view to check the change, then restore and verify the original grants. Restart the affected app to test sandbox effects. The daemon calls are separate, so simultaneous edits can still race. On an error refresh before retrying.

## Automatic visual QA

Run `./qa/run.sh` with the local `sfbuild` SDK container running and Jolla2 connected. It cross-compiles a separate test executable, loads the current working tree's QML in a temporary directory as defaultuser, and uses isolated data and settings. The test binary and scripts stay outside the RPM. Use `./qa/run.sh --reuse` only after QML-only changes. Set `SDK_CONTAINER` and `SDK_TARGET` to override the build defaults.

The gallery run uses synthetic data from `qa/gallery.h`. Only its four `gallery-*.png` files are intended for the README. The live run queries the phone and rejects any write call. It expects a Camera request and the installed manager desktop entry. The fixture run tests empty search, compatibility, disabled sandboxing, staging, saving and undoing without touching real grants. The live and fixture runs inspect the cover summary, text, layout and window captures. A failed assertion, missing capture or QML error returns a failing exit status. Review the PNGs and logs under the printed `build-qa/run.*` directory. Keep the logs and all live captures private. They can contain app names and permission choices.

Run `./qa/launcher.sh` separately with the installed manager closed. It verifies the RPM and checks that the sandboxed launcher loads the catalog under the phone user's UID. It leaves the app open. The QA process runs directly and cannot validate the installed sandbox, physical touch input or Polkit authentication.

## Research

Read the [SailJail rollout history](docs/history.md), [daemon and profile analysis](docs/upstream.md) and [Jolla2 findings](docs/jolla2.md) for the reasoning behind the filters and risk labels.
