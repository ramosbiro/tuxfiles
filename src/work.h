#pragma once
#include <QElapsedTimer>
#include <QList>
#include <QMutex>
#include <QObject>
#include <QStringList>
#include <QThread>
#include <QTimer>
#include <QVariantMap>
#include <QWaitCondition>
#include <atomic>
#include <deque>

using Pairs = QList<std::pair<QString, QString>>;

/** What is to be done, one thing after the other. Nothing is ever written over without an answer, and what is replaced goes to the trash. */
struct Task {
    enum Kind { Copy, Move, Bin, Erase, Restore, Put } kind = Copy;  // Put: each one to an exact place, what undoing needs
    QStringList from;
    QString to;
    Pairs pairs;
    bool undoing = false;
};

/** What was done, to be undone. */
struct Done {
    QString name;       // copy, move, trash, rename, create
    Pairs moved;        // where it was, where it is
    QStringList made;   // new things
};

class Work : public QThread
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool paused READ paused WRITE setPaused NOTIFY changed)
    Q_PROPERTY(QString doing READ doing NOTIFY changed)
    Q_PROPERTY(QString file READ file NOTIFY changed)
    Q_PROPERTY(double part READ part NOTIFY changed)
    Q_PROPERTY(qint64 speed MEMBER m_speed NOTIFY changed)
    Q_PROPERTY(qint64 left READ left NOTIFY changed)
    Q_PROPERTY(int waiting READ waiting NOTIFY changed)
    Q_PROPERTY(QString undoName READ undoName NOTIFY undoChanged)
public:
    explicit Work(QObject *parent = nullptr);
    ~Work() override;

    Q_INVOKABLE void copy(const QStringList &from, const QString &to) { add({Task::Copy, from, to, {}, false}); }
    Q_INVOKABLE void move(const QStringList &from, const QString &to) { add({Task::Move, from, to, {}, false}); }
    Q_INVOKABLE void bin(const QStringList &from) { add({Task::Bin, from, {}, {}, false}); }
    Q_INVOKABLE void erase(const QStringList &from) { add({Task::Erase, from, {}, {}, false}); }  // for ever: whoever calls has asked
    Q_INVOKABLE void restore(const QStringList &from) { add({Task::Restore, from, {}, {}, false}); }
    Q_INVOKABLE QString rename(const QString &path, const QString &name);  // "" when it worked, or what went wrong
    Q_INVOKABLE QString create(const QString &folder, const QString &name, bool file);  // the path of what was made, or ""
    Q_INVOKABLE void undo();
    Q_INVOKABLE void answer(const QString &what, bool all);  // replace, skip, both, stop
    Q_INVOKABLE void stop();

    bool busy() const { return m_busy; }
    bool paused() const { return m_paused; }
    void setPaused(bool on);
    QString doing() const;
    QString file() const;
    double part() const;
    qint64 left() const;
    int waiting() const;
    QString undoName() const { return m_done.isEmpty() ? QString() : m_done.last().name; }
    void add(const Task &task);

    static QString freeName(const QString &path);  // "photo (2).jpg"

signals:
    void changed();
    void undoChanged();
    void asked(const QVariantMap &what);
    void finished(const QString &kind, const QStringList &places, const QStringList &errors);

protected:
    void run() override;

private:
    enum class Say { Replace, Skip, Both, Stop };
    void perform(const Task &task);
    void count(const QString &path, dev_t device);
    bool place(const QString &from, QString to, bool move, bool ask);
    bool copyTree(const QString &from, const QString &to, bool move);
    bool copyFile(const QString &from, const QString &to, const struct stat &info);
    bool eraseTree(const QString &path, dev_t device);
    QString toBin(const QString &path);
    bool wait();  // false: to stop
    Say ask(const QString &from, const QString &to);
    void fail(const QString &path, int why);
    void fail(const QString &path, const QString &why);
    void note(const QString &name);
    void remember(const Done &done);

    mutable QMutex m_lock;
    QWaitCondition m_wake;
    std::deque<Task> m_tasks;
    QList<Done> m_done;
    QString m_file, m_answer;
    Task::Kind m_kind = Task::Copy;
    bool m_all = false, m_quit = false;
    Say m_always = Say::Skip;
    bool m_same = false;
    std::atomic<bool> m_busy{false}, m_paused{false}, m_stop{false};
    std::atomic<qint64> m_total{0}, m_made{0}, m_items{0}, m_itemsMade{0};
    qint64 m_speed = 0, m_before = 0;
    QTimer m_tick;
    QElapsedTimer m_clock;
    Done m_now;
    QStringList m_errors, m_places;
};
