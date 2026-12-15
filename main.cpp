// Tetris — Blockfall Quest / 方块远征
// Entry point: C++ rules, audio and custom-painted views, loaded from Qt Quick.

#include "AudioEngine.h"
#include "GameEngine.h"
#include "RenderViews.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQmlError>
#include <QQuickWindow>
#include <QTimer>

namespace {

void wireAudio(GameEngine &game, AudioEngine &audio)
{
    QObject::connect(&game, &GameEngine::pieceRotated,
                     &audio, &AudioEngine::playRotate);
    QObject::connect(&game, &GameEngine::pieceLocked,
                     &audio, &AudioEngine::playLock);
    QObject::connect(&game, &GameEngine::hardDropped,
                     &audio, &AudioEngine::playHardDrop);
    QObject::connect(&game, &GameEngine::pieceHeld,
                     &audio, &AudioEngine::playHold);
    QObject::connect(&game, &GameEngine::linesCleared, &audio,
                     [&audio](int count, const QList<int> &) {
                         audio.playClear(count);
                     });
    QObject::connect(&game, &GameEngine::levelUp, &audio,
                     [&audio](int) { audio.playLevelUp(); });
    QObject::connect(&game, &GameEngine::gameOverReached,
                     &audio, &AudioEngine::playGameOver);
    QObject::connect(&game, &GameEngine::victoryReached,
                     &audio, &AudioEngine::playVictory);

    QObject::connect(&game, &GameEngine::phaseChanged, &audio, [&game, &audio]() {
        switch (game.phase()) {
        case GameEngine::Playing:
            audio.resumeMusic();
            break;
        case GameEngine::Paused:
            audio.pauseMusic();
            break;
        default:
            audio.stopMusic();
            break;
        }
    });

    QObject::connect(&audio, &AudioEngine::musicEnabledChanged, &game,
                     [&game, &audio]() {
                         if (!audio.musicEnabled()) {
                             audio.stopMusic();
                         } else if (game.phase() == GameEngine::Playing) {
                             audio.resumeMusic();
                         }
                     });
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("YidaoYun"));
    app.setOrganizationDomain(QStringLiteral("github.com/lsqyling"));
    app.setApplicationName(QStringLiteral("TetrisGame"));
    app.setApplicationVersion(QStringLiteral("2.0.0"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("TETRIS · 方块远征 — a handcrafted Qt 6 / C++20 Tetris."));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption screenshotOption(
        QStringList{QStringLiteral("screenshot")},
        QStringLiteral("Render the main window to a PNG and exit."),
        QStringLiteral("path"));
    const QCommandLineOption smokeOption(
        QStringList{QStringLiteral("smoke-test")},
        QStringLiteral("Load the UI, report QML warnings and exit."));
    parser.addOption(screenshotOption);
    parser.addOption(smokeOption);
    parser.process(app);

    GameEngine gameEngine;
    AudioEngine audioEngine;
    wireAudio(gameEngine, audioEngine);

    // QML singletons: the established Qt 6 module-safe pattern for instances.
    qmlRegisterSingletonInstance("GameBackend", 1, 0, "GameEngine", &gameEngine);
    qmlRegisterSingletonInstance("GameBackend", 1, 0, "AudioEngine", &audioEngine);
    // Custom-painted views. Layout stays in QML; pixel work stays in C++.
    qmlRegisterType<BoardView>("GameBackend", 1, 0, "BoardView");
    qmlRegisterType<PiecePreviewView>("GameBackend", 1, 0, "PiecePreviewView");
    qmlRegisterType<BackdropView>("GameBackend", 1, 0, "BackdropView");

    QQmlApplicationEngine engine;
    QStringList qmlWarnings;
    QObject::connect(&engine, &QQmlApplicationEngine::warnings, &app,
                     [&qmlWarnings](const QList<QQmlError> &warnings) {
                         for (const QQmlError &warning : warnings) {
                             const QString text = warning.toString();
                             qmlWarnings.append(text);
                             qWarning().noquote() << text;
                         }
                     });
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);

    engine.loadFromModule("TetrisGame", "Main");
    if (engine.rootObjects().isEmpty())
        return -1;

    const bool wantsScreenshot = parser.isSet(screenshotOption);
    const bool wantsSmokeTest = parser.isSet(smokeOption);
    if (wantsScreenshot || wantsSmokeTest) {
        const QString screenshotPath = parser.value(screenshotOption);
        QTimer::singleShot(1000, &app, [&engine, &app, &qmlWarnings,
                                        screenshotPath, wantsScreenshot,
                                        wantsSmokeTest]() {
            bool ok = qmlWarnings.isEmpty();
            if (wantsScreenshot) {
                QQuickWindow *window =
                    qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
                if (!window) {
                    ok = false;
                } else {
                    QDir().mkpath(QFileInfo(screenshotPath).absolutePath());
                    const QImage image = window->grabWindow();
                    if (image.isNull() || !image.save(screenshotPath))
                        ok = false;
                }
            }
            if (wantsSmokeTest && !qmlWarnings.isEmpty()) {
                for (const QString &warning : qmlWarnings)
                    qWarning().noquote() << "QML warning:" << warning;
            }
            QCoreApplication::exit(ok ? 0 : 2);
        });
    }

    return app.exec();
}
