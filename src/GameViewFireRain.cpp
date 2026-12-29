#include "ktd/GameView.h"

#include <QDebug>
#include <QRandomGenerator>
#include <algorithm>
#include <cmath>
#include <numbers>
#include "ktd/Fireball.h"

namespace ktd {

namespace {

// De vuurregen is alleen beeld: Game heeft de schade al gegeven op het moment van de klik. Daarom valt de eerste bal meteen
// en snel; de andere volgen kort daarna, verspreid over het gebied dat schade kreeg.
constexpr int kBallCount = 7;
constexpr double kBallInterval = 0.08;        // tijd tussen twee ballen (s)
constexpr double kFallTime = 0.25;
constexpr double kFallHeight = 240.0;         // zo hoog boven de grond verschijnt een bal
constexpr double kBallFps = 14.0;
constexpr double kImpactTime = 0.45;
constexpr double kScorchTime = 3.5;           // zo lang blijft een brandplek liggen ...
constexpr double kScorchFade = 0.5;           // ... en vanaf de helft vervaagt ze
constexpr double kSpread = 0.75;              // hoe ver van het midden de ballen vallen, als deel van de straal

// Breedte op de kaart, in scenepixels.
constexpr double kBallWidth = 38.0;
constexpr double kImpactWidth = 78.0;
constexpr double kScorchWidth = 58.0;

constexpr double kGroundLayer = 0.5;          // de brandplek ligt op de grond, onder torens en vijanden
constexpr double kAirLayer = 11.0;            // boven de kogels

std::vector<QPixmap> loadFireFrames(const QString& name, double width)
{
    const QString base = ":/assets/fire/Fire-" + name;
    const QPixmap first(base + "01.png");
    if (first.isNull()) {
        qWarning() << "Sprite van de vuurregen niet gevonden:" << name;
        return {};
    }
    return loadFrames(base, width / first.width());
}

} // namespace


void GameView::loadFireRainSprites()
{
    m_fireFrames.ball = loadFireFrames("Ball", kBallWidth);
    m_fireFrames.impact = loadFireFrames("Impact", kImpactWidth);
    m_fireFrames.scorch = loadFireFrames("Scorch", kScorchWidth);
}


void GameView::startFireRain(const QPointF& center)
{
    if (m_fireFrames.ball.empty() || m_fireFrames.impact.empty() || m_fireFrames.scorch.empty()) {
        return;
    }
    QRandomGenerator& random = *QRandomGenerator::global();
    const double turn = random.bounded(2.0 * std::numbers::pi);
    for (int i = 0; i < kBallCount; ++i) {
        // De eerste bal valt in het midden, de rest in een kring eromheen, met wat toeval in de afstand.
        const double angle = turn + i * 2.0 * std::numbers::pi * 2.0 / (kBallCount - 1) + (i > (kBallCount - 1) / 2 ? 0.5 : 0.0);
        const double distance = i == 0 ? 0.0 : Fireball::kRadius * kSpread * (0.6 + random.bounded(0.4));
        FireDrop drop;
        drop.target = center + QPointF(distance * std::cos(angle), distance * std::sin(angle));
        drop.time = -i * kBallInterval;   // negatief: deze bal moet nog vertrekken
        m_fireDrops.push_back(drop);
    }
}


void GameView::updateFireRain(double dt)
{
    if (m_game.isPaused()) {
        return;
    }
    for (auto it = m_fireDrops.begin(); it != m_fireDrops.end();) {
        it->time += dt;
        if (it->time >= kFallTime + kScorchTime) {
            delete it->scorch;
            it = m_fireDrops.erase(it);
        } else {
            showFireDrop(*it);
            ++it;
        }
    }
}


// Toont een bal op het moment drop.time: eerst valt hij, dan is er de inslag en blijft er een brandplek achter.
void GameView::showFireDrop(FireDrop& drop)
{
    if (drop.time < 0.0) {
        return;
    }
    const auto addSprite = [this, &drop](double layer) {
        QGraphicsPixmapItem* sprite = m_scene->addPixmap(QPixmap());
        prepareSprite(sprite);
        sprite->setPos(drop.target);
        sprite->setZValue(layer);
        return sprite;
    };

    if (drop.time < kFallTime) {
        if (drop.sprite == nullptr) {
            drop.sprite = addSprite(kAirLayer);
            emit soundNeeded(Sound::FireFall);
        }
        const std::size_t index = static_cast<std::size_t>(drop.time * kBallFps) % m_fireFrames.ball.size();
        showFrame(drop.sprite, m_fireFrames.ball[index], false);
        drop.sprite->setPos(drop.target - QPointF(0, kFallHeight * (1.0 - drop.time / kFallTime)));
        return;
    }

    const double landed = drop.time - kFallTime;
    if (drop.scorch == nullptr) {
        const QPixmap& picture = m_fireFrames.scorch.front();
        drop.scorch = addSprite(kGroundLayer);
        emit soundNeeded(Sound::FireHit);
        drop.scorch->setPixmap(picture);
        drop.scorch->setOffset(-picture.width() / 2.0, -picture.height() / 2.0);   // plat op de grond, dus rond het midden
    }
    drop.scorch->setOpacity(std::min(1.0, (1.0 - landed / kScorchTime) / (1.0 - kScorchFade)));

    if (landed < kImpactTime) {
        if (drop.sprite == nullptr) {
            drop.sprite = addSprite(kAirLayer);   // bij een trage tick kan de val overgeslagen zijn
        }
        const std::vector<QPixmap>& frames = m_fireFrames.impact;
        const std::size_t index = static_cast<std::size_t>(landed / kImpactTime * static_cast<double>(frames.size()));
        showFrame(drop.sprite, frames[std::min(index, frames.size() - 1)], false);
        drop.sprite->setPos(drop.target);
    } else {
        delete drop.sprite;
        drop.sprite = nullptr;
    }
}

} // namespace ktd
