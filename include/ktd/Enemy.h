#ifndef KTD_ENEMY_H
#define KTD_ENEMY_H

#include <cstdint>
#include <string>
#include "ktd/Damage.h"

namespace ktd {

// Vereiste 3: 3. useful and correct encapsulation (explain why)
// m_health, m_armor, m_magicResist en m_distance zijn private. Schade kan alleen via takeDamage(), dat de
// reductie door armor of magic resist toepast en de health nooit onder 0 laat komen; er is geen setHealth().
// De constructor begrenst armor en magic resist op 100, zodat (100 - resist) nooit negatieve schade (genezing)
// geeft. Game, Tower en Projectile kunnen de schadeformule dus niet omzeilen of een vijand in een ongeldige
// toestand brengen; ze lezen alleen via health(), distance() en isDead().

// Vereiste 7: 7. useful and correct base class
// Enemy is de basisklasse van Goblin, Skeleton, Orc en DarkMage. Wat elk vijandtype gemeen heeft staat hier één
// keer: de private toestand (m_health, m_armor, m_magicResist, m_distance, m_blocked, m_lateral) en het gedrag
// dat voor iedereen gelijk is (takeDamage(), advance(), update(), isDead()). Tower, Soldier, Projectile, Fireball en
// Game werken alleen met Enemy en kennen geen enkel concreet vijandtype.
class Enemy {
public:
    Enemy(double health, std::uint8_t armor, std::uint8_t magicResist);
    virtual ~Enemy() = default;

    // Vereiste 9: 9. useful and correct virtual function
    // speed(), name() en reward() zijn pure virtual omdat ze per vijandtype verschillen (Goblin: snelheid 110 en 15
    // goud, Orc: snelheid 40 en 25 goud). Enemy::update() roept speed() aan en Game::removeFinishedEnemies() roept
    // reward() aan via een Enemy-pointer, dus er wordt altijd de waarde van het echte type gebruikt.
    virtual double speed() const = 0;
    virtual std::string name() const = 0;
    virtual int reward() const = 0;
    virtual double attackPower() const { return 5.0; }
    
    void update(double dt);
    void takeDamage(const Damage& damage);
    
    void setBlocked(bool blocked);
    bool isBlocked() const;

    // Beweging met botsing: Game bepaalt hoever een vijand vooruit en zijwaarts gaat (zie Game::moveEnemies).
    void advance(double distance);   // loopt zo ver langs de route (niet als hij dood is of tegengehouden wordt)
    double lateral() const;          // zijwaartse afstand tot het midden van de weg in px (zie Game::enemyPosition)
    void setLateral(double offset);
    double health() const;
    double distance() const;
    bool isDead() const;

private:
    double m_health;
    std::uint8_t m_armor;
    std::uint8_t m_magicResist;
    double m_distance = 0.0;
    bool m_blocked = false;
    double m_lateral = 0.0;
};

}

#endif  // KTD_ENEMY_H
