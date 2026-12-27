#include "observations.h"
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>

namespace Observations {
static QByteArray linkTarget(const QByteArray &path)
{
    char buffer[4096];
    auto length = readlink(path.constData(), buffer, sizeof buffer);
    return length < 0 ? QByteArray() : QByteArray(buffer, length);
}

QString fileKind(const QByteArray &target, const QByteArray &home)
{
    if (home.isEmpty() || !target.startsWith(home + '/')) return {};
    const auto path = target.mid(home.size()+1);
    const int slash = path.indexOf('/');
    if (slash < 1 || slash == path.size()-1) return {};
    const auto dir = path.left(slash);
    for (auto kind : {"Pictures","Documents","Downloads","Music","Videos"})
        if (dir == kind) return QString::fromLatin1(kind);
    return {};
}

// /proc/net/tcp and tcp6 use little-endian 32-bit words on Sailfish ARM.
QByteArray connection(const QByteArray &line)
{
    auto fields = line.simplified().split(' ');
    if (fields.size() < 10 || fields[3] != "01" || fields[9] == "0") return {};
    auto address = fields[2].split(':').first().toUpper();
    if (address.startsWith("0000000000000000FFFF0000")) address.remove(0,24);
    if ((address.size() != 8 && address.size() != 32) ||
        (address.size() == 8 && address.endsWith("7F")) ||
        address == "00000000000000000000000001000000") return {};
    return fields[9];
}

static bool connected(const QByteArray &base, const QSet<QByteArray> &sockets)
{
    for (auto table : {"net/tcp", "net/tcp6"}) {
        QFile f(base + table);
        if (!f.open(QIODevice::ReadOnly)) continue;
        // procfs files report zero length even when they have data.
        for (;;) {
            auto line = f.readLine();
            if (line.isEmpty()) break;
            if (sockets.contains(connection(line))) return true;
        }
    }
    return false;
}

QSet<QString> inspect(uint pid, const QByteArray &home)
{
    const auto base = QByteArray("/proc/") + QByteArray::number(pid) + '/';
    QSet<QString> result;
    QSet<QByteArray> sockets;
    int buffers = 0;
    DIR *dir = opendir((base+"fd").constData());
    if (!dir) return {};
    while (auto entry = readdir(dir)) {
        if (entry->d_name[0] == '.') continue;
        auto fd = base + "fd/" + entry->d_name;
        const auto target = linkTarget(fd);
        if (target.startsWith("socket:[") && target.endsWith(']')) {
            sockets.insert(target.mid(8, target.size()-9));
        } else if (target.startsWith("/dmabuf:") && target.contains("-halbuf:")) {
            ++buffers;
        } else {
            auto kind = fileKind(target,home);
            struct stat st;
            if (!kind.isEmpty() && !stat(fd.constData(), &st) && S_ISREG(st.st_mode))
                result.insert(kind);
        }
    }
    closedir(dir);
    // QtMultimedia's viewfinder has camera source tasks and multiple HAL buffers.
    // Generic display buffers and loading the camera library alone are insufficient.
    if (buffers >= 2) {
        for (auto tid : QDir(base+"task").entryList(QDir::Dirs|QDir::NoDotAndDotDot)) {
            QFile comm(base + "task/" + tid.toLatin1() + "/comm");
            if (comm.open(QIODevice::ReadOnly) && comm.readLine().startsWith("camera_source:")) {
                result.insert("Camera");
                break;
            }
        }
    }
    if (!sockets.isEmpty() && connected(base,sockets)) result.insert("Internet");
    return result;
}

QMap<QString, QVariantMap> applications()
{
    QMap<QString, QVariantMap> result;
    auto home = QFile::encodeName(QDir::homePath());
    // Limit inspection to the current user's direct SailJail app processes.
    // Do not attribute proxy, launcher or background service descriptors to apps.
    DIR *dir = opendir("/proc");
    if (!dir) return {};
    while (auto entry = readdir(dir)) {
        auto pid = QByteArray(entry->d_name).toUInt();
        if (!pid) continue;
        auto base = QByteArray("/proc/") + entry->d_name;
        struct stat st;
        if (stat(base.constData(), &st) || st.st_uid != getuid()) continue;
        QFile info(base+"/stat");
        if (!info.open(QIODevice::ReadOnly)) continue;
        auto statLine = info.readAll();
        auto parent = statLine.mid(statLine.lastIndexOf(')')+2).split(' ').value(1);
        auto launcher = QByteArray("/proc/") + parent;
        QFile comm(launcher+"/comm");
        if (!comm.open(QIODevice::ReadOnly) || comm.readLine().trimmed() != "firejail") continue;
        auto exe = linkTarget(base+"/exe");
        if (exe.isEmpty() || exe.endsWith("/firejail") || exe.endsWith("/xdg-dbus-proxy")) continue;
        QFile args(launcher+"/cmdline");
        if (!args.open(QIODevice::ReadOnly)) continue;
        for (auto arg : args.read(16384).split('\0')) {
            if (!arg.startsWith("--whitelist=/usr/share/applications/") || !arg.endsWith(".desktop")) continue;
            auto id = QFileInfo(QString::fromUtf8(arg)).completeBaseName().left(100);
            const auto kinds = inspect(pid,home);
            for (const auto &kind : kinds) {
                auto key = "Process/" + kind + "/" + id;
                result[key] = {{"app",id},{"kind",kind},{"stream",key}};
            }
            break;
        }
    }
    closedir(dir);
    return result;
}
}
