#ifndef KTD_MAINWINDOW_H
#define KTD_MAINWINDOW_H

#include <QFrame>
#include <QGridLayout>
#include <QMainWindow>
#include <QPointer>
#include <QString>
#include <QTimer>
#include <QVBoxLayout>
#include <memory>
#include <optional>
#include "ktd/LevelData.h"
#include "ktd/LevelLoader.h"
#include "ktd/MusicPlayer.h"

namespace ktd {

class GameView;

// Vereiste 56: 56. meaningful usage of a GUI (not just a screen that shows some text and a textfield)
// Het hele spel wordt in het venster gespeeld. De speler klikt op een bouwplek voor een menu met torens, prijzen en een
// voorbeeld van het bereik, gooit met de rechtermuisknop een vuurbal en verplaatst de vlag van een Barracks met de muis (groen
// = mag, rood = mag niet). De kaart, vijanden, kogels en animaties worden 60 keer per seconde bijgewerkt en schalen mee met
// het venster. MainWindow regelt wat er te zien is: eerst het startscherm met de levelkeuze, dan het spel met een
// pauzemenu (hervatten, opnieuw beginnen, verlaten) en op het einde een eindscherm met knoppen om opnieuw te spelen of een
// ander level te kiezen.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void showStartScreen();
    void loadLevel(int number);
    void checkLevelLoaded();
    void startGame();   // begint (opnieuw) aan het geladen level; ook de knoppen "Opnieuw spelen" en "Opnieuw beginnen"

private:
    QVBoxLayout* openPanel(const QString& title);   // donker paneel met een titel, midden op het speelveld
    void showPauseMenu(GameView* view);
    void addSoundButton(QVBoxLayout* content);   // zet het geluid aan of uit; blijft zo bij een nieuw spel of level
    void showEndScreen(const QString& title, const QString& message);
    void fitWindowToMap();

    std::unique_ptr<AsyncLevelLoader> m_loader;   // een loader leest één bestand, dus elk level krijgt een nieuwe
    QTimer m_pollTimer;
    int m_levelNumber = 1;              // het gekozen level
    std::optional<LevelData> m_level;   // leeg = het bestand werkte niet, gebruik het ingebouwde level
    QGridLayout* m_layout = nullptr;    // van het huidige spel; het eindscherm komt in dezelfde cel als het speelveld
    QPointer<QFrame> m_pauseMenu;       // alleen tijdens de pauze; wordt vanzelf leeg als het spel verwijderd wordt
    MusicPlayer m_music;
};

}

#endif  // KTD_MAINWINDOW_H
