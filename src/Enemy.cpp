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
// Vereiste 22: 22. at least 2 parameterized constructors
// Parameters bepalen de levenspunten, pantser en magische weerstand van de vijand.

// Vereiste 25: 25. member initialization in constructors (the stuff behind a colon)
// Alle leden worden in de initialisatielijst gezet (en begrensd tot 100), niet pas in de body.
Enemy::Enemy(double health, std::uint8_t armor, std::uint8_t magicResist)
    : m_health(health)
    , m_maxHealth(health)
    , m_armor(std::min<std::uint8_t>(armor, 100))
    , m_magicResist(std::min<std::uint8_t>(magicResist, 100))
    , m_id(nextEnemyId())
{
}

// Vereiste 26: 26. constructor forwarding
// Deze constructor zet zelf niets, maar roept de constructor hierboven aan met 0 armor en 0 magic resist. Goblin gebruikt
// hem: Enemy(60.0). Het begrenzen van armor en het uitdelen van een uniek id staan zo maar op één plek; een vijand zonder
// bescherming kan die stappen nooit overslaan.
Enemy::Enemy(double health)
    : Enemy(health, 0, 0)
{
}

// Vereiste 24: 24. at least 2 destructors
// Virtueel, zodat een Skeleton, Goblin, Orc, DarkMage of StoneGolem die via een Enemy-pointer wordt verwijderd
// ook zijn eigen destructor doorloopt.
Enemy::~Enemy()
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
    if (isDead() || m_blocked || isStunned()) {
        return;
    }
    m_distance += distance;
}

void Enemy::stun(double seconds)
{
    m_stunTime = std::max(m_stunTime, seconds * stunFactor());
}

bool Enemy::isStunned() const
{
    return m_stunTime > 0.0;
}

void Enemy::recover(double dt)
{
    m_stunTime = std::max(0.0, m_stunTime - dt);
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

double Enemy::maxHealth() const
{
    return m_maxHealth;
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