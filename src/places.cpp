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

static bool readable(const QString &path) { return access(QFile::encodeName(path).constData(), R_OK | X_OK) == 0; }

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
        const auto reads = std::find_if(points.cbegin(), points.cend(), readable);  // one of the places it is in may be open to this person
        const QString path = !main ? (reads != points.cend() ? *reads : points.value(0)) : points.contains(QStringLiteral("/")) ? QStringLiteral("/") : QStringLiteral("/var");
        disks.append(QVariantMap{{"id", o.key().path()}, {"name", name}, {"kind", kind}, {"path", path}, {"measure", path}, {"part", part[QStringLiteral("Number")].toInt()}, {"device", real.section(QLatin1Char('/'), -1)}, {"format", block[QStringLiteral("IdType")].toString()}, {"closed", !path.isEmpty() && !readable(path)},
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
        else if (readable(reply.value()))
            emit mounted(id, reply.value());
        else
            emit locked(id);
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

// The same partition in a second place, where what is of root is seen as of this person: on the disk everything stays of root.
// It lasts while somebody holds the other end of the pipe, so it closes with the window, even if the window falls.
// The mount of util-linux before 2.39, as in Debian 12, does not know the option: there the same calls to the kernel are made here.
static const char KEY[] = R"KEY(set -e; u=$3 g=$4 m=4294967294
if mount --version | grep -q idmapping; then mount --mkdir --bind -o "nosuid,nodev,X-mount.idmap=u:0:$u:1 u:$u:0:1 u:1:1:$((u-1)) u:$((u+1)):$((u+1)):$((m-u)) g:0:$g:1 g:$g:0:1 g:1:1:$((g-1)) g:$((g+1)):$((g+1)):$((m-g))" "$1" "$2"
else mkdir -p "$2"; python3 -I - "$1" "$2" "$u" "$g" <<'END'
import ctypes, os, struct, sys
c = ctypes.CDLL(None, use_errno=True)
def call(*a):
    r = c.syscall(*[ctypes.c_long(x) if isinstance(x, int) else x for x in a])
    if r < 0: sys.exit("mount: " + os.strerror(ctypes.get_errno()))
    return r
a, b = os.pipe(); x, y = os.pipe(); who = os.fork()
if not who:
    os.close(a); os.close(y)
    if c.unshare(0x10000000): os._exit(1)
    os.write(b, b"1"); os.read(x, 1); os._exit(0)
os.close(b); os.close(x)
if os.read(a, 1) != b"1": sys.exit("mount: no user namespace")
for name, i in (("uid", int(sys.argv[3])), ("gid", int(sys.argv[4]))):
    with open(f"/proc/{who}/{name}_map", "w") as f: f.write(f"0 {i} 1\n{i} 0 1\n1 1 {i-1}\n{i+1} {i+1} {4294967294-i}\n")
space = os.open(f"/proc/{who}/ns/user", os.O_RDONLY)
os.close(y); os.waitpid(who, 0)
tree = call(428, -100, os.fsencode(sys.argv[1]), 0x80001)
call(442, tree, b"", 0x1000, struct.pack("QQQQ", 0x100006, 0, 0, space), 32)
call(429, tree, b"", -100, os.fsencode(sys.argv[2]), 4)
END
fi
echo open; cat >/dev/null; umount -l "$2")KEY";

void Places::unlock(const QString &id)
{
    if (m_keys.contains(id))
        return;
    const QVariantMap one = find(id);
    QString from = one[QStringLiteral("path")].toString();
    if (from.isEmpty())  // it was mounted now, and the list does not know yet
        for (const Mount &m : mounts())
            if (m.device.section(QLatin1Char('/'), -1) == one[QStringLiteral("device")].toString())
                from = m.point;
    if (from.isEmpty() || getuid() < 2 || getgid() < 2)
        return;
    const QString to = QStringLiteral("/run/tuxfiles/%1/%2").arg(getuid()).arg(one[QStringLiteral("device")].toString());
    auto *key = new QProcess(this);
    m_keys.insert(id, key);
    connect(key, &QProcess::readyReadStandardOutput, this, [this, key, id, to] {
        if (key->readAllStandardOutput().contains("open")) {
            emit mounted(id, to);
            soon();
        }
    });
    const auto over = [this, key, id](const QString &why) {
        if (m_keys.value(id) != key)
            return;
        m_keys.remove(id);
        key->deleteLater();
        if (!why.isEmpty())
            emit failed(why);
        soon();
    };
    connect(key, &QProcess::errorOccurred, this, [over, key](QProcess::ProcessError e) { if (e == QProcess::FailedToStart) over(key->errorString()); });
    connect(key, &QProcess::finished, this, [over, key](int code) { over(code == 0 || code == 126 ? QString() : QString::fromLocal8Bit(key->readAllStandardError()).trimmed().left(400)); });  // 126: the person gave up
    key->start(QStringLiteral("pkexec"), {QStringLiteral("/bin/sh"), QStringLiteral("-c"), QString::fromLatin1(KEY), QStringLiteral("tuxfiles"), from, to, QString::number(getuid()), QString::number(getgid())});
}

Places::~Places()
{
    for (QProcess *key : std::as_const(m_keys)) {
        key->disconnect(this);
        key->closeWriteChannel();
        key->waitForFinished(3000);
    }
}
