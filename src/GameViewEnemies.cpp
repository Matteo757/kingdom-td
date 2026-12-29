#include "ktd/GameView.h"

#include <QCursor>
#include <QDebug>
#include <utility>
#include <QFont>
#include <QGraphicsLineItem>
#include <QGraphicsPixmapItem>
#include <QGraphicsTextItem>
#include <QMouseEvent>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <algorithm>
#include <cmath>
#include <optional>
#include <unordered_set>
#include "ktd/LaunchPoints.h"
#include "ktd/Prices.h"
#include "ktd/SlotMenu.h"
#include "ktd/TowerFactory.h"

namespace ktd {

namespace {

constexpr double kShadowWidth = 0.6;       // breedte van de schaduw, als deel van de hoogte van de vijand
constexpr double kGolemFps = 5.0;          // de zware golem stapt en slaat trager dan de anderen
constexpr double kEnemyLookAhead = 6.0;    // px verderop op de route, om de looprichting te bepalen

// Schaal per vijand t.o.v. de frames (die zijn ca. 110 px hoog): 0.40 geeft ca. 44 px op het scherm.
double enemyScale(EnemyType type)
{
    switch (type) {
    case EnemyType::Orc:      return 0.15;    // ca. 53 px: duidelijk de grootste vijand
    case EnemyType::Skeleton: return 0.25;
    case EnemyType::Goblin:   return 0.068;   // ca. 22 px: de kleinste, kleiner dan een soldaat (28 px)
    case EnemyType::DarkMage: return 0.10;   // de darkmage-frames zijn ca. 110 px hoog
    case EnemyType::StoneGolem: return 0.27;  // ca. 98 px: bijna twee keer zo groot als een orc
    default:                  return 0.25;
    }
}

// Midden van de bovenkant per level, als fractie van de originele sprite (x/breedte, y/hoogte).
// Zo klopt de plek bij elke schaal. Level 1: het midden van de open top. Level 2 en 3: het midden van de bol.

QColor colorFor(EnemyType type)
{
    switch (type) {
    case EnemyType::Goblin:   return QColor(80, 200, 80);
    case EnemyType::Skeleton: return QColor(230, 230, 210);
    case EnemyType::Orc:      return QColor(30, 100, 40);
    case EnemyType::DarkMage: return QColor(90, 30, 130);
    case EnemyType::StoneGolem: return QColor(130, 130, 125);
    }
    return Qt::red;
}

} // namespace


void GameView::addEnemyItem(const SpawnEvent& event)
{
    const Vec2 start = m_game.path().pointAt(0);

    const auto frames = m_enemyFrames.find(event.type);
    if (frames != m_enemyFrames.end()) {
        auto* sprite = m_scene->addPixmap(frames->second.walkRight.front());
        prepareSprite(sprite);
        addShadow(sprite, kShadowWidth * frames->second.walkRight.front().height());
        sprite->setZValue(4);
        sprite->setPos(start.x, start.y);
        showFrame(sprite, frames->second.walkRight.front(), false);
        m_items[event.enemy] = sprite;
        m_enemyAnims[event.enemy] = EnemyAnim{sprite, &frames->second, 0.0, false};
        return;
    }

    // Nog geen sprites voor dit type: een gekleurde cirkel.
    const QColor color = colorFor(event.type);
    QGraphicsEllipseItem* item = m_scene->addEllipse(-10, -10, 20, 20, QPen(Qt::black), QBrush(color));
    item->setZValue(4);
    item->setPos(start.x, start.y);
    m_items[event.enemy] = item;
}


void GameView::loadEnemySprites()
{
    // Per vijandtype de map en het voorvoegsel van de beeldbestanden (assets/enemys/<map>/<Voorvoegsel>-WalkRight01.png, ...).
    // Een nieuw type met sprites toevoegen = hier een regel erbij, de frames in resources.qrc zetten en een schaal in enemyScale().
    struct SpriteSet {
        EnemyType type;
        const char* path;
    };
    const SpriteSet sets[] = {
        {EnemyType::Skeleton, "skeleton/Skeleton"},
        {EnemyType::Goblin,   "goblin/Goblin"},
        {EnemyType::Orc,      "orc/Orc"},
        {EnemyType::DarkMage, "darkmage/DarkMage"},
        {EnemyType::StoneGolem, "golem/Golem"},
    };

    for (const SpriteSet& set : sets) {
        const double scale = enemyScale(set.type);
        const QString base = QString(":/assets/enemys/%1-").arg(set.path);
        UnitFrames frames = loadUnitFrames(base, scale);
        if (set.type == EnemyType::StoneGolem) {
            frames.fps = kGolemFps;
        }
        if (!frames.walkRight.empty()) {
            m_enemyFrames[set.type] = std::move(frames);
        }
    }
}

void GameView::updateEnemyItems(double dt)
{
    const bool paused = m_game.isPaused();
    for (const auto& enemy : m_game.enemies()) {
        const double distance = enemy->distance();
        const Vec2 base = m_game.path().pointAt(distance);
        const Vec2 p = m_game.enemyPosition(*enemy);
        QGraphicsItem* item = m_items.at(enemy.get());
        item->setPos(p.x, p.y);

        const auto found = m_enemyAnims.find(enemy.get());
        if (found == m_enemyAnims.end()) {
            continue;   // een cirkel, geen animatie
        }
        EnemyAnim& anim = found->second;
        if (!paused) {
            if (!enemy->isStunned()) {
                anim.time += dt;   // een verdoofde vijand verroert niet
            }
            updateStars(anim, enemy->isStunned(), dt);
        }
        item->setZValue(4.0 + p.y / 1000.0);   // lager op het scherm staat voor wie erboven staat

        const Vec2 ahead = m_game.path().pointAt(distance + kEnemyLookAhead);
        const double dx = ahead.x - base.x;
        const double dy = ahead.y - base.y;
        if (std::abs(dx) > 0.2) {
            anim.facingLeft = dx < 0.0;
        }

        const UnitFrames& set = *anim.frames;
        const std::vector<QPixmap>* frames = &set.walkRight;
        bool sideView = true;
        if (enemy->isBlocked() && !set.attack.empty()) {
            frames = &set.attack;
        } else if (std::abs(dy) > 1.3 * std::abs(dx)) {
            const std::vector<QPixmap>& vertical = dy > 0.0 ? set.walkDown : set.walkUp;
            if (!vertical.empty()) {
                frames = &vertical;
                sideView = false;
            }
        }
        const int index = static_cast<int>(anim.time * set.fps) % static_cast<int>(frames->size());
        showFrame(anim.sprite, (*frames)[index], sideView && anim.facingLeft);
    }
}

void GameView::updateDyingEnemies(double dt)
{
    if (m_game.isPaused()) {
        return;
    }
    for (auto it = m_dying.begin(); it != m_dying.end();) {
        it->time += dt;
        const std::vector<QPixmap>& frames = it->frames->death;
        const double length = static_cast<double>(frames.size()) / it->frames->fps;
        if (it->time > length + kDeathLinger) {
            delete it->sprite;
            it = m_dying.erase(it);
            continue;
        }
        const int index = std::min(static_cast<int>(it->time * it->frames->fps), static_cast<int>(frames.size()) - 1);
        showFrame(it->sprite, frames[index], it->facingLeft);
        ++it;
    }
}

} // namespace ktd
