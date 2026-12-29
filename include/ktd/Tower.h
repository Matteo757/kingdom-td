// Vereiste 13: 13. correct protections (for header files)
// Include guards (#ifndef/#define/#endif) voorkomen dat deze header twee keer in dezelfde vertaaleenheid terechtkomt.
#ifndef KTD_TOWER_H
#define KTD_TOWER_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>
#include "ktd/Cooldown.h"
#include "ktd/Damage.h"
#include "ktd/Enemy.h"
#include "ktd/Path.h"
#include "ktd/Projectile.h"
#include "ktd/TowerType.h"
#include "ktd/Vec2.h"

namespace ktd {

// Vereiste 8: 8. useful and correct abstract base class
// Tower bundelt wat elke toren gemeen heeft (positie, bereik, schade, cooldown, level) en heeft pure virtual functies (attack, type); een toren zonder eigen gedrag kan dus nooit aangemaakt worden.
class Tower {
public:
    // Een toren begint op level 1 en kan een keer geüpgraded worden (prijs: zie Prices.cpp). Level 3 is tijdelijk uit het
    // spel: zet kMaxLevel terug op 3 om het weer aan te zetten. De prijs, sprites en lanceerpunten van level 3 bestaan nog.
    static constexpr std::uint8_t kMaxLevel = 2;
    // Elke upgrade maakt de schade zoveel keer groter. Een tweede toren geeft meer per goudstuk, maar kost een bouwplek.
    static constexpr double kUpgradeDamage = 1.6;

    Tower(const Vec2& position, double range, double damage, DamageType type, double interval);
    virtual ~Tower();

    // Een polymorfe basisklasse wordt nooit gekopieerd: een kopie via Tower zou de afgeleide klasse afsnijden (slicing).
    // Torens leven daarom alleen als unique_ptr<Tower> en Game houdt maar één eigenaar bij.
    Tower(const Tower&) = delete;
    Tower& operator=(const Tower&) = delete;


    // Vereiste 9: 9. useful and correct virtual function
    // attack() is per toren anders (pijl, kanonskogel, magiebol, raket met splash, soldaat); update() is virtual zodat BarracksTower het schietgedrag van de basis kan vervangen.
    // Een aanval levert een kogel op die pas bij de inslag schade doet; de barracks levert geen kogel (de soldaten vechten zelf).
    // Vereiste 43: 43. 2 useful (modern) call-by-references
    // target is een reference en geen kopie: de aanval moet de echte vijand raken. BarracksTower zet hem bijvoorbeeld stil met
    // target.setBlocked(true). Anders dan een pointer kan een reference niet leeg zijn, dus attack() hoeft niet op nullptr te
    // controleren; Tower::update() doet dat al. De andere staat in Game.h: removeFinishedEnemies(FrameEvents& events).
    virtual std::optional<Projectile> attack(Enemy& target, const Path& path) = 0;
    virtual TowerType type() const = 0;
    virtual void upgrade();
    virtual std::optional<Projectile> update(double dt, const std::vector<std::unique_ptr<Enemy>>& enemies, const Path& path);
    virtual std::vector<Vec2> unitPositions() const;

    // Wordt aangeroepen vlak voordat de toren verkocht en verwijderd wordt, zodat hij kan opruimen wat buiten
    // hem om blijft bestaan. Standaard hoeft dat niet; BarracksTower laat er zijn vastgehouden vijanden mee los.
    virtual void onSold(const std::vector<std::unique_ptr<Enemy>>& enemies);

    Enemy* findTarget(const std::vector<std::unique_ptr<Enemy>>& enemies, const Path& path) const;

    const Vec2& position() const;
    double range() const;
    double damage() const;
    DamageType damageType() const;
    std::uint8_t level() const;

    // Voor de animatie van de schutters: hoelang het nog duurt voor de toren weer mag schieten (0 = klaar) en het
    // hoeveelste schot dat wordt. Schot n komt van lanceerpunt n % aantal punten.
    double timeUntilShot() const;
    std::size_t shotCount() const;

    // Totaal goud dat in deze ene toren gestoken is: de bouwprijs plus de werkelijk betaalde prijs van elke
    // upgrade. Game schrijft die bedragen bij; de verkoopprijs wordt hieruit berekend (niet uit het level).
    int invested() const;

protected:
    // Maakt de kogel van deze toren met zijn huidige schade en level; splashRadius > 0 geeft schade in een gebied.
    // De kogel begint op een lanceerpunt van de toren (zie LaunchPoints.h); heeft de toren meerdere punten,
    // dan wisselen die elkaar bij elk schot af. Daarom is deze functie niet const.
    // Vereiste 30: 30. default values in function definition
    // splashRadius is standaard 0.0 (alleen het doel krijgt schade). ArcherTower, CannonTower en MageTower roepen daarom
    // makeProjectile(target, path) aan; alleen ArtilleryTower geeft een eigen waarde mee (kSplashRadius, 60 px).
    Projectile makeProjectile(Enemy& target, const Path& path, double splashRadius = 0.0);

private:
    // Vereiste 35: 35. useful friend function or class
    // addInvestment() is private, want wie dit bedrag verhoogt, verhoogt ook de verkoopprijs. Alleen Game mag dat, op het
    // moment dat de speler echt betaalt (buildTower() en upgradeTower()). Dankzij friend kan Game de functie toch oproepen.
    // Met een public functie zou ook de GUI goud kunnen bijschrijven dat nooit betaald is.
    friend class Game;
    void addInvestment(int gold);

    Vec2 m_position;
    double m_range;
    double m_damage;
    DamageType m_type;
    std::uint8_t m_level = 1;
    int m_invested = 0;
    std::size_t m_nextShooter = 0;   // welk lanceerpunt het volgende schot krijgt
    Cooldown<double> m_cooldown;
};

}

#endif  // KTD_TOWER_H
