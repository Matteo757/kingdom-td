#ifndef KTD_MENUPANEL_H
#define KTD_MENUPANEL_H

#include <QColor>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QString>
#include <QWidget>
#include <vector>

namespace ktd {

// Gedeeld door alle menu's met afbeeldingen (MenuPanel en StartScreen).
QPixmap loadMenuPicture(const QString& name);   // uit assets/menu, zonder ".png"
void drawMenuText(QPainter& painter, const QRectF& area, const QString& text, const QColor& color);   // met een donkere rand: overal leesbaar

// Een knop die zichzelf met een afbeelding tekent. Met tekst wordt het een houten knop die in de breedte uitrekt; zonder
// tekst (de geluidsknop) wordt alleen de afbeelding getoond.
class PictureButton : public QPushButton {
public:
    PictureButton(const QString& picture, const QString& text, QWidget* parent);

    void setPicture(const QString& picture);
    void setTextSize(int pixelSize);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QPixmap m_picture;
};

// Het houten paneel midden op het speelveld: voor de pauze (met een titel) en voor het einde van het spel (met een banier).
// Het groeit en krimpt mee met het venster, net als de kaart. Alles staat onder elkaar, in de volgorde waarin het
// toegevoegd wordt.
class MenuPanel : public QWidget {
public:
    MenuPanel(const QString& title, QWidget* parent);

    void setBanner(const QString& picture);   // de titel komt dan op de banier in plaats van op het naamplaatje
    void setMessage(const QString& message);
    void setStars(int count);                // drie sterren boven de tekst, waarvan er count van goud zijn
    PictureButton* addTextButton(const QString& text);
    PictureButton* addPictureButton(const QString& picture);

protected:
    void paintEvent(QPaintEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;   // volgt de grootte van het speelveld

private:
    void arrange();   // berekent de grootte en zet alles op zijn plaats

    QString m_title;
    QString m_message;
    QPixmap m_wood;
    QPixmap m_banner;                      // leeg tijdens de pauze
    std::vector<PictureButton*> m_buttons;
    double m_scale = 1.0;                  // schermpixels per pixel van de kaart
    QRectF m_panelRect;
    QRectF m_bannerRect;
    QRectF m_messageRect;
    int m_stars = 0;                       // 0 = geen sterren tonen
    QPixmap m_fullStar;
    QPixmap m_emptyStar;
    QRectF m_starsRect;
};

}

#endif  // KTD_MENUPANEL_H
