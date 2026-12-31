#pragma once
#include <QElapsedTimer>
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
    Q_PROPERTY(QVariantMap plain READ plain CONSTANT)
    Q_PROPERTY(bool follows READ follows WRITE setFollows NOTIFY changed)
    Q_PROPERTY(bool installed READ installed NOTIFY changed)   // TuxStyle is in this computer
    Q_PROPERTY(bool worn READ worn NOTIFY changed)             // and has dressed it
    Q_PROPERTY(QString mode READ mode NOTIFY changed)          // the name of its mode
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY changed)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY changed)
    Q_PROPERTY(int turn MEMBER m_turn NOTIFY changed)          // another number when the icons change, so that the pictures are asked for again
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
    Q_INVOKABLE void change(const QVariantMap &what);   // of the own look, that starts from the one that is seen
    Q_INVOKABLE void undo() { step(m_past, m_next); }
    Q_INVOKABLE void redo() { step(m_next, m_past); }
    bool canUndo() const { return !m_past.isEmpty(); }
    bool canRedo() const { return !m_next.isEmpty(); }
    Q_INVOKABLE void reset();
    Q_INVOKABLE bool open() const;
    Q_INVOKABLE void install();
    QByteArray icon(const QString &names);              // the drawing, or nothing when there is none with these names; "folder@light" is how it would be in another style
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
    struct State { QVariantMap own; bool had, follow; };
    State now() const { return {m_own, m_had, m_follow}; }
    void put(const State &state);
    void remember(const QString &what);
    void step(QList<State> &from, QList<State> &to);
    QList<State> m_past, m_next;
    QString m_last;
    QElapsedTimer m_since;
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
