# Kingdom Defense

Een tower defense game in C++20 en Qt 6, geïnspireerd op Kingdom Rush. Vijanden lopen over een pad naar je kasteel. Jij bouwt torens op de bouwplekken om ze tegen te houden, en gooit af en toe een vuurbal.

Gemaakt door Matteo Belmans (Matteo757) als eindopdracht C++.

## Inhoud

1. [Spelen](#spelen)
2. [Build-handleiding](#build-handleiding)
3. [UML-diagram](#uml-diagram)
4. [Het PSoC-bord](#het-psoc-bord)
5. [Projectstructuur](#projectstructuur)
6. [Levels aanpassen](#levels-aanpassen)
7. [Tests](#tests)
8. [Bug tickets](#bug-tickets)
9. [Credits en licenties](#credits-en-licenties)

## Spelen

| Actie | Besturing |
|---|---|
| Level kiezen | Klik op het startscherm op een vakje met een nummer. Een grijs vakje met een slot is nog niet speelbaar. Het 3D-zwaard draait vanzelf; sleep met de linkermuisknop om het zelf te draaien |
| Toren bouwen | Linkermuisknop op een bouwplek (het bordje) opent het bouwmenu rond die plek. Klik op een vakje om die toren te bouwen; een grijs vakje is te duur. Rechtermuisknop, `Esc` of een klik ernaast sluit het menu |
| Toren upgraden of verkopen | Linkermuisknop op een toren opent een ring rond die toren: bovenaan upgrade je, onderaan verkoop je. Grijs met een rode prijs is te duur, `Max` is het hoogste level. Rechtermuisknop, `Esc` of een klik ernaast sluit het menu |
| Volgende wave bekijken | Wijs de ronde knop met de schedel aan: je ziet welke vijanden eraan komen, met hun aantal |
| Tips | Een nieuwe speler krijgt vijf korte tips. Klik op een tip voor de volgende of op het kruisje om te stoppen. Ze komen niet terug, ook niet na een herstart; toets `H` toont ze opnieuw |
| Vuurbal gooien | Klik linksonder op het vakje met de vuurbal en daarna op de kaart, of klik meteen met de rechtermuisknop op de kaart |
| Boeren plaatsen | Klik linksonder op het vakje met de hooivorken en daarna op de weg, of dubbelklik met de rechtermuisknop op de weg |
| De Smid kopen | Klik linksonder op zijn portret. Hij kost 200 goud; heb je te weinig, dan is het portret donker en de prijs rood |
| De Smid verplaatsen | Klik op de Smid (of op zijn portret linksonder) en daarna op een plek op de weg. Rechtermuisknop of `Esc` annuleert |
| Hamerslag van de Smid | Klik linksonder op het vakje met de hamer |
| Spelen met het PSoC-bord (hoeft niet) | Hou `BTN0` of `BTN1` ingedrukt om de Smid te laten lopen; `SW2` is de hamerslag. Zie [Het PSoC-bord](#het-psoc-bord) |
| Gekozen spreuk annuleren | Klik nog eens op het vakje, of gebruik de rechtermuisknop of `Esc` |
| Bereik van een toren bekijken | Klik op een toren: alleen zijn bereik verschijnt (met het level van dat moment). Een andere toren kiezen vervangt de zone; klikken op een lege plek of `Esc` verbergt hem. Wijs je in het bouwmenu een toren aan, dan zie je het bereik van die toren op de bouwplek |
| Vlag van een barracks plaatsen of verplaatsen | Klik op het vakje met de vlag in de ring rond de barracks, of klik op de vlag zelf. Links klikken plaatst de vlag, rechtermuisknop of `Esc` annuleert |
| Route tonen of verbergen | Toets `P` (handig om de waypoints te controleren) |
| Pauzeren of hervatten | Klik op de pauzeknop rechtsboven of druk op `Spatie`. Alles staat stil, ook de wavetimer, en een menu toont **Hervatten**, **Opnieuw beginnen** (zelfde level vanaf het begin), **Verlaten** (terug naar het startscherm) en een luidspreker die het geluid aan of uit zet (blijft zo tot je het programma sluit). `Esc` hervat ook |

- **Torens:** boogschutter (fysieke schade), mage (magische schade), kanon, artillerie en barracks (soldaten die vijanden tegenhouden). Elke toren kan tot level 3 geüpgraded worden.
- **De vlag van een barracks:** de soldaten lopen langs de weg naar hun vlag en houden vijanden bij de vlag tegen. Tijdens het plaatsen volgt een vlag de muis: groen betekent dat het mag, rood met een kruis en "Alleen op de weg!" betekent dat het niet mag. Een vlag kan alleen op de weg staan, binnen de kaart en niet op een bouwplek. Verplaats je de vlag, dan laten vechtende soldaten hun vijand los en lopen ze naar de nieuwe plek.
- **Boeren:** je zet gratis twee boeren op een plek naar keuze op de weg. Ze houden vijanden tegen zoals de soldaten van een barracks, maar zijn zwakker en komen niet terug als ze sneuvelen. Na 20 seconden vertrekken ze. Zijn ze weg, dan duurt het 15 seconden voor er nieuwe klaarstaan.
- **De Smid (hero):** een sterke maar trage dwerg die je één keer per spel koopt voor 200 goud. Hij stapt uit zichzelf af op vijanden in zijn buurt, houdt er één tegelijk tegen en gaat daarna terug naar zijn plek. Zijn levensbalk hangt boven zijn hoofd. Vecht hij twee seconden niet, dan geneest hij: van bijna dood tot helemaal vol duurt tien seconden. Zijn hamerslag raakt alle vijanden rond hem en verdooft ze twee seconden (herladen: 20 seconden). Torens binnen de gouden cirkel, die je ziet als je hem kiest, schieten 20% sneller. Sneuvelt hij, dan staat hij na 15 seconden gratis weer op.
- **Spreukenbalk:** linksonder staan de vuurbal en de boeren. Een gekozen vakje krijgt een gele rand, en een cirkel onder de muis toont waar de spreuk komt. Voor de boeren is die groen op de weg en rood ernaast; een klik naast de weg kost niets. Een gebruikt vakje wordt donker en klaart met de klok mee weer op tot de spreuk klaar is.
- **Vijanden:** goblin, skeleton, orc en dark mage. Ze hebben verschillende health, snelheid, armor en magic resist. Schade wordt dus per type anders verminderd.
- **Eindbaas:** op het einde van de laatste wave verschijnt met een brul een stenen golem, met een grote levensbalk bovenaan. Hij is traag, heeft 1800 health en houdt de helft van alle fysieke schade tegen, dus magie werkt het best. Hij slaat een soldaat in minder dan twee seconden neer en een hamerslag verdooft hem maar half zo lang. Haalt hij het einde, dan kost dat 10 levens.
- **Waves:** de eerste wave begint pas als jij op de ronde knop met de schedel klikt (bij het begin van de weg), zodat je eerst rustig kunt bouwen. Daarna loopt een timer van 20 seconden vanaf de laatste vijand van de wave: de witte ring van de knop loopt dan met de klok mee vol met rood. Klik je op de knop voordat hij vol is, dan krijg je 3 goud per resterende seconde als bonus (maximaal 60). Wacht je tot de timer op is, dan begint de volgende wave vanzelf, zonder bonus. Waves mogen elkaar overlappen. Elke wave is groter dan de vorige en de toename wordt steeds sterker, dus tegen de laatste waves heb je een goede mix van geüpgradede torens nodig.
- **Prijzen:**

  | Toren | Bouwen | Naar level 2 |
  |---|---|---|
  | Boogschutter | 70 | 110 |
  | Barracks | 70 | 110 |
  | Mage | 100 | 160 |
  | Artillerie | 125 | 220 |

  Een upgrade maakt de schade van een toren 1,6 keer groter. Bij een barracks krijgen de soldaten 1,5 keer meer health en schade.
- **Doel:** overleef alle waves. Elke vijand die het kasteel bereikt kost een leven, de eindbaas tien. Bij 0 levens is het game over. Win je, dan krijg je sterren volgens de levens die je over hebt: drie vanaf 90%, twee vanaf de helft en anders één. Op het eindscherm kun je met **Opnieuw spelen** meteen opnieuw beginnen, of met **Ander level kiezen** terug naar het startscherm.
- **Levels:** het startscherm toont level 1, 2 en 3. Alleen level 1 is nu speelbaar; level 2 en 3 staan op slot.

## Build-handleiding

**Vereiste 20: 20. working build manual as readme on GitHub (project must be possible to build from scratch on a clean PC)**

Hieronder staat per systeem (Windows, Ubuntu/Debian, macOS) wat je installeert en met welke stappen je het project vanaf een verse clone bouwt en start.

Het project is te bouwen op een schone pc met alleen de onderstaande programma's. Alle andere bibliotheken (nlohmann/json) zitten al in de repository onder `third_party/`.

### Wat je nodig hebt

| Programma | Versie |
|---|---|
| C++-compiler met C++20 (GCC 11+, Clang 14+ of MinGW/MSVC met C++20) | |
| CMake | 3.21 of nieuwer |
| Qt | 6.x, met de modules **Widgets**, **OpenGLWidgets** (voor het 3D-zwaard, zit in de basisinstallatie), **Multimedia** (voor de muziek en de geluidseffecten), **SerialPort** (voor het PSoC-bord) en **Test** |
| Git | om te klonen |

Qt installeer je op elk systeem op een eigen manier:

- **Windows:** download de *Qt Online Installer* van <https://www.qt.io/download-qt-installer>. Kies bij "Qt 6.x" de kit **MinGW 64-bit**, onder "Additional Libraries" ook **Qt Multimedia** en **Qt Serial Port**, en onder "Developer and Designer Tools" ook **CMake** en **MinGW**. Dit is ook de omgeving waarin het project ontwikkeld is (Qt 6.12 met MinGW 64-bit).
- **Ubuntu/Debian:**
  ```bash
  sudo apt update
  sudo apt install build-essential cmake git qt6-base-dev qt6-multimedia-dev qt6-serialport-dev libgl1-mesa-dev gstreamer1.0-plugins-base gstreamer1.0-plugins-good
  ```
- **macOS:**
  ```bash
  brew install cmake qt
  ```

### Optie 1: Qt Creator (het makkelijkst)

1. Clone de repository:
   ```bash
   git clone https://github.com/Matteo757/kingdom-td.git
   ```
2. Open Qt Creator, kies *File → Open File or Project* en selecteer `CMakeLists.txt` in de map `kingdom-td`.
3. Kies een Qt 6 kit (bijvoorbeeld *Desktop Qt 6.x MinGW 64-bit*) en klik *Configure Project*.
4. Kies linksonder *Release* of *Debug* en klik op de groene pijl (*Run*). Het project wordt gebouwd en gestart.

### Optie 2: opdrachtregel

```bash
git clone https://github.com/Matteo757/kingdom-td.git
cd kingdom-td

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# programma starten
./build/kingdom-td            # Linux en macOS
build\kingdom-td.exe          # Windows
```

Vindt CMake Qt niet, geef dan de installatiemap van Qt mee. Bijvoorbeeld op Windows:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/mingw_64
```

Op Linux of macOS is dat bijvoorbeeld `-DCMAKE_PREFIX_PATH=$HOME/Qt/6.12.0/gcc_64`.

### Belangrijk om te weten

- **Start het programma vanuit de build-map.** Tijdens het bouwen worden de levelbestanden (`assets/levels/*.json`) automatisch naast het programma gezet, in een map `levels/`. Het spel leest ze bij het starten. De afbeeldingen en het lettertype zitten in het programma zelf (Qt-resources), dus daarvoor hoef je niets te kopiëren.
- **Ontbreekt of is een levelbestand ongeldig?** Dan meldt het spel dat in de console en valt het terug op het ingebouwde level. Het stopt dus niet.
- **Windows buiten Qt Creator:** zorg dat de `bin`-map van Qt en van MinGW in je `PATH` staat, of voer `windeployqt build\kingdom-td.exe` uit om de benodigde DLL's naast het programma te zetten.

### Veelvoorkomende problemen

| Melding | Oplossing |
|---|---|
| `Could not find a package configuration file provided by "Qt6"` | Geef `-DCMAKE_PREFIX_PATH=<pad naar Qt>` mee (zie hierboven). |
| `Qt6Multimedia` niet gevonden | Windows: open de *Qt Maintenance Tool* en voeg onder "Additional Libraries" **Qt Multimedia** toe. Linux: installeer `qt6-multimedia-dev`. |
| `Qt6SerialPort` niet gevonden | Windows: open de *Qt Maintenance Tool* en voeg onder "Additional Libraries" **Qt Serial Port** toe. Linux: installeer `qt6-serialport-dev`. |
| `Qt6Test` niet gevonden (Linux) | Installeer `qt6-base-dev` (bevat Qt Test) in plaats van alleen losse runtime-pakketten. |
| Het programma start maar toont niets / geen levels | Start vanuit de build-map, of kopieer `assets/levels` naar `levels/` naast het programma. |
| Aanpassing aan een afbeelding of `resources.qrc` verschijnt niet | *Build → Clean All* en daarna opnieuw bouwen. |

## UML-diagram

**Vereiste 1: 1. UML diagram of the entire planned project**

De twee klassendiagrammen hieronder tonen samen het hele project: eerst de spelregels (torens, vijanden, waves, spreuken), daarna het laden van levels en de GUI. Een open driehoek betekent overerving (een `Goblin` is een `Enemy`), een gevulde ruit betekent dat een object het andere bezit (`Game` bezit zijn torens) en een stippellijn betekent dat een klasse de andere alleen gebruikt. Kleine hulptypes zoals `Vec2`, `FrameEvents` en de enums zijn weggelaten om het leesbaar te houden.

De diagrammen zijn in [Mermaid](https://mermaid.js.org/) geschreven en worden op GitHub automatisch getekend. Open dit bestand dus op GitHub om ze te zien.

Het project is opgedeeld in een **kern** (`ktd_core`, een statische bibliotheek zonder Qt: alle spelregels en logica) en een **GUI-laag** (Qt: tekenen, invoer en HUD). Daardoor kan de kern zonder venster worden getest.

### Kern: spelregels

```mermaid
classDiagram
    direction LR

    class Game {
        -Path m_path
        -Player m_player
        -WaveManager m_waves
        -RouteBounds m_bounds
        -vector~BuildSlot~ m_slots
        +level(int) Game
        +fromLevel(LevelData) Game
        +buildTower(slot, TowerType) bool
        +upgradeTower(slot) bool
        +castFireball(Vec2) bool
        +placeFarmers(Vec2) bool
        +moveSmith(Vec2) bool
        +slamSmith() bool
        +canPlaceFlag(Vec2) bool
        +placeFlag(slot, Vec2) bool
        +flagPosition(slot) optional~Vec2~
        +update(double dt) FrameEvents
        +isGameOver() bool
        +isWon() bool
    }
    class Player {
        -int m_gold
        -uint8_t m_lives
        +spend(int) bool
        +addGold(int)
        +loseLife()
    }
    class Path {
        -vector~Vec2~ m_waypoints
        +pointAt(double) Vec2
        +length() double
        +closestDistance(Vec2) double
    }
    class RouteBounds {
        -Path m_path
        -double m_halfWidth
        +contains(Vec2) bool
        +clamp(Vec2) Vec2
    }
    class WaveManager {
        -vector~Wave~ m_waves
        +update(double dt) vector~EnemyType~
        +finished() bool
        +currentWave() size_t
    }
    class Wave {
        +vector~EnemyType~ enemies
        +double spawnInterval
    }
    class BuildSlot {
        +Vec2 position
        +Tower* tower
    }

    class Enemy {
        <<abstract>>
        -double m_health
        -uint8_t m_armor
        -uint8_t m_magicResist
        -double m_distance
        +speed()* double
        +name()* string
        +reward()* int
        +takeDamage(Damage)
        +update(double dt)
    }
    class Goblin
    class Skeleton
    class Orc
    class DarkMage
    class StoneGolem

    class Tower {
        <<abstract>>
        -Vec2 m_position
        -double m_range
        -double m_damage
        -DamageType m_type
        -uint8_t m_level
        +attack(Enemy, Path)* optional~Projectile~
        +type()* TowerType
        +upgrade()
        +update(dt, enemies, path) optional~Projectile~
        +findTarget(enemies, path) Enemy
    }
    class ArcherTower
    class MageTower
    class CannonTower
    class ArtilleryTower
    class BarracksTower {
        -RouteBounds m_bounds
        -double m_flagDistance
        -vector~Soldier~ m_soldiers
        +setFlag(Vec2) bool
        +flag() Vec2
        +soldiers() vector~Soldier~
    }
    class Projectile {
        -Vec2 m_position
        -Enemy* m_target
        -Damage m_damage
        -double m_splash
        +update(dt, enemies, path) bool
        +dropTarget(Enemy*)
    }
    class Soldier {
        -double m_health
        -double m_distance
        -Enemy* m_target
        +engage(Enemy*)
        +walkTo(double distance, double dt)
        +takeDamage(double)
        +alive() bool
    }

    class Smith {
        +moveTo(Vec2) bool
        +slam() bool
        +helps(Vec2 tower) bool
        +update(dt, enemies)
    }
    class Farmers {
        -double m_timeLeft
        -vector~Soldier~ m_members
        +ready() bool
        +active() bool
        +place(Vec2) bool
        +update(dt, enemies)
    }

    class Spell {
        <<abstract>>
        +cast(enemies, path, target)* void
        +tryCast(...) bool
        +ready() bool
    }
    class Fireball

    class Cooldown~T~ {
        -T m_interval
        -T m_remaining
        +update(T dt)
        +ready() bool
        +progress() double
        +reset()
    }
    class Damage {
        +double amount
        +DamageType type
    }
    class TowerFactory {
        +makeTower(TowerType, Vec2, Path) unique_ptr~Tower~
    }
    class EnemyFactory {
        +makeEnemy(EnemyType) unique_ptr~Enemy~
    }
    class WaveFactory {
        +buildWaves(int count) vector~Wave~
    }
    class Prices {
        +buildCost(TowerType) int
        +upgradeCost(TowerType type, uint8_t level) int
    }

    Enemy <|-- Goblin
    Enemy <|-- Skeleton
    Enemy <|-- Orc
    Enemy <|-- DarkMage
    Enemy <|-- StoneGolem

    Tower <|-- ArcherTower
    Tower <|-- MageTower
    Tower <|-- CannonTower
    Tower <|-- ArtilleryTower
    Tower <|-- BarracksTower
    BarracksTower *-- "3" Soldier : bezit

    Spell <|-- Fireball
    Game *-- Farmers
    Game *-- Smith
    Farmers *-- Soldier
    Smith *-- Soldier

    Game *-- Path
    Game *-- Player
    Game *-- RouteBounds
    BarracksTower *-- RouteBounds
    RouteBounds *-- Path
    Game *-- WaveManager
    Game *-- BuildSlot
    Game *-- "0..*" Tower : unique_ptr
    Game *-- "0..*" Enemy : unique_ptr
    Game *-- Spell : unique_ptr
    Game *-- "0..*" Projectile
    BuildSlot --> Tower : wijst naar
    WaveManager o-- Wave

    Tower *-- Cooldown~double~
    Soldier *-- Cooldown~double~
    Spell *-- Cooldown~double~
    Enemy ..> Damage : takeDamage
    Tower ..> Enemy : valt aan
    Tower ..> Projectile : maakt
    Projectile --> Enemy : volgt
    Projectile *-- Damage
    Soldier --> Enemy : houdt tegen

    TowerFactory ..> Tower : maakt
    EnemyFactory ..> Enemy : maakt
    WaveFactory ..> Wave : maakt
    Game ..> TowerFactory
    Game ..> EnemyFactory
    Game ..> WaveFactory
    Game ..> Prices
```

### Level laden en GUI

```mermaid
classDiagram
    direction TB

    class MainWindow {
        -AsyncLevelLoader m_loader
        -QTimer m_pollTimer
        -optional~LevelData~ m_level
        -MusicPlayer m_music
        -SoundPlayer m_sounds
        -ControlBoard m_board
        -showStartScreen()
        -loadLevel(int number)
        -checkLevelLoaded()
        -startGame()
        -showPauseMenu(GameView view)
        -showEndScreen(title, message, banner)
    }
    class ControlBoard {
        -QSerialPort m_port
        +setLight(BoardLight light)
    }
    class MenuPanel {
        -vector~PictureButton~ m_buttons
        +setBanner(picture)
        +setMessage(message)
        +addTextButton(text) PictureButton
        +addPictureButton(picture) PictureButton
    }
    class PictureButton {
        -QPixmap m_picture
        +setPicture(picture)
    }
    class AsyncLevelLoader {
        -thread m_thread
        -mutex m_mutex
        -atomic~bool~ m_finished
        -exception_ptr m_error
        +start(path)
        +isFinished() bool
        +result() LevelData
    }
    class LevelData {
        +int number
        +int startGold
        +int startLives
        +int waveCount
        +vector~Vec2~ route
        +vector~Vec2~ slotPositions
    }
    class LevelError {
        <<exception>>
    }
    class Game
    class GameView {
        -Game m_game
        -QGraphicsScene* m_scene
        -QTimer m_timer
        +togglePause()
        +goldChanged(int)
        +pauseChanged(bool)
        +gameOver()
        +gameWon()
        #mousePressEvent()
        #keyPressEvent()
        -tick()
    }
    class RangeSelection {
        -optional~size_t~ m_selected
        +select(slot)
        +showPreview(slot, TowerType)
        +visibleZone(Game) optional~RangeZone~
    }
    class MusicPlayer {
        -QMediaPlayer m_player
        -QAudioOutput m_output
        -QStringList m_tracks
        +play(QString folder, QString name)
        +setMuted(bool)
        +isMuted() bool
    }
    class SoundPlayer {
        -vector~QSoundEffect~ m_voices
        +play(Sound sound)
        +setMuted(bool)
    }
    class StartScreen {
        +levelChosen(int number)
    }
    class SwordView {
        -vector~ModelVertex~ m_vertices
        -QOpenGLShaderProgram m_program
        -QOpenGLBuffer m_buffer
        #initializeGL()
        #paintGL()
        -turn()
    }
    class ObjModel {
        +parseObj(objText, mtlText) vector~ModelVertex~
    }
    class ModelError {
        <<exception>>
    }
    class QMainWindow
    class QWidget
    class QPushButton
    class QOpenGLWidget
    class QGraphicsView
    class QObject
    class runtime_error

    QMainWindow <|-- MainWindow
    QGraphicsView <|-- GameView
    QObject <|-- MusicPlayer
    QObject <|-- SoundPlayer
    QObject <|-- ControlBoard
    runtime_error <|-- LevelError
    runtime_error <|-- ModelError
    QWidget <|-- StartScreen
    QWidget <|-- MenuPanel
    QPushButton <|-- PictureButton
    QOpenGLWidget <|-- SwordView

    MainWindow *-- AsyncLevelLoader
    MainWindow --> StartScreen : maakt
    StartScreen ..> MainWindow : signal levelChosen
    StartScreen *-- SwordView
    SwordView ..> ObjModel : leest het zwaard
    ObjModel ..> ModelError : gooit
    MainWindow --> GameView : maakt
    MainWindow *-- MusicPlayer
    MainWindow *-- SoundPlayer
    GameView ..> SoundPlayer : signal soundNeeded
    MainWindow *-- ControlBoard
    ControlBoard ..> GameView : signals walkChanged, slamPressed
    GameView ..> ControlBoard : signal boardLightChanged
    MainWindow --> MenuPanel : maakt
    MenuPanel *-- PictureButton
    AsyncLevelLoader ..> LevelData : leest JSON
    AsyncLevelLoader ..> LevelError : gooit
    MainWindow ..> Game : fromLevel(LevelData)
    GameView *-- Game
    GameView *-- RangeSelection
    GameView ..> MainWindow : signals pauseChanged, gameOver, gameWon
```

**Hoe het samenwerkt:**
1. `MainWindow` toont eerst het `StartScreen`. Kiest de speler een level, dan start `MainWindow` een `AsyncLevelLoader` die het JSON-bestand in een aparte thread leest. Een `QTimer` controleert of de thread klaar is.
2. Bij succes wordt een `Game` gebouwd uit de `LevelData`. Bij een `LevelError` valt het programma terug op het ingebouwde level.
3. `GameView` laat via een `QTimer` elke tick de `Game` een stap zetten (`update(dt)`) en tekent het resultaat (`FrameEvents`) in een `QGraphicsScene`.
4. Pauzeert de speler, dan stuurt `GameView` het signal `pauseChanged` en toont `MainWindow` het pauzemenu.
5. Is het spel gedaan, dan stuurt `GameView` het signal `gameWon` of `gameOver`. `MainWindow` toont dan het eindscherm; de knop "Opnieuw spelen" start hetzelfde level opnieuw en "Ander level kiezen" gaat terug naar het `StartScreen`.

## Het PSoC-bord

Je kunt de Smid ook besturen met een PSoC 6-bord, de CY8CKIT-062-WIFI-BT van Infineon. Het bord is niet nodig om te spelen: zonder bord werkt alles met de muis.

| Op het bord | In het spel |
|---|---|
| Aanraakknop links (`BTN0`) | Zolang je hem ingedrukt houdt, loopt de Smid terug over de weg, naar het begin. Bij loslaten stopt hij |
| Aanraakknop rechts (`BTN1`) | Hetzelfde, maar vooruit, naar het einde van de weg |
| Drukknop `SW2` (naast de reset) | De hamerslag |
| RGB-led | Groen: de hamerslag is klaar. Rood: hij herlaadt. Blauw: de Smid is gesneuveld. Uit: er is geen spel bezig of je hebt de Smid nog niet gekocht |

Het bord en het spel praten via UART over de USB-kabel (115200 baud, 8N1). Elk bericht is een regel tekst:

| Richting | Berichten |
|---|---|
| Bord naar spel | `WALK -1` (terug), `WALK 1` (vooruit), `WALK 0` (stop), `SLAM`. Het bord herhaalt `WALK` zolang de knop ingedrukt is; hoort het spel 0,6 seconden niets, dan stopt de Smid |
| Spel naar bord | `LED G`, `LED R`, `LED B`, `LED O` (uit). Het spel herhaalt dit elke seconde; hoort het bord drie seconden niets, dan gaat de led uit |

Het spel zoekt het bord zelf, ook als je het pas tijdens het spelen insteekt. Sluit een seriële monitor eerst af, want maar één programma tegelijk kan de poort gebruiken.

**Het bord programmeren** (één keer nodig). De map [`firmware/`](firmware) is het volledige ModusToolbox-project. Alleen de bibliotheken van Infineon zitten er niet in: die haalt `make getlibs` op, in de versies die in `firmware/deps/` staan.

1. Installeer [ModusToolbox](https://www.infineon.com/modustoolbox) 3.7.
2. Kopieer de map `firmware` naar een pad **zonder spaties**, bijvoorbeeld `C:\Users\<naam>\mtw\firmware`. In een pad met spaties bouwt ModusToolbox niet.
3. Sluit het bord aan met de USB-kabel, op de poort van KitProg3.
4. Open *modus-shell*, ga met `cd` naar die map en voer uit:

   ```bash
   make getlibs
   make program
   ```

   `make getlibs` heeft internet nodig en zet de bibliotheken in `mtb_shared/`, naast de map. `make program` bouwt het programma en zet het op het bord. De led wordt daarna ongeveer drie seconden wit.

Werk je liever in Eclipse, voer dan na `make getlibs` ook `make eclipse` uit en importeer de map als bestaand project.

## Projectstructuur

```
kingdom-td/
├── CMakeLists.txt          # bouwt ktd_core (kern), het programma en de tests
├── resources.qrc           # afbeeldingen en het 3D-zwaard (zitten in het programma)
├── include/ktd/            # headers
├── src/                    # implementatie
├── tests/                  # unit tests (Qt Test)
├── firmware/               # ModusToolbox-project voor het PSoC-bord; ons programma is main.c
├── assets/
│   ├── levels/             # level1.json, level3.json (route, bouwplekken, goud, levens)
│   ├── maps/               # kaartafbeeldingen
│   ├── models/             # 3D-zwaard van het startscherm (sword.obj, kleuren in sword.mtl)
│   ├── buildings/          # gebouwsprites
│   ├── soldiers/           # sprites van de soldaten (lopen, aanvallen, sterven)
│   ├── smith/              # sprites van de Smid (lopen, aanvallen, hamerslag, sneuvelen)
│   ├── explosions/         # explosies bij de inslag van kogels
│   ├── fire/               # vuurregen: vallende bal, inslag en brandplek
│   ├── archers/            # sprites van de boogschutters op de archer tower (rusten, schieten)
│   ├── mages/              # sprites van de magiër op de mage tower (rusten, toveren)
│   ├── menu/               # afbeeldingen van alle menu's en het startscherm
│   ├── places/             # sprite van een lege bouwplek
│   ├── music/              # menumuziek en gevechtsmuziek (zie README.txt in die map)
│   ├── sounds/             # korte geluidseffecten (WAV)
│   ├── fonts/              # lettertype van het spel, met zijn licentie
│   └── hud/                # statusbalk, pauzeknop en wave-knop
└── third_party/nlohmann/   # json.hpp (nlohmann/json, MIT)
```

## Levels aanpassen

Een level is een JSON-bestand in `assets/levels/`. Alle coördinaten staan in sceneruimte (1024 × 576), net als de kaartafbeelding.

```json
{
    "number": 1,
    "gold": 300,
    "lives": 20,
    "waves": 10,
    "route": [[0, 239], [101, 241], [225, 252]],
    "slots": [[177, 307], [291, 189]]
}
```

- `number` bepaalt welke kaart (`assets/maps/levelN.png`) getoond wordt.
- `route` heeft minstens 2 punten, `lives` is 1 t/m 255.
- Een ongeldig bestand levert een duidelijke foutmelding op in plaats van een crash.

## Tests

De spelregels worden getest zonder GUI. Na het bouwen:

```bash
ctest --test-dir build --output-on-failure
```

| Testbestand | Onderwerp |
|---|---|
| `test_core` | pad, schadeberekening met armor en magic resist |
| `test_enemies` | eigenschappen van de vijandtypes en de factory |
| `test_towers` | targeting, schade en upgrades van de torens |
| `test_build` | bouwen op bouwplekken en kosten |
| `test_spell` | vuurbal en cooldown |
| `test_farmers` | boeren plaatsen, vechten, vertrekken en wachttijd |
| `test_smith` | de Smid: kopen, op vijanden afstappen, genezen, lopen, vechten, hamerslag en verdoving, opstaan en snellere torens |
| `test_board` | berichten van en naar het PSoC-bord, lopen met de knoppen en de kleur van de led |
| `test_wave` | wavetiming en spawnen |
| `test_game` | het spel als geheel |
| `test_level` | de ingebouwde levels |
| `test_player` | goud en levens |
| `test_progression` | moeilijkheidsopbouw over de waves |
| `test_levelloader` | JSON inlezen, foutafhandeling en het laden in een aparte thread |
| `test_slotmenu` | bouw- en upgrademenu: prijzen en beschikbaarheid volgen het goud van de speler |
| `test_objmodel` | 3D-model (OBJ) inlezen: driehoeken, kleuren, schaal en ongeldige bestanden |
| `test_autostart` | automatische start van de volgende wave, vroeg starten, klik en timer tegelijk, overlappende waves en pauze |

## Bug tickets

**Opgelost ticket (eigen of ander project, met pull request of commit en issue-branch):**

- Issue: `<link naar het issue>`
- Branch: `<naam van de issue-branch>`
- Pull request of commit: `<link>`

**Vereiste 55: 55. report a bug ticket on another project**

- Project: [WaveLab (DriesWillekens/AudioVisual)](https://github.com/DriesWillekens/AudioVisual), een programma dat het geluid van de pc zichtbaar maakt.
- Ticket: [DriesWillekens/AudioVisual#4](https://github.com/DriesWillekens/AudioVisual/issues/4)
- Bug: na een klik op **Stop capture** vallen de balken terug naar nul, maar kan de volumemeter gevuld blijven staan.
- Vermoedelijke oorzaak: `MainWindow::toggleCapture()` zet de meter op 0, terwijl er nog samples van de audiothread in de wachtrij van de GUI-thread zitten. Die worden daarna pas verwerkt door `onSamples()`, dat de meter weer omhoog zet. In het ticket staan ook de stappen om de bug na te doen en een voorstel voor een oplossing: samples negeren zodra de capture gestopt is.

## Credits en licenties

- Eigen code: MIT-licentie, zie [LICENSE](LICENSE).
- [nlohmann/json](https://github.com/nlohmann/json) (MIT) voor het lezen van de levelbestanden.
- [Qt 6](https://www.qt.io/) (LGPL) voor de GUI en de unit tests.
- Lettertype (`assets/fonts/`): [Grenze Gotisch](https://github.com/Omnibus-Type/Grenze-Gotisch) van Omnibus-Type, gewicht SemiBold, onder de [SIL Open Font License 1.1](assets/fonts/OFL.txt). Aangepast voor dit spel: de cijfers zijn standaard even hoog en het lettertype heet hier *Grenze Gotisch KD*.
- 3D-zwaard op het startscherm (`assets/models/`): `<vul hier de link, maker en licentie in>`
- Geluidseffecten (`assets/sounds/`): gemaakt met [ElevenLabs](https://elevenlabs.io) (Sound Effects) en daarna bijgeknipt voor dit spel.
- Muziek (`assets/music/`): `Battle soundtrack I` is *A Wizard's Worst Nightmare* van Ari Pulkkinen. `Battle soundtrack II`, `Battle soundtrack III` en `Menu soundtrack`: `<vul hier de bron, maker en licentie in>`
- Afbeeldingen (kaarten, gebouwen, soldaten, boogschutters, magiër, explosies, bouwmenu, statusbalk en knoppen): `<vul hier de bron of maker in>`
