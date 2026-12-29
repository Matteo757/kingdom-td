#ifndef KTD_SOLDIER_H
#define KTD_SOLDIER_H

#include <cstdint>
#include <memory>
#include <vector>
#include "ktd/Cooldown.h"
#include "ktd/Enemy.h"

namespace ktd {

class Soldier {
public:
    // Gewone loopsnelheid langs de weg in px per seconde.
    static constexpr double kSpeed = 90.0;
    // Zoveel keer meer health en schade per upgrade van zijn barracks.
    static constexpr double kUpgradeFactor = 1.5;

    Soldier(double health, double damage, double interval, double respawnTime, double speed = kSpeed);

    void update(double dt);
    void takeDamage(double amount);
    void heal(double amount);                        // nooit boven zijn volle health; wie dood is, geneest niet
    void engage(Enemy* enemy);
    void release();
    void upgrade();

    // Positie op de route, als afstand langs het Path (net als bij Enemy). De soldaat loopt dus altijd langs de weg.
    void place(double distance);
    void walkTo(double targetDistance, double dt);   // stapt met zijn snelheid naar targetDistance, zonder te overschieten

    bool alive() const;
    double health() const;
    double distance() const;
    Enemy* target() const;
    std::uint64_t targetId() const;   // Enemy::id() van het doel; 0 zonder doel. Zie targetStillExists()
    // Staat het doel nog in de lijst? Zo ja, dan mag target() gebruikt worden.
    bool targetStillExists(const std::vector<std::unique_ptr<Enemy>>& enemies) const;

private:
    double m_maxHealth;
    double m_health;
    double m_damage;
    double m_respawnTime;
    double m_speed;
    double m_respawn = 0.0;
    double m_distance = 0.0;
    Enemy* m_target = nullptr;        // niet-bezittend; alleen aanraken als het doel nog bestaat (controle via m_targetId)
    std::uint64_t m_targetId = 0;
    Cooldown<double> m_cooldown;
};

}

#endif  // KTD_SOLDIER_H
