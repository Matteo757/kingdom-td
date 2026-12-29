#include "ktd/GameView.h"

#include <QBrush>
#include <QPainterPath>
#include <QPen>
#include <QSettings>
#include <algorithm>
#include <cmath>
#include <iterator>
#include "ktd/GameFont.h"
#include "ktd/Smith.h"

namespace ktd {

// Tips voor nieuwe spelers. Er staat er telkens één bovenaan, met een gele cirkel rond wat ze uitlegt. Doet de speler wat er
// staat of klikt hij op de tip, dan komt de volgende. Hoe ver hij is, wordt bewaard: wie een tip gezien heeft, krijgt ze niet
// opnieuw, ook niet na een herstart van het programma. De toets H begint opnieuw.

namespace {

// In deze volgorde krijgt de speler ze te zien.
enum Tip { TipBuild, TipWave, TipFarmers, TipBuySmith, TipMoveSmith, TipCount };

constexpr double kTipTop = 12.0;
constexpr double kTipLeft = 318.0;           // tussen de statusbalk ...
constexpr double kTipRight = 954.0;          // ... en de pauzeknop
constexpr double kPadding = 9.0;
constexpr double kCloseSize = 9.0;
constexpr double kTipLayer = 31.0;           // boven de balken, onder de menu's
constexpr double kRingSpeed = 4.0;           // hoe snel de cirkel pulseert (radialen per seconde)

const QColor kTipColor(255, 235, 200);
const QColor kFooterColor(220, 175, 95);

QString tipText(int tip)
{
    const QString texts[] = {
        "Klik op een bordje om een toren te bouwen.\nKlik later op die toren om hem te upgraden.",
        "Klik op de schedel om de eerste wave te starten.\nWijs hem aan en je ziet welke vijanden eraan komen.",
        "Boeren zijn gratis: klik op dit vakje en daarna op de weg.\nZe houden de vijanden een tijdje tegen.",
        QString("De Smid koop je voor %1 goud: klik op zijn portret.\nHij vecht mee, en torens in zijn buurt schieten sneller.").arg(Smith::kPrice),
        "Klik op de Smid en daarna op de weg om hem te verplaatsen.\nMet het vakje van de hamer verdooft hij vijanden rond hem.",
    };
    static_assert(std::size(texts) == TipCount);
    return texts[tip];
}

QSettings tipSettings()
{
    return QSettings("Kingdom Defense", "Kingdom Defense");
}

const QString kTipKey = "tips/next";

} // namespace


void GameView::startTips()
{
    showTip(tipSettings().value(kTipKey, 0).toInt());
}


void GameView::showTip(int tip)
{
    hideTip();
    m_tip = std::clamp(tip, 0, static_cast<int>(TipCount));
    tipSettings().setValue(kTipKey, m_tip);
    if (m_tip == TipCount) {
        return;
    }

    m_tipBox = m_scene->addRect(0, 0, 0, 0, QPen(QColor(200, 150, 50), 1.5), QBrush(QColor(45, 26, 15, 235)));
    m_tipBox->setZValue(kTipLayer);
    m_tipBox->setCursor(Qt::PointingHandCursor);
    auto* text = new QGraphicsSimpleTextItem(tipText(m_tip), m_tipBox);
    text->setFont(gameFont(13));
    text->setBrush(kTipColor);
    text->setPos(kPadding, kPadding / 2);
    const QRectF textRect = text->mapRectToParent(text->boundingRect());
    auto* footer = new QGraphicsSimpleTextItem(
        QString("Tip %1 van %2. Klik hier voor %3").arg(m_tip + 1).arg(int(TipCount))
            .arg(m_tip + 1 < TipCount ? "de volgende, of op het kruisje om te stoppen." : "het einde van de tips."), m_tipBox);
    footer->setFont(gameFont(10));
    footer->setBrush(kFooterColor);
    footer->setPos(kPadding, textRect.bottom() + 1);
    const QRectF footerRect = footer->mapRectToParent(footer->boundingRect());

    const double width = std::max(textRect.right(), footerRect.right()) + 2 * kPadding + kCloseSize;
    m_tipBox->setRect(0, 0, width, footerRect.bottom() + kPadding / 2);
    m_tipBox->setPos((kTipLeft + kTipRight - width) / 2, kTipTop);

    m_tipClose = QRectF(width - kPadding - kCloseSize, kPadding, kCloseSize, kCloseSize);
    QPainterPath cross(m_tipClose.topLeft());
    cross.lineTo(m_tipClose.bottomRight());
    cross.moveTo(m_tipClose.topRight());
    cross.lineTo(m_tipClose.bottomLeft());
    (new QGraphicsPathItem(cross, m_tipBox))->setPen(QPen(kTipColor, 2.0, Qt::SolidLine, Qt::RoundCap));

    // Een donkere cirkel met een gele erop: zo valt hij ook op de lichte weg op.
    m_tipRing = m_scene->addEllipse(0, 0, 0, 0, QPen(QColor(60, 30, 10), 6.0));
    m_tipRing->setZValue(kTipLayer);
    m_tipRingLight = new QGraphicsEllipseItem(m_tipRing);
    m_tipRingLight->setPen(QPen(QColor(255, 225, 90), 3.0));
    m_tipTime = 0.0;
    updateTips(0.0);
}


void GameView::hideTip()
{
    delete m_tipBox;
    delete m_tipRing;
    m_tipBox = nullptr;
    m_tipRing = nullptr;
    m_tipRingLight = nullptr;
}


// Waar de cirkel moet staan. Leeg als er nu niets aan te wijzen is.
QRectF GameView::tipTarget() const
{
    const auto around = [](const QPointF& center, double radius) {
        return QRectF(center.x() - radius, center.y() - radius, 2 * radius, 2 * radius);
    };
    const auto barButton = [&](const QGraphicsRectItem* bar, const SpellButton& button) {
        return bar == nullptr ? QRectF() : around(bar->mapToScene(button.slot.center()), 27.0);
    };
    switch (m_tip) {
    case TipBuild:
        for (const BuildSlot& slot : m_game.buildSlots()) {
            if (slot.tower == nullptr) {
                return around({slot.position.x, slot.position.y}, 36.0);
            }
        }
        return {};
    case TipWave:
        return m_waveButton->isVisible() ? around(m_waveButton->pos(), 26.0) : QRectF();
    case TipFarmers:
        return barButton(m_spellBar, m_spellButtons[1]);
    case TipBuySmith:
        return barButton(m_smithBar, m_smithButtons[0]);
    case TipMoveSmith:
        if (m_game.smith() != nullptr && m_game.smith()->body().alive()) {
            return around({m_game.smith()->position().x, m_game.smith()->position().y - 16.0}, 28.0);
        }
        return {};
    default:
        return {};
    }
}


void GameView::updateTips(double dt)
{
    if (m_tipBox == nullptr || m_game.isPaused()) {
        return;
    }
    const bool done = (m_tip == TipBuild && !m_game.towers().empty())
        || (m_tip == TipWave && !m_game.waves().firstWavePending())
        || (m_tip == TipFarmers && m_game.farmers().active())
        || (m_tip == TipBuySmith && m_game.smith() != nullptr)
        || (m_tip == TipMoveSmith && m_smithSent);
    if (done) {
        showTip(m_tip + 1);
        return;
    }
    const QRectF target = tipTarget();
    m_tipRing->setVisible(!target.isEmpty());
    m_tipTime += dt;
    const double grow = 2.0 * std::sin(kRingSpeed * m_tipTime);
    m_tipRing->setRect(target.adjusted(-grow, -grow, grow, grow));
    m_tipRingLight->setRect(m_tipRing->rect());
}


bool GameView::clickTip(const QPointF& scenePos)
{
    if (m_tipBox == nullptr || !m_tipBox->contains(m_tipBox->mapFromScene(scenePos))) {
        return false;
    }
    const QRectF close = m_tipClose.adjusted(-kPadding, -kPadding, kPadding, kPadding);   // ook net naast het kruisje is goed
    showTip(close.contains(m_tipBox->mapFromScene(scenePos)) ? static_cast<int>(TipCount) : m_tip + 1);
    return true;
}

} // namespace ktd
