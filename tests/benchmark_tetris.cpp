// Small, deterministic throughput benchmark for the pure C++ rules core.
#include "TetrisCore.h"

#include <QCoreApplication>
#include <QElapsedTimer>

#include <cstdio>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    constexpr qint64 kTargetTicks = 5000000;
    constexpr int kTicksPerRun = 60000;
    qint64 totalTicks = 0;
    qint64 totalNs = 0;
    qint64 locks = 0;
    int runs = 0;

    QElapsedTimer totalClock;
    totalClock.start();
    for (int run = 0; totalTicks < kTargetTicks && run < 10000; ++run) {
        ++runs;
        tetris::TetrisCore core;
        core.begin(1000u + static_cast<uint32_t>(run));
        int ticks = 0;
        // No scripted hard drops: this exercises the real frame path (gravity,
        // lock delay, lock, line check, spawn) for as long as a run survives.
        while (ticks < kTicksPerRun
               && core.phase() == tetris::TetrisCore::Phase::Playing) {
            core.advance(16);
            const auto events = core.takeEvents();
            for (const auto &event : events)
                if (event.kind == tetris::TetrisCore::EventKind::Locked)
                    ++locks;
            ++ticks;
        }
        totalTicks += ticks;
    }
    totalNs = totalClock.nsecsElapsed();

    const double seconds = totalNs / 1e9;
    const double mticksPerSec = totalTicks / seconds / 1e6;
    std::printf("TetrisCore::advance benchmark: %lld ticks in %.3f s = %.2f M ticks/s "
                "(%d runs, %lld locks)\n",
                static_cast<long long>(totalTicks), seconds, mticksPerSec,
                runs, static_cast<long long>(locks));
    return totalTicks > 0 ? 0 : 1;
}
