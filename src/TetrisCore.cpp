#include "TetrisCore.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>

namespace tetris {
namespace {

struct Kick { int dx; int dy; };

// SRS wall-kick tables. Coordinates are in screen space (positive y = down).
// A: 0->R / 2->R, B: R->0 / R->2, C: 2->L / 0->L, D: L->2 / L->0.
constexpr Kick kJlA[5] = {{0, 0}, {-1, 0}, {-1, -1}, {0, 2}, {-1, 2}};
constexpr Kick kJlB[5] = {{0, 0}, { 1, 0}, { 1,  1}, {0, -2}, {1, -2}};
constexpr Kick kJlC[5] = {{0, 0}, { 1, 0}, { 1, -1}, {0, 2}, { 1, 2}};
constexpr Kick kJlD[5] = {{0, 0}, {-1, 0}, {-1,  1}, {0, -2}, {-1, -2}};

constexpr Kick kIA[5] = {{0, 0}, {-2, 0}, { 1, 0}, {-2,  1}, { 1, -2}};
constexpr Kick kIB[5] = {{0, 0}, { 2, 0}, {-1, 0}, { 2, -1}, {-1,  2}};
constexpr Kick kIC[5] = {{0, 0}, {-1, 0}, { 2, 0}, {-1, -2}, { 2,  1}};
constexpr Kick kID[5] = {{0, 0}, { 1, 0}, {-2, 0}, { 1,  2}, {-2, -1}};

constexpr int kGravityMs[TetrisCore::FinalLevel] = {
    1000, 850, 720, 600, 500, 410, 330, 260, 200, 160, 130, 105, 90, 80, 70
};

// Each row is a 4-bit nibble; bit (row * 4 + col) is occupied.
constexpr uint16_t kShapes[7][4] = {
    // I (4x4)
    {0x00F0, 0x4444, 0x0F00, 0x2222},
    // O (2x2, rotation-independent)
    {0x0033, 0x0033, 0x0033, 0x0033},
    // T
    {0x0072, 0x0262, 0x0270, 0x0232},
    // S
    {0x0036, 0x0462, 0x0360, 0x0231},
    // Z
    {0x0063, 0x0264, 0x0630, 0x0132},
    // J
    {0x0071, 0x0226, 0x0470, 0x0322},
    // L
    {0x0074, 0x0622, 0x0170, 0x0223}
};

constexpr int kLineBase[5] = {0, 100, 300, 500, 800};

uint32_t randomSeed()
{
    std::random_device rd;
    const auto now = static_cast<uint64_t>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count());
    return static_cast<uint32_t>(rd() ^ now ^ (now >> 32));
}

} // namespace

TetrisCore::TetrisCore()
{
    reset(0);
}

void TetrisCore::reset(uint32_t seed)
{
    board_.fill(0);
    phase_ = Phase::Ready;
    score_ = 0;
    lines_ = 0;
    level_ = 1;
    combo_ = 0;
    backToBack_ = false;
    piece_ = Piece{};
    holdType_ = -1;
    holdUsed_ = false;
    gravityMs_ = gravityMsForLevel(1);
    gravityAcc_ = 0;
    lockTimer_ = 0;
    lockResets_ = 0;
    grounded_ = false;
    resetInputState();
    events_.clear();

    rng_.seed(seed == 0 ? randomSeed() : seed);
    bagPos_ = 7;
    upcoming_.clear();
    ensureUpcoming();
    emitEvent(EventKind::Reset);
}

void TetrisCore::begin(uint32_t seed)
{
    reset(seed);
    events_.clear();
    phase_ = Phase::Playing;
    emitEvent(EventKind::Started);
    spawnNext();
}

bool TetrisCore::togglePause()
{
    if (phase_ == Phase::Playing) {
        phase_ = Phase::Paused;
        resetInputState();
        return true;
    }
    if (phase_ == Phase::Paused) {
        phase_ = Phase::Playing;
        resetInputState();
        return true;
    }
    return false;
}

int TetrisCore::boxSize(int type)
{
    if (type == 0) return 4;
    if (type == 1) return 2;
    return 3;
}

uint16_t TetrisCore::shapeMask(int type, int rotation)
{
    if (type < 0 || type >= 7)
        return 0;
    rotation = ((rotation % 4) + 4) % 4;
    return kShapes[type][rotation];
}

int TetrisCore::gravityMsForLevel(int level)
{
    const int clamped = std::clamp(level, 1, FinalLevel);
    return kGravityMs[clamped - 1];
}

int TetrisCore::levelForLines(int lines)
{
    return std::min(FinalLevel, std::max(0, lines) / LinesPerLevel + 1);
}

int TetrisCore::lineClearPoints(int linesCleared, int level, int comboChain,
                                bool previousWasTetris)
{
    const int count = std::clamp(linesCleared, 0, 4);
    if (count == 0)
        return 0;
    const int safeLevel = std::max(1, level);
    int points = kLineBase[count] * safeLevel;
    if (count == 4 && previousWasTetris)
        points += kLineBase[4] * safeLevel / 2;
    if (comboChain > 0)
        points += 50 * safeLevel * comboChain;
    return points;
}

int TetrisCore::linesToNextLevel() const
{
    const int nextThreshold = (level_ >= FinalLevel) ? GoalLines : level_ * LinesPerLevel;
    return std::max(0, nextThreshold - lines_);
}

double TetrisCore::levelProgress() const
{
    if (level_ >= FinalLevel)
        return std::clamp((lines_ - (FinalLevel - 1) * LinesPerLevel)
                              / static_cast<double>(LinesPerLevel), 0.0, 1.0);
    return std::clamp((lines_ % LinesPerLevel) / static_cast<double>(LinesPerLevel),
                      0.0, 1.0);
}

double TetrisCore::totalProgress() const
{
    return std::clamp(lines_ / static_cast<double>(GoalLines), 0.0, 1.0);
}

int TetrisCore::upcoming(int index) const
{
    if (index < 0 || index >= static_cast<int>(upcoming_.size()))
        return -1;
    return upcoming_[static_cast<size_t>(index)];
}

void TetrisCore::shuffleBag()
{
    for (int i = 0; i < 7; ++i)
        bag_[static_cast<size_t>(i)] = i;
    for (int i = 6; i > 0; --i) {
        const int j = std::uniform_int_distribution<int>(0, i)(rng_);
        std::swap(bag_[static_cast<size_t>(i)], bag_[static_cast<size_t>(j)]);
    }
    bagPos_ = 0;
}

void TetrisCore::ensureUpcoming()
{
    constexpr int kQueueTarget = 14;
    while (static_cast<int>(upcoming_.size()) < kQueueTarget) {
        if (bagPos_ >= 7)
            shuffleBag();
        while (bagPos_ < 7 && static_cast<int>(upcoming_.size()) < kQueueTarget)
            upcoming_.push_back(bag_[static_cast<size_t>(bagPos_++)]);
    }
}

int TetrisCore::takeNextType()
{
    ensureUpcoming();
    const int type = upcoming_.front();
    upcoming_.pop_front();
    ensureUpcoming();
    return type;
}

bool TetrisCore::collides(int type, int rotation, int x, int y) const
{
    if (type < 0 || type >= 7)
        return true;
    const int box = boxSize(type);
    const uint16_t mask = shapeMask(type, rotation);
    for (int r = 0; r < box; ++r) {
        for (int c = 0; c < box; ++c) {
            if ((mask & (uint16_t(1) << (r * 4 + c))) == 0)
                continue;
            const int bx = x + c;
            const int by = y + r;
            if (bx < 0 || bx >= Columns || by >= Rows)
                return true;
            if (by >= 0 && board_[static_cast<size_t>(by * Columns + bx)] != 0)
                return true;
        }
    }
    return false;
}

int TetrisCore::ghostY() const
{
    if (piece_.type < 0)
        return piece_.y;
    int y = piece_.y;
    while (!collides(piece_.type, piece_.rotation, piece_.x, y + 1))
        ++y;
    return y;
}

void TetrisCore::resetInputState()
{
    leftHeld_ = false;
    rightHeld_ = false;
    softDropHeld_ = false;
    lastHorizontal_ = -1;
    dasElapsed_ = 0;
    arrElapsed_ = 0;
    softDropAcc_ = 0;
}

void TetrisCore::releaseAllInputs()
{
    resetInputState();
}

void TetrisCore::resetLockDelayIfGrounded(bool wasGrounded)
{
    if (!wasGrounded)
        return;
    if (lockResets_ < MaxLockResets) {
        ++lockResets_;
        lockTimer_ = 0;
    }
}

bool TetrisCore::tryMove(int dx, int dy)
{
    if (phase_ != Phase::Playing || piece_.type < 0)
        return false;
    if (collides(piece_.type, piece_.rotation, piece_.x + dx, piece_.y + dy))
        return false;
    const bool wasGrounded = grounded_;
    piece_.x += dx;
    piece_.y += dy;
    if (dy > 0) {
        grounded_ = false;
        lockTimer_ = 0;
    } else if (wasGrounded) {
        resetLockDelayIfGrounded(true);
    }
    emitEvent(EventKind::Moved, dx, dy);
    return true;
}

bool TetrisCore::softDropStep()
{
    if (!tryMove(0, 1))
        return false;
    ++score_;
    return true;
}

bool TetrisCore::rotate(bool clockwise)
{
    if (phase_ != Phase::Playing || piece_.type < 0 || piece_.type == 1)
        return false;

    const int from = piece_.rotation;
    const int to = (from + (clockwise ? 1 : 3)) % 4;
    const bool wasGrounded = grounded_;
    const bool isI = (piece_.type == 0);
    const Kick *kicks = nullptr;
    if (isI) {
        // Rows are the source rotation; columns are clockwise / counter-clockwise.
        static constexpr const Kick *table[4][2] = {
            {kIA, kIC}, {kIC, kIB}, {kIB, kID}, {kID, kIA}
        };
        kicks = table[from][clockwise ? 0 : 1];
    } else {
        static constexpr const Kick *table[4][2] = {
            {kJlA, kJlC}, {kJlB, kJlB}, {kJlC, kJlA}, {kJlD, kJlD}
        };
        kicks = table[from][clockwise ? 0 : 1];
    }

    for (int i = 0; i < 5; ++i) {
        const int nx = piece_.x + kicks[i].dx;
        const int ny = piece_.y + kicks[i].dy;
        if (collides(piece_.type, to, nx, ny))
            continue;
        piece_.rotation = to;
        piece_.x = nx;
        piece_.y = ny;
        if (!collides(piece_.type, piece_.rotation, piece_.x, piece_.y + 1)) {
            grounded_ = false;
            lockTimer_ = 0;
        } else {
            resetLockDelayIfGrounded(wasGrounded);
        }
        emitEvent(EventKind::Rotated, piece_.type, to);
        return true;
    }
    return false;
}

bool TetrisCore::placePiece(int type)
{
    piece_ = Piece{type, 0, (Columns - boxSize(type)) / 2, type == 0 ? -1 : 0};
    gravityAcc_ = 0;
    softDropAcc_ = 0;
    lockTimer_ = 0;
    lockResets_ = 0;
    grounded_ = false;
    if (collides(piece_.type, piece_.rotation, piece_.x, piece_.y)) {
        phase_ = Phase::GameOver;
        resetInputState();
        emitEvent(EventKind::GameOver);
        return false;
    }
    return true;
}

bool TetrisCore::spawnNext()
{
    const int type = takeNextType();
    holdUsed_ = false;
    if (!placePiece(type))
        return false;
    emitEvent(EventKind::Spawn, type);
    return true;
}

bool TetrisCore::holdPiece()
{
    if (phase_ != Phase::Playing || piece_.type < 0 || holdUsed_)
        return false;

    int newType = holdType_;
    holdType_ = piece_.type;
    if (newType < 0)
        newType = takeNextType();
    holdUsed_ = true;
    if (!placePiece(newType)) {
        // placePiece already emitted GameOver.
        return false;
    }
    emitEvent(EventKind::Hold, holdType_);
    return true;
}

bool TetrisCore::hardDrop()
{
    if (phase_ != Phase::Playing || piece_.type < 0)
        return false;

    int distance = 0;
    while (!collides(piece_.type, piece_.rotation, piece_.x, piece_.y + 1)) {
        ++piece_.y;
        ++distance;
    }
    score_ += distance * 2;
    grounded_ = true;
    lockTimer_ = 0;
    emitEvent(EventKind::HardDropped, distance);
    lockCurrent(false);
    return true;
}

bool TetrisCore::lockCurrent(bool emitLockedEvent)
{
    if (phase_ != Phase::Playing || piece_.type < 0)
        return false;

    const int type = piece_.type;
    const int rotation = piece_.rotation;
    const int box = boxSize(type);
    const uint16_t mask = shapeMask(type, rotation);
    bool anyOnBoard = false;
    for (int r = 0; r < box; ++r) {
        for (int c = 0; c < box; ++c) {
            if ((mask & (uint16_t(1) << (r * 4 + c))) == 0)
                continue;
            const int bx = piece_.x + c;
            const int by = piece_.y + r;
            if (bx < 0 || bx >= Columns || by < 0 || by >= Rows)
                continue;
            board_[static_cast<size_t>(by * Columns + bx)] =
                static_cast<uint8_t>(type + 1);
            anyOnBoard = true;
        }
    }
    if (emitLockedEvent)
        emitEvent(EventKind::Locked, type);

    piece_.type = -1;
    if (!anyOnBoard) {
        phase_ = Phase::GameOver;
        resetInputState();
        emitEvent(EventKind::GameOver);
        return false;
    }

    clearFullLines();
    if (phase_ != Phase::Playing)
        return true;
    spawnNext();
    return true;
}

void TetrisCore::clearFullLines()
{
    std::array<int, Rows> fullRows{};
    int fullCount = 0;
    for (int r = Rows - 1; r >= 0; --r) {
        bool full = true;
        for (int c = 0; c < Columns; ++c) {
            if (board_[static_cast<size_t>(r * Columns + c)] == 0) {
                full = false;
                break;
            }
        }
        if (full)
            fullRows[static_cast<size_t>(fullCount++)] = r;
    }

    if (fullCount == 0) {
        combo_ = 0;
        return;
    }

    const int oldLevel = level_;
    const int comboBefore = combo_;
    const bool wasB2B = backToBack_;
    const int scoredLines = std::min(fullCount, 4);
    const int points = lineClearPoints(scoredLines, oldLevel, comboBefore, wasB2B);
    score_ += points;

    Event clearEvent;
    clearEvent.kind = EventKind::LinesCleared;
    clearEvent.value = fullCount;
    clearEvent.value2 = points;
    clearEvent.rowCount = std::min(fullCount, Rows);
    for (int i = 0; i < clearEvent.rowCount; ++i)
        clearEvent.rows[static_cast<size_t>(i)] = fullRows[static_cast<size_t>(i)];
    pushEvent(clearEvent);

    // Compact in place: keep every non-full row in order, fill the top with air.
    int writeRow = Rows - 1;
    for (int r = Rows - 1; r >= 0; --r) {
        bool full = false;
        for (int i = 0; i < fullCount; ++i) {
            if (fullRows[static_cast<size_t>(i)] == r) {
                full = true;
                break;
            }
        }
        if (full)
            continue;
        if (writeRow != r) {
            for (int c = 0; c < Columns; ++c)
                board_[static_cast<size_t>(writeRow * Columns + c)] =
                    board_[static_cast<size_t>(r * Columns + c)];
        }
        --writeRow;
    }
    for (int r = writeRow; r >= 0; --r)
        for (int c = 0; c < Columns; ++c)
            board_[static_cast<size_t>(r * Columns + c)] = 0;

    lines_ += fullCount;
    combo_ = comboBefore + 1;
    backToBack_ = (scoredLines == 4);
    const int newLevel = levelForLines(lines_);
    if (newLevel > level_) {
        level_ = newLevel;
        gravityMs_ = gravityMsForLevel(level_);
        emitEvent(EventKind::LevelUp, level_);
    }

    if (lines_ >= GoalLines) {
        phase_ = Phase::Won;
        resetInputState();
        emitEvent(EventKind::Victory, level_);
    }
}

void TetrisCore::advance(int elapsedMs)
{
    if (phase_ != Phase::Playing || elapsedMs <= 0)
        return;

    if (leftHeld_ || rightHeld_) {
        const int dir = (leftHeld_ && rightHeld_)
                            ? lastHorizontal_
                            : (leftHeld_ ? -1 : 1);
        if (dir != 0) {
            dasElapsed_ += elapsedMs;
            if (dasElapsed_ >= DasMs) {
                arrElapsed_ += std::min(elapsedMs, dasElapsed_ - DasMs);
                while (arrElapsed_ >= ArrMs && phase_ == Phase::Playing) {
                    arrElapsed_ -= ArrMs;
                    if (!tryMove(dir, 0))
                        break;
                }
            }
        }
    } else {
        dasElapsed_ = 0;
        arrElapsed_ = 0;
    }

    if (phase_ != Phase::Playing)
        return;

    if (softDropHeld_) {
        softDropAcc_ += elapsedMs;
        while (softDropAcc_ >= SoftDropMs && phase_ == Phase::Playing) {
            softDropAcc_ -= SoftDropMs;
            if (!softDropStep())
                break;
        }
    } else {
        gravityAcc_ += elapsedMs;
        while (gravityAcc_ >= gravityMs_ && phase_ == Phase::Playing) {
            gravityAcc_ -= gravityMs_;
            if (!tryMove(0, 1)) {
                gravityAcc_ = 0;
                break;
            }
        }
    }

    if (phase_ != Phase::Playing)
        return;

    if (!collides(piece_.type, piece_.rotation, piece_.x, piece_.y + 1)) {
        grounded_ = false;
        lockTimer_ = 0;
    } else if (!grounded_) {
        grounded_ = true;
        lockTimer_ = 0;
    } else {
        lockTimer_ += elapsedMs;
        if (lockTimer_ >= LockDelayMs)
            lockCurrent(true);
    }
}

void TetrisCore::setLeftHeld(bool held)
{
    if (phase_ != Phase::Playing) {
        leftHeld_ = false;
        return;
    }
    leftHeld_ = held;
    if (held) {
        lastHorizontal_ = -1;
        dasElapsed_ = 0;
        arrElapsed_ = 0;
        tryMove(-1, 0);
    }
}

void TetrisCore::setRightHeld(bool held)
{
    if (phase_ != Phase::Playing) {
        rightHeld_ = false;
        return;
    }
    rightHeld_ = held;
    if (held) {
        lastHorizontal_ = 1;
        dasElapsed_ = 0;
        arrElapsed_ = 0;
        tryMove(1, 0);
    }
}

void TetrisCore::setSoftDropHeld(bool held)
{
    if (phase_ != Phase::Playing) {
        softDropHeld_ = false;
        return;
    }
    if (held && !softDropHeld_) {
        softDropHeld_ = true;
        softDropAcc_ = 0;
        softDropStep();
    } else if (!held) {
        softDropHeld_ = false;
    }
}

std::vector<TetrisCore::Event> TetrisCore::takeEvents()
{
    std::vector<Event> out;
    out.swap(events_);
    return out;
}

void TetrisCore::emitEvent(EventKind kind, int value, int value2)
{
    Event event;
    event.kind = kind;
    event.value = value;
    event.value2 = value2;
    pushEvent(std::move(event));
}

} // namespace tetris
