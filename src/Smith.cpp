#include "ktd/Smith.h"

#include <algorithm>
#include <cmath>

namespace ktd {

namespace {

constexpr double kFightGap = 24.0;     // hij staat zo ver voor de vijand waarmee hij vecht

}

Smith::Smith(const Path& path)
    : m_path(path)
    , m_post(m_path.length() / 2.0)
    , m_body(kHealth, kDamage, kHitInterval, kRespawnTime, kSpeed)
{
    m_body.place(m_post);
}

bool Smith::moveTo(const Vec2& point)
{
    if (!m_body.alive()) {
        return false;
    }
    m_post = m_path.closestDistance(point);
    m_moving = true;
    m_walkGoal.reset();
    return true;
}

void Smith::walkTowards(double distance)
{
    m_walkGoal = distance;
}

void Smith::stopWalking()
{
    if (!m_walkGoal.has_value()) {
        return;   // hij liep niet door een knop, dus een bevel van moveTo() blijft gelden
    }
    m_walkGoal.reset();
    m_post = m_body.distance();
    m_moving = false;
}

bool Smith::canSlam() const
{
    return m_body.alive() && !m_slamming && m_slamCooldown.ready();
}

bool Smith::slam()
{
    if (!canSlam()) {
        return false;
    }
    m_slamming = true;
    m_slamTime = 0.0;
    m_slamCooldown.reset();
    return true;
}

void Smith::update(double dt, const std::vector<std::unique_ptr<Enemy>>& enemies)
{
    m_slamCooldown.update(dt);

    // Een vijand kan intussen door een toren gedood en verwijderd zijn: laat hem los voor iemand de pointer gebruikt.
    if (m_body.target() != nullptr && !m_body.targetStillExists(enemies)) {
        m_body.release();
    }
    if (m_walkGoal.has_value() && m_body.alive()) {
        m_post = *m_walkGoal;
        m_moving = true;
    }
    if (m_moving) {
        letGo(enemies);   // dit gebeurt hier en niet in moveTo(), omdat pas hier zeker is dat de vijand nog bestaat
    }
    if (m_slamming) {
        updateSlam(dt, enemies);   // hij staat stil en slaat; gewone slagen wachten tot hij klaar is
        return;
    }
    if (!m_moving) {
        engageEnemy(enemies);
    }

    Enemy* target = m_body.target();
    const bool wasAlive = m_body.alive();
    m_body.update(dt);
    if (!m_body.alive()) {
        m_deadTime = wasAlive ? 0.0 : m_deadTime + dt;
        m_moving = false;
        if (target != nullptr) {
            target->setBlocked(false);   // net gesneuveld: zijn vijand loopt door
        }
        return;
    }
    if (!wasAlive) {
        m_body.place(m_post);
    }

    healOutOfFight(dt);
    m_body.walkTo(placeToBe(enemies), dt);
    if (m_body.distance() == m_post) {
        m_moving = false;
    }
}

void Smith::letGo(const std::vector<std::unique_ptr<Enemy>>& enemies)
{
    if (m_body.targetStillExists(enemies)) {
        m_body.target()->setBlocked(false);
    }
    m_body.release();
}

void Smith::engageEnemy(const std::vector<std::unique_ptr<Enemy>>& enemies)
{
    if (!m_body.alive() || m_body.target() != nullptr) {
        return;
    }
    const auto found = std::find_if(enemies.begin(), enemies.end(), [this](const std::unique_ptr<Enemy>& enemy) {
        return !enemy->isDead() && !enemy->isBlocked() && std::abs(enemy->distance() - m_body.distance()) <= kReach;
    });
    if (found != enemies.end()) {
        m_body.engage(found->get());
        (*found)->setBlocked(true);
    }
}

// Wie vecht, staat vlak voor zijn vijand. Anders stapt hij af op de dichtste vrije vijand die in de buurt van zijn plek
// komt, en is er geen, dan gaat hij terug naar die plek. Een bevel van de speler gaat altijd voor.
double Smith::placeToBe(const std::vector<std::unique_ptr<Enemy>>& enemies) const
{
    if (m_body.target() != nullptr) {
        return m_body.target()->distance() + kFightGap;
    }
    if (m_moving) {
        return m_post;
    }
    const Enemy* closest = nullptr;
    const auto gap = [this](const Enemy& enemy) { return std::abs(enemy.distance() - m_body.distance()); };
    for (const auto& enemy : enemies) {
        const bool near = std::abs(enemy->distance() - m_post) <= kSight;
        if (near && !enemy->isDead() && !enemy->isBlocked() && (closest == nullptr || gap(*enemy) < gap(*closest))) {
            closest = enemy.get();
        }
    }
    return closest != nullptr ? closest->distance() + kFightGap : m_post;
}

void Smith::healOutOfFight(double dt)
{
    m_restTime = m_body.target() != nullptr ? 0.0 : m_restTime + dt;
    if (m_restTime >= kHealDelay) {
        m_body.heal(kHealRate * dt);
    }
}

void Smith::updateSlam(double dt, const std::vector<std::unique_ptr<Enemy>>& enemies)
{
    const bool hitBefore = m_slamTime >= kSlamHitTime;
    m_slamTime += dt;
    if (!hitBefore && m_slamTime >= kSlamHitTime) {
        ++m_slamCount;
        for (const auto& enemy : enemies) {
            const Vec2 d = m_path.pointAt(enemy->distance()) - position();
            if (!enemy->isDead() && std::hypot(d.x, d.y) <= kSlamRadius) {
                enemy->takeDamage({kSlamDamage, DamageType::Physical});
                enemy->stun(kStunTime);
            }
        }
    }
    m_slamming = m_slamTime < kSlamDuration;
}

const Soldier& Smith::body() const { return m_body; }
Vec2 Smith::position() const { return m_path.pointAt(m_body.distance()); }
bool Smith::isSlamming() const { return m_slamming; }
double Smith::slamProgress() const { return std::min(1.0, m_slamTime / kSlamDuration); }
std::size_t Smith::slamCount() const { return m_slamCount; }
double Smith::slamCharge() const { return m_slamCooldown.progress(); }

bool Smith::helps(const Vec2& tower) const
{
    const Vec2 d = tower - position();
    return m_body.alive() && std::hypot(d.x, d.y) <= kAuraRadius;
}

double Smith::respawnCharge() const
{
    return m_body.alive() ? 1.0 : std::min(1.0, m_deadTime / kRespawnTime);
}

}
