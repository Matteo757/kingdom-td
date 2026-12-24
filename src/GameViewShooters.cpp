#include "ktd/GameView.h"

#include <QDebug>
#include <algorithm>
#include <cmath>
#include "ktd/LaunchPoints.h"

namespace ktd {

namespace {

constexpr double kArcherScale = 0.1625;      // de frames zijn ca. 160 px hoog; op het scherm wordt dat ca. 26 px
constexpr double kMageScale = 0.158;         // de frames zijn ca. 190 px hoog; op het scherm wordt dat ca. 30 px
constexpr double kShootFps = 8.0;
constexpr double kIdleFps = 4.0;
constexpr double kAlertMargin = 25.0;        // px buiten het bereik: zo ver lopen vijanden ongeveer tijdens het spannen

// Waar het kristal van de magier is als de bol vertrekt (beeld 3), in scenepixels vanaf zijn voeten. x geldt voor een
// magier die naar rechts kijkt.
constexpr Vec2 kCrystalSide{9.0, -29.7};
constexpr Vec2 kCrystalDown{-2.8, -5.7};     // vooraanzicht: hij houdt zijn staf naar beneden voor zich
constexpr Vec2 kCrystalUp{6.8, -32.8};

// Hoe ver de voeten onder het lanceerpunt staan.
double feetBelowLaunch(TowerType type)
{
    return type == TowerType::Mage ? kMageStaffHeight : kArcherBowHeight;
}

} // namespace


void GameView::loadShooterSprites()
{
    const auto load = [](const QString& base, double scale, std::size_t drawFrames, bool backFacesLeft) {
        ShooterFrames f;
        f.idle = loadFrames(base + "IdleRight", scale);
        f.shootSide = loadFrames(base + "ShootRight", scale);
        f.shootDown = loadFrames(base + "ShootDown", scale);
        f.shootUp = loadFrames(base + "ShootUp", scale);
        f.drawFrames = drawFrames;
        f.backFacesLeft = backFacesLeft;
        f.ready = !f.idle.empty() && f.shootSide.size() > drawFrames && f.shootDown.size() > drawFrames
                  && f.shootUp.size() > drawFrames;
        if (!f.ready) {
            qWarning() << "Sprites niet gevonden, deze schutters zijn onzichtbaar:" << base;
        }
        return f;
    };
    // Boogschutter, beeld 1-3: pijl pakken en spannen; vanaf beeld 4 is de pijl weg.
    m_archerFrames = load(":/assets/archers/Archer-", kArcherScale, 3, true);
    // Magier, beeld 1-2: staf heffen; bij beeld 3 vertrekt de bol uit het kristal.
    m_mageFrames = load(":/assets/mages/Mage-", kMageScale, 2, false);
}


// De beelden van wie er op deze toren staat, of nullptr als er niemand op staat.
const GameView::ShooterFrames* GameView::shooterFrames(TowerType type) const
{
    const ShooterFrames* frames = type == TowerType::Archer ? &m_archerFrames
                                : type == TowerType::Mage   ? &m_mageFrames
                                                            : nullptr;
    return frames != nullptr && frames->ready ? frames : nullptr;
}


// Zet de boogschutters of de magier op de toren, ook opnieuw na een upgrade: elk level heeft een andere bovenkant.
void GameView::placeShooters(std::size_t index)
{
    SlotView& view = m_slotViews[index];
    const Tower& tower = *m_game.buildSlots()[index].tower;
    const ShooterFrames* frames = shooterFrames(tower.type());
    if (frames == nullptr) {
        return;
    }
    const std::span<const LaunchPoint> points = launchPoints(tower.type(), tower.level());

    for (std::size_t i = 0; i < points.size() && i < view.shooters.size(); ++i) {
        ShooterView& figure = view.shooters[i];
        if (figure.sprite == nullptr) {
            // Een kind van de toren: het verdwijnt samen met de toren en is al even sterk vergroot ingeladen.
            figure.sprite = new QGraphicsPixmapItem(view.body);
            figure.sprite->setTransformationMode(Qt::SmoothTransformation);
            figure.facingLeft = m_game.path().pointAt(0).x < tower.position().x;   // kijkt naar waar de vijanden vandaan komen
            figure.time = static_cast<double>(i) * 0.4;                            // niet precies tegelijk ademen
            view.shotsSeen = tower.shotCount();
        }
        figure.sprite->setPos(points[i].x * kSpriteSupersample, (points[i].y + feetBelowLaunch(tower.type())) * kSpriteSupersample);
        showShooter(figure, *frames);
    }
}


void GameView::updateShooters(double dt)
{
    if (m_game.isPaused()) {
        return;
    }
    for (std::size_t slot = 0; slot < m_slotViews.size(); ++slot) {
        const Tower* tower = m_game.buildSlots()[slot].tower;
        const ShooterFrames* frames = tower != nullptr ? shooterFrames(tower->type()) : nullptr;
        if (frames == nullptr) {
            continue;
        }
        SlotView& view = m_slotViews[slot];
        const std::size_t count = launchPoints(tower->type(), tower->level()).size();   // twee boogschutters of een magier
        const double drawTime = static_cast<double>(frames->drawFrames) / kShootFps;

        // Op wie schiet de toren straks? Is er nog niemand binnen bereik, dan spant de schutter al voor wie bijna binnen is.
        const Enemy* target = tower->findTarget(m_game.enemies(), m_game.path());
        for (const auto& enemy : m_game.enemies()) {
            const Vec2 d = m_game.path().pointAt(enemy->distance()) - tower->position();
            if (target == nullptr && !enemy->isDead() && std::hypot(d.x, d.y) <= tower->range() + kAlertMargin) {
                target = enemy.get();
            }
        }

        const bool shot = tower->shotCount() != view.shotsSeen;
        const std::size_t shooter = view.shotsSeen % count;   // wie net schoot
        view.shotsSeen = tower->shotCount();
        const std::size_t next = view.shotsSeen % count;

        for (std::size_t i = 0; i < count; ++i) {
            ShooterView& figure = view.shooters[i];
            figure.time += dt;
            if (shot && i == shooter) {
                if (figure.state != ShooterView::State::Drawing && target != nullptr) {
                    aimShooter(figure, *tower, *target);
                }
                figure.state = ShooterView::State::Releasing;   // de pijl of bol vertrekt op dit moment (syncProjectiles)
                figure.time = 0.0;
            } else if (figure.state == ShooterView::State::Drawing && target == nullptr) {
                figure.state = ShooterView::State::Resting;     // de vijand is weg: boog of staf laten zakken
                figure.time = 0.0;
            } else if (figure.state == ShooterView::State::Resting && i == next && target != nullptr
                       && tower->timeUntilShot() <= drawTime) {
                figure.state = ShooterView::State::Drawing;
                figure.time = 0.0;
                aimShooter(figure, *tower, *target);
            } else if (figure.state == ShooterView::State::Releasing
                       && figure.time * kShootFps >= static_cast<double>(frames->shootSide.size() - frames->drawFrames)) {
                figure.state = ShooterView::State::Resting;
                figure.time = 0.0;
            }
            showShooter(figure, *frames);
        }
    }
}


void GameView::aimShooter(ShooterView& figure, const Tower& tower, const Enemy& target)
{
    const Vec2 enemy = m_game.enemyPosition(target);
    const double dx = enemy.x - tower.position().x;
    const double dy = enemy.y - tower.position().y;
    figure.facingLeft = dx < 0.0;
    if (std::abs(dy) > 1.3 * std::abs(dx)) {
        figure.aim = dy > 0.0 ? ShooterView::Aim::Down : ShooterView::Aim::Up;
    } else {
        figure.aim = ShooterView::Aim::Side;
    }
}


void GameView::showShooter(ShooterView& figure, const ShooterFrames& f)
{
    if (figure.state == ShooterView::State::Resting) {
        const std::size_t index = static_cast<std::size_t>(figure.time * kIdleFps) % f.idle.size();
        showFrame(figure.sprite, f.idle[index], figure.facingLeft);
        return;
    }

    const std::vector<QPixmap>& frames = figure.aim == ShooterView::Aim::Down ? f.shootDown
                                       : figure.aim == ShooterView::Aim::Up   ? f.shootUp
                                                                             : f.shootSide;
    const std::size_t step = static_cast<std::size_t>(figure.time * kShootFps);
    const std::size_t index = figure.state == ShooterView::State::Drawing
                                  ? std::min(step, f.drawFrames - 1)                      // gespannen wachten op het schot
                                  : std::min(f.drawFrames + step, frames.size() - 1);
    // Alle beelden kijken naar rechts, behalve het achteraanzicht van de boogschutter: daar wijst de boog naar links.
    const bool mirror = figure.aim == ShooterView::Aim::Up && f.backFacesLeft ? !figure.facingLeft : figure.facingLeft;
    showFrame(figure.sprite, frames[index], mirror);
}


// Hoe ver het kristal van de magier van het lanceerpunt van deze bol ligt. Het lanceerpunt in LaunchPoints.h is een vast
// punt per level, maar het kristal zit in elke kijkrichting ergens anders.
QPointF GameView::crystalOffset(const Projectile& bolt) const
{
    for (std::size_t slot = 0; slot < m_slotViews.size(); ++slot) {
        const Tower* tower = m_game.buildSlots()[slot].tower;
        if (tower == nullptr || tower->type() != TowerType::Mage || shooterFrames(TowerType::Mage) == nullptr) {
            continue;
        }
        const LaunchPoint point = launchPoints(TowerType::Mage, tower->level())[0];
        const Vec2 d = bolt.start() - tower->position();
        if (std::hypot(d.x - point.x, d.y - point.y) > 0.01) {
            continue;   // deze bol komt van een andere toren
        }
        const ShooterView& mage = m_slotViews[slot].shooters[0];
        const Vec2 crystal = mage.aim == ShooterView::Aim::Down ? kCrystalDown
                           : mage.aim == ShooterView::Aim::Up   ? kCrystalUp
                                                                : kCrystalSide;
        return {mage.facingLeft ? -crystal.x : crystal.x, crystal.y + kMageStaffHeight};
    }
    return {};
}

} // namespace ktd
