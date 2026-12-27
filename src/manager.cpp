#include "manager.h"
#include <QtDBus>
#include <QtConcurrent>
#include <unistd.h>


bool validEdit(QVariant requested, QVariant current, QStringList expected, QStringList draft)
{
    if (requested.userType() != QMetaType::QStringList ||
        current.userType() != QMetaType::QStringList || draft.removeDuplicates()) return false;
    auto actual = current.toStringList();
    actual.sort();
    draft.sort();
    if (actual != expected || draft == actual) return false;
    auto unchanged = draft;
    for (const auto &name : requested.toStringList()) {
        unchanged.removeAll(name);
        actual.removeAll(name);
    }
    return actual == unchanged;
}

QVariant systemCall(QString method, QVariantList args)
{
    const QString service = "org.sailfishos.sailjaild1";
    auto request = QDBusMessage::createMethodCall(service, "/org/sailfishos/sailjaild1",
                                                service, method);
    if (method == "Apply")
        request = QDBusMessage::createMethodCall("org.sailjailmanager.Editor", "/Editor",
                                                "org.sailjailmanager.Editor", "Apply");
    request.setArguments(args);
    auto reply = QDBusConnection::systemBus().call(request, QDBus::Block, method == "Apply" ? 80000 : 3000);
    if (reply.type() != QDBusMessage::ReplyMessage)
        throw method + ": " + reply.errorMessage();
    if (reply.signature() == "i") return reply.arguments().first();
    if ((method == "SetGrantedPermissions" || method == "Apply") && reply.arguments().isEmpty()) return true;
    if (reply.signature() == "a{sv}") return qdbus_cast<QVariantMap>(reply.arguments().first());
    if (reply.signature() == "as") return reply.arguments().first();
    throw QString("Unexpected response from ") + method;
}

static QStringList permissions(QVariant value)
{
    if (value.userType() != QMetaType::QStringList)
        throw QString("Permission list unavailable");
    auto list = value.toStringList();
    list.removeDuplicates();
    list.sort();
    return list;
}

static QVariantMap readApp(const Call &call, QString id, bool summary = false)
{
    auto info = call("GetAppInfo", {id}).toMap();
    QString mode = info.value("Mode").toString();
    QVariantMap result{{"id", id}, {"mode", mode}, {"name", info.value("Name", id)}};
    result["binary"] = QFileInfo(info.value("Exec").toString().section(' ',0,0)).fileName();
    const auto icon = info.value("Icon").toString();
    if (QRegularExpression("^[a-zA-Z0-9._-]+$").match(icon).hasMatch()) {
        result["icon"] = "image://theme/" + icon;
        // Some launchers only ship sizes outside the Sailfish theme lookup.
        static const QDir base("/usr/share/icons/hicolor");
        static const auto sizes = base.entryList({"*x*"}, QDir::Dirs);
        QString fallback;
        int best = 0;
        for (const auto &size : sizes) {
            const auto path = base.filePath(size + "/apps/" + icon + ".png");
            const int pixels = size.section('x', 0, 0).toInt();
            if (pixels > best && QFileInfo::exists(path)) {
                best = pixels;
                fallback = path;
            }
        }
        if (!fallback.isEmpty() && !QFileInfo::exists(base.filePath("172x172/apps/" + icon + ".png")))
            result["icon"] = QUrl::fromLocalFile(fallback).toString();
    }
    if (mode == "Normal" || (mode == "Compatibility" && !summary)) {
        result["requested"] = permissions(info.value("Permissions"));
        result["granted"] = permissions(call("GetGrantedPermissions", {uint(getuid()), id}));
        if (summary) return result;
        result["draft"] = result["granted"];
        result["launchState"] = call("GetLaunchAllowed", {uint(getuid()), id}).toInt();
    }
    return result;
}

Manager::Manager(Call backend, bool canWrite) : call(backend), writable(canWrite)
{
    data["busy"] = false;
}

void Manager::refresh() { run({}, false); }
void Manager::open(QString id)
{
    if (data.value("apps").toStringList().contains(id)) run(id, false);
}

void Manager::toggle(QString p)
{
    if (data.value("busy").toBool() || !data.value("editable").toBool() ||
        !data.value("requested").toStringList().contains(p)) return;
    auto draft = data.value("draft").toStringList();
    if (!draft.removeAll(p)) draft.append(p);
    draft.sort();
    data["draft"] = draft;
    data["dirty"] = data["draft"] != data["granted"];
    data.remove("message");
    emit changed();
}

void Manager::discard()
{
    if (data.value("busy").toBool()) return;
    data["draft"] = data.value("granted");
    data["dirty"] = false;
    emit changed();
}

void Manager::undo()
{
    if (data.value("busy").toBool() || !data.contains("undo")) return;
    data["draft"] = data.value("undo");
    data["dirty"] = true;
    data.remove("message");
    emit changed();
}

void Manager::apply()
{
    if (data.value("dirty").toBool() && data.value("editable").toBool())
        run(data.value("id").toString(), true);
}

void Manager::run(QString id, bool save)
{
    if (data.value("busy").toBool()) return;
    data["busy"] = true;
    emit changed();
    auto watcher = new QFutureWatcher<QVariantMap>(this);
    connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher] {
        data = watcher->result();
        watcher->deleteLater();
        if (data.contains("error")) qWarning() << data.value("error").toString();
        else if (!data.contains("id")) qInfo() << "SailJail applications loaded" << data.value("apps").toStringList().size();
        emit changed();
    });
    const auto previous = data;
    const auto backend = call;
    const bool allow = writable;
    watcher->setFuture(QtConcurrent::run([=]() -> QVariantMap {
        QVariantMap result;
        try {
            if (id.isEmpty()) {
                const auto ids = permissions(backend("GetApplications", {}));
                QVariantList catalog;
                int unknown = 0;
                for (const auto &app : ids) {
                    try {
                        auto entry = readApp(backend, app, true);
                        if (!entry.contains("granted")) ++unknown;
                        catalog.append(entry);
                    } catch (const QString &) {
                        ++unknown;
                        catalog.append(QVariantMap{{"id", app}, {"name", app}, {"mode", "Unknown"}});
                    }
                }
                result["apps"] = ids;
                result["catalog"] = catalog;
                qInfo() << "Apps without grant data" << unknown;
            } else {
                result = readApp(backend, id);
                if (save) {
                    if (result["requested"] != previous.value("requested") ||
                        result["granted"] != previous.value("granted")) {
                        result["message"] = "Permissions changed elsewhere. Review the new values.";
                    } else {
                        backend("Apply", {id, previous.value("granted"), previous.value("draft")});
                        result = readApp(backend, id);
                        const bool verified = result.value("granted") == previous.value("draft")
                            && result.value("requested") == previous.value("requested");
                        if (verified) result["undo"] = previous.value("granted");
                        result["message"] = verified
                            ? "Saved. Fully quit and reopen the affected app."
                            : "The daemon returned different grants. Review the current values.";
                    }
                }
                result["editable"] = allow && result.value("mode") == "Normal"
                        && result.value("launchState").toInt() == 1;
            }
        } catch (const QString &error) {
            result.clear();
            result["error"] = error;
        }
        if (!id.isEmpty()) {
            result["id"] = id;
            result["apps"] = previous.value("apps");
            result["catalog"] = previous.value("catalog");
        }
        result["busy"] = false;
        return result;
    }));
}
