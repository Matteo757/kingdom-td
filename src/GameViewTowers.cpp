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

constexpr double kSpriteWidth = 90.0;  // standaardbreedte van een toren in sceneruimte (groter = toren groter)
constexpr double kSpriteDrop = 18.0;    // hoeveel px de onderkant van de toren onder het midden van de bouwplek ligt (groter = lager)
constexpr int kSpriteSupersample = 2;   // sprite wordt 2x zo groot voorgeschaald voor een scherper beeld
constexpr double kArcherDotRadius = 3.8;   // in sceneruimte
constexpr double kMageDotRadius = 3.8;   // in sceneruimte, net als de boogschutters

QString spriteName(TowerType type)
{
    switch (type) {
    case TowerType::Archer:    return "Archer-Tower";
    case TowerType::Cannon:    return "Cannon-Tower";
    case TowerType::Mage:      return "Mage-Tower";
    case TowerType::Barracks:  return "Barracks";
    case TowerType::Artillery: return "Artillery-Tower";
    }
    return QString();
}

// Schaal per toren: 1.0 = standaardbreedte. Pas een getal aan om één soort toren groter of kleiner te maken.
double spriteScale(TowerType type)
{
    switch (type) {
    case TowerType::Archer:    return 0.8;
    case TowerType::Cannon:    return 0.8;
    case TowerType::Mage:      return 0.8;
    case TowerType::Barracks:  return 0.8;
    case TowerType::Artillery: return 0.8;
    }
    return 1.0;
}

// Bestanden heten bv. Archer-TowerLVL1.png. Ontbreekt een sprite voor een hoger level,
// dan wordt de sprite van het dichtstbijzijnde lagere level gebruikt.
QPixmap towerSprite(TowerType type, int level)
{
    for (int l = level; l >= 1; --l) {
        const QPixmap pixmap(QString(":/assets/buildings/%1LVL%2.png").arg(spriteName(type)).arg(l));
        if (!pixmap.isNull()) {
            return pixmap;
        }
    }
    return QPixmap();
}

QColor colorFor(TowerType type)
{
    switch (type) {
    case TowerType::Archer:    return QColor(50, 100, 255);
    case TowerType::Cannon:    return QColor(60, 60, 60);
    case TowerType::Mage:      return QColor(150, 0, 200);
    case TowerType::Barracks:  return QColor(200, 120, 40);
    case TowerType::Artillery: return QColor(180, 40, 40);
    }
    return Qt::gray;
}

} // namespace


void GameView::showTower(std::size_t index)
{
    const Tower& tower = *m_game.buildSlots()[index].tower;
    SlotView& view = m_slotViews[index];
    const Vec2& pos = tower.position();
    const double r = tower.range();

    view.marker->setVisible(false);
    view.range = m_scene->addEllipse(pos.x - r, pos.y - r, 2 * r, 2 * r,
                                     QPen(QColor(255, 255, 255, 90)), QBrush(QColor(255, 255, 255, 30)));
    view.range->setZValue(-1);
    view.range->setVisible(false);   // standaard verborgen: de zone verschijnt pas als de toren geselecteerd is
    view.body = m_scene->addPixmap(QPixmap());
    view.body->setTransformationMode(Qt::SmoothTransformation);
    view.body->setPos(pos.x, pos.y);
    view.body->setZValue(2 + pos.y / 1000.0);  // torens lager op het scherm staan voor torens erboven
    view.label = m_scene->addSimpleText("");
    view.label->setBrush(Qt::white);
    view.label->setPos(pos.x - 14, pos.y + kSpriteDrop);
    view.label->setZValue(3);
    refreshSprite(index);
    refreshLabel(index);
    if (tower.type() == TowerType::Barracks) {
        showFlag(index);
    }
}


void GameView::refreshSprite(std::size_t index)
{
    const Tower& tower = *m_game.buildSlots()[index].tower;
    QGraphicsPixmapItem* body = m_slotViews[index].body;

    QPixmap sprite = towerSprite(tower.type(), tower.level());
    if (sprite.isNull()) {
        // Geen sprite gevonden: vervang door een gekleurd vlak zodat de toren zichtbaar blijft.
        sprite = QPixmap(100, 100);
        sprite.fill(colorFor(tower.type()));
    }
    const double width = kSpriteWidth * spriteScale(tower.type());
    sprite = sprite.scaledToWidth(int(width * kSpriteSupersample), Qt::SmoothTransformation);

    // De onderkant van de sprite ligt kSpriteDrop px onder het midden van de bouwplek,
    // zodat de grasvoet de hele zandcirkel van de kaart bedekt.
    body->setPixmap(sprite);
    body->setScale(1.0 / kSpriteSupersample);
    body->setOffset(-sprite.width() / 2.0, kSpriteDrop * kSpriteSupersample - sprite.height());
    
    if (tower.type() == TowerType::Archer) {
        updateArchers(index);
    }
    if (tower.type() == TowerType::Mage) {
        updateMage(index);
    }
}

void GameView::updateArchers(std::size_t index)
{
    SlotView& view = m_slotViews[index];
    const std::span<const LaunchPoint> points = launchPoints(TowerType::Archer, m_game.buildSlots()[index].tower->level());

    // Het torenitem is 1/kSpriteSupersample geschaald en staat op het midden van de bouwplek, dus een punt in
    // scenepixels t.o.v. dat midden is hier kSpriteSupersample keer groter.
    const double r = kArcherDotRadius * kSpriteSupersample;
    for (std::size_t i = 0; i < points.size() && i < std::size(view.archers); ++i) {
        if (view.archers[i] == nullptr) {
            view.archers[i] = new QGraphicsEllipseItem(-r, -r, 2 * r, 2 * r, view.body);
            view.archers[i]->setBrush(QColor(70, 210, 75));
            view.archers[i]->setPen(QPen(QColor(15, 60, 20), kSpriteSupersample));
        }
        view.archers[i]->setPos(points[i].x * kSpriteSupersample, points[i].y * kSpriteSupersample);
    }
}

void GameView::updateMage(std::size_t index)
{
    SlotView& view = m_slotViews[index];
    const std::span<const LaunchPoint> points = launchPoints(TowerType::Mage, m_game.buildSlots()[index].tower->level());
    if (points.empty()) {
        return;
    }

    if (view.mage == nullptr) {
        const double r = kMageDotRadius * kSpriteSupersample;
        view.mage = new QGraphicsEllipseItem(-r, -r, 2 * r, 2 * r, view.body);
        view.mage->setBrush(QColor(150, 60, 220));
        view.mage->setPen(QPen(QColor(235, 220, 255), 1.2 * kSpriteSupersample));
    }
    view.mage->setPos(points[0].x * kSpriteSupersample, points[0].y * kSpriteSupersample);
}


void GameView::openMenu(std::size_t index, const QPoint& globalPos)
{
    QMenu menu(this);
    m_openMenu = &menu;
    m_openMenuSlot = index;
    m_openMenuActions.clear();

    // Een toren die staat is nu geselecteerd (zijn bereik verschijnt, een eerdere selectie verdwijnt).
    // Een lege bouwplek deselecteert; daar toont het menu het bereik van de toren die je zou bouwen.
    if (m_game.buildSlots()[index].tower != nullptr) {
        m_ranges.select(index);
    } else {
        m_ranges.clearSelection();
    }
    applyRangeDisplay();

    // De regels komen uit slotMenuEntries(): dezelfde functie die refreshOpenMenu() bij elke goudwijziging gebruikt.
    for (const MenuEntry& entry : slotMenuEntries(m_game, index)) {
        QAction* action = menu.addAction(QString::fromStdString(entry.text));
        action->setEnabled(entry.enabled);
        m_openMenuActions.push_back(action);

        if (entry.action == MenuAction::Build) {
            const TowerType type = entry.type;
            connect(action, &QAction::triggered, this, [this, index, type]() { build(index, type); });
            // Wijs je een toren in het menu aan, dan zie je meteen zijn bereik op deze bouwplek.
            connect(action, &QAction::hovered, this, [this, index, type]() {
                m_ranges.showPreview(index, type);
                applyRangeDisplay();
            });
        } else if (entry.action == MenuAction::Upgrade) {
            connect(action, &QAction::triggered, this, [this, index]() { upgrade(index); });
        } else if (entry.action == MenuAction::Sell) {
            connect(action, &QAction::triggered, this, [this, index]() { sell(index); });
        }
    }
    // De vlag van een Barracks verplaats je ook hier: het menu kiest alleen, de vlag zelf volgt daarna de muis.
    const Tower* tower = m_game.buildSlots()[index].tower;
    if (tower != nullptr && tower->type() == TowerType::Barracks) {
        menu.addSeparator();
        QAction* flagAction = menu.addAction("Vlag plaatsen / verplaatsen");
        connect(flagAction, &QAction::triggered, this, [this, index]() { beginFlagPlacement(index); });
    }
    menu.exec(globalPos);

    // Het menu is dicht, gekozen of geannuleerd: het bouwvoorbeeld verdwijnt. Een net gebouwde toren blijft geselecteerd.
    m_ranges.hidePreview();
    applyRangeDisplay();

    m_openMenuActions.clear();
    m_openMenu.clear();
}


void GameView::build(std::size_t index, TowerType type)
{
    if (!m_game.buildTower(index, type)) {
        return;
    }
    showTower(index);
    m_ranges.select(index);   // de nieuwe toren blijft geselecteerd: zijn bereik vervangt het bouwvoorbeeld
    applyRangeDisplay();
    emit goldChanged(m_game.player().gold());
}


void GameView::upgrade(std::size_t index)
{
    if (!m_game.upgradeTower(index)) {
        return;
    }
    refreshSprite(index);
    refreshLabel(index);
    applyRangeDisplay();   // een geselecteerde toren toont zijn bereik van het nieuwe level
    emit goldChanged(m_game.player().gold());
}

void GameView::sell(std::size_t index)
{
    if (!m_game.sellTower(index)) {
        return;
    }
    if (m_ranges.selected() == index) {
        m_ranges.clearSelection();   // een verkochte toren heeft geen bereik meer
    }
    clearTowerView(index);
    applyRangeDisplay();
    removeSoldSoldiers();   // de soldaten van een verkochte Barracks verdwijnen meteen, niet pas bij de volgende tick
    emit goldChanged(m_game.player().gold());
}


void GameView::clearTowerView(std::size_t index)
{
    SlotView& view = m_slotViews[index];

    if (m_flagSlot.has_value() && *m_flagSlot == index) {
        endFlagPlacement();   // de vlag van deze Barracks werd nog geplaatst
    }

    // Vereiste 42: 42. dynamic memory removing (delete or kill children)
    // Bij het verkopen worden de tekeningen van de toren met delete verwijderd. delete view.body ruimt ook zijn kinderen op
    // (de boogschutters of de mage) en delete view.flag.root ook de paal, de ring en het kruis. Die kinderen krijgen dus geen
    // eigen delete, want dat zou dubbel zijn. Daarna gaan de pointers op nullptr, zodat niemand ze nog gebruikt.
    // Een item uit de scene halen = het verwijderen: QGraphicsItem haalt zichzelf en zijn kinderen uit de scene.
    delete view.body;               // de twee boogschutters zijn kinderen van de body
    view.body = nullptr;
    view.archers[0] = nullptr;
    view.archers[1] = nullptr;
    view.mage = nullptr;
    delete view.range;
    view.range = nullptr;
    delete view.label;
    view.label = nullptr;
    delete view.flag.root;          // de ring en het rode kruis zijn kinderen van de vlag
    view.flag = FlagView{};

    view.marker->setVisible(true);  // de bouwplek is weer leeg en bouwbaar
}

} // namespace ktd
