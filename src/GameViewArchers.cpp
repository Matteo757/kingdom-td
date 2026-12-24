#include "ktd/GameView.h"

#include <QDebug>
#include <algorithm>
#include <cmath>
#include "ktd/LaunchPoints.h"

namespace ktd {

namespace {

constexpr double kArcherScale = 0.1625;      // de frames zijn ca. 160 px hoog; op het scherm wordt dat ca. 26 px
constexpr double kShootFps = 8.0;
constexpr double kIdleFps = 4.0;
constexpr std::size_t kDrawFrames = 3;       // beeld 1-3: pijl pakken en spannen; vanaf beeld 4 is de pijl weg
constexpr double kDrawTime = kDrawFrames / kShootFps;
constexpr double kAlertMargin = 25.0;        // px buiten het bereik: zo ver lopen vijanden ongeveer tijdens het spannen

} // namespace


void GameView::loadArcherSprites()
{
    const QString base = ":/assets/archers/Archer-";
    ArcherFrames& f = m_archerFrames;
    f.idle = loadFrames(base + "IdleRight", kArcherScale);
    f.shootSide = loadFrames(base + "ShootRight", kArcherScale);
    f.shootDown = loadFrames(base + "ShootDown", kArcherScale);
    f.shootUp = loadFrames(base + "ShootUp", kArcherScale);
    m_archerFramesReady = !f.idle.empty() && f.shootSide.size() > kDrawFrames && f.shootDown.size() > kDrawFrames
                          && f.shootUp.size() > kDrawFrames;
    if (!m_archerFramesReady) {
        qWarning() << "Sprites van de boogschutters niet gevonden: ze zijn onzichtbaar";
    }
}


// Zet de twee boogschutters op de toren, ook opnieuw na een upgrade: elk level heeft een andere bovenkant.
void GameView::placeArchers(std::size_t index)
{
    if (!m_archerFramesReady) {
        return;
    }
    SlotView& view = m_slotViews[index];
    const Tower& tower = *m_game.buildSlots()[index].tower;
    const std::span<const LaunchPoint> points = launchPoints(TowerType::Archer, tower.level());

    for (std::size_t i = 0; i < points.size() && i < view.archers.size(); ++i) {
        ArcherView& archer = view.archers[i];
        if (archer.sprite == nullptr) {
            // Een kind van de toren: het verdwijnt samen met de toren en is al even sterk vergroot ingeladen.
            archer.sprite = new QGraphicsPixmapItem(view.body);
            archer.sprite->setTransformationMode(Qt::SmoothTransformation);
            archer.facingLeft = m_game.path().pointAt(0).x < tower.position().x;   // kijkt naar waar de vijanden vandaan komen
            archer.time = static_cast<double>(i) * 0.4;                            // niet precies tegelijk ademen
            view.shotsSeen = tower.shotCount();
        }
        archer.sprite->setPos(points[i].x * kSpriteSupersample, (points[i].y + kArcherBowHeight) * kSpriteSupersample);
        showArcher(archer);
    }
}


void GameView::updateArchers(double dt)
{
    if (m_game.isPaused() || !m_archerFramesReady) {
        return;
    }
    for (std::size_t slot = 0; slot < m_slotViews.size(); ++slot) {
        const Tower* tower = m_game.buildSlots()[slot].tower;
        if (tower == nullptr || tower->type() != TowerType::Archer) {
            continue;
        }
        SlotView& view = m_slotViews[slot];

        // Op wie schiet de toren straks? Is er nog niemand binnen bereik, dan spant de schutter al voor wie bijna binnen is.
        const Enemy* target = tower->findTarget(m_game.enemies(), m_game.path());
        for (const auto& enemy : m_game.enemies()) {
            const Vec2 d = m_game.path().pointAt(enemy->distance()) - tower->position();
            if (target == nullptr && !enemy->isDead() && std::hypot(d.x, d.y) <= tower->range() + kAlertMargin) {
                target = enemy.get();
            }
        }

        const bool shot = tower->shotCount() != view.shotsSeen;
        const std::size_t shooter = view.shotsSeen % view.archers.size();   // wie net schoot
        view.shotsSeen = tower->shotCount();
        const std::size_t next = view.shotsSeen % view.archers.size();

        for (std::size_t i = 0; i < view.archers.size(); ++i) {
            ArcherView& archer = view.archers[i];
            archer.time += dt;
            if (shot && i == shooter) {
                if (archer.state != ArcherView::State::Drawing && target != nullptr) {
                    aimArcher(archer, *tower, *target);
                }
                archer.state = ArcherView::State::Releasing;   // de pijl vertrekt op dit moment (syncProjectiles)
                archer.time = 0.0;
            } else if (archer.state == ArcherView::State::Drawing && target == nullptr) {
                archer.state = ArcherView::State::Resting;     // de vijand is weg: boog laten zakken
                archer.time = 0.0;
            } else if (archer.state == ArcherView::State::Resting && i == next && target != nullptr
                       && tower->timeUntilShot() <= kDrawTime) {
                archer.state = ArcherView::State::Drawing;
                archer.time = 0.0;
                aimArcher(archer, *tower, *target);
            } else if (archer.state == ArcherView::State::Releasing
                       && archer.time * kShootFps >= static_cast<double>(m_archerFrames.shootSide.size() - kDrawFrames)) {
                archer.state = ArcherView::State::Resting;
                archer.time = 0.0;
            }
            showArcher(archer);
        }
    }
}


void GameView::aimArcher(ArcherView& archer, const Tower& tower, const Enemy& target)
{
    const Vec2 enemy = m_game.enemyPosition(target);
    const double dx = enemy.x - tower.position().x;
    const double dy = enemy.y - tower.position().y;
    archer.facingLeft = dx < 0.0;
    if (std::abs(dy) > 1.3 * std::abs(dx)) {
        archer.aim = dy > 0.0 ? ArcherView::Aim::Down : ArcherView::Aim::Up;
    } else {
        archer.aim = ArcherView::Aim::Side;
    }
}


void GameView::showArcher(ArcherView& archer)
{
    const ArcherFrames& f = m_archerFrames;
    if (archer.state == ArcherView::State::Resting) {
        const std::size_t index = static_cast<std::size_t>(archer.time * kIdleFps) % f.idle.size();
        showFrame(archer.sprite, f.idle[index], archer.facingLeft);
        return;
    }

    const std::vector<QPixmap>& frames = archer.aim == ArcherView::Aim::Down ? f.shootDown
                                       : archer.aim == ArcherView::Aim::Up   ? f.shootUp
                                                                             : f.shootSide;
    const std::size_t step = static_cast<std::size_t>(archer.time * kShootFps);
    const std::size_t index = archer.state == ArcherView::State::Drawing
                                  ? std::min(step, kDrawFrames - 1)                      // gespannen wachten op het schot
                                  : std::min(kDrawFrames + step, frames.size() - 1);
    // Op het achteraanzicht wijst de boog naar links, op alle andere beelden naar rechts.
    const bool mirror = archer.aim == ArcherView::Aim::Up ? !archer.facingLeft : archer.facingLeft;
    showFrame(archer.sprite, frames[index], mirror);
}

} // namespace ktd
