#include "trash.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QUrl>
#include <unistd.h>

static QString plain(const QByteArray &text)  // a space and the like come as \040
{
    QByteArray out;
    for (int i = 0; i < text.size(); ++i) {
        bool ok = false;
        const int c = text[i] == '\\' ? text.mid(i + 1, 3).toInt(&ok, 8) : 0;
        out += ok ? char(c) : text[i];
        i += ok ? 3 : 0;
    }
    return QString::fromUtf8(out);
}

QList<Mount> mounts()
{
    QList<Mount> list;
    QFile table(qEnvironmentVariable("TUXFILES_MOUNTINFO", QStringLiteral("/proc/self/mountinfo")));  // the tests bring their own
    if (!table.open(QIODevice::ReadOnly))
        return list;
    static const QSet<QByteArray> network{"cifs", "smb3", "nfs", "nfs4", "fuse.sshfs", "fuse.rclone", "davfs", "fuse.davfs2", "afs", "ceph", "9p"};
    const auto lines = table.readAll().split('\n');
    for (const QByteArray &line : lines) {
        const int middle = line.indexOf(" - ");
        const auto first = line.left(middle).split(' '), last = line.mid(middle + 3).split(' ');
        if (middle < 0 || first.size() < 5 || last.size() < 2)
            continue;
        Mount m{plain(last[1]), plain(first[4]), QString::fromUtf8(last[0]), network.contains(last[0]), false};
        m.real = m.device.startsWith(QLatin1String("/dev/"));
        list.append(m);
    }
    return list;
}

QStringList Trash::folders()
{
    const QString home = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/Trash");
    QStringList list{home};
    const QString uid = QString::number(getuid());
    const auto all = mounts();
    for (const Mount &m : all) {
        if (!m.real)
            continue;
        const QString top = m.point == QLatin1String("/") ? QString() : m.point;
        for (const QString &one : {top + QStringLiteral("/.Trash/") + uid, top + QStringLiteral("/.Trash-") + uid}) {
            const QFileInfo f(one);
            if (f.isDir() && !f.isSymLink() && f.ownerId() == getuid() && !list.contains(one))
                list.append(one);
        }
    }
    list.erase(std::remove_if(list.begin(), list.end(), [](const QString &one) { return !QFileInfo(one + QStringLiteral("/files")).isDir(); }), list.end());
    return list;
}

Trash::Item Trash::item(const QString &path)
{
    const QFileInfo f(path);
    const QString trash = QFileInfo(f.path()).path();
    Item one{path, trash + QStringLiteral("/info/") + f.fileName() + QStringLiteral(".trashinfo"), QString(), QDateTime()};
    QFile note(one.info);
    if (note.open(QIODevice::ReadOnly)) {
        const auto lines = note.read(64 * 1024).split('\n');
        for (const QByteArray &line : lines) {
            if (line.startsWith("Path="))
                one.origin = QUrl::fromPercentEncoding(line.mid(5).trimmed());
            else if (line.startsWith("DeletionDate="))
                one.when = QDateTime::fromString(QString::fromLatin1(line.mid(13).trimmed()), Qt::ISODate);
        }
    }
    if (!one.origin.isEmpty() && !one.origin.startsWith(QLatin1Char('/'))) {  // in the other disks it is told from their top
        QString top = QFileInfo(trash).path();
        if (QFileInfo(trash).fileName() == QString::number(getuid()))
            top = QFileInfo(top).path();
        one.origin = QDir::cleanPath(top + QLatin1Char('/') + one.origin);
    }
    return one;
}

QList<Trash::Item> Trash::items()
{
    QList<Item> list;
    const auto all = folders();
    for (const QString &one : all) {
        const auto names = QDir(one + QStringLiteral("/files")).entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
        for (const QString &name : names)
            list.append(item(one + QStringLiteral("/files/") + name));
    }
    return list;
}

bool Trash::holds(const QString &path)
{
    const QString folder = QFileInfo(path).path();
    const auto all = folders();
    return std::any_of(all.begin(), all.end(), [&](const QString &one) { return folder == one + QStringLiteral("/files"); });
}

/** An older Qt writes a name with "%" as it is, and nobody can tell where it was from what is read back. */
void Trash::note(const QString &path, const QString &origin)
{
    const Item one = item(path);
    if (one.origin == origin || !holds(path))
        return;
    const QString trash = QFileInfo(QFileInfo(path).path()).path(), home = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/Trash");
    QString top = QFileInfo(trash).path();
    if (QFileInfo(trash).fileName() == QString::number(getuid()))
        top = QFileInfo(top).path();
    const QString where = trash != home && origin.startsWith(top + QLatin1Char('/')) ? origin.mid(top.size() + 1) : origin;
    QSaveFile file(one.info);
    if (file.open(QIODevice::WriteOnly)) {
        file.write("[Trash Info]\nPath=" + QUrl::toPercentEncoding(where, "/") + "\nDeletionDate=" + (one.when.isValid() ? one.when : QDateTime::currentDateTime()).toString(QStringLiteral("yyyy-MM-ddTHH:mm:ss")).toLatin1() + '\n');
        file.commit();
    }
}

void Trash::forget(const QString &path)
{
    if (holds(path) && !QFileInfo(path).isSymLink() && !QFileInfo::exists(path))
        QFile::remove(item(path).info);
}
