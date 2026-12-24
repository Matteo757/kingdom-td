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
#include <numbers>
#include <optional>
#include <unordered_set>
#include "ktd/LaunchPoints.h"
#include "ktd/Prices.h"
#include "ktd/SlotMenu.h"
#include "ktd/TowerFactory.h"
#include "ktd/WaveFactory.h"

namespace ktd {

namespace {

// De wave-knop: een ronde knop op het begin van de weg, met een pijl naar de kant waar de vijanden vandaan komen.
constexpr double kWaveButtonSize = 36.0;
constexpr double kWaveButtonPathOffset = 36.0;   // px langs het pad vanaf het begin
constexpr double kWaveArrowSize = 14.0;
constexpr double kWaveArrowDistance = 24.5;      // van het midden van de knop tot het midden van de pijl
constexpr double kWaveRingRadius = 0.363 * kWaveButtonSize;   // midden van de witte ring, gemeten op Hud-Wave.png
constexpr double kWaveRingWidth = 0.065 * kWaveButtonSize;
const QColor kWaveRingColor(214, 40, 30);

constexpr double kPauseButtonWidth = 52.0;
constexpr double kPauseButtonHeight = 45.0;
constexpr double kHudMargin = 10.0;     // afstand tot de rand van de kaart

// De balk linksboven. Alle maten zijn in scenepixels vanaf de linkerbovenhoek van de balk, gemeten op Hud-Bar.png.
constexpr double kHudWidth = 300.0;
constexpr double kHudHeight = 60.0;
constexpr double kHudMiddle = 29.6;     // midden van de donkere vakken, van boven gemeten
constexpr double kHudIconSize = 22.0;   // hoogte van een icoon
constexpr double kHeartX = 36.0;        // midden van elk icoon ...
constexpr double kLivesX = 51.0;        // ... en waar de tekst ernaast begint
constexpr double kCoinsX = 98.0;
constexpr double kGoldX = 115.0;
constexpr double kSkullX = 202.0;
constexpr double kWaveX = 216.0;

const QColor kHudGoldColor(255, 225, 90);

} // namespace


void GameView::createWaveButton()
{
    // De onzichtbare cirkel is de klikzone; de afbeeldingen en de rode ring zijn er kinderen van.
    const double radius = kWaveButtonSize / 2;
    m_waveButton = m_scene->addEllipse(-radius, -radius, kWaveButtonSize, kWaveButtonSize, Qt::NoPen);
    m_waveButton->setZValue(15);
    m_waveButton->setCursor(Qt::PointingHandCursor);

    // Op het begin van de weg, maar altijd binnen de scene en nooit onder de statusbalk.
    const Vec2 start = m_game.path().pointAt(kWaveButtonPathOffset);
    const QRectF bounds = m_scene->sceneRect();
    m_waveButton->setPos(std::clamp(start.x, bounds.left() + radius + 4, bounds.right() - radius - 4),
                         std::clamp(start.y, bounds.top() + kHudMargin + kHudHeight + radius + 4, bounds.bottom() - radius - 4));

    const auto addPicture = [this](const QString& name, double height) {
        const QPixmap picture(QString(":/assets/hud/Hud-%1.png").arg(name));
        if (picture.isNull()) {
            qWarning() << "Afbeelding van de wave-knop niet gevonden:" << name;
        }
        auto* item = new QGraphicsPixmapItem(picture, m_waveButton);
        item->setTransformationMode(Qt::SmoothTransformation);
        item->setOffset(-picture.width() / 2.0, -picture.height() / 2.0);
        item->setScale(height / std::max(picture.height(), 1));
        return item;
    };
    // De pijl wijst op de afbeelding naar rechts; hier draait hij naar het begin van de weg.
    const Vec2 direction = m_game.path().pointAt(kWaveButtonPathOffset - kWaveArrowDistance) - start;
    const double angle = std::atan2(direction.y, direction.x);
    QGraphicsPixmapItem* arrow = addPicture("Arrow", kWaveArrowSize);
    arrow->setPos(kWaveArrowDistance * std::cos(angle), kWaveArrowDistance * std::sin(angle));
    arrow->setRotation(angle * 180.0 / std::numbers::pi);
    addPicture("Wave", kWaveButtonSize);

    m_waveRing = new QGraphicsPathItem(m_waveButton);
    m_waveRing->setPen(QPen(kWaveRingColor, kWaveRingWidth, Qt::SolidLine, Qt::FlatCap));

    updateWaveButton();
}

void GameView::updateWaveButton()
{
    if (m_waveButton == nullptr) {
        return;
    }
    m_waveButton->setVisible(m_game.canStartNextWave());

    // De witte ring loopt met de klok mee vol met rood. Is hij vol, dan start de wave vanzelf. Voor de eerste wave loopt er
    // geen timer en blijft hij wit.
    const WaveManager& waves = m_game.waves();
    const double filled = waves.firstWavePending() ? 0.0 : std::clamp(1.0 - waves.timeUntilNextWave() / kWaveDelay, 0.0, 1.0);
    QPainterPath ring;
    if (filled > 0.0) {
        const QRectF circle(-kWaveRingRadius, -kWaveRingRadius, 2 * kWaveRingRadius, 2 * kWaveRingRadius);
        ring.arcMoveTo(circle, 90.0);                    // bovenaan
        ring.arcTo(circle, 90.0, -360.0 * filled);       // negatief = met de klok mee
    }
    m_waveRing->setPath(ring);
}


void GameView::startNextWave()
{
    const int bonus = m_game.startNextWave();   // start de wave meteen; de eerste wave geeft geen bonus
    if (bonus > 0) {
        emit goldChanged(m_game.player().gold());
        showBonusText(bonus);
    }
    updateWaveButton();                          // de knop verdwijnt na het klikken
}


void GameView::showBonusText(int bonus)
{
    QGraphicsSimpleTextItem* text = m_scene->addSimpleText(QString("+%1 goud").arg(bonus), QFont("Arial", 16, QFont::Bold));
    text->setBrush(QColor(255, 225, 90));
    text->setPen(QPen(Qt::black, 1));
    // Onder de knop, maar niet voorbij de linkerrand.
    text->setPos(std::max(4.0, m_waveButton->x() - text->boundingRect().width() / 2), m_waveButton->y() + kWaveButtonSize / 2 + 4);
    text->setZValue(20);
    QTimer::singleShot(1200, this, [text]() { delete text; });
}


void GameView::createPauseButton()
{
    // Het onzichtbare vak is de klikzone; de afbeelding is er een kind van.
    m_pauseButton = m_scene->addRect(0, 0, kPauseButtonWidth, kPauseButtonHeight, Qt::NoPen);
    m_pauseButton->setPos(m_scene->width() - kHudMargin - kPauseButtonWidth, kHudMargin);
    m_pauseButton->setZValue(30);
    m_pauseButton->setCursor(Qt::PointingHandCursor);

    const QPixmap picture(":/assets/hud/Hud-Pause.png");
    if (picture.isNull()) {
        qWarning() << "Pauzeknop niet gevonden";
        return;
    }
    auto* image = new QGraphicsPixmapItem(picture, m_pauseButton);
    image->setTransformationMode(Qt::SmoothTransformation);
    image->setScale(kPauseButtonWidth / picture.width());
}


void GameView::createHud()
{
    // Een leeg item draagt de balk, de iconen en de teksten, zodat alles samen blijft.
    m_hud = m_scene->addRect(0, 0, 0, 0, Qt::NoPen);
    m_hud->setPos(kHudMargin, kHudMargin);
    m_hud->setZValue(30);   // boven alles, ook boven de torens en de wave-knop

    const QPixmap bar(":/assets/hud/Hud-Bar.png");
    if (bar.isNull()) {
        qWarning() << "Statusbalk niet gevonden";
    } else {
        auto* barItem = new QGraphicsPixmapItem(bar, m_hud);
        barItem->setTransformationMode(Qt::SmoothTransformation);
        barItem->setScale(kHudWidth / bar.width());
    }
    addHudIcon("Heart", kHeartX);
    addHudIcon("Coins", kCoinsX);
    addHudIcon("Skull", kSkullX);

    m_hudLives = addHudText(kLivesX, 14, Qt::white);
    m_hudGold = addHudText(kGoldX, 14, Qt::white);
    m_hudWave = addHudText(kWaveX, 11, kHudGoldColor);
}

void GameView::addHudIcon(const QString& name, double centerX)
{
    const QPixmap picture(QString(":/assets/hud/Hud-%1.png").arg(name));
    if (picture.isNull()) {
        qWarning() << "Icoon van de statusbalk niet gevonden:" << name;
        return;
    }
    auto* icon = new QGraphicsPixmapItem(picture, m_hud);
    icon->setTransformationMode(Qt::SmoothTransformation);
    icon->setOffset(-picture.width() / 2.0, -picture.height() / 2.0);
    icon->setScale(kHudIconSize / picture.height());
    icon->setPos(centerX, kHudMiddle);
}

QGraphicsSimpleTextItem* GameView::addHudText(double x, int pixelSize, const QColor& color)
{
    QFont font("Arial");
    font.setPixelSize(pixelSize);
    font.setBold(true);
    auto* text = new QGraphicsSimpleTextItem("0", m_hud);   // met een cijfer erin is de hoogte al gekend
    text->setFont(font);
    text->setBrush(color);
    text->setPos(x, kHudMiddle - text->boundingRect().height() / 2.0);
    return text;
}

void GameView::updateHud()
{
    if (m_hud == nullptr) {
        return;
    }
    m_hudLives->setText(QString::number(int(m_game.player().lives())));
    m_hudGold->setText(QString::number(m_game.player().gold()));
    m_hudWave->setText(QString("WAVE %1/%2").arg(static_cast<int>(m_game.waves().currentWave())).arg(totalWaves()));
}

} // namespace ktd
