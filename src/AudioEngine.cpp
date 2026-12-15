#include "AudioEngine.h"

#include "PcmSynth.h"

#include <QAudioDevice>
#include <QAudioFormat>
#include <QAudioSink>
#include <QCoreApplication>
#include <QIODevice>
#include <QMediaDevices>
#include <QMutex>
#include <QMutexLocker>
#include <QSettings>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace {

double midiFrequency(int midi)
{
    return 440.0 * std::pow(2.0, (midi - 69) / 12.0);
}

QByteArray toBuffer(const std::vector<int16_t> &samples)
{
    if (samples.empty())
        return {};
    return QByteArray(reinterpret_cast<const char *>(samples.data()),
                      static_cast<qsizetype>(samples.size() * sizeof(int16_t)));
}

QByteArray renderArpeggio(std::initializer_list<int> midiNotes, int noteMs,
                          double volume, PcmSynth::Wave wave, int gapMs = 6)
{
    std::vector<PcmSynth::Note> notes;
    int cursor = 0;
    for (int midi : midiNotes) {
        if (midi > 0) {
            PcmSynth::Note note;
            note.frequency = midiFrequency(midi);
            note.startMs = cursor;
            note.durationMs = noteMs;
            note.volume = volume;
            note.wave = wave;
            notes.push_back(note);
        }
        cursor += noteMs + gapMs;
    }
    cursor = std::max(0, cursor - gapMs) + 20;
    return toBuffer(PcmSynth::render(notes, cursor));
}

// Three public-domain folk melodies, all synthesised from scratch.
// Durations are measured in eighth-note units; bass notes are two eighths each.
struct MelTone {
    int midi;
    double eighths;
};

struct Phrase {
    double length = 0.0;
    std::vector<MelTone> melody;
    std::vector<int> bass;
};

constexpr double kDanceEighthMs = 60000.0 / (140.0 * 2.0);
constexpr double kKalinkaEighthMs = 60000.0 / (150.0 * 2.0);

std::vector<Phrase> korobeinikiPhrases()
{
    const std::vector<MelTone> a = {
        {76, 2}, {71, 1}, {72, 1}, {74, 2}, {72, 1}, {71, 1},
        {69, 2}, {69, 1}, {72, 1}, {76, 2}, {74, 1}, {72, 1},
        {71, 3}, {72, 1}, {74, 2}, {76, 2},
        {72, 2}, {69, 2}, {69, 3}, {0, 1}
    };
    const std::vector<MelTone> b = {
        {74, 2}, {74, 1}, {77, 1}, {81, 2}, {79, 1}, {77, 1},
        {76, 3}, {72, 1}, {76, 2}, {74, 1}, {72, 1},
        {71, 2}, {71, 1}, {72, 1}, {74, 2}, {76, 2},
        {72, 2}, {69, 2}, {69, 3}, {0, 1}
    };
    const std::vector<int> bassA = {
        45, 52, 45, 52, 45, 52, 45, 52,
        43, 50, 43, 50, 45, 52, 45, 52
    };
    const std::vector<int> bassB = {
        50, 57, 50, 57, 45, 52, 45, 52,
        40, 47, 40, 47, 45, 52, 45, 52
    };
    return {
        {32.0, a, bassA}, {32.0, a, bassA},
        {32.0, b, bassB}, {32.0, a, bassA}
    };
}

std::vector<Phrase> troikaPhrases()
{
    const std::vector<MelTone> a = {
        {71, 1}, {77, 2}, {76, 1}, {74, 2}, {72, 2},
        {71, 1}, {71, 2}, {70, 1}, {71, 2}, {65, 2.0 / 3.0},
        {67, 2.0 / 3.0}, {65, 2.0 / 3.0}, {65, 1}, {77, 2},
        {76, 1}, {74, 2}, {72, 2}, {71, 1}, {71, 2}, {70, 1},
        {71, 2}, {71, 2}
    };
    const std::vector<int> bassA = {
        47, 54, 47, 54, 52, 59, 48, 55,
        47, 54, 47, 54, 52, 59, 47, 54
    };
    const std::vector<MelTone> b = {
        {69, 1}, {81, 2}, {79, 1}, {79, 1}, {77, 1}, {77, 2},
        {65, 1}, {77, 2}, {76, 1}, {76, 1}, {74, 1}, {74, 2},
        {74, 1}, {72, 1}, {74, 1}, {76, 1}, {77, 2}, {65, 2},
        {74, 1}, {72, 1}, {71, 1}, {69, 1}, {71, 2}, {71, 1}, {72, 1}
    };
    const std::vector<int> bassB = {
        45, 52, 45, 52, 50, 57, 45, 52,
        47, 54, 47, 54, 50, 57, 47, 54
    };
    const std::vector<MelTone> c = {
        {74, 2}, {74, 2}, {74, 2}, {72, 1}, {71, 1},
        {72, 2}, {72, 2}, {72, 2}, {71, 1}, {69, 1},
        {71, 2}, {71, 2}, {71, 1}, {74, 1}, {72, 1}, {71, 1},
        {70, 2}, {67, 2}, {65, 2}, {71, 1}, {72, 1},
        {74, 2}, {74, 2}, {74, 2}, {72, 1}, {74, 1},
        {76, 2}, {76, 2}, {76, 2}, {74, 1}, {76, 1},
        {77, 2}, {65, 2}, {74, 1}, {72, 1}, {71, 1}, {69, 1},
        {71, 2}, {71, 2}, {71, 4}
    };
    const std::vector<int> bassC = {
        50, 57, 50, 57, 45, 52, 45, 52,
        52, 59, 52, 59, 48, 55, 47, 54,
        50, 57, 50, 57, 52, 59, 52, 59,
        50, 57, 50, 57, 47, 54, 47, 54
    };
    return {{32.0, a, bassA}, {32.0, b, bassB}, {64.0, c, bassC}};
}

std::vector<Phrase> kalinkaPhrases()
{
    const std::vector<MelTone> chorus = {
        {71, 2},
        {69, 2}, {65, 1}, {67, 1}, {69, 2}, {65, 1}, {67, 1},
        {69, 2}, {67, 1}, {65, 1}, {64, 2}, {71, 1}, {71, 1},
        {69, 1.5}, {67, 0.5}, {65, 1}, {67, 1},
        {69, 2}, {65, 1}, {67, 1}, {69, 2}, {67, 1}, {65, 1}, {64, 2}
    };
    const std::vector<int> bassChorus = {
        52, 47, 54, 47, 54, 47, 54, 52, 59,
        47, 54, 47, 54, 47, 54, 52
    };
    const std::vector<MelTone> coda = {{76, 4}, {74, 4}};
    const std::vector<int> bassCoda = {52, 59, 50, 57};
    return {
        {32.0, chorus, bassChorus}, {32.0, chorus, bassChorus},
        {8.0, coda, bassCoda},
        {32.0, chorus, bassChorus}, {32.0, chorus, bassChorus},
        {8.0, coda, bassCoda}
    };
}

QByteArray renderPhrases(const std::vector<Phrase> &phrases, double eighthMs,
                         PcmSynth::Wave leadWave)
{
    std::vector<PcmSynth::Note> notes;
    double phraseStart = 0.0;
    for (const Phrase &phrase : phrases) {
        double local = 0.0;
        for (const MelTone &tone : phrase.melody) {
            if (tone.midi > 0) {
                PcmSynth::Note lead;
                lead.frequency = midiFrequency(tone.midi);
                lead.startMs = static_cast<int>(
                    std::lround((phraseStart + local) * eighthMs));
                lead.durationMs = std::max(
                    70, static_cast<int>(std::lround(tone.eighths * eighthMs * 0.88)));
                lead.volume = 0.165;
                lead.wave = leadWave;
                notes.push_back(lead);
            }
            local += tone.eighths;
        }
        for (size_t i = 0; i < phrase.bass.size(); ++i) {
            if (phrase.bass[i] <= 0)
                continue;
            PcmSynth::Note low;
            low.frequency = midiFrequency(phrase.bass[i]);
            low.startMs = static_cast<int>(
                std::lround((phraseStart + static_cast<double>(i) * 2.0) * eighthMs));
            low.durationMs = std::max(80, static_cast<int>(std::lround(eighthMs * 1.8)));
            low.volume = 0.135;
            low.wave = PcmSynth::Wave::Triangle;
            notes.push_back(low);
        }
        phraseStart += phrase.length;
    }
    return toBuffer(PcmSynth::render(
        notes, static_cast<int>(std::lround(phraseStart * eighthMs))));
}

std::array<QByteArray, 3> buildMusicTracks()
{
    return {
        renderPhrases(korobeinikiPhrases(), kDanceEighthMs, PcmSynth::Wave::Pulse25),
        renderPhrases(troikaPhrases(), kDanceEighthMs, PcmSynth::Wave::Square),
        renderPhrases(kalinkaPhrases(), kKalinkaEighthMs, PcmSynth::Wave::Pulse25)
    };
}

} // namespace

// One QIODevice feeds a single QAudioSink. BGM loops seamlessly at its sample
// cursor, while short SFX voices are mixed on top and never interrupt it.
class ArcadeAudioSource final : public QIODevice
{
public:
    explicit ArcadeAudioSource(QObject *parent = nullptr)
        : QIODevice(parent)
    {
        open(QIODevice::ReadOnly);
    }

    void setMusic(QByteArray music)
    {
        QMutexLocker locker(&m_mutex);
        m_music = std::move(music);
        m_musicPos = 0;
    }

    void setBgmActive(bool active)
    {
        QMutexLocker locker(&m_mutex);
        m_bgmActive = active;
    }

    void rewindMusic()
    {
        QMutexLocker locker(&m_mutex);
        m_musicPos = 0;
    }

    void setMusicGain(float gain)
    {
        QMutexLocker locker(&m_mutex);
        m_musicGain = std::clamp(gain, 0.0f, 1.0f);
    }

    void setSfxGain(float gain)
    {
        QMutexLocker locker(&m_mutex);
        m_sfxGain = std::clamp(gain, 0.0f, 1.0f);
    }

    void enqueueSfx(const QByteArray &buffer)
    {
        if (buffer.isEmpty())
            return;
        QMutexLocker locker(&m_mutex);
        if (m_voices.size() >= 8)
            m_voices.removeFirst();
        Voice voice;
        voice.data = buffer;
        m_voices.push_back(std::move(voice));
    }

    bool hasPlayableData() const
    {
        QMutexLocker locker(&m_mutex);
        return (m_bgmActive && !m_music.isEmpty()) || !m_voices.isEmpty();
    }

    qint64 bytesAvailable() const override
    {
        QMutexLocker locker(&m_mutex);
        if (!((m_bgmActive && !m_music.isEmpty()) || !m_voices.isEmpty()))
            return QIODevice::bytesAvailable();
        return QIODevice::bytesAvailable() + 32768;
    }

    bool isSequential() const override { return true; }

protected:
    qint64 readData(char *data, qint64 maxSize) override
    {
        if (!data || maxSize < 4)
            return 0;
        const int frames = static_cast<int>(maxSize / 4);

        thread_local std::vector<float> mix;
        mix.assign(static_cast<size_t>(frames), 0.0f);

        QMutexLocker locker(&m_mutex);
        const bool hasMusic = m_bgmActive && !m_music.isEmpty();
        if (!hasMusic && m_voices.isEmpty())
            return 0;

        if (hasMusic) {
            const auto *samples = reinterpret_cast<const int16_t *>(m_music.constData());
            const int musicFrames = static_cast<int>(m_music.size() / sizeof(int16_t));
            int pos = m_musicPos;
            for (int i = 0; i < frames; ++i) {
                mix[static_cast<size_t>(i)] +=
                    static_cast<float>(samples[pos]) * m_musicGain;
                if (++pos >= musicFrames)
                    pos = 0;
            }
            m_musicPos = pos;
        }

        for (int v = static_cast<int>(m_voices.size()) - 1; v >= 0; --v) {
            Voice &voice = m_voices[v];
            const int total = static_cast<int>(voice.data.size() / sizeof(int16_t));
            const auto *samples = reinterpret_cast<const int16_t *>(voice.data.constData());
            const int count = std::min(frames, total - voice.pos);
            for (int i = 0; i < count; ++i)
                mix[static_cast<size_t>(i)] +=
                    static_cast<float>(samples[voice.pos + i]) * m_sfxGain;
            voice.pos += std::max(0, count);
            if (voice.pos >= total)
                m_voices.removeAt(v);
        }

        auto *out = reinterpret_cast<int16_t *>(data);
        for (int i = 0; i < frames; ++i) {
            const float sample = std::clamp(mix[static_cast<size_t>(i)],
                                            -32768.0f, 32767.0f);
            const int16_t value = static_cast<int16_t>(std::lround(sample));
            out[i * 2] = value;
            out[i * 2 + 1] = value;
        }
        return static_cast<qint64>(frames) * 4;
    }

    qint64 writeData(const char *, qint64) override { return -1; }

private:
    struct Voice {
        QByteArray data;
        int pos = 0;
    };

    mutable QMutex m_mutex;
    QByteArray m_music;
    int m_musicPos = 0;
    bool m_bgmActive = false;
    float m_musicGain = 0.70f;
    float m_sfxGain = 0.90f;
    QList<Voice> m_voices;
};

AudioEngine::AudioEngine(QObject *parent)
    : QObject(parent)
{
    QAudioFormat format;
    format.setSampleRate(PcmSynth::SampleRate);
    format.setChannelCount(2);
    format.setSampleFormat(QAudioFormat::Int16);

    const QAudioDevice output = QMediaDevices::defaultAudioOutput();
    if (!output.isNull()) {
        m_sink = new QAudioSink(output, format, this);
        m_source = new ArcadeAudioSource(this);
        m_audioAvailable = m_source->isOpen();
    }

    // QA runs can scale the physical output down without altering the saved
    // preferences or the slider values shown in the UI.
    bool qaVolumeOk = false;
    const double qaScale = qEnvironmentVariable("TETRIS_QA_VOLUME").toDouble(&qaVolumeOk);
    if (qaVolumeOk)
        m_outputScale = std::clamp(qaScale, 0.0, 1.0);

    // Restore volume and track preferences.
    if (!QCoreApplication::organizationName().isEmpty()
        || !QCoreApplication::applicationName().isEmpty()) {
        QSettings settings;
        m_musicVolume = std::clamp(
            settings.value(QStringLiteral("musicVolume"), m_musicVolume).toDouble(),
            0.0, 1.0);
        m_sfxVolume = std::clamp(
            settings.value(QStringLiteral("sfxVolume"), m_sfxVolume).toDouble(),
            0.0, 1.0);
        m_musicTrack = std::clamp(
            settings.value(QStringLiteral("musicTrack"), m_musicTrack).toInt(),
            0, 2);
    }
    if (m_source) {
        m_source->setMusicGain(static_cast<float>(m_musicVolume * m_outputScale));
        m_source->setSfxGain(static_cast<float>(m_sfxVolume * m_outputScale));
    }

    buildSounds();
    m_musicTracks = buildMusicTracks();
    if (m_source)
        m_source->setMusic(m_musicTracks[static_cast<size_t>(m_musicTrack)]);
}

AudioEngine::~AudioEngine()
{
    if (m_sink)
        m_sink->stop();
}

void AudioEngine::buildSounds()
{
    m_sfxMove = renderArpeggio({79, 84}, 24, 0.075, PcmSynth::Wave::Pulse25, 0);
    m_sfxRotate = renderArpeggio({79, 86}, 21, 0.085, PcmSynth::Wave::Pulse25, 3);
    m_sfxHold = renderArpeggio({72, 76, 79}, 30, 0.085, PcmSynth::Wave::Pulse25, 4);
    m_sfxLock = renderArpeggio({45}, 20, 0.09, PcmSynth::Wave::Triangle, 0);

    std::vector<PcmSynth::Note> drop;
    const int dropMidi[3] = {55, 48, 40};
    const int dropStart[3] = {0, 28, 58};
    const int dropDuration[3] = {30, 34, 68};
    const double dropVolume[3] = {0.11, 0.10, 0.13};
    for (int i = 0; i < 3; ++i) {
        PcmSynth::Note note;
        note.frequency = midiFrequency(dropMidi[i]);
        note.startMs = dropStart[i];
        note.durationMs = dropDuration[i];
        note.volume = dropVolume[i];
        note.wave = PcmSynth::Wave::Triangle;
        drop.push_back(note);
    }
    m_sfxHardDrop = toBuffer(PcmSynth::render(drop, 145));

    m_sfxClear[0] = renderArpeggio({72, 76, 79, 84}, 55, 0.10, PcmSynth::Wave::Pulse25, 5);
    m_sfxClear[1] = m_sfxClear[0];
    m_sfxClear[2] = renderArpeggio({72, 76, 79, 84, 88}, 55, 0.10, PcmSynth::Wave::Pulse25, 5);
    m_sfxClear[3] = renderArpeggio({74, 79, 83, 86, 91, 95}, 55, 0.105, PcmSynth::Wave::Pulse25, 5);
    m_sfxClear[4] = renderArpeggio({72, 76, 79, 84, 79, 84, 88, 91, 96}, 48, 0.11,
                                   PcmSynth::Wave::Pulse25, 3);

    m_sfxLevelUp = renderArpeggio({72, 74, 76, 79, 81, 84, 88}, 60, 0.105,
                                  PcmSynth::Wave::Pulse25, 4);
    m_sfxVictory = renderArpeggio({72, 76, 79, 84, 79, 84, 88, 91, 96}, 85, 0.11,
                                  PcmSynth::Wave::Square, 7);

    std::vector<PcmSynth::Note> over;
    const int overMidi[5] = {67, 64, 60, 55, 48};
    const int overStart[5] = {0, 145, 300, 470, 680};
    const int overDuration[5] = {140, 150, 160, 190, 430};
    for (int i = 0; i < 5; ++i) {
        PcmSynth::Note note;
        note.frequency = midiFrequency(overMidi[i]);
        note.startMs = overStart[i];
        note.durationMs = overDuration[i];
        note.volume = 0.11;
        note.wave = PcmSynth::Wave::Triangle;
        over.push_back(note);
    }
    m_sfxGameOver = toBuffer(PcmSynth::render(over, 1160));
}

void AudioEngine::kickSink()
{
    if (!m_audioAvailable || !m_sink || !m_source || !m_source->hasPlayableData())
        return;
    const QAudio::State state = m_sink->state();
    if (state == QAudio::StoppedState || state == QAudio::IdleState)
        m_sink->start(m_source);
    else if (state == QAudio::SuspendedState)
        m_sink->resume();
}

void AudioEngine::enqueueSfx(const QByteArray &buffer)
{
    if (buffer.isEmpty() || !m_audioAvailable || !m_source)
        return;
    m_source->enqueueSfx(buffer);
    kickSink();
}

void AudioEngine::playMove()
{
    if (m_sfxEnabled)
        enqueueSfx(m_sfxMove);
}

void AudioEngine::playRotate()
{
    if (m_sfxEnabled)
        enqueueSfx(m_sfxRotate);
}

void AudioEngine::playHardDrop()
{
    if (m_sfxEnabled)
        enqueueSfx(m_sfxHardDrop);
}

void AudioEngine::playLock()
{
    if (m_sfxEnabled)
        enqueueSfx(m_sfxLock);
}

void AudioEngine::playClear(int linesCleared)
{
    if (!m_sfxEnabled)
        return;
    enqueueSfx(m_sfxClear[std::clamp(linesCleared, 1, 4)]);
}

void AudioEngine::playLevelUp()
{
    if (m_sfxEnabled)
        enqueueSfx(m_sfxLevelUp);
}

void AudioEngine::playGameOver()
{
    if (m_sfxEnabled)
        enqueueSfx(m_sfxGameOver);
}

void AudioEngine::playVictory()
{
    if (m_sfxEnabled)
        enqueueSfx(m_sfxVictory);
}

void AudioEngine::playHold()
{
    if (m_sfxEnabled)
        enqueueSfx(m_sfxHold);
}

void AudioEngine::startMusic()
{
    if (!m_musicEnabled)
        return;
    if (m_musicPlaying && !m_musicPaused)
        return;
    m_musicPlaying = true;
    m_musicPaused = false;
    if (m_source)
        m_source->setBgmActive(true);
    kickSink();
}

void AudioEngine::stopMusic()
{
    m_musicPlaying = false;
    m_musicPaused = false;
    if (m_source) {
        m_source->setBgmActive(false);
        m_source->rewindMusic();
    }
}

void AudioEngine::pauseMusic()
{
    if (!m_musicPlaying || m_musicPaused)
        return;
    m_musicPaused = true;
    // Keep the sample cursor: only stop feeding the music layer. Any queued
    // clear/level-up SFX still finishes on its own.
    if (m_source)
        m_source->setBgmActive(false);
}

void AudioEngine::resumeMusic()
{
    if (!m_musicEnabled)
        return;
    if (!m_musicPlaying) {
        startMusic();
        return;
    }
    if (!m_musicPaused)
        return;
    m_musicPaused = false;
    if (m_source)
        m_source->setBgmActive(true);
    kickSink();
}

void AudioEngine::toggleMusic()
{
    setMusicEnabled(!m_musicEnabled);
}

void AudioEngine::setMusicEnabled(bool enabled)
{
    if (m_musicEnabled == enabled)
        return;
    m_musicEnabled = enabled;
    if (!enabled)
        stopMusic();
    emit musicEnabledChanged();
}

void AudioEngine::setSfxEnabled(bool enabled)
{
    if (m_sfxEnabled == enabled)
        return;
    m_sfxEnabled = enabled;
    emit sfxEnabledChanged();
}

void AudioEngine::setMusicVolume(qreal volume)
{
    const qreal clamped = std::clamp(qRound(volume * 100.0) / 100.0, 0.0, 1.0);
    if (qFuzzyCompare(m_musicVolume + 1.0, clamped + 1.0))
        return;
    m_musicVolume = clamped;
    if (m_source)
        m_source->setMusicGain(static_cast<float>(m_musicVolume * m_outputScale));
    if (!QCoreApplication::organizationName().isEmpty()
        || !QCoreApplication::applicationName().isEmpty()) {
        QSettings settings;
        settings.setValue(QStringLiteral("musicVolume"), m_musicVolume);
    }
    emit musicVolumeChanged();
}

void AudioEngine::setSfxVolume(qreal volume)
{
    const qreal clamped = std::clamp(qRound(volume * 100.0) / 100.0, 0.0, 1.0);
    if (qFuzzyCompare(m_sfxVolume + 1.0, clamped + 1.0))
        return;
    m_sfxVolume = clamped;
    if (m_source)
        m_source->setSfxGain(static_cast<float>(m_sfxVolume * m_outputScale));
    if (!QCoreApplication::organizationName().isEmpty()
        || !QCoreApplication::applicationName().isEmpty()) {
        QSettings settings;
        settings.setValue(QStringLiteral("sfxVolume"), m_sfxVolume);
    }
    emit sfxVolumeChanged();
}

QStringList AudioEngine::musicTrackNames() const
{
    return {
        tr("A 货郎"),
        tr("B 三套车"),
        tr("C 卡林卡")
    };
}

void AudioEngine::setMusicTrack(int track)
{
    const int clamped = std::clamp(track, 0, 2);
    if (m_musicTrack == clamped)
        return;
    m_musicTrack = clamped;
    if (m_source) {
        // setMusic resets the loop cursor so the new theme begins cleanly.
        m_source->setMusic(m_musicTracks[static_cast<size_t>(m_musicTrack)]);
        if (m_musicPlaying && !m_musicPaused) {
            m_source->setBgmActive(true);
            kickSink();
        }
    }
    if (!QCoreApplication::organizationName().isEmpty()
        || !QCoreApplication::applicationName().isEmpty()) {
        QSettings settings;
        settings.setValue(QStringLiteral("musicTrack"), m_musicTrack);
    }
    emit musicTrackChanged();
}
