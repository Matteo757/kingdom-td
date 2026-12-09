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
// Tower is abstract omdat attack() en type() pure virtual zijn: een toren zonder aanval bestaat niet, dus Tower
// kan nergens zelf aangemaakt worden (TowerFactory maakt alleen concrete torens). Tower bevat wat elke toren heeft
// (positie, bereik, schade, level, cooldown, investering, findTarget(), makeProjectile()) en laat alleen over wat
// per toren verschilt. De destructor is virtual, zodat een unique_ptr<Tower> altijd de juiste destructor van het
// echte type aanroept.
class Tower {
public:
    static constexpr std::uint8_t kMaxLevel = 2;

    Tower(const Vec2& position, double range, double damage, DamageType type, double interval);
    virtual ~Tower() = default;

    // Vereiste 9: 9. useful and correct virtual function
    // attack() is pure virtual omdat elke toren anders aanvalt: Archer, Mage en Cannon geven een kogel met hun eigen
    // vliegprofiel, Artillery een kogel met splash, en BarracksTower geeft geen kogel maar laat een soldaat de vijand
    // aannemen. update() is virtual omdat BarracksTower de standaardlus (cooldown, doel zoeken, schieten) vervangt
    // door zijn soldaten aan te sturen. upgrade(), unitPositions() en onSold() zijn virtual zodat BarracksTower zijn
    // soldaten kan versterken, hun posities kan tonen en bij verkoop geblokkeerde vijanden kan loslaten. Game roept
    // dit alles aan via een Tower-pointer en hoeft het type niet te kennen.virtual std::optional<Projectile> attack(Enemy& target, const Path& path) = 0;
    virtual TowerType type() const = 0;
    virtual void upgrade();
    virtual std::optional<Projectile> update(double dt, const std::vector<std::unique_ptr<Enemy>>& enemies, const Path& path);
    virtual std::vector<Vec2> unitPositions() const;
    virtual void onSold(const std::vector<std::unique_ptr<Enemy>>& enemies);

    Enemy* findTarget(const std::vector<std::unique_ptr<Enemy>>& enemies, const Path& path) const;

    const Vec2& position() const;
    double range() const;
    double damage() const;
    DamageType damageType() const;
    std::uint8_t level() const;

    // Totaal goud dat in deze ene toren gestoken is: de bouwprijs plus de werkelijk betaalde prijs van elke
    // upgrade. Game schrijft die bedragen bij; de verkoopprijs wordt hieruit berekend (niet uit het level).
    int invested() const;
    void addInvestment(int gold);

protected:
    // Maakt de kogel van deze toren met zijn huidige schade en level; splashRadius > 0 geeft schade in een gebied.
    // De kogel begint op een lanceerpunt van de toren (zie LaunchPoints.h); heeft de toren meerdere punten,
    // dan wisselen die elkaar bij elk schot af. Daarom is deze functie niet const.
    Projectile makeProjectile(Enemy& target, const Path& path, double splashRadius = 0.0);

private:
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
