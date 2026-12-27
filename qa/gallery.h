#pragma once
#include "manager.h"
#include <QMap>

// Only these synthetic grants and sample identities are used for public screenshots.
struct Gallery {
    struct Sample {
        QString name;
        QString icon;
        QStringList permissions;
        QStringList grants;
    };
    QMap<QString, Sample> apps {
        {"harbour-advanced-camera", {"Advanced Camera", "harbour-advanced-camera",
          {"Audio","Location","RemovableMedia","Pictures","Videos"},
          {"Audio","Location","RemovableMedia","Pictures","Videos"}}},
        {"calendar", {"Calendar", "icon-launcher-calendar", {"Calendar","Internet","Contacts"}, {"Calendar","Internet"}}},
        {"CameraApp", {"Camera", "icon-launcher-camera", {"Camera","Location","Pictures","Videos","Microphone","Audio"}, {"Camera","Pictures","Videos","Microphone","Audio"}}},
        {"clock", {"Clock", "icon-launcher-clock", {"Audio"}, {"Audio"}}},
        {"contacts", {"Contacts", "icon-launcher-people", {"Contacts","Phone","Messages"}, {"Contacts","Phone"}}},
        {"mail", {"Email", "icon-launcher-email", {"Email","Contacts","Documents","Internet"}, {"Email","Contacts","Internet"}}},
        {"gallery", {"Gallery", "icon-launcher-gallery", {"Pictures","Videos","RemovableMedia","Audio"}, {"Pictures","Videos","Audio"}}},
        {"notes", {"Notes", "icon-launcher-notes", {"Documents"}, {"Documents"}}},
        {"manager", {"SailJail Manager", "sailjail-manager", {}, {}}},
        {"browser", {"Web Browser", "icon-launcher-browser", {"Internet","Location","Downloads","Camera"}, {"Internet","Downloads"}}}
    };
    QVariant call(QString method, QVariantList args) const
    {
        if (method == "GetApplications") return QStringList(apps.keys());
        auto sample = apps.constFind(args.value(method == "GetAppInfo" ? 0 : 1).toString());
        if (sample == apps.constEnd()) throw QString("Unknown demo ID");
        if (method == "GetAppInfo")
            return QVariantMap{{"Name",sample->name},{"Icon",sample->icon},{"Mode","Normal"},
                               {"Permissions",sample->permissions}};
        if (method == "GetLaunchAllowed") return 1;
        if (method == "GetGrantedPermissions") return sample->grants;
        throw QString("Gallery writes disabled");
    }
};
