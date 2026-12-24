#include "ktd/GameView.h"

#include <QBrush>
#include <QDebug>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <algorithm>
#include "ktd/Farmers.h"

namespace ktd {

namespace {

constexpr double kFarmerScale = 0.13;       // iets kleiner dan een soldaat (0.14)
constexpr double kFadeTime = 1.0;           // de laatste seconde vervagen de boeren
constexpr int kDoubleClickTime = 300;       // zo lang (ms) wacht de vuurbal op een mogelijke tweede klik

// Het ronde icoon links van de pauzeknop.
constexpr double kIconSize = 42.0;
constexpr double kIconRight = 74.0;         // van de rechterrand van de kaart tot de rechterkant van het icoon
constexpr double kIconTop = 11.0;
constexpr double kPortraitHeight = 30.0;
constexpr double kRingWidth = 3.5;
constexpr double kWaitingOpacity = 0.35;    // de boer is vaag zolang hij niet klaarstaat
const QColor kReadyColor(255, 205, 70);     // volle ring: klaar
const QColor kActiveColor(90, 200, 80);     // loopt leeg zolang ze op de weg staan
const QColor kWaitingColor(170, 160, 145);  // loopt vol tijdens het wachten

} // namespace


void GameView::loadFarmerSprites()
{
    m_farmerFrames = loadUnitFrames(":/assets/farmers/Farmer-", kFarmerScale);
    const UnitFrames& f = m_farmerFrames;
    m_farmerFramesReady = !f.walkRight.empty() && !f.walkDown.empty() && !f.walkUp.empty() && !f.attack.empty() && !f.death.empty();
    if (!m_farmerFramesReady) {
        qWarning() << "Sprites van de boeren niet gevonden: de boeren zijn onzichtbaar";
    }
}


void GameView::updateFarmers(double dt)
{
    if (m_game.isPaused() || !m_farmerFramesReady) {
        return;
    }
    const Farmers& farmers = m_game.farmers();
    const std::vector<Soldier>& members = farmers.members();
    for (std::size_t i = 0; i < members.size(); ++i) {
        SoldierAnim& anim = m_farmerAnims[i];
        if (anim.sprite == nullptr) {
            createSoldierSprite(anim, m_farmerFrames, members[i].distance());
        }
        if (!members[i].alive()) {
            showDyingSoldier(anim, dt);
        } else if (farmers.active()) {
            if (!anim.sprite->isVisible()) {
                anim.distance = members[i].distance();   // net opnieuw geplaatst: hij is er niet naartoe gelopen
            }
            showLivingSoldier(anim, members[i], farmers.positionOf(i), dt);
            anim.sprite->setOpacity(std::min(1.0, farmers.timeLeft() / kFadeTime));
        } else {
            anim.sprite->setVisible(false);              // hun tijd is om
        }
    }
}


void GameView::createFarmerIcon()
{
    const double radius = kIconSize / 2;
    m_farmerIcon = m_scene->addEllipse(-radius, -radius, kIconSize, kIconSize, QPen(QColor(60, 45, 35), 2), QBrush(QColor(74, 46, 28)));
    m_farmerIcon->setPos(m_scene->width() - kIconRight - radius, kIconTop + radius);
    m_farmerIcon->setZValue(30);
    m_farmerIcon->setToolTip("Boeren: dubbel rechtsklikken op de weg");

    const QPixmap picture(":/assets/farmers/Farmer-Icon.png");
    if (picture.isNull()) {
        qWarning() << "Icoon van de boeren niet gevonden";
    }
    m_farmerPortrait = new QGraphicsPixmapItem(picture, m_farmerIcon);
    m_farmerPortrait->setTransformationMode(Qt::SmoothTransformation);
    m_farmerPortrait->setOffset(-picture.width() / 2.0, -picture.height() / 2.0);
    m_farmerPortrait->setScale(kPortraitHeight / std::max(picture.height(), 1));
    m_farmerRing = new QGraphicsPathItem(m_farmerIcon);
    updateFarmerIcon();
}


void GameView::updateFarmerIcon()
{
    const Farmers& farmers = m_game.farmers();
    double filled = 1.0;
    QColor color = kReadyColor;
    if (farmers.active()) {
        filled = farmers.timeLeft() / Farmers::kActiveTime;
        color = kActiveColor;
    } else if (!farmers.ready()) {
        filled = 1.0 - farmers.cooldownRemaining() / Farmers::kCooldown;
        color = kWaitingColor;
    }
    const double radius = (kIconSize - kRingWidth) / 2 - 1.0;
    const QRectF circle(-radius, -radius, 2 * radius, 2 * radius);
    QPainterPath ring;
    ring.arcMoveTo(circle, 90.0);
    ring.arcTo(circle, 90.0, -360.0 * filled);   // vanaf bovenaan, met de klok mee
    m_farmerRing->setPath(ring);
    m_farmerRing->setPen(QPen(color, kRingWidth, Qt::SolidLine, Qt::FlatCap));
    m_farmerPortrait->setOpacity(farmers.ready() ? 1.0 : kWaitingOpacity);
}


void GameView::rightClick(const QPointF& scenePos)
{
    m_farmerClick = m_game.canPlaceFarmers({scenePos.x(), scenePos.y()});
    if (m_farmerClick) {
        m_fireballTarget = scenePos;
        m_fireballDelay.start(kDoubleClickTime);   // komt er een tweede klik, dan worden het boeren
    } else {
        castFireball(scenePos);
    }
}


void GameView::castFireball(const QPointF& scenePos)
{
    if (m_timer.isActive() && m_game.castFireball({scenePos.x(), scenePos.y()})) {
        showFireball(scenePos);
    }
}

} // namespace ktd
