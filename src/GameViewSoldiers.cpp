#include "ktd/GameView.h"

#include <QDebug>
#include <algorithm>
#include <cmath>
#include <unordered_set>
#include "ktd/BarracksTower.h"

namespace ktd {

namespace {

constexpr double kSoldierScale = 0.14;       // de frames zijn ca. 200 px hoog; op het scherm wordt dat ca. 28 px
constexpr double kShadowWidth = 0.6;         // breedte van de schaduw, als deel van de hoogte van het frame
constexpr double kFootMargin = 0.1;          // de voeten staan zo ver boven de onderkant van het frame
constexpr double kLookDistance = 6.0;        // px verderop op de route, om de kijkrichting te bepalen
constexpr int kFramesPerBlow = 8;            // één slag per seconde (kUnitFps): na de 5 beelden houdt hij zijn zwaard even klaar

} // namespace


void GameView::loadSoldierSprites()
{
    m_soldierFrames = loadUnitFrames(":/assets/soldiers/Soldier-", kSoldierScale);
    const UnitFrames& f = m_soldierFrames;
    m_soldierFramesReady = !f.walkRight.empty() && !f.walkDown.empty() && !f.walkUp.empty() && !f.attack.empty() && !f.death.empty();
    if (!m_soldierFramesReady) {
        qWarning() << "Soldatensprites niet gevonden: de soldaten zijn onzichtbaar";
    }
}


void GameView::updateSoldiers(double dt)
{
    if (m_game.isPaused() || !m_soldierFramesReady) {
        return;
    }
    for (const auto& tower : m_game.towers()) {
        const auto* barracks = dynamic_cast<const BarracksTower*>(tower.get());
        if (barracks == nullptr) {
            continue;
        }
        const std::vector<Vec2> positions = barracks->unitPositions();   // alleen van de levende soldaten, in dezelfde volgorde
        std::size_t next = 0;
        for (const Soldier& soldier : barracks->soldiers()) {
            SoldierAnim& anim = m_soldierAnims[&soldier];
            if (anim.sprite == nullptr) {
                createSoldierSprite(anim, m_soldierFrames, soldier.distance());
            }
            if (soldier.alive()) {
                showLivingSoldier(anim, soldier, positions[next++], dt);
            } else {
                showDyingSoldier(anim, dt);
            }
        }
    }
}


void GameView::createSoldierSprite(SoldierAnim& anim, const UnitFrames& frames, double distance)
{
    const QPixmap& first = frames.walkRight.front();
    anim.sprite = m_scene->addPixmap(first);
    anim.frames = &frames;
    anim.distance = distance;
    prepareSprite(anim.sprite);
    addShadow(anim.sprite, kShadowWidth * first.height(), kFootMargin * first.height());
}


void GameView::removeSoldSoldiers()
{
    std::unordered_set<const Soldier*> present;
    for (const auto& tower : m_game.towers()) {
        if (const auto* barracks = dynamic_cast<const BarracksTower*>(tower.get())) {
            for (const Soldier& soldier : barracks->soldiers()) {
                present.insert(&soldier);
            }
        }
    }
    for (auto it = m_soldierAnims.begin(); it != m_soldierAnims.end();) {
        if (present.count(it->first) == 0) {
            delete it->second.sprite;
            it = m_soldierAnims.erase(it);
        } else {
            ++it;
        }
    }
}


void GameView::showLivingSoldier(SoldierAnim& anim, const Soldier& soldier, const Vec2& position, double dt)
{
    if (anim.dying) {   // opnieuw verschenen bij de barracks
        anim.dying = false;
        anim.distance = soldier.distance();
    }
    const double step = soldier.distance() - anim.distance;
    anim.distance = soldier.distance();
    const bool walking = std::abs(step) > 0.01;

    // Het doel kan deze tick gesneuveld en verwijderd zijn, dus we zoeken het op via zijn id en gebruiken nooit de pointer.
    const Enemy* target = nullptr;
    for (const auto& enemy : m_game.enemies()) {
        if (soldier.targetId() != 0 && enemy->id() == soldier.targetId()) {
            target = enemy.get();
        }
    }
    const bool fighting = target != nullptr && !walking;

    // Een soldaat kijkt naar zijn vijand, in zijn looprichting, of (als hij wacht) naar de kant waar de vijanden vandaan komen.
    Vec2 look;
    if (fighting) {
        const Vec2 enemy = m_game.enemyPosition(*target);
        look = {enemy.x - position.x, enemy.y - position.y};
    } else {
        const Vec2 here = m_game.path().pointAt(anim.distance);
        const Vec2 there = m_game.path().pointAt(anim.distance + (walking && step > 0.0 ? kLookDistance : -kLookDistance));
        look = {there.x - here.x, there.y - here.y};
    }
    if (std::abs(look.x) > 1.0) {
        anim.facingLeft = look.x < 0.0;
    }

    const auto state = fighting ? SoldierAnim::State::Fighting : walking ? SoldierAnim::State::Walking : SoldierAnim::State::Waiting;
    anim.time = state == anim.state ? anim.time + dt : 0.0;   // elke animatie begint bij haar eerste beeld
    anim.state = state;

    const int tick = static_cast<int>(anim.time * kUnitFps);
    const std::vector<QPixmap>* frames = &anim.frames->walkRight;
    std::size_t index = 0;   // wachten: stilstaan op het eerste beeld
    bool sideView = true;
    if (fighting) {
        frames = &anim.frames->attack;
        index = std::min<std::size_t>(tick % kFramesPerBlow, frames->size() - 1);
    } else {
        if (std::abs(look.y) > 1.3 * std::abs(look.x)) {
            frames = look.y > 0.0 ? &anim.frames->walkDown : &anim.frames->walkUp;
            sideView = false;
        }
        if (walking) {
            index = tick % frames->size();
        }
    }
    showFrame(anim.sprite, (*frames)[index], sideView && anim.facingLeft);
    anim.sprite->setPos(position.x, position.y);
    anim.sprite->setZValue(4.0 + position.y / 1000.0);   // zoals bij de vijanden: wie lager staat, staat vooraan
    anim.sprite->setVisible(true);
}


void GameView::showDyingSoldier(SoldierAnim& anim, double dt)
{
    // De sprite blijft liggen waar de soldaat viel en verdwijnt na de animatie, tot hij opnieuw verschijnt.
    anim.time = anim.dying ? anim.time + dt : 0.0;
    anim.dying = true;
    const std::vector<QPixmap>& frames = anim.frames->death;
    const std::size_t index = std::min(static_cast<std::size_t>(anim.time * kUnitFps), frames.size() - 1);
    showFrame(anim.sprite, frames[index], anim.facingLeft);
    anim.sprite->setVisible(anim.time <= static_cast<double>(frames.size()) / kUnitFps + kDeathLinger);
}

} // namespace ktd
