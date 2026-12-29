#include "ktd/MenuPanel.h"

#include <QDebug>
#include <QEvent>
#include <QPainter>
#include <algorithm>
#include <cmath>
#include "ktd/Game.h"
#include "ktd/GameFont.h"

namespace ktd {

namespace {

// Maten in pixels van de kaart (1024 x 576); arrange() schaalt ze naar het venster.
constexpr double kPanelWidth = 300.0;
constexpr double kPaddingTop = 72.0;       // onder het naamplaatje
constexpr double kPaddingBottom = 50.0;
constexpr double kGap = 8.0;
constexpr double kButtonWidth = 204.0;
constexpr double kButtonHeight = 52.0;
constexpr double kPictureButtonSize = 52.0;
constexpr double kMessageWidth = 200.0;
constexpr double kMessageHeight = 48.0;
constexpr int kStarCount = 3;
constexpr double kStarsWidth = 168.0;
constexpr double kStarsHeight = 54.0;
constexpr double kBannerWidth = 430.0;
constexpr double kBannerOverlap = 0.40;    // welk deel van de banier over het paneel hangt

// De plaats van de tekst, als deel van de afbeelding.
constexpr double kTitleMiddle = 0.083;     // hoogte van het naamplaatje, gemeten op Panel.png
constexpr double kBannerTextMiddle = 0.72; // hoogte van het lint, onder het schild

// Deze randen (in pixels van de afbeelding) houden hun vorm; alleen wat ertussen ligt, rekt uit.
constexpr double kPanelEdge = 135.0;
constexpr double kButtonEdge = 85.0;

const QColor kTextColor(255, 240, 205);
const QColor kTitleColor(255, 215, 90);
const QColor kButtonTextColor(60, 32, 14);

// Tekent een afbeelding in drie stukken: het eerste en het laatste houden hun vorm, het middelste vult de rest.
// 'edge' is de lengte van zo'n eindstuk in pixels van de afbeelding.
// Alles valt op hele pixels, anders is er een dun lijntje te zien waar twee stukken elkaar raken.
void drawStretched(QPainter& painter, const QRectF& area, const QPixmap& picture, double edge, Qt::Orientation direction)
{
    const QRectF target = area.toRect();
    painter.setRenderHint(QPainter::Antialiasing, false);
    const bool wide = direction == Qt::Horizontal;
    const double length = wide ? picture.width() : picture.height();
    const double scale = wide ? target.height() / picture.height() : target.width() / picture.width();
    const double targetLength = wide ? target.width() : target.height();
    const double from[] = {0.0, edge, length - edge, length};
    const double targetEdge = std::round(edge * scale);
    const double to[] = {0.0, targetEdge, targetLength - targetEdge, targetLength};
    for (int i = 0; i < 3; ++i) {
        const double size = from[i + 1] - from[i];
        const double targetSize = to[i + 1] - to[i];
        if (wide) {
            painter.drawPixmap(QRectF(target.left() + to[i], target.top(), targetSize, target.height()), picture,
                               QRectF(from[i], 0, size, picture.height()));
        } else {
            painter.drawPixmap(QRectF(target.left(), target.top() + to[i], target.width(), targetSize), picture,
                               QRectF(0, from[i], picture.width(), size));
        }
    }
}

} // namespace


QPixmap loadMenuPicture(const QString& name)
{
    const QPixmap picture(QString(":/assets/menu/%1.png").arg(name));
    if (picture.isNull()) {
        qWarning() << "Afbeelding van het menu niet gevonden:" << name;
    }
    return picture;
}

void drawMenuText(QPainter& painter, const QRectF& area, const QString& text, const QColor& color)
{
    painter.setPen(QColor(30, 15, 8));
    for (const QPointF offset : {QPointF(-1, 0), QPointF(1, 0), QPointF(0, -1), QPointF(0, 2)}) {
        painter.drawText(area.translated(offset), Qt::AlignCenter | Qt::TextWordWrap, text);
    }
    painter.setPen(color);
    painter.drawText(area, Qt::AlignCenter | Qt::TextWordWrap, text);
}


PictureButton::PictureButton(const QString& picture, const QString& text, QWidget* parent)
    : QPushButton(text, parent)
    , m_picture(loadMenuPicture(picture))
{
    setFocusPolicy(Qt::NoFocus);          // de toetsen blijven voor het speelveld: spatie hervat het spel
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover);           // opnieuw tekenen als de muis erop komt of weggaat
}

void PictureButton::setPicture(const QString& picture)
{
    m_picture = loadMenuPicture(picture);
    update();
}

void PictureButton::setTextSize(int pixelSize)
{
    setFont(gameFont(pixelSize));
}

void PictureButton::paintEvent(QPaintEvent*)
{
    if (m_picture.isNull()) {
        return;
    }
    // Eerst op een doorzichtig beeld, zodat het oplichten en donker worden alleen de knop zelf raakt.
    QPixmap image(size() * devicePixelRatioF());
    image.setDevicePixelRatio(devicePixelRatioF());
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHints(QPainter::SmoothPixmapTransform | QPainter::Antialiasing);
    if (text().isEmpty()) {
        painter.drawPixmap(QRectF(rect()), m_picture, QRectF(m_picture.rect()));
    } else {
        drawStretched(painter, QRectF(rect()), m_picture, kButtonEdge, Qt::Horizontal);
        painter.setFont(font());
        painter.setPen(kButtonTextColor);
        painter.drawText(rect(), Qt::AlignCenter, text());
    }
    if (isDown() || underMouse()) {
        painter.setCompositionMode(QPainter::CompositionMode_SourceAtop);
        painter.fillRect(rect(), isDown() ? QColor(0, 0, 0, 70) : QColor(255, 240, 180, 60));
    }
    painter.end();
    QPainter(this).drawPixmap(0, 0, image);
}


MenuPanel::MenuPanel(const QString& title, QWidget* parent)
    : QWidget(parent)
    , m_title(title)
    , m_wood(loadMenuPicture("Panel"))
{
    parent->installEventFilter(this);
    arrange();
}

void MenuPanel::setBanner(const QString& picture)
{
    m_banner = loadMenuPicture(picture);
    arrange();
}

void MenuPanel::setMessage(const QString& message)
{
    m_message = message;
    arrange();
}

void MenuPanel::setStars(int count)
{
    m_stars = count;
    m_fullStar = loadMenuPicture("Star-Full");
    m_emptyStar = loadMenuPicture("Star-Empty");
    arrange();
}

PictureButton* MenuPanel::addTextButton(const QString& text)
{
    m_buttons.push_back(new PictureButton("Button", text, this));
    arrange();
    return m_buttons.back();
}

PictureButton* MenuPanel::addPictureButton(const QString& picture)
{
    m_buttons.push_back(new PictureButton(picture, "", this));
    arrange();
    return m_buttons.back();
}

bool MenuPanel::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == parentWidget() && event->type() == QEvent::Resize) {
        arrange();
    }
    return QWidget::eventFilter(watched, event);
}

void MenuPanel::arrange()
{
    m_scale = std::min(parentWidget()->width() / kMapWidth, parentWidget()->height() / kMapHeight);

    const bool hasBanner = !m_banner.isNull();
    const double width = hasBanner ? kBannerWidth : kPanelWidth;
    const double bannerHeight = hasBanner ? kBannerWidth * m_banner.height() / m_banner.width() : 0.0;
    const double panelTop = bannerHeight * (1.0 - kBannerOverlap);
    const double middle = width / 2;

    double y = panelTop + kPaddingTop;
    const auto place = [&](double itemWidth, double itemHeight) {
        const QRectF area(middle - itemWidth / 2, y, itemWidth, itemHeight);
        y += itemHeight + kGap;
        return QRectF(area.topLeft() * m_scale, area.size() * m_scale);
    };
    if (m_stars > 0) {
        m_starsRect = place(kStarsWidth, kStarsHeight);
    }
    if (!m_message.isEmpty()) {
        m_messageRect = place(kMessageWidth, kMessageHeight);
    }
    for (PictureButton* button : m_buttons) {
        const bool pictureOnly = button->text().isEmpty();
        button->setGeometry(place(pictureOnly ? kPictureButtonSize : kButtonWidth,
                                  pictureOnly ? kPictureButtonSize : kButtonHeight).toRect());
        button->setTextSize(static_cast<int>(15 * m_scale));
    }
    const double height = y - kGap + kPaddingBottom;

    m_bannerRect = QRectF(0, 0, width * m_scale, bannerHeight * m_scale);
    m_panelRect = QRectF((middle - kPanelWidth / 2) * m_scale, panelTop * m_scale, kPanelWidth * m_scale, (height - panelTop) * m_scale);
    const QSize size = (QSizeF(width, height) * m_scale).toSize();
    setGeometry(QRect(QPoint((parentWidget()->width() - size.width()) / 2, (parentWidget()->height() - size.height()) / 2), size));
    update();
}

void MenuPanel::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHints(QPainter::SmoothPixmapTransform | QPainter::Antialiasing);
    if (!m_wood.isNull()) {
        drawStretched(painter, m_panelRect, m_wood, kPanelEdge, Qt::Vertical);
    }
    const auto lineAt = [](const QRectF& picture, double pictureHeight, double middle) {
        const double y = picture.top() + pictureHeight * middle;
        return QRectF(picture.left(), y - picture.height() / 4, picture.width(), picture.height() / 2);
    };
    if (m_banner.isNull()) {
        const double woodHeight = m_wood.isNull() ? 0.0 : m_panelRect.width() * m_wood.height() / m_wood.width();
        painter.setFont(gameFont(21 * m_scale));
        drawMenuText(painter, lineAt(m_panelRect, woodHeight, kTitleMiddle), m_title, kTitleColor);
    } else {
        painter.drawPixmap(m_bannerRect, m_banner, QRectF(m_banner.rect()));
        painter.setFont(gameFont(25 * m_scale));
        drawMenuText(painter, lineAt(m_bannerRect, m_bannerRect.height(), kBannerTextMiddle), m_title, kTextColor);
    }
    for (int i = 0; m_stars > 0 && i < kStarCount; ++i) {
        const QPixmap& star = i < m_stars ? m_fullStar : m_emptyStar;
        const double cell = m_starsRect.width() / kStarCount;
        QRectF area(QPointF(), QSizeF(star.size()).scaled(cell, m_starsRect.height(), Qt::KeepAspectRatio));
        area.moveCenter({m_starsRect.left() + (i + 0.5) * cell, m_starsRect.center().y()});
        painter.drawPixmap(area, star, QRectF(star.rect()));
    }
    painter.setFont(gameFont(14 * m_scale));
    drawMenuText(painter, m_messageRect, m_message, kTextColor);
}

}
