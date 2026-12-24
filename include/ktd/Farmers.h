#ifndef KTD_FARMERS_H
#define KTD_FARMERS_H

#include <cstddef>
#include <memory>
#include <vector>
#include "ktd/Cooldown.h"
#include "ktd/Enemy.h"
#include "ktd/Path.h"
#include "ktd/RouteBounds.h"
#include "ktd/Soldier.h"
#include "ktd/Vec2.h"

namespace ktd {

// Twee boeren die de speler gratis ergens op de weg zet. Ze houden vijanden tegen zoals de soldaten van een barracks, maar
// horen niet bij een toren: na kActiveTime seconden vertrekken ze, en een gesneuvelde boer komt niet terug.
// Zijn ze weg (tijd om of allebei gesneuveld), dan duurt het nog kCooldown seconden voor er nieuwe klaarstaan.
class Farmers {
public:
    static constexpr std::size_t kCount = 2;
    static constexpr double kHealth = 25.0;        // een soldaat heeft 40
    static constexpr double kDamage = 5.0;         // per slag, één slag per seconde; een soldaat doet 10
    static constexpr double kActiveTime = 20.0;    // zo lang blijven ze op de weg (s)
    static constexpr double kCooldown = 15.0;      // wachttijd nadat ze weg zijn (s)
    static constexpr double kReach = 40.0;         // ze houden vijanden tot zo ver (px langs de weg) tegen, zoals een barracks

    explicit Farmers(const Path& path);

    bool ready() const;      // kunnen er nu boeren geplaatst worden?
    bool active() const;     // staan er nu boeren op de weg?
    double timeLeft() const;           // hoe lang ze nog blijven (0 als er geen staan)
    double cooldownRemaining() const;  // hoe lang nog tot ze klaarstaan (0 als ze klaar zijn of nog op de weg staan)
    double charge() const;             // hoe ver de wachttijd gevorderd is: 0 (ze staan nog op de weg) tot 1 (klaar)

    // Zet twee nieuwe boeren op het punt van de weg dat het dichtst bij point ligt. False als ze nog niet klaar zijn.
    bool place(const Vec2& point);
    void update(double dt, const std::vector<std::unique_ptr<Enemy>>& enemies);

    const std::vector<Soldier>& members() const;   // leeg voor de eerste plaatsing, daarna altijd kCount
    Vec2 positionOf(std::size_t index) const;

private:
    double postOf(std::size_t index) const;   // de plaats langs de weg waar deze boer op wacht staat
    void engageEnemies(const std::vector<std::unique_ptr<Enemy>>& enemies);
    void leave(const std::vector<std::unique_ptr<Enemy>>& enemies);

    Path m_path;
    RouteBounds m_bounds;
    double m_center = 0.0;     // het midden van hun plek, als afstand langs de weg
    double m_timeLeft = 0.0;
    std::vector<Soldier> m_members;
    Cooldown<double> m_cooldown{kCooldown};
};

}

#endif  // KTD_FARMERS_H
