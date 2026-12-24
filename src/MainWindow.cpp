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
#include <memory>
#include <string>
#include <utility>
#include <QScreen>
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

QPushButton* addButton(QVBoxLayout* content, const QString& text, int fontSize, bool bold)
{
    auto* button = new QPushButton(text);
    button->setFont(QFont("Arial", fontSize, bold ? QFont::Bold : QFont::Normal));
    button->setFocusPolicy(Qt::NoFocus);   // de toetsen blijven voor het speelveld: spatie hervat het spel
    content->addWidget(button, 0, Qt::AlignCenter);
    return button;
}

}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Kingdom TD");

    showStartScreen();
    fitWindowToMap();

    m_music.playFolder(QCoreApplication::applicationDirPath() + "/music");
    connect(&m_pollTimer, &QTimer::timeout, this, &MainWindow::checkLevelLoaded);
}

void MainWindow::showStartScreen()
{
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
    Game game = m_level.has_value() ? Game::fromLevel(*m_level) : Game::level(m_levelNumber);
    const int level = m_level.has_value() ? m_level->number : m_levelNumber;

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

    connect(view, &GameView::pauseChanged, this, [this, view](bool paused) {
        if (paused) {
            showPauseMenu(view);
        } else if (!m_pauseMenu.isNull()) {
            m_pauseMenu->hide();
            m_pauseMenu->deleteLater();   // pas later: we kunnen hier nog in de klik op "Hervatten" zitten
        }
    });

    setCentralWidget(central);   // vervangt (en verwijdert) het startscherm of het vorige spel
    view->setFocus();            // zodat de toetsen (pauze, route) meteen werken
}

QVBoxLayout* MainWindow::openPanel(const QString& title)
{
    auto* panel = new QFrame(centralWidget());
    panel->setObjectName("panel");
    panel->setStyleSheet("#panel { background: rgba(0, 0, 0, 200); border-radius: 12px; }"
                         "QLabel { color: white; }");

    auto* titleLabel = new QLabel(title, panel);
    titleLabel->setFont(QFont("Arial", 36, QFont::Bold));
    titleLabel->setAlignment(Qt::AlignCenter);

    auto* content = new QVBoxLayout(panel);
    content->setContentsMargins(40, 24, 40, 28);
    content->setSpacing(14);
    content->addWidget(titleLabel);

    // Zelfde cel als het speelveld: het paneel ligt er in het midden bovenop, ook als het venster van grootte verandert.
    m_layout->addWidget(panel, 0, 0, Qt::AlignCenter);
    panel->raise();
    return content;
}

void MainWindow::showPauseMenu(GameView* view)
{
    QVBoxLayout* content = openPanel("Pauze");
    m_pauseMenu = qobject_cast<QFrame*>(content->parentWidget());

    connect(addButton(content, "Hervatten", 14, true), &QPushButton::clicked, view, &GameView::togglePause);
    connect(addButton(content, "Opnieuw beginnen", 12, false), &QPushButton::clicked, this, &MainWindow::startGame);
    addSoundButton(content);
    connect(addButton(content, "Verlaten", 12, false), &QPushButton::clicked, this, &MainWindow::showStartScreen);
}

void MainWindow::addSoundButton(QVBoxLayout* content)
{
    QPushButton* button = addButton(content, "", 12, false);
    const auto showState = [this, button]() {
        button->setText(m_music.isMuted() ? "Geluid: uit" : "Geluid: aan");
    };
    showState();
    connect(button, &QPushButton::clicked, this, [this, showState]() {
        m_music.setMuted(!m_music.isMuted());
        showState();
    });
}

void MainWindow::showEndScreen(const QString& title, const QString& message)
{
    QVBoxLayout* content = openPanel(title);

    auto* messageLabel = new QLabel(message);
    messageLabel->setFont(QFont("Arial", 14));
    messageLabel->setAlignment(Qt::AlignCenter);
    content->addWidget(messageLabel);

    connect(addButton(content, "Opnieuw spelen", 14, true), &QPushButton::clicked, this, &MainWindow::startGame);
    connect(addButton(content, "Ander level kiezen", 12, false), &QPushButton::clicked, this, &MainWindow::showStartScreen);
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
