#pragma once
#include <QObject>
#include <QPointer>
#include <QProcess>
#include <QUrl>
#include <QVariantList>

/** Folders of other computers, by SMB and SFTP.
 *  A password goes to the server once and only once: who gets it wrong is asked again by the window, never tried again
 *  here, because a company locks the account after a few wrong ones. It is not kept anywhere. */
class Server : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList list READ list NOTIFY changed)  // the ones known: {url, name, kind, host, folder, user, domain, path}
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
public:
    explicit Server(QObject *parent = nullptr);
    ~Server() override;
    QVariantList list() const { return m_list; }
    bool busy() const { return m_busy; }
    static QVariantMap read(const QString &written);  // \\server\folder, smb://…, sftp://…, or only the server
    static QUrl address(const QVariantMap &where);
    Q_INVOKABLE QVariantMap split(const QString &written) const { return read(written); }
    Q_INVOKABLE void connectTo(const QVariantMap &where, const QString &password);
    Q_INVOKABLE void answer(bool yes);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void leave(const QString &url);
    Q_INVOKABLE void forget(const QString &url);

signals:
    void changed();
    void busyChanged();
    void connected(const QString &path);
    void left(const QString &path);
    void asked(const QString &question);                       // is it the right server?
    void failed(const QString &reason, const QString &detail); // password, tools, server

private:
    QProcess *run(const QString &program, const QStringList &words);
    void known();       // is it open already?
    void check();       // the password, once, before anybody else gets it
    void mount();
    void where();
    void inside(const QString &path);
    void byKio();
    void done(const QString &path);
    void fail(const QString &reason, const QString &detail = {});
    void put(const QString &url, const QString &path);
    QVariantList m_list;
    QVariantMap m_where;
    QString m_url, m_password;
    QPointer<QProcess> m_run;
    bool m_busy = false, m_sent = false;
    int m_turn = 0;
};
