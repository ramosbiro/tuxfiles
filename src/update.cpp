#include "update.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <QVersionNumber>
#include <cstdio>

static const QString FROM = QStringLiteral("https://github.com/ramosbiro/tuxfiles/releases/latest/download/");
static const int EVERY = 3500;

static int run(const QString &program, const QStringList &words, QByteArray *said = nullptr)
{
    QProcess p;
    p.start(program, words);
    if (!p.waitForFinished(60000) || p.exitStatus() != QProcess::NormalExit)
        return -1;
    if (said)
        *said = p.readAllStandardOutput();
    return p.exitCode();
}

Update::Update(const QString &now, const QString &build, QObject *parent) : QObject(parent), m_now(now), m_build(build), m_kind(kind(build)), m_settings(QStringLiteral("tuxfiles"), QStringLiteral("tuxfiles")) {}

/** How this copy came here: home, deb, rpm, or "" when it was built here or the system keeps it in another way. */
QString Update::kind(const QString &build)
{
    const QString me = QFileInfo(QCoreApplication::applicationFilePath()).canonicalFilePath();
    if (build.isEmpty())
        return {};
    if (me == QFileInfo(QDir::homePath() + QStringLiteral("/.local/bin/tuxfiles")).canonicalFilePath())
        return QStringLiteral("home");
    if (me != QLatin1String("/usr/bin/tuxfiles") || QFileInfo::exists(QStringLiteral("/run/ostree-booted")))
        return {};
    if (build.startsWith(QLatin1String("debian")))
        return QStandardPaths::findExecutable(QStringLiteral("apt-get")).isEmpty() ? QString() : QStringLiteral("deb");
    return QStandardPaths::findExecutable(QStringLiteral("dnf")).isEmpty() ? QString() : QStringLiteral("rpm");
}

bool Update::newer(const QString &one, const QString &other) { return QVersionNumber::compare(QVersionNumber::fromString(one), QVersionNumber::fromString(other)) > 0; }

/** What the release has for this kind of copy. The build is a family and its number, as fedora45: a newer number also serves. */
Update::Found Update::newest(const QByteArray &sums, const QString &kind, const QString &build)
{
    static const QRegularExpression line(QStringLiteral("^([0-9a-f]{64}) [ *](tuxfiles-([0-9]+(?:\\.[0-9]+){1,3})-([a-z]+)[0-9]*\\.x86_64\\.(tar\\.gz|deb|rpm))$"));
    const QString family = QString(build).remove(QRegularExpression(QStringLiteral("[0-9]+$"))), ends = kind == QLatin1String("deb") || kind == QLatin1String("rpm") ? kind : QStringLiteral("tar.gz");
    for (const QByteArray &one : sums.split('\n')) {
        const auto m = line.match(QString::fromLatin1(one.trimmed()));
        if (m.hasMatch() && (kind.isEmpty() || (m.captured(4) == family && m.captured(5) == ends)))
            return {m.captured(3), m.captured(2), m.captured(1)};
    }
    return {};
}

/** The files of the archive take the place of the ones in `home`, each one in one step, the program at the end.
    The new program has to answer with its version here before anything is touched. */
QString Update::unpack(const QString &archive, const QString &version, const QString &home)
{
    QDir().mkpath(home);
    QTemporaryDir fresh(home + QStringLiteral("/.tuxfiles-XXXXXX"));  // the same disk, so that a rename is enough
    if (!fresh.isValid() || run(QStringLiteral("tar"), {QStringLiteral("-xzf"), archive, QStringLiteral("-C"), fresh.path(), QStringLiteral("--no-same-owner")}) != 0)
        return QStringLiteral("unpack");
    const QString program = fresh.filePath(QStringLiteral("bin/tuxfiles"));
    QByteArray said;
    if (run(program, {QStringLiteral("--version")}, &said) != 0 || !said.trimmed().endsWith(version.toLatin1()))
        return QStringLiteral("program");
    QStringList files;
    for (QDirIterator i(fresh.path(), QDir::Files | QDir::Hidden | QDir::NoSymLinks, QDirIterator::Subdirectories); i.hasNext();) {
        const QString path = QDir(fresh.path()).relativeFilePath(i.next());
        if (path.startsWith(QLatin1String("share/")))
            files.append(path);
    }
    files.append(QStringLiteral("bin/tuxfiles"));
    for (const QString &path : std::as_const(files)) {
        const QString to = home + QLatin1Char('/') + path;
        QDir().mkpath(QFileInfo(to).path());
        if (std::rename(QFile::encodeName(fresh.filePath(path)).constData(), QFile::encodeName(to).constData()) != 0)
            return QStringLiteral("replace");
    }
    return {};
}

void Update::set(const QString &state, const QString &version)
{
    m_state = state;
    if (!version.isEmpty())
        m_version = version;
    emit changed();
}

void Update::turn(bool on)
{
    m_settings.setValue(QStringLiteral("updates"), on);
    emit changed();
    if (on)
        look(false);
}

void Update::start()
{
    auto *hour = new QTimer(this);
    hour->callOnTimeout(this, [this] { look(false); });
    hour->start(3600 * 1000);
    QTimer::singleShot(8000, this, [this] { look(false); });
}

void Update::get(const QString &name, qint64 most, const std::function<void(const QByteArray &, bool)> &then)
{
    auto *net = new QNetworkAccessManager(this);
    net->setTransferTimeout(30000);
    QNetworkRequest ask(QUrl(FROM + name));
    ask.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("tuxfiles"));
    QNetworkReply *reply = net->get(ask);
    connect(reply, &QNetworkReply::downloadProgress, this, [reply, most](qint64 had, qint64 whole) { if (had > most || whole > most) reply->abort(); });
    connect(reply, &QNetworkReply::finished, this, [net, reply, then] {
        then(reply->readAll(), reply->error() == QNetworkReply::NoError);
        net->deleteLater();
    });
}

void Update::look(bool asked)
{
    if (m_state == QLatin1String("looking") || m_state == QLatin1String("downloading") || m_state == QLatin1String("installing") || m_state == QLatin1String("done"))
        return;
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    if (!asked && (!on() || m_build.isEmpty() || qAbs(now - m_settings.value(QStringLiteral("updateChecked"), 0).toLongLong()) < EVERY))
        return;
    set(QStringLiteral("looking"));
    get(QStringLiteral("SHA256SUMS"), 1 << 16, [this, now, asked](const QByteArray &sums, bool worked) {
        const Found found = worked ? newest(sums, m_kind, m_build) : Found();
        if (found.version.isEmpty())
            return set(QStringLiteral("failed"));
        m_settings.setValue(QStringLiteral("updateChecked"), now);
        if (!newer(found.version, m_now))
            return set(QStringLiteral("latest"));
        m_found = found;
        if (m_kind.isEmpty())
            return set(QStringLiteral("page"), found.version);
        if (m_kind != QLatin1String("home") || (!on() && !asked))
            return set(QStringLiteral("ready"), found.version);
        bring(found, asked);
    });
}

void Update::install()
{
    if (m_state == QLatin1String("ready"))
        bring(m_found, true);
}

void Update::bring(const Found &found, bool)
{
    set(QStringLiteral("downloading"), found.version);
    get(found.name, 40 << 20, [this, found](const QByteArray &content, bool worked) {
        if (!worked || QCryptographicHash::hash(content, QCryptographicHash::Sha256).toHex() != found.sum.toLatin1())
            return set(QStringLiteral("failed"));
        auto folder = std::make_shared<QTemporaryDir>();
        const QString path = folder->filePath(found.name);
        QFile file(path);
        if (!folder->isValid() || !file.open(QIODevice::WriteOnly) || file.write(content) != content.size())
            return set(QStringLiteral("failed"));
        file.close();
        set(QStringLiteral("installing"));
        if (m_kind == QLatin1String("home")) {
            QLockFile one(QDir::tempPath() + QStringLiteral("/tuxfiles-update-") + QString::fromLatin1(qgetenv("USER")));  // two windows, one at a time
            const QString problem = one.tryLock(0) ? unpack(path, found.version, QDir::homePath() + QStringLiteral("/.local")) : QStringLiteral("busy");
            return set(problem.isEmpty() ? QStringLiteral("done") : QStringLiteral("failed"));
        }
        QFile::setPermissions(folder->path(), QFile::permissions(folder->path()) | QFile::ReadOther | QFile::ExeOther | QFile::ReadGroup | QFile::ExeGroup);  // _apt is another user
        auto *system = new QProcess(this);
        const auto over = [this, system, folder](int code) { system->deleteLater(); set(code == 0 ? QStringLiteral("done") : code == 126 ? QStringLiteral("ready") : QStringLiteral("failed")); };
        connect(system, &QProcess::finished, this, [over](int code) { over(code); });
        connect(system, &QProcess::errorOccurred, this, [over](QProcess::ProcessError e) { if (e == QProcess::FailedToStart) over(127); });
        system->setStandardOutputFile(QProcess::nullDevice());
        system->start(QStringLiteral("pkexec"), m_kind == QLatin1String("deb") ? QStringList{QStringLiteral("apt-get"), QStringLiteral("install"), QStringLiteral("-y"), path} : QStringList{QStringLiteral("dnf"), QStringLiteral("install"), QStringLiteral("-y"), path});
    });
}
