#pragma once
#include <QColor>
#include <QObject>
#include <QQuickImageProvider>
#include <QSettings>
#include <QStringList>
#include <QTemporaryDir>
#include <QVariantMap>

class App : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap texts MEMBER m_texts NOTIFY textsChanged)
    Q_PROPERTY(QVariantMap languages MEMBER m_languages CONSTANT)
    Q_PROPERTY(QString qt READ qt CONSTANT)
    Q_PROPERTY(QString home READ home CONSTANT)
    Q_PROPERTY(QVariantList folders READ folders CONSTANT)
    Q_PROPERTY(QStringList cut MEMBER m_cut NOTIFY clipboardChanged)
    Q_PROPERTY(bool canPaste READ canPaste NOTIFY clipboardChanged)
    Q_PROPERTY(QStringList start MEMBER m_start CONSTANT)
    Q_PROPERTY(QString version READ version CONSTANT)
public:
    explicit App(const QStringList &start, QObject *parent = nullptr);
    QString home() const;
    QVariantList folders() const;
    bool canPaste() const;
    QString version() const;
    QString qt() const { return QString::fromLatin1(qVersion()); }

    Q_INVOKABLE void put(const QStringList &paths, bool cut);
    Q_INVOKABLE QVariantMap take();              // {paths, cut}
    Q_INVOKABLE void copyText(const QString &text) const;
    Q_INVOKABLE bool open(const QString &path) const;
    Q_INVOKABLE QVariantMap programs(const QStringList &paths) const;  // {type, name, fit, all}: each program as {id, name, about, icon, usual}
    Q_INVOKABLE bool openWith(const QString &id, const QStringList &paths, bool always);
    Q_INVOKABLE QVariantMap peek(const QString &path) const;    // what the preview shows: {kind, text, more}
    Q_INVOKABLE void page(const QString &path, int number);     // of a PDF, as a picture: paged()
    Q_INVOKABLE void drag(QObject *from, const QStringList &paths, const QString &icon);  // it ends when it is let go
    Q_INVOKABLE QStringList local(const QVariantList &urls) const;
    Q_INVOKABLE int keys() const;                                // the ones held now
    Q_INVOKABLE bool terminal(const QString &folder) const;
    Q_INVOKABLE QString size(double bytes) const;
    Q_INVOKABLE QString date(double when) const;
    Q_INVOKABLE QUrl url(const QString &path) const;
    Q_INVOKABLE QString reach(const QString &typed, const QString &from) const;  // the folder that was written, or ""
    Q_INVOKABLE QString parentOf(const QString &path) const;
    Q_INVOKABLE QVariantMap details(const QString &path) const;
    Q_INVOKABLE QVariant setting(const QString &key, const QVariant &plain) const;
    Q_INVOKABLE void keep(const QString &key, const QVariant &value);
    Q_INVOKABLE void speak(const QString &language);  // "": the one of the system
    Q_INVOKABLE void web(const QString &address) const;
    Q_INVOKABLE void look();  // whether there is a newer version

signals:
    void clipboardChanged();
    void textsChanged();
    void paged(const QString &path, int number, const QString &picture);
    void looked(const QString &version, const QString &problem);

private:
    QVariantMap m_texts, m_languages;
    QStringList m_cut, m_start;
    QTemporaryDir m_pages;
    mutable QSettings m_settings;
};

/** The icon of the theme in use: "names of it, the first that exists". */
class Icons : public QQuickImageProvider
{
public:
    Icons() : QQuickImageProvider(QQuickImageProvider::Pixmap) {}
    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &wanted) override;
};

/** The line icons of the window: "name/colour". */
class Glyphs : public QQuickImageProvider
{
public:
    Glyphs();
    QImage requestImage(const QString &id, QSize *size, const QSize &wanted) override;
private:
    QHash<QString, QStringList> m_shapes;
};
