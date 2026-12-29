#ifndef KTD_GAMEVIEW_H
#define KTD_GAMEVIEW_H

#include <QElapsedTimer>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsPathItem>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsView>
#include <QKeyEvent>
#include <QString>
#include <QTimer>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <QPixmap>
#include <QPointF>
#include <QTransform>
#include <unordered_map>
#include <vector>
#include "ktd/BoardProtocol.h"
#include "ktd/Game.h"
#include "ktd/RangeSelection.h"
#include "ktd/RouteBounds.h"
#include "ktd/Soldier.h"
#include "ktd/SoundPlayer.h"
#include "ktd/SpriteFrames.h"

namespace ktd {

// Vereiste 51: 51. useful Qt class (self made)
// GameView is een eigen widget, afgeleid van QGraphicsView, en is het speelveld zelf. Ze overschrijft mousePressEvent() (toren
// kiezen, vlag plaatsen, vuurbal), mouseMoveEvent(), keyPressEvent() (pauze, route tonen) en resizeEvent() (de kaart schaalt
// mee met het venster). Een QTimer roept tick() op: die laat Game een stap zetten en tekent het resultaat. De spelregels zelf
// zitten in Game, dus GameView vertaalt alleen tussen de speler en het spel.
class GameView : public QGraphicsView {
    Q_OBJECT

public:
    GameView(Game game, int level, QWidget* parent = nullptr);

    int totalWaves() const;                       // <-- 1. nieuw

public slots:
    void togglePause();   // pauzeknop, spatiebalk en "Hervatten" in het pauzemenu
    void walkSmith(int direction);   // de knoppen van het PSoC-bord
    void slamSmith();

signals:
    void goldChanged(int gold);
    void pauseChanged(bool paused);   // het pauzemenu moet verschijnen of verdwijnen
    void gameOver();
    void gameWon(int stars, int lives);
    void soundNeeded(Sound sound);              // er gebeurt iets dat je moet horen
    void boardLightChanged(BoardLight light);   // de led op het bord moet een andere kleur krijgen

protected:
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void tick();
    void refreshOpenMenu();   // werkt een geopend bouw- of upgrademenu bij zodra het goud verandert

private:
    // Een vlag op de kaart: de ring op de grond waar de soldaten verzamelen (root), de wapperende vlag zelf en een
    // rood kruis dat alleen bij een ongeldige plek getoond wordt.
    struct FlagView {
        QGraphicsEllipseItem* root = nullptr;
        QGraphicsPixmapItem* sprite = nullptr;
        QGraphicsPathItem* cross = nullptr;
    };

    // Een boogschutter op een Archer Tower of de magiër op een Mage Tower: spannen of staf heffen (tot vlak voor het
    // schot), schieten en daarna weer rusten.
    struct ShooterView {
        enum class State { Resting, Drawing, Releasing };
        enum class Aim { Side, Down, Up };
        QGraphicsPixmapItem* sprite = nullptr;
        State state = State::Resting;
        Aim aim = Aim::Side;
        double time = 0.0;
        bool facingLeft = false;
    };

    struct ShooterFrames {
        std::vector<QPixmap> idle, shootSide, shootDown, shootUp;
        std::size_t drawFrames = 0;    // zoveel beelden komen vóór het schot
        bool backFacesLeft = false;    // kijkt het achteraanzicht (shootUp) naar links?
        bool ready = false;            // zijn alle beelden gevonden?
    };

    struct SlotView {
        FlagView flag;   // alleen bij een Barracks
        QGraphicsItem* marker = nullptr;   // de lege bouwplek; verborgen zolang er een toren staat
        QGraphicsEllipseItem* range = nullptr;
        QGraphicsPixmapItem* body = nullptr;
        std::array<ShooterView, 2> shooters;                     // de twee boogschutters of de ene magiër
        std::size_t shotsSeen = 0;                               // Tower::shotCount() bij de vorige tick
    };

    // Een vakje van het bouwmenu of van het menu van een toren.
    struct MenuButton {
        QRectF area;                                // hier kun je klikken
        bool enabled = false;                       // mag het, en is er genoeg goud?
        QPixmap picture;
        QPixmap greyPicture;                        // te weinig goud
        QGraphicsRectItem* glow = nullptr;          // licht op als je het vakje aanwijst
        QGraphicsPixmapItem* icon = nullptr;
        QGraphicsSimpleTextItem* price = nullptr;
    };

    struct BuildButton : MenuButton {
        TowerType type = TowerType::Archer;
    };

    enum class TowerAction { Upgrade, Sell, Flag };

    // Wat er in de spreukenbalk zit, van links naar rechts.
    enum class Spells { Fireball, Farmers };

    struct SpellButton {
        QRectF slot;                              // in de coördinaten van de balk
        QGraphicsPixmapItem* picture = nullptr;
        QGraphicsPathItem* shade = nullptr;       // het donkere deel: hoeveel er nog herladen moet worden
        QGraphicsRectItem* glow = nullptr;        // licht op als deze spreuk gekozen is
    };

    struct EnemyAnim {
        QGraphicsPixmapItem* sprite = nullptr;
        const UnitFrames* frames = nullptr;
        double time = 0.0;
        bool facingLeft = false;
        QGraphicsPathItem* stars = nullptr;   // draaien boven zijn hoofd zolang hij verdoofd is
    };

    struct SoldierAnim {
        enum class State { Waiting, Walking, Fighting };
        QGraphicsPixmapItem* sprite = nullptr;
        const UnitFrames* frames = nullptr;   // van de soldaten of van de boeren
        State state = State::Waiting;
        double time = 0.0;
        double distance = 0.0;     // plaats op de route in de vorige tick; zo weten we of hij loopt en in welke richting
        bool facingLeft = false;
        bool dying = false;
        int framesPerBlow = 8;     // één slag per seconde (kUnitFps): na het slaan houdt hij zijn wapen even klaar
    };

    struct ProjectileView {
        QGraphicsItem* item = nullptr;
        TowerType source = TowerType::Archer;   // bepaalt welke inslag we tonen
        QPointF offset;                         // magiebol: van het lanceerpunt naar het kristal van de magiër
    };

    // Een explosie die groeit, haar beelden afspeelt en vervaagt.
    struct Effect {
        QGraphicsPixmapItem* sprite = nullptr;
        const std::vector<QPixmap>* frames = nullptr;
        double time = 0.0;
        double duration = 0.0;
        double scale = 1.0;
        double opacity = 1.0;
    };

    // Een vallende bal van de vuurregen, met alles wat hij achterlaat.
    struct FireDrop {
        QPointF target;                          // waar hij de grond raakt
        double time = 0.0;                       // sinds het begin van zijn val; negatief = hij moet nog vertrekken
        QGraphicsPixmapItem* sprite = nullptr;   // de bal en daarna de inslag
        QGraphicsPixmapItem* scorch = nullptr;   // de brandplek
    };

    struct FireFrames {
        std::vector<QPixmap> ball, impact, scorch;
    };

    struct DyingEnemy {
        QGraphicsPixmapItem* sprite = nullptr;
        const UnitFrames* frames = nullptr;
        double time = 0.0;
        bool facingLeft = false;
    };


    void drawMap(int level);
    void drawPath();
    void drawSlots(int level);
    void showTower(std::size_t index);
    void refreshSprite(std::size_t index);
    void loadShooterSprites();
    const ShooterFrames* shooterFrames(TowerType type) const;
    void placeShooters(std::size_t index);
    void updateShooters(double dt);
    void aimShooter(ShooterView& figure, const Tower& tower, const Enemy& target);
    void showShooter(ShooterView& figure, const ShooterFrames& f);
    QPointF crystalOffset(const Projectile& bolt) const;

    // --- De vakjes van beide menu's ---
    void createMenuButton(MenuButton& button, QGraphicsItem* menu, const QPixmap& picture, const QPointF& center,
                          const QSizeF& inside, int priceSize);
    void showMenuButton(MenuButton& button, bool hovered, double iconSize);   // kleur en grootte: aangewezen, te duur, ...
    static void centerText(QGraphicsSimpleTextItem* text, const QPointF& center);

    // --- Menu rond een toren die er al staat ---
    void createTowerMenu();
    void openTowerMenu(std::size_t index);
    void closeTowerMenu();
    void refreshTowerMenu();
    void showTowerHint(const QString& hint);
    MenuButton& towerButton(TowerAction action);
    std::optional<TowerAction> towerActionAt(const QPointF& scenePos) const;
    void hoverTowerMenu(const QPointF& scenePos);
    bool clickTowerMenu(const QPointF& scenePos, Qt::MouseButton mouseButton);

    // --- Bouwmenu rond een lege bouwplek ---
    void createBuildMenu();
    void openBuildMenu(std::size_t index);
    void closeBuildMenu();
    void refreshBuildMenu();
    std::optional<std::size_t> buildButtonAt(const QPointF& scenePos) const;
    void hoverBuildMenu(const QPointF& scenePos);
    bool clickBuildMenu(const QPointF& scenePos, Qt::MouseButton mouseButton);

    void build(std::size_t index, TowerType type);
    void upgrade(std::size_t index);
    void sell(std::size_t index);
    void clearTowerView(std::size_t index);   // haalt alles weg wat bij de toren op deze bouwplek hoort
    void addEnemyItem(const SpawnEvent& event);
    void syncProjectiles();
    void loadProjectileSprites();
    void applyEvents(const FrameEvents& events);
    void loadSoldierSprites();
    void updateSoldiers(double dt);
    void removeSoldSoldiers();
    void createSoldierSprite(SoldierAnim& anim, const UnitFrames& frames, double distance);
    void showLivingSoldier(SoldierAnim& anim, const Soldier& soldier, const Vec2& position, double dt);
    void showDyingSoldier(SoldierAnim& anim, double dt);

    // --- Boeren (dubbel rechtsklikken op de weg) en de vuurbal (één keer rechtsklikken) ---
    void loadFarmerSprites();
    void updateFarmers(double dt);
    void rightClick(const QPointF& scenePos);
    bool castFireball(const QPointF& scenePos);

    // --- Spreukenbalk linksonder: een vakje kiezen, daarna op de kaart klikken ---
    QGraphicsRectItem* createSlotBar(double left, std::array<SpellButton, 2>& buttons, const std::array<QString, 2>& pictures,
                                     const std::array<QString, 2>& hints);   // twee vakjes in een kader, onderaan het scherm
    static void showCharge(SpellButton& button, double charge);              // 0 = net gebruikt (donker), 1 = klaar
    void createSpellBar();
    void updateSpellBar();
    bool spellReady(Spells spell) const;
    void clickSpellBar(const QPointF& scenePos);
    void armSpell(Spells spell);                    // de volgende klik op de kaart gebruikt deze spreuk
    void disarmSpell();
    void updateSpellAim(const QPointF& scenePos);   // de cirkel onder de muis toont waar de spreuk komt
    void useArmedSpell(const QPointF& scenePos);

    // --- De Smid (hero): klik op hem en daarna op de weg. De balk naast de spreuken toont zijn portret en hamerslag ---
    void createSmith();
    void updateSmith(double dt);
    void updateSmithBar();
    void buySmith();                                // een klik op zijn portret, zolang hij nog niet in het spel is
    bool clickSmith(const QPointF& scenePos);       // true als de klik voor de Smid was
    void selectSmith(bool selected);
    void updateSlamWave(double dt);
    void updateStars(EnemyAnim& anim, bool stunned, double dt);

    void updateBoardLight();

    void loadEffectSprites();
    void showHit(TowerType source, const QPointF& position);   // de inslag van een kogel

    // --- De vuurregen van de vuurbal: vallende ballen, inslagen en brandplekken ---
    void loadFireRainSprites();
    void startFireRain(const QPointF& center);
    void updateFireRain(double dt);
    void showFireDrop(FireDrop& drop);

    void addEffect(TowerType look, const QPointF& center, double width, double duration, double opacity);
    void updateEffects(double dt);
    void drawEffect(const Effect& effect);
    void createWaveButton();
    void createPauseButton();
    void updateWaveButton();
    void startNextWave();
    void showBonusText(int bonus);
    void createBossBar();
    void updateBossBar();
    void updateWavePreview(const QPointF& scenePos);   // toont of verbergt welke vijanden de volgende wave brengt
    void showWavePreview();
    void hideWavePreview();

    // --- Tips voor nieuwe spelers ---
    void startTips();                               // gaat verder bij de eerste tip die de speler nog niet zag
    void showTip(int tip);
    void hideTip();
    QRectF tipTarget() const;
    void updateTips(double dt);
    bool clickTip(const QPointF& scenePos);         // true als de klik voor de tip was

    void createHud();
    void addHudIcon(const QString& name, double centerX);
    QGraphicsSimpleTextItem* addHudText(double x, int pixelSize, const QColor& color);
    void updateHud();
    void loadEnemySprites();
    void updateEnemyItems(double dt);
    void updateDyingEnemies(double dt);
    void createPlacementRange();
    void applyRangeDisplay();                                  
    
    std::optional<std::size_t> slotAt(const QPointF& scenePos) const;   // bouwplek of toren onder de muis

    // --- Vlag van een Barracks ---
    FlagView makeFlagView(const QColor& color);
    void setFlagColor(const FlagView& view, const QColor& color, double opacity);
    void loadFlagSprites();
    void updateFlags(double dt);
    void createFlagGhost();
    void showFlag(std::size_t index);                    // de vlag van een net gebouwde Barracks
    void beginFlagPlacement(std::size_t slot);           // de vlag volgt nu de muis tot er geklikt wordt
    void endFlagPlacement();
    void updateFlagGhost(const QPointF& scenePos);       // groen en geldig, of rood met kruis en uitleg
    void placeFlagAt(const QPointF& scenePos);
    void flashInvalidFlag(const QPointF& scenePos);

    Game m_game;
    QGraphicsScene* m_scene;
    QGraphicsPathItem* m_pathItem = nullptr;
    QGraphicsPathItem* m_roadHighlight = nullptr;   // ...
    QGraphicsPathItem* m_boundsItem = nullptr;   // ...
    std::unordered_map<const Enemy*, QGraphicsItem*> m_items;   // was QGraphicsEllipseItem*
    std::unordered_map<EnemyType, UnitFrames> m_enemyFrames;
    std::unordered_map<const Enemy*, EnemyAnim> m_enemyAnims;
    std::vector<DyingEnemy> m_dying;
    std::vector<SlotView> m_slotViews;
    std::unordered_map<TowerType, std::vector<QPixmap>> m_hitFrames;
    std::vector<Effect> m_effects;
    FireFrames m_fireFrames;
    std::vector<FireDrop> m_fireDrops;
    ShooterFrames m_archerFrames;
    ShooterFrames m_mageFrames;
    UnitFrames m_soldierFrames;
    bool m_soldierFramesReady = false;
    std::unordered_map<const Soldier*, SoldierAnim> m_soldierAnims;   // van alle barracks samen

    UnitFrames m_farmerFrames;
    bool m_farmerFramesReady = false;
    std::array<SoldierAnim, Farmers::kCount> m_farmerAnims;

    QGraphicsRectItem* m_spellBar = nullptr;
    std::array<SpellButton, 2> m_spellButtons;          // in de volgorde van Spells
    std::optional<Spells> m_armedSpell;                 // de gekozen spreuk, tot de volgende klik op de kaart
    QGraphicsEllipseItem* m_spellAim = nullptr;

    UnitFrames m_smithFrames;
    std::vector<QPixmap> m_slamFrames;
    SoldierAnim m_smithAnim;                            // sprite is nullptr als er geen Smid of geen afbeelding is
    bool m_smithSelected = false;
    QGraphicsEllipseItem* m_smithRing = nullptr;        // onder zijn voeten als hij gekozen is
    QGraphicsEllipseItem* m_smithAura = nullptr;        // hier schieten torens sneller
    QGraphicsRectItem* m_smithHealth = nullptr;         // de levensbalk boven zijn hoofd ...
    QGraphicsRectItem* m_smithHealthFill = nullptr;     // ... en het gekleurde deel
    QGraphicsRectItem* m_smithBar = nullptr;
    QGraphicsSimpleTextItem* m_smithPrice = nullptr;    // op zijn portret, tot hij gekocht is
    std::array<SpellButton, 2> m_smithButtons;          // portret en hamerslag
    std::size_t m_slamsSeen = 0;                        // Smith::slamCount() bij de vorige tick
    QGraphicsEllipseItem* m_slamWave = nullptr;         // de schokgolf over de grond
    double m_slamWaveTime = 0.0;

    std::optional<BoardLight> m_boardLight;             // de laatst gemelde kleur; leeg tot de eerste tick

    // Een rechtsklik op de weg kan het begin van een dubbelklik zijn. Daarom wacht de vuurbal dan heel even.
    QTimer m_fireballDelay;
    QPointF m_fireballTarget;
    bool m_farmerClick = false;   // was de vorige klik een rechtsklik op een plek waar boeren mogen staan?

    // De kogels zelf (positie, richting, schade bij inslag) leven in Game::projectiles(); de view tekent alleen
    // een sprite per kogel, gevonden via het id van de kogel.
    // Vereiste 45: 45. useful container class
    // Een unordered_map koppelt het id van een kogel aan zijn sprite. syncProjectiles() zoekt elke tick voor elke kogel de
    // juiste sprite op; dat gaat hier rechtstreeks via het id, terwijl je in een vector telkens alles moet doorlopen. Kogels
    // landen in willekeurige volgorde, dus een index in een lijst zou bovendien steeds verschuiven.
    std::unordered_map<std::uint64_t, ProjectileView> m_projectileItems;
    std::array<std::array<QPixmap, 3>, 4> m_projectileSprites;   // [soort][stage - 1]

    // Knop om de volgende wave te starten, bij het begin van het pad (een item in de scene, geen widget, zodat hij mee schaalt).
    QGraphicsEllipseItem* m_waveButton = nullptr;
    QGraphicsPathItem* m_waveRing = nullptr;      // het rode deel van de ring: hoeveel van de wachttijd al voorbij is
    std::size_t m_wavesSeen = 0;                  // WaveManager::currentWave() bij de vorige tick
    QGraphicsRectItem* m_bossBar = nullptr;       // alleen zichtbaar zolang de eindbaas leeft
    QGraphicsRectItem* m_bossHealth = nullptr;
    QGraphicsRectItem* m_wavePreview = nullptr;   // bestaat alleen zolang de speler de knop aanwijst

    int m_tip = 0;                                // de tip die nu getoond wordt
    QGraphicsRectItem* m_tipBox = nullptr;        // nullptr als er geen tip staat
    QRectF m_tipClose;                            // het kruisje, in de coördinaten van m_tipBox
    QGraphicsEllipseItem* m_tipRing = nullptr;    // rond wat de tip uitlegt; verdwijnt samen met ...
    QGraphicsEllipseItem* m_tipRingLight = nullptr;   // ... de gele cirkel erop
    double m_tipTime = 0.0;
    bool m_smithSent = false;                     // heeft de speler de Smid al ergens naartoe gestuurd?

    // Het bouwmenu is een item in de scene, zodat het mee schaalt met de kaart. m_buildSlot is leeg als het dicht is.
    QGraphicsRectItem* m_buildMenu = nullptr;
    std::array<BuildButton, 4> m_buildButtons;
    std::optional<std::size_t> m_buildSlot;
    std::optional<std::size_t> m_buildHover;

    // Het menu rond een toren. m_towerMenuSlot is leeg als het dicht is. Alles wat het toont, komt bij elke goudwijziging
    // opnieuw uit Game.
    QGraphicsRectItem* m_towerMenu = nullptr;
    QGraphicsPixmapItem* m_flagSlotFrame = nullptr;    // alleen zichtbaar bij een Barracks
    std::array<MenuButton, 3> m_towerButtons;          // in de volgorde van TowerAction
    std::optional<std::size_t> m_towerMenuSlot;
    std::optional<TowerAction> m_towerHover;
    QGraphicsRectItem* m_towerHint = nullptr;          // uitleg bij het vakje onder de muis
    QGraphicsSimpleTextItem* m_towerHintText = nullptr;

    // Plaatsen van een vlag: de bouwplek van de Barracks waarvan de vlag nu verplaatst wordt (als dat gebeurt).
    std::optional<std::size_t> m_flagSlot;
    RangeSelection m_ranges;                       // welke bereikzone zichtbaar is (de logica staat in de kern)
    QGraphicsEllipseItem* m_placementRange = nullptr;   // het bouwvoorbeeld: bereik van de toren die je zou bouwen

    struct FlagFrames {
        std::vector<QPixmap> placed, valid, invalid;   // blauw, groen en rood
    };
    FlagFrames m_flagFrames;
    double m_flagTime = 0.0;
    FlagView m_ghostFlag;                         // de vlag die met de muis meebeweegt
    QGraphicsRectItem* m_flagHint = nullptr;      // "Alleen op de weg!" naast de muis bij een ongeldige plek
    QGraphicsSimpleTextItem* m_flagHintText = nullptr;

    QTimer m_timer;
    QElapsedTimer m_clock;
    QGraphicsRectItem* m_pauseButton = nullptr;   // rechtsboven in de scene, schaalt mee met de kaart

    QGraphicsRectItem* m_hud = nullptr;                // draagt de statusbalk linksboven in de scene
    QGraphicsSimpleTextItem* m_hudLives = nullptr;
    QGraphicsSimpleTextItem* m_hudGold = nullptr;
    QGraphicsSimpleTextItem* m_hudWave = nullptr;
};

}

#endif  // KTD_GAMEVIEW_H
