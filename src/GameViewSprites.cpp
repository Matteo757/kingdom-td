#include "ktd/SpriteFrames.h"

#include <QGraphicsEllipseItem>
#include <QPen>
#include <QRadialGradient>
#include <QTransform>

namespace ktd {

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


void addShadow(QGraphicsPixmapItem* sprite, double width, double lift)
{
    // Een cirkel die platgedrukt wordt, zodat het verloop ook ovaal is. Als kind verdwijnt de schaduw samen met de sprite.
    const double r = width / 2.0;
    QRadialGradient gradient(0, 0, r);
    gradient.setColorAt(0.0, QColor(0, 0, 0, 130));
    gradient.setColorAt(0.6, QColor(0, 0, 0, 90));
    gradient.setColorAt(1.0, QColor(0, 0, 0, 0));
    auto* shadow = new QGraphicsEllipseItem(-r, -r, 2 * r, 2 * r, sprite);
    shadow->setPen(Qt::NoPen);
    shadow->setBrush(gradient);
    shadow->setTransform(QTransform::fromScale(1.0, 0.4));
    shadow->setPos(0, -lift);
    shadow->setFlag(QGraphicsItem::ItemStacksBehindParent);
}


void showFrame(QGraphicsPixmapItem* sprite, const QPixmap& frame, bool mirror)
{
    sprite->setPixmap(frame);
    sprite->setOffset(-frame.width() / 2.0, -frame.height());
    sprite->setTransform(QTransform::fromScale(mirror ? -1.0 : 1.0, 1.0));
}

} // namespace ktd
