#include "ktd/GameView.h"

#include <QDebug>
#include <algorithm>
#include "ktd/SlotMenu.h"

namespace ktd {

namespace {

constexpr double kStartSize = 0.6;      // een explosie begint op 60% van haar grootte ...
constexpr double kGrowPart = 0.35;      // ... en is volgroeid na 35% van haar duur
constexpr double kFadePart = 0.6;       // vanaf 60% van haar duur vervaagt ze
constexpr double kHitLift = 8.0;        // een kogel mikt op de voeten; de inslag tonen we op het lichaam
constexpr double kFireballTime = 0.5;

// Hoe de inslag van een kogel eruitziet: breedte in sceneruimte, duur in seconden en dekking (1 = niet doorzichtig).
struct HitStyle {
    const char* name;
    double width;
    double duration;
    double opacity;
};

bool hitStyle(TowerType type, HitStyle& out)
{
    switch (type) {
    case TowerType::Archer:    out = {"Arrow",      20.0, 0.15, 1.0}; return true;   // klein en kort: boogschutters schieten vaak
    case TowerType::Mage:      out = {"Mage",       48.0, 0.30, 1.0}; return true;
    case TowerType::Cannon:    out = {"Cannonball", 50.0, 0.30, 1.0}; return true;
    case TowerType::Artillery: out = {"Rocket",     95.0, 0.45, 0.8}; return true;   // iets smaller dan het gebied dat schade krijgt (120)
    case TowerType::Barracks:  return false;
    }
    return false;
}

} // namespace


void GameView::loadEffectSprites()
{
    for (TowerType type : kBuildableTowers) {
        HitStyle style;
        if (!hitStyle(type, style)) {
            continue;
        }
        const QString base = QString(":/assets/explosions/Explosion-%1").arg(style.name);
        const QPixmap first(base + "01.png");
        if (first.isNull()) {
            qWarning() << "Explosie niet gevonden:" << base;
            continue;
        }
        m_hitFrames[type] = loadFrames(base, style.width / first.width());
    }
}


void GameView::showHit(TowerType source, const QPointF& position)
{
    HitStyle style;
    if (hitStyle(source, style)) {
        addEffect(source, position - QPointF(0, kHitLift), style.width, style.duration, style.opacity);
    }
}


void GameView::showFireball(const QPointF& center)
{
    addEffect(TowerType::Artillery, center, 2 * Fireball::kRadius, kFireballTime, 1.0);   // zo breed als het gebied dat schade krijgt
}


void GameView::addEffect(TowerType look, const QPointF& center, double width, double duration, double opacity)
{
    const auto found = m_hitFrames.find(look);
    if (found == m_hitFrames.end()) {
        return;
    }
    Effect effect;
    effect.frames = &found->second;
    effect.duration = duration;
    effect.opacity = opacity;
    effect.scale = width / found->second.front().width();
    effect.sprite = m_scene->addPixmap(QPixmap());
    effect.sprite->setTransformationMode(Qt::SmoothTransformation);
    effect.sprite->setPos(center);
    effect.sprite->setZValue(11);   // boven de kogels
    drawEffect(effect);
    m_effects.push_back(effect);
}


void GameView::updateEffects(double dt)
{
    if (m_game.isPaused()) {
        return;
    }
    for (auto it = m_effects.begin(); it != m_effects.end();) {
        it->time += dt;
        if (it->time >= it->duration) {
            delete it->sprite;
            it = m_effects.erase(it);
        } else {
            drawEffect(*it);
            ++it;
        }
    }
}


void GameView::drawEffect(const Effect& effect)
{
    const double progress = effect.time / effect.duration;   // 0..1
    const std::vector<QPixmap>& frames = *effect.frames;
    const std::size_t index = std::min(static_cast<std::size_t>(progress * static_cast<double>(frames.size())), frames.size() - 1);
    const double size = kStartSize + (1.0 - kStartSize) * std::min(progress / kGrowPart, 1.0);

    effect.sprite->setPixmap(frames[index]);
    effect.sprite->setOffset(-frames[index].width() / 2.0, -frames[index].height() / 2.0);
    effect.sprite->setScale(effect.scale * size);
    effect.sprite->setOpacity(effect.opacity * std::min(1.0, (1.0 - progress) / (1.0 - kFadePart)));
}

} // namespace ktd
