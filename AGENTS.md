# SailJail Manager development

Target Sailfish OS on Jolla Phone 2. Prefer Sailfish Silica QML with Qt 5.6-compatible C++ and QtDBus. Keep device access behind a backend so the UI can run against fixtures.

## Permission handling

- Start with read-only discovery through sailjaild over D-Bus. Verify the installed interface, user ID handling and authorization on the target before implementing writes.
- Track desktop declarations, per-user grants and local overrides separately. Show unknown state explicitly when a query fails. Disable unsupported controls.
- Preserve unrelated permissions. After applying a change, query the daemon again and report failures. Explain when the user needs to relaunch the affected app.
- If local overrides are needed, investigate precedence under /etc/sailjail/applications/ and preserve existing customizations. Never overwrite package files under /usr/share/applications/. Reset only changes owned by this manager.
- Keep the GUI unprivileged. Test denied access, unavailable daemon, unsandboxed apps and apply/reset round trips with fixtures.

## Device checks

See ~/llm-wiki/entities/jolla-phone-2026.md. The primary phone uses the local SSH alias jolla2 with root key authentication. The alias jolla points to the older device. Keep keys outside the repository.

Run a read-only version check from the development host with
```sh
ssh -o BatchMode=yes jolla2 'rpm -q sailjail'
```
If system SSH configuration fails ownership checks, pass -F ~/.ssh/config explicitly. Preserve host key verification. Use a disposable test app for permission changes and verify its original state after reset.

Run `./tests/run.sh` for Qt 5 backend and Qt 6 GUI coverage. Launch `./build6/sailjail-manager` for the fixture demo. In the Sailfish SDK run `mb2 -t SailfishOS-5.2.0.15-aarch64 build`. After installation use `./tests/device.sh` for the read-only SSH probe.

## References

- [Upstream SailJail README](https://github.com/sailfishos/sailjail/blob/master/README.md)
- [Future of SailJail, post 12](https://forum.sailfishos.org/t/future-of-sailjail/38445/12)
- [Understanding SailJail flow, post 30](https://forum.sailfishos.org/t/understanding-sailjail-flow/31022/30)

## Visual QA

Run `./qa/run.sh` after UI changes and review the private captures in the printed build-qa directory. Keep those images out of Git. The direct QA process runs as defaultuser. Run `./qa/launcher.sh` separately with the installed app closed to check the packaged sandbox. See [device observations](docs/jolla2.md) for what each test establishes.
