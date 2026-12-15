#ifndef TETRIS_CORE_H
#define TETRIS_CORE_H

#include <array>
#include <cstdint>
#include <deque>
#include <random>
#include <vector>

namespace tetris {

// Pure, deterministic rules engine. It owns no timers and has no Qt dependency:
// the QML-facing GameEngine feeds it elapsed milliseconds and renders events.
class TetrisCore
{
public:
    static constexpr int Columns = 10;
    static constexpr int Rows = 20;
    static constexpr int CellCount = Columns * Rows;
    static constexpr int FinalLevel = 15;
    static constexpr int LinesPerLevel = 10;
    static constexpr int GoalLines = FinalLevel * LinesPerLevel;

    static constexpr int LockDelayMs = 500;
    static constexpr int MaxLockResets = 15;
    static constexpr int DasMs = 150;
    static constexpr int ArrMs = 35;
    static constexpr int SoftDropMs = 35;

    enum class Phase { Ready, Playing, Paused, GameOver, Won };

    enum class EventKind {
        Reset, Started, Spawn, Moved, Rotated, Locked, HardDropped,
        LinesCleared, LevelUp, Hold, GameOver, Victory
    };

    struct Event {
        EventKind kind = EventKind::Reset;
        int value = 0;
        int value2 = 0;
        std::array<int, Rows> rows{};
        int rowCount = 0;
    };

    struct Piece {
        int type = -1;       // 0..6 = I,O,T,S,Z,J,L
        int rotation = 0;    // 0..3, clockwise from spawn
        int x = 0;
        int y = 0;
    };

    TetrisCore();

    // Resets to an empty, ready board and prepares the first bags.
    // A zero seed picks a fresh random seed; non-zero seeds are deterministic.
    void reset(uint32_t seed = 0);
    // Resets and immediately starts a new run. Used by the UI and by tests.
    void begin(uint32_t seed = 0);
    bool togglePause();

    // Advances all C++-owned timing: gravity, DAS/ARR, soft drop and lock delay.
    void advance(int elapsedMs);

    bool rotate(bool clockwise);
    bool hardDrop();
    bool holdPiece();

    void setLeftHeld(bool held);
    void setRightHeld(bool held);
    void setSoftDropHeld(bool held);
    void releaseAllInputs();

    Phase phase() const { return phase_; }
    int score() const { return score_; }
    int lines() const { return lines_; }
    int level() const { return level_; }
    int combo() const { return combo_; }
    bool backToBack() const { return backToBack_; }
    int linesToNextLevel() const;
    double levelProgress() const;
    double totalProgress() const;
    int gravityMs() const { return gravityMs_; }

    const std::array<uint8_t, CellCount> &cells() const { return board_; }
    Piece currentPiece() const { return piece_; }
    int currentType() const { return piece_.type; }
    int ghostY() const;
    int holdType() const { return holdType_; }
    bool holdUsed() const { return holdUsed_; }
    int upcoming(int index) const;
    int upcomingCount() const { return static_cast<int>(upcoming_.size()); }

    std::vector<Event> takeEvents();

    // Static rules shared by views and tests.
    static int boxSize(int type);
    static uint16_t shapeMask(int type, int rotation);
    static int gravityMsForLevel(int level);
    static int levelForLines(int lines);
    static int lineClearPoints(int linesCleared, int level, int comboChain,
                               bool previousWasTetris);

private:
    bool collides(int type, int rotation, int x, int y) const;
    bool tryMove(int dx, int dy);
    bool softDropStep();
    bool placePiece(int type);
    bool spawnNext();
    bool lockCurrent(bool emitLockedEvent);
    void clearFullLines();
    void resetInputState();
    void ensureUpcoming();
    int takeNextType();
    void shuffleBag();
    void emitEvent(EventKind kind, int value = 0, int value2 = 0);
    void resetLockDelayIfGrounded(bool wasGrounded);
    void pushEvent(Event event) { events_.push_back(std::move(event)); }

    std::array<uint8_t, CellCount> board_{};
    Phase phase_ = Phase::Ready;
    int score_ = 0;
    int lines_ = 0;
    int level_ = 1;
    int combo_ = 0;
    bool backToBack_ = false;

    Piece piece_{};
    int holdType_ = -1;
    bool holdUsed_ = false;

    std::mt19937 rng_;
    std::array<int, 7> bag_{};
    int bagPos_ = 7;
    std::deque<int> upcoming_;

    std::vector<Event> events_;

    int gravityMs_ = 1000;
    int gravityAcc_ = 0;
    int lockTimer_ = 0;
    int lockResets_ = 0;
    bool grounded_ = false;

    bool leftHeld_ = false;
    bool rightHeld_ = false;
    bool softDropHeld_ = false;
    int lastHorizontal_ = -1;
    int dasElapsed_ = 0;
    int arrElapsed_ = 0;
    int softDropAcc_ = 0;

    friend struct TetrisCoreTestAccess;
};

} // namespace tetris

#endif // TETRIS_CORE_H
