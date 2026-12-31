#include "folder.h"
#include "trash.h"
#include <QCollator>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QDir>
#include <QLocale>
#include <QMimeDatabase>
#include <QPointer>
#include <QStandardPaths>
#include <QStringMatcher>
#include <QThread>
#include <QThreadPool>
#include <cerrno>
#include <cstring>
#include <deque>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>

static QString iconOf(const QString &path)
{
    static const QHash<QString, QString> known = [] {
        QHash<QString, QString> k;
        const std::pair<QStandardPaths::StandardLocation, const char *> all[] = {{QStandardPaths::DesktopLocation, "user-desktop"}, {QStandardPaths::DocumentsLocation, "folder-documents"}, {QStandardPaths::DownloadLocation, "folder-download"}, {QStandardPaths::PicturesLocation, "folder-pictures"}, {QStandardPaths::MusicLocation, "folder-music"}, {QStandardPaths::MoviesLocation, "folder-videos"}, {QStandardPaths::HomeLocation, "user-home"}};
        for (const auto &[where, icon] : all)
            k.insert(QStandardPaths::writableLocation(where), QString::fromLatin1(icon));
        return k;
    }();
    return known.value(path, QStringLiteral("folder"));
}

static Entry entry(const QString &name, const QString &path, int at, const char *raw, QMimeDatabase &types, QHash<QString, QMimeType> &seen)
{
    Entry e;
    e.name = name;
    e.path = path;
    e.hidden = name.startsWith(QLatin1Char('.')) || name.endsWith(QLatin1Char('~'));
    struct stat s = {}, real = {};
    if (fstatat(at, raw, &s, AT_SYMLINK_NOFOLLOW) != 0)
        s.st_mode = S_IFREG;
    e.link = S_ISLNK(s.st_mode);
    if (e.link && fstatat(at, raw, &real, 0) == 0)
        s = real;
    e.dir = S_ISDIR(s.st_mode);
    e.size = e.dir ? 0 : s.st_size;
    e.when = qint64(s.st_mtim.tv_sec) * 1000 + s.st_mtim.tv_nsec / 1000000;
    if (e.dir) {
        e.icon = iconOf(path);
        e.kind = QStringLiteral("folder");
        return e;
    }
    // by the name only: opening every file of a big folder, or of a server, would take too long
    const int dot = name.lastIndexOf(QLatin1Char('.'));
    const QString end = dot > 0 ? name.mid(name.indexOf(QLatin1Char('.'), 1)).toLower() : name;
    auto type = seen.find(end);
    if (type == seen.end())
        type = seen.insert(end, types.mimeTypeForFile(name, QMimeDatabase::MatchExtension));
    e.icon = type->iconName() + QLatin1Char(',') + type->genericIconName();
    e.kind = type->comment();
    e.picture = type->name().startsWith(QLatin1String("image/")) && e.size < 40 * 1024 * 1024;
    return e;
}

QList<Entry> Folder::read(const QString &path, QString *error)
{
    QList<Entry> list;
    QMimeDatabase types;
    QHash<QString, QMimeType> seen;
    if (path == QLatin1String("trash:")) {
        const auto items = Trash::items();
        for (const Trash::Item &one : items) {
            Entry e = entry(QFileInfo(one.origin.isEmpty() ? one.path : one.origin).fileName(), one.path, AT_FDCWD, QFile::encodeName(one.path).constData(), types, seen);
            e.origin = one.origin;
            e.hidden = false;
            if (one.when.isValid())
                e.when = one.when.toMSecsSinceEpoch();
            list.append(e);
        }
        return list;
    }
    DIR *folder = opendir(QFile::encodeName(path).constData());
    if (!folder) {
        *error = QString::fromLocal8Bit(strerror(errno));
        return list;
    }
    const QString before = path.endsWith(QLatin1Char('/')) ? path : path + QLatin1Char('/');
    while (const dirent *one = readdir(folder)) {
        if (!strcmp(one->d_name, ".") || !strcmp(one->d_name, "..") || strstr(one->d_name, ".tuxfiles-part"))
            continue;
        const QString name = QFile::decodeName(one->d_name);
        list.append(entry(name, before + name, dirfd(folder), one->d_name, types, seen));
    }
    closedir(folder);
    return list;
}

Folder::Folder(QObject *parent) : QAbstractListModel(parent)
{
    m_soon.setSingleShot(true);
    m_soon.setInterval(120);
    connect(&m_soon, &QTimer::timeout, this, &Folder::refresh);
    connect(&m_watch, &QFileSystemWatcher::directoryChanged, this, [this] { if (!m_soon.isActive()) m_soon.start(); });
}

QHash<int, QByteArray> Folder::roleNames() const
{
    return {{Name, "name"}, {Path, "path"}, {Icon, "icon"}, {Size, "size"}, {When, "when"}, {Kind, "kind"}, {Dir, "dir"}, {Link, "link"}, {Hidden, "isHidden"}, {Picture, "picture"}, {Selected, "picked"}, {Origin, "origin"}};
}

QVariant Folder::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= m_shown.size())
        return {};
    const Entry &e = m_shown[index.row()];
    switch (role) {
    case Name: return e.name;
    case Path: return e.path;
    case Icon: return e.icon;
    case Size: return e.size;
    case When: return e.when;
    case Kind: return e.kind;
    case Dir: return e.dir;
    case Link: return e.link;
    case Hidden: return e.hidden;
    case Picture: return e.picture;
    case Selected: return m_selected.contains(e.path);
    case Origin: return e.origin;
    }
    return {};
}

QVariantMap Folder::at(int row) const
{
    QVariantMap map;
    if (row >= 0 && row < m_shown.size()) {
        const auto names = roleNames();
        for (auto i = names.begin(); i != names.end(); ++i)
            map.insert(QString::fromLatin1(i.value()), data(index(row), i.key()));
    }
    return map;
}

void Folder::setPath(const QString &given)
{
    const QString path = given == QLatin1String("trash:") ? given : QDir::cleanPath(given);
    if (path == m_path)
        return;
    m_path = path;
    if (!m_watch.directories().isEmpty())
        m_watch.removePaths(m_watch.directories());
    m_filter.clear();
    m_seek.clear();
    if (m_end)
        *m_end = true;
    beginResetModel();
    m_all.clear();
    m_shown.clear();
    m_selected.clear();
    endResetModel();
    m_current = m_anchor = -1;
    emit pathChanged();
    emit shownChanged();
    emit countChanged();
    emit currentChanged();
    emit selectionChanged();
    refresh();
}

void Folder::refresh()
{
    if (m_path.isEmpty())
        return;
    if (!m_seek.isEmpty())
        return search();
    const quint64 turn = ++m_turn;
    m_reading = true;
    emit readingChanged();
    QPointer<Folder> me(this);
    const QString path = m_path;
    QThreadPool::globalInstance()->start([me, path, turn] {
        QString error;
        QList<Entry> list = read(path, &error);
        const QStringList watched = path == QLatin1String("trash:") ? [] { QStringList w = Trash::folders(); for (QString &one : w) one += QStringLiteral("/files"); return w; }() : QStringList{path};
        QMetaObject::invokeMethod(qApp, [me, list = std::move(list), error, turn, watched]() mutable {
            if (!me || me->m_turn != turn)  // another folder was asked for meanwhile
                return;
            const bool fresh = me->m_all.isEmpty();
            me->m_all = std::move(list);
            me->m_error = error;
            me->m_reading = false;
            const auto had = me->m_watch.directories();
            for (const QString &one : watched)
                if (!had.contains(one) && error.isEmpty())
                    me->m_watch.addPath(one);
            me->show(fresh);
            emit me->readingChanged();
        });
    });
}

/** Whether the text is in the file. Only in what is text, and not in the huge ones. */
static bool holds(const QString &path, const QStringMatcher &what)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly) || f.size() > 8 << 20)
        return false;
    const QByteArray start = f.peek(1024);
    return !start.contains('\0') && what.indexIn(QString::fromUtf8(f.readAll())) >= 0;
}

void Folder::look(const QString &text, bool within)
{
    const QString what = text.trimmed();
    if (what == m_seek && within == m_within)
        return;
    const bool ended = what.isEmpty();
    m_seek = what;
    m_within = within;
    m_filter.clear();
    if (m_end)
        *m_end = true;
    if (!m_watch.directories().isEmpty())
        m_watch.removePaths(m_watch.directories());
    beginResetModel();
    m_all.clear();
    m_shown.clear();
    m_selected.clear();
    endResetModel();
    m_current = m_anchor = -1;
    emit shownChanged();
    emit countChanged();
    emit currentChanged();
    emit selectionChanged();
    ended ? refresh() : search();
}

/** It goes down all the folders, and what it finds is shown as it comes. Links are not followed, or it might never end. */
void Folder::search()
{
    if (m_end)
        *m_end = true;
    const auto end = m_end = std::make_shared<std::atomic<bool>>(false);
    const quint64 turn = ++m_turn;
    m_reading = true;
    m_error.clear();
    emit readingChanged();
    QPointer<Folder> me(this);
    auto *thread = QThread::create([me, end, turn, base = m_path, text = m_seek, within = m_within, hidden = m_hidden] {
        const QStringMatcher what(text, Qt::CaseInsensitive);
        QMimeDatabase types;
        QHash<QString, QMimeType> seen;
        QList<Entry> found;
        QElapsedTimer since;
        since.start();
        int all = 0;
        const auto tell = [&](bool last) {
            QMetaObject::invokeMethod(qApp, [me, turn, last, list = found] {
                if (!me || me->m_turn != turn)
                    return;
                me->m_all = list;
                me->m_reading = !last;
                me->show(me->m_shown.isEmpty());
                emit me->readingChanged();
            });
            since.restart();
        };
        std::deque<QString> folders{base};  // the nearest ones first
        while (!folders.empty() && !*end && all < MOST) {
            const QString folder = folders.front(), before = folder.endsWith(QLatin1Char('/')) ? folder : folder + QLatin1Char('/');
            folders.pop_front();
            if (folder == QLatin1String("/proc") || folder == QLatin1String("/sys") || folder == QLatin1String("/dev"))
                continue;
            DIR *dir = opendir(QFile::encodeName(folder).constData());
            if (!dir)
                continue;
            while (const dirent *one = readdir(dir)) {
                if (*end || all >= MOST)
                    break;
                if (!strcmp(one->d_name, ".") || !strcmp(one->d_name, "..") || strstr(one->d_name, ".tuxfiles-part") || (!hidden && one->d_name[0] == '.'))
                    continue;
                const QString name = QFile::decodeName(one->d_name), path = before + name;
                struct stat s = {};
                if (one->d_type == DT_DIR || (one->d_type == DT_UNKNOWN && fstatat(dirfd(dir), one->d_name, &s, AT_SYMLINK_NOFOLLOW) == 0 && S_ISDIR(s.st_mode)))
                    folders.push_back(path);
                const bool file = one->d_type == DT_REG || S_ISREG(s.st_mode);
                if (what.indexIn(name) >= 0 || (within && file && holds(path, what))) {
                    Entry e = entry(name, path, dirfd(dir), one->d_name, types, seen);
                    e.origin = folder == base ? QStringLiteral(".") : folder.mid(base.endsWith(QLatin1Char('/')) ? base.size() : base.size() + 1);
                    found.append(e);
                    ++all;
                }
                if (since.elapsed() > 250 && !found.isEmpty())
                    tell(false);
            }
            closedir(dir);
        }
        if (!*end)
            tell(true);
    });
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start(QThread::LowPriority);
}

void Folder::setFilter(const QString &text) { if (text != m_filter) { m_filter = text; show(true); emit shownChanged(); } }
void Folder::setSort(const QString &sort) { if (sort != m_sort) { m_sort = sort; show(true); emit shownChanged(); } }
void Folder::setDown(bool down) { if (down != m_down) { m_down = down; show(true); emit shownChanged(); } }
void Folder::setHidden(bool hidden) { if (hidden != m_hidden) { m_hidden = hidden; m_seek.isEmpty() ? show(true) : search(); emit shownChanged(); } }

/** From all there is to what is shown. When only a few things changed, only those move: the list stays where it was scrolled to. */
void Folder::show(bool fresh)
{
    QList<Entry> next;
    for (const Entry &e : std::as_const(m_all))
        if ((m_hidden || !e.hidden) && (m_filter.isEmpty() || e.name.contains(m_filter, Qt::CaseInsensitive)))
            next.append(e);
    const QLocale here;
    QCollator order(here.language() == QLocale::C ? QLocale(QLocale::English) : here);  // without a language it does not know that 2 comes before 10
    order.setNumericMode(true);
    order.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(next.begin(), next.end(), [&](const Entry &a, const Entry &b) {
        if (a.dir != b.dir)
            return a.dir;
        int c = 0;
        if (m_sort == QLatin1String("size"))
            c = a.size < b.size ? -1 : a.size > b.size;
        else if (m_sort == QLatin1String("when"))
            c = a.when < b.when ? -1 : a.when > b.when;
        else if (m_sort == QLatin1String("kind"))
            c = order.compare(a.kind, b.kind);
        if (!c && (c = order.compare(a.name, b.name)) == 0)
            c = a.path.compare(b.path);
        return m_down ? c > 0 : c < 0;
    });
    const QString was = m_current >= 0 && m_current < m_shown.size() ? m_shown[m_current].path : QString();
    QHash<QString, int> now;
    for (int i = 0; i < next.size(); ++i)
        now.insert(next[i].path, i);
    int gone = 0;
    for (const Entry &e : std::as_const(m_shown))
        gone += !now.contains(e.path);
    const int come = int(next.size() - (m_shown.size() - gone));
    if (!fresh && gone + come < 200) {
        for (int i = int(m_shown.size()) - 1; i >= 0; --i)
            if (!now.contains(m_shown[i].path)) {
                beginRemoveRows({}, i, i);
                m_shown.removeAt(i);
                endRemoveRows();
            }
        for (int i = 0; i < next.size(); ++i) {
            if (i < m_shown.size() && m_shown[i].path == next[i].path) {
                if (!m_shown[i].same(next[i])) {
                    m_shown[i] = next[i];
                    emit dataChanged(index(i), index(i));
                }
                continue;
            }
            int from = -1;
            for (int j = i + 1; j < m_shown.size() && from < 0; ++j)
                if (m_shown[j].path == next[i].path)
                    from = j;
            if (from < 0) {
                beginInsertRows({}, i, i);
                m_shown.insert(i, next[i]);
                endInsertRows();
            } else {
                beginMoveRows({}, from, from, {}, i);
                m_shown.move(from, i);
                m_shown[i] = next[i];
                endMoveRows();
                emit dataChanged(index(i), index(i));
            }
        }
    } else {
        beginResetModel();
        m_shown = next;
        endResetModel();
    }
    for (auto i = m_selected.begin(); i != m_selected.end();)
        i = now.contains(*i) ? std::next(i) : m_selected.erase(i);
    m_current = now.value(was, -1);
    m_anchor = m_current;
    QSet<QString> found;
    for (const QString &one : std::as_const(m_awaited))
        if (now.contains(one))
            found.insert(one);
    if (!found.isEmpty()) {
        m_awaited.clear();
        m_selected = found;
        m_current = m_anchor = now.value(*found.begin());
    }
    marked();
    emit countChanged();
    emit currentChanged();
}

void Folder::marked()
{
    if (!m_shown.isEmpty())
        emit dataChanged(index(0), index(int(m_shown.size()) - 1), {Selected});
    emit selectionChanged();
}

void Folder::pick(int row, bool toggle, bool range)
{
    if (row < 0 || row >= m_shown.size())
        return pickNone();
    const QString path = m_shown[row].path;
    if (range && m_anchor >= 0) {
        if (!toggle)
            m_selected.clear();
        for (int i = qMin(row, m_anchor); i <= qMax(row, m_anchor) && i < m_shown.size(); ++i)
            m_selected.insert(m_shown[i].path);
    } else {
        if (toggle && m_selected.remove(path)) {
        } else {
            if (!toggle)
                m_selected.clear();
            m_selected.insert(path);
        }
        m_anchor = row;
    }
    m_current = row;
    marked();
    emit currentChanged();
}

void Folder::pickRows(const QList<int> &rows, bool more)
{
    if (!more)
        m_selected.clear();
    for (int row : rows)
        if (row >= 0 && row < m_shown.size())
            m_selected.insert(m_shown[row].path);
    if (!rows.isEmpty())
        m_current = m_anchor = rows.last();
    marked();
}

void Folder::pickAll() { for (const Entry &e : std::as_const(m_shown)) m_selected.insert(e.path); marked(); }
void Folder::pickNone() { m_selected.clear(); marked(); }
void Folder::pickOther() { QSet<QString> other; for (const Entry &e : std::as_const(m_shown)) if (!m_selected.contains(e.path)) other.insert(e.path); m_selected = other; marked(); }

void Folder::pickPaths(const QStringList &paths)
{
    m_awaited = QSet<QString>(paths.begin(), paths.end());
    QList<int> rows;
    for (int i = 0; i < m_shown.size(); ++i)
        if (m_awaited.contains(m_shown[i].path))
            rows.append(i);
    if (rows.isEmpty())
        return;
    if (rows.size() == m_awaited.size())
        m_awaited.clear();
    pickRows(rows, false);
    emit currentChanged();
}

QStringList Folder::paths() const
{
    QStringList list;
    for (const Entry &e : m_shown)
        if (m_selected.contains(e.path))
            list.append(e.path);
    return list;
}

qint64 Folder::selectedSize() const
{
    qint64 sum = 0;
    for (const Entry &e : m_shown)
        if (m_selected.contains(e.path))
            sum += e.size;
    return sum;
}

int Folder::find(const QString &start, int from) const
{
    for (int i = 0; i < m_shown.size(); ++i) {
        const int row = int((from + i) % m_shown.size());
        if (row >= 0 && m_shown[row].name.startsWith(start, Qt::CaseInsensitive))
            return row;
    }
    return -1;
}
