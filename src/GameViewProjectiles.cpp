#include "ktd/GameView.h"

#include <QAction>
#include <QCursor>
#include <QDebug>
#include <utility>
#include <QFont>
#include <QGraphicsLineItem>
#include <QGraphicsPixmapItem>
#include <QGraphicsTextItem>
#include <QMenu>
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

// Hoe de sprite van een kogel getekend wordt. De sprites wijzen naar rechts; de kop (waar de kogel raakt) zit
// rechts. 'headInset' = pixels van de rechterrand tot het zwaartepunt van de kop (bij een pijl de punt, bij een bol
// het midden). Snelheid en boog staan niet hier maar in flightProfile() (Projectile.h), zodat de schade valt op het
// moment dat de sprite inslaat.
struct ProjectileStyle {
    int kind;                // index in m_projectileSprites
    const char* name;
    double scale;            // sprites zijn groot (ca. 200 px), de scene is 1024 px breed
    double headInset;
};

bool projectileStyle(TowerType type, ProjectileStyle& out)
{
    switch (type) {
    case TowerType::Archer:    out = {0, "Arrow",      0.10, 0.0};  return true;
    case TowerType::Mage:      out = {1, "MageBall",   0.15, 65.0}; return true;
    case TowerType::Cannon:    out = {2, "Cannonball", 0.20, 57.0}; return true;
    case TowerType::Artillery: out = {3, "Rocket",     0.17, 0.0};  return true;
    case TowerType::Barracks:  return false;   // soldaten vechten zelf, er is geen kogel
    }
    return false;
}

} // namespace


void GameView::loadProjectileSprites()
{
    for (TowerType type : kBuildableTowers) {
        ProjectileStyle style;
        if (!projectileStyle(type, style)) {
            continue;
        }
        for (int stage = 0; stage < 3; ++stage) {
            m_projectileSprites[style.kind][stage] = QPixmap(QString(":/assets/projectiles/%1%2.png").arg(style.name).arg(stage + 1));
        }
    }
}

void GameView::syncProjectiles()
{
    std::unordered_set<std::uint64_t> alive;
    for (const Projectile& projectile : m_game.projectiles()) {
        alive.insert(projectile.id());

        auto it = m_projectileItems.find(projectile.id());
        if (it == m_projectileItems.end()) {
            QGraphicsItem* item = nullptr;
            ProjectileStyle style;
            if (projectileStyle(projectile.source(), style)) {
                const QPixmap& pixmap = m_projectileSprites[style.kind][projectile.level() - 1];
                if (!pixmap.isNull()) {
                    auto* sprite = m_scene->addPixmap(pixmap);
                    sprite->setTransformationMode(Qt::SmoothTransformation);
                    // Het item draait en schaalt rond zijn positie; die ligt op de kop van de kogel.
                    sprite->setOffset(-(pixmap.width() - style.headInset), -pixmap.height() / 2.0);
                    sprite->setScale(style.scale);
                    item = sprite;
                }
            }
            if (item == nullptr) {
                // Sprite ontbreekt: val terug op een stip zodat de kogel zichtbaar blijft.
                item = m_scene->addEllipse(-4, -4, 8, 8, QPen(Qt::black, 1), QBrush(Qt::white));
            }
            item->setZValue(10);
            it = m_projectileItems.emplace(projectile.id(), ProjectileView{item, projectile.source(), {}}).first;
            if (projectile.source() == TowerType::Mage) {
                it->second.offset = crystalOffset(projectile);
            }
        }
        // Een magiebol begint in het kristal; onderweg verdwijnt dat verschil, zodat hij precies op zijn doel landt.
        it->second.item->setPos(QPointF(projectile.position().x, projectile.position().y)
                                + it->second.offset * (1.0 - projectile.progress()));
        it->second.item->setRotation(projectile.angleDegrees());
    }

    for (auto it = m_projectileItems.begin(); it != m_projectileItems.end();) {
        if (alive.count(it->first) == 0) {
            showHit(it->second.source, it->second.item->pos());   // een kogel verdwijnt alleen als hij landt
            delete it->second.item;
            it = m_projectileItems.erase(it);
        } else {
            ++it;
        }
    }
}

} // namespace ktd
