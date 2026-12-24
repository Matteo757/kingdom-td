#include "ktd/SpriteFrames.h"

#include <QTransform>

namespace ktd {

namespace {

constexpr int kSpriteSupersample = 2;   // sprite wordt 2x zo groot voorgeschaald voor een scherper beeld

// Laadt Naam01.png, Naam02.png, ... tot het eerste ontbrekende nummer, vooraf geschaald voor een scherp beeld.
std::vector<QPixmap> loadFrames(const QString& base, double scale)
{
    std::vector<QPixmap> frames;
    for (int i = 1;; ++i) {
        const QPixmap pixmap(QString("%1%2.png").arg(base).arg(i, 2, 10, QChar('0')));
        if (pixmap.isNull()) {
            break;
        }
        frames.push_back(pixmap.scaledToWidth(int(pixmap.width() * scale * kSpriteSupersample), Qt::SmoothTransformation));
    }
    return frames;
}

} // namespace


UnitFrames loadUnitFrames(const QString& base, double scale)
{
    UnitFrames frames;
    frames.walkRight = loadFrames(base + "WalkRight", scale);
    frames.walkDown = loadFrames(base + "WalkDown", scale);
    frames.walkUp = loadFrames(base + "WalkUp", scale);
    frames.attack = loadFrames(base + "AttackRight", scale);
    frames.death = loadFrames(base + "DeathRight", scale);
    return frames;
}


void prepareSprite(QGraphicsPixmapItem* sprite)
{
    sprite->setTransformationMode(Qt::SmoothTransformation);
    sprite->setScale(1.0 / kSpriteSupersample);
}


void showFrame(QGraphicsPixmapItem* sprite, const QPixmap& frame, bool mirror)
{
    sprite->setPixmap(frame);
    sprite->setOffset(-frame.width() / 2.0, -frame.height());
    sprite->setTransform(QTransform::fromScale(mirror ? -1.0 : 1.0, 1.0));
}

} // namespace ktd
