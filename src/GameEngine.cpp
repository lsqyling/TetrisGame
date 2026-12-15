#include "GameEngine.h"

#include <QCoreApplication>
#include <QSettings>
#include <QTimer>

#include <algorithm>

GameEngine::GameEngine(QObject *parent)
    : QObject(parent)
{
    m_frameTimer = new QTimer(this);
    m_frameTimer->setTimerType(Qt::PreciseTimer);
    m_frameTimer->setInterval(16);
    connect(m_frameTimer, &QTimer::timeout, this, &GameEngine::onFrameTick);

    m_noticeTimer = new QTimer(this);
    m_noticeTimer->setSingleShot(true);
    m_noticeTimer->setInterval(1250);
    connect(m_noticeTimer, &QTimer::timeout, this, &GameEngine::onNoticeTimeout);

    loadBestScore();
    m_core.reset(0);
    m_core.takeEvents();
    m_cachedScore = m_core.score();
    m_cachedLevel = m_core.level();
    m_cachedLines = m_core.lines();
    m_cachedPhase = phaseInt();
}

GameEngine::~GameEngine()
{
    saveBestScore();
}

void GameEngine::loadBestScore()
{
    if (QCoreApplication::organizationName().isEmpty()
        && QCoreApplication::applicationName().isEmpty())
        return;
    QSettings settings;
    m_bestScore = std::max(0, settings.value(QStringLiteral("highScore"), 0).toInt());
}

void GameEngine::saveBestScore() const
{
    if (m_bestScore <= 0)
        return;
    if (QCoreApplication::organizationName().isEmpty()
        && QCoreApplication::applicationName().isEmpty())
        return;
    QSettings settings;
    settings.setValue(QStringLiteral("highScore"), m_bestScore);
}

QString GameEngine::levelDisplay() const
{
    return QStringLiteral("%1").arg(level(), 2, 10, QLatin1Char('0'));
}

QString GameEngine::levelStageDisplay() const
{
    return tr("LV %1 / %2").arg(levelDisplay()).arg(tetris::TetrisCore::FinalLevel);
}

QString GameEngine::linesCountDisplay() const
{
    return QStringLiteral("%1").arg(lines(), 3, 10, QLatin1Char('0'));
}

QString GameEngine::linesGoalDisplay() const
{
    return tr("%1 / %2").arg(linesCountDisplay()).arg(goalLines());
}

QString GameEngine::speedDisplay() const
{
    return tr("%1 s / 格").arg(QString::number(gravityMs() / 1000.0, 'f', 2));
}

QString GameEngine::speedValue() const
{
    return tr("%1s").arg(QString::number(gravityMs() / 1000.0, 'f', 2));
}

QString GameEngine::goalHint() const
{
    const int remaining = m_core.linesToNextLevel();
    if (remaining <= 0)
        return tr("目标达成");
    if (level() >= tetris::TetrisCore::FinalLevel)
        return tr("再消 %1 行通关").arg(remaining);
    return tr("再消 %1 行晋级").arg(remaining);
}

int GameEngine::overlay() const
{
    switch (phase()) {
    case Ready: return 1;
    case Paused: return 2;
    case GameOver: return 3;
    case Won: return 4;
    case Playing: return 0;
    }
    return 0;
}

QString GameEngine::primaryLabel() const
{
    switch (phase()) {
    case Ready: return tr("开始游戏");
    case Playing: return tr("暂停游戏");
    case Paused: return tr("继续游戏");
    case GameOver:
    case Won: return tr("再来一局");
    }
    return {};
}

QString GameEngine::overlayBadge() const
{
    switch (phase()) {
    case Ready: return tr("READY · 准备就绪");
    case Paused: return tr("PAUSED · 已暂停");
    case GameOver: return tr("GAME OVER · 本局结束");
    case Won: return tr("MISSION COMPLETE · 全关达成");
    case Playing: return {};
    }
    return {};
}

QString GameEngine::overlayTitle() const
{
    switch (phase()) {
    case Ready: return tr("方块，就位。");
    case Paused: return tr("稍作停顿。");
    case GameOver: return tr("这次，差一点。");
    case Won: return tr("远征完成。");
    case Playing: return {};
    }
    return {};
}

QString GameEngine::overlaySubtitle() const
{
    switch (phase()) {
    case Ready: return tr("清空 150 行，穿越 15 个关卡");
    case Paused: return tr("节奏还在，准备好就继续");
    case GameOver: return tr("调整节奏，再来一次");
    case Won: return tr("15 个关卡全部完成，掌声属于你");
    case Playing: return {};
    }
    return {};
}

QString GameEngine::overlayKeyboardHint() const
{
    switch (phase()) {
    case Ready: return tr("ENTER 开始");
    case Paused: return tr("P / ESC 继续");
    case GameOver:
    case Won: return tr("ENTER 再来一局");
    case Playing: return {};
    }
    return {};
}

void GameEngine::startGame()
{
    clearNotice();
    m_core.begin(0);
    drainCoreEvents();
    m_frameClock.restart();
    if (phase() == Playing && !m_frameTimer->isActive())
        m_frameTimer->start();
}

void GameEngine::primaryAction()
{
    // The same button resumes a paused run and pauses an active one. Only
    // ready / finished states start a fresh game.
    if (phase() == Playing || phase() == Paused)
        togglePause();
    else
        startGame();
}

void GameEngine::togglePause()
{
    if (m_core.togglePause())
        drainCoreEvents();
}

void GameEngine::rotateClockwise()
{
    if (m_core.rotate(true))
        drainCoreEvents();
}

void GameEngine::rotateCounterClockwise()
{
    if (m_core.rotate(false))
        drainCoreEvents();
}

void GameEngine::hardDrop()
{
    if (m_core.hardDrop())
        drainCoreEvents();
}

void GameEngine::holdPiece()
{
    if (m_core.holdPiece())
        drainCoreEvents();
}

void GameEngine::setLeftHeld(bool held)
{
    m_core.setLeftHeld(held);
    drainCoreEvents();
}

void GameEngine::setRightHeld(bool held)
{
    m_core.setRightHeld(held);
    drainCoreEvents();
}

void GameEngine::setSoftDropHeld(bool held)
{
    m_core.setSoftDropHeld(held);
    drainCoreEvents();
}

void GameEngine::releaseAllInputs()
{
    m_core.releaseAllInputs();
}

void GameEngine::onFrameTick()
{
    if (phase() != Playing)
        return;
    const qint64 elapsedNs = m_frameClock.nsecsElapsed();
    m_frameClock.restart();
    int elapsedMs = static_cast<int>(elapsedNs / 1000000);
    elapsedMs = std::clamp(elapsedMs, 1, 50);
    m_core.advance(elapsedMs);
    drainCoreEvents();
}

void GameEngine::onNoticeTimeout()
{
    clearNotice();
}

void GameEngine::showNotice(const QString &text, int kind)
{
    m_notice = text;
    m_noticeKind = kind;
    m_noticeTimer->start();
    emit noticeChanged();
}

void GameEngine::clearNotice()
{
    m_noticeTimer->stop();
    if (m_notice.isEmpty() && m_noticeKind == 0)
        return;
    m_notice.clear();
    m_noticeKind = 0;
    emit noticeChanged();
}

void GameEngine::drainCoreEvents()
{
    const std::vector<tetris::TetrisCore::Event> events = m_core.takeEvents();
    bool boardDirty = false;
    bool previewDirty = false;
    bool heldEvent = false;
    int clearCount = 0;
    int clearPoints = 0;
    int newLevel = 0;
    bool victory = false;

    for (const auto &event : events) {
        switch (event.kind) {
        case tetris::TetrisCore::EventKind::Reset:
        case tetris::TetrisCore::EventKind::Started:
        case tetris::TetrisCore::EventKind::Spawn:
            boardDirty = true;
            previewDirty = true;
            break;
        case tetris::TetrisCore::EventKind::Moved:
            boardDirty = true;
            break;
        case tetris::TetrisCore::EventKind::Rotated:
            boardDirty = true;
            emit pieceRotated();
            break;
        case tetris::TetrisCore::EventKind::Locked:
            boardDirty = true;
            emit pieceLocked();
            break;
        case tetris::TetrisCore::EventKind::HardDropped:
            boardDirty = true;
            emit hardDropped();
            break;
        case tetris::TetrisCore::EventKind::LinesCleared: {
            boardDirty = true;
            clearCount = event.value;
            clearPoints = event.value2;
            QList<int> rows;
            rows.reserve(event.rowCount);
            for (int i = 0; i < event.rowCount; ++i)
                rows.append(event.rows[static_cast<size_t>(i)]);
            emit linesCleared(clearCount, rows);
            break;
        }
        case tetris::TetrisCore::EventKind::LevelUp:
            newLevel = event.value;
            emit levelUp(event.value);
            break;
        case tetris::TetrisCore::EventKind::Hold:
            boardDirty = true;
            previewDirty = true;
            heldEvent = true;
            emit pieceHeld();
            break;
        case tetris::TetrisCore::EventKind::GameOver:
            emit gameOverReached();
            break;
        case tetris::TetrisCore::EventKind::Victory:
            victory = true;
            emit victoryReached();
            break;
        }
    }

    refreshProperties(boardDirty, previewDirty);

    if (victory) {
        clearNotice();
    } else if (newLevel > 0) {
        showNotice(tr("LEVEL UP · 等级 %1").arg(newLevel, 2, 10, QLatin1Char('0')), 2);
    } else if (clearCount > 0) {
        QString title;
        switch (clearCount) {
        case 1: title = QStringLiteral("SINGLE"); break;
        case 2: title = QStringLiteral("DOUBLE"); break;
        case 3: title = QStringLiteral("TRIPLE"); break;
        default: title = QStringLiteral("TETRIS"); break;
        }
        QString text = QStringLiteral("%1  +%2").arg(title).arg(clearPoints);
        if (m_core.combo() > 1)
            text += tr("  ·  连击 ×%1").arg(m_core.combo());
        showNotice(text, 1);
    } else if (heldEvent) {
        showNotice(tr("HOLD · 已暂存"), 0);
    }
}

void GameEngine::refreshProperties(bool boardDirty, bool previewDirty)
{
    if (m_core.score() != m_cachedScore) {
        m_cachedScore = m_core.score();
        emit scoreChanged();
        if (m_cachedScore > m_bestScore) {
            m_bestScore = m_cachedScore;
            emit bestScoreChanged();
        }
    }

    bool progressDirty = false;
    if (m_core.level() != m_cachedLevel) {
        m_cachedLevel = m_core.level();
        progressDirty = true;
        emit levelChanged();
    }
    if (m_core.lines() != m_cachedLines) {
        m_cachedLines = m_core.lines();
        progressDirty = true;
        emit linesChanged();
    }
    if (progressDirty)
        emit progressChanged();

    const int newPhase = phaseInt();
    if (newPhase != m_cachedPhase) {
        m_cachedPhase = newPhase;
        if (phase() == Playing) {
            m_frameClock.restart();
            m_frameTimer->start();
        } else {
            m_frameTimer->stop();
        }
        emit phaseChanged();
        if (phase() == GameOver || phase() == Won)
            saveBestScore();
    }

    if (boardDirty)
        emit boardChanged();
    if (previewDirty)
        emit previewChanged();
}
