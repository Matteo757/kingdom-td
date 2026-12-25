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

constexpr double kFlagHeight = 40.0;          // hoogte van de hele vlag in sceneruimte
constexpr double kFootDrop = 4.0;             // de stenen rond de paal steken een beetje onder het midden van de ring uit
constexpr double kFlagFps = 6.0;              // snelheid van het wapperen
constexpr double kRingOpacity = 0.5;          // de ring onder een geplaatste vlag is zacht
constexpr double kUnitLayer = 4.0;            // zelfde laag als vijanden en soldaten: wie lager staat, staat vooraan
const QColor kPlacedFlagColor(40, 110, 235);  // blauw: de kleur van jouw kant (het blauwe kasteel)
const QColor kValidFlagColor(60, 200, 80);    // groen: hier mag de vlag staan
const QColor kInvalidFlagColor(230, 40, 40);  // rood: hier niet

// Geeft het blauwe doek een andere kleur; de paal, de stenen en het schild blijven zoals ze zijn.
QPixmap recolorCloth(const QPixmap& frame, const QColor& color)
{
    QImage image = frame.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            QColor pixel = image.pixelColor(x, y);
            if (pixel.alpha() > 0 && pixel.blue() > pixel.red() + 40) {
                pixel.setHsv(color.hue(), pixel.saturation(), pixel.value(), pixel.alpha());
                image.setPixelColor(x, y, pixel);
            }
        }
    }
    return QPixmap::fromImage(image);
}

} // namespace

void GameView::loadFlagSprites()
{
    // De beelden zijn 161 px hoog, met de paal in het midden.
    m_flagFrames.placed = loadFrames(":/assets/flags/Flag-Wave", kFlagHeight / 161.0);
    if (m_flagFrames.placed.empty()) {
        qWarning() << "Sprites van de vlag niet gevonden: alleen de ring op de grond is te zien";
    }
    for (const QPixmap& frame : m_flagFrames.placed) {
        m_flagFrames.valid.push_back(recolorCloth(frame, kValidFlagColor));
        m_flagFrames.invalid.push_back(recolorCloth(frame, kInvalidFlagColor));
    }
}


// Laat de vlaggen wapperen: die van elke Barracks en de vlag die de muis volgt.
void GameView::updateFlags(double dt)
{
    if (m_flagFrames.placed.empty() || m_game.isPaused()) {
        return;
    }
    m_flagTime += dt;
    const std::size_t index = static_cast<std::size_t>(m_flagTime * kFlagFps) % m_flagFrames.placed.size();
    for (const SlotView& view : m_slotViews) {
        if (view.flag.root != nullptr) {
            showFrame(view.flag.sprite, m_flagFrames.placed[index], false);
        }
    }
    const bool valid = !m_ghostFlag.cross->isVisible();
    showFrame(m_ghostFlag.sprite, valid ? m_flagFrames.valid[index] : m_flagFrames.invalid[index], false);
}


GameView::FlagView GameView::makeFlagView(const QColor& color)
{
    FlagView view;

    // Vereiste 41: 41. dynamic memory allocation (new)
    // De vlag moet blijven bestaan nadat deze functie klaar is, tot de barracks verkocht wordt. Een gewone lokale variabele
    // zou meteen verdwijnen, daarom new. De wapperende vlag en het kruis krijgen view.root als ouder: die ouder is eigenaar en
    // ruimt ze op. addItem() maakt daarna de scene eigenaar van view.root, dus ook bij het afsluiten lekt er niets.
    // De root is een ring op de grond: de plek waar de soldaten verzamelen. De voet van de paal staat in het midden ervan.
    view.root = new QGraphicsEllipseItem(-15, -7, 30, 14);

    view.sprite = new QGraphicsPixmapItem(view.root);
    prepareSprite(view.sprite);
    view.sprite->setPos(0, kFootDrop);

    // Een rood kruis, alleen zichtbaar bij een ongeldige plek (zie updateFlagGhost).
    QPainterPath cross;
    cross.moveTo(-9, -16);
    cross.lineTo(9, 2);
    cross.moveTo(9, -16);
    cross.lineTo(-9, 2);
    view.cross = new QGraphicsPathItem(cross, view.root);
    view.cross->setPen(QPen(QColor(220, 30, 30), 4, Qt::SolidLine, Qt::RoundCap));
    view.cross->setVisible(false);

    setFlagColor(view, color, kRingOpacity);
    m_scene->addItem(view.root);
    return view;
}


void GameView::setFlagColor(const FlagView& view, const QColor& color, double opacity)
{
    QColor fill = color;
    fill.setAlphaF(0.35 * opacity);
    QColor edge = color.lighter(130);
    edge.setAlphaF(opacity);
    view.root->setBrush(fill);
    view.root->setPen(QPen(edge, 1.5));
}


void GameView::createFlagGhost()
{
    m_ghostFlag = makeFlagView(kValidFlagColor);
    m_ghostFlag.root->setZValue(12);
    m_ghostFlag.root->setOpacity(0.85);
    m_ghostFlag.root->setVisible(false);

    // De uitleg bij een ongeldige plek staat op een donkere achtergrond, zodat hij op elke kaart leesbaar blijft.
    m_flagHint = m_scene->addRect(0, 0, 10, 10, QPen(Qt::NoPen), QBrush(QColor(0, 0, 0, 190)));
    m_flagHint->setZValue(13);
    m_flagHintText = new QGraphicsSimpleTextItem("Alleen op de weg!", m_flagHint);
    m_flagHintText->setFont(QFont("Arial", 10, QFont::Bold));
    m_flagHintText->setBrush(QColor(255, 120, 120));
    const QRectF text = m_flagHintText->boundingRect();
    m_flagHintText->setPos(5, 3);
    m_flagHint->setRect(0, 0, text.width() + 10, text.height() + 6);
    m_flagHint->setVisible(false);
}


void GameView::showFlag(std::size_t index)
{
    const std::optional<Vec2> position = m_game.flagPosition(index);
    if (!position.has_value()) {
        return;
    }
    m_slotViews[index].flag = makeFlagView(kPlacedFlagColor);
    m_slotViews[index].flag.root->setPos(position->x, position->y);
    m_slotViews[index].flag.root->setZValue(kUnitLayer + position->y / 1000.0);
}


void GameView::beginFlagPlacement(std::size_t slot)
{
    m_flagSlot = slot;
    m_ranges.select(slot);   // het bereik van de Barracks blijft zichtbaar tijdens het plaatsen
    applyRangeDisplay();
    m_roadHighlight->setVisible(true);
    m_ghostFlag.root->setVisible(true);
    updateFlagGhost(mapToScene(mapFromGlobal(QCursor::pos())));
}


void GameView::endFlagPlacement()
{
    if (!m_flagSlot.has_value()) {
        return;
    }
    m_flagSlot.reset();
    m_roadHighlight->setVisible(false);
    m_ghostFlag.root->setVisible(false);
    m_flagHint->setVisible(false);
    viewport()->unsetCursor();
}


void GameView::updateFlagGhost(const QPointF& scenePos)
{
    // Game beslist of de plek geldig is (weg, binnen de kaart, niet op een bouwplek, binnen het bereik van de
    // Barracks); de view toont alleen het antwoord.
    const bool valid = m_game.canPlaceFlag(*m_flagSlot, {scenePos.x(), scenePos.y()});
    m_ghostFlag.root->setPos(scenePos);
    setFlagColor(m_ghostFlag, valid ? kValidFlagColor : kInvalidFlagColor, 1.0);
    m_ghostFlag.cross->setVisible(!valid);
    m_flagHint->setVisible(!valid);
    m_flagHint->setPos(scenePos.x() + 16.0, scenePos.y() - kFlagHeight - 18.0);
    viewport()->setCursor(valid ? Qt::CrossCursor : Qt::ForbiddenCursor);
    m_scene->setBackgroundBrush(QColor(90, 140, 70));   // wordt:
    m_scene->setBackgroundBrush(Qt::black);
}


void GameView::placeFlagAt(const QPointF& scenePos)
{
    if (!m_flagSlot.has_value()) {
        return;
    }
    const std::size_t slot = *m_flagSlot;
    if (!m_game.placeFlag(slot, {scenePos.x(), scenePos.y()})) {
        flashInvalidFlag(scenePos);   // niet geldig: er verandert niets en de speler kan het opnieuw proberen
        return;
    }
    m_slotViews[slot].flag.root->setPos(scenePos);
    m_slotViews[slot].flag.root->setZValue(kUnitLayer + scenePos.y() / 1000.0);
    endFlagPlacement();
}


void GameView::flashInvalidFlag(const QPointF& scenePos)
{
    QGraphicsEllipseItem* flash = m_scene->addEllipse(scenePos.x() - 18, scenePos.y() - 18, 36, 36,
                                                      QPen(QColor(230, 40, 40), 3), QBrush(QColor(230, 40, 40, 90)));
    flash->setZValue(14);
    QTimer::singleShot(250, this, [flash]() { delete flash; });
}

} // namespace ktd
