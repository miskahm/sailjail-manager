#pragma once
#include "manager.h"
#include <unistd.h>

struct Fixture {
    QStringList grants{"Camera", "Unlisted"};
    QString fail;
    bool ignore = false;
    bool loseReply = false;
    int writes = 0;
    Call backend()
    {
        return [this](QString method, QVariantList args) -> QVariant {
            if (method == fail) throw QString("Access denied");
            if (method == "GetApplications" && args.isEmpty())
                return QStringList{"CameraApp", "Legacy", "Unsandboxed"};
            const QString id = args.value(0).toString();
            if (method == "GetAppInfo" && args.size() == 1) {
                QString mode = id == "CameraApp" ? "Normal" :
                               id == "Legacy" ? "Compatibility" : "None";
                return QVariantMap{{"Mode", mode}, {"Name", id},
                                   {"Permissions", QStringList{"Camera", "Location"}}};
            }
            if (args.value(1) == "Legacy" && args.size() == 2) {
                if (method == "GetGrantedPermissions") return QStringList{"Camera"};
                if (method == "GetLaunchAllowed") return 1;
            }
            if (method == "Apply" && args.size() == 3 && id == "CameraApp" && args[1] == grants) {
                args[0] = uint(getuid());
                args[1] = id;
            }
            if (args.value(0).userType() != QMetaType::UInt ||
                args.value(0).toUInt() != getuid() || args.value(1) != "CameraApp")
                throw QString("Invalid identity");
            if (method == "GetLaunchAllowed") return 1;
            if (method == "GetGrantedPermissions" && args.size() == 2) return grants;
            if (method == "Apply" && args.size() == 3 &&
                args[2].userType() == QMetaType::QStringList) {
                ++writes;
                if (!ignore) grants = args[2].toStringList();
                if (loseReply) fail = "GetGrantedPermissions";
                return true;
            }
            throw QString("Unexpected call");
        };
    }
};
