#pragma once
#include <QHash>
#include <QString>
#include <QStringList>
#include <QVariantList>

/** The programs of this computer, and which of them open a kind of file: what the .desktop files and mimeapps.list say, the same in every desktop. */
struct Program {
    QString id, name, exec, icon, about, path;
    QStringList types;
    bool terminal = false, shown = true;
};

namespace Programs {
QHash<QString, Program> all();
QStringList forType(const QString &type, const QHash<QString, Program> &all);  // ids: the usual one first
QString usual(const QString &type, const QHash<QString, Program> &all);
QList<QStringList> commands(const Program &program, const QStringList &files);  // what to run: one for all of them, or one for each
QStringList split(const QString &exec);
}
