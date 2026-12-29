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

constexpr double kSlotRadius = 22.0;
// Nodig voor het herkennen van een klik op een bestaande vlag in mousePressEvent().
// De paal staat links in dit vak en het doek wappert naar rechts (kFlagHeight in GameViewFlags.cpp is de hoogte van de vlag).
const QRectF kFlagGrabArea(-12.0, -40.0, 44.0, 50.0);

constexpr double kBuildPlaceWidth = 82.0;   // breedte van een lege bouwplek op de kaart
constexpr double kBuildPlaceDrop = 21.0;    // hoeveel px de onderkant onder het midden van de bouwplek ligt (groter = lager)

// Op de kaart van level 3 zijn de bouwplekken nog in de afbeelding zelf getekend. Komt er een schone kaart, geef dan
// altijd false terug.
bool placesPaintedOnMap(int level)
{
    return level == 3;
}

} // namespace


GameView::GameView(Game game, int level, QWidget* parent)
    : QGraphicsView(parent)
    , m_game(std::move(game))
    , m_scene(new QGraphicsScene(this))
{
    m_scene->setSceneRect(0, 0, 1024, 576);
    m_scene->setBackgroundBrush(QColor(90, 140, 70));
    setScene(m_scene);
    setFrameShape(QFrame::NoFrame);   // geen dunne rand rond het speelveld
    setRenderHint(QPainter::Antialiasing);
    setRenderHint(QPainter::SmoothPixmapTransform);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    drawMap(level);
    drawPath();
    drawSlots(level);
    loadProjectileSprites();
    loadEnemySprites();
    loadSoldierSprites();
    loadFlagSprites();
    loadFarmerSprites();
    loadShooterSprites();
    loadEffectSprites();
    loadFireRainSprites();
    createWaveButton();
    createPauseButton();
    createPlacementRange();
    createBuildMenu();
    createTowerMenu();
    createFlagGhost();
    createHud();
    updateHud();
    createSpellBar();
    createSmith();
    createBossBar();
    startTips();
    setMouseTracking(true);              // de vlag moet meebewegen zonder dat er een knop ingedrukt is
    viewport()->setMouseTracking(true);

    // Vereiste 28: 28. useful usage of "this" (if the code does not work without it)
    // this is het GameView-object dat nu gemaakt wordt. connect() moet weten op welk object tick() uitgevoerd wordt als de
    // timer afloopt: &GameView::tick zegt alleen welke functie, niet van welk venster. Zonder this compileert de regel niet
    // en zou het spel stilstaan, want tick() laat elke 16 ms alles bewegen.
    connect(&m_timer, &QTimer::timeout, this, &GameView::tick);
    // Vereiste 52: 52. useful usage of signals/slots
    // Het spel loopt door terwijl een bouwmenu openstaat, dus het goud kan intussen veranderen (vijand gedood, bonus). Dan
    // wordt het signal goldChanged verstuurd en past de slot refreshOpenMenu() de knoppen aan: een toren die net betaalbaar
    // wordt, is meteen aanklikbaar. De code die het goud wijzigt, hoeft zo niets van het menu te weten.
    // De regel hierboven gebruikt hetzelfde systeem: het signal timeout van QTimer start de slot tick().
    connect(this, &GameView::goldChanged, this, &GameView::refreshOpenMenu);
    m_fireballDelay.setSingleShot(true);
    connect(&m_fireballDelay, &QTimer::timeout, this, [this]() { castFireball(m_fireballTarget); });
    m_timer.start(16);
    m_clock.start();
}


int GameView::totalWaves() const
{
    return static_cast<int>(m_game.waves().waveCount());
}


void GameView::resizeEvent(QResizeEvent* event)
{
    QGraphicsView::resizeEvent(event);
    fitInView(m_scene->sceneRect(), Qt::KeepAspectRatio);
}


void GameView::mousePressEvent(QMouseEvent* event)
{
    if (!m_timer.isActive()) {
        QGraphicsView::mousePressEvent(event);
        return;
    }

    const QPointF scenePos = mapToScene(event->position().toPoint());
    m_farmerClick = false;

    if (m_buildSlot.has_value() && clickBuildMenu(scenePos, event->button())) {
        return;
    }
    if (m_towerMenuSlot.has_value() && clickTowerMenu(scenePos, event->button())) {
        return;
    }
    if (event->button() == Qt::LeftButton && m_pauseButton->contains(m_pauseButton->mapFromScene(scenePos))) {
        togglePause();
        return;
    }
    if (m_game.isPaused()) {
        return;   // het pauzemenu staat open: eerst hervatten, dan pas weer bouwen of vuurballen gooien
    }

    if (event->button() == Qt::LeftButton && clickTip(scenePos)) {
        return;
    }
    // De balk vangt elke klik op, zodat er nooit iets op de kaart eronder gebeurt.
    if (m_spellBar->contains(m_spellBar->mapFromScene(scenePos))) {
        if (event->button() == Qt::LeftButton) {
            clickSpellBar(scenePos);
        }
        return;
    }
    if (m_smithBar != nullptr && m_smithBar->contains(m_smithBar->mapFromScene(scenePos))) {
        if (event->button() == Qt::LeftButton) {
            clickSmith(scenePos);
        }
        return;
    }
    // Er is een spreuk gekozen: links gebruikt hem, rechts annuleert. Een bouwplek of toren gaat dan niet open.
    if (m_armedSpell.has_value()) {
        if (event->button() == Qt::LeftButton) {
            useArmedSpell(scenePos);
        } else if (event->button() == Qt::RightButton) {
            disarmSpell();
        }
        return;
    }

    // Tijdens het plaatsen van een vlag: links plaatst, rechts annuleert, al het andere wordt genegeerd.
    if (m_flagSlot.has_value()) {
        if (event->button() == Qt::LeftButton) {
            placeFlagAt(scenePos);
        } else if (event->button() == Qt::RightButton) {
            endFlagPlacement();
        }
        return;
    }

    if (event->button() == Qt::RightButton) {
        if (m_smithSelected) {
            selectSmith(false);   // rechts annuleert
        } else {
            rightClick(scenePos);
        }
        return;
    }

    if (event->button() == Qt::LeftButton) {
        if (m_waveButton != nullptr && m_waveButton->isVisible()
            && m_waveButton->contains(m_waveButton->mapFromScene(scenePos))) {
            startNextWave();
            return;
        }
        if (clickSmith(scenePos)) {
            return;
        }
        // Op een bestaande vlag klikken pakt hem op, zodat hij verplaatst kan worden.
        for (std::size_t i = 0; i < m_slotViews.size(); ++i) {
            const FlagView& flag = m_slotViews[i].flag;
            if (flag.root == nullptr) {
                continue;
            }
            if (kFlagGrabArea.contains(scenePos - flag.root->pos())) {
                beginFlagPlacement(i);
                return;
            }
        }
        const std::optional<std::size_t> hit = slotAt(scenePos);
        if (hit.has_value()) {
            if (m_game.buildSlots()[*hit].tower == nullptr) {
                openBuildMenu(*hit);
            } else {
                openTowerMenu(*hit);
            }
            return;
        }
        // Een klik op een lege plek deselecteert: de bereikzone van de toren verdwijnt weer.
        m_ranges.clearSelection();
        applyRangeDisplay();
    }
    QGraphicsView::mousePressEvent(event);
}


// Bij twee snelle klikken stuurt Qt eerst mousePressEvent() en voor de tweede klik deze functie.
void GameView::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::RightButton) {
        const QPointF scenePos = mapToScene(event->position().toPoint());
        if (m_farmerClick && m_game.placeFarmers({scenePos.x(), scenePos.y()})) {
            m_fireballDelay.stop();   // het waren boeren, geen vuurbal
        }
        m_farmerClick = false;
        return;
    }
    QGraphicsView::mouseDoubleClickEvent(event);
}


void GameView::mouseMoveEvent(QMouseEvent* event)
{
    updateWavePreview(mapToScene(event->position().toPoint()));
    if (m_flagSlot.has_value()) {
        updateFlagGhost(mapToScene(event->position().toPoint()));
    }
    if (m_armedSpell.has_value()) {
        updateSpellAim(mapToScene(event->position().toPoint()));
    }
    if (m_buildSlot.has_value()) {
        hoverBuildMenu(mapToScene(event->position().toPoint()));
    }
    if (m_towerMenuSlot.has_value()) {
        hoverTowerMenu(mapToScene(event->position().toPoint()));
    }
    QGraphicsView::mouseMoveEvent(event);
}


void GameView::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape && m_game.isPaused()) {
        togglePause();   // Esc sluit het pauzemenu
        return;
    }
    if (event->key() == Qt::Key_Escape && m_buildSlot.has_value()) {
        closeBuildMenu();
        return;
    }
    if (event->key() == Qt::Key_Escape && m_towerMenuSlot.has_value()) {
        closeTowerMenu();
        return;
    }
    if (event->key() == Qt::Key_Escape && m_armedSpell.has_value()) {
        disarmSpell();
        return;
    }
    if (event->key() == Qt::Key_Escape && m_smithSelected) {
        selectSmith(false);
        return;
    }
    if (event->key() == Qt::Key_Escape && m_flagSlot.has_value()) {
        endFlagPlacement();   // Esc annuleert het plaatsen van de vlag
        return;
    }
    if (event->key() == Qt::Key_H && m_timer.isActive() && !m_game.isPaused()) {
        showTip(0);   // de tips opnieuw, vanaf het begin
        return;
    }
    if (event->key() == Qt::Key_P && m_pathItem != nullptr) {
        m_pathItem->setVisible(!m_pathItem->isVisible());
        if (m_boundsItem != nullptr) {
            m_boundsItem->setVisible(m_pathItem->isVisible());   // de muren tonen we samen met de route
        }
        return;
    }
    if (event->key() == Qt::Key_Escape && m_ranges.selected().has_value()) {
        m_ranges.clearSelection();   // Esc deselecteert de toren
        applyRangeDisplay();
        return;
    }
    if (event->key() == Qt::Key_Space) {
        togglePause();
        return;
    }
    QGraphicsView::keyPressEvent(event);
}

void GameView::togglePause()
{
    if (!m_timer.isActive()) {
        return;   // na Game Over of Victory valt er niets meer te pauzeren
    }
    m_game.setPaused(!m_game.isPaused());
    if (m_game.isPaused()) {
        endFlagPlacement();
        disarmSpell();
        selectSmith(false);
        closeBuildMenu();
        m_fireballDelay.stop();
        m_farmerClick = false;
        closeTowerMenu();
        hideWavePreview();
    }
    emit pauseChanged(m_game.isPaused());
}


void GameView::drawMap(int level)
{
    const QString file = QString(":/assets/maps/level%1.png").arg(level);
    const QPixmap map(file);
    if (map.isNull()) {
        qWarning() << "Kaart niet gevonden:" << file;
        return;
    }
    QGraphicsPixmapItem* background = m_scene->addPixmap(map);
    background->setTransformationMode(Qt::SmoothTransformation);
    background->setScale(m_scene->width() / map.width());
    background->setZValue(-10);
}


void GameView::drawPath()
{
    const std::vector<Vec2>& points = m_game.path().waypoints();
    QPainterPath line(QPointF(points.front().x, points.front().y));
    for (std::size_t i = 1; i < points.size(); ++i) {
        line.lineTo(points[i].x, points[i].y);
    }
    m_pathItem = m_scene->addPath(line, QPen(QColor(255, 0, 255, 180), 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    m_pathItem->setZValue(-2);
    m_pathItem->setVisible(false);
    // De onzichtbare muren zijn alleen logica (RouteBounds). Dit item tekent ze enkel voor controle:
    // een brede streep met dezelfde breedte als de begaanbare weg, standaard verborgen.
    m_boundsItem = m_scene->addPath(line, QPen(QColor(0, 200, 255, 70), 2 * kRoadHalfWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    m_boundsItem->setZValue(-3);
    m_boundsItem->setVisible(false);
    // Tijdens het plaatsen van een vlag tonen we de weg waarop hij mag staan (dezelfde breedte als de muren).
    m_roadHighlight = m_scene->addPath(line, QPen(QColor(60, 220, 90, 80), 2 * kRoadHalfWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    m_roadHighlight->setZValue(-2.5);
    m_roadHighlight->setVisible(false);
}


// Tekent elke lege bouwplek als een losse sprite. Een toren vervangt hem: showTower() verbergt de bouwplek en
// clearTowerView() toont hem weer, dus ze zijn nooit samen te zien.
void GameView::drawSlots(int level)
{
    const QPixmap place(":/assets/places/BuildPlace.png");
    if (place.isNull()) {
        qWarning() << "Sprite van de bouwplek niet gevonden";
    }
    for (const BuildSlot& slot : m_game.buildSlots()) {
        SlotView view;
        if (placesPaintedOnMap(level) || place.isNull()) {
            view.marker = m_scene->addEllipse(slot.position.x - 18, slot.position.y - 18, 36, 36,
                                              QPen(QColor(255, 255, 255, 220), 2, Qt::DashLine),
                                              QBrush(QColor(0, 0, 0, 70)));
        } else {
            QGraphicsPixmapItem* sprite = m_scene->addPixmap(place);
            sprite->setTransformationMode(Qt::SmoothTransformation);
            sprite->setOffset(-place.width() / 2.0, -place.height());
            sprite->setScale(kBuildPlaceWidth / place.width());
            sprite->setPos(slot.position.x, slot.position.y + kBuildPlaceDrop);
            view.marker = sprite;
        }
        view.marker->setZValue(1);
        m_slotViews.push_back(view);
    }
}


void GameView::createPlacementRange()
{
    // Zelfde uiterlijk als de bereikzone van een toren, maar blauw en gestippeld: het is een voorbeeld, nog geen toren.
    m_placementRange = m_scene->addEllipse(0, 0, 0, 0, QPen(QColor(120, 200, 255, 190), 2, Qt::DashLine),
                                           QBrush(QColor(120, 200, 255, 40)));
    m_placementRange->setZValue(-1);
    m_placementRange->setVisible(false);
}

void GameView::applyRangeDisplay()
{
    for (SlotView& view : m_slotViews) {
        if (view.range != nullptr) {
            view.range->setVisible(false);
        }
    }
    m_placementRange->setVisible(false);

    const std::optional<RangeZone> zone = m_ranges.visibleZone(m_game);
    if (!zone.has_value()) {
        return;
    }
    const QRectF rect(zone->center.x - zone->radius, zone->center.y - zone->radius, 2 * zone->radius, 2 * zone->radius);
    if (zone->kind == RangeZone::Kind::Selected) {
        QGraphicsEllipseItem* range = m_slotViews[zone->slot].range;
        if (range != nullptr) {
            range->setRect(rect);   // de straal van het huidige level, ook na een upgrade
            range->setVisible(true);
        }
    } else {
        m_placementRange->setRect(rect);
        m_placementRange->setVisible(true);
    }
}

std::optional<std::size_t> GameView::slotAt(const QPointF& scenePos) const
{
    const std::vector<BuildSlot>& allSlots = m_game.buildSlots();
    for (std::size_t i = 0; i < allSlots.size(); ++i) {
        const Vec2& p = allSlots[i].position;
        if (std::hypot(scenePos.x() - p.x, scenePos.y() - p.y) <= kSlotRadius) {
            return i;
        }
    }
    for (std::size_t i = 0; i < m_slotViews.size(); ++i) {
        const QGraphicsPixmapItem* body = m_slotViews[i].body;
        if (body != nullptr && body->sceneBoundingRect().contains(scenePos)) {
            return i;
        }
    }
    return std::nullopt;
}


void GameView::refreshOpenMenu()
{
    refreshBuildMenu();
    refreshTowerMenu();
}


void GameView::applyEvents(const FrameEvents& events)
{
    for (const SpawnEvent& spawn : events.spawned) {
        addEnemyItem(spawn);
        if (spawn.enemy->isBoss()) {
            emit soundNeeded(Sound::Roar);
        }
    }
    const std::unordered_set<const Enemy*> killed(events.killed.begin(), events.killed.end());
    for (const Enemy* enemy : events.removed) {
        const auto anim = m_enemyAnims.find(enemy);
        if (anim != m_enemyAnims.end() && killed.count(enemy) > 0 && !anim->second.frames->death.empty()) {
            // Gesneuveld: de sprite blijft staan voor de doodsanimatie (updateDyingEnemies verwijdert hem daarna).
            m_dying.push_back({anim->second.sprite, anim->second.frames, 0.0, anim->second.facingLeft});
        } else {
            delete m_items[enemy];
        }
        m_items.erase(enemy);
        m_enemyAnims.erase(enemy);
    }
    if (events.goldEarned > 0) {
        emit goldChanged(m_game.player().gold());
    }
}


void GameView::tick()
{
    const double dt = std::min(m_clock.restart() / 1000.0, 0.1);

    applyEvents(m_game.update(dt));
    if (m_game.waves().currentWave() != m_wavesSeen) {   // zowel na een klik als na een automatische start
        m_wavesSeen = m_game.waves().currentWave();
        emit soundNeeded(Sound::Wave);
    }

    updateEnemyItems(dt);
    updateDyingEnemies(dt);
    updateSoldiers(dt);
    updateFarmers(dt);
    updateSmith(dt);
    updateBoardLight();
    updateFlags(dt);
    updateShooters(dt);
    syncProjectiles();
    updateEffects(dt);
    updateFireRain(dt);
    updateWaveButton();
    updateSpellBar();
    updateHud();
    updateTips(dt);
    updateBossBar();

    if (m_game.isGameOver()) {
        m_timer.stop();
        m_pauseButton->setVisible(false);
        endFlagPlacement();
        disarmSpell();
        selectSmith(false);
        closeBuildMenu();
        closeTowerMenu();
        hideWavePreview();
        hideTip();
        emit gameOver();
    } else if (m_game.isWon()) {
        m_timer.stop();
        m_pauseButton->setVisible(false);
        endFlagPlacement();
        disarmSpell();
        selectSmith(false);
        closeBuildMenu();
        closeTowerMenu();
        hideWavePreview();
        hideTip();
        emit gameWon(m_game.stars(), m_game.player().lives());
    }
}

} // namespace ktd
