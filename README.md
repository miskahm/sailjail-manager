# SailJail Manager

See which Sailfish OS apps have access to your location, microphone, photos and other sensitive data. Search by app or permission, then review and change individual grants.

**[Download the latest aarch64 RPM](https://github.com/miskahm/sailjail-manager/releases/latest)** and open it on your phone to install. Tested on Sailfish OS 5.2.0.23.

| Apps | Permissions | High risk | Review changes |
| :-: | :-: | :-: | :-: |
| <img src="screenshots/apps.png" width="220" alt="Apps tab with launcher icons, grant counts and risk indicators"> | <img src="screenshots/permissions.png" width="220" alt="Permissions sorted by number of requesting apps"> | <img src="screenshots/risk.png" width="220" alt="Sensitive grants grouped by permission"> | <img src="screenshots/review.png" width="220" alt="Advanced Camera with Location staged for revocation"> |

*Native Silica UI on Sailfish OS 5.2, shown with sample grants.*

## Change a permission

1. Open an app, toggle the permissions you want to change and tap **Apply changes**.
2. Tap the [native undo banner](screenshots/undo.png) within four seconds to cancel, or wait for the authorization prompt.
3. Tap **Authorize**, then fully quit and reopen the affected app.

To reverse a saved change, tap **Restore previous grants** before leaving the page or refreshing. Apply and authorize the reversal.

Editing requires a normal sandbox and prior launch approval. **High risk** highlights sensitive grants for review. A grant alone tells you only what an app is allowed to do.

## Activity history

Tap the clock and turn on **Monitor in background** to see playback and microphone streams and location requests from that point onward. Open an app to see its last observed activity per permission. The cover shows the latest activity unless you turn that option off.

History stays on your phone. Choose 24 hours, 7 days or 30 days, or pull down to clear it. No audio or coordinates are saved.

Short streams may be missed, app names can be uncertain, and a location request can fail. Camera, file and network use are outside the monitor’s coverage.

[Development and testing](docs/development.md) · [How SailJail permissions work](docs/upstream.md)
