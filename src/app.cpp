#include "app.h"
#include "programs.h"
#include "style.h"
#include <QClipboard>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QDrag>
#include <QFont>
#include <QImageReader>
#include <QRegularExpression>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QMimeData>
#include <QMimeDatabase>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPainter>
#include <QPalette>
#include <QProcess>
#include <QStandardPaths>
#include <QStringDecoder>
#include <QSvgRenderer>
#include <QUrl>
#include <QVersionNumber>
#include <unistd.h>

static QJsonObject json(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()).object() : QJsonObject();
}

App::App(const QStringList &start, QObject *parent) : QObject(parent), m_settings(QStringLiteral("tuxfiles"), QStringLiteral("tuxfiles"))
{
    const QJsonObject all = json(QStringLiteral(":/texts.json"));
    for (auto i = all.begin(); i != all.end(); ++i)
        m_languages.insert(i.key(), i.value().toObject()[QLatin1String("language_name")].toString());
    speak(m_settings.value(QStringLiteral("language")).toString());
    for (QString one : start) {
        if (one.startsWith(QLatin1String("file:")))
            one = QUrl(one).toLocalFile();
        m_start.append(one == QLatin1String("trash:") || one == QLatin1String("computer:") || one == QLatin1String("settings:") ? one : QFileInfo(one).absoluteFilePath());
    }
    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this, [this] {
        const QMimeData *m = QGuiApplication::clipboard()->mimeData();
        if (!m_cut.isEmpty() && (!m || !m->data(QStringLiteral("application/x-kde-cutselection")).startsWith('1')))
            m_cut.clear();
        emit clipboardChanged();
    });
}

void App::speak(const QString &language)
{
    const QJsonObject all = json(QStringLiteral(":/texts.json"));
    m_texts = all[QLatin1String("en")].toObject().toVariantMap();
    QStringList wanted{language};
    if (language.isEmpty())
        wanted = QLocale::system().uiLanguages();
    for (const QString &one : std::as_const(wanted)) {
        const QString code = one.section(QLatin1Char('-'), 0, 0).section(QLatin1Char('_'), 0, 0);
        if (all.contains(code)) {
            m_texts.insert(all[code].toObject().toVariantMap());
            break;
        }
    }
    m_settings.setValue(QStringLiteral("language"), language);
    emit textsChanged();
}

void App::web(const QString &address) const { QDesktopServices::openUrl(QUrl(address)); }

void App::look()
{
    auto *net = new QNetworkAccessManager(this);
    net->setTransferTimeout(20000);
    QNetworkRequest ask(QUrl(QStringLiteral("https://api.github.com/repos/ramosbiro/tuxfiles/releases/latest")));
    ask.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("tuxfiles"));
    QNetworkReply *reply = net->get(ask);
    connect(reply, &QNetworkReply::finished, this, [this, net, reply] {
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        QString tag = QJsonDocument::fromJson(reply->read(1 << 20)).object()[QLatin1String("tag_name")].toString();
        if (tag.startsWith(QLatin1Char('v')))
            tag.remove(0, 1);
        const bool newer = QVersionNumber::compare(QVersionNumber::fromString(tag), QVersionNumber::fromString(version())) > 0;
        emit looked(newer ? tag : QString(), code == 200 || code == 404 ? QString() : reply->errorString());  // 404: nothing was released yet
        net->deleteLater();
    });
}

QString App::home() const { return QDir::homePath(); }
QString App::version() const { return QStringLiteral(VERSION); }

QVariantList App::folders() const
{
    QVariantList list{QVariantMap{{"name", "@home"}, {"path", home()}, {"glyph", "home"}}};
    const std::tuple<QStandardPaths::StandardLocation, const char *> all[] = {{QStandardPaths::DesktopLocation, "device-desktop"}, {QStandardPaths::DocumentsLocation, "file-text"}, {QStandardPaths::DownloadLocation, "download"}, {QStandardPaths::PicturesLocation, "photo"}, {QStandardPaths::MusicLocation, "music"}, {QStandardPaths::MoviesLocation, "video"}};
    for (const auto &[where, glyph] : all) {
        const QString path = QStandardPaths::writableLocation(where);
        if (path != home() && QFileInfo(path).isDir())
            list.append(QVariantMap{{"name", QFileInfo(path).fileName()}, {"path", path}, {"glyph", QLatin1String(glyph)}});
    }
    return list;
}

static QMimeData *carried(const QStringList &paths, bool cut)
{
    auto *m = new QMimeData;
    QList<QUrl> urls;
    QByteArray gnome = cut ? "cut" : "copy";
    for (const QString &one : paths) {
        urls.append(QUrl::fromLocalFile(one));
        gnome += '\n' + urls.last().toEncoded();
    }
    m->setUrls(urls);
    m->setText(paths.join(QLatin1Char('\n')));
    m->setData(QStringLiteral("x-special/gnome-copied-files"), gnome);  // so that the other file managers know it too
    m->setData(QStringLiteral("application/x-kde-cutselection"), cut ? "1" : "0");
    return m;
}

void App::put(const QStringList &paths, bool cut)
{
    QMimeData *m = carried(paths, cut);
    m_cut.clear();
    QGuiApplication::clipboard()->setMimeData(m);
    m_cut = cut ? paths : QStringList();
    emit clipboardChanged();
}

bool App::canPaste() const
{
    const QMimeData *m = QGuiApplication::clipboard()->mimeData();
    return m && m->hasUrls();
}

QVariantMap App::take()
{
    const QMimeData *m = QGuiApplication::clipboard()->mimeData();
    QStringList paths;
    if (!m)
        return {};
    const auto urls = m->urls();
    for (const QUrl &one : urls)
        if (one.isLocalFile())
            paths.append(QDir::cleanPath(one.toLocalFile()));
    const bool cut = m->data(QStringLiteral("application/x-kde-cutselection")).startsWith('1') || m->data(QStringLiteral("x-special/gnome-copied-files")).startsWith("cut");
    if (cut)
        QGuiApplication::clipboard()->clear();  // what was moved is no longer there
    return {{"paths", paths}, {"cut", cut}};
}

void App::copyText(const QString &text) const { QGuiApplication::clipboard()->setText(text); }
bool App::open(const QString &path) const { return QDesktopServices::openUrl(QUrl::fromLocalFile(path)); }

static QStringList types(const QStringList &paths)
{
    QStringList all;
    const QMimeDatabase base;
    for (const QString &one : paths)
        if (const QString type = base.mimeTypeForFile(one).name(); !all.contains(type))
            all.append(type);
    return all;
}

QVariantMap App::programs(const QStringList &paths) const
{
    const auto all = Programs::all();
    const QStringList kinds = types(paths);
    if (kinds.isEmpty())
        return {};
    QStringList fit = Programs::forType(kinds.first(), all);
    for (const QString &kind : kinds.mid(1)) {  // what opens all of them
        const QStringList other = Programs::forType(kind, all);
        fit.removeIf([&](const QString &id) { return !other.contains(id); });
    }
    const QString usual = Programs::usual(kinds.first(), all);
    const auto face = [&](const Program &p) { return QVariantMap{{"id", p.id}, {"name", p.name}, {"about", p.about}, {"icon", p.icon}, {"usual", p.id == usual}}; };
    QVariantList first, rest;
    for (const QString &id : std::as_const(fit))
        first.append(face(all[id]));
    QList<Program> others;
    for (const Program &p : all)
        if (p.shown && !fit.contains(p.id))
            others.append(p);
    std::sort(others.begin(), others.end(), [](const Program &a, const Program &b) { return a.name.localeAwareCompare(b.name) < 0; });
    for (const Program &p : std::as_const(others))
        rest.append(face(p));
    return {{"type", kinds.first()}, {"name", QMimeDatabase().mimeTypeForName(kinds.first()).comment()}, {"one", kinds.size() == 1}, {"fit", first}, {"all", rest}};
}

bool App::openWith(const QString &id, const QStringList &paths, bool always)
{
    const auto all = Programs::all();
    if (!all.contains(id) || paths.isEmpty())
        return false;
    const Program program = all[id];
    if (always)
        for (const QString &type : types(paths))
            QProcess::startDetached(QStringLiteral("xdg-mime"), {QStringLiteral("default"), id, type});
    bool good = true;
    for (QStringList words : Programs::commands(program, paths)) {
        if (program.terminal) {
            QString shell;
            for (const char *one : {"xdg-terminal-exec", "konsole", "ptyxis", "kgx", "gnome-terminal", "xfce4-terminal", "alacritty", "kitty", "foot", "xterm"})
                if (shell.isEmpty() && !QStandardPaths::findExecutable(QLatin1String(one)).isEmpty())
                    shell = QLatin1String(one);
            if (shell.isEmpty())
                return false;
            if (shell == QLatin1String("ptyxis") || shell == QLatin1String("kgx") || shell == QLatin1String("gnome-terminal"))
                words.prepend(QStringLiteral("--"));
            else if (shell != QLatin1String("xdg-terminal-exec") && shell != QLatin1String("kitty") && shell != QLatin1String("foot"))
                words.prepend(QStringLiteral("-e"));
            words.prepend(shell);
        }
        const QString what = words.takeFirst();
        good = QProcess::startDetached(what, words, QFileInfo(paths.first()).path()) && good;
    }
    return good;
}

QVariantMap App::peek(const QString &path) const
{
    const QFileInfo f(path);
    if (f.isDir())
        return {{"kind", "folder"}};
    const QMimeType type = QMimeDatabase().mimeTypeForFile(f);
    const QString name = type.name();
    if (name == QLatin1String("image/gif") || name == QLatin1String("image/webp"))
        return {{"kind", "moving"}};
    if (name.startsWith(QLatin1String("image/")) && !QImageReader::imageFormat(path).isEmpty())
        return {{"kind", "picture"}};
    if (name == QLatin1String("application/pdf"))
        return {{"kind", QStandardPaths::findExecutable(QStringLiteral("pdftoppm")).isEmpty() ? "none" : "pdf"}};
    if (name.startsWith(QLatin1String("video/")))
        return {{"kind", "video"}};
    if (name.startsWith(QLatin1String("audio/")))
        return {{"kind", "sound"}};
    if (!f.isFile())  // a pipe would never end
        return {{"kind", "none"}};
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {{"kind", "none"}, {"text", file.errorString()}};
    const QByteArray data = file.read(256 * 1024);
    if (data.contains('\0') || (!type.inherits(QStringLiteral("text/plain")) && !data.isEmpty() && name != QLatin1String("application/json") && !name.endsWith(QLatin1String("xml"))))
        return {{"kind", "none"}};
    QStringDecoder utf(QStringDecoder::Utf8, QStringDecoder::Flag::Stateless);
    QString text = utf.decode(data.left(data.size() < 256 * 1024 ? data.size() : data.lastIndexOf('\n')));
    if (utf.hasError())
        text = QString::fromLatin1(data);
    return {{"kind", "text"}, {"text", text}, {"more", file.size() > data.size()}};
}

void App::page(const QString &path, int number)
{
    auto *work = new QProcess(this);
    const QString to = m_pages.filePath(QStringLiteral("p%1-%2").arg(qHash(path)).arg(number));
    connect(work, &QProcess::finished, this, [this, work, path, number, to] { work->deleteLater(); emit paged(path, number, QFile::exists(to + QStringLiteral(".png")) ? to + QStringLiteral(".png") : QString()); });
    connect(work, &QProcess::errorOccurred, this, [this, work, path, number](QProcess::ProcessError e) { if (e == QProcess::FailedToStart) { work->deleteLater(); emit paged(path, number, QString()); } });
    const QString n = QString::number(number);
    work->start(QStringLiteral("pdftoppm"), {QStringLiteral("-png"), QStringLiteral("-singlefile"), QStringLiteral("-scale-to"), QStringLiteral("1600"), QStringLiteral("-f"), n, QStringLiteral("-l"), n, path, to});
}

void App::drag(QObject *from, const QStringList &paths, const QString &icon)
{
    if (paths.isEmpty())
        return;
    QDrag drag(from);
    QMimeData *m = carried(paths, false);
    drag.setMimeData(m);
    const qreal scale = qGuiApp->devicePixelRatio();
    QPixmap p(QSize(64, 64) * scale);
    p.setDevicePixelRatio(scale);
    p.fill(Qt::transparent);
    {
        QPainter paint(&p);
        QSize size;
        paint.drawPixmap(QRect(0, 0, 56, 56), Icons().requestPixmap(QStringLiteral("0/") + icon, &size, QSize(56, 56) * scale));
        if (paths.size() > 1) {
            const QString many = paths.size() > 999 ? QStringLiteral("999+") : QString::number(paths.size());
            QFont font = qGuiApp->font();
            font.setPixelSize(12);
            font.setBold(true);
            paint.setFont(font);
            const QRectF round(64 - 14 - many.size() * 7, 40, 13 + many.size() * 7, 22);
            paint.setRenderHint(QPainter::Antialiasing);
            paint.setPen(QPen(QColor(0, 0, 0, 120), 1));
            paint.setBrush(qGuiApp->palette().color(QPalette::Highlight));
            paint.drawRoundedRect(round, 11, 11);
            paint.setPen(Qt::white);
            paint.drawText(round, Qt::AlignCenter, many);
        }
    }
    drag.setPixmap(p);
    drag.setHotSpot(QPoint(20, 20));
    drag.exec(Qt::CopyAction | Qt::MoveAction | Qt::LinkAction, Qt::CopyAction);
}

QStringList App::local(const QVariantList &urls) const
{
    QStringList paths;
    for (const QVariant &one : urls)
        if (const QUrl url = one.toUrl(); url.isLocalFile())
            paths.append(QDir::cleanPath(url.toLocalFile()));
    return paths;
}

int App::keys() const { return int(QGuiApplication::queryKeyboardModifiers()); }

bool App::terminal(const QString &folder) const
{
    for (const char *one : {"xdg-terminal-exec", "konsole", "ptyxis", "kgx", "gnome-terminal", "xfce4-terminal", "alacritty", "kitty", "foot", "xterm"})
        if (!QStandardPaths::findExecutable(QLatin1String(one)).isEmpty() && QProcess::startDetached(QLatin1String(one), {}, folder))
            return true;
    return false;
}

QString App::size(double bytes) const { return QLocale().formattedDataSize(qint64(bytes), bytes < 1024 ? 0 : 1, QLocale::DataSizeTraditionalFormat); }

QString App::date(double when) const
{
    const QDateTime d = QDateTime::fromMSecsSinceEpoch(qint64(when));
    return QLocale().toString(d.date(), QLocale::ShortFormat) + QLatin1Char(' ') + QLocale().toString(d.time(), QLocale::ShortFormat);
}

QUrl App::url(const QString &path) const { return QUrl::fromLocalFile(path); }

QString App::reach(const QString &typed, const QString &from) const
{
    QString path = typed.trimmed();
    if (path == QLatin1String("trash:") || path == QLatin1String("computer:"))
        return path;
    if (path.startsWith(QLatin1String("file:")))
        path = QUrl(path).toLocalFile();
    if (path == QLatin1String("~") || path.startsWith(QLatin1String("~/")))
        path = home() + path.mid(1);
    const QFileInfo f(QDir(from.startsWith(QLatin1Char('/')) ? from : home()), path);
    return path.isEmpty() || !f.exists() ? QString() : QDir::cleanPath(f.isDir() ? f.absoluteFilePath() : f.absolutePath());
}

QString App::parentOf(const QString &path) const { return path.startsWith(QLatin1Char('/')) && path != QLatin1String("/") ? QFileInfo(path).path() : QString(); }

QVariantMap App::details(const QString &path) const
{
    const QFileInfo f(path);
    return {{"type", QMimeDatabase().mimeTypeForFile(f).comment()}, {"made", f.birthTime().isValid() ? f.birthTime().toMSecsSinceEpoch() : 0}, {"owner", f.ownerId() == getuid() ? QString() : f.owner()}, {"target", f.symLinkTarget()}, {"writable", f.isWritable()}, {"items", f.isDir() && f.isReadable() ? int(QDir(path).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).size()) : -1}};
}

QVariant App::setting(const QString &key, const QVariant &plain) const
{
    const QVariant v = m_settings.value(key, plain);
    return plain.typeId() == QMetaType::Bool ? QVariant(v.toBool()) : plain.canConvert<double>() && plain.typeId() != QMetaType::QString ? QVariant(v.toDouble()) : v;
}
void App::keep(const QString &key, const QVariant &value) { m_settings.setValue(key, value); }

QPixmap Icons::requestPixmap(const QString &asked, QSize *size, const QSize &wanted)
{
    const QString id = asked.section(QLatin1Char('/'), 1);  // first comes the turn of the look
    const int side = wanted.width() > 0 ? wanted.width() : 64;
    if (size)
        *size = QSize(side, side);
    const QByteArray ours = Style::self ? Style::self->icon(id) : QByteArray();
    if (!ours.isEmpty()) {
        QPixmap p(side, side);
        p.fill(Qt::transparent);
        QPainter painter(&p);
        QSvgRenderer(ours).render(&painter, QRectF(0, 0, side, side));
        return p;
    }
    QIcon icon;
    const auto names = id.split(QLatin1Char(','));
    if (id.startsWith(QLatin1Char('/')))  // some programs say where their picture is
        icon = QIcon(id);
    for (const QString &one : names)
        if (icon.isNull() && QIcon::hasThemeIcon(one))
            icon = QIcon::fromTheme(one);
    if (icon.isNull())
        icon = QIcon::fromTheme(id.startsWith(QLatin1String("folder")) || id.startsWith(QLatin1String("user-")) ? QStringLiteral("folder") : QStringLiteral("text-x-generic"));
    const QPixmap p = icon.pixmap(QSize(side, side), 1.0);
    if (size)
        *size = QSize(side, side);
    return p.isNull() ? QPixmap(1, 1) : p;
}

Glyphs::Glyphs() : QQuickImageProvider(QQuickImageProvider::Image)
{
    const QJsonObject all = json(QStringLiteral(":/glyphs.json"));
    for (auto i = all.begin(); i != all.end(); ++i)
        for (const QJsonValue v : i.value().toArray())
            m_shapes[i.key()].append(v.toString());
}

QImage Glyphs::requestImage(const QString &id, QSize *size, const QSize &wanted)
{
    const int side = wanted.width() > 0 ? wanted.width() : 48;
    const QString colour = QStringLiteral("#") + id.section(QLatin1Char('/'), 1, 1), detail = QStringLiteral("#") + id.section(QLatin1Char('/'), 2, 2);
    const QStringList shapes = m_shapes.value(id.section(QLatin1Char('/'), 0, 0));
    QByteArray svg = "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 24 24\">";
    const double more = id.section(QLatin1Char('/'), 3, 3).toDouble();
    for (int i = 0; i < shapes.size(); ++i)
        svg += (more ? "<path stroke-linejoin=\"round\" stroke-width=\"" + QByteArray::number(std::abs(more)) + "\" stroke=\"" + (i && detail.size() > 1 ? detail : colour).toUtf8() + "\" fill=\"" : QByteArray("<path fill=\"")) + (i && detail.size() > 1 ? detail : colour).toUtf8() + "\" d=\"" + shapes[i].toUtf8() + "\"/>";
    QImage image(side, side, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter p(&image);
    QSvgRenderer(svg + "</svg>").render(&p, QRectF(0, 0, side, side));
    if (size)
        *size = image.size();
    return image;
}
