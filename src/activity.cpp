#include "activity.h"
#include <QtDBus>

namespace History {
QString directory()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
            + "/org.sailjailmanager/Manager/activity";
}

qint64 now() { return QDateTime::currentMSecsSinceEpoch(); }

QVariantMap read(QString file)
{
    QFile f(directory() + "/" + file);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QJsonDocument::fromJson(f.readAll()).toVariant().toMap();
}

bool write(QString file, const QVariantMap &data)
{
    QDir dir(directory());
    if (!dir.mkpath(".")) return false;
    QFile::setPermissions(dir.path(), QFile::ReadOwner|QFile::WriteOwner|QFile::ExeOwner);
    QSaveFile f(dir.filePath(file));
    auto bytes = QJsonDocument::fromVariant(data).toJson(QJsonDocument::Compact);
    return f.open(QIODevice::WriteOnly) && f.setPermissions(QFile::ReadOwner|QFile::WriteOwner)
        && f.write(bytes) == bytes.size() && f.commit();
}

int days(int n) { return n == 1 || n == 7 ? n : 30; }

QVariantList prune(QVariantList rows, qint64 time, int retention, qint64 cleared)
{
    QVariantList result;
    const auto cutoff = qMax(cleared, time - days(retention)*86400000LL);
    for (const auto &row : rows) {
        auto event = row.toMap();
        if (event.value("end", event.value("start")).toLongLong() > cutoff) result.append(row);
        if (result.size() == 2000) break;
    }
    return result;
}

QString streamKind(bool recording, const QVariantMap &stream, const QVariantList &sources)
{
    if (!stream.contains("corked") || stream.value("corked").toBool() ||
        stream.value("mute").toBool()) return {};
    if (!recording) return "Audio";
    for (const auto &item : sources) {
        auto src = item.toMap();
        if (src.value("index").toInt() != stream.value("source", -1).toInt()) continue;
        auto props = src.value("properties").toMap();
        if (src.value("mute").toBool() || !src.value("monitor_source").toString().isEmpty() ||
            props.value("device.class") != "sound") return {};
        return "Microphone";
    }
    return {};
}

QString streamClient(const QVariantMap &stream)
{
    auto props = stream.value("properties").toMap();
    auto name = props.value("application.process.binary").toString();

    return name.simplified().left(80);
}

QString locationSender(const QByteArray &line)
{
    const auto fields = line.trimmed().split('\t');
    if (fields.size() != 8 || fields[0] != "mc" || !fields[3].startsWith(':')) return {};
    if ((fields[6] == "org.freedesktop.Geoclue.MasterClient" && fields[7] == "PositionStart") ||
        (fields[6] == "org.freedesktop.Geoclue.Position" && fields[7] == "GetPosition"))
        return QString::fromLatin1(fields[3]);
    return {};
}
}

static const QString service = "org.sailjailmanager.Activity";

Activity::Activity(bool sample) : demo(sample)
{
    if (!demo) {
        QDir().mkpath(History::directory());
        watcher.addPath(History::directory());
        connect(&watcher, &QFileSystemWatcher::directoryChanged, this, [this] { refresh(); });
        auto bus = new QDBusServiceWatcher(service, QDBusConnection::sessionBus(),
            QDBusServiceWatcher::WatchForOwnerChange, this);
        connect(bus, &QDBusServiceWatcher::serviceOwnerChanged, this, [this] { refresh(); });
    }
    connect(&clock, &QTimer::timeout, this, &Activity::refresh);
    clock.start(60000);
    refresh();
    if (settings.value("enabled").toBool()) retry();
}

void Activity::refresh()
{
    auto time = History::now();
    if (!demo) settings = History::read("settings.json");
    const bool enabled = settings.value("enabled").toBool();
    const int days = History::days(settings.value("days").toInt());
    auto bus = QDBusConnection::sessionBus().interface();
    const bool running = enabled && (demo || (bus && bus->isServiceRegistered(service).value()));
    QVariantMap log;
    if (demo) {
        if (enabled && !settings.contains("clear")) {
            QVariantList rows;
            for (auto kind : {"Camera", "Microphone", "Location", "Audio", "Internet", "Pictures"}) {
                if (!settings.value("extended").toBool() &&
                    (QString(kind) == "Camera" || QString(kind) == "Internet" || QString(kind) == "Pictures")) continue;
                auto start = time - rows.size()*3600000LL - 60000;
                QVariantMap row{{"app", "CameraApp"}, {"kind", kind}, {"start", start}};
                if (!rows.isEmpty()) row["end"] = start;
                rows.append(row);
            }
            log["rows"] = rows;
        }
    } else log = History::read("history.json");
    auto rows = History::prune(log.value("rows").toList(), time, days, settings.value("clear").toLongLong());
    if (!demo && !enabled && rows.size() != log.value("rows").toList().size()) {
        log["rows"] = rows;
        History::write("history.json", log);
    }
    std::stable_sort(rows.begin(), rows.end(), [running,time](const QVariant &a, const QVariant &b) {
        auto recent = [running,time](const QVariant &item) {
            auto row = item.toMap();
            return row.value("end", running ? QVariant(time) : row.value("start")).toLongLong();
        };
        return recent(a) > recent(b);
    });
    QVariantMap next{{"enabled",enabled}, {"running",running}, {"days",days}, {"rows", rows},
                     {"configured",settings.contains("enabled")},
                     {"extended",settings.value("extended",false)},
                     {"cover",settings.value("cover",true)},
                     {"now",time}, {"warning", running ? log.value("warning").toString() : QString()}};
    data = next;
    emit changed();
}

void Activity::retry()
{
    if (demo || !settings.value("enabled").toBool()) return;
    auto ping = QDBusMessage::createMethodCall(service,"/Activity","org.freedesktop.DBus.Peer","Ping");
    QDBusConnection::sessionBus().asyncCall(ping);
    QTimer::singleShot(1500, this, &Activity::refresh);
}

void Activity::update(QVariantMap next)
{
    if (!demo && !History::write("settings.json", next)) {
        data["warning"] = "Could not save monitoring settings";
        emit changed();
        return;
    }
    settings = next;
    refresh();
}

void Activity::enable(bool enabled)
{
    auto next = settings;
    next["enabled"] = enabled;
    update(next);
    if (enabled) retry();
}

void Activity::retain(int n)
{
    auto next = settings;
    next["days"] = History::days(n);
    update(next);
}

void Activity::clear()
{
    auto next = settings;
    next["clear"] = History::now();
    update(next);
}

void Activity::showCover(bool show)
{
    auto next = settings;
    next["cover"] = show;
    update(next);
}

void Activity::extend(bool enabled)
{
    auto next = settings;
    next["extended"] = enabled;
    update(next);
}
