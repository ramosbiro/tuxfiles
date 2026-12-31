#include "programs.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QLocale>
#include <QMimeDatabase>
#include <QStandardPaths>
#include <QUrl>
#include <algorithm>

using Groups = QHash<QString, QHash<QString, QString>>;

static Groups ini(const QString &path)
{
    Groups all;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly) || f.size() > 4 << 20)
        return all;
    QString group;
    const auto lines = QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'));
    for (const QString &raw : lines) {
        const QString line = raw.trimmed();
        if (line.startsWith(QLatin1Char('[')) && line.endsWith(QLatin1Char(']')))
            group = line.mid(1, line.size() - 2);
        else if (const int at = int(line.indexOf(QLatin1Char('='))); at > 0 && !line.startsWith(QLatin1Char('#')) && !all[group].contains(line.left(at).trimmed()))
            all[group].insert(line.left(at).trimmed(), line.mid(at + 1).trimmed());
    }
    return all;
}

static QString plain(QString text) { return text.replace(QLatin1String("\\s"), QLatin1String(" ")).replace(QLatin1String("\\n"), QLatin1String("\n")).replace(QLatin1String("\\t"), QLatin1String("\t")).replace(QLatin1String("\\\\"), QLatin1String("\\")); }

QHash<QString, Program> Programs::all()
{
    QHash<QString, Program> all;
    const QString full = QLocale().name(), language = full.section(QLatin1Char('_'), 0, 0);
    const QStringList desktops = qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(QLatin1Char(':'), Qt::SkipEmptyParts);
    const auto folders = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);  // the one of the person comes first, and rules
    for (const QString &folder : folders) {
        QDirIterator files(folder, {QStringLiteral("*.desktop")}, QDir::Files, QDirIterator::Subdirectories | QDirIterator::FollowSymlinks);
        while (files.hasNext()) {
            const QString path = files.next(), id = QDir(folder).relativeFilePath(path).replace(QLatin1Char('/'), QLatin1Char('-'));
            if (all.contains(id))
                continue;
            const auto e = ini(path).value(QStringLiteral("Desktop Entry"));
            const auto said = [&](const QString &key) { return plain(e.value(key + QLatin1Char('[') + full + QLatin1Char(']'), e.value(key + QLatin1Char('[') + language + QLatin1Char(']'), e.value(key)))); };
            const auto yes = [&](const char *key) { return e.value(QLatin1String(key)) == QLatin1String("true"); };
            Program p;
            p.id = id;
            p.path = path;
            p.name = said(QStringLiteral("Name"));
            p.about = said(QStringLiteral("GenericName"));
            p.exec = plain(e.value(QStringLiteral("Exec")));
            p.icon = e.value(QStringLiteral("Icon"));
            p.types = e.value(QStringLiteral("MimeType")).split(QLatin1Char(';'), Qt::SkipEmptyParts);
            p.terminal = yes("Terminal");
            const auto among = [&](const char *key) { const auto list = e.value(QLatin1String(key)).split(QLatin1Char(';'), Qt::SkipEmptyParts); return std::any_of(list.begin(), list.end(), [&](const QString &d) { return desktops.contains(d); }); };
            const bool here = e.contains(QStringLiteral("OnlyShowIn")) ? among("OnlyShowIn") : !among("NotShowIn");
            const QString needs = e.value(QStringLiteral("TryExec"));
            const bool there = needs.isEmpty() || !(needs.startsWith(QLatin1Char('/')) ? QFile::exists(needs) ? needs : QString() : QStandardPaths::findExecutable(needs)).isEmpty();
            p.shown = !yes("NoDisplay") && here;
            if (yes("Hidden") || !there || p.exec.isEmpty() || p.name.isEmpty() || e.value(QStringLiteral("Type")) != QLatin1String("Application"))
                p.exec.clear();  // it still hides one with the same name further on
            all.insert(id, p);
        }
    }
    for (auto i = all.begin(); i != all.end();)
        i = i->exec.isEmpty() ? all.erase(i) : std::next(i);
    return all;
}

/** The lists of what opens what, the most important first. */
static QList<Groups> lists()
{
    QStringList names;
    for (const QString &d : qEnvironmentVariable("XDG_CURRENT_DESKTOP").toLower().split(QLatin1Char(':'), Qt::SkipEmptyParts))
        names.append(d + QStringLiteral("-mimeapps.list"));
    names.append(QStringLiteral("mimeapps.list"));
    QList<Groups> all;
    for (const auto where : {QStandardPaths::GenericConfigLocation, QStandardPaths::ApplicationsLocation})
        for (const QString &folder : QStandardPaths::standardLocations(where))
            for (const QString &name : std::as_const(names))
                if (QFile::exists(folder + QLatin1Char('/') + name))
                    all.append(ini(folder + QLatin1Char('/') + name));
    return all;
}

static QStringList kinds(const QString &type)  // and what it is a kind of: a .py is text too
{
    const QMimeType m = QMimeDatabase().mimeTypeForName(type);
    QStringList all{type};
    if (m.isValid())
        all += QStringList{m.name()} + m.aliases() + m.allAncestors();
    all.removeAll(QStringLiteral("application/octet-stream"));
    all.removeDuplicates();
    return all;
}

QString Programs::usual(const QString &type, const QHash<QString, Program> &all)
{
    const auto from = lists();
    for (const QString &kind : kinds(type))
        for (const Groups &one : from)
            for (const QString &id : one.value(QStringLiteral("Default Applications")).value(kind).split(QLatin1Char(';'), Qt::SkipEmptyParts))
                if (all.contains(id))
                    return id;
    return {};
}

QStringList Programs::forType(const QString &type, const QHash<QString, Program> &all)
{
    QStringList found, gone;
    if (const QString first = usual(type, all); !first.isEmpty())
        found.append(first);
    const auto from = lists();
    for (const QString &kind : kinds(type)) {
        QStringList these;
        for (const Groups &one : from) {
            these += one.value(QStringLiteral("Added Associations")).value(kind).split(QLatin1Char(';'), Qt::SkipEmptyParts);
            gone += one.value(QStringLiteral("Removed Associations")).value(kind).split(QLatin1Char(';'), Qt::SkipEmptyParts);
        }
        QStringList more;
        for (const Program &p : all)
            if (p.types.contains(kind) && p.shown)
                more.append(p.id);
        std::sort(more.begin(), more.end(), [&](const QString &a, const QString &b) { return all[a].name.localeAwareCompare(all[b].name) < 0; });
        these += more;
        for (const QString &id : std::as_const(these))
            if (all.contains(id) && !found.contains(id) && !gone.contains(id))
                found.append(id);
    }
    return found;
}

/** The words of a command, with the quotes as the rules of the .desktop files say. No shell ever sees the names of the files. */
QStringList Programs::split(const QString &exec)
{
    QStringList words;
    QString word;
    bool quoted = false, any = false;
    for (int i = 0; i < exec.size(); ++i) {
        const QChar c = exec[i];
        if (quoted && c == QLatin1Char('\\') && i + 1 < exec.size()) {
            word += exec[++i];
        } else if (c == QLatin1Char('"')) {
            quoted = !quoted;
            any = true;
        } else if (!quoted && c.isSpace()) {
            if (any || !word.isEmpty())
                words.append(word);
            word.clear();
            any = false;
        } else {
            word += c;
        }
    }
    if (any || !word.isEmpty())
        words.append(word);
    return words;
}

QList<QStringList> Programs::commands(const Program &program, const QStringList &files)
{
    const QStringList words = split(program.exec);
    const bool many = words.contains(QStringLiteral("%F")) || words.contains(QStringLiteral("%U"));
    const auto make = [&](const QStringList &these) {
        QStringList out;
        bool taken = false;
        for (const QString &word : words) {
            if (word == QLatin1String("%F") || word == QLatin1String("%f")) {
                out += these;
                taken = true;
            } else if (word == QLatin1String("%U") || word == QLatin1String("%u")) {
                for (const QString &one : these)
                    out.append(QUrl::fromLocalFile(one).toString(QUrl::FullyEncoded));
                taken = true;
            } else if (word == QLatin1String("%i")) {
                if (!program.icon.isEmpty())
                    out += {QStringLiteral("--icon"), program.icon};
            } else {
                QString w;
                for (int i = 0; i < word.size(); ++i) {
                    if (word[i] != QLatin1Char('%') || i + 1 == word.size()) {
                        w += word[i];
                        continue;
                    }
                    const QChar c = word[++i];
                    if (c == QLatin1Char('%'))
                        w += c;
                    else if (c == QLatin1Char('c'))
                        w += program.name;
                    else if (c == QLatin1Char('k'))
                        w += program.path;
                    else if ((c == QLatin1Char('f') || c == QLatin1Char('u')) && !these.isEmpty()) {
                        w += c == QLatin1Char('f') ? these.first() : QUrl::fromLocalFile(these.first()).toString(QUrl::FullyEncoded);
                        taken = true;
                    }
                }
                out.append(w);
            }
        }
        if (!taken)  // it does not say where the file goes: at the end is what most understand
            out += these;
        return out;
    };
    if (many || files.size() < 2)
        return {make(files)};
    QList<QStringList> all;
    for (const QString &one : files)
        all.append(make({one}));
    return all;
}
