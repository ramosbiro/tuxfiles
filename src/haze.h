#pragma once
#include <QObject>
#include <QTimer>

class QWindow;

/** What is behind the window, blurred. The desktop does it: with TuxGlass each program has a strength of its own; the blur of KWin only goes on and off. */
class Haze : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString kind MEMBER m_kind CONSTANT)  // "strength", "plain" or nothing
public:
    explicit Haze(QObject *parent = nullptr);
    Q_INVOKABLE void set(QObject *window, int part);  // from 0 to 100; -1: as TuxStyle says

private:
    void write();
    QString m_kind;
    QTimer m_soon;
    int m_part = -1;
    void (*m_blur)(QWindow *, bool, const QRegion &) = nullptr;
};
