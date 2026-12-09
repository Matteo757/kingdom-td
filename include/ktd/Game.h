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
#include "ktd/Path.h"
#include "ktd/Player.h"
#include "ktd/Projectile.h"
#include "ktd/RouteBounds.h"
#include "ktd/Prices.h"
#include "ktd/Tower.h"
#include "ktd/TowerFactory.h"
#include "ktd/Vec2.h"
#include "ktd/WaveManager.h"
#include "ktd/Fireball.h"
#include "ktd/LevelData.h"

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
    // Handmatig een wave starten (Start Wave / Next Wave-knop). Geeft het bonusgoud terug, dat meteen
    // aan de speler wordt bijgeschreven. Er worden geen vijanden van eerdere waves verwijderd.
    bool canStartNextWave() const;
    int startNextWave();
    FrameEvents update(double dt);

    // Pauze: zolang het spel gepauzeerd is doet update() niets. Daardoor staat alles stil: vijanden, kogels, torens,
    // de vuurbal-cooldown en ook de wavetimer (de bonustimer en de automatische start van de volgende wave).
    void setPaused(bool paused);
    bool isPaused() const;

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

private:
    void removeFinishedEnemies(FrameEvents& events);

    Path m_path;
    RouteBounds m_bounds;   // moet na m_path komen: wordt daaruit opgebouwd
    Player m_player;
    WaveManager m_waves;
    std::vector<BuildSlot> m_slots;
    std::vector<std::unique_ptr<Tower>> m_towers;
    std::vector<std::unique_ptr<Enemy>> m_enemies;
    std::vector<Projectile> m_projectiles;
    std::uint64_t m_nextProjectileId = 1;
    std::unique_ptr<Spell> m_fireball = std::make_unique<Fireball>();
    bool m_paused = false;
    std::mt19937 m_rng{std::random_device{}()};   // bepaalt waar een nieuwe vijand op de breedte van de weg loopt
};

}

#endif  // KTD_GAME_H
