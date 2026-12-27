# SailJail from the first prompts to today’s permission editor

**A grant is a saved decision about a named rule bundle.** To explain an app’s access, also consider its sandbox mode, launch approval, overlapping rules and whether the app has restarted. A count of grants cannot tell us whether an app has used a resource.

## How the user experience changed

| Milestone | What changed | Relevance to this manager |
| --- | --- | --- |
| [June 2021 interview with SailJail engineers](https://forum.sailfishos.org/t/sailfish-community-news-17th-june-sailjail/6984) | Sailfish OS 4.0.1 introduced sandboxing for selected Jolla apps. The first-launch prompt asked for approval of the whole set. Settings could display grants. | Treat approval to launch and the stored grant list as separate state. The original prompt offered no per-permission selection. |
| [June 2021 default-profile change](https://github.com/sailfishos/sailjail-permissions/pull/83) and [September 2021 Jolla roadmap](https://blog.jolla.com/whats-up-with-sandboxing/) | Jolla prepared a broad fallback for legacy applications. Names evolved as well. Call history was split from phone calls and microphone access gained its own declaration. | A missing application profile can lead to broad compatibility access. Avoid treating every permission as an independent switch. |
| [4.3.0 Suomenlinna](https://forum.sailfishos.org/t/release-notes-suomenlinna-4-3-0/8495) and [4.4.0 Vanha Rauma](https://forum.sailfishos.org/t/release-notes-vanha-rauma-4-4-0-64/10656) | Version 4.3 shipped default sandbox support with the default disabled. Version 4.4 enabled it and displayed default-profile permissions in Settings. | The old test steps for changing startup commands and enabling global defaults belong to that rollout. Use the installed daemon’s mode today. |
| [April 2026 community news](https://forum.sailfishos.org/t/sailfish-community-news-30th-april-2026-may-day-eve/29369) and [merged SailJail change #82](https://github.com/sailfishos/sailjail/pull/82) | Upstream distinguished declared, compatibility and unsandboxed launches in the approval flow. A mode change clears prior launch approval. Compatibility permissions remain available in settings. | When a package changes mode, refresh before editing. Clearly label any summary limited to Normal mode. Show unsandboxed apps separately, since an empty grant list can coexist with unrestricted access under SailJail. |

## Why the labels matter

The [June interview](https://forum.sailfishos.org/t/sailfish-community-news-17th-june-sailjail/6984) explains how SailJail selects Firejail rules and proxies D-Bus traffic. The desktop entry declares app identity and permissions. A `.permission` file groups rules, and an app-specific `.profile` can add further rules. For example, [this manager’s profile](../sailjail-manager.profile) allows specific D-Bus calls despite an empty [desktop permission list](../sailjail-manager.desktop).

The following are examples from upstream. Check the installed rule files when the device version differs.

- [UserDirs](https://github.com/sailfishos/sailjail-permissions/blob/master/permissions/UserDirs.permission) includes six directory permissions. Removing the direct Pictures grant can leave photo access through UserDirs. A search for direct grants should explain its scope.
- [Audio](https://github.com/sailfishos/sailjail-permissions/blob/master/permissions/Audio.permission) can permit recording. [Microphone](https://github.com/sailfishos/sailjail-permissions/blob/master/permissions/Microphone.permission) includes Audio because the documented PulseAudio setup cannot isolate playback and recording. Avoid promising that removing one entry blocks recording.
- The [permission catalogue](https://github.com/sailfishos/sailjail-permissions#permissions) distinguishes implicit Base rules, internal permissions such as Privileged, and MediaIndexing access to file listings. The [Harbour list](https://docs.sailfishos.org/Develop/Apps/Harbour/Allowed_Permissions/) describes store acceptance and explicitly dates its snapshot to 4.5.0. Neither source defines a severity score.

## What to verify on a phone

1. **Run both UI and launcher tests.** A temporary executable is useful for layout, icon resolution and navigation. The [developer guide](https://docs.sailfishos.org/Develop/Apps/Application_Permissions/) explains why a direct launch can bypass the sandbox. Repeat discovery through the installed launcher to check sandboxed D-Bus access.
2. **Verify persistence separately from enforcement.** Read grants back after each edit. For a disposable app, fully stop it, relaunch via the app grid, then check the specific resource. The [upstream review](https://github.com/sailfishos/sailjail/pull/82) explains why closing its window may leave a running sandbox alive.
3. **Keep identity stable.** Explicit profiles use organization and application names for writable locations, while legacy apps may use package-based paths. Changing the profile can make existing data appear missing. See [Jolla’s migration context](https://blog.jolla.com/whats-up-with-sandboxing/) and the [current directory guidance](https://github.com/sailfishos/sailjail-permissions#use-correct-application-data-directories).
