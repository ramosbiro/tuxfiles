#pragma once
#include <QDBusObjectPath>
#include <QHash>
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QVariantList>

/** The disks and the network folders of this computer, and how full each one is. */
class Places : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList list READ list NOTIFY changed)
public:
    explicit Places(QObject *parent = nullptr);
    ~Places() override;
    QVariantList list() const { return m_list; }
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void mount(const QString &id);
    Q_INVOKABLE void unmount(const QString &id);  // and lets the disk go, when it can be taken out

    Q_INVOKABLE void unlock(const QString &id);   // what only root reads: the system asks for the password, and it is open until this window closes

signals:
    void changed();
    void locked(const QString &id);               // it is there, but only root reads it
    void mounted(const QString &id, const QString &path);
    void unmounted(const QString &id);
    void failed(const QString &why);

private slots:
    void soon() { m_soon.start(); }

private:
    QVariantMap find(const QString &id) const;
    QVariantList m_list;
    QTimer m_soon, m_often;
    int m_turn = 0;
    QHash<QString, QProcess *> m_keys;
};
