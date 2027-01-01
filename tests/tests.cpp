#include "update.h"
#include <QProcess>
#include <QTemporaryDir>
#include "folder.h"
#include "programs.h"
#include "server.h"
#include "style.h"
#include "trash.h"
#include "work.h"
#include <QDir>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>
#include <sys/stat.h>
#include <unistd.h>

/** Everything happens in a folder made for it, with a trash of its own. */
class Tests : public QObject
{
    Q_OBJECT
    QTemporaryDir *m_home = nullptr;
    QString p(const QString &name) const { return m_home->path() + QLatin1Char('/') + name; }
    void put(const QString &name, const QByteArray &text)
    {
        QDir().mkpath(QFileInfo(p(name)).path());
        QFile f(p(name));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(text);
    }
    QByteArray get(const QString &name) const { QFile f(p(name)); return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("(none)"); }
    bool is(const QString &name) const { const QFileInfo f(p(name)); return f.exists() || f.isSymLink(); }
    static void done(Work &w) { QTRY_VERIFY_WITH_TIMEOUT(!w.busy(), 15000); QTest::qWait(30); }
    void wear(QByteArray json) { put("tuxstyle/config.json", json.replace('\'', '"')); }
    QList<Trash::Item> mine() const  // an older Qt may use the trash at the top of the disk, that others use too
    {
        auto all = Trash::items();
        all.removeIf([this](const Trash::Item &one) { return !one.origin.startsWith(m_home->path()); });
        return all;
    }
    

private slots:
    void newVersion()
    {
        const QByteArray sum(64, 'a');
        const QByteArray sums = sum + "  tuxfiles-0.10.0-debian12.x86_64.deb\n" + sum + "  tuxfiles-0.10.0-fedora46.x86_64.rpm\n" + sum + "  tuxfiles-0.10.0-fedora46.x86_64.tar.gz\n";
        QCOMPARE(Update::newest(sums, QStringLiteral("home"), QStringLiteral("fedora45")).name, QStringLiteral("tuxfiles-0.10.0-fedora46.x86_64.tar.gz"));
        QCOMPARE(Update::newest(sums, QStringLiteral("deb"), QStringLiteral("debian12")).name, QStringLiteral("tuxfiles-0.10.0-debian12.x86_64.deb"));
        QCOMPARE(Update::newest(sums, QStringLiteral("rpm"), QStringLiteral("fedora45")).version, QStringLiteral("0.10.0"));
        QVERIFY(Update::newest(sums, QStringLiteral("home"), QStringLiteral("debian12")).name.isEmpty());
        QVERIFY(Update::newest("<html>", QString(), QString()).name.isEmpty());
        QVERIFY(Update::newer(QStringLiteral("0.10.0"), QStringLiteral("0.9.1")));
        QVERIFY(!Update::newer(QStringLiteral("0.5.0"), QStringLiteral("0.5.0")));
    }
    void newProgram()
    {
        QTemporaryDir d;
        const QString home = d.filePath(QStringLiteral("home"));
        QVERIFY(QDir().mkpath(d.filePath(QStringLiteral("new/bin"))) && QDir().mkpath(d.filePath(QStringLiteral("new/share/applications"))) && QDir().mkpath(home + QStringLiteral("/bin")));
        const auto put = [](const QString &path, const QByteArray &what) { QFile f(path); return f.open(QIODevice::WriteOnly) && f.write(what) == what.size() && f.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner); };
        const auto read = [](const QString &path) { QFile f(path); return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray(); };
        QVERIFY(put(d.filePath(QStringLiteral("new/bin/tuxfiles")), "#!/bin/sh\necho TuxFiles 9.9.9\n") && put(d.filePath(QStringLiteral("new/share/applications/a.desktop")), "new") && put(home + QStringLiteral("/bin/tuxfiles"), "old") && put(home + QStringLiteral("/bin/other"), "stays"));
        const QString archive = d.filePath(QStringLiteral("a.tar.gz"));
        QCOMPARE(QProcess::execute(QStringLiteral("tar"), {QStringLiteral("-czf"), archive, QStringLiteral("-C"), d.filePath(QStringLiteral("new")), QStringLiteral(".")}), 0);
        QCOMPARE(Update::unpack(archive, QStringLiteral("9.9.8"), home), QStringLiteral("program"));  // it does not answer as it should: nothing changes
        QCOMPARE(read(home + QStringLiteral("/bin/tuxfiles")), QByteArray("old"));
        QCOMPARE(Update::unpack(archive, QStringLiteral("9.9.9"), home), QString());
        QVERIFY(read(home + QStringLiteral("/bin/tuxfiles")).contains("9.9.9"));
        QCOMPARE(read(home + QStringLiteral("/share/applications/a.desktop")), QByteArray("new"));
        QCOMPARE(read(home + QStringLiteral("/bin/other")), QByteArray("stays"));
        QCOMPARE(QDir(home).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot).size(), 2);
    }
    void initTestCase() { qRegisterMetaType<QVariantMap>(); }
    void init()
    {
        m_home = new QTemporaryDir(QDir::currentPath() + "/test-XXXXXX");  // not /tmp: there it would be another disk than the trash
        qputenv("XDG_DATA_HOME", p("data").toUtf8());
        QDir().mkpath(p("data"));
    }
    void cleanup() { delete m_home; }

    void copy()
    {
        put("a/one.txt", "1"); put("a/deep/two.txt", QByteArray(3000000, 'x')); QDir().mkpath(p("b"));
        QVERIFY(symlink("one.txt", p("a/link").toUtf8()) == 0);
        chmod(p("a/one.txt").toUtf8(), 0640);
        Work w; w.copy({p("a")}, p("b")); done(w);
        QCOMPARE(get("b/a/one.txt"), QByteArray("1")); QCOMPARE(get("b/a/deep/two.txt").size(), 3000000);
        QVERIFY(QFileInfo(p("b/a/link")).isSymLink()); QCOMPARE(QFileInfo(p("b/a/link")).symLinkTarget(), p("b/a/one.txt"));
        QCOMPARE(QFileInfo(p("a/one.txt")).lastModified(), QFileInfo(p("b/a/one.txt")).lastModified());
        QCOMPARE(QFileInfo(p("b/a/one.txt")).permissions(), QFileInfo(p("a/one.txt")).permissions());
        w.undo(); done(w);
        QVERIFY(!is("b/a")); QVERIFY(is("a/one.txt"));
    }
    void copyHere()
    {
        put("x.tar.gz", "1");
        Work w; w.copy({p("x.tar.gz")}, p("")); done(w); w.copy({p("x (2).tar.gz")}, p("")); done(w);
        QCOMPARE(get("x (2).tar.gz"), QByteArray("1")); QCOMPARE(get("x (3).tar.gz"), QByteArray("1"));
    }
    void moveAndBack()
    {
        put("a/one.txt", "1"); QDir().mkpath(p("b"));
        Work w; w.move({p("a")}, p("b")); done(w);
        QVERIFY(!is("a")); QCOMPARE(get("b/a/one.txt"), QByteArray("1"));
        w.undo(); done(w);
        QVERIFY(!is("b/a")); QCOMPARE(get("a/one.txt"), QByteArray("1"));
    }
    void asked_data()
    {
        QTest::addColumn<bool>("move"); QTest::addColumn<QString>("say"); QTest::addColumn<QByteArray>("there"); QTest::addColumn<bool>("both"); QTest::addColumn<bool>("source");
        for (bool move : {false, true}) {
            QTest::addRow("%s skip", move ? "move" : "copy") << move << "skip" << QByteArray("old") << false << true;
            QTest::addRow("%s replace", move ? "move" : "copy") << move << "replace" << QByteArray("new") << false << !move;
            QTest::addRow("%s both", move ? "move" : "copy") << move << "both" << QByteArray("old") << true << !move;
            QTest::addRow("%s stop", move ? "move" : "copy") << move << "stop" << QByteArray("old") << false << true;
        }
    }
    void asked()
    {
        QFETCH(bool, move); QFETCH(QString, say); QFETCH(QByteArray, there); QFETCH(bool, both); QFETCH(bool, source);
        put("a/f.txt", "new"); put("b/f.txt", "old");
        Work w; int times = 0;
        connect(&w, &Work::asked, this, [&](const QVariantMap &what) { ++times; QCOMPARE(what["name"].toString(), QString("f.txt")); w.answer(say, false); });
        if (move) w.move({p("a/f.txt")}, p("b")); else w.copy({p("a/f.txt")}, p("b"));
        done(w);
        QCOMPARE(times, 1); QCOMPARE(get("b/f.txt"), there); QCOMPARE(is("b/f (2).txt"), both); QCOMPARE(is("a/f.txt"), source);
        QCOMPARE(QDir(p("b")).entryList(QDir::Files | QDir::Hidden).size(), both ? 2 : 1);
        if (say == "replace") QCOMPARE(mine().size(), 1);  // the old one is not lost
        w.undo(); done(w);
        QCOMPARE(get("b/f.txt"), QByteArray("old")); QCOMPARE(get("a/f.txt"), QByteArray("new")); QVERIFY(!is("b/f (2).txt"));
    }
    void foldersBecomeOne()
    {
        put("a/d/1", "1"); put("a/d/s/2", "2"); put("b/d/3", "3"); put("b/d/s/2", "old");
        Work w; int times = 0;
        connect(&w, &Work::asked, this, [&] { ++times; w.answer("skip", true); });
        w.move({p("a/d")}, p("b")); done(w);
        QCOMPARE(times, 1); QCOMPARE(get("b/d/1"), QByteArray("1")); QCOMPARE(get("b/d/3"), QByteArray("3")); QCOMPARE(get("b/d/s/2"), QByteArray("old"));
        QCOMPARE(get("a/d/s/2"), QByteArray("2"));  // what was skipped stays where it was
    }
    void neverInsideItself()
    {
        put("a/b/f", "1");
        Work w; QSignalSpy end(&w, &Work::finished);
        w.move({p("a")}, p("a/b")); done(w); w.copy({p("a")}, p("a")); done(w);
        QCOMPARE(end.at(0).at(2).toStringList().size(), 1); QCOMPARE(end.at(1).at(2).toStringList().size(), 1);
        QCOMPARE(get("a/b/f"), QByteArray("1")); QVERIFY(!is("a/a")); QVERIFY(!is("a/b/a"));
    }
    void trash()
    {
        put("f ç %.txt", "1"); put("g", "2");
        Work w; w.bin({p("f ç %.txt"), p("g")}); done(w);
        QVERIFY(!is("f ç %.txt"));
        const auto items = mine(); QCOMPARE(items.size(), 2);
        QStringList origins{items[0].origin, items[1].origin}; origins.sort();
        QCOMPARE(origins, (QStringList{p("f ç %.txt"), p("g")})); QVERIFY(items[0].when.isValid());
        const QString first = items[0].origin == p("g") ? items[1].path : items[0].path;
        w.restore({first}); done(w);
        QCOMPARE(get("f ç %.txt"), QByteArray("1")); QCOMPARE(mine().size(), 1);
        QVERIFY(!QFileInfo::exists(first)); QVERIFY(!QFileInfo::exists(Trash::item(first).info));
        w.erase({mine()[0].path}); done(w);
        QCOMPARE(w.undoName(), QString("restore"));  // of what went to the trash nothing is left to bring back
        QCOMPARE(mine().size(), 0);
    }
    void eraseDoesNotFollow()
    {
        put("keep/f", "1"); QDir().mkpath(p("d")); QVERIFY(symlink(p("keep").toUtf8(), p("d/link").toUtf8()) == 0);
        Work w; w.erase({p("d")}); done(w);
        QVERIFY(!is("d")); QCOMPARE(get("keep/f"), QByteArray("1"));
    }
    void anotherDisk()
    {
        QTemporaryDir other("/dev/shm/tuxfiles-XXXXXX");
        struct stat a, b;
        if (!other.isValid() || stat(other.path().toUtf8(), &a) || stat(m_home->path().toUtf8(), &b) || a.st_dev == b.st_dev) QSKIP("no other disk");
        put("a/one", QByteArray(2000000, 'z')); put("a/s/two", "2");
        Work w; w.move({p("a")}, other.path()); done(w);
        QVERIFY(!is("a")); QCOMPARE(QFileInfo(other.path() + "/a/one").size(), 2000000);
        w.undo(); done(w);
        QCOMPARE(get("a/s/two"), QByteArray("2")); QVERIFY(!QFileInfo::exists(other.path() + "/a"));
        if (getuid() != 0) {  // what cannot be read is not taken away from where it is
            put("c/no", "secret"); put("c/yes", "1"); chmod(p("c/no").toUtf8(), 0);
            w.move({p("c")}, other.path()); done(w);
            QVERIFY(is("c/no")); QVERIFY(is("c/yes"));
            chmod(p("c/no").toUtf8(), 0600);
        }
    }
    void stopLeavesNothing()
    {
        for (int i = 0; i < 400; ++i) put(QString("a/%1").arg(i), QByteArray(200000, 'q'));
        QTemporaryDir other("/dev/shm/tuxfiles-XXXXXX"); if (!other.isValid()) QSKIP("no other disk");
        Work w; w.setPaused(true); w.move({p("a")}, other.path()); QTest::qWait(100); QVERIFY(w.busy());
        w.stop(); done(w);
        QCOMPARE(QDir(p("a")).entryList(QDir::Files).size(), 400);
        QCOMPARE(QDir(other.path()).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot).size(), 0);
    }
    void rename()
    {
        put("a", "1"); put("b", "2"); Work w;
        QCOMPARE(w.rename(p("a"), "b"), QString("@exists")); QCOMPARE(w.rename(p("a"), "x/y"), QString("@badname")); QCOMPARE(w.rename(p("a"), ".."), QString("@badname"));
        QCOMPARE(w.rename(p("a"), "c"), QString()); QCOMPARE(get("c"), QByteArray("1")); QCOMPARE(get("b"), QByteArray("2"));
        w.undo(); done(w); QCOMPARE(get("a"), QByteArray("1"));
        const QString made = w.create(p(""), "New", false); QVERIFY(QFileInfo(made).isDir()); w.undo(); done(w); QVERIFY(!is("New"));
    }
    void languages()   // every language says everything, with the same places for the values
    {
        QFile f(QFINDTESTDATA("../data/texts.json"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QJsonObject all = QJsonDocument::fromJson(f.readAll()).object(), en = all[QLatin1String("en")].toObject();
        QCOMPARE(all.size(), 18);
        for (auto l = all.begin(); l != all.end(); ++l) {
            const QJsonObject one = l.value().toObject();
            QCOMPARE(one.keys(), en.keys());
            for (auto i = en.begin(); i != en.end(); ++i) {
                const QString a = i.value().toString(), b = one[i.key()].toString();
                QVERIFY2(!b.isEmpty() && a.count(QLatin1String("%1")) == b.count(QLatin1String("%1")) && a.count(QLatin1String("%2")) == b.count(QLatin1String("%2")), qPrintable(l.key() + QLatin1Char(' ') + i.key()));
            }
        }
    }
    void look()
    {
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, p("conf"));
        Q_INIT_RESOURCE(core);
        put("tuxstyle/config.json", "{}"); qputenv("PATH", p("bin").toUtf8() + ":" + qgetenv("PATH"));
        put("bin/tuxstyle", "#!/bin/sh"); QFile::setPermissions(p("bin/tuxstyle"), QFile::Permissions(0x7755));
        Style s(p("tuxstyle/config.json"));
        QVERIFY(s.installed()); QVERIFY(!s.worn()); QVERIFY(!s.follows());
        QVERIFY(s.icon("folder").contains("#3daee9") || s.icon("folder").contains("<svg")); QVERIFY(s.icon("nothing-like-this").isEmpty());
        QVERIFY(s.icon("nothing-like-this,application-pdf").contains("<svg"));
        const int turn = s.property("turn").toInt();
        wear("{'before': {'x': 1}, 'mode': {'name': 'Mine', 'folder': '#ff8a3d', 'base': 'dark', 'border': 'auto', 'curve': 4, 'icons_r': 20, 'accent': 'auto'}}");
        QTRY_VERIFY(s.follows());  // seen by itself
        QCOMPARE(s.mode(), QString("Mine")); QCOMPARE(s.look()["curve"].toInt(), 4); QVERIFY(s.property("turn").toInt() > turn);
        QVERIFY(s.icon("folder").contains("#ff8a3d"));
        s.setFollows(false);
        QCOMPARE(s.look()["folder"].toString(), QString("#ff8a3d"));  // it starts from what was seen
        s.change({{"folder", "#5ccf6b"}, {"curve", 900}, {"paper", "url(x)"}, {"other", 1}});
        QCOMPARE(s.look()["curve"].toInt(), 28); QCOMPARE(s.look()["paper"].toString(), QString()); QVERIFY(!s.look().contains("other")); QVERIFY(!s.icon("folder").contains("#ff8a3d"));
        // "worn" rules over the mode that is being edited, and with nothing worn there is nobody to follow
        s.setFollows(true); wear("{'before': {'x': 1}, 'mode': {'folder': '#111111'}, 'worn': {'folder': '#222222'}}"); QTRY_COMPARE(s.look()["folder"].toString(), QString("#222222"));
        wear("{'before': {}, 'mode': {'folder': '#111111'}, 'worn': {}}"); QTRY_VERIFY(!s.follows()); QCOMPARE(s.look()["folder"].toString(), QString("#5ccf6b"));
        const QList<QVariantMap> looks{{}, {{"base", "light"}, {"icons_r", 0}}, {{"base", "colorful"}, {"border", ""}, {"icons_r", 200}}, {{"border", "#112233"}, {"icons_o", 50}, {"icons_r", 60}}, {{"tint", "#c05cff"}}};
        for (const QVariantMap &look : looks) {  // every drawing, painted by this engine too
            s.reset(); s.change(look);
            const auto all = s.names(); QVERIFY(all.size() > 900);
            for (const QString &one : all) QVERIFY2(s.icon(one).startsWith("<svg") && s.icon(one).endsWith("</svg>") && !s.icon(one).contains("NaN") && !s.icon(one).contains("undefined"), qPrintable(one));
        }
        s.change({{"icons", "system"}}); QVERIFY(s.icon("folder").isEmpty()); s.reset(); QCOMPARE(s.look(), Style::plain());
    }
    void search()
    {
        for (const char *n : {"s/one.txt", "s/a/b/c/One more.txt", "s/a/other.md", "s/.h/one", "s/a/bin.dat"}) put(n, QByteArray(n).endsWith("md") ? "there is one here" : QByteArray(n).endsWith("dat") ? QByteArray("one\0", 4) : "x");
        QVERIFY(QFile::link(p("s"), p("s/a/again")));  // a way round that never ends
        Folder f; f.setPath(p("s")); f.look("ONE"); QTRY_VERIFY(!f.property("reading").toBool()); QCOMPARE(f.count(), 2);
        QCOMPARE(f.at(0)["origin"].toString(), QString("a/b/c")); QCOMPARE(f.at(1)["origin"].toString(), QString("."));
        f.look("one", true); QTRY_VERIFY(!f.property("reading").toBool()); QCOMPARE(f.count(), 3);
        f.setHidden(true); QTRY_VERIFY(!f.property("reading").toBool()); QCOMPARE(f.count(), 4);
        f.look(""); QTRY_COMPARE(f.count(), 3); QCOMPARE(f.seek(), QString());
        for (int i = 0; i < 20; ++i) f.look(QString::number(i));  // each one ends the one before
        f.setPath(p("s/a")); QTRY_COMPARE(f.count(), 4);
    }
    void server()
    {
        auto w = Server::read(QStringLiteral("\\\\srv01\\Pasta Geral\\2026\\"));
        QCOMPARE(w["kind"].toString(), QStringLiteral("smb"));
        QCOMPARE(w["host"].toString(), QStringLiteral("srv01"));
        QCOMPARE(w["folder"].toString(), QStringLiteral("Pasta Geral/2026"));
        w["user"] = QStringLiteral("ana@casa");
        w["domain"] = QStringLiteral("REDE");
        const auto again = Server::read(Server::address(w).toString(QUrl::FullyEncoded));
        QCOMPARE(again["user"].toString(), QStringLiteral("ana@casa"));
        QCOMPARE(again["domain"].toString(), QStringLiteral("REDE"));
        QCOMPARE(again["folder"].toString(), QStringLiteral("Pasta Geral/2026"));
        QCOMPARE(Server::read(QStringLiteral("ssh://ana@srv:2222/var/www"))["host"].toString(), QStringLiteral("srv:2222"));
        QCOMPARE(Server::read(QStringLiteral("srv02"))["host"].toString(), QStringLiteral("srv02"));
        QVERIFY(Server::read(QStringLiteral("http://x/y")).isEmpty());
        QVERIFY(Server::address({{"kind", "smb"}, {"host", ""}}).isEmpty());
    }
    void live()  // against a real one: TUXFILES_SERVER="kind|host|folder|user|password|what should happen"
    {
        const auto w = qEnvironmentVariable("TUXFILES_SERVER").split(QLatin1Char('|'));
        if (w.size() != 6)
            QSKIP("no server to try");
        Server server;
        QSignalSpy good(&server, &Server::connected), bad(&server, &Server::failed);
        connect(&server, &Server::asked, this, [&](const QString &q) { qInfo().noquote() << "ASKED" << q; server.answer(true); });
        server.connectTo({{"kind", w[0]}, {"host", w[1]}, {"folder", w[2]}, {"user", w[3]}}, w[4]);
        QTRY_VERIFY_WITH_TIMEOUT(good.size() + bad.size() == 1, 70000);
        const QString said = good.isEmpty() ? bad[0][0].toString() : QDir(good[0][0].toString()).entryList(QDir::Files).join(QLatin1Char(','));
        qInfo() << good << bad << said;
        QCOMPARE(said, w[5]);
    }
    void programs()
    {
        const QByteArray data = qgetenv("XDG_DATA_HOME"), dirs = qgetenv("XDG_DATA_DIRS"), conf = qgetenv("XDG_CONFIG_HOME");
        qputenv("XDG_DATA_HOME", p("mine").toUtf8()); qputenv("XDG_CONFIG_HOME", p("conf2").toUtf8()); qputenv("XDG_CURRENT_DESKTOP", "KDE");
        const auto app = [&](const char *path, const QByteArray &more) { put(path, "[Desktop Entry]\nType=Application\n" + more + "\n[Desktop Action x]\nName=No\nExec=no\n"); };
        app("mine/applications/a.desktop", "Name=Alfa\nExec=alfa %F\nMimeType=text/plain;"); app("mine/applications/b.desktop", "Name=Beta\nExec=beta --x=%f \"a \\\\\"b\" %%\nMimeType=text/x-python;"); app("mine/applications/kde/c.desktop", "Name=Gama\nExec=gama\nIcon=g");
        app("mine/applications/d.desktop", "Name=Hid\nHidden=true\nExec=x"); app("mine/applications/e.desktop", "Name=G\nOnlyShowIn=GNOME;\nExec=x\nMimeType=text/plain;");
        put("conf2/mimeapps.list", "[Default Applications]\ntext/x-python=nothing.desktop;kde-c.desktop;\n[Removed Associations]\n"); 
        const auto all = Programs::all(); QVERIFY(all.contains("kde-c.desktop")); QVERIFY(!all.contains("d.desktop")); QCOMPARE(all["a.desktop"].name, QString("Alfa"));
        const QStringList fit = Programs::forType("text/x-python", all); QCOMPARE(fit.mid(0, 2), (QStringList{"kde-c.desktop", "b.desktop"})); QVERIFY(fit.contains("a.desktop")); QVERIFY(!fit.contains("e.desktop"));
        const QStringList two{"/x/a b;$(c).txt", "/x/2"};
        QCOMPARE(Programs::commands(all["a.desktop"], two), (QList<QStringList>{{"alfa", "/x/a b;$(c).txt", "/x/2"}}));
        QCOMPARE(Programs::commands(all["b.desktop"], two).size(), 2); QCOMPARE(Programs::commands(all["b.desktop"], two)[1], (QStringList{"beta", "--x=/x/2", "a \"b", "%"}));
        QCOMPARE(Programs::commands(all["kde-c.desktop"], {"/x/2"})[0], (QStringList{"gama", "/x/2"}));
        data.isEmpty() ? qunsetenv("XDG_DATA_HOME") : qputenv("XDG_DATA_HOME", data); conf.isEmpty() ? qunsetenv("XDG_CONFIG_HOME") : qputenv("XDG_CONFIG_HOME", conf);
    }
    void folder()
    {
        for (const char *n : {"f/file10", "f/file2", "f/.secret", "f/Zeta/x", "f/alfa/x"}) put(n, "abc");
        Folder f; f.setPath(p("f")); QTRY_COMPARE(f.count(), 4);
        QStringList names; for (int i = 0; i < 4; ++i) names << f.at(i)["name"].toString();
        QCOMPARE(names, (QStringList{"alfa", "Zeta", "file2", "file10"}));
        f.setHidden(true); QCOMPARE(f.count(), 5); f.setHidden(false);
        f.setFilter("FILE"); QCOMPARE(f.count(), 2); f.pickAll(); QCOMPARE(f.selected(), 2); QCOMPARE(f.selectedSize(), 6); f.setFilter("");
        f.pick(1); f.pick(3, false, true); QCOMPARE(f.selected(), 3);
        QSignalSpy reset(&f, &QAbstractItemModel::modelReset);
        f.pickPaths({p("f/file5")}); put("f/file5", "1"); QTRY_COMPARE(f.count(), 5);  // it is seen by itself, in its place and selected
        QCOMPARE(f.at(3)["name"].toString(), QString("file5")); QCOMPARE(f.paths(), QStringList{p("f/file5")}); QCOMPARE(reset.count(), 0);
        f.setPath(p("nothing")); QTRY_VERIFY(!f.property("error").toString().isEmpty());
    }
};
QTEST_GUILESS_MAIN(Tests)
#include "tests.moc"
