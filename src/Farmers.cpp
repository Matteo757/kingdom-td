#include "ktd/Farmers.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ktd {

namespace {

constexpr double kSpacing = 16.0;      // afstand langs de weg tussen de twee boeren
constexpr double kSideOffset = 8.0;    // de ene links, de andere rechts van het midden van de weg
constexpr double kFightGap = 12.0;     // een vechtende boer staat zo ver voor zijn vijand
constexpr double kHitInterval = 1.0;
constexpr double kNeverRespawn = std::numeric_limits<double>::infinity();

}

Farmers::Farmers(const Path& path)
    : m_path(path)
    , m_bounds(m_path)
{
}

bool Farmers::ready() const
{
    return !active() && m_cooldown.ready();
}

bool Farmers::active() const
{
    return m_timeLeft > 0.0;
}

double Farmers::timeLeft() const
{
    return m_timeLeft;
}

double Farmers::cooldownRemaining() const
{
    return m_cooldown.remaining();
}

double Farmers::charge() const
{
    return active() ? 0.0 : m_cooldown.progress();
}

bool Farmers::place(const Vec2& point)
{
    if (!ready()) {
        return false;
    }
    m_center = m_path.closestDistance(point);
    m_timeLeft = kActiveTime;
    m_members.assign(kCount, Soldier(kHealth, kDamage, kHitInterval, kNeverRespawn));
    for (std::size_t i = 0; i < m_members.size(); ++i) {
        m_members[i].place(postOf(i));
    }
    return true;
}

void Farmers::update(double dt, const std::vector<std::unique_ptr<Enemy>>& enemies)
{
    if (!active()) {
        m_cooldown.update(dt);
        return;
    }

    // Een vijand kan intussen door een toren gedood en verwijderd zijn: laat hem los voor iemand de pointer gebruikt.
    for (Soldier& farmer : m_members) {
        if (farmer.target() != nullptr && !farmer.targetStillExists(enemies)) {
            farmer.release();
        }
    }

    m_timeLeft = std::max(0.0, m_timeLeft - dt);
    if (!active()) {
        leave(enemies);
        return;
    }

    engageEnemies(enemies);
    for (std::size_t i = 0; i < m_members.size(); ++i) {
        Soldier& farmer = m_members[i];
        Enemy* target = farmer.target();
        farmer.update(dt);
        if (!farmer.alive() && target != nullptr) {
            target->setBlocked(false);   // deze boer is net gesneuveld: zijn vijand loopt door
        }
        const Enemy* engaged = farmer.target();
        farmer.walkTo(engaged != nullptr ? engaged->distance() + kFightGap : postOf(i), dt);
    }

    if (std::none_of(m_members.begin(), m_members.end(), [](const Soldier& farmer) { return farmer.alive(); })) {
        leave(enemies);
    }
}

void Farmers::engageEnemies(const std::vector<std::unique_ptr<Enemy>>& enemies)
{
    for (Soldier& farmer : m_members) {
        if (!farmer.alive() || farmer.target() != nullptr) {
            continue;
        }
        const auto found = std::find_if(enemies.begin(), enemies.end(), [this](const std::unique_ptr<Enemy>& enemy) {
            return !enemy->isDead() && !enemy->isBlocked() && std::abs(enemy->distance() - m_center) <= kReach;
        });
        if (found == enemies.end()) {
            return;
        }
        farmer.engage(found->get());
        (*found)->setBlocked(true);
    }
}

// De boeren zijn weg. Wie ze nog vasthielden, mag weer lopen; anders bleef die vijand voor altijd staan.
void Farmers::leave(const std::vector<std::unique_ptr<Enemy>>& enemies)
{
    for (Soldier& farmer : m_members) {
        if (farmer.targetStillExists(enemies)) {
            farmer.target()->setBlocked(false);
        }
        farmer.release();
    }
    m_timeLeft = 0.0;
    m_cooldown.reset();
}

const std::vector<Soldier>& Farmers::members() const
{
    return m_members;
}

double Farmers::postOf(std::size_t index) const
{
    return m_center + (static_cast<double>(index) - (static_cast<double>(kCount) - 1.0) / 2.0) * kSpacing;
}

Vec2 Farmers::positionOf(std::size_t index) const
{
    const double side = index % 2 == 0 ? kSideOffset : -kSideOffset;
    return m_bounds.clamp(m_path.pointBeside(m_members[index].distance(), side));
}

}
