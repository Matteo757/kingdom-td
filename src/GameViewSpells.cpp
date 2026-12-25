#include "ktd/GameView.h"

#include <QBrush>
#include <QDebug>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <algorithm>
#include "ktd/Fireball.h"

namespace ktd {

namespace {

// De spreukenbalk linksonder. De vakken zijn gemeten op Hud-Spells.png (460 px breed) en schalen mee met de balk.
constexpr double kBarWidth = 124.0;
constexpr double kBarMargin = 10.0;
constexpr double kPixel = kBarWidth / 460.0;
constexpr double kSlotLeft[] = {44.0 * kPixel, 276.0 * kPixel};
constexpr double kSlotTop = 42.0 * kPixel;
constexpr double kSlotWidth = 139.0 * kPixel;
constexpr double kSlotHeight = 130.0 * kPixel;
constexpr double kPictureOverlap = 1.0;       // de afbeeldingen lopen een beetje door achter het kader
constexpr double kGlowWidth = 6.0;             // de buitenste helft zit achter het kader
constexpr double kFarmersAimRadius = 22.0;    // ongeveer de plaats die de twee boeren innemen

const QColor kShadeColor(0, 0, 0, 170);
const QColor kGlowColor(255, 235, 120);
const QColor kFireColor(255, 140, 30);
const QColor kValidColor(60, 220, 90);
const QColor kInvalidColor(230, 40, 40);

} // namespace


QGraphicsRectItem* GameView::createSlotBar(double left, std::array<SpellButton, 2>& buttons, const std::array<QString, 2>& pictures,
                                           const std::array<QString, 2>& hints)
{
    const QPixmap frame(":/assets/hud/Hud-Spells.png");
    if (frame.isNull()) {
        qWarning() << "Spreukenbalk niet gevonden";
    }
    const double height = frame.isNull() ? 57.0 : frame.height() * kPixel;
    QGraphicsRectItem* bar = m_scene->addRect(0, 0, kBarWidth, height, Qt::NoPen);   // het onzichtbare vak vangt de klikken op
    bar->setPos(left, m_scene->height() - kBarMargin - height);
    bar->setZValue(30);
    bar->setCursor(Qt::PointingHandCursor);

    // Van achter naar voor: afbeelding, donker deel, de gouden rand van een gekozen vakje en het kader.
    for (std::size_t i = 0; i < buttons.size(); ++i) {
        SpellButton& button = buttons[i];
        button.slot = QRectF(kSlotLeft[i], kSlotTop, kSlotWidth, kSlotHeight);
        const QRectF area = button.slot.adjusted(-kPictureOverlap, -kPictureOverlap, kPictureOverlap, kPictureOverlap);

        const QPixmap picture(pictures[i]);
        if (picture.isNull()) {
            qWarning() << "Afbeelding van de spreuk niet gevonden:" << pictures[i];
        } else {
            auto* item = new QGraphicsPixmapItem(picture, bar);
            item->setTransformationMode(Qt::SmoothTransformation);
            item->setTransform(QTransform::fromScale(area.width() / picture.width(), area.height() / picture.height()));
            item->setPos(area.topLeft());
            item->setToolTip(hints[i]);
            button.picture = item;
        }
        button.shade = new QGraphicsPathItem(bar);
        button.shade->setPen(Qt::NoPen);
        button.shade->setBrush(kShadeColor);

        button.glow = new QGraphicsRectItem(button.slot, bar);
        button.glow->setPen(QPen(kGlowColor, kGlowWidth));
        button.glow->setVisible(false);
    }
    auto* frameItem = new QGraphicsPixmapItem(frame, bar);
    frameItem->setTransformationMode(Qt::SmoothTransformation);
    frameItem->setScale(kPixel);
    frameItem->setShapeMode(QGraphicsPixmapItem::MaskShape);   // door de open vakken heen werkt de tooltip van de afbeelding
    return bar;
}


void GameView::createSpellBar()
{
    m_spellBar = createSlotBar(kBarMargin, m_spellButtons,
                               {":/assets/hud/Hud-SpellFireball.png", ":/assets/hud/Hud-SpellFarmers.png"},
                               {"Vuurbal: klik hier en daarna op de kaart", "Boeren: klik hier en daarna op de weg"});

    m_spellAim = m_scene->addEllipse(0, 0, 0, 0);
    m_spellAim->setZValue(14);
    m_spellAim->setVisible(false);
    updateSpellBar();
}


bool GameView::spellReady(Spells spell) const
{
    return spell == Spells::Fireball ? m_game.fireballReady() : m_game.farmers().ready();
}


// Een gebruikt vakje wordt donker en klaart met de klok mee weer op, tot de spreuk klaar is.
void GameView::showCharge(SpellButton& button, double charge)
{
    const QRectF area = button.slot.adjusted(-kPictureOverlap, -kPictureOverlap, kPictureOverlap, kPictureOverlap);
    const double left = std::clamp(1.0 - charge, 0.0, 1.0);
    QPainterPath shade;
    if (left >= 1.0) {
        shade.addRect(area);
    } else if (left > 0.0) {
        const double reach = area.width() + area.height();   // ruim genoeg om ook de hoeken te bedekken
        QPainterPath sector(area.center());
        sector.arcTo(QRectF(area.center().x() - reach, area.center().y() - reach, 2 * reach, 2 * reach), 90.0, 360.0 * left);
        sector.closeSubpath();
        QPainterPath square;
        square.addRect(area);
        shade = sector.intersected(square);
    }
    button.shade->setPath(shade);
}


void GameView::updateSpellBar()
{
    showCharge(m_spellButtons[0], m_game.fireballCharge());
    showCharge(m_spellButtons[1], m_game.farmers().charge());
    if (m_armedSpell.has_value() && !spellReady(*m_armedSpell)) {
        disarmSpell();   // intussen al op een andere manier gebruikt
    }
}


void GameView::clickSpellBar(const QPointF& scenePos)
{
    const QPointF pos = m_spellBar->mapFromScene(scenePos);
    for (std::size_t i = 0; i < m_spellButtons.size(); ++i) {
        if (!m_spellButtons[i].slot.contains(pos)) {
            continue;
        }
        const Spells spell = static_cast<Spells>(i);
        if (m_armedSpell == spell) {
            disarmSpell();   // nog eens klikken annuleert
        } else if (spellReady(spell)) {
            armSpell(spell);
        }
        return;
    }
}


void GameView::armSpell(Spells spell)
{
    endFlagPlacement();
    selectSmith(false);
    disarmSpell();
    m_armedSpell = spell;
    m_spellButtons[static_cast<std::size_t>(spell)].glow->setVisible(true);
    m_roadHighlight->setVisible(spell == Spells::Farmers);   // boeren mogen alleen op de weg
}


void GameView::disarmSpell()
{
    if (!m_armedSpell.has_value()) {
        return;
    }
    m_spellButtons[static_cast<std::size_t>(*m_armedSpell)].glow->setVisible(false);
    m_armedSpell.reset();
    m_roadHighlight->setVisible(false);
    m_spellAim->setVisible(false);
}


void GameView::updateSpellAim(const QPointF& scenePos)
{
    const bool fireball = m_armedSpell == Spells::Fireball;
    const double radius = fireball ? Fireball::kRadius : kFarmersAimRadius;
    QColor color = kFireColor;
    if (!fireball) {
        color = m_game.canPlaceFarmers({scenePos.x(), scenePos.y()}) ? kValidColor : kInvalidColor;
    }
    m_spellAim->setRect(scenePos.x() - radius, scenePos.y() - radius, 2 * radius, 2 * radius);
    m_spellAim->setPen(QPen(color, 2));
    color.setAlpha(60);
    m_spellAim->setBrush(color);
    m_spellAim->setVisible(!m_spellBar->contains(m_spellBar->mapFromScene(scenePos)));
}


void GameView::useArmedSpell(const QPointF& scenePos)
{
    const bool used = *m_armedSpell == Spells::Fireball ? castFireball(scenePos)
                                                        : m_game.placeFarmers({scenePos.x(), scenePos.y()});
    if (used) {
        disarmSpell();
    } else {
        flashInvalidFlag(scenePos);   // boeren naast de weg: er gaat niets verloren en je kunt het opnieuw proberen
    }
}

} // namespace ktd
