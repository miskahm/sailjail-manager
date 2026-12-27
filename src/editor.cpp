#include "manager.h"
#include <QtDBus>
#include <QProcess>
#include <QTimer>

class Editor : public QObject, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.sailjailmanager.Editor")
public slots:
    void Apply(QString id, QStringList expected, QStringList draft)
    {
        const QString sender = message().service();
        const auto bus = connection();
        const auto uid = bus.interface()->serviceUid(sender);
        try {
            if (!uid.isValid() || !uid.value() || id.size() > 255 ||
                !QRegularExpression("^[a-zA-Z0-9._-]+$").match(id).hasMatch() ||
                expected.size() > 256 || draft.size() > 256)
                throw QString("Invalid request");
            auto validate = [&]() {
                const auto info = systemCall("GetAppInfo", {id}).toMap();
                auto grants = systemCall("GetGrantedPermissions", {uid.value(), id});
                if (info.value("Mode") != "Normal" ||
                    systemCall("GetLaunchAllowed", {uid.value(), id}).toInt() != 1 ||
                    !validEdit(info.value("Permissions"), grants, expected, draft))
                    throw QString("Invalid or stale permissions. Refresh and retry.");
            };
            validate();
            QProcess auth;
            auth.start("/usr/bin/pkcheck", QStringList{
                "--system-bus-name", sender, "--action-id", "org.sailjailmanager.edit",
                "--allow-user-interaction", "-d", "polkit.message",
                "Change SailJail grants for " + id + " to " +
                (draft.isEmpty() ? QString("none") : draft.join(", ")) + "?"});
            if (!auth.waitForFinished(60000) || auth.exitStatus() != QProcess::NormalExit)
                throw QString("Authorization service unavailable or timed out.");
            if (auth.exitCode() == 126 || auth.exitCode() == 127)
                throw QString("Polkit could not process the authorization request.");
            if (auth.exitCode() != 0 || !bus.interface()->isServiceRegistered(sender).value())
                throw QString("Authorization failed or was cancelled.");
            validate();
            systemCall("SetGrantedPermissions", {uid.value(), id, draft});
        } catch (const QString &reason) {
            sendErrorReply(QDBusError::AccessDenied, reason);
        }
    }
};

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    Editor editor;
    auto bus = QDBusConnection::systemBus();
    if (!bus.registerObject("/Editor", &editor, QDBusConnection::ExportAllSlots) ||
        !bus.registerService("org.sailjailmanager.Editor")) return 1;
    QTimer::singleShot(90000, &app, SLOT(quit()));
    return app.exec();
}
#include "editor.moc"
