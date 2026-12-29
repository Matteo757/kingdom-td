#include "ktd/Soldier.h"

#include <algorithm>

namespace ktd {

Soldier::Soldier(double health, double damage, double interval, double respawnTime, double speed)
    : m_maxHealth(health)
    , m_health(health)
    , m_damage(damage)
    , m_respawnTime(respawnTime)
    , m_speed(speed)
    , m_cooldown(interval)
{
}

void Soldier::update(double dt)
{
    if (!alive()) {
        m_respawn -= dt;
        if (m_respawn <= 0.0) {
            m_health = m_maxHealth;
        }
        return;
    }
    m_cooldown.update(dt);
    if (m_target == nullptr) {
        return;
    }
    if (m_cooldown.ready()) {
        m_target->takeDamage({m_damage, DamageType::Physical});
        m_cooldown.reset();
    }
    if (m_target->isDead()) {
        release();
        return;
    }
    if (m_target->isStunned()) {
        return;   // een verdoofde vijand slaat niet terug
    }
    // Vereiste 27: 27. useful proven (dynamic) polymorphism
    // m_target is een Enemy*, dus pas tijdens het spelen is bekend welk type vijand de soldaat tegenhoudt. De virtuele
    // attackPower() kiest dan de juiste versie: een Orc doet 8 schade per seconde, een DarkMage 3, een StoneGolem 28, en Goblin en Skeleton de
    // standaard 5. Soldier hoeft geen enkel vijandtype te kennen. Het bewijs staat in tests/test_enemies.cpp:
    // attackPowerIsPerEnemyTypeThroughABasePointer().
    takeDamage(m_target->attackPower() * dt);
}

void Soldier::takeDamage(double amount)
{
    if (!alive()) {
        return;
    }
    m_health = std::max(0.0, m_health - amount);
    if (!alive()) {
        release();
        m_respawn = m_respawnTime;
    }
}

void Soldier::heal(double amount)
{
    if (alive()) {
        m_health = std::min(m_maxHealth, m_health + amount);
    }
}

void Soldier::engage(Enemy* enemy)
{
    m_target = enemy;
    m_targetId = enemy != nullptr ? enemy->id() : 0;
}

// Dit gaat op Enemy::id() en niet op het adres: een nieuwe vijand kan precies op het geheugenadres van een net verwijderde
// vijand terechtkomen, maar krijgt nooit hetzelfde id. Er wordt dus nooit een Enemy* aangeraakt die al weg is; alleen de
// ids in de lijst worden gelezen.
bool Soldier::targetStillExists(const std::vector<std::unique_ptr<Enemy>>& enemies) const
{
    return m_targetId != 0 && std::any_of(enemies.begin(), enemies.end(),
        [this](const std::unique_ptr<Enemy>& enemy) { return enemy->id() == m_targetId; });
}

void Soldier::release()
{
    m_target = nullptr;
    m_targetId = 0;
}

void Soldier::upgrade()
{
    m_maxHealth *= kUpgradeFactor;
    m_damage *= kUpgradeFactor;
    if (alive()) {
        m_health = m_maxHealth;
    }
}

void Soldier::place(double distance)
{
    m_distance = std::max(0.0, distance);
}

void Soldier::walkTo(double targetDistance, double dt)
{
    if (!alive() || dt <= 0.0) {
        return;
    }
    const double maxStep = m_speed * dt;
    m_distance += std::clamp(targetDistance - m_distance, -maxStep, maxStep);
}

double Soldier::distance() const
{
    return m_distance;
}

bool Soldier::alive() const
{
    return m_health > 0.0;
}

double Soldier::health() const
{
    return m_health;
}

Enemy* Soldier::target() const
{
    return m_target;
}

std::uint64_t Soldier::targetId() const
{
    return m_targetId;
}

}