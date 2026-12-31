#include "places.h"
#include "trash.h"
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QCoreApplication>
#include <QFile>
#include <QPointer>
#include <QSet>
#include <QThreadPool>
#include <sys/statvfs.h>
#include <unistd.h>

using Faces = QMap<QString, QVariantMap>;
using Objects = QMap<QDBusObjectPath, Faces>;
Q_DECLARE_METATYPE(Faces)
Q_DECLARE_METATYPE(Objects)

static const QString SERVICE = QStringLiteral("org.freedesktop.UDisks2"), FACE = QStringLiteral("org.freedesktop.UDisks2.");

Places::Places(QObject *parent) : QObject(parent)
{
    qDBusRegisterMetaType<Faces>();
    qDBusRegisterMetaType<Objects>();
    m_soon.setSingleShot(true);
    m_soon.setInterval(250);
    connect(&m_soon, &QTimer::timeout, this, &Places::refresh);
    m_often.setInterval(30000);  // how full they are, and the network folders, that nobody tells about
    connect(&m_often, &QTimer::timeout, this, &Places::refresh);
    m_often.start();
    auto bus = QDBusConnection::systemBus();
    const QString manager = QStringLiteral("org.freedesktop.DBus.ObjectManager");
    bus.connect(SERVICE, QStringLiteral("/org/freedesktop/UDisks2"), manager, QStringLiteral("InterfacesAdded"), this, SLOT(soon()));
    bus.connect(SERVICE, QStringLiteral("/org/freedesktop/UDisks2"), manager, QStringLiteral("InterfacesRemoved"), this, SLOT(soon()));
    bus.connect(SERVICE, QString(), QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("PropertiesChanged"), this, SLOT(soon()));
    refresh();
}

static QString text(const QVariant &v)  // a name of the system, as bytes that end in zero
{
    QByteArray b = v.toByteArray();
    while (b.endsWith('\0'))
        b.chop(1);
    return QFile::decodeName(b);
}

static QVariantList build(const Objects &objects)
{
    QVariantList disks, network;
    const auto table = mounts();
    QString system;
    for (const QString &top : {QStringLiteral("/"), QStringLiteral("/var"), QStringLiteral("/sysroot")})  // where "/" is an image, what is written is in /var
        for (const Mount &m : table)
            if (system.isEmpty() && m.real && m.point == top && !m.device.startsWith(QLatin1String("/dev/loop")))
                system = m.device;
    for (auto o = objects.begin(); o != objects.end(); ++o) {
        const Faces &f = o.value();
        if (!f.contains(FACE + QStringLiteral("Filesystem")) || !f.contains(FACE + QStringLiteral("Block")))
            continue;
        const QVariantMap block = f[FACE + QStringLiteral("Block")];
        const QString device = text(block[QStringLiteral("PreferredDevice")]), real = text(block[QStringLiteral("Device")]);
        const QVariantMap drive = objects.value(block[QStringLiteral("Drive")].value<QDBusObjectPath>()).value(FACE + QStringLiteral("Drive"));
        QStringList points;
        for (const Mount &m : table)
            if (m.device == device || m.device == real)
                points.append(m.point);
        const bool main = device == system || real == system;
        const bool boot = std::any_of(points.begin(), points.end(), [](const QString &p) { return p.startsWith(QLatin1String("/boot")) || p == QLatin1String("/efi"); });
        if (!main && real.startsWith(QLatin1String("/dev/loop")) && points.isEmpty())
            continue;
        // the partition it is in, also through a locked one, and the disk of that partition
        const QString within = block[QStringLiteral("CryptoBackingDevice")].value<QDBusObjectPath>().path();
        const Faces &base = within.size() > 1 && objects.contains(QDBusObjectPath(within)) ? objects.find(QDBusObjectPath(within)).value() : f;
        const QVariantMap part = base.value(FACE + QStringLiteral("Partition"));
        const QVariantMap whole = part.isEmpty() ? base.value(FACE + QStringLiteral("Block")) : objects.value(part[QStringLiteral("Table")].value<QDBusObjectPath>()).value(FACE + QStringLiteral("Block"));
        if (block[QStringLiteral("HintIgnore")].toBool() && !main && part.isEmpty())
            continue;
        const QString model = drive[QStringLiteral("Model")].toString().trimmed();
        const bool out = drive[QStringLiteral("Removable")].toBool() || drive[QStringLiteral("ConnectionBus")].toString() == QLatin1String("usb");
        const QString media = drive[QStringLiteral("Media")].toString();
        QString name = block[QStringLiteral("IdLabel")].toString().trimmed();
        if (main)
            name = QStringLiteral("@system");
        else if (part[QStringLiteral("Type")].toString() == QLatin1String("c12a7328-f81f-11d2-ba4b-00a0c93ec93b") || points.contains(QStringLiteral("/boot/efi")) || points.contains(QStringLiteral("/efi")))
            name = QStringLiteral("EFI");
        else if (boot)
            name = QStringLiteral("@boot");
        else if (name.isEmpty() && part.isEmpty())
            name = model;
        if (name.isEmpty())
            name = out ? QStringLiteral("@removable") : QStringLiteral("@disk");
        const QString kind = media.startsWith(QLatin1String("optical")) ? QStringLiteral("disc") : out ? QStringLiteral("usb") : QStringLiteral("disk");
        const QString path = !main ? points.value(0) : points.contains(QStringLiteral("/")) ? QStringLiteral("/") : QStringLiteral("/var");
        disks.append(QVariantMap{{"id", o.key().path()}, {"name", name}, {"kind", kind}, {"path", path}, {"measure", path}, {"part", part[QStringLiteral("Number")].toInt()}, {"device", real.section(QLatin1Char('/'), -1)}, {"format", block[QStringLiteral("IdType")].toString()}, {"closed", !path.isEmpty() && access(QFile::encodeName(path).constData(), R_OK | X_OK) != 0},
            {"disk", text(whole[QStringLiteral("Device")]).section(QLatin1Char('/'), -1)}, {"diskName", model}, {"diskTotal", whole[QStringLiteral("Size")].toLongLong()}, {"total", block[QStringLiteral("Size")].toLongLong()}, {"free", -1}, {"system", main}, {"out", out}, {"drive", block[QStringLiteral("Drive")].value<QDBusObjectPath>().path()}});
    }
    std::stable_sort(disks.begin(), disks.end(), [](const QVariant &a, const QVariant &b) {
        const auto key = [](const QVariantMap &m) { return m[QStringLiteral("out")].toBool() ? 1 : 0; };
        const QVariantMap x = a.toMap(), y = b.toMap();
        if (key(x) != key(y))
            return key(x) < key(y);
        const QString d = x[QStringLiteral("disk")].toString(), e = y[QStringLiteral("disk")].toString();
        return d != e ? d < e : x[QStringLiteral("part")].toInt() < y[QStringLiteral("part")].toInt();
    });
    for (const Mount &m : table)
        if (m.network)
            network.append(QVariantMap{{"id", m.point}, {"name", m.point.section(QLatin1Char('/'), -1)}, {"kind", "network"}, {"path", m.point}, {"measure", m.point}, {"total", 0}, {"free", -1}, {"system", false}, {"out", false}, {"server", m.device}});
    return disks + network;
}

void Places::refresh()
{
    const int turn = ++m_turn;
    const auto ask = QDBusMessage::createMethodCall(SERVICE, QStringLiteral("/org/freedesktop/UDisks2"), QStringLiteral("org.freedesktop.DBus.ObjectManager"), QStringLiteral("GetManagedObjects"));
    auto *wait = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(ask, 8000), this);
    connect(wait, &QDBusPendingCallWatcher::finished, this, [this, wait, turn] {
        wait->deleteLater();
        if (turn != m_turn)
            return;
        const QDBusPendingReply<Objects> reply = *wait;
        QVariantList list = build(reply.isError() ? Objects() : reply.value());
        for (QVariant &one : list) {  // what was measured before stays until it is measured again
            QVariantMap m = one.toMap();
            const QVariantMap old = find(m[QStringLiteral("id")].toString());
            if (old.value(QStringLiteral("path")) == m[QStringLiteral("path")] && old.value(QStringLiteral("free")).toLongLong() >= 0) {
                m[QStringLiteral("free")] = old[QStringLiteral("free")];
                m[QStringLiteral("total")] = old[QStringLiteral("total")];
                one = m;
            }
        }
        if (m_list != list) {
            m_list = list;
            emit changed();
        }
        QPointer<Places> me(this);
        for (const QVariant &one : std::as_const(m_list)) {  // each one by itself: a server that does not answer holds nobody
            const QVariantMap m = one.toMap();
            const QString id = m[QStringLiteral("id")].toString(), path = m[QStringLiteral("measure")].toString();
            static QSet<QString> asking;
            if (path.isEmpty() || asking.contains(id))
                continue;
            asking.insert(id);
            QThreadPool::globalInstance()->start([me, id, path] {
                struct statvfs s;
                const bool ok = statvfs(QFile::encodeName(path).constData(), &s) == 0 && s.f_blocks > 0;
                const qint64 total = ok ? qint64(s.f_blocks) * s.f_frsize : 0, left = ok ? qint64(s.f_bavail) * s.f_frsize : -1;
                QMetaObject::invokeMethod(qApp, [me, id, total, left] {
                    asking.remove(id);
                    if (!me || left < 0)
                        return;
                    for (QVariant &one : me->m_list) {
                        QVariantMap m = one.toMap();
                        if (m[QStringLiteral("id")] != id || (m[QStringLiteral("free")] == left && m[QStringLiteral("total")] == total))
                            continue;
                        m[QStringLiteral("free")] = left;
                        m[QStringLiteral("total")] = total;
                        one = m;
                        emit me->changed();
                    }
                });
            });
        }
    });
}

QVariantMap Places::find(const QString &id) const
{
    for (const QVariant &one : m_list)
        if (one.toMap()[QStringLiteral("id")] == id)
            return one.toMap();
    return {};
}

static QDBusPendingCall call(const QString &path, const char *face, const char *method)
{
    auto ask = QDBusMessage::createMethodCall(SERVICE, path, FACE + QLatin1String(face), QLatin1String(method));
    ask << QVariantMap();
    ask.setInteractiveAuthorizationAllowed(true);
    return QDBusConnection::systemBus().asyncCall(ask, 120000);
}

void Places::mount(const QString &id)
{
    const QVariantMap one = find(id);
    if (!one[QStringLiteral("path")].toString().isEmpty()) {
        emit mounted(id, one[QStringLiteral("path")].toString());
        return;
    }
    auto *wait = new QDBusPendingCallWatcher(call(id, "Filesystem", "Mount"), this);
    connect(wait, &QDBusPendingCallWatcher::finished, this, [this, wait, id] {
        wait->deleteLater();
        const QDBusPendingReply<QString> reply = *wait;
        if (reply.isError())
            emit failed(reply.error().message());
        else
            emit mounted(id, reply.value());
        soon();
    });
}

void Places::unmount(const QString &id)
{
    const QVariantMap one = find(id);
    if (one.isEmpty() || one[QStringLiteral("system")].toBool() || one[QStringLiteral("kind")] == QLatin1String("network"))
        return;
    auto *wait = new QDBusPendingCallWatcher(call(id, "Filesystem", "Unmount"), this);
    connect(wait, &QDBusPendingCallWatcher::finished, this, [this, wait, id, one] {
        wait->deleteLater();
        const QDBusPendingReply<> reply = *wait;
        if (reply.isError()) {
            emit failed(reply.error().message());
        } else {
            emit unmounted(id);
            const auto same = std::count_if(m_list.begin(), m_list.end(), [&](const QVariant &o) { return o.toMap()[QStringLiteral("drive")] == one[QStringLiteral("drive")] && !o.toMap()[QStringLiteral("path")].toString().isEmpty(); });
            if (one[QStringLiteral("out")].toBool() && same <= 1)
                call(one[QStringLiteral("drive")].toString(), "Drive", one[QStringLiteral("kind")] == QLatin1String("disc") ? "Eject" : "PowerOff");
        }
        soon();
    });
}
