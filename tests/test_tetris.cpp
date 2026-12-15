#include "PcmSynth.h"
#include "TetrisCore.h"

#include <QtTest>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <set>
#include <vector>

using tetris::TetrisCore;
using Kind = TetrisCore::EventKind;

namespace tetris {
// Narrow, test-only access to arrange board scenarios that would take dozens of
// random pieces to reach through normal play.
struct TetrisCoreTestAccess {
    static std::array<uint8_t, TetrisCore::CellCount> &board(TetrisCore &core)
    {
        return core.board_;
    }

    static void clearBoard(TetrisCore &core) { core.board_.fill(0); }

    static void setPiece(TetrisCore &core, TetrisCore::Piece piece)
    {
        core.piece_ = piece;
        core.grounded_ = false;
        core.lockTimer_ = 0;
        core.gravityAcc_ = 0;
        core.softDropAcc_ = 0;
        core.lockResets_ = 0;
    }

    static void setLines(TetrisCore &core, int lines, int level)
    {
        core.lines_ = lines;
        core.level_ = level;
        core.gravityMs_ = TetrisCore::gravityMsForLevel(level);
    }

    static void clearEvents(TetrisCore &core) { core.events_.clear(); }
    static bool spawnNext(TetrisCore &core) { return core.spawnNext(); }
    static void clearFullLines(TetrisCore &core) { core.clearFullLines(); }
    static int lockResets(const TetrisCore &core) { return core.lockResets_; }
};
} // namespace tetris

using tetris::TetrisCoreTestAccess;

namespace {

bool containsKind(const std::vector<TetrisCore::Event> &events, Kind kind,
                  int *value = nullptr)
{
    for (const auto &event : events) {
        if (event.kind == kind) {
            if (value)
                *value = event.value;
            return true;
        }
    }
    return false;
}

void armVerticalIClear(TetrisCore &core, int rowsToClear)
{
    TetrisCoreTestAccess::clearBoard(core);
    auto &board = TetrisCoreTestAccess::board(core);
    for (int r = TetrisCore::Rows - rowsToClear; r < TetrisCore::Rows; ++r)
        for (int c = 1; c < TetrisCore::Columns; ++c)
            board[static_cast<size_t>(r * TetrisCore::Columns + c)] = 1;
    // Vertical I occupies column 2 of its 4x4 box; x=-2 puts it into column 0.
    TetrisCoreTestAccess::setPiece(core, TetrisCore::Piece{0, 1, -2, 16});
    TetrisCoreTestAccess::clearEvents(core);
}

std::vector<int> sevenBagWindow(TetrisCore &core)
{
    std::vector<int> out;
    out.push_back(core.currentType());
    for (int i = 0; i < 6; ++i)
        out.push_back(core.upcoming(i));
    return out;
}

} // namespace

class TestTetris : public QObject
{
    Q_OBJECT

private slots:
    void initialReadyState();
    void shapeTablesMatchSrs();
    void gravityCurveAndLevelThresholds();
    void sevenBagIsFairAndSeeded();
    void horizontalMovementStopsAtWalls();
    void clockWiseIKickAtFloor();
    void clockWiseTFloorKickAndCounterClockwise();
    void orangePieceDoesNotRotate();
    void lineClearPointsFormula();
    void singleLineClearIntegration();
    void doubleTripleTetrisIntegration_data();
    void doubleTripleTetrisIntegration();
    void rowCompactionKeepsGravityOrder();
    void crossingTenLinesLevelsUp();
    void tetrisBackToBackAndCombo();
    void victoryAtGoalStopsSpawning();
    void hardDropScoresTwicePerCellAndLocks();
    void gravityAndSoftDrop();
    void autoRepeatDasAndArr();
    void lockDelayHonoursHalfSecond();
    void holdSwapsAndResetsAfterLock();
    void spawnCollisionIsGameOver();
    void pauseFreezesEverything();
    void gameOverBlocksAllActions();

    void pcmRenderLengthSilenceAndClip();
    void pcmWaveformsAreNonTrivialAndDeterministic();
    void pcmRendererProducesStereoReadyMusic();
};

void TestTetris::initialReadyState()
{
    TetrisCore core;
    QCOMPARE(core.phase(), TetrisCore::Phase::Ready);
    QCOMPARE(core.score(), 0);
    QCOMPARE(core.lines(), 0);
    QCOMPARE(core.level(), 1);
    QCOMPARE(core.currentType(), -1);
    QCOMPARE(core.holdType(), -1);
    QCOMPARE(core.ghostY(), 0);
    QVERIFY(core.upcomingCount() >= 13);
    QCOMPARE(core.levelProgress(), 0.0);
    QCOMPARE(core.totalProgress(), 0.0);
    QVERIFY(std::all_of(core.cells().begin(), core.cells().end(),
                        [](uint8_t cell) { return cell == 0; }));

    auto events = core.takeEvents();
    QVERIFY(containsKind(events, Kind::Reset));
    auto second = core.takeEvents();
    QVERIFY(second.empty());
}

void TestTetris::shapeTablesMatchSrs()
{
    const std::array<std::array<uint16_t, 4>, 7> expected = {{
        {0x00F0, 0x4444, 0x0F00, 0x2222},
        {0x0033, 0x0033, 0x0033, 0x0033},
        {0x0072, 0x0262, 0x0270, 0x0232},
        {0x0036, 0x0462, 0x0360, 0x0231},
        {0x0063, 0x0264, 0x0630, 0x0132},
        {0x0071, 0x0226, 0x0470, 0x0322},
        {0x0074, 0x0622, 0x0170, 0x0223}
    }};
    for (int type = 0; type < 7; ++type) {
        for (int rotation = 0; rotation < 4; ++rotation) {
            QCOMPARE(TetrisCore::shapeMask(type, rotation),
                     expected[static_cast<size_t>(type)][static_cast<size_t>(rotation)]);
        }
    }
    QCOMPARE(TetrisCore::shapeMask(-1, 0), uint16_t(0));
    QCOMPARE(TetrisCore::shapeMask(7, 0), uint16_t(0));
    QCOMPARE(TetrisCore::shapeMask(0, -1), uint16_t(0x2222));
    QCOMPARE(TetrisCore::boxSize(0), 4);
    QCOMPARE(TetrisCore::boxSize(1), 2);
    QCOMPARE(TetrisCore::boxSize(2), 3);
}

void TestTetris::gravityCurveAndLevelThresholds()
{
    QCOMPARE(TetrisCore::gravityMsForLevel(1), 1000);
    QCOMPARE(TetrisCore::gravityMsForLevel(15), 70);
    QCOMPARE(TetrisCore::gravityMsForLevel(-5), 1000);
    QCOMPARE(TetrisCore::gravityMsForLevel(99), 70);
    for (int level = 2; level <= 15; ++level) {
        QVERIFY(TetrisCore::gravityMsForLevel(level)
                < TetrisCore::gravityMsForLevel(level - 1));
    }
    QCOMPARE(TetrisCore::levelForLines(0), 1);
    QCOMPARE(TetrisCore::levelForLines(9), 1);
    QCOMPARE(TetrisCore::levelForLines(10), 2);
    QCOMPARE(TetrisCore::levelForLines(139), 14);
    QCOMPARE(TetrisCore::levelForLines(140), 15);
    QCOMPARE(TetrisCore::levelForLines(150), 15);
    QCOMPARE(TetrisCore::levelForLines(9999), 15);

    TetrisCore core;
    core.begin(1);
    QCOMPARE(core.gravityMs(), 1000);
    TetrisCoreTestAccess::setLines(core, 30, 4);
    QCOMPARE(core.gravityMs(), 600);
    QCOMPARE(core.linesToNextLevel(), 10);
    QCOMPARE(core.levelProgress(), 0.0);
}

void TestTetris::sevenBagIsFairAndSeeded()
{
    TetrisCore a;
    a.begin(123456);
    const auto first = sevenBagWindow(a);
    std::set<int> firstSet(first.begin(), first.end());
    QCOMPARE(firstSet, (std::set<int>{0, 1, 2, 3, 4, 5, 6}));

    std::set<int> secondSet;
    for (int i = 6; i < 13; ++i)
        secondSet.insert(a.upcoming(i));
    QCOMPARE(secondSet, (std::set<int>{0, 1, 2, 3, 4, 5, 6}));

    TetrisCore b;
    b.begin(123456);
    QCOMPARE(sevenBagWindow(b), first);
    for (int i = 0; i < 13; ++i)
        QCOMPARE(b.upcoming(i), a.upcoming(i));

    TetrisCore c;
    c.begin(654321);
    const auto other = sevenBagWindow(c);
    QVERIFY(other != first);
    QCOMPARE(c.upcoming(-1), -1);
    QCOMPARE(c.upcoming(1000), -1);
}

void TestTetris::horizontalMovementStopsAtWalls()
{
    TetrisCore core;
    core.begin(2);
    const int box = TetrisCore::boxSize(core.currentType());
    int guard = 0;
    while (core.currentPiece().x > 0 && guard++ < 12) {
        core.setLeftHeld(true);
        core.setLeftHeld(false);
    }
    QCOMPARE(core.currentPiece().x, 0);
    core.setLeftHeld(true);
    core.setLeftHeld(false);
    QCOMPARE(core.currentPiece().x, 0);

    guard = 0;
    while (core.currentPiece().x < TetrisCore::Columns - box && guard++ < 12) {
        core.setRightHeld(true);
        core.setRightHeld(false);
    }
    QCOMPARE(core.currentPiece().x, TetrisCore::Columns - box);
    core.setRightHeld(true);
    core.setRightHeld(false);
    QCOMPARE(core.currentPiece().x, TetrisCore::Columns - box);
}

void TestTetris::clockWiseIKickAtFloor()
{
    TetrisCore core;
    core.begin(3);
    TetrisCoreTestAccess::clearBoard(core);
    TetrisCoreTestAccess::setPiece(core, TetrisCore::Piece{0, 0, 3, 18});
    TetrisCoreTestAccess::clearEvents(core);
    QVERIFY(core.rotate(true));
    QCOMPARE(core.currentPiece().rotation, 1);
    QCOMPARE(core.currentPiece().x, 4);
    QCOMPARE(core.currentPiece().y, 16);
    auto events = core.takeEvents();
    QVERIFY(containsKind(events, Kind::Rotated));
}

void TestTetris::clockWiseTFloorKickAndCounterClockwise()
{
    TetrisCore core;
    core.begin(4);
    TetrisCoreTestAccess::clearBoard(core);
    TetrisCoreTestAccess::setPiece(core, TetrisCore::Piece{2, 0, 3, 18});
    QVERIFY(core.rotate(true));
    QCOMPARE(core.currentPiece().rotation, 1);
    QCOMPARE(core.currentPiece().x, 2);
    QCOMPARE(core.currentPiece().y, 17);

    TetrisCoreTestAccess::clearBoard(core);
    TetrisCoreTestAccess::setPiece(core, TetrisCore::Piece{0, 0, 3, 18});
    QVERIFY(core.rotate(false));
    QCOMPARE(core.currentPiece().rotation, 3);
    QCOMPARE(core.currentPiece().x, 2);
    QCOMPARE(core.currentPiece().y, 16);

    // Rotating an O piece is intentionally a no-op (covered separately), while
    // a T flush against the right wall can still rotate between spawn and R
    // without a kick because both orientations are three columns wide.
    TetrisCoreTestAccess::clearBoard(core);
    TetrisCoreTestAccess::setPiece(core, TetrisCore::Piece{2, 0, 7, 5});
    QVERIFY(core.rotate(true));
    QCOMPARE(core.currentPiece().rotation, 1);
    QCOMPARE(core.currentPiece().x, 7);
    QCOMPARE(core.currentPiece().y, 5);
}

void TestTetris::orangePieceDoesNotRotate()
{
    TetrisCore core;
    core.begin(5);
    TetrisCoreTestAccess::clearBoard(core);
    TetrisCoreTestAccess::setPiece(core, TetrisCore::Piece{1, 0, 4, 0});
    const auto before = core.currentPiece();
    QVERIFY(!core.rotate(true));
    QVERIFY(!core.rotate(false));
    QCOMPARE(core.currentPiece().x, before.x);
    QCOMPARE(core.currentPiece().y, before.y);
    QCOMPARE(core.currentPiece().rotation, before.rotation);
}

void TestTetris::lineClearPointsFormula()
{
    QCOMPARE(TetrisCore::lineClearPoints(0, 1, 0, false), 0);
    QCOMPARE(TetrisCore::lineClearPoints(1, 1, 0, false), 100);
    QCOMPARE(TetrisCore::lineClearPoints(2, 1, 0, false), 300);
    QCOMPARE(TetrisCore::lineClearPoints(3, 1, 0, false), 500);
    QCOMPARE(TetrisCore::lineClearPoints(4, 1, 0, false), 800);
    QCOMPARE(TetrisCore::lineClearPoints(4, 2, 0, false), 1600);
    QCOMPARE(TetrisCore::lineClearPoints(4, 2, 0, true), 2400);
    QCOMPARE(TetrisCore::lineClearPoints(1, 1, 1, false), 150);
    QCOMPARE(TetrisCore::lineClearPoints(2, 2, 2, false), 800);
    QCOMPARE(TetrisCore::lineClearPoints(9, 1, 0, false), 800);
}

void TestTetris::singleLineClearIntegration()
{
    TetrisCore core;
    core.begin(10);
    armVerticalIClear(core, 1);
    QVERIFY(core.hardDrop());
    auto events = core.takeEvents();
    int points = 0;
    QVERIFY(containsKind(events, Kind::LinesCleared, nullptr));
    for (const auto &event : events) {
        if (event.kind == Kind::LinesCleared) {
            QCOMPARE(event.value, 1);
            points = event.value2;
        }
    }
    QCOMPARE(points, 100);
    QCOMPARE(core.score(), 100);
    QCOMPARE(core.lines(), 1);
    QCOMPARE(core.level(), 1);
    QVERIFY(!containsKind(events, Kind::LevelUp));
    QVERIFY(core.phase() == TetrisCore::Phase::Playing);
    QCOMPARE(core.combo(), 1);
}

void TestTetris::doubleTripleTetrisIntegration_data()
{
    QTest::addColumn<int>("rows");
    QTest::addColumn<int>("expectedPoints");
    QTest::newRow("double") << 2 << 300;
    QTest::newRow("triple") << 3 << 500;
    QTest::newRow("tetris") << 4 << 800;
}

void TestTetris::doubleTripleTetrisIntegration()
{
    QFETCH(int, rows);
    QFETCH(int, expectedPoints);
    TetrisCore core;
    core.begin(11);
    armVerticalIClear(core, rows);
    QVERIFY(core.hardDrop());
    const auto events = core.takeEvents();
    int points = -1;
    for (const auto &event : events) {
        if (event.kind == Kind::LinesCleared) {
            QCOMPARE(event.value, rows);
            QCOMPARE(event.rowCount, rows);
            points = event.value2;
        }
    }
    QCOMPARE(points, expectedPoints);
    QCOMPARE(core.score(), expectedPoints);
    QCOMPARE(core.lines(), rows);
    QCOMPARE(core.level(), 1);
    QVERIFY(core.phase() == TetrisCore::Phase::Playing);
}

void TestTetris::rowCompactionKeepsGravityOrder()
{
    TetrisCore core;
    core.begin(12);
    TetrisCoreTestAccess::clearBoard(core);
    auto &board = TetrisCoreTestAccess::board(core);
    for (int c = 0; c < TetrisCore::Columns; ++c)
        board[19 * TetrisCore::Columns + c] = 1;
    board[18 * TetrisCore::Columns + 3] = 2;
    board[17 * TetrisCore::Columns + 4] = 3;
    TetrisCoreTestAccess::clearEvents(core);
    TetrisCoreTestAccess::clearFullLines(core);
    QCOMPARE(core.lines(), 1);
    QCOMPARE(core.score(), 100);
    QCOMPARE(board[19 * TetrisCore::Columns + 3], uint8_t(2));
    QCOMPARE(board[18 * TetrisCore::Columns + 4], uint8_t(3));
    QCOMPARE(board[0], uint8_t(0));
    QCOMPARE(board[17 * TetrisCore::Columns + 4], uint8_t(0));
    const auto events = core.takeEvents();
    int rowCount = -1;
    for (const auto &event : events) {
        if (event.kind == Kind::LinesCleared) {
            QCOMPARE(event.rowCount, 1);
            QCOMPARE(event.rows[0], 19);
            rowCount = event.rowCount;
        }
    }
    QCOMPARE(rowCount, 1);
}

void TestTetris::crossingTenLinesLevelsUp()
{
    TetrisCore core;
    core.begin(13);
    TetrisCoreTestAccess::setLines(core, 9, 1);
    armVerticalIClear(core, 1);
    QVERIFY(core.hardDrop());
    const auto events = core.takeEvents();
    int newLevel = 0;
    QVERIFY(containsKind(events, Kind::LevelUp, &newLevel));
    QCOMPARE(newLevel, 2);
    QCOMPARE(core.lines(), 10);
    QCOMPARE(core.level(), 2);
    QCOMPARE(core.gravityMs(), 850);
    QCOMPARE(core.score(), 100); // the clear uses the level active at lock time
    QCOMPARE(core.linesToNextLevel(), 10);
}

void TestTetris::tetrisBackToBackAndCombo()
{
    TetrisCore core;
    core.begin(14);

    armVerticalIClear(core, 4);
    QVERIFY(core.hardDrop());
    core.takeEvents();
    QCOMPARE(core.score(), 800);
    QCOMPARE(core.combo(), 1);
    QVERIFY(core.backToBack());

    armVerticalIClear(core, 4);
    QVERIFY(core.hardDrop());
    auto events = core.takeEvents();
    int points = 0;
    for (const auto &event : events)
        if (event.kind == Kind::LinesCleared)
            points = event.value2;
    QCOMPARE(points, 1250); // 800 base + 400 B2B + 50 combo
    QCOMPARE(core.score(), 2050);
    QCOMPARE(core.combo(), 2);
    QVERIFY(core.backToBack());

    armVerticalIClear(core, 1);
    QVERIFY(core.hardDrop());
    events = core.takeEvents();
    points = 0;
    for (const auto &event : events)
        if (event.kind == Kind::LinesCleared)
            points = event.value2;
    QCOMPARE(points, 200); // 100 base + 100 for the third consecutive clear
    QCOMPARE(core.lines(), 9);
    QCOMPARE(core.combo(), 3);
    QVERIFY(!core.backToBack());
}

void TestTetris::victoryAtGoalStopsSpawning()
{
    TetrisCore core;
    core.begin(15);
    TetrisCoreTestAccess::setLines(core, TetrisCore::GoalLines - 1,
                                   TetrisCore::FinalLevel);
    QCOMPARE(core.linesToNextLevel(), 1);
    armVerticalIClear(core, 1);
    QVERIFY(core.hardDrop());
    const auto events = core.takeEvents();
    QVERIFY(containsKind(events, Kind::LinesCleared));
    QVERIFY(containsKind(events, Kind::Victory));
    QVERIFY(!containsKind(events, Kind::LevelUp));
    QVERIFY(!containsKind(events, Kind::Spawn));
    QCOMPARE(core.phase(), TetrisCore::Phase::Won);
    QCOMPARE(core.lines(), TetrisCore::GoalLines);
    QCOMPARE(core.level(), TetrisCore::FinalLevel);
    QCOMPARE(core.linesToNextLevel(), 0);
    QCOMPARE(core.levelProgress(), 1.0);
    QCOMPARE(core.totalProgress(), 1.0);
    QCOMPARE(core.score(), 1500);
    QVERIFY(!core.hardDrop());
    QVERIFY(!core.rotate(true));
    QVERIFY(!core.holdPiece());
}

void TestTetris::hardDropScoresTwicePerCellAndLocks()
{
    TetrisCore core;
    core.begin(16);
    const int startY = core.currentPiece().y;
    const int ghost = core.ghostY();
    QVERIFY(ghost > startY);
    TetrisCoreTestAccess::clearEvents(core);
    QVERIFY(core.hardDrop());
    QCOMPARE(core.score(), (ghost - startY) * 2);
    int dropDistance = -1;
    for (const auto &event : core.takeEvents())
        if (event.kind == Kind::HardDropped)
            dropDistance = event.value;
    QCOMPARE(dropDistance, ghost - startY);
    QCOMPARE(core.phase(), TetrisCore::Phase::Playing);
    QVERIFY(core.currentType() >= 0);
    int occupied = 0;
    for (uint8_t cell : core.cells())
        if (cell != 0)
            ++occupied;
    QCOMPARE(occupied, 4);
}

void TestTetris::gravityAndSoftDrop()
{
    TetrisCore core;
    core.begin(17);
    const int startY = core.currentPiece().y;
    core.advance(999);
    QCOMPARE(core.currentPiece().y, startY);
    core.advance(1);
    QCOMPARE(core.currentPiece().y, startY + 1);

    core.begin(17);
    const int beforeSoft = core.currentPiece().y;
    core.setSoftDropHeld(true);
    QCOMPARE(core.currentPiece().y, beforeSoft + 1);
    QCOMPARE(core.score(), 1);
    core.setSoftDropHeld(false);
    TetrisCoreTestAccess::setPiece(core, TetrisCore::Piece{2, 0, 3, 18});
    core.setSoftDropHeld(true);
    core.advance(35);
    core.setSoftDropHeld(false);
    // The piece is already resting on row 19, so soft drop cannot push it lower.
    QCOMPARE(core.currentPiece().y, 18);
}

void TestTetris::autoRepeatDasAndArr()
{
    TetrisCore core;
    core.begin(18);
    TetrisCoreTestAccess::clearBoard(core);
    TetrisCoreTestAccess::setPiece(core, TetrisCore::Piece{2, 0, 3, 2});
    core.setLeftHeld(true);
    QCOMPARE(core.currentPiece().x, 2);
    core.advance(TetrisCore::DasMs - 1);
    QCOMPARE(core.currentPiece().x, 2);
    core.advance(1);
    QCOMPARE(core.currentPiece().x, 2);
    core.advance(TetrisCore::ArrMs);
    QCOMPARE(core.currentPiece().x, 1);
    core.advance(TetrisCore::ArrMs * 3);
    QCOMPARE(core.currentPiece().x, 0);
    const int lockedX = core.currentPiece().x;
    core.advance(500);
    QCOMPARE(core.currentPiece().x, lockedX);
    core.setLeftHeld(false);
    core.setLeftHeld(true);
    core.setLeftHeld(false);
    QCOMPARE(core.currentPiece().x, lockedX);
}

void TestTetris::lockDelayHonoursHalfSecond()
{
    TetrisCore core;
    core.begin(19);
    TetrisCoreTestAccess::clearBoard(core);
    TetrisCoreTestAccess::setPiece(core, TetrisCore::Piece{2, 0, 3, 18});
    TetrisCoreTestAccess::clearEvents(core);

    for (int i = 0; i < 30; ++i)
        core.advance(16);
    QVERIFY(!containsKind(core.takeEvents(), Kind::Locked));
    QCOMPARE(core.currentType(), 2);
    QCOMPARE(TetrisCoreTestAccess::lockResets(core), 0);

    bool lockedQuickly = false;
    for (int i = 0; i < 4; ++i) {
        core.advance(16);
        if (containsKind(core.takeEvents(), Kind::Locked)) {
            lockedQuickly = true;
            break;
        }
    }
    QVERIFY(lockedQuickly);
    QVERIFY(core.currentType() >= 0);
}

void TestTetris::holdSwapsAndResetsAfterLock()
{
    TetrisCore core;
    core.begin(20);
    const int first = core.currentType();
    const int next = core.upcoming(0);
    QVERIFY(core.holdPiece());
    QCOMPARE(core.holdType(), first);
    QCOMPARE(core.currentType(), next);
    QVERIFY(core.holdUsed());
    QVERIFY(!core.holdPiece());
    QCOMPARE(core.currentType(), next);

    QVERIFY(core.hardDrop());
    QVERIFY(!core.holdUsed());
    const int afterLock = core.currentType();
    QVERIFY(core.holdPiece());
    QCOMPARE(core.currentType(), first);
    QCOMPARE(core.holdType(), afterLock);
    QVERIFY(core.holdUsed());
}

void TestTetris::spawnCollisionIsGameOver()
{
    TetrisCore core;
    core.begin(21);
    TetrisCoreTestAccess::clearBoard(core);
    auto &board = TetrisCoreTestAccess::board(core);
    for (int c = 0; c < TetrisCore::Columns; ++c) {
        board[c] = 1;
        board[TetrisCore::Columns + c] = 1;
    }
    TetrisCoreTestAccess::clearEvents(core);
    QVERIFY(!TetrisCoreTestAccess::spawnNext(core));
    QCOMPARE(core.phase(), TetrisCore::Phase::GameOver);
    QVERIFY(containsKind(core.takeEvents(), Kind::GameOver));
}

void TestTetris::pauseFreezesEverything()
{
    TetrisCore core;
    QVERIFY(!core.togglePause()); // ready cannot pause
    core.begin(22);
    core.setLeftHeld(true);
    const auto snapshot = core.currentPiece();
    const int score = core.score();
    QVERIFY(core.togglePause());
    QCOMPARE(core.phase(), TetrisCore::Phase::Paused);
    core.advance(10000);
    QCOMPARE(core.currentPiece().x, snapshot.x);
    QCOMPARE(core.currentPiece().y, snapshot.y);
    QCOMPARE(core.score(), score);
    QVERIFY(!core.rotate(true));
    QVERIFY(!core.hardDrop());
    QVERIFY(!core.holdPiece());
    QVERIFY(core.togglePause());
    QCOMPARE(core.phase(), TetrisCore::Phase::Playing);
    core.advance(TetrisCore::DasMs);
    // Pausing releases held keys; the player must press again after resuming.
    QCOMPARE(core.currentPiece().x, snapshot.x);
    core.setLeftHeld(true);
    QVERIFY(core.currentPiece().x < snapshot.x);
    core.setLeftHeld(false);
}

void TestTetris::gameOverBlocksAllActions()
{
    TetrisCore core;
    core.begin(23);
    TetrisCoreTestAccess::clearBoard(core);
    TetrisCoreTestAccess::setPiece(core, TetrisCore::Piece{0, 0, -4, -4});
    QVERIFY(core.hardDrop());
    QCOMPARE(core.phase(), TetrisCore::Phase::GameOver);
    const int score = core.score();
    QVERIFY(!core.hardDrop());
    QVERIFY(!core.rotate(true));
    QVERIFY(!core.holdPiece());
    QVERIFY(!core.togglePause());
    core.advance(10000);
    QCOMPARE(core.score(), score);
}

void TestTetris::pcmRenderLengthSilenceAndClip()
{
    const auto silence = PcmSynth::render({}, 100);
    QCOMPARE(silence.size(), size_t(4410));
    QVERIFY(std::all_of(silence.begin(), silence.end(),
                        [](int16_t sample) { return sample == 0; }));

    PcmSynth::Note loud;
    loud.frequency = 440.0;
    loud.startMs = 0;
    loud.durationMs = 50;
    loud.volume = 4.0; // deliberately hot: renderer must clamp, never wrap
    loud.wave = PcmSynth::Wave::Square;
    const auto clipped = PcmSynth::render({loud}, 50);
    QCOMPARE(clipped.size(), size_t(2205));
    QVERIFY(std::any_of(clipped.begin(), clipped.end(),
                        [](int16_t sample) { return sample != 0; }));
    QVERIFY(std::any_of(clipped.begin(), clipped.end(),
                        [](int16_t sample) { return sample > 30000 || sample < -30000; }));
    for (int16_t sample : clipped) {
        QVERIFY(sample >= std::numeric_limits<int16_t>::min());
        QVERIFY(sample <= std::numeric_limits<int16_t>::max());
    }

    PcmSynth::Note silentNote = loud;
    silentNote.frequency = 0.0;
    const auto zero = PcmSynth::render({silentNote}, 50);
    QVERIFY(std::all_of(zero.begin(), zero.end(),
                        [](int16_t sample) { return sample == 0; }));
}

void TestTetris::pcmWaveformsAreNonTrivialAndDeterministic()
{
    std::vector<PcmSynth::Note> melody;
    const std::array<PcmSynth::Wave, 4> waves = {
        PcmSynth::Wave::Pulse25, PcmSynth::Wave::Square,
        PcmSynth::Wave::Triangle, PcmSynth::Wave::Sine
    };
    for (size_t i = 0; i < waves.size(); ++i) {
        PcmSynth::Note note;
        note.frequency = 220.0 + 110.0 * static_cast<double>(i);
        note.startMs = static_cast<int>(i) * 50;
        note.durationMs = 45;
        note.volume = 0.25;
        note.wave = waves[i];
        melody.push_back(note);
    }
    const auto first = PcmSynth::render(melody, 200);
    const auto second = PcmSynth::render(melody, 200);
    QCOMPARE(first.size(), size_t(8820));
    QVERIFY(first == second);
    QVERIFY(std::count_if(first.begin(), first.end(),
                          [](int16_t sample) { return sample != 0; }) > 7000);
    // Each waveform is distinct: render a single cycle region for each and
    // compare against the others to catch an accidental fall-through.
    std::vector<std::vector<int16_t>> rendered;
    for (PcmSynth::Wave wave : waves) {
        PcmSynth::Note note = melody[0];
        note.wave = wave;
        rendered.push_back(PcmSynth::render({note}, 50));
    }
    for (size_t i = 0; i < rendered.size(); ++i)
        for (size_t j = i + 1; j < rendered.size(); ++j)
            QVERIFY(rendered[i] != rendered[j]);
}

void TestTetris::pcmRendererProducesStereoReadyMusic()
{
    std::vector<PcmSynth::Note> notes;
    const double stepMs = 60000.0 / (140.0 * 2.0);
    const std::array<int, 8> melody = {76, 71, 72, 74, 72, 71, 69, 69};
    int cursor = 0;
    for (int midi : melody) {
        PcmSynth::Note lead;
        lead.frequency = 440.0 * std::pow(2.0, (midi - 69) / 12.0);
        lead.startMs = static_cast<int>(cursor * stepMs);
        lead.durationMs = static_cast<int>(stepMs * 1.75);
        lead.volume = 0.16;
        lead.wave = PcmSynth::Wave::Pulse25;
        notes.push_back(lead);

        PcmSynth::Note bass;
        bass.frequency = 110.0;
        bass.startMs = lead.startMs;
        bass.durationMs = static_cast<int>(stepMs * 1.8);
        bass.volume = 0.12;
        bass.wave = PcmSynth::Wave::Triangle;
        notes.push_back(bass);
        cursor += 2;
    }
    const int totalMs = static_cast<int>(cursor * stepMs);
    const auto buffer = PcmSynth::render(notes, totalMs);
    QVERIFY(buffer.size() > 10000);
    long long energy = 0;
    for (int16_t sample : buffer)
        energy += static_cast<long long>(sample) * sample;
    QVERIFY(energy > 0);
    // No full-scale runaway: the lead + bass mix leaves healthy headroom.
    const auto peak = std::max_element(buffer.begin(), buffer.end());
    const auto trough = std::min_element(buffer.begin(), buffer.end());
    QVERIFY(peak != buffer.end() && trough != buffer.end());
    QVERIFY(*peak < 30000 && *trough > -30000);
}

QTEST_GUILESS_MAIN(TestTetris)
#include "test_tetris.moc"
