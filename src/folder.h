#pragma once
#include <QAbstractListModel>
#include <QFileSystemWatcher>
#include <QSet>
#include <QTimer>
#include <atomic>
#include <memory>

struct Entry {
    QString name, path, icon, kind, origin;  // origin: where it was, for what is in the trash
    qint64 size = 0, when = 0;               // when: milliseconds
    bool dir = false, link = false, hidden = false, picture = false;
    bool same(const Entry &o) const { return path == o.path && size == o.size && when == o.when && dir == o.dir && icon == o.icon; }
};

/** What is in a folder, in order, and what is selected in it. "trash:" is the trash. It is read in another thread: a slow disk stops nothing. */
class Folder : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString path READ path WRITE setPath NOTIFY pathChanged)
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY shownChanged)
    Q_PROPERTY(QString seek READ seek NOTIFY shownChanged)          // what is looked for in the folders inside, when it is
    Q_PROPERTY(bool within MEMBER m_within NOTIFY shownChanged)     // and inside the files
    Q_PROPERTY(QString sort READ sort WRITE setSort NOTIFY shownChanged)
    Q_PROPERTY(bool down MEMBER m_down WRITE setDown NOTIFY shownChanged)
    Q_PROPERTY(bool hidden MEMBER m_hidden WRITE setHidden NOTIFY shownChanged)
    Q_PROPERTY(bool reading MEMBER m_reading NOTIFY readingChanged)
    Q_PROPERTY(QString error MEMBER m_error NOTIFY readingChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int current MEMBER m_current NOTIFY currentChanged)
    Q_PROPERTY(int selected READ selected NOTIFY selectionChanged)
    Q_PROPERTY(qint64 selectedSize READ selectedSize NOTIFY selectionChanged)
public:
    enum Role { Name = Qt::UserRole + 1, Path, Icon, Size, When, Kind, Dir, Link, Hidden, Picture, Selected, Origin };
    explicit Folder(QObject *parent = nullptr);
    ~Folder() override { if (m_end) *m_end = true; }
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : int(m_shown.size()); }
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString path() const { return m_path; }
    QString filter() const { return m_filter; }
    QString sort() const { return m_sort; }
    int count() const { return int(m_shown.size()); }
    int selected() const { return int(m_selected.size()); }
    qint64 selectedSize() const;
    void setPath(const QString &path);
    void setFilter(const QString &text);
    QString seek() const { return m_seek; }
    Q_INVOKABLE void look(const QString &text, bool within = false);  // in all the folders inside; "" ends it
    void setSort(const QString &sort);
    void setDown(bool down);
    void setHidden(bool hidden);

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void pick(int row, bool toggle = false, bool range = false);
    Q_INVOKABLE void pickRows(const QList<int> &rows, bool more);
    Q_INVOKABLE void pickAll();
    Q_INVOKABLE void pickNone();
    Q_INVOKABLE void pickOther();
    Q_INVOKABLE void pickPaths(const QStringList &paths);  // as soon as they are there
    Q_INVOKABLE QStringList paths() const;           // the selected ones, in order
    Q_INVOKABLE QVariantMap at(int row) const;
    Q_INVOKABLE int find(const QString &start, int from) const;

    static constexpr int MOST = 5000;  // found: with more than this nobody looks at them
    static QList<Entry> read(const QString &path, QString *error);

signals:
    void pathChanged();
    void shownChanged();
    void readingChanged();
    void countChanged();
    void currentChanged();
    void selectionChanged();

private:
    void show(bool fresh);
    void search();
    QString m_seek;
    bool m_within = false;
    std::shared_ptr<std::atomic<bool>> m_end;
    void marked();
    QString m_path, m_filter, m_sort = QStringLiteral("name"), m_error;
    bool m_down = false, m_hidden = false, m_reading = false;
    int m_current = -1, m_anchor = -1;
    quint64 m_turn = 0;
    QList<Entry> m_all, m_shown;
    QSet<QString> m_selected, m_awaited;
    QFileSystemWatcher m_watch;
    QTimer m_soon;
};
