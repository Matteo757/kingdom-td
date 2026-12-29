#include "ktd/MainWindow.h"

#include <QCoreApplication>
#include <QDebug>
#include <QPushButton>
#include <QToolTip>
#include <QVBoxLayout>
#include <exception>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <QScreen>
#include "ktd/GameFont.h"
#include "ktd/GameView.h"
#include "ktd/StartScreen.h"

namespace ktd {
namespace {

constexpr int kPollIntervalMs = 30;

// Het levelbestand staat naast het programma: CMake kopieert assets/levels na het bouwen.
std::filesystem::path levelFile(int number)
{
    const std::filesystem::path folder(QCoreApplication::applicationDirPath().toStdWString());
    return folder / "levels" / ("level" + std::to_string(number) + ".json");
}

// CMake kopieert ook assets/music. De naam van een bestand bepaalt wanneer het speelt: zie MusicPlayer::play().
QString musicFolder()
{
    return QCoreApplication::applicationDirPath() + "/music";
}

}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Kingdom Defense");
    QToolTip::setFont(gameFont(13));   // de uitleg bij het aanwijzen van een knop

    showStartScreen();
    fitWindowToMap();

    connect(&m_pollTimer, &QTimer::timeout, this, &MainWindow::checkLevelLoaded);
}

void MainWindow::showStartScreen()
{
    m_music.play(musicFolder(), "Menu soundtrack");
    m_board.setLight(BoardLight::Off);
    auto* start = new StartScreen(this);
    connect(start, &StartScreen::levelChosen, this, &MainWindow::loadLevel);
    setCentralWidget(start);   // vervangt (en verwijdert) een eventueel vorig spel
}

void MainWindow::loadLevel(int number)
{
    if (m_pollTimer.isActive()) {
        return;   // er wordt al een level geladen (dubbele klik)
    }
    m_levelNumber = number;
    // Het levelbestand wordt in een aparte thread ingelezen; de GUI blijft intussen reageren.
    m_loader = std::make_unique<AsyncLevelLoader>();
    m_loader->start(levelFile(number));
    m_pollTimer.start(kPollIntervalMs);
}

void MainWindow::checkLevelLoaded()
{
    if (!m_loader->isFinished()) {
        return;
    }
    m_pollTimer.stop();

    try {
        m_level = m_loader->result();
        startGame();
    } catch (const std::exception& error) {
        // Ontbrekend of ongeldig bestand: val terug op het ingebouwde level in plaats van te stoppen.
        qWarning() << "Level kon niet geladen worden, ingebouwd level wordt gebruikt:" << error.what();
        m_level.reset();
        startGame();
    }
}

void MainWindow::startGame()
{
    m_music.play(musicFolder(), "Battle soundtrack");
    Game game = m_level.has_value() ? Game::fromLevel(*m_level) : Game::level(m_levelNumber);
    const int level = m_level.has_value() ? m_level->number : m_levelNumber;

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);   // het speelveld vult het hele venster
    auto* view = new GameView(std::move(game), level, central);
    layout->addWidget(view);

    // Vereiste 52: 52. useful usage of signals/slots
    // GameView meldt met een signal alleen dat het spel gewonnen of verloren is en weet niet wie daarop reageert. MainWindow
    // luistert en toont het eindscherm. Zo kan het eindscherm veranderen zonder dat GameView aangepast moet worden.
    // De knop op dat eindscherm werkt op dezelfde manier: haar signal clicked start de slot startGame().
    connect(view, &GameView::gameWon, this, [this](int stars, int lives) {
        const QString left = lives == 1 ? "Je hebt nog 1 leven." : QString("Je hebt nog %1 levens.").arg(lives);
        showEndScreen("Gewonnen!", "Alle waves overleefd!\n" + left, "Banner-Won", stars);
    });
    connect(view, &GameView::gameOver, this, [this]() {
        showEndScreen("Verloren", "Er zijn te veel vijanden doorgekomen.", "Banner-Lost");
    });

    connect(view, &GameView::pauseChanged, this, [this, view](bool paused) {
        if (paused) {
            showPauseMenu(view);
        } else if (!m_pauseMenu.isNull()) {
            m_pauseMenu->hide();
            m_pauseMenu->deleteLater();   // pas later: we kunnen hier nog in de klik op "Hervatten" zitten
        }
    });

    connect(view, &GameView::soundNeeded, &m_sounds, &SoundPlayer::play);
    connect(&m_board, &ControlBoard::walkChanged, view, &GameView::walkSmith);
    connect(&m_board, &ControlBoard::slamPressed, view, &GameView::slamSmith);
    connect(view, &GameView::boardLightChanged, &m_board, &ControlBoard::setLight);

    setCentralWidget(central);   // vervangt (en verwijdert) het startscherm of het vorige spel
    view->setFocus();            // zodat de toetsen (pauze, route) meteen werken
}

void MainWindow::showPauseMenu(GameView* view)
{
    auto* panel = new MenuPanel("Pauze", centralWidget());
    m_pauseMenu = panel;

    connect(panel->addTextButton("Hervatten"), &QPushButton::clicked, view, &GameView::togglePause);
    connect(panel->addTextButton("Opnieuw beginnen"), &QPushButton::clicked, this, &MainWindow::startGame);
    connect(panel->addTextButton("Verlaten"), &QPushButton::clicked, this, &MainWindow::showStartScreen);
    addSoundButton(panel);
    panel->show();
}

void MainWindow::addSoundButton(MenuPanel* panel)
{
    const auto picture = [this]() { return m_music.isMuted() ? "Sound-Off" : "Sound-On"; };
    PictureButton* button = panel->addPictureButton(picture());
    button->setToolTip("Geluid aan of uit");
    connect(button, &QPushButton::clicked, this, [this, button, picture]() {
        m_music.setMuted(!m_music.isMuted());
        m_sounds.setMuted(m_music.isMuted());
        button->setPicture(picture());
    });
}

void MainWindow::showEndScreen(const QString& title, const QString& message, const QString& banner, int stars)
{
    auto* panel = new MenuPanel(title, centralWidget());
    panel->setBanner(banner);
    if (stars > 0) {
        panel->setStars(stars);
    }
    panel->setMessage(message);
    connect(panel->addTextButton("Opnieuw spelen"), &QPushButton::clicked, this, &MainWindow::startGame);
    connect(panel->addTextButton("Ander level kiezen"), &QPushButton::clicked, this, &MainWindow::showStartScreen);
    panel->show();
}

void MainWindow::fitWindowToMap()
{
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
