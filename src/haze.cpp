#include "haze.h"
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QJsonObject>
#include <QLibrary>
#include <QLibraryInfo>
#include <QPluginLoader>
#include <QProcess>
#include <QRegion>
#include <QSettings>
#include <QStandardPaths>
#include <QVersionNumber>
#include <QWindow>

static const QString GROUP = QStringLiteral("Effect-tuxglass");

Haze::Haze(QObject *parent) : QObject(parent)
{
    m_soon.setSingleShot(true);
    m_soon.setInterval(150);
    connect(&m_soon, &QTimer::timeout, this, &Haze::write);
    if (!qgetenv("XDG_CURRENT_DESKTOP").contains("KDE"))
        return;
    // the library is in every Plasma: nothing more to install, and nothing missing in the other desktops
    QLibrary kde(QStringLiteral("KF6WindowSystem"), 6);
    m_blur = reinterpret_cast<decltype(m_blur)>(kde.resolve("_ZN14KWindowEffects16enableBlurBehindEP7QWindowbRK7QRegion"));
    if (m_blur)
        m_kind = QStringLiteral("plain");
    const QByteArray other = qgetenv("TUXFILES_TUXGLASS");
    const QPluginLoader glass(other.isEmpty() ? QLibraryInfo::path(QLibraryInfo::PluginsPath) + QStringLiteral("/kwin/effects/plugins/tuxglass.so") : QString::fromLocal8Bit(other));
    const QString version = glass.metaData()[QLatin1String("MetaData")].toObject()[QLatin1String("KPlugin")].toObject()[QLatin1String("Version")].toString();
    if (QVersionNumber::fromString(version) >= QVersionNumber(0, 2) && !QStandardPaths::findExecutable(QStringLiteral("kwriteconfig6")).isEmpty())
        m_kind = QStringLiteral("strength");
}

void Haze::set(QObject *window, int part)
{
    if (m_kind == QLatin1String("strength")) {
        if (part != m_part) {
            m_part = part;
            m_soon.start();
        }
    } else if (auto *w = qobject_cast<QWindow *>(window); w && m_blur) {
        m_blur(w, part > 0, QRegion());
    }
}

void Haze::write()
{
    const auto put = [](const QString &group, const QString &key, const QString &value) {
        QStringList words{QStringLiteral("--file"), QStringLiteral("kwinrc"), QStringLiteral("--group"), group, QStringLiteral("--key"), key};
        QProcess::execute(QStringLiteral("kwriteconfig6"), value.isEmpty() ? words << QStringLiteral("--delete") : words << value);
    };
    QSettings mine(QStringLiteral("tuxfiles"), QStringLiteral("tuxfiles"));
    const QString had = mine.value(QStringLiteral("glass")).toString(), now = m_part < 0 ? QString() : QString::number(qRound(m_part * 15 / 100.0));
    if (had == now || (had.isEmpty() && m_part <= 0))  // who never asked for it changes nothing
        return;
    mine.setValue(QStringLiteral("glass"), now);
    put(GROUP, QStringLiteral("TuxFiles"), now);
    QDBusInterface effects(QStringLiteral("org.kde.KWin"), QStringLiteral("/Effects"), QStringLiteral("org.kde.kwin.Effects"));
    const QString name = QStringLiteral("tuxglass");
    if (m_part > 0) {
        if (QSettings(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/kwinrc"), QSettings::IniFormat).value(GROUP + QStringLiteral("/CornerRadius")).isNull())
            put(GROUP, QStringLiteral("CornerRadius"), QStringLiteral("16"));  // or it would be seen out of the round corners
        put(QStringLiteral("Plugins"), QStringLiteral("tuxglassEnabled"), QStringLiteral("true"));
        effects.call(QStringLiteral("loadEffect"), name);
    }
    effects.call(QStringLiteral("reconfigureEffect"), name);
}
