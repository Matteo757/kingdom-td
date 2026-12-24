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
constexpr double kNameHeight = 18.0;       // strook boven het kader met de naam van de toren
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

// Het hele vakje met zijn prijsplaatje is aanklikbaar.
QRectF buttonArea(const QPointF& icon)
{
    return {icon.x() - 33.0, icon.y() - 30.0, 66.0, 73.0};
}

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

void centerText(QGraphicsSimpleTextItem* text, const QPointF& center)
{
    text->setPos(center - text->boundingRect().center());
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

    QFont priceFont("Arial");
    priceFont.setPixelSize(11);
    priceFont.setBold(true);
    for (std::size_t i = 0; i < kPlaces.size(); ++i) {
        const ButtonPlace& place = kPlaces[i];
        BuildButton& button = m_buildButtons[i];
        button.type = place.type;
        button.picture = QPixmap(QString(":/assets/menu/BuildMenu-%1.png").arg(place.image));
        button.greyPicture = greyVersion(button.picture);

        button.glow = new QGraphicsRectItem(place.icon.x() - 21.0, place.icon.y() - 19.0, 42.0, 38.0, m_buildMenu);
        button.glow->setPen(Qt::NoPen);
        button.glow->setBrush(QColor(255, 205, 90, 95));

        button.icon = new QGraphicsPixmapItem(button.picture, m_buildMenu);
        button.icon->setTransformationMode(Qt::SmoothTransformation);
        button.icon->setOffset(-button.picture.width() / 2.0, -button.picture.height() / 2.0);
        button.icon->setPos(place.icon);

        button.price = new QGraphicsSimpleTextItem(m_buildMenu);
        button.price->setFont(priceFont);
    }

    m_buildNameBack = new QGraphicsRectItem(m_buildMenu);
    m_buildNameBack->setPen(QPen(QColor(230, 170, 50), 1.0));
    m_buildNameBack->setBrush(QColor(45, 28, 18, 235));
    m_buildName = new QGraphicsSimpleTextItem(m_buildNameBack);
    m_buildName->setFont(priceFont);
    m_buildName->setBrush(Qt::white);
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
                        std::clamp(spot.y, field.top() + half + kMenuScale * kNameHeight, field.bottom() - half));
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


// Zet prijzen, kleuren en de naam goed. Wordt ook opgeroepen als het goud verandert terwijl het menu openstaat.
void GameView::refreshBuildMenu()
{
    if (!m_buildSlot.has_value()) {
        return;
    }
    const std::vector<MenuEntry> entries = slotMenuEntries(m_game, *m_buildSlot);
    m_buildNameBack->setVisible(false);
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
        button.glow->setVisible(hovered && button.enabled);
        if (!offered) {
            continue;
        }

        const QPixmap& picture = button.enabled ? button.picture : button.greyPicture;
        button.icon->setPixmap(picture);
        button.icon->setOpacity(button.enabled ? 1.0 : 0.55);
        button.icon->setScale(kIconSize / std::max(picture.width(), 1) * (hovered && button.enabled ? kIconGrow : 1.0));
        button.price->setText(QString::number(entry->price));
        button.price->setBrush(button.enabled ? QColor(255, 225, 90) : QColor(225, 95, 80));
        centerText(button.price, kPlaces[i].price);

        if (hovered) {
            m_buildName->setText(QString::fromStdString(entry->text));
            const double width = m_buildName->boundingRect().width() + 12.0;
            const QRectF box(-width / 2, -kFrameSize / 2 - kNameHeight + 1.0, width, kNameHeight - 3.0);
            m_buildNameBack->setRect(box);
            centerText(m_buildName, box.center());
            m_buildNameBack->setVisible(true);
        }
    }
}


std::optional<std::size_t> GameView::buildButtonAt(const QPointF& scenePos) const
{
    const QPointF pos = m_buildMenu->mapFromScene(scenePos);
    for (std::size_t i = 0; i < kPlaces.size(); ++i) {
        if (m_buildButtons[i].icon->isVisible() && buttonArea(kPlaces[i].icon).contains(pos)) {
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
