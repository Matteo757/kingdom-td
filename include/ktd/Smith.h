#ifndef KTD_SMITH_H
#define KTD_SMITH_H

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>
#include "ktd/Cooldown.h"
#include "ktd/Enemy.h"
#include "ktd/Path.h"
#include "ktd/Soldier.h"
#include "ktd/Vec2.h"

namespace ktd {

// De Smid: de hero van de speler, een sterke maar trage dwerg met een hamer. De speler koopt hem één keer per spel; daarna
// gaat hij waar de speler hem stuurt, stapt hij af op vijanden in de buurt en houdt hij er één tegen. Zijn hamerslag raakt en verdooft alle vijanden rond hem, en
// torens in zijn buurt schieten sneller. Sneuvelt hij, dan staat hij na een tijdje op dezelfde plek weer op.
class Smith {
public:
    // Alle waarden van de Smid staan hier bij elkaar. Afstanden in px, tijden in seconden.
    static constexpr int kPrice = 200;               // in goud, één keer per spel
    static constexpr double kHealth = 220.0;         // een soldaat heeft 40
    static constexpr double kDamage = 18.0;          // per slag
    static constexpr double kHitInterval = 1.5;
    static constexpr double kSpeed = 40.0;           // een soldaat loopt 90
    static constexpr double kReach = 28.0;           // zo dichtbij (langs de weg) houdt hij een vijand tegen
    static constexpr double kSight = 80.0;           // zo ver van zijn plek (langs de weg) stapt hij op een vijand af
    static constexpr double kRespawnTime = 15.0;
    static constexpr double kHealDelay = 2.0;        // zo lang na zijn laatste gevecht begint hij te genezen ...
    static constexpr double kHealRate = 22.0;        // ... met zoveel health per seconde

    static constexpr double kSlamCooldown = 20.0;
    static constexpr double kSlamRadius = 75.0;
    static constexpr double kSlamDamage = 30.0;
    static constexpr double kStunTime = 2.0;
    static constexpr double kSlamDuration = 0.75;    // de hele beweging ...
    static constexpr double kSlamHitTime = 0.375;    // ... en het moment waarop de hamer de grond raakt

    static constexpr double kAuraRadius = 130.0;     // torens binnen deze afstand ...
    static constexpr double kAuraSpeed = 1.2;        // ... schieten 20% sneller

    explicit Smith(const Path& path);   // hij begint halverwege de weg

    // Stuurt hem naar het punt van de weg dat het dichtst bij point ligt. Onderweg vecht hij niet. False als hij dood is.
    bool moveTo(const Vec2& point);
    // Hij blijft naar deze afstand langs de weg lopen tot stopWalking(). Een moveTo() daarna gaat voor.
    void walkTowards(double distance);
    void stopWalking();                 // hij blijft staan waar hij nu is
    bool canSlam() const;
    bool slam();                        // begint de hamerslag; false als hij dood is of nog niet klaar
    void update(double dt, const std::vector<std::unique_ptr<Enemy>>& enemies);

    const Soldier& body() const;        // health, plaats op de weg en doel
    Vec2 position() const;
    bool helps(const Vec2& tower) const;     // staat deze toren dicht genoeg om sneller te schieten?
    bool isSlamming() const;
    double slamProgress() const;        // hoe ver de beweging is: 0 tot 1
    std::size_t slamCount() const;      // hoe dikwijls de hamer de grond al raakte
    double slamCharge() const;          // hoe ver de hamerslag herladen is: 0 tot 1
    double respawnCharge() const;       // 1 als hij leeft, anders hoe ver hij is met opstaan: 0 tot 1

private:
    void letGo(const std::vector<std::unique_ptr<Enemy>>& enemies);
    void engageEnemy(const std::vector<std::unique_ptr<Enemy>>& enemies);
    double placeToBe(const std::vector<std::unique_ptr<Enemy>>& enemies) const;   // waar hij nu naartoe loopt
    void healOutOfFight(double dt);
    void updateSlam(double dt, const std::vector<std::unique_ptr<Enemy>>& enemies);

    Path m_path;
    double m_post;               // de plaats waar hij moet staan, als afstand langs de weg
    Soldier m_body;              // vechten, lopen en opnieuw opstaan gaat zoals bij een soldaat
    std::optional<double> m_walkGoal;   // zolang de speler een loopknop ingedrukt houdt
    bool m_moving = false;       // de speler heeft hem net ergens naartoe gestuurd
    bool m_slamming = false;
    double m_slamTime = 0.0;     // sinds het begin van de beweging
    std::size_t m_slamCount = 0;
    double m_deadTime = 0.0;
    double m_restTime = 0.0;     // sinds zijn laatste gevecht
    Cooldown<double> m_slamCooldown{kSlamCooldown};
};

}

#endif  // KTD_SMITH_H
