# SailJail Manager

See which Sailfish OS apps have access to your location, microphone, photos and other sensitive data. Search by app or permission, then review and change individual grants.

**[Download the latest aarch64 RPM](https://github.com/miskahm/sailjail-manager/releases/latest)** and open it on your phone to install. Tested on Sailfish OS 5.2.0.23.

| Apps | Permissions | High risk |
| :-: | :-: | :-: |
| <img src="screenshots/apps.png" width="270" alt="Apps with launcher icons, grant counts and risk indicators"> | <img src="screenshots/permissions.png" width="270" alt="Permissions sorted by number of requesting apps"> | <img src="screenshots/risk.png" width="270" alt="Sensitive grants grouped by permission"> |
| **Activity history** | **Last observed** | **Review changes** |
| <img src="screenshots/activity.png" width="270" alt="Monitoring controls and recent activity"> | <img src="screenshots/observations.png" width="270" alt="Camera app permissions with active preview and last observed times"> | <img src="screenshots/review.png" width="270" alt="Advanced Camera with Location staged for revocation"> |

*Captured on Sailfish OS 5.2 with sample grants and activity. Monitoring is available on the main branch and is not included in the 0.1.0 releases.*

## Change a permission

1. Open an app, toggle the permissions you want to change and tap **Apply changes**.
2. Tap the [native undo banner](screenshots/undo.png) within four seconds to cancel, or wait for the authorization prompt.
3. Tap **Authorize**, then fully quit and reopen the affected app.

To reverse a saved change, tap **Restore previous grants** before leaving the page or refreshing. Apply and authorize the reversal.

Editing requires a normal sandbox and prior launch approval. **High risk** highlights sensitive grants for review. A grant alone tells you only what an app is allowed to do.

## Activity history

Tap the **pulse icon** and turn on **Monitor in background** to see playback and microphone streams and location requests. Open an app to see its last observed activity per permission. The cover shows monitoring status and the latest event. Its actions open history and pause or resume monitoring.

**Extended monitoring** checks SailJail apps every four seconds for camera previews, established TCP connections and files open in Documents, Downloads, Pictures, Music or Videos. Short events and other camera or network paths can be missed. A preview doesn’t prove a photo was taken, and an open file doesn’t prove it was read.

History stays on your phone. Choose 24 hours, 7 days or 30 days, or pull down to clear it. No audio, coordinates, filenames or network addresses are saved.

[Development and testing](docs/development.md) · [How SailJail permissions work](docs/upstream.md)
