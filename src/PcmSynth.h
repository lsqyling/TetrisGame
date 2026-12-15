#ifndef PCMSYNTH_H
#define PCMSYNTH_H

#include <cstdint>
#include <vector>

namespace PcmSynth {

constexpr int SampleRate = 44100;

enum class Wave {
    Pulse25,   // 25% duty pulse - classic NES lead
    Square,    // 50% duty square
    Triangle,  // triangle bass
    Sine       // smooth tone, useful for thuds and accents
};

struct Note {
    double frequency = 0.0; // Hz; <= 0 is silence
    int startMs = 0;
    int durationMs = 0;
    double volume = 0.0;    // linear peak amplitude before envelope
    Wave wave = Wave::Pulse25;
};

// Renders additive mono PCM (16-bit signed, 44.1 kHz). The result is always
// exactly round(totalMs * 44.1) samples and is clamped to the int16 range.
std::vector<int16_t> render(const std::vector<Note> &notes, int totalMs);

} // namespace PcmSynth

#endif // PCMSYNTH_H
