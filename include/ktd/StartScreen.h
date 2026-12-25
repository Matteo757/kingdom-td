#ifndef KTD_STARTSCREEN_H
#define KTD_STARTSCREEN_H

#include <QPixmap>
#include <QRectF>
#include <QWidget>
#include <vector>

namespace ktd {

class LevelButton;
class SwordView;

// Het eerste scherm van het spel: bovenaan de titel, in het midden het draaiende 3D-zwaard (SwordView) en onderaan een knop
// per level. Een level dat nog niet speelbaar is, staat er grijs en met een slot bij.
class StartScreen : public QWidget {
    Q_OBJECT

public:
    explicit StartScreen(QWidget* parent = nullptr);

signals:
    void levelChosen(int number);

protected:
    void resizeEvent(QResizeEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    QPixmap m_background;
    QPixmap m_scaledBackground;   // al op de grootte van het venster, zodat tekenen snel gaat
    QPixmap m_titleBoard;
    QPixmap m_logo;               // de naam van het spel, op het titelbord
    QRectF m_titleRect;
    SwordView* m_sword;
    std::vector<LevelButton*> m_levels;
    double m_scale = 1.0;         // schermpixels per pixel van de kaart
};

}

#endif  // KTD_STARTSCREEN_H
