#include "ktd/GameView.h"

#include <QBrush>
#include <QPen>
#include <QPixmap>
#include <algorithm>
#include <map>
#include "ktd/GameFont.h"

namespace ktd {

// Wijs je de wave-knop aan, dan toont een plaatje ernaast welke vijanden de volgende wave brengt en hoeveel.

namespace {

constexpr double kPadding = 8.0;
constexpr double kPictureSize = 32.0;      // elke vijand past in een vierkant van deze grootte
constexpr double kPictureGap = 3.0;        // tussen de vijand en zijn aantal
constexpr double kEntryGap = 10.0;         // tussen twee soorten
constexpr double kButtonGap = 8.0;         // tussen de knop en het plaatje
constexpr double kPreviewLayer = 32.0;     // boven de balken, onder de menu's

const QColor kTitleColor(255, 215, 90);
const QColor kCountColor(255, 235, 200);

} // namespace


void GameView::updateWavePreview(const QPointF& scenePos)
{
    const bool pointed = m_waveButton->isVisible() && !m_game.isPaused()
        && m_waveButton->contains(m_waveButton->mapFromScene(scenePos));
    if (!pointed) {
        hideWavePreview();
    } else if (m_wavePreview == nullptr) {
        showWavePreview();
    }
}


void GameView::hideWavePreview()
{
    delete m_wavePreview;   // samen met alles wat erop staat
    m_wavePreview = nullptr;
}


void GameView::showWavePreview()
{
    const Wave* wave = m_game.waves().nextWave();
    if (wave == nullptr) {
        return;
    }
    std::map<EnemyType, int> counts;
    for (const EnemyType type : wave->enemies) {
        ++counts[type];
    }

    m_wavePreview = m_scene->addRect(0, 0, 0, 0, QPen(QColor(200, 150, 50), 1), QBrush(QColor(45, 26, 15, 235)));
    m_wavePreview->setZValue(kPreviewLayer);

    const auto addText = [this](const QString& text, double pixelSize, const QColor& color) {
        auto* item = new QGraphicsSimpleTextItem(text, m_wavePreview);
        item->setFont(gameFont(pixelSize));
        item->setBrush(color);
        return item;
    };
    QGraphicsSimpleTextItem* title = addText(QString(counts.contains(EnemyType::StoneGolem) ? "Wave %1: eindbaas!" : "Wave %1").arg(m_game.waves().currentWave() + 1), 13, kTitleColor);
    title->setPos(kPadding, kPadding / 2);

    const double top = title->pos().y() + title->boundingRect().height() + 2.0;
    double x = kPadding;
    for (const auto& [type, count] : counts) {
        const auto frames = m_enemyFrames.find(type);
        if (frames != m_enemyFrames.end()) {
            const QPixmap& picture = frames->second.walkRight.front();
            auto* item = new QGraphicsPixmapItem(picture, m_wavePreview);
            item->setTransformationMode(Qt::SmoothTransformation);
            const double scale = kPictureSize / std::max(picture.width(), picture.height());
            item->setScale(scale);
            item->setPos(x + (kPictureSize - picture.width() * scale) / 2, top + (kPictureSize - picture.height() * scale) / 2);
        }
        x += kPictureSize + kPictureGap;
        QGraphicsSimpleTextItem* number = addText(QString::number(count), 13, kCountColor);
        number->setPos(x, top + (kPictureSize - number->boundingRect().height()) / 2);
        x += number->boundingRect().width() + kEntryGap;
    }

    const QSizeF size(std::max(x - kEntryGap, title->boundingRect().width() + kPadding) + kPadding, top + kPictureSize + kPadding);
    m_wavePreview->setRect(QRectF(QPointF(), size));
    // Rechts van de knop, of links als daar geen plaats is, en altijd helemaal in beeld.
    const QRectF field = m_scene->sceneRect();
    const double radius = m_waveButton->rect().width() / 2;
    const double right = m_waveButton->x() + radius + kButtonGap;
    const bool fits = right + size.width() <= field.right();
    m_wavePreview->setPos(fits ? right : m_waveButton->x() - radius - kButtonGap - size.width(),
                          std::clamp(m_waveButton->y() - size.height() / 2, field.top(), field.bottom() - size.height()));
}

} // namespace ktd
