#include "work.h"
#include "trash.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <cerrno>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <linux/fs.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/xattr.h>
#include <unistd.h>

static QByteArray raw(const QString &path) { return QFile::encodeName(path); }
static bool there(const QString &path) { struct stat s; return lstat(raw(path).constData(), &s) == 0; }
static QString in(const QString &folder, const QString &name) { return folder.endsWith(QLatin1Char('/')) ? folder + name : folder + QLatin1Char('/') + name; }
static QString nameOf(const QString &path) { return path.section(QLatin1Char('/'), -1); }
static QString folderOf(const QString &path) { const QString f = path.section(QLatin1Char('/'), 0, -2); return f.isEmpty() ? QStringLiteral("/") : f; }

/** Renames, and never over something: 0, or the reason. Not every disk knows how to do it in one step; there it is looked at first. */
static int slide(const QString &from, const QString &to)
{
    if (renameat2(AT_FDCWD, raw(from).constData(), AT_FDCWD, raw(to).constData(), RENAME_NOREPLACE) == 0)
        return 0;
    if (errno != EINVAL && errno != ENOSYS && errno != ENOTSUP)
        return errno;
    if (there(to))
        return EEXIST;
    return ::rename(raw(from).constData(), raw(to).constData()) == 0 ? 0 : errno;
}

static QStringList inside(const QString &folder, int *why)
{
    QStringList names;
    DIR *d = opendir(raw(folder).constData());
    if (!d) {
        *why = errno;
        return names;
    }
    errno = 0;
    while (const dirent *one = readdir(d)) {
        if (strcmp(one->d_name, ".") && strcmp(one->d_name, ".."))
            names.append(QFile::decodeName(one->d_name));
        errno = 0;
    }
    *why = errno;
    closedir(d);
    return names;
}

Work::Work(QObject *parent) : QThread(parent)
{
    m_tick.setInterval(120);
    connect(&m_tick, &QTimer::timeout, this, [this] {
        const qint64 now = m_made, took = m_clock.isValid() ? m_clock.elapsed() : 0;
        if (took >= 480) {
            const qint64 fresh = qMax<qint64>(0, now - m_before) * 1000 / took;
            m_speed = m_speed ? (m_speed * 2 + fresh) / 3 : fresh;
            m_before = now;
            m_clock.restart();
        }
        emit changed();
    });
    connect(this, &Work::changed, this, [this] {
        if (m_busy && !m_tick.isActive()) {
            m_speed = 0;
            m_before = 0;
            m_clock.start();
            m_tick.start();
        } else if (!m_busy) {
            m_tick.stop();
        }
    });
    start();
}

Work::~Work()
{
    {
        QMutexLocker lock(&m_lock);
        m_quit = m_stop = true;
        m_paused = false;
        m_wake.wakeAll();
    }
    QThread::wait();
}

void Work::add(const Task &task)
{
    if (task.from.isEmpty() && task.pairs.isEmpty())
        return;
    QMutexLocker lock(&m_lock);
    m_tasks.push_back(task);
    m_busy = true;
    m_wake.wakeAll();
    lock.unlock();
    emit changed();
}

void Work::setPaused(bool on)
{
    {
        QMutexLocker lock(&m_lock);
        m_paused = on;
        m_wake.wakeAll();
    }
    emit changed();
}

void Work::stop()
{
    QMutexLocker lock(&m_lock);
    m_stop = m_busy.load();
    m_paused = false;
    m_wake.wakeAll();
}

void Work::answer(const QString &what, bool all)
{
    QMutexLocker lock(&m_lock);
    m_answer = what;
    m_all = all;
    m_wake.wakeAll();
}

QString Work::doing() const
{
    QMutexLocker lock(&m_lock);
    static const char *names[] = {"copy", "move", "trash", "erase", "restore", "move"};
    return QString::fromLatin1(names[m_kind]);
}
QString Work::file() const { QMutexLocker lock(&m_lock); return m_file; }
int Work::waiting() const { QMutexLocker lock(&m_lock); return int(m_tasks.size()); }
double Work::part() const { return m_total > 0 ? qMin(1., double(m_made) / m_total) : m_items > 0 ? qMin(1., double(m_itemsMade) / m_items) : 0; }
qint64 Work::left() const { return m_speed > 0 && m_total > m_made ? (m_total - m_made) / m_speed : -1; }

void Work::run()
{
    for (;;) {
        Task task;
        {
            QMutexLocker lock(&m_lock);
            while (m_tasks.empty() && !m_quit) {
                m_busy = false;
                emit changed();
                m_wake.wait(&m_lock);
            }
            if (m_quit)
                return;
            task = m_tasks.front();
            m_tasks.pop_front();
            m_kind = task.kind;
            m_file.clear();
            m_busy = true;
            m_stop = false;
        }
        m_total = m_made = m_items = m_itemsMade = 0;
        m_same = false;
        m_now = {};
        m_errors.clear();
        m_places.clear();
        emit changed();
        perform(task);
        static const char *names[] = {"copy", "move", "trash", "erase", "restore", "undo"};
        if (!task.undoing && (!m_now.moved.isEmpty() || !m_now.made.isEmpty())) {
            m_now.name = QString::fromLatin1(names[task.kind]);
            const Done done = m_now;
            QMetaObject::invokeMethod(this, [this, done] { remember(done); });
        }
        if (task.kind == Task::Erase)  // what left the trash for good can no longer be brought back
            QMetaObject::invokeMethod(this, [this] {
                for (Done &one : m_done)
                    if (one.name == QLatin1String("trash"))
                        one.moved.removeIf([](const std::pair<QString, QString> &p) { return !there(p.second); });
                m_done.removeIf([](const Done &one) { return one.moved.isEmpty() && one.made.isEmpty(); });
                emit undoChanged();
            });
        emit finished(QString::fromLatin1(task.undoing ? "undo" : names[task.kind]), m_places, m_errors);
    }
}

void Work::remember(const Done &done)
{
    m_done.append(done);
    if (m_done.size() > 50)
        m_done.removeFirst();
    emit undoChanged();
}

bool Work::wait()
{
    if (m_paused) {
        QMutexLocker lock(&m_lock);
        while (m_paused && !m_stop)
            m_wake.wait(&m_lock);
    }
    return !m_stop;
}

void Work::note(const QString &name) { QMutexLocker lock(&m_lock); m_file = name; }
void Work::fail(const QString &path, const QString &why) { m_errors.append(path + QStringLiteral("\n") + why); }
void Work::fail(const QString &path, int why) { fail(path, QString::fromLocal8Bit(strerror(why))); }

Work::Say Work::ask(const QString &from, const QString &to)
{
    if (m_same)
        return m_always;
    const QFileInfo a(from), b(to);
    const QVariantMap what{{"name", nameOf(to)}, {"folder", folderOf(to)}, {"from", from}, {"to", to}, {"fromSize", a.size()}, {"toSize", b.size()}, {"fromWhen", a.lastModified().toMSecsSinceEpoch()}, {"toWhen", b.lastModified().toMSecsSinceEpoch()}, {"dir", b.isDir()}};
    QMutexLocker lock(&m_lock);
    m_answer.clear();
    emit asked(what);
    while (m_answer.isEmpty() && !m_stop)
        m_wake.wait(&m_lock);
    if (m_stop || m_answer == QLatin1String("stop")) {
        m_stop = true;
        return Say::Stop;
    }
    const Say say = m_answer == QLatin1String("replace") ? Say::Replace : m_answer == QLatin1String("both") ? Say::Both : Say::Skip;
    if (m_all) {
        m_same = true;
        m_always = say;
    }
    return say;
}

QString Work::freeName(const QString &path)
{
    if (!there(path))
        return path;
    const QString folder = folderOf(path), name = nameOf(path);
    int dot = QFileInfo(path).isDir() ? -1 : int(name.lastIndexOf(QLatin1Char('.')));
    if (dot > 4 && name.mid(dot - 4, 4) == QLatin1String(".tar"))
        dot -= 4;
    QString start = dot > 0 ? name.left(dot) : name;
    const QString end = dot > 0 ? name.mid(dot) : QString();
    int n = 2;
    if (start.endsWith(QLatin1Char(')')) && start.lastIndexOf(QLatin1String(" (")) > 0) {  // "photo (2)" becomes "photo (3)"
        const int at = int(start.lastIndexOf(QLatin1String(" (")));
        bool ok = false;
        const int was = start.mid(at + 2, start.size() - at - 3).toInt(&ok);
        if (ok && was > 0 && was < 100000) {
            n = was + 1;
            start = start.left(at);
        }
    }
    QString found;
    do
        found = in(folder, QStringLiteral("%1 (%2)%3").arg(start).arg(n++).arg(end));
    while (there(found));
    return found;
}

QString Work::toBin(const QString &path)
{
    QFile file(path);
    if (!file.moveToTrash())
        return QString();
    Trash::note(file.fileName(), path);
    return file.fileName();
}

void Work::count(const QString &path, dev_t device)
{
    struct stat s;
    if (m_stop || lstat(raw(path).constData(), &s) != 0)
        return;
    m_items++;
    if (S_ISREG(s.st_mode))
        m_total += s.st_size;
    if (S_ISDIR(s.st_mode) && (!device || s.st_dev == device)) {
        int why = 0;
        const auto names = inside(path, &why);
        for (const QString &name : names)
            count(in(path, name), s.st_dev);
    }
}

void Work::perform(const Task &task)
{
    if (task.kind == Task::Put) {
        for (const auto &[from, to] : task.pairs) {
            if (!wait())
                return;
            QDir().mkpath(folderOf(to));
            if (place(from, to, true, false))
                m_places.append(to);
        }
        return;
    }
    if (task.kind == Task::Copy || task.kind == Task::Move) {
        struct stat s, d;
        if (stat(raw(task.to).constData(), &d) != 0 || !S_ISDIR(d.st_mode))
            return fail(task.to, ENOTDIR);
        for (const QString &one : task.from)
            if (lstat(raw(one).constData(), &s) == 0 && (task.kind == Task::Copy || s.st_dev != d.st_dev))
                count(one, 0);
    } else {
        m_items = task.from.size();
    }
    const QString target = QFileInfo(task.to).canonicalFilePath();
    for (const QString &from : task.from) {
        if (!wait())
            return;
        note(nameOf(from));
        struct stat s;
        if (lstat(raw(from).constData(), &s) != 0) {
            fail(from, errno);
            continue;
        }
        switch (task.kind) {
        case Task::Copy:
        case Task::Move: {
            const QString real = S_ISDIR(s.st_mode) ? QFileInfo(from).canonicalFilePath() : QString();
            if (!real.isEmpty() && (target == real || target.startsWith(real + QLatin1Char('/')))) {
                fail(from, QStringLiteral("@inside"));
                break;
            }
            const bool here = QFileInfo(folderOf(from)).canonicalFilePath() == target;
            if (here && task.kind == Task::Move)
                break;  // it is there already
            const QString to = in(task.to, nameOf(from));
            place(from, here ? freeName(to) : to, task.kind == Task::Move, true);
            break;
        }
        case Task::Bin: {
            const QString now = toBin(from);
            if (now.isEmpty() && there(from))
                fail(from, QStringLiteral("@notrash"));
            else if (!now.isEmpty())
                m_now.moved.append({from, now});
            m_itemsMade++;
            break;
        }
        case Task::Erase:
            if (eraseTree(from, s.st_dev))
                Trash::forget(from);
            m_itemsMade++;
            break;
        case Task::Restore: {
            const Trash::Item one = Trash::item(from);
            if (!Trash::holds(from) || one.origin.isEmpty()) {
                fail(from, QStringLiteral("@noorigin"));
                break;
            }
            QDir().mkpath(folderOf(one.origin));
            if (place(from, one.origin, true, true))
                Trash::forget(from);
            m_itemsMade++;
            break;
        }
        default:
            break;
        }
    }
}

/** One thing to its exact place. Two folders of the same name become one; for anything else that is there, it is asked. */
bool Work::place(const QString &from, QString to, bool move, bool mayAsk)
{
    if (!wait())
        return false;
    struct stat a, b;
    if (lstat(raw(from).constData(), &a) != 0) {
        fail(from, errno);
        return false;
    }
    bool replace = false;
    if (lstat(raw(to).constData(), &b) == 0) {
        if (a.st_dev == b.st_dev && a.st_ino == b.st_ino) {  // the very same file, under another name of its folder
            fail(from, QStringLiteral("@same"));
            return false;
        }
        if (!mayAsk) {
            fail(to, EEXIST);
            return false;
        }
        if (S_ISDIR(a.st_mode) && S_ISDIR(b.st_mode)) {
            int why = 0;
            const auto names = inside(from, &why);
            if (why)
                fail(from, why);
            bool all = !why;
            for (const QString &name : names)
                all = place(in(from, name), in(to, name), move, true) && all;
            if (move && all)
                all = ::rmdir(raw(from).constData()) == 0;
            m_itemsMade++;
            return all;
        }
        switch (ask(from, to)) {
        case Say::Stop:
            return false;
        case Say::Skip: {
            const qint64 made = m_total ? a.st_size : 0;
            m_made += S_ISREG(a.st_mode) ? made : 0;
            return false;
        }
        case Say::Both:
            to = freeName(to);
            break;
        case Say::Replace:
            replace = true;
            break;
        }
    }
    // what is replaced goes to the trash only when the new one is whole, next to it
    const QString part = in(folderOf(to), QStringLiteral(".%1.tuxfiles-part").arg(QString::number(QDateTime::currentMSecsSinceEpoch(), 36) + QString::number(m_itemsMade)));
    const auto settle = [&](const QString &ready) {
        if (replace) {
            const QString old = toBin(to);
            if (!old.isEmpty())
                m_now.moved.prepend({to, old});  // undone last: its place has to be free first
            else if (there(to))
                return QStringLiteral("@notrash");
        }
        const int why = slide(ready, to);
        return why ? QString::fromLocal8Bit(strerror(why)) : QString();
    };
    if (move && !replace) {
        const int why = slide(from, to);
        if (why == 0) {
            m_now.moved.append({from, to});
            m_places.append(to);
            return true;
        }
        if (why != EXDEV) {
            fail(from, why);
            return false;
        }
    } else if (move) {
        struct stat home;
        if (stat(raw(folderOf(to)).constData(), &home) == 0 && home.st_dev == a.st_dev) {
            const QString why = settle(from);
            if (!why.isEmpty()) {
                fail(from, why);
                return false;
            }
            m_now.moved.append({from, to});
            m_places.append(to);
            return true;
        }
    }
    const int before = int(m_errors.size());
    const bool whole = copyTree(from, part, move);
    if (!there(part))
        return false;
    if (m_stop || (!whole && !S_ISDIR(a.st_mode))) {  // half of something is nothing
        struct stat p;
        if (lstat(raw(part).constData(), &p) == 0)
            eraseTree(part, p.st_dev);
        return false;
    }
    if (move && whole) {  // on the disk for sure, and not only on its way there, before the old one goes
        const int d = ::open(raw(folderOf(to)).constData(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
        const bool sure = d >= 0 && (syncfs(d) == 0 || errno == ENOSYS || errno == EINVAL);
        const int why = errno;
        if (d >= 0)
            ::close(d);
        if (!sure) {
            fail(to, why);
            struct stat p;
            if (lstat(raw(part).constData(), &p) == 0)
                eraseTree(part, p.st_dev);
            return false;
        }
    }
    const QString why = settle(part);
    if (!why.isEmpty()) {
        fail(to, why);
        struct stat p;
        if (lstat(raw(part).constData(), &p) == 0)
            eraseTree(part, p.st_dev);
        return false;
    }
    m_places.append(to);
    if (move && whole && m_errors.size() == before) {  // the old one goes only now, that the new one is whole in its place
        if (eraseTree(from, a.st_dev))
            m_now.moved.append({from, to});
        return m_errors.size() == before;
    }
    m_now.made.append(to);
    return whole;
}

bool Work::copyTree(const QString &from, const QString &to, bool move)
{
    if (!wait())
        return false;
    struct stat s;
    if (lstat(raw(from).constData(), &s) != 0) {
        fail(from, errno);
        return false;
    }
    note(nameOf(from));
    bool all = true;
    if (S_ISDIR(s.st_mode)) {
        if (::mkdir(raw(to).constData(), 0700) != 0) {
            fail(to, errno);
            return false;
        }
        int why = 0;
        const auto names = inside(from, &why);
        if (why) {
            fail(from, why);
            all = false;
        }
        for (const QString &name : names) {
            if (m_stop)
                return false;
            all = copyTree(in(from, name), in(to, name), move) && all;
        }
        ::chmod(raw(to).constData(), s.st_mode & 07777);
    } else if (S_ISLNK(s.st_mode)) {
        QByteArray target(PATH_MAX, 0);
        const ssize_t n = ::readlink(raw(from).constData(), target.data(), target.size() - 1);
        if (n < 0 || ::symlink(target.constData(), raw(to).constData()) != 0) {
            fail(from, errno);
            return false;
        }
    } else if (S_ISREG(s.st_mode)) {
        all = copyFile(from, to, s);
    } else {
        fail(from, QStringLiteral("@special"));
        return false;
    }
    if (!m_stop) {
        const timespec times[2] = {s.st_atim, s.st_mtim};
        utimensat(AT_FDCWD, raw(to).constData(), times, AT_SYMLINK_NOFOLLOW);
    }
    m_itemsMade++;
    return all;
}

bool Work::copyFile(const QString &from, const QString &to, const struct stat &info)
{
    const int a = ::open(raw(from).constData(), O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    if (a < 0) {
        fail(from, errno);
        return false;
    }
    const int b = ::open(raw(to).constData(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    if (b < 0) {
        fail(to, errno);
        ::close(a);
        return false;
    }
    int why = 0;
    if (ioctl(b, FICLONE, a) == 0) {  // Btrfs and XFS: at once, and without using more space
        m_made += info.st_size;
    } else {
        bool simple = false;
        QByteArray buffer;
        qint64 done = 0;
        for (;;) {
            if (!wait()) {
                why = ECANCELED;
                break;
            }
            ssize_t n = -1;
            if (!simple) {
                n = copy_file_range(a, nullptr, b, nullptr, 8 << 20, 0);
                if ((n < 0 && errno != EINTR && errno != ENOSPC && errno != EIO && errno != EDQUOT) || (n == 0 && done == 0 && info.st_size > 0)) {
                    if (done > 0) {
                        why = errno;
                        break;
                    }
                    simple = true;
                    buffer.resize(1 << 20);
                    continue;
                }
            } else {
                n = ::read(a, buffer.data(), buffer.size());
                for (ssize_t w = 0; n > 0 && w < n;) {
                    const ssize_t x = ::write(b, buffer.constData() + w, n - w);
                    if (x < 0 && errno == EINTR)
                        continue;
                    if (x <= 0) {
                        why = x < 0 ? errno : EIO;
                        break;
                    }
                    w += x;
                }
            }
            if (why)
                break;
            if (n < 0) {
                if (errno == EINTR)
                    continue;
                why = errno;
                break;
            }
            if (n == 0)
                break;
            done += n;
            m_made += n;
        }
        if (!why && done < info.st_size)  // it was cut while it was read
            why = EIO;
    }
    if (!why) {
        QByteArray names(64 * 1024, 0);
        const ssize_t n = flistxattr(a, names.data(), names.size());
        for (const QByteArray &one : n > 0 ? names.left(n).split(0) : QList<QByteArray>()) {
            QByteArray value(64 * 1024, 0);
            const ssize_t v = one.startsWith("user.") ? fgetxattr(a, one.constData(), value.data(), value.size()) : -1;
            if (v >= 0)
                fsetxattr(b, one.constData(), value.constData(), v, 0);
        }
        fchmod(b, info.st_mode & 0777);
    }
    if (::close(b) != 0 && !why)
        why = errno;
    ::close(a);
    if (why) {
        ::unlink(raw(to).constData());
        if (why != ECANCELED)
            fail(from, why);
        return false;
    }
    return true;
}

/** Links are taken away, never followed, and another disk mounted inside is left alone. */
bool Work::eraseTree(const QString &path, dev_t device)
{
    struct stat s;
    if (lstat(raw(path).constData(), &s) != 0) {
        fail(path, errno);
        return false;
    }
    if (S_ISDIR(s.st_mode)) {
        if (s.st_dev != device) {
            fail(path, EBUSY);
            return false;
        }
        int why = 0;
        const auto names = inside(path, &why);
        if (why)
            fail(path, why);
        bool all = !why;
        for (const QString &name : names)
            all = eraseTree(in(path, name), device) && all;
        if (!all)
            return false;
        if (::rmdir(raw(path).constData()) == 0)
            return true;
    } else if (::unlink(raw(path).constData()) == 0) {
        return true;
    }
    fail(path, errno);
    return false;
}

QString Work::rename(const QString &path, const QString &name)
{
    if (name.isEmpty() || name == QLatin1String(".") || name == QLatin1String("..") || name.contains(QLatin1Char('/')) || raw(name).size() > 255)
        return QStringLiteral("@badname");
    const QString to = in(folderOf(path), name);
    if (to == path)
        return QString();
    struct stat a, b;
    int why = slide(path, to);
    if (why == EEXIST && lstat(raw(path).constData(), &a) == 0 && lstat(raw(to).constData(), &b) == 0 && a.st_ino == b.st_ino && a.st_dev == b.st_dev && name.compare(nameOf(path), Qt::CaseInsensitive) == 0 && name != nameOf(path))
        why = ::rename(raw(path).constData(), raw(to).constData()) == 0 ? 0 : errno;  // only capital letters, on a disk that does not tell them apart
    if (why)
        return why == EEXIST ? QStringLiteral("@exists") : QString::fromLocal8Bit(strerror(why));
    remember({QStringLiteral("rename"), {{path, to}}, {}});
    return QString();
}

QString Work::create(const QString &folder, const QString &name, bool file)
{
    if (name.isEmpty() || name.contains(QLatin1Char('/')))
        return QString();
    const QString path = freeName(in(folder, name));
    if (file) {
        const int f = ::open(raw(path).constData(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0666);
        if (f < 0)
            return QString();
        ::close(f);
    } else if (::mkdir(raw(path).constData(), 0777) != 0) {
        return QString();
    }
    remember({QStringLiteral("create"), {}, {path}});
    return path;
}

void Work::undo()
{
    if (m_done.isEmpty() || m_busy)
        return;
    const Done done = m_done.takeLast();
    emit undoChanged();
    if (!done.made.isEmpty())
        add({Task::Bin, done.made, {}, {}, true});
    Pairs back;
    for (auto i = done.moved.crbegin(); i != done.moved.crend(); ++i)
        back.append({i->second, i->first});
    if (!back.isEmpty())
        add({Task::Put, {}, {}, back, true});
}
