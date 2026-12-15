#ifndef GAMEENGINE_H
#define GAMEENGINE_H

#include "TetrisCore.h"

#include <QElapsedTimer>
#include <QList>
#include <QObject>
#include <QString>

class QTimer;

// QML-facing adapter around the pure TetrisCore. It owns the high-resolution
// frame clock, turns rules events into presentation/audio signals, and exposes
// ready-made display strings so QML stays declarative and computation-light.
class GameEngine : public QObject
{
    Q_OBJECT

    Q_PROPERTY(int score READ score NOTIFY scoreChanged)
    Q_PROPERTY(int bestScore READ bestScore NOTIFY bestScoreChanged)
    Q_PROPERTY(int level READ level NOTIFY levelChanged)
    Q_PROPERTY(int lines READ lines NOTIFY linesChanged)
    Q_PROPERTY(int goalLines READ goalLines CONSTANT)
    Q_PROPERTY(double levelProgress READ levelProgress NOTIFY progressChanged)
    Q_PROPERTY(double totalProgress READ totalProgress NOTIFY progressChanged)
    Q_PROPERTY(int gravityMs READ gravityMs NOTIFY levelChanged)
    Q_PROPERTY(QString levelDisplay READ levelDisplay NOTIFY levelChanged)
    Q_PROPERTY(QString levelStageDisplay READ levelStageDisplay NOTIFY levelChanged)
    Q_PROPERTY(QString linesCountDisplay READ linesCountDisplay NOTIFY linesChanged)
    Q_PROPERTY(QString linesGoalDisplay READ linesGoalDisplay NOTIFY linesChanged)
    Q_PROPERTY(QString speedDisplay READ speedDisplay NOTIFY levelChanged)
    Q_PROPERTY(QString speedValue READ speedValue NOTIFY levelChanged)
    Q_PROPERTY(QString goalHint READ goalHint NOTIFY progressChanged)

    Q_PROPERTY(int phase READ phaseInt NOTIFY phaseChanged)
    Q_PROPERTY(bool ready READ ready NOTIFY phaseChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY phaseChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY phaseChanged)
    Q_PROPERTY(bool gameOver READ gameOver NOTIFY phaseChanged)
    Q_PROPERTY(bool gameWon READ gameWon NOTIFY phaseChanged)
    Q_PROPERTY(int overlay READ overlay NOTIFY phaseChanged)
    Q_PROPERTY(QString primaryLabel READ primaryLabel NOTIFY phaseChanged)
    Q_PROPERTY(QString overlayBadge READ overlayBadge NOTIFY phaseChanged)
    Q_PROPERTY(QString overlayTitle READ overlayTitle NOTIFY phaseChanged)
    Q_PROPERTY(QString overlaySubtitle READ overlaySubtitle NOTIFY phaseChanged)
    Q_PROPERTY(QString overlayKeyboardHint READ overlayKeyboardHint NOTIFY phaseChanged)

    Q_PROPERTY(QString notice READ notice NOTIFY noticeChanged)
    Q_PROPERTY(int noticeKind READ noticeKind NOTIFY noticeChanged)

public:
    enum Phase { Ready = 0, Playing = 1, Paused = 2, GameOver = 3, Won = 4 };
    Q_ENUM(Phase)

    explicit GameEngine(QObject *parent = nullptr);
    ~GameEngine() override;

    int score() const { return m_core.score(); }
    int bestScore() const { return m_bestScore; }
    int level() const { return m_core.level(); }
    int lines() const { return m_core.lines(); }
    int goalLines() const { return tetris::TetrisCore::GoalLines; }
    double levelProgress() const { return m_core.levelProgress(); }
    double totalProgress() const { return m_core.totalProgress(); }
    int gravityMs() const { return m_core.gravityMs(); }

    QString levelDisplay() const;
    QString levelStageDisplay() const;
    QString linesCountDisplay() const;
    QString linesGoalDisplay() const;
    QString speedDisplay() const;
    QString speedValue() const;
    QString goalHint() const;

    Phase phase() const { return static_cast<Phase>(static_cast<int>(m_core.phase())); }
    int phaseInt() const { return static_cast<int>(phase()); }
    bool ready() const { return phase() == Ready; }
    bool playing() const { return phase() == Playing; }
    bool paused() const { return phase() == Paused; }
    bool gameOver() const { return phase() == GameOver; }
    bool gameWon() const { return phase() == Won; }
    int overlay() const;
    QString primaryLabel() const;
    QString overlayBadge() const;
    QString overlayTitle() const;
    QString overlaySubtitle() const;
    QString overlayKeyboardHint() const;

    QString notice() const { return m_notice; }
    int noticeKind() const { return m_noticeKind; }

    const tetris::TetrisCore &core() const { return m_core; }

    Q_INVOKABLE void startGame();
    Q_INVOKABLE void restartGame() { startGame(); }
    Q_INVOKABLE void primaryAction();
    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void rotateClockwise();
    Q_INVOKABLE void rotateCounterClockwise();
    Q_INVOKABLE void rotatePiece() { rotateClockwise(); } // legacy shortcut
    Q_INVOKABLE void hardDrop();
    Q_INVOKABLE void holdPiece();
    Q_INVOKABLE void setLeftHeld(bool held);
    Q_INVOKABLE void setRightHeld(bool held);
    Q_INVOKABLE void setSoftDropHeld(bool held);
    Q_INVOKABLE void releaseAllInputs();

signals:
    void scoreChanged();
    void bestScoreChanged();
    void levelChanged();
    void linesChanged();
    void progressChanged();
    void phaseChanged();
    void noticeChanged();
    void boardChanged();
    void previewChanged();

    void linesCleared(int count, const QList<int> &rows);
    void pieceRotated();
    void pieceLocked();
    void hardDropped();
    void pieceHeld();
    void levelUp(int level);
    void gameOverReached();
    void victoryReached();

private slots:
    void onFrameTick();
    void onNoticeTimeout();

private:
    void drainCoreEvents();
    void refreshProperties(bool boardDirty, bool previewDirty);
    void showNotice(const QString &text, int kind);
    void clearNotice();
    void loadBestScore();
    void saveBestScore() const;

    tetris::TetrisCore m_core;
    QTimer *m_frameTimer = nullptr;
    QElapsedTimer m_frameClock;
    QTimer *m_noticeTimer = nullptr;

    int m_cachedScore = 0;
    int m_cachedLevel = 1;
    int m_cachedLines = 0;
    int m_cachedPhase = 0;
    int m_bestScore = 0;

    QString m_notice;
    int m_noticeKind = 0;
};

#endif // GAMEENGINE_H
