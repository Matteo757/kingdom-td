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

constexpr double kWaveButtonWidth = 132.0;
constexpr double kWaveButtonHeight = 50.0;
constexpr double kWaveButtonPathOffset = 70.0;   // px langs het pad vanaf het begin
constexpr double kWaveButtonLift = 55.0;         // px boven het pad, zodat de eerste vijanden zichtbaar blijven
constexpr double kPauseButtonSize = 40.0;
constexpr double kHudMargin = 10.0;     // afstand tot de rand van de kaart
constexpr double kHudPadding = 8.0;     // ruimte tussen de rand van het paneel en de inhoud
constexpr double kHudRowHeight = 22.0;
constexpr double kHudRowGap = 6.0;
constexpr double kHudWidth = 160.0;
constexpr double kHudIconSize = 16.0;
const QColor kHudBackground(0, 0, 0, 165);      // donker en half doorzichtig
const QColor kHudBorder(255, 255, 255, 50);
const QColor kHudGoldColor(255, 225, 90);       // dezelfde gele kleur als de Start Wave-knop

} // namespace


void GameView::createWaveButton()
{
    QPainterPath shape;
    shape.addRoundedRect(-kWaveButtonWidth / 2, -kWaveButtonHeight / 2, kWaveButtonWidth, kWaveButtonHeight, 10, 10);
    m_waveButton = m_scene->addPath(shape, QPen(Qt::white, 3), QBrush(QColor(46, 140, 60)));
    m_waveButton->setZValue(15);
    m_waveButton->setCursor(Qt::PointingHandCursor);

    // Bij het begin van het pad, iets erboven, binnen de scene.
    const Vec2 start = m_game.path().pointAt(kWaveButtonPathOffset);
    const QRectF bounds = m_scene->sceneRect();
    m_waveButton->setPos(
        std::clamp(start.x, bounds.left() + kWaveButtonWidth / 2 + 4, bounds.right() - kWaveButtonWidth / 2 - 4),
        std::clamp(start.y - kWaveButtonLift, bounds.top() + kWaveButtonHeight / 2 + 4, bounds.bottom() - kWaveButtonHeight / 2 - 4));

    QFont titleFont("Arial", 13, QFont::Bold);
    QFont subFont("Arial", 10, QFont::Bold);
    m_waveTitle = new QGraphicsSimpleTextItem(m_waveButton);
    m_waveTitle->setFont(titleFont);
    m_waveTitle->setBrush(Qt::white);
    m_waveSub = new QGraphicsSimpleTextItem(m_waveButton);
    m_waveSub->setFont(subFont);
    m_waveSub->setBrush(QColor(255, 225, 90));
    m_waveBar = new QGraphicsRectItem(m_waveButton);
    m_waveBar->setPen(Qt::NoPen);
    m_waveBar->setBrush(QColor(255, 225, 90));

    updateWaveButton();
}

void GameView::updateWaveButton()
{
    if (m_waveButton == nullptr) {
        return;
    }
    const bool available = m_game.canStartNextWave();
    m_waveButton->setVisible(available);
    if (!available) {
        return;
    }

    const WaveManager& waves = m_game.waves();
    const bool first = waves.firstWavePending();
    m_waveTitle->setText(first ? "Start Wave" : "Next Wave");
    const QRectF title = m_waveTitle->boundingRect();

    if (first) {
        // Eerste wave: geen bonus en geen timer.
        m_waveSub->setVisible(false);
        m_waveBar->setVisible(false);
        m_waveTitle->setPos(-title.width() / 2, -title.height() / 2);
        return;
    }

    const int secondsLeft = static_cast<int>(std::floor(waves.timeUntilNextWave()));
    m_waveSub->setText(QString("+%1 goud  (%2s)").arg(waves.earlyBonus()).arg(secondsLeft));
    m_waveSub->setVisible(true);
    m_waveTitle->setPos(-title.width() / 2, -kWaveButtonHeight / 2 + 4);
    const QRectF sub = m_waveSub->boundingRect();
    m_waveSub->setPos(-sub.width() / 2, -kWaveButtonHeight / 2 + 4 + title.height() - 3);

    // Balkje onderin: vol bij 60 goud (20 s over), leeg bij 0.
    const double window = static_cast<double>(kMaxEarlyBonus) / kEarlyBonusPerSecond;
    const double fraction = std::clamp(waves.timeUntilNextWave() / window, 0.0, 1.0);
    m_waveBar->setRect(-kWaveButtonWidth / 2 + 8, kWaveButtonHeight / 2 - 9, (kWaveButtonWidth - 16) * fraction, 4);
    m_waveBar->setVisible(true);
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
    text->setPos(m_waveButton->pos() - QPointF(text->boundingRect().width() / 2, 40));
    text->setZValue(20);
    QTimer::singleShot(1200, this, [text]() { delete text; });
}


void GameView::createPauseButton()
{
    QPainterPath shape;
    shape.addRoundedRect(0, 0, kPauseButtonSize, kPauseButtonSize, 8, 8);
    m_pauseButton = m_scene->addPath(shape, QPen(kHudBorder, 1), QBrush(kHudBackground));
    m_pauseButton->setPos(m_scene->width() - kHudMargin - kPauseButtonSize, kHudMargin);
    m_pauseButton->setZValue(30);
    m_pauseButton->setCursor(Qt::PointingHandCursor);

    // Het pauzeteken: twee witte balkjes.
    for (const double x : {12.0, 23.0}) {
        auto* bar = new QGraphicsRectItem(x, 11, 5, 18, m_pauseButton);
        bar->setPen(Qt::NoPen);
        bar->setBrush(Qt::white);
    }
}


void GameView::createHud()
{
    const double height = 2 * kHudPadding + 2 * kHudRowHeight + kHudRowGap;

    QPainterPath panel;
    panel.addRoundedRect(0, 0, kHudWidth, height, 8, 8);
    m_hud = m_scene->addPath(panel, QPen(kHudBorder, 1), QBrush(kHudBackground));
    m_hud->setPos(kHudMargin, kHudMargin);
    m_hud->setZValue(30);   // boven alles, ook boven de torens en de Start Wave-knop

    const QFont rowFont("Arial", 13, QFont::Bold);
    const QFont waveFont("Arial", 12, QFont::Bold);
    const double row1 = kHudPadding;
    const double row2 = kHudPadding + kHudRowHeight + kHudRowGap;
    const double iconY = (kHudRowHeight - kHudIconSize) / 2.0;

    // Hartje: een pad in een vak van 16 x 16.
    QPainterPath heart;
    heart.moveTo(8, 15);
    heart.cubicTo(-2, 8, 2, -2, 8, 4);
    heart.cubicTo(14, -2, 18, 8, 8, 15);
    auto* heartItem = new QGraphicsPathItem(heart, m_hud);
    heartItem->setBrush(QColor(225, 45, 45));
    heartItem->setPen(QPen(QColor(110, 15, 15), 1.2));
    heartItem->setPos(kHudPadding, row1 + iconY);

    m_hudLives = new QGraphicsSimpleTextItem(m_hud);
    m_hudLives->setFont(rowFont);
    m_hudLives->setBrush(Qt::white);

    // Munt: een gele cirkel met een donkere rand en een kleinere cirkel erin.
    const double coinX = kHudPadding + 72.0;
    auto* coin = new QGraphicsEllipseItem(0, 0, kHudIconSize, kHudIconSize, m_hud);
    coin->setBrush(QColor(240, 190, 40));
    coin->setPen(QPen(QColor(120, 80, 10), 1.2));
    coin->setPos(coinX, row1 + iconY);
    auto* coinInner = new QGraphicsEllipseItem(4, 4, kHudIconSize - 8, kHudIconSize - 8, coin);
    coinInner->setBrush(QColor(255, 225, 90));
    coinInner->setPen(QPen(QColor(150, 105, 15), 1));

    m_hudGold = new QGraphicsSimpleTextItem(m_hud);
    m_hudGold->setFont(rowFont);
    m_hudGold->setBrush(Qt::white);

    m_hudWave = new QGraphicsSimpleTextItem(m_hud);
    m_hudWave->setFont(waveFont);
    m_hudWave->setBrush(kHudGoldColor);

    // De tekst staat verticaal in het midden van zijn rij; de hoogte hangt alleen van het lettertype af.
    const double rowTextY = row1 + (kHudRowHeight - m_hudLives->boundingRect().height()) / 2.0;
    m_hudLives->setPos(kHudPadding + kHudIconSize + 6.0, rowTextY);
    m_hudGold->setPos(coinX + kHudIconSize + 6.0, rowTextY);
    m_hudWave->setPos(kHudPadding, row2 + (kHudRowHeight - m_hudWave->boundingRect().height()) / 2.0);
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
