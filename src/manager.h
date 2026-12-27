#pragma once
#include <QObject>
#include <QVariant>
#include <functional>

using Call = std::function<QVariant(QString, QVariantList)>;
QVariant systemCall(QString method, QVariantList args);
bool validEdit(QVariant requested, QVariant current, QStringList expected, QStringList draft);

class Manager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap state READ state NOTIFY changed)
public:
    Manager(Call call, bool writable);
    QVariantMap state() const { return data; }
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void open(QString id);
    Q_INVOKABLE void toggle(QString permission);
    Q_INVOKABLE void discard();
    Q_INVOKABLE void undo();
    Q_INVOKABLE void apply();
signals:
    void changed();
private:
    void run(QString id, bool save);
    Call call;
    QVariantMap data;
    bool writable;
};
