#include "ktd/Enemy.h"

#include <algorithm>
#include <atomic>

namespace ktd {

namespace {

std::uint64_t nextEnemyId()
{
    static std::atomic<std::uint64_t> counter{1};   // 0 betekent "geen vijand"
    return counter++;
}

}

Enemy::Enemy(double health, std::uint8_t armor, std::uint8_t magicResist)
    : m_health(health)
    , m_armor(std::min<std::uint8_t>(armor, 100))
    , m_magicResist(std::min<std::uint8_t>(magicResist, 100))
    , m_id(nextEnemyId())
{
}

std::uint64_t Enemy::id() const
{
    return m_id;
}

void Enemy::update(double dt)
{
    advance(speed() * dt);
}

void Enemy::advance(double distance)
{
    if (isDead() || m_blocked) {
        return;
    }
    m_distance += distance;
}

double Enemy::lateral() const { return m_lateral; }
void Enemy::setLateral(double offset) { m_lateral = offset; }

void Enemy::setBlocked(bool blocked)
{
    m_blocked = blocked;
}

bool Enemy::isBlocked() const
{
    return m_blocked;
}

void Enemy::takeDamage(const Damage& damage)
{
    const double resist = damage.type == DamageType::Physical ? m_armor : m_magicResist;
    const double dealt = damage.amount * (100.0 - resist) / 100.0;
    m_health = std::max(0.0, m_health - dealt);
}

double Enemy::health() const
{
    return m_health;
}

double Enemy::distance() const
{
    return m_distance;
}

bool Enemy::isDead() const
{
    return m_health <= 0.0;
}

}