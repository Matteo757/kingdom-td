#include "ktd/GameView.h"

#include <QBrush>
#include <QDebug>
#include <QFont>
#include <QPainterPath>
#include <QPen>
#include <algorithm>
#include "ktd/SlotMenu.h"
#include "ktd/SpriteFrames.h"

namespace ktd {

namespace {

// Alle plaatsen hieronder zijn gemeten in pixels van de originele tekening, vanaf het midden van de ring.
constexpr double kMenuScale = 0.21;                      // dit getal maakt het hele menu groter of kleiner
const QSizeF kRingSize(721.0, 875.0);
const QSizeF kFlagSlotSize(290.0, 271.0);                // even groot als de vakjes van de ring zelf
constexpr double kFlagSlotX = 320.0;                     // het vlagvakje hangt aan de zijkant van de ring
constexpr double kIconSize = 140.0;
const QSizeF kSlotInside(178.0, 168.0);
const QPointF kUpgradeIcon(3.5, -308.0), kUpgradePrice(5.5, -171.5);
const QPointF kSellIcon(3.5, 251.0), kSellPrice(5.5, 386.0);
const QRectF kUpgradeArea(-145.0, -437.0, 298.0, 315.0); // het hele vakje met zijn prijsplaatje is aanklikbaar
const QRectF kSellArea(-145.0, 123.0, 298.0, 315.0);

constexpr double kMenuLayer = 40.0;                      // boven het hele spel en de knoppen
constexpr double kScreenMargin = 3.0;
constexpr double kHintGap = 4.0;                         // tussen de ring en de uitleg eronder
constexpr double kHintPadding = 5.0;

} // namespace


// Maakt het menu van een toren een keer, verborgen. De ring laat het midden open, zodat je de toren blijft zien.
void GameView::createTowerMenu()
{
    const QRectF ring(-kRingSize.width() / 2, -kRingSize.height() / 2, kRingSize.width(), kRingSize.height());
    m_towerMenu = m_scene->addRect(ring, Qt::NoPen, Qt::NoBrush);
    m_towerMenu->setZValue(kMenuLayer);
    m_towerMenu->setScale(kMenuScale);
    m_towerMenu->setVisible(false);

    const auto addPicture = [this](const QString& name, double width) {
        const QPixmap picture(QString(":/assets/menu/TowerMenu-%1.png").arg(name));
        if (picture.isNull()) {
            qWarning() << "Afbeelding van het torenmenu niet gevonden:" << name;
        }
        auto* item = new QGraphicsPixmapItem(picture, m_towerMenu);
        item->setTransformationMode(Qt::SmoothTransformation);
        item->setOffset(-picture.width() / 2.0, -picture.height() / 2.0);
        item->setScale(width / std::max(picture.width(), 1));
        return item;
    };
    addPicture("Ring", kRingSize.width());
    m_flagSlotFrame = addPicture("Slot", kFlagSlotSize.width());

    const auto addButton = [this](TowerAction action, const QString& name, const QPointF& icon, const QRectF& area) {
        MenuButton& button = towerButton(action);
        createMenuButton(button, m_towerMenu, QPixmap(QString(":/assets/menu/TowerMenu-%1.png").arg(name)), icon, kSlotInside, 52);
        button.area = area;
    };
    addButton(TowerAction::Upgrade, "Upgrade", kUpgradeIcon, kUpgradeArea);
    addButton(TowerAction::Sell, "Sell", kSellIcon, kSellArea);
    addButton(TowerAction::Flag, "Flag", QPointF(), QRectF());   // zijn plaats hangt af van de toren, zie openTowerMenu()

    // De uitleg staat los van de ring: die moet ook aan de rand van het scherm leesbaar blijven.
    m_towerHint = m_scene->addRect(0, 0, 0, 0, QPen(QColor(200, 150, 50), 1), QBrush(QColor(45, 26, 15, 235)));
    m_towerHint->setZValue(kMenuLayer);
    m_towerHint->setVisible(false);
    m_towerHintText = new QGraphicsSimpleTextItem(m_towerHint);
    QFont hintFont("Arial");
    hintFont.setPixelSize(12);
    hintFont.setBold(true);
    m_towerHintText->setFont(hintFont);
    m_towerHintText->setBrush(QColor(255, 235, 200));
    m_towerHintText->setPos(kHintPadding, kHintPadding);
}


GameView::MenuButton& GameView::towerButton(TowerAction action)
{
    return m_towerButtons[static_cast<std::size_t>(action)];
}


void GameView::openTowerMenu(std::size_t index)
{
    m_towerMenuSlot = index;
    m_towerHover.reset();

    // Deze toren is nu geselecteerd: zijn bereik verschijnt en een eerdere selectie verdwijnt.
    m_ranges.select(index);
    applyRangeDisplay();

    // De toren staat in het midden van de ring, behalve als de ring anders buiten het speelveld valt.
    const QPointF tower = m_slotViews[index].body->sceneBoundingRect().center();
    const QRectF field = m_scene->sceneRect();
    const double halfWidth = kMenuScale * kRingSize.width() / 2 + kScreenMargin;
    const double halfHeight = kMenuScale * kRingSize.height() / 2 + kScreenMargin;
    const QPointF center(std::clamp(tower.x(), field.left() + halfWidth, field.right() - halfWidth),
                         std::clamp(tower.y(), field.top() + halfHeight, field.bottom() - halfHeight));
    m_towerMenu->setPos(center);

    // Alleen een Barracks heeft een vlag. Het vakje hangt rechts, of links als daar geen plaats is.
    const bool hasFlag = m_game.buildSlots()[index].tower->type() == TowerType::Barracks;
    const double reach = kMenuScale * (kFlagSlotX + kFlagSlotSize.width() / 2) + kScreenMargin;
    const QPointF flagPlace(center.x() + reach <= field.right() ? kFlagSlotX : -kFlagSlotX, 0.0);
    MenuButton& flag = towerButton(TowerAction::Flag);
    flag.area = hasFlag ? QRectF(flagPlace.x() - kFlagSlotSize.width() / 2, -kFlagSlotSize.height() / 2,
                                 kFlagSlotSize.width(), kFlagSlotSize.height())
                        : QRectF();
    flag.icon->setPos(flagPlace);
    flag.glow->setPos(flagPlace);
    flag.icon->setVisible(hasFlag);
    m_flagSlotFrame->setPos(flagPlace);
    m_flagSlotFrame->setVisible(hasFlag);

    refreshTowerMenu();
    m_towerMenu->setVisible(true);
}


void GameView::closeTowerMenu()
{
    if (!m_towerMenuSlot.has_value()) {
        return;
    }
    m_towerMenuSlot.reset();
    m_towerHover.reset();
    m_towerMenu->setVisible(false);
    m_towerHint->setVisible(false);
    viewport()->unsetCursor();
}


// Zet prijzen en kleuren goed. Wordt ook opgeroepen als het goud verandert terwijl het menu openstaat.
void GameView::refreshTowerMenu()
{
    if (!m_towerMenuSlot.has_value()) {
        return;
    }
    QString hint;
    for (const MenuEntry& entry : slotMenuEntries(m_game, *m_towerMenuSlot)) {
        const bool sell = entry.action == MenuAction::Sell;
        const TowerAction action = sell ? TowerAction::Sell : TowerAction::Upgrade;
        MenuButton& button = towerButton(action);
        button.enabled = entry.enabled;
        showMenuButton(button, m_towerHover == action, kIconSize);

        const bool maxLevel = entry.action == MenuAction::MaxLevel;
        button.price->setText(maxLevel ? "MAX" : (sell ? "+" : "") + QString::number(entry.price));
        if (maxLevel) {
            button.price->setBrush(QColor(200, 190, 175));   // niet rood: meer goud helpt hier niet
        }
        centerText(button.price, sell ? kSellPrice : kUpgradePrice);
        if (m_towerHover == action) {
            hint = QString::fromStdString(entry.text);
        }
    }
    MenuButton& flag = towerButton(TowerAction::Flag);
    flag.enabled = !flag.area.isEmpty();
    showMenuButton(flag, m_towerHover == TowerAction::Flag, kIconSize);
    if (m_towerHover == TowerAction::Flag) {
        hint = "Vlag verplaatsen";
    }
    showTowerHint(hint);
}


void GameView::showTowerHint(const QString& hint)
{
    m_towerHint->setVisible(!hint.isEmpty());
    m_towerHintText->setText(hint);
    const QSizeF size = m_towerHintText->boundingRect().size() + QSizeF(2 * kHintPadding, 2 * kHintPadding);
    m_towerHint->setRect(QRectF(QPointF(), size));

    const QRectF ring = m_towerMenu->sceneBoundingRect();
    const QRectF field = m_scene->sceneRect();
    const bool below = ring.bottom() + kHintGap + size.height() <= field.bottom();
    m_towerHint->setPos(std::clamp(ring.center().x() - size.width() / 2, field.left(), field.right() - size.width()),
                        below ? ring.bottom() + kHintGap : ring.top() - kHintGap - size.height());
}


std::optional<GameView::TowerAction> GameView::towerActionAt(const QPointF& scenePos) const
{
    const QPointF pos = m_towerMenu->mapFromScene(scenePos);
    for (std::size_t i = 0; i < m_towerButtons.size(); ++i) {
        if (m_towerButtons[i].area.contains(pos)) {
            return static_cast<TowerAction>(i);
        }
    }
    return std::nullopt;
}


void GameView::hoverTowerMenu(const QPointF& scenePos)
{
    const std::optional<TowerAction> hover = towerActionAt(scenePos);
    if (hover == m_towerHover) {
        return;
    }
    m_towerHover = hover;
    if (hover.has_value()) {
        viewport()->setCursor(Qt::PointingHandCursor);
    } else {
        viewport()->unsetCursor();
    }
    refreshTowerMenu();
}


// Werkt zoals clickBuildMenu(): false betekent dat het menu dicht is en de klik nog iets anders mag doen.
bool GameView::clickTowerMenu(const QPointF& scenePos, Qt::MouseButton mouseButton)
{
    const std::size_t slot = *m_towerMenuSlot;
    if (mouseButton != Qt::LeftButton) {
        closeTowerMenu();
        return true;
    }
    if (const std::optional<TowerAction> action = towerActionAt(scenePos)) {
        if (!towerButton(*action).enabled) {
            return true;   // te weinig goud of al het hoogste level: het menu blijft open
        }
        closeTowerMenu();
        switch (*action) {
        case TowerAction::Upgrade: upgrade(slot); break;
        case TowerAction::Sell:    sell(slot); break;
        case TowerAction::Flag:    beginFlagPlacement(slot); break;
        }
        return true;
    }
    closeTowerMenu();
    return slotAt(scenePos) == slot;   // nog eens op dezelfde toren klikken sluit het menu alleen
}

} // namespace ktd
