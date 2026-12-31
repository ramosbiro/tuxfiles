#include "server.h"
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>

static const auto GROUP = QStringLiteral("servers");
static bool has(const char *program) { return !QStandardPaths::findExecutable(QLatin1String(program)).isEmpty(); }
static bool gvfs(const QString &kind)
{
    const auto dirs = QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);
    return has("gio") && std::any_of(dirs.begin(), dirs.end(), [&](const QString &d) { return QFile::exists(d + QStringLiteral("/gvfs/mounts/") + kind + QStringLiteral(".mount")); });
}

Server::Server(QObject *parent) : QObject(parent)
{
    const auto all = QSettings(QStringLiteral("tuxfiles"), QStringLiteral("tuxfiles")).value(GROUP).toStringList();
    for (const QString &url : all) {
        QVariantMap one = read(url);
        one[QStringLiteral("path")] = QString();
        m_list.append(one);
    }
}

Server::~Server()
{
    if (m_run) {
        m_run->disconnect();
        m_run->kill();
        m_run->waitForFinished(500);
    }
}

QVariantMap Server::read(const QString &written)
{
    QString text = written.trimmed(), kind;
    if (text.startsWith(QLatin1String("\\\\")))
        text = QStringLiteral("smb:") + text;
    text.replace(QLatin1Char('\\'), QLatin1Char('/'));
    if (text.startsWith(QLatin1String("//")))
        text.prepend(QStringLiteral("smb:"));
    if (text.startsWith(QLatin1String("ssh://")))
        text.replace(0, 3, QStringLiteral("sftp"));
    if (!text.contains(QLatin1String("://")))
        text.prepend(QStringLiteral("x://"));
    const QUrl url(text);
    kind = url.scheme() == QLatin1String("x") ? QString() : url.scheme();
    if (!kind.isEmpty() && kind != QLatin1String("smb") && kind != QLatin1String("sftp"))
        return {};
    QString user = url.userName(QUrl::FullyDecoded), domain, folder = url.path(QUrl::FullyDecoded);
    if (user.contains(QLatin1Char(';'))) {
        domain = user.section(QLatin1Char(';'), 0, 0);
        user = user.section(QLatin1Char(';'), 1);
    }
    while (kind != QLatin1String("sftp") && folder.startsWith(QLatin1Char('/')))
        folder.remove(0, 1);
    while (folder.size() > 1 && folder.endsWith(QLatin1Char('/')))
        folder.chop(1);
    const QString host = url.host(QUrl::FullyDecoded) + (url.port() > 0 ? QStringLiteral(":%1").arg(url.port()) : QString());
    QVariantMap one{{"kind", kind}, {"host", host}, {"folder", folder}, {"user", user}, {"domain", domain}};
    const QString last = folder.section(QLatin1Char('/'), -1);
    one[QStringLiteral("name")] = last.isEmpty() ? url.host() : last + QStringLiteral(" · ") + url.host();
    one[QStringLiteral("url")] = kind.isEmpty() ? QString() : address(one).toString(QUrl::FullyEncoded);
    return one;
}

QUrl Server::address(const QVariantMap &where)
{
    const auto word = [&](const char *key) { return where[QLatin1String(key)].toString().trimmed(); };
    const QUrl host(QStringLiteral("x://") + word("host"));
    if (host.host().isEmpty() || (word("kind") != QLatin1String("smb") && word("kind") != QLatin1String("sftp")))
        return {};
    QUrl url;
    url.setScheme(word("kind"));
    url.setHost(host.host());
    url.setPort(host.port());
    const QString user = word("user"), domain = word("domain");
    if (!user.isEmpty())
        url.setUserName(domain.isEmpty() ? user : domain + QLatin1Char(';') + user, QUrl::DecodedMode);
    QString folder = word("folder").replace(QLatin1Char('\\'), QLatin1Char('/'));
    url.setPath(folder.startsWith(QLatin1Char('/')) ? folder : QLatin1Char('/') + folder, QUrl::DecodedMode);
    return url;
}

QProcess *Server::run(const QString &program, const QStringList &words)
{
    auto *p = new QProcess(this);
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("LC_ALL"), QStringLiteral("C.UTF-8"));  // what it says is read here
    p->setProcessEnvironment(env);
    p->setProcessChannelMode(QProcess::MergedChannels);
    m_run = p;
    connect(p, &QProcess::finished, p, &QObject::deleteLater);
    connect(p, &QProcess::errorOccurred, this, [this, p](QProcess::ProcessError e) { if (e == QProcess::FailedToStart && m_run == p) { p->deleteLater(); fail(QStringLiteral("tools")); } });
    QTimer::singleShot(60000, p, [this, p] { if (m_run == p && !p->property("waits").toBool()) fail(QStringLiteral("server")); });
    p->start(program, words);
    return p;
}

void Server::connectTo(const QVariantMap &where, const QString &password)
{
    stop();
    const QUrl url = address(where);
    if (url.isEmpty() || (url.scheme() == QLatin1String("smb") && url.path().size() < 2)) {
        emit failed(QStringLiteral("address"), {});
        return;
    }
    m_where = where;
    m_url = url.toString(QUrl::FullyEncoded);
    m_password = password;
    m_password.remove(QLatin1Char('\n'));
    m_sent = false;
    m_busy = true;
    emit busyChanged();
    if (gvfs(url.scheme()))
        known();
    else
        check();
}

void Server::known()
{
    auto *p = run(QStringLiteral("gio"), {QStringLiteral("info"), QStringLiteral("-a"), QStringLiteral("standard::type"), m_url});
    connect(p, &QProcess::finished, this, [this, p](int code) {
        if (m_run != p)
            return;
        static const QRegularExpression local(QStringLiteral("^local path: (.+)$"), QRegularExpression::MultilineOption);
        const auto found = local.match(QString::fromUtf8(p->readAll()));
        if (code == 0 && found.hasMatch())
            inside(found.captured(1));
        else
            check();
    });
}

void Server::check()
{
    if (!m_url.startsWith(QLatin1String("smb:")) || !has("smbclient")) {
        mount();
        return;
    }
    const QUrl url(m_url);
    const auto word = [&](const char *key) { return m_where[QLatin1String(key)].toString().trimmed().remove(QLatin1Char('\n')); };
    QStringList words{QStringLiteral("//") + url.host() + QLatin1Char('/') + url.path(QUrl::FullyDecoded).section(QLatin1Char('/'), 1, 1), QStringLiteral("--use-kerberos=off"), QStringLiteral("-c"), QStringLiteral("quit")};
    if (url.port() > 0)
        words << QStringLiteral("-p") << QString::number(url.port());
    const bool nobody = word("user").isEmpty();
    words << (nobody ? QStringList{QStringLiteral("-N")} : QStringList{QStringLiteral("-A"), QStringLiteral("/dev/stdin")});
    auto *p = run(QStringLiteral("smbclient"), words);
    if (!nobody)
        p->write(QStringLiteral("username=%1\npassword=%2\ndomain=%3\n").arg(word("user"), m_password, word("domain")).toUtf8());
    p->closeWriteChannel();
    connect(p, &QProcess::finished, this, [this, p](int code) {
        if (m_run != p)
            return;
        const QString said = QString::fromUtf8(p->readAll()).trimmed();
        if (code == 0)
            mount();
        else if (said.contains(QLatin1String("LOGON_FAILURE")) || said.contains(QLatin1String("WRONG_PASSWORD")) || said.contains(QLatin1String("NO_SUCH_USER")))
            fail(QStringLiteral("password"));
        else if (said.contains(QLatin1String("LOCKED_OUT")))
            fail(QStringLiteral("locked"));
        else if (said.contains(QLatin1String("ACCESS_DENIED")))
            fail(QStringLiteral("denied"));
        else if (said.contains(QLatin1String("BAD_NETWORK_NAME")))
            fail(QStringLiteral("noshare"));
        else
            fail(QStringLiteral("server"), said.section(QLatin1Char('\n'), -1));
    });
}

void Server::mount()
{
    const QString kind = QUrl(m_url).scheme();
    if (!gvfs(kind)) {
        byKio();
        return;
    }
    auto *p = run(QStringLiteral("gio"), {QStringLiteral("mount"), m_url});
    auto *said = new QString;
    connect(p, &QObject::destroyed, this, [said] { delete said; });
    connect(p, &QProcess::readyRead, this, [this, p, said] {
        if (m_run != p)
            return;
        *said += QString::fromUtf8(p->readAll());
        const QString now = said->section(QLatin1Char('\n'), -1);
        const auto say = [&](const QString &word) { *said += QLatin1Char('\n'); p->write((word + QLatin1Char('\n')).toUtf8()); };
        if (now.startsWith(QLatin1String("User"))) {
            say(m_where[QStringLiteral("user")].toString().trimmed());
        } else if (now.startsWith(QLatin1String("Domain"))) {
            say(m_where[QStringLiteral("domain")].toString().trimmed());
        } else if (now.startsWith(QLatin1String("Password"))) {
            if (m_sent || m_password.isEmpty()) {  // it asks again: the one it had is wrong
                fail(QStringLiteral("password"));
                return;
            }
            m_sent = true;
            say(m_password);
        } else if (now.startsWith(QLatin1String("Choice"))) {
            p->setProperty("waits", true);
            static const QRegularExpression choices(QStringLiteral("^\\[\\d+\\].*$"), QRegularExpression::MultilineOption);
            QString question = said->section(QStringLiteral("Choice"), 0, -2);
            *said += QLatin1Char('\n');
            emit asked(question.remove(choices).trimmed());
        }
    });
    connect(p, &QProcess::finished, this, [this, p, said](int code) {
        if (m_run != p)
            return;
        if (code == 0 || said->contains(QLatin1String("already mounted")))
            where();
        else if (said->contains(QLatin1String("Permission denied")) || said->contains(QLatin1String("uthentication")))
            fail(QStringLiteral("password"));
        else
            fail(QStringLiteral("server"), said->trimmed().section(QLatin1Char('\n'), -1).section(QStringLiteral(": "), -1));
    });
}

void Server::answer(bool yes)
{
    if (!m_run)
        return;
    if (!yes) {
        stop();
        return;
    }
    m_run->setProperty("waits", false);
    m_run->write("1\n");
}

void Server::where()
{
    auto *p = run(QStringLiteral("gio"), {QStringLiteral("info"), QStringLiteral("-a"), QStringLiteral("standard::type"), m_url});
    connect(p, &QProcess::finished, this, [this, p] {
        if (m_run != p)
            return;
        const QString said = QString::fromUtf8(p->readAll());
        static const QRegularExpression local(QStringLiteral("^local path: (.+)$"), QRegularExpression::MultilineOption);
        const auto found = local.match(said);
        if (found.hasMatch())
            inside(found.captured(1));
        else
            fail(said.contains(QLatin1String("type:")) ? QStringLiteral("tools") : QStringLiteral("noshare"));
    });
}

void Server::inside(const QString &path)  // by SFTP and with no folder written, it is the one of the user, and not the root
{
    if (!m_url.startsWith(QLatin1String("sftp:")) || QUrl(m_url).path().size() > 1) {
        done(path);
        return;
    }
    auto *p = run(QStringLiteral("gio"), {QStringLiteral("mount"), QStringLiteral("-l"), QStringLiteral("-i")});
    connect(p, &QProcess::finished, this, [this, p, path] {
        if (m_run != p)
            return;
        static const QRegularExpression home(QStringLiteral("default_location=(sftp://\\S+)"));
        QString there = path;
        const QString said = QString::fromUtf8(p->readAll());
        for (auto all = home.globalMatch(said); all.hasNext();) {
            const QUrl url(all.next().captured(1)), mine(m_url);
            const QString folder = path + url.path(QUrl::FullyDecoded);
            if (url.host() == mine.host() && url.port() == mine.port() && url.userName() == mine.userName() && QFileInfo(folder).isDir())
                there = folder;
        }
        done(there);
    });
}

void Server::byKio()
{
    QUrl url(m_url);
    url.setPassword(m_password, QUrl::DecodedMode);
    auto ask = QDBusMessage::createMethodCall(QStringLiteral("org.kde.KIOFuse"), QStringLiteral("/org/kde/KIOFuse"), QStringLiteral("org.kde.KIOFuse.VFS"), QStringLiteral("mountUrl"));
    ask << url.toString(QUrl::FullyEncoded);
    const int turn = m_turn;
    auto *wait = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(ask, 60000), this);
    connect(wait, &QDBusPendingCallWatcher::finished, this, [this, wait, turn] {
        wait->deleteLater();
        if (turn != m_turn)
            return;
        const QDBusPendingReply<QString> reply = *wait;
        if (!reply.isError())
            done(reply.value());
        else
            fail(reply.error().type() == QDBusError::ServiceUnknown ? QStringLiteral("tools") : QStringLiteral("server"), reply.error().type() == QDBusError::ServiceUnknown ? QString() : reply.error().message().remove(m_password.isEmpty() ? QStringLiteral("\n") : m_password));
    });
}

void Server::put(const QString &url, const QString &path)
{
    QVariantMap one = read(url);
    one[QStringLiteral("path")] = path;
    bool there = false;
    for (QVariant &old : m_list)
        if (old.toMap()[QStringLiteral("url")] == one[QStringLiteral("url")]) {
            old = one;
            there = true;
        }
    if (!there)
        m_list.append(one);
    QStringList all;
    for (const QVariant &old : std::as_const(m_list))
        all.append(old.toMap()[QStringLiteral("url")].toString());
    QSettings(QStringLiteral("tuxfiles"), QStringLiteral("tuxfiles")).setValue(GROUP, all);
    emit changed();
}

void Server::done(const QString &path)
{
    const QString url = m_url;
    stop();
    put(url, path);
    emit connected(path);
}

void Server::fail(const QString &reason, const QString &detail)
{
    stop();
    emit failed(reason, detail);
}

void Server::stop()
{
    ++m_turn;
    m_password.fill(QLatin1Char('x'));
    m_password.clear();
    if (QProcess *p = m_run) {
        m_run = nullptr;
        if (p->state() != QProcess::NotRunning)
            p->kill();
    }
    if (m_busy) {
        m_busy = false;
        emit busyChanged();
    }
}

void Server::leave(const QString &url)
{
    for (const QVariant &one : std::as_const(m_list)) {
        const QString path = one.toMap()[QStringLiteral("path")].toString();
        if (one.toMap()[QStringLiteral("url")] != url || path.isEmpty())
            continue;
        if (path.contains(QLatin1String("/gvfs/")))
            QProcess::startDetached(QStringLiteral("gio"), {QStringLiteral("mount"), QStringLiteral("-u"), url});
        put(url, QString());
        emit left(path);
        return;
    }
}

void Server::forget(const QString &url)
{
    leave(url);
    QStringList all;
    m_list.erase(std::remove_if(m_list.begin(), m_list.end(), [&](const QVariant &one) { return one.toMap()[QStringLiteral("url")] == url; }), m_list.end());
    for (const QVariant &one : std::as_const(m_list))
        all.append(one.toMap()[QStringLiteral("url")].toString());
    QSettings(QStringLiteral("tuxfiles"), QStringLiteral("tuxfiles")).setValue(GROUP, all);
    emit changed();
}
