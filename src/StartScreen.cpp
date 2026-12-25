#include "ktd/StartScreen.h"

#include <QImage>
#include <QPainter>
#include <QPushButton>
#include <algorithm>
#include "ktd/Game.h"
#include "ktd/GameFont.h"
#include "ktd/MenuPanel.h"
#include "ktd/SwordView.h"

namespace ktd {

namespace {

struct LevelChoice {
    int number;
    bool playable;
};

// Zet 'playable' op true om een level te kunnen kiezen. Daarvoor moet assets/levels/level<nummer>.json bestaan.
constexpr LevelChoice kLevels[] = {{1, true}, {2, false}, {3, false}};

// Maten in pixels van de kaart (1024 x 576); resizeEvent() schaalt ze naar het venster.
constexpr double kTitleTop = 8.0;
constexpr double kTitleWidth = 460.0;
constexpr double kTitleMaxHeight = 155.0;
constexpr double kLogoWidth = 0.82;         // breedte van het logo, als deel van het bord
constexpr double kLogoMiddle = 0.55;        // hoogte van het logo op het bord: onder de kroon
constexpr double kSwordTop = 162.0;
constexpr double kSwordWidth = 460.0;
constexpr double kSwordHeight = 264.0;
constexpr double kLevelTop = 432.0;
constexpr double kLevelSize = 116.0;
constexpr double kLevelGap = 34.0;

const QColor kGold(255, 215, 90);
const QColor kLockedColor(190, 190, 190);

QPixmap grayPicture(const QPixmap& picture)
{
    const QImage colored = picture.toImage().convertToFormat(QImage::Format_ARGB32);
    QImage gray = colored.convertToFormat(QImage::Format_Grayscale8).convertToFormat(QImage::Format_ARGB32);
    gray.setAlphaChannel(colored.convertToFormat(QImage::Format_Alpha8));   // grijswaarden kennen geen doorzichtigheid
    return QPixmap::fromImage(gray);
}

// De grootste rechthoek met de vorm van 'picture' die midden in 'area' past.
QRectF fitted(const QPixmap& picture, const QRectF& area)
{
    QRectF fit(QPointF(), QSizeF(picture.size()).scaled(area.size(), Qt::KeepAspectRatio));
    fit.moveCenter(area.center());
    return fit;
}

} // namespace


// Een vierkante knop met het nummer van het level. Uitgeschakeld is ze grijs, met een slot erop.
class LevelButton : public QPushButton {
public:
    LevelButton(const LevelChoice& level, QWidget* parent)
        : QPushButton(QString::number(level.number), parent)
        , m_picture(loadMenuPicture("StartMenu-Level"))
    {
        setEnabled(level.playable);
        setAttribute(Qt::WA_Hover);
        setAccessibleName(QString("Level %1").arg(level.number));
        if (level.playable) {
            setCursor(Qt::PointingHandCursor);
        } else {
            m_picture = grayPicture(m_picture);
            m_lock = loadMenuPicture("StartMenu-Lock");
            setToolTip("Dit level komt later");
        }
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        // Eerst op een doorzichtig beeld, zodat het oplichten alleen de knop zelf raakt.
        QPixmap image(size() * devicePixelRatioF());
        image.setDevicePixelRatio(devicePixelRatioF());
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.setRenderHints(QPainter::SmoothPixmapTransform | QPainter::Antialiasing);
        const QRectF area(rect());
        if (!m_picture.isNull()) {
            painter.drawPixmap(fitted(m_picture, area), m_picture, QRectF(m_picture.rect()));
        }
        painter.setFont(gameFont(height() * 0.42));
        drawMenuText(painter, area, text(), isEnabled() ? kGold : kLockedColor);
        if (!m_lock.isNull()) {
            const QRectF corner(area.width() * 0.56, area.height() * 0.52, area.width() * 0.42, area.height() * 0.46);
            painter.drawPixmap(fitted(m_lock, corner), m_lock, QRectF(m_lock.rect()));
        }
        if (isEnabled() && (isDown() || underMouse() || hasFocus())) {
            painter.setCompositionMode(QPainter::CompositionMode_SourceAtop);
            painter.fillRect(rect(), isDown() ? QColor(0, 0, 0, 70) : QColor(255, 240, 180, 60));
        }
        painter.end();
        QPainter(this).drawPixmap(0, 0, image);
    }

private:
    QPixmap m_picture;
    QPixmap m_lock;   // leeg als het level speelbaar is
};


StartScreen::StartScreen(QWidget* parent)
    : QWidget(parent)
    , m_background(loadMenuPicture("StartMenu-Background"))
    , m_titleBoard(loadMenuPicture("StartMenu-Title"))
    , m_logo(loadMenuPicture("StartMenu-Logo"))
    , m_sword(new SwordView(this))
{
    for (const LevelChoice& level : kLevels) {
        auto* button = new LevelButton(level, this);
        connect(button, &QPushButton::clicked, this, [this, number = level.number]() { emit levelChosen(number); });
        m_levels.push_back(button);
    }
}


void StartScreen::resizeEvent(QResizeEvent*)
{
    m_scale = std::min(width() / kMapWidth, height() / kMapHeight);
    // De inhoud blijft in het midden als het venster een andere vorm heeft dan de kaart.
    const QPointF origin((width() - kMapWidth * m_scale) / 2, (height() - kMapHeight * m_scale) / 2);
    const auto toWindow = [&](double x, double y, double w, double h) {
        return QRectF(origin + QPointF(x, y) * m_scale, QSizeF(w, h) * m_scale);
    };
    const double middle = kMapWidth / 2;

    m_titleRect = toWindow(middle - kTitleWidth / 2, kTitleTop, kTitleWidth, kTitleMaxHeight);
    if (!m_titleBoard.isNull()) {
        m_titleRect = fitted(m_titleBoard, m_titleRect);
    }
    m_sword->setGeometry(toWindow(middle - kSwordWidth / 2, kSwordTop, kSwordWidth, kSwordHeight).toRect());

    const double step = kLevelSize + kLevelGap;
    double x = middle - (step * static_cast<double>(m_levels.size()) - kLevelGap) / 2;
    for (LevelButton* button : m_levels) {
        button->setGeometry(toWindow(x, kLevelTop, kLevelSize, kLevelSize).toRect());
        x += step;
    }

    if (!m_background.isNull()) {
        const double ratio = devicePixelRatioF();
        m_scaledBackground = m_background.scaled(size() * ratio, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        m_scaledBackground.setDevicePixelRatio(ratio);
    }
}


void StartScreen::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHints(QPainter::SmoothPixmapTransform | QPainter::Antialiasing);
    painter.fillRect(rect(), QColor(27, 36, 48));   // zichtbaar als de achtergrond ontbreekt
    const QSizeF size = m_scaledBackground.deviceIndependentSize();
    painter.drawPixmap(QPointF((width() - size.width()) / 2, (height() - size.height()) / 2), m_scaledBackground);
    if (!m_titleBoard.isNull()) {
        painter.drawPixmap(m_titleRect, m_titleBoard, QRectF(m_titleBoard.rect()));
    }
    if (!m_logo.isNull()) {
        QRectF logo(QPointF(), QSizeF(m_logo.size()) * (m_titleRect.width() * kLogoWidth / m_logo.width()));
        logo.moveCenter({m_titleRect.center().x(), m_titleRect.top() + m_titleRect.height() * kLogoMiddle});
        painter.drawPixmap(logo, m_logo, QRectF(m_logo.rect()));
    }
}

} // namespace ktd
