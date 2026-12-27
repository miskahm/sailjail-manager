# Inspect grants and request an authenticated change.
dbus-system.talk org.sailfishos.sailjaild1
dbus-system.call org.sailfishos.sailjaild1=org.sailfishos.sailjaild1.GetApplications@/org/sailfishos/sailjaild1
dbus-system.call org.sailfishos.sailjaild1=org.sailfishos.sailjaild1.GetAppInfo@/org/sailfishos/sailjaild1
dbus-system.call org.sailfishos.sailjaild1=org.sailfishos.sailjaild1.GetGrantedPermissions@/org/sailfishos/sailjaild1
dbus-system.call org.sailfishos.sailjaild1=org.sailfishos.sailjaild1.GetLaunchAllowed@/org/sailfishos/sailjaild1
dbus-system.talk org.sailjailmanager.Editor
dbus-system.call org.sailjailmanager.Editor=org.sailjailmanager.Editor.Apply@/Editor
dbus-user.talk org.sailjailmanager.Activity
dbus-user.call org.sailjailmanager.Activity=org.freedesktop.DBus.Peer.Ping@/Activity
