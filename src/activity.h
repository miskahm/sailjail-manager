#pragma once
#include <QtCore>

namespace History {
QString directory();
QVariantMap read(QString file);
bool write(QString file, const QVariantMap &data);
qint64 now();
int days(int n);
QVariantList prune(QVariantList rows, qint64 time, int retention, qint64 cleared);
QString streamKind(bool recording, const QVariantMap &stream, const QVariantList &sources);
QString locationSender(const QByteArray &line);
QString streamClient(const QVariantMap &stream);
}

class Activity : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap state READ state NOTIFY changed)
public:
    explicit Activity(bool demo = false);
    QVariantMap state() const { return data; }
    Q_INVOKABLE void enable(bool enabled);
    Q_INVOKABLE void retain(int days);
    Q_INVOKABLE void extend(bool enabled);
    Q_INVOKABLE void showCover(bool show);
    Q_INVOKABLE void clear();
    Q_INVOKABLE void retry();
signals:
    void changed();
private:
    void refresh();
    void update(QVariantMap settings);
    bool demo;
    QVariantMap data, settings;
    QFileSystemWatcher watcher;
    QTimer clock;
};
