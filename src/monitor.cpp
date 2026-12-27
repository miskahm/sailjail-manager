#include "observations.h"
#include "activity.h"
#include <QtDBus>
#include <unistd.h>
#include <sys/stat.h>
#include <csignal>

static volatile sig_atomic_t stopping = 0;
static void stop(int) { stopping = 1; }

static QByteArray proc(uint pid, QString file)
{
    QFile f(QString("/proc/%1/").arg(pid) + file);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return f.read(16384);
}

// Resolve the desktop ID from the enclosing SailJail launch, including
// xdg-dbus-proxy senders. Never persist command lines or bus addresses.
static QString identity(uint pid, QString fallback)
{
    for (int i = 0; pid > 1 && i < 6; ++i) {
        const auto exe = QFileInfo(QString("/proc/%1/exe").arg(pid)).symLinkTarget();
        if (i == 0 && fallback.isEmpty() && !exe.endsWith("/xdg-dbus-proxy"))
            fallback = QFileInfo(exe).fileName();
        if (exe.endsWith("/firejail") || proc(pid,"comm").trimmed()=="firejail") {
            for (const auto &arg : proc(pid, "cmdline").split('\0')) {
                if (arg.startsWith("--whitelist=/usr/share/applications/") && arg.endsWith(".desktop"))
                    return QFileInfo(QString::fromUtf8(arg)).completeBaseName().left(100);
            }
        }
        auto stat = proc(pid, "stat");
        pid = stat.mid(stat.lastIndexOf(')')+2).split(' ').value(1).toUInt();
    }
    return fallback.isEmpty() ? QString("Unknown client") : fallback.left(100);
}

class Monitor : public QObject {
    QProcess pulse, geo;
    QTimer scan, retry, maintenance, sample;
    QFileSystemWatcher watch;
    QVariantList rows;
    QVariantMap settings;
    bool audioOK = false, geoOK = false;

    bool query(const QString &what, QVariantList &result)
    {
        QProcess command;
        command.start("/usr/bin/pactl", QStringList{"-f","json","list",what});
        if (!command.waitForFinished(2000) || command.exitCode() != 0) return false;
        auto doc = QJsonDocument::fromJson(command.readAllStandardOutput());
        if (!doc.isArray()) return false;
        result = doc.array().toVariantList();
        return true;
    }

    void publish()
    {
        const auto current = History::read("settings.json");
        if (!current.value("enabled").toBool()) {
            settings = current;
            finish();
            QCoreApplication::quit();
            return;
        }
        settings = current;
        rows = History::prune(rows, History::now(), settings.value("days").toInt(),
                              settings.value("clear").toLongLong());
        QStringList errors;
        if (!audioOK) errors << "Audio stream tracking unavailable";
        if (!geoOK) errors << "Location requests unavailable";
        QVariantMap data{{"rows",rows},{"warning",errors.join(". ")}};
        if (!History::write("history.json",data)) {
            qWarning() << "Unable to update activity history";
            QCoreApplication::exit(1);
        }
    }

    void finish()
    {
        for (auto &item : rows) {
            auto row = item.toMap();
            if (!row.contains("end")) {
                row["end"] = History::now();
                item = row;
            }
        }
        rows = History::prune(rows, History::now(), settings.value("days").toInt(),
                              settings.value("clear").toLongLong());
        History::write("history.json", {{"rows", rows}});
    }

    void streams()
    {
        QVariantList inputs, outputs, sources;
        audioOK = pulse.state() == QProcess::Running && query("sink-inputs", inputs)
                  && query("source-outputs", outputs) && (outputs.isEmpty() || query("sources",sources));
        QMap<QString, QVariantMap> active;
        if (audioOK) {
            for (bool recording : {false,true}) {
                for (const auto &item : recording ? outputs : inputs) {
                    const auto stream = item.toMap();
                    const auto kind = History::streamKind(recording, stream, sources);
                    if (kind.isEmpty()) continue;
                    auto app = History::streamClient(stream);
                    auto pid = stream.value("properties").toMap().value("application.process.id").toUInt();
                    // Sandbox PIDs may be namespace-local. Only follow a matching executable.
                    if (!app.isEmpty() && proc(pid,"comm").trimmed() == app.left(15).toUtf8())
                        app = identity(pid,app);
                    if (app.isEmpty()) app = "Unknown client";
                    auto key = kind + "/" + stream.value("index").toString();
                    active[key] = {{"app",app},{"kind",kind},{"stream",key}};
                }
            }
        }
        reconcile(active, false);
    }

    void processes()
    {
        if (settings.value("extended").toBool()) {
            if (!sample.isActive()) sample.start();
            reconcile(Observations::applications(), true);
        } else {
            sample.stop();
            reconcile({}, true);
        }
    }

    void reconcile(QMap<QString, QVariantMap> active, bool process)
    {
        bool changed = false;
        auto now = History::now();
        for (auto &item : rows) {
            auto row = item.toMap();
            if (row.contains("end")) continue;
            const auto key = row.value("stream").toString();
            if (key.startsWith("Process/") != process) continue;
            if (active.contains(key) && active.value(key).value("app") == row.value("app")) {
                active.remove(key);
            } else {
                changed = true;
                row["end"] = now;
                item = row;
            }
        }
        for (auto event : active) {
            event["start"] = now;
            rows.prepend(event);
        }
        if (changed || !active.isEmpty() || !process) publish();
    }

    void location()
    {
        while (geo.canReadLine()) {
            auto line = geo.readLine();
            if (line.startsWith("#") && !geoOK) { geoOK = true; publish(); }
            auto sender = History::locationSender(line);
            if (sender.isEmpty()) continue;
            auto pid = QDBusConnection::sessionBus().interface()->servicePid(sender);
            auto app = pid.isValid() ? identity(pid.value(),{}) : QString("Unknown client");
            auto now = History::now();
            // Count a burst of position requests once per minute per client.
            bool merged = false;
            for (int i = 0; i < rows.size(); ++i) {
                auto row = rows.at(i).toMap();
                if (row.value("kind") == "Location" && row.value("app") == app) {
                    if (now-row.value("end").toLongLong() < 60000) {
                        row["end"] = now;
                        rows.removeAt(i);
                        rows.prepend(row);
                        merged = true;
                    }
                    break;
                }
            }
            if (!merged) rows.prepend(QVariantMap{{"app",app},{"kind","Location"},{"start",now},{"end",now}});
            publish();
        }
    }

    void start()
    {
        if (pulse.state() == QProcess::NotRunning)
            pulse.start("/usr/bin/pactl", QStringList{"subscribe"});
        if (geo.state() == QProcess::NotRunning) {
            geo.start("/usr/bin/dbus-monitor", QStringList{"--session","--profile",
                "type='method_call',interface='org.freedesktop.Geoclue.MasterClient',member='PositionStart'",
                "type='method_call',interface='org.freedesktop.Geoclue.Position',member='GetPosition'"});
        }
        if (!audioOK) scan.start();
    }

public:
    Monitor()
    {
        settings = History::read("settings.json");
        rows = History::read("history.json").value("rows").toList();
        // An interrupted session has no known stop time.
        for (auto &item : rows) {
            auto row = item.toMap();
            if (!row.contains("end")) {
                row["end"] = row.value("start");
                item = row;
            }
        }
        watch.addPath(History::directory());
        connect(&watch,&QFileSystemWatcher::directoryChanged,this,[this] {
            auto next = History::read("settings.json");
            if (next != settings) {
                settings = next;
                publish();
                if (settings.value("enabled").toBool()) { scan.start(); processes(); }
            }
        });
        scan.setSingleShot(true);
        scan.setInterval(30);
        connect(&scan,&QTimer::timeout,this,&Monitor::streams);
        connect(&pulse,&QProcess::readyReadStandardOutput,this,[this] {
            while (pulse.canReadLine()) {
                auto line = pulse.readLine();
                if ((line.contains("sink-input") || line.contains("source-output") ||
                     line.contains("on source #")) && !scan.isActive()) scan.start();
            }
        });
        connect(&geo,&QProcess::readyReadStandardOutput,this,&Monitor::location);
        connect(&pulse,&QProcess::stateChanged,this,[this](QProcess::ProcessState state) {
            if (state == QProcess::NotRunning) { audioOK = false; scan.start(); }
        });
        connect(&geo,&QProcess::stateChanged,this,[this](QProcess::ProcessState state) {
            if (state == QProcess::NotRunning) { geoOK = false; publish(); }
        });
        connect(&retry,&QTimer::timeout,this,[this] {
            if (stopping) { finish(); QCoreApplication::quit(); }
            else start();
        });
        retry.start(15000);
        connect(&maintenance,&QTimer::timeout,this,&Monitor::streams);
        maintenance.start(3600000);
        sample.setInterval(4000);
        connect(&sample,&QTimer::timeout,this,&Monitor::processes);
        processes();
        start();
    }

    ~Monitor()
    {
        for (auto p : {&pulse,&geo}) {
            p->disconnect(this);
            p->terminate();
            p->waitForFinished(500);
        }
    }
};

int main(int argc, char **argv)
{
    QCoreApplication app(argc,argv);
    umask(0077);
    qputenv("LC_ALL","C");
    if (!getuid() || !History::read("settings.json").value("enabled").toBool()) return 0;
    auto bus = QDBusConnection::sessionBus();
    if (!bus.registerService("org.sailjailmanager.Activity")) return 0;
    signal(SIGTERM, stop);
    Monitor monitor;
    bus.registerObject("/Activity", &monitor);
    return app.exec();
}
