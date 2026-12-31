#include "app.h"
#include "style.h"
#include <QClipboard>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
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
#include <QProcess>
#include <QStandardPaths>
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

void App::put(const QStringList &paths, bool cut)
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
