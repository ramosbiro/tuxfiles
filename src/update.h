#pragma once
#include <QObject>
#include <QSettings>
#include <functional>

/** A newer version of this program. The copy in the home folder is replaced by itself, and the next window is already the new one;
    a package of the system needs the password, so there a button does it. */
class Update : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString state READ state NOTIFY changed)      // "", looking, downloading, latest, ready (a button), installing, done (the next window), page (only on the page), failed
    Q_PROPERTY(QString version READ version NOTIFY changed)  // the one that was found
    Q_PROPERTY(bool own READ own CONSTANT)                   // whether it can come in by itself
    Q_PROPERTY(bool on READ on WRITE turn NOTIFY changed)
public:
    explicit Update(const QString &now, const QString &build, QObject *parent = nullptr);
    QString state() const { return m_state; }
    QString version() const { return m_version; }
    bool own() const { return m_kind == QLatin1String("home"); }
    bool on() const { return m_settings.value(QStringLiteral("updates"), true).toBool(); }
    void turn(bool on);
    void start();  // from now on, every hour while the window is open
    Q_INVOKABLE void look(bool asked = true);
    Q_INVOKABLE void install();

    struct Found { QString version, name, sum; };
    static Found newest(const QByteArray &sums, const QString &kind, const QString &build);
    static bool newer(const QString &one, const QString &other);
    static QString unpack(const QString &archive, const QString &version, const QString &home);  // "" when it worked

signals:
    void changed();

private:
    void set(const QString &state, const QString &version = {});
    void get(const QString &name, qint64 most, const std::function<void(const QByteArray &, bool)> &then);
    void bring(const Found &found, bool asked);
    static QString kind(const QString &build);
    QString m_now, m_build, m_kind, m_state, m_version;
    Found m_found;
    QSettings m_settings;
};
