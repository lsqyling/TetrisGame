#ifndef RENDERVIEWS_H
#define RENDERVIEWS_H

#include "GameEngine.h"

#include <QElapsedTimer>
#include <QList>
#include <QPointer>
#include <QQuickPaintedItem>
#include <QTimer>
#include <QVector>

// Custom-painted GPU-composited views. QML owns layout and widgets only;
// playfield contents, ghost, previews, line flash and backdrop art are C++.
class BoardView : public QQuickPaintedItem
{
    Q_OBJECT
    Q_PROPERTY(GameEngine *engine READ engine WRITE setEngine NOTIFY engineChanged)

public:
    explicit BoardView(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;
    GameEngine *engine() const { return m_engine.data(); }
    void setEngine(GameEngine *engine);

signals:
    void engineChanged();

private slots:
    void onBoardChanged();
    void onLinesCleared(int count, const QList<int> &rows);
    void onFlashTick();

private:
    QPointer<GameEngine> m_engine;
    QTimer *m_flashTimer = nullptr;
    QElapsedTimer m_flashClock;
    QVector<int> m_flashRows;
    int m_flashDurationMs = 260;
};

class PiecePreviewView : public QQuickPaintedItem
{
    Q_OBJECT
    Q_PROPERTY(GameEngine *engine READ engine WRITE setEngine NOTIFY engineChanged)
    Q_PROPERTY(int mode READ mode WRITE setMode NOTIFY modeChanged)

public:
    explicit PiecePreviewView(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;
    GameEngine *engine() const { return m_engine.data(); }
    void setEngine(GameEngine *engine);
    int mode() const { return m_mode; }
    void setMode(int mode);

signals:
    void engineChanged();
    void modeChanged();

private:
    QPointer<GameEngine> m_engine;
    int m_mode = 0; // 0 = next queue, 1 = hold slot
};

class BackdropView : public QQuickPaintedItem
{
    Q_OBJECT

public:
    explicit BackdropView(QQuickItem *parent = nullptr);
    void paint(QPainter *painter) override;
};

#endif // RENDERVIEWS_H
