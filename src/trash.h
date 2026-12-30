#pragma once
#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

/** The trash of the system, as freedesktop.org describes it: the one of the home folder and the ones at the top of the other disks. */
namespace Trash {
struct Item { QString path, info, origin; QDateTime when; };
QStringList folders();                       // the ones that exist, each with files/ and info/
QList<Item> items();
Item item(const QString &path);              // of something inside files/
bool holds(const QString &path);             // path is a direct child of one of the files/ folders
void note(const QString &path, const QString &origin);  // where it was, when what is written there is not that
void forget(const QString &path);            // the note about something that is no longer there
}

/** The mounts, only from the text of the table: asking each one takes seconds when a server is slow. */
struct Mount { QString device, point, kind; bool network = false, real = false; };
QList<Mount> mounts();
