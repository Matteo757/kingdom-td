#include "ktd/GameView.h"

#include <QDebug>
#include <QFont>
#include <QPen>
#include <algorithm>
#include "ktd/SlotMenu.h"

namespace ktd {

namespace {

constexpr double kMenuScale = 0.85;        // hoe groot het hele menu getoond wordt: dit getal maakt het groter of kleiner
constexpr double kFrameSize = 176.0;       // breedte en hoogte van het kader in scenepixels, voor kMenuScale
constexpr double kIconSize = 36.0;
constexpr double kIconGrow = 1.15;         // zoveel groter wordt het icoon dat je aanwijst
constexpr double kMenuLayer = 40.0;        // boven het hele spel en de knoppen
constexpr double kScreenMargin = 3.0;

// Waar elk vakje van het kader zit, gemeten op de afbeelding, in scenepixels vanaf het midden van het kader.
struct ButtonPlace {
    TowerType type;
    const char* image;
    QPointF icon;     // midden van het vakje
    QPointF price;    // midden van het prijsplaatje
};

const std::array<ButtonPlace, 4> kPlaces = {{
    {TowerType::Archer,    "Archer",    {-52.3, -58.2}, {-52.5, -30.0}},
    {TowerType::Barracks,  "Barracks",  {52.2, -58.2},  {52.5, -30.0}},
    {TowerType::Mage,      "Mage",      {-52.8, 51.3},  {-53.1, 78.7}},
    {TowerType::Artillery, "Artillery", {52.8, 51.3},   {53.0, 78.7}},
}};

QPixmap greyVersion(const QPixmap& icon)
{
    QImage image = icon.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QRgb pixel = image.pixel(x, y);
            const int grey = qGray(pixel);
            image.setPixel(x, y, qRgba(grey, grey, grey, qAlpha(pixel)));
        }
    }
    return QPixmap::fromImage(image);
}

} // namespace


// Maakt het bouwmenu een keer, verborgen. Alle onderdelen zijn kinderen van het kader en bewegen dus mee.
void GameView::createBuildMenu()
{
    const QPixmap frame(":/assets/menu/BuildMenu-Frame.png");
    if (frame.isNull()) {
        qWarning() << "Kader van het bouwmenu niet gevonden";
    }
    m_buildMenu = m_scene->addRect(-kFrameSize / 2, -kFrameSize / 2, kFrameSize, kFrameSize, Qt::NoPen, Qt::NoBrush);
    m_buildMenu->setZValue(kMenuLayer);
    m_buildMenu->setScale(kMenuScale);   // de kinderen schalen mee, ook hun klikzone
    m_buildMenu->setVisible(false);

    auto* wood = new QGraphicsPixmapItem(frame, m_buildMenu);
    wood->setTransformationMode(Qt::SmoothTransformation);
    wood->setOffset(-frame.width() / 2.0, -frame.height() / 2.0);
    wood->setScale(frame.isNull() ? 1.0 : kFrameSize / frame.width());

    for (std::size_t i = 0; i < kPlaces.size(); ++i) {
        const ButtonPlace& place = kPlaces[i];
        BuildButton& button = m_buildButtons[i];
        button.type = place.type;
        createMenuButton(button, m_buildMenu, QPixmap(QString(":/assets/menu/BuildMenu-%1.png").arg(place.image)), place.icon,
                         QSizeF(42.0, 38.0), 11);
        button.area = QRectF(place.icon.x() - 33.0, place.icon.y() - 30.0, 66.0, 73.0);   // het vakje met zijn prijsplaatje
    }
}


void GameView::createMenuButton(MenuButton& button, QGraphicsItem* menu, const QPixmap& picture, const QPointF& center,
                                const QSizeF& inside, int priceSize)
{
    button.picture = picture;
    button.greyPicture = greyVersion(picture);

    button.glow = new QGraphicsRectItem(-inside.width() / 2, -inside.height() / 2, inside.width(), inside.height(), menu);
    button.glow->setPen(Qt::NoPen);
    button.glow->setBrush(QColor(255, 205, 90, 95));
    button.glow->setPos(center);

    button.icon = new QGraphicsPixmapItem(picture, menu);
    button.icon->setTransformationMode(Qt::SmoothTransformation);
    button.icon->setOffset(-picture.width() / 2.0, -picture.height() / 2.0);
    button.icon->setPos(center);

    QFont priceFont("Arial");
    priceFont.setPixelSize(priceSize);
    priceFont.setBold(true);
    button.price = new QGraphicsSimpleTextItem(menu);
    button.price->setFont(priceFont);
}


// Een aangewezen vakje licht op. Kan het niet, dan is het icoon grijs en de prijs rood.
void GameView::showMenuButton(MenuButton& button, bool hovered, double iconSize)
{
    const bool active = hovered && button.enabled;
    const QPixmap& picture = button.enabled ? button.picture : button.greyPicture;
    button.glow->setVisible(active);
    button.icon->setPixmap(picture);
    button.icon->setOpacity(button.enabled ? 1.0 : 0.55);
    button.icon->setScale(iconSize / std::max({picture.width(), picture.height(), 1}) * (active ? kIconGrow : 1.0));
    button.price->setBrush(button.enabled ? QColor(255, 225, 90) : QColor(225, 95, 80));
}


void GameView::centerText(QGraphicsSimpleTextItem* text, const QPointF& center)
{
    text->setPos(center - text->boundingRect().center());
}


void GameView::openBuildMenu(std::size_t index)
{
    m_buildSlot = index;
    m_buildHover.reset();
    m_ranges.clearSelection();
    applyRangeDisplay();

    // Het kader staat rond de bouwplek, maar schuift op als het anders buiten het speelveld valt.
    const Vec2& spot = m_game.buildSlots()[index].position;
    const QRectF field = m_scene->sceneRect();
    const double half = kMenuScale * kFrameSize / 2 + kScreenMargin;
    m_buildMenu->setPos(std::clamp(spot.x, field.left() + half, field.right() - half),
                        std::clamp(spot.y, field.top() + half, field.bottom() - half));
    refreshBuildMenu();
    m_buildMenu->setVisible(true);
}


void GameView::closeBuildMenu()
{
    if (!m_buildSlot.has_value()) {
        return;
    }
    m_buildSlot.reset();
    m_buildHover.reset();
    m_buildMenu->setVisible(false);
    viewport()->unsetCursor();
    m_ranges.hidePreview();   // het bouwvoorbeeld verdwijnt; een net gebouwde toren blijft geselecteerd
    applyRangeDisplay();
}


// Zet prijzen en kleuren goed. Wordt ook opgeroepen als het goud verandert terwijl het menu openstaat.
void GameView::refreshBuildMenu()
{
    if (!m_buildSlot.has_value()) {
        return;
    }
    const std::vector<MenuEntry> entries = slotMenuEntries(m_game, *m_buildSlot);
    for (std::size_t i = 0; i < m_buildButtons.size(); ++i) {
        BuildButton& button = m_buildButtons[i];
        const auto entry = std::find_if(entries.begin(), entries.end(), [&button](const MenuEntry& e) {
            return e.action == MenuAction::Build && e.type == button.type;
        });
        const bool offered = entry != entries.end();   // staat deze toren in kBuildableTowers?
        const bool hovered = offered && m_buildHover == i;
        button.enabled = offered && entry->enabled;
        button.icon->setVisible(offered);
        button.price->setVisible(offered);
        if (!offered) {
            button.glow->setVisible(false);
            continue;
        }

        showMenuButton(button, hovered, kIconSize);
        button.price->setText(QString::number(entry->price));
        centerText(button.price, kPlaces[i].price);
    }
}


std::optional<std::size_t> GameView::buildButtonAt(const QPointF& scenePos) const
{
    const QPointF pos = m_buildMenu->mapFromScene(scenePos);
    for (std::size_t i = 0; i < kPlaces.size(); ++i) {
        if (m_buildButtons[i].icon->isVisible() && m_buildButtons[i].area.contains(pos)) {
            return i;
        }
    }
    return std::nullopt;
}


// De toren onder de muis licht op en zijn bereik verschijnt al op de bouwplek.
void GameView::hoverBuildMenu(const QPointF& scenePos)
{
    const std::optional<std::size_t> hover = buildButtonAt(scenePos);
    if (hover == m_buildHover) {
        return;
    }
    m_buildHover = hover;
    if (hover.has_value()) {
        m_ranges.showPreview(*m_buildSlot, m_buildButtons[*hover].type);
        viewport()->setCursor(Qt::PointingHandCursor);
    } else {
        m_ranges.hidePreview();
        viewport()->unsetCursor();
    }
    applyRangeDisplay();
    refreshBuildMenu();
}


// Verwerkt een klik terwijl het menu openstaat. Geeft false als de klik niet voor het menu was: het menu is dan dicht en
// de klik mag gewoon doen wat hij anders ook doet (een andere bouwplek kiezen, een wave starten, ...).
bool GameView::clickBuildMenu(const QPointF& scenePos, Qt::MouseButton mouseButton)
{
    const std::size_t slot = *m_buildSlot;
    if (mouseButton != Qt::LeftButton) {
        closeBuildMenu();   // rechts klikken annuleert, zonder meteen een vuurbal te gooien
        return true;
    }
    if (const std::optional<std::size_t> hit = buildButtonAt(scenePos)) {
        if (m_buildButtons[*hit].enabled) {
            const TowerType type = m_buildButtons[*hit].type;
            closeBuildMenu();
            build(slot, type);
        }
        return true;   // te weinig goud: het menu blijft open
    }
    closeBuildMenu();
    return slotAt(scenePos) == slot;   // nog eens op dezelfde bouwplek klikken sluit het menu alleen
}

} // namespace ktd
