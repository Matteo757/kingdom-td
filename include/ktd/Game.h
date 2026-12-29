// Vereiste 13: 13. correct protections (for header files)
// Include guards (#ifndef/#define/#endif) voorkomen dat deze header twee keer in dezelfde vertaaleenheid terechtkomt.
#ifndef KTD_GAME_H
#define KTD_GAME_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>
#include <random>
#include "ktd/Damage.h"
#include "ktd/Enemy.h"
#include "ktd/EnemyFactory.h"
#include "ktd/Farmers.h"
#include "ktd/Path.h"
#include "ktd/Player.h"
#include "ktd/Projectile.h"
#include "ktd/RouteBounds.h"
#include "ktd/Prices.h"
#include "ktd/Smith.h"
#include "ktd/Tower.h"
#include "ktd/TowerFactory.h"
#include "ktd/Vec2.h"
#include "ktd/WaveManager.h"
#include "ktd/Fireball.h"
#include "ktd/LevelData.h"

// Vereiste 36: 36. everything in one or more self-made useful namespace(s)
// Alle klassen, functies en constanten van het spel staan in namespace ktd; alleen main() staat erbuiten, want dat moet.
// Namen als Path, Game en Player zijn zo algemeen dat ze kunnen botsen met die van een andere bibliotheek; ktd::Path niet.
// Hulpfuncties die maar één .cpp nodig heeft (bv. makeLevelOne() in Game.cpp) staan daarbinnen in een naamloze namespace.
namespace ktd {

// Afmetingen van de kaart in sceneruimte (de kaartafbeelding wordt op deze grootte getekend).
constexpr double kMapWidth = 1024.0;
constexpr double kMapHeight = 576.0;
// Een vlag staat minstens zo ver (px) van het midden van een bouwplek: de bouwplaats zelf is geen weg.
constexpr double kPadClearance = 30.0;
// Een vlag staat minstens zo ver (px) van de rand van de kaart, zodat hij altijd helemaal zichtbaar is.
constexpr double kMapMargin = 6.0;
// Alle vijanden lopen zo veel keer hun eigen snelheid: 1.0 = normaal, 0.8 = 20% langzamer.
constexpr double kEnemySpeedFactor = 0.75;

struct SpawnEvent {
    const Enemy* enemy;
    EnemyType type;
};

struct FrameEvents {
    std::vector<SpawnEvent> spawned;
    std::vector<const Enemy*> removed;
    std::vector<const Enemy*> killed;   // deel van removed: vijanden die gesneuveld zijn (niet die het einde haalden)
    int goldEarned = 0;
    int livesLost = 0;
};

struct BuildSlot {
    Vec2 position;
    // Vereiste 46: 46. useful usage of nullptr
    // nullptr betekent hier: deze bouwplek is leeg. canBuild() laat alleen bouwen als tower nullptr is, canUpgrade() en
    // canSell() weigeren dan juist. sellTower() zet hem terug op nullptr, zodat er geen pointer naar een verwijderde
    // toren blijft hangen en de plek opnieuw bebouwd kan worden.
    Tower* tower = nullptr;
};

// Vereiste 6: 6. useful and correct object composition (explain why)
// Game bezit al zijn onderdelen zelf (has-a): Path, RouteBounds, Player, WaveManager en de BuildSlots als gewone
// leden, en de torens, vijanden en de vuurbal via unique_ptr. Niemand anders is eigenaar: Game maakt ze aan
// (buildTower, spawnen van vijanden) en ruimt ze op (sellTower, removeFinishedEnemies, destructor), zodat er niets
// lekt of blijft hangen. Elk onderdeel heeft één taak (Player = goud en levens, WaveManager = timing) en Game
// coördineert ze. Daardoor bevat de GUI geen spelregels en kan de hele spelloop zonder Qt getest worden.
class Game {
public:
    Game(Path path, Player player, WaveManager waves, std::vector<Vec2> slotPositions = {});

    static Game defaultLevel();
    static Game level(int number);
    static Game fromLevel(const LevelData& data);   // bouwt een spel uit gegevens van een levelbestand

    void addTower(std::unique_ptr<Tower> tower);
    void addEnemy(std::unique_ptr<Enemy> enemy);   // voor tests: zet een vijand direct in het spel
    bool canBuild(std::size_t slot, TowerType type) const;
    bool buildTower(std::size_t slot, TowerType type);
    bool canUpgrade(std::size_t slot) const;
    bool upgradeTower(std::size_t slot);

    // --- Verkopen ---
    // Verkoopt de toren op deze bouwplek: de speler krijgt 60% van alles wat erin gestoken is (bouwen + alle
    // upgrades) en de toren verdwijnt. Daarna is de bouwplek weer leeg, dus een tweede aanroep doet niets.
    bool canSell(std::size_t slot) const;
    int sellValue(std::size_t slot) const;   // precies wat sellTower() nu zou uitbetalen (0 zonder toren)
    bool sellTower(std::size_t slot);
    bool castFireball(const Vec2& target);
    bool fireballReady() const;
    double fireballCharge() const;   // hoe ver de vuurbal herladen is: 0 tot 1
    // Handmatig een wave starten (Start Wave / Next Wave-knop). Geeft het bonusgoud terug, dat meteen
    // aan de speler wordt bijgeschreven. Er worden geen vijanden van eerdere waves verwijderd.
    bool canStartNextWave() const;
    int startNextWave();
    FrameEvents update(double dt);

    // Pauze: zolang het spel gepauzeerd is doet update() niets. Daardoor staat alles stil: vijanden, kogels, torens,
    // de vuurbal-cooldown en ook de wavetimer (de bonustimer en de automatische start van de volgende wave).
    void setPaused(bool paused);
    bool isPaused() const;

    // --- Boeren ---
    // De speler zet twee boeren op de weg, zo dikwijls als hun wachttijd (zie Farmers) toelaat. Dat mag alleen op de
    // begaanbare weg, binnen de kaart en zolang het spel loopt (niet in pauze of na het einde).
    bool canPlaceFarmers(const Vec2& point) const;
    bool placeFarmers(const Vec2& point);
    const Farmers& farmers() const;

    // --- De Smid (hero) ---
    // De speler koopt hem één keer per spel. Sneuvelt hij, dan staat hij later gratis weer op.
    bool canBuySmith() const;
    bool buySmith();
    void addSmith();                                // voor tests: zet hem gratis in het spel
    const Smith* smith() const;                     // nullptr zolang hij niet gekocht is
    bool canMoveSmith(const Vec2& point) const;     // alleen naar een plek op de weg
    bool moveSmith(const Vec2& point);
    void walkSmith(int direction);                  // blijven lopen: -1 = naar het begin van de weg, 1 = naar het einde, 0 = stop
    bool slamSmith();                               // de hamerslag

    // --- Vlag van een Barracks ---
    // Een vlag mag alleen op de begaanbare weg (RouteBounds), binnen de kaart en niet op een bouwplek.
    bool canPlaceFlag(const Vec2& point) const;

    // Controleert of de vlag ook binnen het bereik van de Barracks staat.
    bool canPlaceFlag(std::size_t slot, const Vec2& point) const;

    // Zet (of verplaatst) de vlag van de Barracks op deze bouwplek. False als er geen Barracks staat
    // or als de plek niet geldig is; de oude vlag blijft dan staan.
    bool placeFlag(std::size_t slot, const Vec2& point);

    // De vlag van de Barracks op deze bouwplek, of niets als daar geen Barracks staat.
    std::optional<Vec2> flagPosition(std::size_t slot) const;
    
    // Vereiste 39: 39. at least 4 useful const references for functions
    // Deze acht getters geven een const reference terug: de GUI kan de torens, vijanden en kogels elke tick bekijken zonder
    // de lijsten te kopiëren, en kan ze door const niet aanpassen. Van towers() en enemies() is een kopie zelfs onmogelijk,
    // omdat een unique_ptr niet gekopieerd kan worden.
    const Path& path() const;
    const RouteBounds& routeBounds() const;
    const Player& player() const;
    const WaveManager& waves() const;
    const std::vector<std::unique_ptr<Tower>>& towers() const;
    const std::vector<BuildSlot>& buildSlots() const;
    const std::vector<std::unique_ptr<Enemy>>& enemies() const;
    // Kogels die nu door de lucht vliegen. Hun schade valt pas bij de inslag (zie Projectile).
    const std::vector<Projectile>& projectiles() const;
    // Waar de vijand op het scherm staat: het punt op de route plus zijn zijwaartse afstand, binnen de muren van de weg.
    Vec2 enemyPosition(const Enemy& enemy) const;

    bool isGameOver() const;
    bool isWon() const;
    // Sterren na een overwinning: 3 als bijna alle levens er nog zijn (90%), 2 vanaf de helft, anders 1. 0 = (nog) niet gewonnen.
    int stars() const;

private:
    // Vereiste 43: 43. 2 useful (modern) call-by-references
    // events wordt per reference doorgegeven: de functie vult het FrameEvents-object van update() zelf aan (verwijderde
    // vijanden, verdiend goud, verloren levens). Bij een kopie zou update() die gegevens niet terugkrijgen en zou de GUI
    // gesneuvelde vijanden nooit weghalen. De tweede staat in Tower.h: attack(Enemy& target, ...).
    void removeFinishedEnemies(FrameEvents& events);
    bool isPlayable() const;                        // loopt het spel nu (geen pauze en nog niet afgelopen)?
    bool isRoadOnMap(const Vec2& point) const;
    double shootingSpeed(const Tower& tower) const;   // 1.0, of sneller als de Smid in de buurt staat

    Path m_path;
    RouteBounds m_bounds;   // moet na m_path komen: wordt daaruit opgebouwd
    Player m_player;
    int m_startLives;
    WaveManager m_waves;
    std::vector<BuildSlot> m_slots;
    // Vereiste 40: 40. 2 useful and correct smart pointers
    // Game is de enige eigenaar van elke toren en vijand, dus unique_ptr. Wordt een toren verkocht of sneuvelt een vijand,
    // dan haalt Game hem uit de vector en wordt het geheugen vanzelf vrijgegeven, zonder delete. Een pointer is nodig omdat
    // de vector verschillende types bevat (ArcherTower, BarracksTower, ...). m_fireball hieronder is de derde.
    std::vector<std::unique_ptr<Tower>> m_towers;
    std::vector<std::unique_ptr<Enemy>> m_enemies;
    std::vector<Projectile> m_projectiles;
    std::uint64_t m_nextProjectileId = 1;
    std::unique_ptr<Spell> m_fireball = std::make_unique<Fireball>();
    Farmers m_farmers;      // moet ook na m_path komen
    std::optional<Smith> m_smith;
    bool m_paused = false;
    std::mt19937 m_rng{std::random_device{}()};   // bepaalt waar een nieuwe vijand op de breedte van de weg loopt
};

}

#endif  // KTD_GAME_H
