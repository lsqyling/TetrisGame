#include "PcmSynth.h"

#include <algorithm>
#include <cmath>

namespace PcmSynth {
namespace {

double oscillator(Wave wave, double phase)
{
    const double frac = phase - std::floor(phase);
    switch (wave) {
    case Wave::Pulse25:
        return frac < 0.25 ? 1.0 : -1.0;
    case Wave::Square:
        return frac < 0.5 ? 1.0 : -1.0;
    case Wave::Triangle:
        return 4.0 * std::abs(frac - 0.5) - 1.0;
    case Wave::Sine:
        return std::sin(2.0 * 3.14159265358979323846 * frac);
    }
    return 0.0;
}

} // namespace

std::vector<int16_t> render(const std::vector<Note> &notes, int totalMs)
{
    const int totalSamples = std::max(
        0, static_cast<int>((static_cast<int64_t>(totalMs) * SampleRate) / 1000));
    std::vector<float> mix(static_cast<size_t>(totalSamples), 0.0f);

    for (const Note &note : notes) {
        if (note.frequency <= 0.0 || note.durationMs <= 0 || note.volume <= 0.0)
            continue;
        const int64_t startSample =
            (static_cast<int64_t>(note.startMs) * SampleRate) / 1000;
        const int64_t samples =
            (static_cast<int64_t>(note.durationMs) * SampleRate) / 1000;
        if (startSample >= totalSamples || samples <= 0)
            continue;

        const int64_t endSample = std::min<int64_t>(totalSamples, startSample + samples);
        const int64_t count = endSample - startSample;
        const int attackSamples = std::min<int64_t>(count, SampleRate * 3 / 1000);
        const int releaseSamples = std::min<int64_t>(count / 2, SampleRate * 18 / 1000);
        const double phaseStep = note.frequency / SampleRate;

        for (int64_t i = 0; i < count; ++i) {
            double envelope = 1.0;
            if (attackSamples > 0 && i < attackSamples)
                envelope = static_cast<double>(i) / attackSamples;
            if (releaseSamples > 0 && i >= count - releaseSamples)
                envelope = std::min(envelope,
                                    static_cast<double>(count - 1 - i) / releaseSamples);
            // A gentle decay keeps long pulses from sounding harsh.
            envelope *= 1.0 - 0.12 * static_cast<double>(i) / static_cast<double>(count);

            const double value = oscillator(note.wave, phaseStep * static_cast<double>(i));
            mix[static_cast<size_t>(startSample + i)] +=
                static_cast<float>(value * envelope * note.volume);
        }
    }

    std::vector<int16_t> out(static_cast<size_t>(totalSamples), 0);
    for (size_t i = 0; i < mix.size(); ++i) {
        const float clamped = std::clamp(mix[i], -1.0f, 1.0f);
        out[i] = static_cast<int16_t>(std::lround(clamped * 32767.0f));
    }
    return out;
}

} // namespace PcmSynth
