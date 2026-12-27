#include "manager.h"
#include <QtDBus>
#include <QtConcurrent>
#include <unistd.h>
#include <grp.h>

bool authorizedGroup()
{
    auto group = getgrnam("privileged");
    if (!group || !getuid()) return false;
    int count = getgroups(0, nullptr);
    if (count < 0) return false;
    QVector<gid_t> groups(count);
    return getegid() == group->gr_gid ||
        (getgroups(count, groups.data()) == count && groups.contains(group->gr_gid));
}

QVariant systemCall(QString method, QVariantList args)
{
    const QString service = "org.sailfishos.sailjaild1";
    auto request = QDBusMessage::createMethodCall(service, "/org/sailfishos/sailjaild1",
                                                service, method);
    request.setArguments(args);
    auto reply = QDBusConnection::systemBus().call(request, QDBus::Block, 3000);
    if (reply.type() != QDBusMessage::ReplyMessage)
        throw method + ": " + reply.errorMessage();
    if (method == "SetGrantedPermissions" && reply.arguments().isEmpty()) return true;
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

static QVariantMap readApp(const Call &call, QString id)
{
    auto info = call("GetAppInfo", {id}).toMap();
    QString mode = info.value("Mode").toString();
    QVariantMap result{{"id", id}, {"mode", mode}, {"name", info.value("Name", id)}};
    if (mode == "Normal") {
        result["requested"] = permissions(info.value("Permissions"));
        result["granted"] = permissions(call("GetGrantedPermissions", {uint(getuid()), id}));
        result["draft"] = result["granted"];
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
    data["draft"] = data.take("undo");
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
                result["apps"] = permissions(backend("GetApplications", {}));
            } else {
                result = readApp(backend, id);
                if (save) {
                    if (result["requested"] != previous.value("requested") ||
                        result["granted"] != previous.value("granted")) {
                        result["message"] = "Permissions changed elsewhere. Review the new values.";
                    } else {
                        backend("SetGrantedPermissions", {uint(getuid()), id, previous.value("draft")});
                        result = readApp(backend, id);
                        const bool verified = result.value("granted") == previous.value("draft")
                            && result.value("requested") == previous.value("requested");
                        if (verified) result["undo"] = previous.value("granted");
                        result["message"] = verified
                            ? "Saved. Restart the affected app to use the new permissions."
                            : "The daemon returned different grants. Review the current values.";
                    }
                }
                result["editable"] = allow && result.value("mode") == "Normal";
            }
        } catch (const QString &error) {
            result.clear();
            result["error"] = error;
        }
        if (!id.isEmpty()) {
            result["id"] = id;
            result["apps"] = previous.value("apps");
        }
        result["busy"] = false;
        return result;
    }));
}
