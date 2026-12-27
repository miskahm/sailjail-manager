# Jolla2 verification, 27 December 2026

The [rollout history](history.md) explains why legacy apps can receive a default profile. The [upstream analysis](upstream.md) traces the current code. This note records what we could reproduce on Sailfish OS 5.2.0.23 Finlayson, with SailJail and sailjail-daemon 1.2.0-1.20.1.jolla, sailjail-permissions 1.1.22-1.38.1.jolla and Firejail 0.9.78+git1-1.11.3.jolla.

## What the overview measures

The daemon returned 46 IDs. Normal mode accounted for 28, mode None for 17, and Compatibility for one. The installed default profile was enabled. It included Audio, Bluetooth, Camera, Compatibility, Internet, Location, MediaIndexing, Microphone, NFC, RemovableMedia, UserDirs and WebView. Compatibility details are read-only and excluded from the Normal-mode totals. Review these apps separately even if the high-risk overview looks small.

The live QA view counted 57 sensitive direct grants across 12 Normal-mode IDs using this manager’s local review list. Separate launchers with the same name can be distinct IDs. A sensitive grant count measures neither unique capabilities nor actual resource use. It can change with updates, user choices or the [review list](../qml/Catalog.js).

| Observation on Jolla2 | Consequence for review |
| --- | --- |
| The Audio profile explicitly describes playback and recording. Microphone includes Audio. | The manager highlights both. Removing Microphone alone may leave recording possible. |
| UserDirs includes Documents, Downloads, Music, Pictures, PublicDir and Videos. | Check UserDirs before assuming a missing Pictures grant prevents photo access. |
| Camera and Location both include Sensors. Contacts includes Phone. | Permission names and underlying rules overlap. The manager does not expand transitive profiles into extra grant rows. |
| The daemon reports Privileged even without a standalone permission file. | Review privileged-group access separately from root. |
| The disposable test initially had launch state 0. The setter returned success without retaining the grant. After launch approval a grant and its removal both persisted on readback. | Inspect launch state, avoid editing unapproved apps and verify every write. |

## Reproduce the checks

1. Run `./tests/device.sh` to validate API signatures and the installed app’s metadata. Inspect `/etc/sailjail/config/50-default-profile.conf`, `50-enable-sandboxing.conf` and the relevant files in `/etc/sailjail/permissions` after OS updates.
2. Run `./qa/run.sh` for the working tree. The direct Wayland process checks layout and navigation as defaultuser. The live backend accepts only getters. A separate fixture process tests writes. Screenshots exclude other windows.
3. Run `./qa/launcher.sh` with the installed app closed to check package integrity, launcher enforcement, UID and catalog loading. Version 0.1.0-6 passed this check.
4. The optional `./tests/device-roundtrip.sh` changes only a temporary application. It runs via administrative SSH and verifies the grant state, including stale request rejection when the helper is installed. It does not test the physical Polkit confirmation, cancellation or resource access in a relaunched app.

Device observations are specific to this build. A named profile can include other rules or change between releases. Before relying on revocation, fully stop the affected process, launch it through Sailfish and verify the particular operation with a disposable app.
