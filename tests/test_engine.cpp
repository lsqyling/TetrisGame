#include "GameEngine.h"

#include <QCoreApplication>
#include <QSettings>
#include <QSignalSpy>
#include <QTest>

class TestGameEngine : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();
    void initialStateAndDisplayStrings();
    void primaryActionPausesAndResumesWithoutRestarting();
    void startAndHardDropEmitPresentationSignals();
    void frameTimerAdvancesGravity();
};

void TestGameEngine::initTestCase()
{
    QCoreApplication::setOrganizationName(QStringLiteral("TetrisGameTests"));
    QCoreApplication::setApplicationName(QStringLiteral("TetrisEngineTests"));
    QSettings().clear();
}

void TestGameEngine::cleanupTestCase()
{
    QSettings().clear();
    QSettings().sync();
}

void TestGameEngine::initialStateAndDisplayStrings()
{
    GameEngine engine;
    QCOMPARE(engine.phase(), GameEngine::Ready);
    QVERIFY(engine.ready());
    QVERIFY(!engine.playing());
    QVERIFY(!engine.paused());
    QVERIFY(!engine.gameOver());
    QVERIFY(!engine.gameWon());
    QCOMPARE(engine.overlay(), 1);
    QCOMPARE(engine.score(), 0);
    QCOMPARE(engine.level(), 1);
    QCOMPARE(engine.lines(), 0);
    QCOMPARE(engine.goalLines(), 150);
    QCOMPARE(engine.levelDisplay(), QStringLiteral("01"));
    QCOMPARE(engine.levelStageDisplay(), QStringLiteral("LV 01 / 15"));
    QCOMPARE(engine.linesCountDisplay(), QStringLiteral("000"));
    QCOMPARE(engine.linesGoalDisplay(), QStringLiteral("000 / 150"));
    QCOMPARE(engine.speedValue(), QStringLiteral("1.00s"));
    QCOMPARE(engine.primaryLabel(), QStringLiteral("开始游戏"));
    QVERIFY(engine.overlayTitle().contains(QStringLiteral("就位")));
    QVERIFY(engine.overlayKeyboardHint().contains(QStringLiteral("ENTER")));
    QVERIFY(engine.notice().isEmpty());
    QVERIFY(engine.core().upcomingCount() >= 3);
}

void TestGameEngine::primaryActionPausesAndResumesWithoutRestarting()
{
    GameEngine engine;
    QSignalSpy phaseSpy(&engine, &GameEngine::phaseChanged);
    QSignalSpy scoreSpy(&engine, &GameEngine::scoreChanged);

    engine.primaryAction(); // ready -> playing
    QCOMPARE(engine.phase(), GameEngine::Playing);
    QCOMPARE(engine.overlay(), 0);
    QCOMPARE(engine.primaryLabel(), QStringLiteral("暂停游戏"));
    QCOMPARE(phaseSpy.count(), 1);

    engine.hardDrop();
    QVERIFY(engine.score() > 0);
    const int scoreBeforePause = engine.score();
    const int levelBeforePause = engine.level();
    const int linesBeforePause = engine.lines();
    const int typeBeforePause = engine.core().currentType();
    const int yBeforePause = engine.core().currentPiece().y;

    engine.primaryAction(); // playing -> paused
    QCOMPARE(engine.phase(), GameEngine::Paused);
    QVERIFY(engine.paused());
    QCOMPARE(engine.overlay(), 2);
    QCOMPARE(engine.primaryLabel(), QStringLiteral("继续游戏"));
    QCOMPARE(phaseSpy.count(), 2);

    QTest::qWait(80);
    QCOMPARE(engine.core().currentPiece().y, yBeforePause);
    QCOMPARE(engine.score(), scoreBeforePause);

    engine.primaryAction(); // paused -> playing, NOT a fresh game
    QCOMPARE(engine.phase(), GameEngine::Playing);
    QCOMPARE(engine.overlay(), 0);
    QCOMPARE(engine.primaryLabel(), QStringLiteral("暂停游戏"));
    QCOMPARE(phaseSpy.count(), 3);
    QCOMPARE(engine.score(), scoreBeforePause);
    QCOMPARE(engine.level(), levelBeforePause);
    QCOMPARE(engine.lines(), linesBeforePause);
    QCOMPARE(engine.core().currentType(), typeBeforePause);
    QCOMPARE(engine.core().currentPiece().y, yBeforePause);
    QVERIFY(scoreSpy.count() >= 1);
}

void TestGameEngine::startAndHardDropEmitPresentationSignals()
{
    GameEngine engine;
    QSignalSpy boardSpy(&engine, &GameEngine::boardChanged);
    QSignalSpy previewSpy(&engine, &GameEngine::previewChanged);
    QSignalSpy dropSpy(&engine, &GameEngine::hardDropped);
    QSignalSpy scoreSpy(&engine, &GameEngine::scoreChanged);
    engine.startGame();
    QCOMPARE(engine.phase(), GameEngine::Playing);
    QVERIFY(boardSpy.count() >= 1);
    QVERIFY(previewSpy.count() >= 1);
    const int before = engine.score();
    engine.hardDrop();
    QVERIFY(engine.score() > before);
    QCOMPARE(dropSpy.count(), 1);
    QVERIFY(scoreSpy.count() >= 1);
    QVERIFY(boardSpy.count() >= 2);
    QVERIFY(previewSpy.count() >= 2);
}

void TestGameEngine::frameTimerAdvancesGravity()
{
    GameEngine engine;
    engine.startGame();
    const int startY = engine.core().currentPiece().y;
    QTRY_VERIFY_WITH_TIMEOUT(engine.core().currentPiece().y > startY, 1800);
    QCOMPARE(engine.phase(), GameEngine::Playing);
    engine.togglePause();
    QVERIFY(engine.paused());
}

QTEST_GUILESS_MAIN(TestGameEngine)
#include "test_engine.moc"
