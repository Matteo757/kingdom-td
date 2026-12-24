#include "ktd/MainWindow.h"

#include <QCoreApplication>
#include <QDebug>
#include <QLabel>
#include <QVBoxLayout>
#include <exception>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <QScreen>
#include "ktd/GameView.h"
#include "ktd/Hud.h"

namespace ktd {
namespace {

constexpr int kStartLevel = 1;
constexpr int kPollIntervalMs = 30;

// Het levelbestand staat naast het programma: CMake kopieert assets/levels na het bouwen.
std::filesystem::path levelFile(int number)
{
    const std::filesystem::path folder(QCoreApplication::applicationDirPath().toStdWString());
    return folder / "levels" / ("level" + std::to_string(number) + ".json");
}

}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Kingdom TD");

    auto* loading = new QLabel("Level laden...", this);
    loading->setAlignment(Qt::AlignCenter);
    setCentralWidget(loading);
    resize(1060, 680);

    m_music.playFolder(QCoreApplication::applicationDirPath() + "/music");

    // Het levelbestand wordt in een aparte thread ingelezen; de GUI blijft intussen reageren.
    m_loader.start(levelFile(kStartLevel));
    connect(&m_pollTimer, &QTimer::timeout, this, &MainWindow::checkLevelLoaded);
    m_pollTimer.start(kPollIntervalMs);
}

void MainWindow::checkLevelLoaded()
{
    if (!m_loader.isFinished()) {
        return;
    }
    m_pollTimer.stop();

    std::optional<Game> game;
    int level = kStartLevel;
    try {
        const LevelData data = m_loader.result();
        game.emplace(Game::fromLevel(data));
        level = data.number;
    } catch (const std::exception& error) {
        // Ontbrekend of ongeldig bestand: val terug op het ingebouwde level in plaats van te stoppen.
        qWarning() << "Level kon niet geladen worden, ingebouwd level wordt gebruikt:" << error.what();
        game.emplace(Game::level(kStartLevel));
    }
    showGame(std::move(*game), level);
}

void MainWindow::showGame(Game game, int level)
{
    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);   // het speelveld vult het hele venster
    auto* view = new GameView(std::move(game), level, central);
    layout->addWidget(view);
    setCentralWidget(central);   // vervangt (en verwijdert) het label "Level laden..."

    // Het venster krijgt de verhouding van de kaart (16:9) en vult ongeveer 85% van het scherm, zonder balken.
    const QRect available = screen()->availableGeometry();
    int width = static_cast<int>(available.width() * 0.85);
    int height = width * 9 / 16;
    if (height > available.height() * 0.85) {
        height = static_cast<int>(available.height() * 0.85);
        width = height * 16 / 9;
    }
    resize(width, height);
}

}
