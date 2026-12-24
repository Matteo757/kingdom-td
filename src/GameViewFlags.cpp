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

constexpr double kFlagPoleHeight = 30.0;      // hoogte van de vlagpaal in sceneruimte
constexpr double kFlagBannerWidth = 20.0;
constexpr double kUnitLayer = 4.0;            // zelfde laag als vijanden en soldaten: wie lager staat, staat vooraan
constexpr double kFlagGrabWidth = 22.0;       // zo dicht bij een vlag klikken pakt hem op om te verplaatsen
const QColor kPlacedFlagColor(40, 110, 235);  // blauw: de kleur van jouw kant (het blauwe kasteel)
const QColor kValidFlagColor(60, 200, 80);    // groen: hier mag de vlag staan
const QColor kInvalidFlagColor(230, 40, 40);  // rood: hier niet

} // namespace

GameView::FlagView GameView::makeFlagView(const QColor& color)
{
    FlagView view;

    // De voet van de vlag ligt op (0, 0): de paal gaat omhoog en de wimpel wappert naar rechts.
    QPainterPath banner;
    banner.moveTo(0, -kFlagPoleHeight);
    banner.lineTo(kFlagBannerWidth, -kFlagPoleHeight + 7);
    banner.lineTo(0, -kFlagPoleHeight + 14);
    banner.closeSubpath();

    // Vereiste 41: 41. dynamic memory allocation (new)
    // De vlag moet blijven bestaan nadat deze functie klaar is, tot de barracks verkocht wordt. Een gewone lokale variabele
    // zou meteen verdwijnen, daarom new. De paal, de ring en het kruis krijgen view.root als ouder: die ouder is eigenaar en
    // ruimt ze op. addItem() maakt daarna de scene eigenaar van view.root, dus ook bij het afsluiten lekt er niets.
    view.root = new QGraphicsPathItem(banner);
    view.root->setPen(QPen(Qt::white, 2));

    auto* pole = new QGraphicsLineItem(0, 0, 0, -kFlagPoleHeight, view.root);
    pole->setPen(QPen(QColor(70, 45, 20), 3));

    // Een ring op de grond: de plek waar de soldaten verzamelen, ook goed te zien als de wimpel klein is.
    view.ring = new QGraphicsEllipseItem(-15, -7, 30, 14, view.root);
    view.ring->setZValue(-1);

    // Een rood kruis, alleen zichtbaar bij een ongeldige plek (zie updateFlagGhost).
    QPainterPath cross;
    cross.moveTo(-9, -16);
    cross.lineTo(9, 2);
    cross.moveTo(9, -16);
    cross.lineTo(-9, 2);
    view.cross = new QGraphicsPathItem(cross, view.root);
    view.cross->setPen(QPen(QColor(220, 30, 30), 4, Qt::SolidLine, Qt::RoundCap));
    view.cross->setVisible(false);

    setFlagColor(view, color);
    m_scene->addItem(view.root);
    return view;
}


void GameView::setFlagColor(const FlagView& view, const QColor& color)
{
    view.root->setBrush(color);
    view.ring->setBrush(QColor(color.red(), color.green(), color.blue(), 90));
    view.ring->setPen(QPen(color.lighter(130), 2));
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
    setFlagColor(m_ghostFlag, valid ? kValidFlagColor : kInvalidFlagColor);
    m_ghostFlag.cross->setVisible(!valid);
    m_flagHint->setVisible(!valid);
    m_flagHint->setPos(scenePos.x() + 16.0, scenePos.y() - kFlagPoleHeight - 18.0);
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
