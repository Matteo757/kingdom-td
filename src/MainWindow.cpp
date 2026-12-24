#include "ktd/MainWindow.h"

#include <QCoreApplication>
#include <QDebug>
#include <QFont>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <exception>
#include <filesystem>
#include <string>
#include <utility>
#include <QScreen>
#include "ktd/GameView.h"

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

    try {
        m_level = m_loader.result();
        startGame();
    } catch (const std::exception& error) {
        // Ontbrekend of ongeldig bestand: val terug op het ingebouwde level in plaats van te stoppen.
        qWarning() << "Level kon niet geladen worden, ingebouwd level wordt gebruikt:" << error.what();
        m_level.reset();
        startGame();
    }
    fitWindowToMap();
}

void MainWindow::startGame()
{
    Game game = m_level.has_value() ? Game::fromLevel(*m_level) : Game::level(kStartLevel);
    const int level = m_level.has_value() ? m_level->number : kStartLevel;

    auto* central = new QWidget(this);
    m_layout = new QGridLayout(central);
    m_layout->setContentsMargins(0, 0, 0, 0);   // het speelveld vult het hele venster
    auto* view = new GameView(std::move(game), level, central);
    m_layout->addWidget(view, 0, 0);

    // Vereiste 52: 52. useful usage of signals/slots
    // GameView meldt met een signal alleen dat het spel gewonnen of verloren is en weet niet wie daarop reageert. MainWindow
    // luistert en toont het eindscherm. Zo kan het eindscherm veranderen zonder dat GameView aangepast moet worden.
    // De knop op dat eindscherm werkt op dezelfde manier: haar signal clicked start de slot startGame().
    connect(view, &GameView::gameWon, this, [this]() {
        showEndScreen("Gewonnen!", "Je hebt alle waves overleefd.");
    });
    connect(view, &GameView::gameOver, this, [this]() {
        showEndScreen("Verloren", "Er zijn te veel vijanden doorgekomen.");
    });

    setCentralWidget(central);   // vervangt (en verwijdert) het label "Level laden..." of het vorige spel
    view->setFocus();            // zodat de toetsen (pauze, route) meteen werken
}

void MainWindow::showEndScreen(const QString& title, const QString& message)
{
    auto* panel = new QFrame(centralWidget());
    panel->setObjectName("endScreen");
    panel->setStyleSheet("#endScreen { background: rgba(0, 0, 0, 200); border-radius: 12px; }"
                         "QLabel { color: white; }");

    auto* titleLabel = new QLabel(title, panel);
    titleLabel->setFont(QFont("Arial", 36, QFont::Bold));
    titleLabel->setAlignment(Qt::AlignCenter);
    auto* messageLabel = new QLabel(message, panel);
    messageLabel->setFont(QFont("Arial", 14));
    messageLabel->setAlignment(Qt::AlignCenter);
    auto* again = new QPushButton("Opnieuw spelen", panel);
    again->setFont(QFont("Arial", 14, QFont::Bold));
    connect(again, &QPushButton::clicked, this, &MainWindow::startGame);

    auto* content = new QVBoxLayout(panel);
    content->setContentsMargins(40, 24, 40, 28);
    content->setSpacing(14);
    content->addWidget(titleLabel);
    content->addWidget(messageLabel);
    content->addWidget(again, 0, Qt::AlignCenter);

    // Zelfde cel als het speelveld: het paneel ligt er in het midden bovenop, ook als het venster van grootte verandert.
    m_layout->addWidget(panel, 0, 0, Qt::AlignCenter);
    panel->raise();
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
