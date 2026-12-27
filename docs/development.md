# Development and testing

Run commands from the repository root.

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

The gallery run uses synthetic data from `qa/gallery.h`. Only its seven `gallery-*.png` files are intended for the README. The live run queries the phone and rejects any write call. It expects a Camera request and the installed manager desktop entry. The fixture run tests empty search, compatibility, disabled sandboxing, staging, tapping the native undo banner, waiting for expiry, saving and restoring without touching real grants. The live and fixture runs inspect the cover summary, text, layout and window captures. A failed assertion, missing capture or QML error returns a failing exit status. Review the PNGs and logs under the printed `build-qa/run.*` directory. Keep the logs and all live captures private. They can contain app names and permission choices.

Run `./qa/launcher.sh` separately with the installed manager closed. It verifies the RPM and checks that the sandboxed launcher loads the catalog under the phone user's UID. It leaves the app open. The QA process runs directly and cannot validate the installed sandbox, physical touch input or Polkit authentication.

## Research

Read the [SailJail rollout history](history.md), [daemon and profile analysis](upstream.md) and [Jolla2 findings](jolla2.md) for the reasoning behind the filters and risk labels.

## Activity monitoring

Run `./qa/activity.sh` after installing the RPM. It runs the packaged helper as the phone user with disposable storage, a private session bus and a private PulseAudio server. It verifies the default off state, silent playback, a simulated microphone, stream endings, a synthetic request to a nonexistent object, clearing and shutdown. The Silica walkthrough in `./qa/run.sh` uses sample events to test the page and both cover modes.

The GUI writes settings under `~/.local/share/org.sailjailmanager/Manager/activity/` and pings a user service. The helper also checks those settings at session startup and exits when monitoring is disabled. It runs outside the GUI sandbox as the current user, independently of the privileged grant editor. It listens for PulseAudio stream changes and GeoClue PositionStart and GetPosition method metadata. Requests from one client less than a minute apart are grouped. Timestamps on completed streams reflect when the monitor stopped seeing them. Direct hardware access and other positioning APIs can bypass these signals.

Where available, the helper uses SailJail launch metadata to identify the desktop entry. Otherwise it reports an executable or an unknown client. Stream properties are client supplied. Treat these observations as hints, never as proof of which grant enabled access.

The local log holds up to 2,000 events. The helper prunes it during monitoring. Turning monitoring off keeps existing history, with expired entries removed when the app next runs. Clear history explicitly to remove it immediately. Active streams can appear again after clearing.

### Extended observations

The separate opt-in runs an unprivileged four-second sample of direct child applications of Firejail under the current user. The desktop whitelist identifies the application. Other launchers, child processes and inaccessible descriptors can result in missed events. The sample reads Linux [descriptor links](https://man7.org/linux/man-pages/man5/proc_pid_fd.5.html) and retains only category and application identifiers with observation times. Distinct connections and files in the same category are grouped while present.

- **Camera preview** requires multiple HAL buffer descriptors and a camera source thread. Jolla’s [gst-droid camera source](https://github.com/sailfishos/gst-droid/blob/7335ebcaff1f7a0207f30c3057b3ef8afad675a8/gst/droidcamsrc/gstdroidcamsrcdev.c#L608) connects through [droidmedia](https://github.com/sailfishos/droidmedia/blob/05f1439f4746fb75e75bfdf92b2955c12fed5364/droidmediacamera.cpp#L490). The buffer and thread names are observations from Advanced Camera on Jolla2. Other camera stacks may use different names. The preview can occur without a distinct Camera grant.
- **TCP connection** matches a socket inode to an established entry in the app’s [TCP tables](https://docs.kernel.org/networking/proc_net_tcp.html). This excludes loopback, listeners and UDP. A local network connection can count. No data transfer or specific destination is inferred.
- **Open files** require regular files under the five named home directories. Directory handles are excluded. Reading, writing and opening without further access look the same.

The phone walkthrough checks a temporary document and a connection to the phone’s own non-loopback IPv4 address. It also triggers the [Silica cover actions](https://sailfishos.org/develop/docs/silica/qml-sailfishsilica-sailfish-silica-coveraction.html/) using fixture settings. The camera check was separate and used an isolated log with Advanced Camera’s viewfinder.
