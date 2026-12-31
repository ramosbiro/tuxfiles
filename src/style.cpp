#include "style.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>

Style *Style::self = nullptr;

static QByteArray text(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

Style::Style(const QString &config, QObject *parent) : QObject(parent), m_settings(QStringLiteral("tuxfiles"), QStringLiteral("tuxfiles"))
{
    self = this;
    m_file = config.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/tuxstyle/config.json") : config;
    const QJsonObject all = QJsonDocument::fromJson(text(QStringLiteral(":/icons.json"))).object(), names = all[QLatin1String("names")].toObject(), art = all[QLatin1String("art")].toObject();
    for (auto i = names.begin(); i != names.end(); ++i)
        m_names.insert(i.key(), i.value().toString());
    for (auto i = art.begin(); i != art.end(); ++i)
        m_art.insert(i.key(), {i.value().toArray().at(0).toString(), i.value().toArray().at(1).toBool()});
    m_engine.evaluate(QStringLiteral(  // what a browser has, and this engine does not
        "if (!String.prototype.replaceAll) String.prototype.replaceAll = function (a, b) { return this.split(a).join(b) };"
        "if (!String.prototype.matchAll) String.prototype.matchAll = function (r) { const all = [], again = new RegExp(r.source, r.flags); let m; while ((m = again.exec(this))) { all.push(m); if (m[0] === '') ++again.lastIndex } return all };"
        "if (!Array.prototype.at) Array.prototype.at = function (i) { return this[i < 0 ? this.length + i : i] };"
        "if (!Object.fromEntries) Object.fromEntries = function (list) { const all = {}; for (const [k, v] of list) all[k] = v; return all };"));
    const QJSValue made = m_engine.evaluate(QStringLiteral("(function () {") + QString::fromUtf8(text(QStringLiteral(":/dress.js"))) + QStringLiteral("\nreturn Dress })()"));
    if (made.isError())
        qWarning("dress.js: %s", qPrintable(made.toString()));
    m_paint = made.property(QStringLiteral("icon"));

    m_own = clean(QJsonDocument::fromJson(m_settings.value(QStringLiteral("look")).toString().toUtf8()).object().toVariantMap());
    m_had = m_settings.contains(QStringLiteral("look"));
    m_follow = m_settings.value(QStringLiteral("follow"), true).toBool();
    m_soon.setSingleShot(true);
    m_soon.setInterval(60);
    connect(&m_soon, &QTimer::timeout, this, &Style::read);
    connect(&m_watch, &QFileSystemWatcher::fileChanged, this, [this] { m_soon.start(); });
    connect(&m_watch, &QFileSystemWatcher::directoryChanged, this, [this] { m_soon.start(); });
    read();
}

QString Style::program()
{
    const QString mine = QDir::homePath() + QStringLiteral("/.local/bin/tuxstyle");
    return QFileInfo(mine).isExecutable() ? mine : QStandardPaths::findExecutable(QStringLiteral("tuxstyle"));
}

QVariantMap Style::plain()
{
    return {{"scheme", ""}, {"paper", ""}, {"ink", ""}, {"accent", ""}, {"line", ""}, {"glyph", ""}, {"curve", 16}, {"rim", 1}, {"line_o", 100}, {"air", 100}, {"glass", 100}, {"haze", 0}, {"icons", "ours"}, {"base", "dark"}, {"tint", ""}, {"folder", "#3daee9"}, {"border", "auto"}, {"width", 1.7}, {"icons_r", 100}, {"icons_o", 100}, {"lines_c", ""}, {"lines_w", 1.8}, {"lines_s", 100}, {"font", ""}, {"font_s", 0}, {"tx_o", 100}};
}

/** Only what makes sense: it comes from files that anybody can write. */
QVariantMap Style::clean(const QVariantMap &given)
{
    static const QRegularExpression colour(QStringLiteral("^#[0-9a-f]{6}$"));
    static const QHash<QString, QStringList> words{{"scheme", {"", "dark", "light"}}, {"icons", {"ours", "system"}}, {"base", {"colorful", "dark", "light"}}};
    static const QHash<QString, std::pair<double, double>> numbers{{"curve", {0, 28}}, {"rim", {0, 6}}, {"line_o", {0, 100}}, {"air", {0, 100}}, {"glass", {30, 100}}, {"haze", {0, 100}}, {"lines_w", {1.4, 4}}, {"lines_s", {60, 130}}, {"font_s", {0, 20}}, {"tx_o", {40, 100}}, {"width", {.6, 3}}, {"icons_r", {0, 200}}, {"icons_o", {0, 100}}};
    QVariantMap all = plain();
    for (auto i = given.begin(); i != given.end(); ++i) {
        const QString key = i.key(), value = i.value().toString().toLower();
        if (!all.contains(key))
            continue;
        if (key == QLatin1String("font")) {
            all[key] = i.value().toString().left(120).remove(QLatin1Char('\n'));
        } else if (words.contains(key)) {
            if (words[key].contains(value))
                all[key] = value;
        } else if (numbers.contains(key)) {
            bool ok = false;
            const double n = i.value().toDouble(&ok);
            if (ok && n == n)
                all[key] = qBound(numbers[key].first, n, numbers[key].second);
        } else if (colour.match(value).hasMatch() || (value.isEmpty() && key != QLatin1String("folder")) || (value == QLatin1String("auto") && key != QLatin1String("folder") && key != QLatin1String("tint"))) {
            all[key] = value;
        }
    }
    return all;
}

/** A mode of TuxStyle, in the words of this window. How the system looks around it, and how transparent every window is, TuxStyle does by itself. */
QVariantMap Style::fromMode(const QVariantMap &mode)
{
    QVariantMap look;
    for (const char *key : {"scheme", "paper", "accent", "base", "tint", "folder", "border", "width", "icons_r", "icons_o", "lines_c", "lines_w", "lines_s"})
        if (mode.contains(QLatin1String(key)) && !mode[QLatin1String(key)].isNull())
            look.insert(QLatin1String(key), mode[QLatin1String(key)]);
    const auto take = [&](const char *from, const char *to) { const QVariant v = mode.value(QLatin1String(from)); if (!v.isNull() && v.toString() != QLatin1String("none") && !v.toString().isEmpty()) look.insert(QLatin1String(to), v); };
    take("curve", "curve");
    take("tx", "ink");
    take("hem", "line");
    take("hem_w", "rim");
    take("hem_o", "line_o");
    look.insert(QStringLiteral("glyph"), mode.value(QStringLiteral("lines")).toString().isEmpty() ? QStringLiteral("auto") : mode.value(QStringLiteral("lines")).toString());
    return clean(look);
}

void Style::read()
{
    QFileInfo folder(QFileInfo(m_file).path());
    if (folder.isDir() && !m_watch.directories().contains(folder.filePath()))
        m_watch.addPath(folder.filePath());
    if (QFileInfo::exists(m_file) && !m_watch.files().contains(m_file))
        m_watch.addPath(m_file);
    const QVariantMap all = QJsonDocument::fromJson(text(m_file)).object().toVariantMap();
    // "worn" is what the system wears; before 0.7.0 there was only the mode being edited
    const QVariantMap worn = all.contains(QStringLiteral("worn")) ? all[QStringLiteral("worn")].toMap() : all[QStringLiteral("before")].toMap().isEmpty() ? QVariantMap() : all[QStringLiteral("mode")].toMap();
    m_worn = worn;
    settle();
}

void Style::settle()
{
    const QVariantMap look = follows() ? fromMode(m_worn) : m_own;
    if (look != m_look) {
        for (const char *key : {"icons", "base", "tint", "folder", "border", "width", "icons_r", "icons_o"})
            if (look[QLatin1String(key)] != m_look[QLatin1String(key)]) {  // the pictures are only asked for again when they are others
                m_done.clear();
                ++m_turn;
                break;
            }
        m_look = look;
    }
    emit changed();
}

void Style::put(const State &state)
{
    m_own = state.own;
    m_had = state.had;
    m_follow = state.follow;
    m_settings.setValue(QStringLiteral("follow"), m_follow);
    if (m_had)
        m_settings.setValue(QStringLiteral("look"), QString::fromUtf8(QJsonDocument(QJsonObject::fromVariantMap(m_own)).toJson(QJsonDocument::Compact)));
    else
        m_settings.remove(QStringLiteral("look"));
    settle();
}

/** Before each change. While the same bar is being moved it is one change only. */
void Style::remember(const QString &what)
{
    if (what != m_last || !m_since.isValid() || m_since.elapsed() > 900) {
        m_past.append(now());
        if (m_past.size() > 60)
            m_past.removeFirst();
    }
    m_last = what;
    m_since.start();
    m_next.clear();
}

void Style::step(QList<State> &from, QList<State> &to)
{
    if (from.isEmpty())
        return;
    to.append(now());
    m_last.clear();
    put(from.takeLast());
}

void Style::setFollows(bool on)
{
    if (on == m_follow)
        return;
    remember(QStringLiteral("follow"));
    if (!on && !m_had && worn())  // the own look starts from what was being seen
        put({fromMode(m_worn), true, false});
    else
        put({m_own, m_had, on});
}

void Style::change(const QVariantMap &what)
{
    remember(QStringList(what.keys()).join(QLatin1Char(' ')));
    QVariantMap next = follows() ? fromMode(m_worn) : m_own;
    if (what.contains(QStringLiteral("tint")))  // the main colour takes everything; what is chosen after it stays apart
        for (const char *key : {"border", "accent", "paper", "line", "glyph"})
            if (next[QLatin1String(key)].toString().startsWith(QLatin1Char('#')))
                next[QLatin1String(key)] = QStringLiteral("auto");
    next.insert(what);
    put({clean(next), true, worn() ? false : m_follow});
}

void Style::reset()
{
    remember(QStringLiteral("reset"));
    put({plain(), false, true});
}

bool Style::open() const { return installed() && QProcess::startDetached(program(), {}); }

QByteArray Style::icon(const QString &names)
{
    if (m_look.value(QStringLiteral("icons")) == QLatin1String("system") && !names.contains(QLatin1Char('@')))
        return {};
    const auto done = m_done.constFind(names);
    if (done != m_done.constEnd())
        return *done;
    QByteArray svg;
    const auto all = names.section(QLatin1Char('@'), 0, 0).split(QLatin1Char(','));
    QVariantMap look = m_look;
    if (const QString base = names.section(QLatin1Char('@'), 1); !base.isEmpty()) {
        look[QStringLiteral("base")] = base;
        const QString border = look[QStringLiteral("border")].toString();
        look[QStringLiteral("border")] = base == QLatin1String("colorful") ? QString() : border.isEmpty() ? QStringLiteral("auto") : border;
    }
    for (const QString &one : all) {
        const auto art = m_art.constFind(m_names.value(one));
        if (art == m_art.constEnd())
            continue;
        const QJSValue made = m_paint.call({art->first, art->second, m_engine.toScriptValue(look)});
        if (made.isError())
            qWarning("icon %s: %s", qPrintable(one), qPrintable(made.toString()));
        else
            svg = made.toString().toUtf8();
        break;
    }
    m_done.insert(names, svg);
    return svg;
}

/** The program is taken from its latest release and checked by get-tuxstyle.py, that tells how it goes in lines. */
void Style::install()
{
    if (!m_step.isEmpty())
        return;
    m_step = QStringLiteral("look");
    m_part = 0;
    emit installChanged();
    auto *work = new QProcess(this);
    auto *problem = new QString;
    connect(work, &QProcess::readyReadStandardOutput, this, [this, work, problem] {
        while (work->canReadLine()) {
            const QString line = QString::fromUtf8(work->readLine()).trimmed();
            const QString word = line.section(QLatin1Char(' '), 0, 0), rest = line.section(QLatin1Char(' '), 1);
            if (word == QLatin1String("part"))
                m_part = rest.toDouble();
            else if (word == QLatin1String("step"))
                m_step = rest;
            else if (word == QLatin1String("problem"))
                *problem = rest;
        }
        emit installChanged();
    });
    const auto end = [this, work, problem](bool ok) {
        const QString why = ok ? QString() : problem->isEmpty() ? QStringLiteral("failed") : *problem;
        delete problem;
        work->deleteLater();
        m_step.clear();
        read();
        emit installChanged();
        emit installEnded(why);
    };
    connect(work, &QProcess::finished, this, [end](int code, QProcess::ExitStatus status) { end(code == 0 && status == QProcess::NormalExit); });
    connect(work, &QProcess::errorOccurred, this, [problem, end](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            *problem = QStringLiteral("python");
            end(false);
        }
    });
    work->setProcessChannelMode(QProcess::ForwardedErrorChannel);
    work->start(QStringLiteral("python3"), {QStringLiteral("-I"), QStringLiteral("-u"), QStringLiteral("-c"), QString::fromUtf8(text(QStringLiteral(":/get-tuxstyle.py")))});
}
