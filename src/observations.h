#pragma once
#include <QtCore>

namespace Observations {
QString fileKind(const QByteArray &target, const QByteArray &home);
QByteArray connection(const QByteArray &line);
QSet<QString> inspect(uint pid, const QByteArray &home);
QMap<QString, QVariantMap> applications();
}
