#include "ktd/GameView.h"

#include <QDebug>
#include <algorithm>
#include "ktd/Farmers.h"

namespace ktd {

namespace {

constexpr double kFarmerScale = 0.13;       // iets kleiner dan een soldaat (0.14)
constexpr double kFadeTime = 1.0;           // de laatste seconde vervagen de boeren
constexpr int kDoubleClickTime = 300;       // zo lang (ms) wacht de vuurbal op een mogelijke tweede klik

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


bool GameView::castFireball(const QPointF& scenePos)
{
    if (!m_timer.isActive() || !m_game.castFireball({scenePos.x(), scenePos.y()})) {
        return false;
    }
    startFireRain(scenePos);
    return true;
}

} // namespace ktd
