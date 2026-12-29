#include "ktd/GameView.h"

#include <QBrush>
#include <QDebug>
#include <QPen>
#include <QPixmap>
#include <algorithm>
#include "ktd/GameFont.h"

namespace ktd {

// De grote levensbalk bovenaan, zolang de eindbaas op de kaart staat.

namespace {

constexpr double kBarLeft = 472.0;
constexpr double kBarTop = 6.0;
constexpr double kBarWidth = 340.0;          // van het hele kader, met het portret links
constexpr double kTipGap = 6.0;
constexpr double kBarLayer = 30.0;           // zoals de statusbalk

// De opening in het kader waar de levens in passen. Het kader ligt erop en dekt de randen af.
const QRectF kOpening(69.0, 24.0, 261.0, 25.0);

const QColor kEmptyColor(58, 30, 20);
const QColor kHealthColor(205, 45, 35);
const QColor kNameColor(255, 240, 205);

} // namespace


void GameView::createBossBar()
{
    // Van onder naar boven: de lege balk, de levens, het kader met het portret en de naam.
    m_bossBar = m_scene->addRect(kOpening, Qt::NoPen, kEmptyColor);
    m_bossBar->setZValue(kBarLayer);
    m_bossBar->setVisible(false);
    m_bossHealth = new QGraphicsRectItem(m_bossBar);
    m_bossHealth->setPen(Qt::NoPen);
    m_bossHealth->setBrush(kHealthColor);

    const QPixmap frame(":/assets/hud/Hud-Boss.png");
    if (frame.isNull()) {
        qWarning() << "Kader van de eindbaas niet gevonden";
    } else {
        auto* image = new QGraphicsPixmapItem(frame, m_bossBar);
        image->setTransformationMode(Qt::SmoothTransformation);
        image->setScale(kBarWidth / frame.width());
    }

    auto* name = new QGraphicsSimpleTextItem("Stenen golem", m_bossBar);
    name->setFont(gameFont(14));
    name->setBrush(kNameColor);
    centerText(name, kOpening.center());
}


void GameView::updateBossBar()
{
    const auto& enemies = m_game.enemies();
    const auto boss = std::find_if(enemies.begin(), enemies.end(), [](const std::unique_ptr<Enemy>& enemy) { return enemy->isBoss(); });
    m_bossBar->setVisible(boss != enemies.end());
    if (boss == enemies.end()) {
        return;
    }
    // Staat er nog een tip, dan komt de balk eronder.
    const double top = m_tipBox == nullptr ? kBarTop : m_tipBox->sceneBoundingRect().bottom() + kTipGap;
    m_bossBar->setPos(kBarLeft, top);
    const double part = (*boss)->health() / (*boss)->maxHealth();
    m_bossHealth->setRect(kOpening.x(), kOpening.y(), kOpening.width() * part, kOpening.height());
}

} // namespace ktd
