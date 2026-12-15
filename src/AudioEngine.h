#ifndef AUDIOENGINE_H
#define AUDIOENGINE_H

#include <QByteArray>
#include <QObject>
#include <QStringList>

#include <array>

QT_BEGIN_NAMESPACE
class QAudioSink;
QT_END_NAMESPACE

class ArcadeAudioSource;

// Pre-rendered chiptune sound effects and a single mixed output stream.
// The music never gets stopped or restarted by a sound effect: both are mixed
// sample-accurately by ArcadeAudioSource, so pause/resume also keeps its cue.
class AudioEngine : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool musicEnabled READ musicEnabled WRITE setMusicEnabled NOTIFY musicEnabledChanged)
    Q_PROPERTY(bool sfxEnabled READ sfxEnabled WRITE setSfxEnabled NOTIFY sfxEnabledChanged)
    Q_PROPERTY(qreal musicVolume READ musicVolume WRITE setMusicVolume NOTIFY musicVolumeChanged)
    Q_PROPERTY(qreal sfxVolume READ sfxVolume WRITE setSfxVolume NOTIFY sfxVolumeChanged)
    Q_PROPERTY(int musicTrack READ musicTrack WRITE setMusicTrack NOTIFY musicTrackChanged)
    Q_PROPERTY(QStringList musicTrackNames READ musicTrackNames CONSTANT)

public:
    explicit AudioEngine(QObject *parent = nullptr);
    ~AudioEngine() override;

    bool musicEnabled() const { return m_musicEnabled; }
    bool sfxEnabled() const { return m_sfxEnabled; }
    qreal musicVolume() const { return m_musicVolume; }
    qreal sfxVolume() const { return m_sfxVolume; }
    int musicTrack() const { return m_musicTrack; }
    QStringList musicTrackNames() const;

    Q_INVOKABLE void playMove();
    Q_INVOKABLE void playRotate();
    Q_INVOKABLE void playHardDrop();
    Q_INVOKABLE void playDrop() { playHardDrop(); } // backwards-compatible name
    Q_INVOKABLE void playLock();
    Q_INVOKABLE void playClear(int linesCleared);
    Q_INVOKABLE void playLevelUp();
    Q_INVOKABLE void playGameOver();
    Q_INVOKABLE void playVictory();
    Q_INVOKABLE void playHold();

    Q_INVOKABLE void startMusic();
    Q_INVOKABLE void stopMusic();
    Q_INVOKABLE void pauseMusic();
    Q_INVOKABLE void resumeMusic();
    Q_INVOKABLE void toggleMusic();

public slots:
    void setMusicEnabled(bool enabled);
    void setSfxEnabled(bool enabled);
    void setMusicVolume(qreal volume);
    void setSfxVolume(qreal volume);
    void setMusicTrack(int track);

signals:
    void musicEnabledChanged();
    void sfxEnabledChanged();
    void musicVolumeChanged();
    void sfxVolumeChanged();
    void musicTrackChanged();

private:
    void enqueueSfx(const QByteArray &buffer);
    void kickSink();
    void buildSounds();

    QAudioSink *m_sink = nullptr;
    ArcadeAudioSource *m_source = nullptr;
    bool m_audioAvailable = false;
    bool m_musicEnabled = true;
    bool m_sfxEnabled = true;
    bool m_musicPlaying = false;
    bool m_musicPaused = false;
    qreal m_musicVolume = 0.70;
    qreal m_sfxVolume = 0.90;
    // Multiplied into the mixer only. QA runs set TETRIS_QA_VOLUME=0.02 to
    // stay quiet without touching the user's saved volume or slider values.
    qreal m_outputScale = 1.0;
    int m_musicTrack = 0;
    std::array<QByteArray, 3> m_musicTracks;

    QByteArray m_sfxMove;
    QByteArray m_sfxRotate;
    QByteArray m_sfxHold;
    QByteArray m_sfxHardDrop;
    QByteArray m_sfxLock;
    QByteArray m_sfxClear[5];
    QByteArray m_sfxLevelUp;
    QByteArray m_sfxGameOver;
    QByteArray m_sfxVictory;
};

#endif // AUDIOENGINE_H
