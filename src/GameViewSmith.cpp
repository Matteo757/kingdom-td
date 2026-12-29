#include "ktd/GameView.h"

#include <QBrush>
#include <QDebug>
#include <QPainterPath>
#include <QPen>
#include <algorithm>
#include <cmath>
#include <numbers>
#include "ktd/GameFont.h"
#include "ktd/Smith.h"

namespace ktd {

namespace {

constexpr double kSmithScale = 0.18;         // de Smid is ca. 220 px hoog; een soldaat heeft 0.14
constexpr double kBarLeft = 140.0;           // rechts naast de spreukenbalk
constexpr double kHealthWidth = 32.0;
constexpr double kHealthHeight = 5.0;
constexpr double kHealthGap = 5.0;           // tussen zijn hoofd en de levensbalk
constexpr double kRingWidth = 38.0;
constexpr double kFootLift = 3.0;            // zijn voeten staan iets boven de onderkant van het beeld
constexpr double kGrabMargin = 4.0;          // je mag een beetje naast hem klikken
constexpr double kWaveTime = 0.4;            // zo lang duurt de schokgolf van de hamerslag
constexpr double kFlatten = 0.5;             // een cirkel die op de grond ligt, zie je schuin

constexpr double kPriceSize = 12.0;
constexpr double kPriceLift = 8.0;           // het midden van de prijs boven de onderkant van het portret

constexpr int kStarCount = 3;
constexpr double kStarTurn = 5.0;            // hoe snel de sterren draaien (radialen per seconde)

const QColor kGold(255, 215, 90);
const QColor kTooExpensive(255, 125, 110);
const QColor kHealthy(90, 210, 70);
const QColor kWounded(240, 170, 40);
const QColor kCritical(225, 50, 40);

QPainterPath star(const QPointF& center, double radius)
{
    QPainterPath path;
    for (int i = 0; i < 10; ++i) {
        const double angle = i * std::numbers::pi / 5.0 - std::numbers::pi / 2.0;
        const double r = i % 2 == 0 ? radius : radius * 0.45;
        const QPointF point = center + QPointF(r * std::cos(angle), r * std::sin(angle));
        if (i == 0) {
            path.moveTo(point);
        } else {
            path.lineTo(point);
        }
    }
    path.closeSubpath();
    return path;
}

} // namespace


void GameView::createSmith()
{
    m_smithFrames = loadUnitFrames(":/assets/smith/Smith-", kSmithScale);
    m_slamFrames = loadFrames(":/assets/smith/Smith-SlamRight", kSmithScale);
    const UnitFrames& f = m_smithFrames;
    if (f.walkRight.empty() || f.walkDown.empty() || f.walkUp.empty() || f.attack.empty() || f.death.empty() || m_slamFrames.empty()) {
        qWarning() << "Sprites van de Smid niet gevonden: hij is onzichtbaar en kan niet gekozen worden";
        return;
    }
    createSoldierSprite(m_smithAnim, m_smithFrames, 0.0);
    m_smithAnim.sprite->setVisible(false);   // tot de speler hem koopt
    m_smithAnim.framesPerBlow = static_cast<int>(std::lround(Smith::kHitInterval * kUnitFps));

    const double ringHeight = kRingWidth * kFlatten;
    m_smithRing = m_scene->addEllipse(-kRingWidth / 2, -ringHeight / 2, kRingWidth, ringHeight, QPen(kGold, 2.5));
    m_smithRing->setZValue(3.9);         // op de grond, onder alle figuren
    m_smithRing->setVisible(false);
    QColor aura = kGold;
    aura.setAlpha(35);
    m_smithAura = m_scene->addEllipse(-Smith::kAuraRadius, -Smith::kAuraRadius, 2 * Smith::kAuraRadius, 2 * Smith::kAuraRadius,
                                      QPen(kGold, 1.5, Qt::DashLine), aura);
    m_smithAura->setZValue(-1);
    m_smithAura->setVisible(false);
    m_slamWave = m_scene->addEllipse(0, 0, 0, 0);
    m_slamWave->setZValue(3.8);
    m_slamWave->setVisible(false);

    m_smithHealth = m_scene->addRect(0, 0, kHealthWidth, kHealthHeight, QPen(QColor(40, 20, 10), 1), QColor(70, 30, 25));
    m_smithHealth->setZValue(6);
    m_smithHealth->setVisible(false);
    m_smithHealthFill = new QGraphicsRectItem(m_smithHealth);
    m_smithHealthFill->setPen(Qt::NoPen);

    m_smithBar = createSlotBar(kBarLeft, m_smithButtons, {":/assets/hud/Hud-SmithPortrait.png", ":/assets/hud/Hud-SmithSlam.png"},
                               {QString("De Smid kopen voor %1 goud").arg(Smith::kPrice), "Hamerslag: verdooft alle vijanden rond de Smid"});
    m_smithPrice = new QGraphicsSimpleTextItem(QString::number(Smith::kPrice), m_smithBar);
    m_smithPrice->setFont(gameFont(kPriceSize));
    const QRectF portrait = m_smithButtons[0].slot;
    centerText(m_smithPrice, {portrait.center().x(), portrait.bottom() - kPriceLift});
    // Een donker plaatje erachter, anders valt de prijs weg op zijn baard. Het verdwijnt samen met de prijs.
    QPainterPath plate;
    plate.addRoundedRect(m_smithPrice->boundingRect().adjusted(-4, 1, 4, -1), 4, 4);
    auto* plateItem = new QGraphicsPathItem(plate, m_smithPrice);
    plateItem->setFlag(QGraphicsItem::ItemStacksBehindParent);
    plateItem->setPen(Qt::NoPen);
    plateItem->setBrush(QColor(35, 18, 10, 215));
    updateSmithBar();
}


void GameView::updateSmith(double dt)
{
    if (m_smithAnim.sprite == nullptr || m_game.isPaused()) {
        return;
    }
    if (m_game.smith() == nullptr) {
        updateSmithBar();
        return;
    }
    const Smith& smith = *m_game.smith();
    const Vec2 p = smith.position();
    const bool alive = smith.body().alive();
    if (!alive) {
        showDyingSoldier(m_smithAnim, dt);
        selectSmith(false);
    } else if (smith.isSlamming()) {
        const auto count = static_cast<double>(m_slamFrames.size());
        const std::size_t index = std::min(static_cast<std::size_t>(smith.slamProgress() * count), m_slamFrames.size() - 1);
        showFrame(m_smithAnim.sprite, m_slamFrames[index], m_smithAnim.facingLeft);
    } else {
        showLivingSoldier(m_smithAnim, smith.body(), p, dt);
    }

    m_smithRing->setPos(p.x, p.y - kFootLift);
    m_smithAura->setPos(p.x, p.y);
    const double height = static_cast<double>(m_smithFrames.walkRight.front().height()) / kSpriteSupersample;
    m_smithHealth->setVisible(alive);
    m_smithHealth->setPos(p.x - kHealthWidth / 2, p.y - height - kHealthGap - kHealthHeight);
    const double health = smith.body().health() / Smith::kHealth;
    m_smithHealthFill->setRect(0.5, 0.5, (kHealthWidth - 1.0) * health, kHealthHeight - 1.0);
    m_smithHealthFill->setBrush(health > 0.6 ? kHealthy : health > 0.3 ? kWounded : kCritical);

    updateSlamWave(dt);
    updateSmithBar();
}


void GameView::updateSmithBar()
{
    if (m_game.smith() == nullptr) {
        // Zolang hij niet gekocht is, is zijn hamerslag donker, en zijn portret ook als er te weinig goud is.
        const bool affordable = m_game.canBuySmith();
        m_smithPrice->setBrush(affordable ? kGold : kTooExpensive);
        showCharge(m_smithButtons[0], affordable ? 1.0 : 0.0);
        showCharge(m_smithButtons[1], 0.0);
        return;
    }
    const Smith& smith = *m_game.smith();
    showCharge(m_smithButtons[0], smith.respawnCharge());
    showCharge(m_smithButtons[1], smith.body().alive() ? smith.slamCharge() : 0.0);
}


void GameView::buySmith()
{
    if (!m_game.buySmith()) {
        return;
    }
    m_smithAnim.distance = m_game.smith()->body().distance();
    m_smithAnim.sprite->setVisible(true);
    m_smithPrice->setVisible(false);
    if (m_smithButtons[0].picture != nullptr) {
        m_smithButtons[0].picture->setToolTip("De Smid: klik op hem en daarna op de weg");
    }
    updateSmith(0.0);
    emit soundNeeded(Sound::Coins);
    emit goldChanged(m_game.player().gold());
}


void GameView::updateSlamWave(double dt)
{
    const Smith& smith = *m_game.smith();
    if (smith.slamCount() != m_slamsSeen) {
        m_slamsSeen = smith.slamCount();
        m_slamWaveTime = 0.0;
        m_slamWave->setPos(smith.position().x, smith.position().y);
        m_slamWave->setVisible(true);
        emit soundNeeded(Sound::Slam);
    } else if (m_slamWave->isVisible()) {
        m_slamWaveTime += dt;
    }
    const double progress = m_slamWaveTime / kWaveTime;
    if (progress >= 1.0) {
        m_slamWave->setVisible(false);
        return;
    }
    const double radius = Smith::kSlamRadius * (0.2 + 0.8 * progress);
    m_slamWave->setRect(-radius, -radius * kFlatten, 2 * radius, 2 * radius * kFlatten);
    m_slamWave->setPen(QPen(QColor(255, 240, 200), 7.0 * (1.0 - progress) + 1.0));
    m_slamWave->setBrush(QColor(210, 170, 110, 90));
    m_slamWave->setOpacity(1.0 - progress);
}


bool GameView::clickSmith(const QPointF& scenePos)
{
    if (m_smithAnim.sprite == nullptr) {
        return false;
    }
    if (m_smithBar->contains(m_smithBar->mapFromScene(scenePos))) {
        const QPointF pos = m_smithBar->mapFromScene(scenePos);
        if (m_smithButtons[0].slot.contains(pos) && m_game.smith() == nullptr) {
            buySmith();
        } else if (m_smithButtons[0].slot.contains(pos)) {
            selectSmith(!m_smithSelected);
        } else if (m_smithButtons[1].slot.contains(pos)) {
            m_game.slamSmith();
        }
        return true;
    }
    if (m_game.smith() == nullptr) {
        return false;
    }
    const QRectF body = m_smithAnim.sprite->sceneBoundingRect().adjusted(-kGrabMargin, -kGrabMargin, kGrabMargin, kGrabMargin);
    if (m_game.smith()->body().alive() && body.contains(scenePos)) {
        selectSmith(!m_smithSelected);
        return true;
    }
    if (!m_smithSelected) {
        return false;
    }
    // Hij is gekozen. Een klik op de weg stuurt hem erheen; een klik ergens anders doet gewoon wat ze altijd doet.
    const bool sent = m_game.moveSmith({scenePos.x(), scenePos.y()});
    m_smithSent = m_smithSent || sent;
    selectSmith(false);
    return sent;
}


void GameView::selectSmith(bool selected)
{
    if (m_smithAnim.sprite == nullptr || selected == m_smithSelected || (selected && (m_game.smith() == nullptr || !m_game.smith()->body().alive()))) {
        return;
    }
    if (selected) {
        endFlagPlacement();
        disarmSpell();
    }
    m_smithSelected = selected;
    m_smithRing->setVisible(selected);
    m_smithAura->setVisible(selected);
    m_smithButtons[0].glow->setVisible(selected);
    m_roadHighlight->setVisible(selected);
}


// Boven het hoofd van een verdoofde vijand draaien enkele sterren. Ze hangen aan zijn sprite en verdwijnen er ook mee.
void GameView::updateStars(EnemyAnim& anim, bool stunned, double dt)
{
    if (!stunned) {
        if (anim.stars != nullptr) {
            anim.stars->setVisible(false);
        }
        return;
    }
    if (anim.stars == nullptr) {
        anim.stars = new QGraphicsPathItem(anim.sprite);
        anim.stars->setPen(QPen(QColor(120, 70, 0), 1.5));
        anim.stars->setBrush(QColor(255, 225, 70));
        anim.stars->setPos(0, -anim.frames->walkRight.front().height() - 4.0);
    }
    if (!anim.stars->isVisible()) {
        anim.stars->setVisible(true);
    }
    const double turned = anim.stars->data(0).toDouble() + kStarTurn * dt;
    anim.stars->setData(0, turned);
    const double width = 0.3 * anim.frames->walkRight.front().height();
    QPainterPath path;
    for (int i = 0; i < kStarCount; ++i) {
        const double angle = turned + i * 2.0 * std::numbers::pi / kStarCount;
        path.addPath(star({width * std::cos(angle), 0.3 * width * std::sin(angle)}, 7.0));
    }
    anim.stars->setPath(path);
}

} // namespace ktd
