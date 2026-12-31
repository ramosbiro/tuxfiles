#pragma once
#include <QFileSystemWatcher>
#include <QHash>
#include <QJSEngine>
#include <QObject>
#include <QSettings>
#include <QTimer>
#include <QVariantMap>

/** How the window looks: as the mode in use in TuxStyle, or in a way of its own. The drawings of the icons, and the code that paints them, are the ones of TuxStyle. */
class Style : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap look READ look NOTIFY changed)
    Q_PROPERTY(QVariantMap own READ own NOTIFY changed)
    Q_PROPERTY(bool follows READ follows WRITE setFollows NOTIFY changed)
    Q_PROPERTY(bool installed READ installed NOTIFY changed)   // TuxStyle is in this computer
    Q_PROPERTY(bool worn READ worn NOTIFY changed)             // and has dressed it
    Q_PROPERTY(QString mode READ mode NOTIFY changed)          // the name of its mode
    Q_PROPERTY(int turn MEMBER m_turn NOTIFY changed)          // another number for each look, so that the pictures are asked for again
    Q_PROPERTY(QString installing MEMBER m_step NOTIFY installChanged)
    Q_PROPERTY(double part MEMBER m_part NOTIFY installChanged)
public:
    explicit Style(const QString &config = QString(), QObject *parent = nullptr);
    static Style *self;

    QVariantMap look() const { return m_look; }
    QVariantMap own() const { return m_own; }
    bool follows() const { return m_follow && worn(); }
    bool worn() const { return !m_worn.isEmpty() && installed(); }
    bool installed() const { return !program().isEmpty(); }
    QString mode() const { return m_worn.value(QStringLiteral("name")).toString(); }
    void setFollows(bool on);
    Q_INVOKABLE void change(const QVariantMap &what);   // of the own look
    Q_INVOKABLE void reset();
    Q_INVOKABLE bool open() const;
    Q_INVOKABLE void install();
    QByteArray icon(const QString &names);              // the drawing, or nothing when there is none with these names
    QStringList names() const { return m_names.keys(); }
    static QVariantMap plain();
    static QVariantMap clean(const QVariantMap &given);
    static QVariantMap fromMode(const QVariantMap &mode);

signals:
    void changed();
    void installChanged();
    void installEnded(const QString &problem);

private:
    static QString program();
    void read();
    void settle();
    QVariantMap m_own, m_worn, m_look;
    bool m_follow = true, m_had = false;
    int m_turn = 0;
    QString m_file, m_step;
    double m_part = 0;
    QFileSystemWatcher m_watch;
    QTimer m_soon;
    QSettings m_settings;
    QJSEngine m_engine;
    QJSValue m_paint;
    QHash<QString, QString> m_names;
    QHash<QString, std::pair<QString, bool>> m_art;
    QHash<QString, QByteArray> m_done;
};
