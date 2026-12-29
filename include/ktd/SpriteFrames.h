#ifndef KTD_SPRITEFRAMES_H
#define KTD_SPRITEFRAMES_H

#include <QGraphicsPixmapItem>
#include <QPixmap>
#include <QString>
#include <vector>

namespace ktd {

constexpr int kSpriteSupersample = 2;     // sprite wordt 2x zo groot voorgeschaald voor een scherper beeld
constexpr double kUnitFps = 8.0;          // beelden per seconde van vijanden en soldaten
constexpr double kDeathLinger = 0.4;      // seconden dat het laatste beeld van de doodsanimatie blijft liggen

// Alle animaties van een vijandtype of van de soldaten. De zijaanzichten kijken naar rechts; voor links worden ze gespiegeld.
struct UnitFrames {
    std::vector<QPixmap> walkRight, walkDown, walkUp, attack, death;
    double fps = kUnitFps;    // alleen bij vijanden: de golem beweegt trager
};

// Laadt <base>01.png, <base>02.png, ... tot het eerste ontbrekende nummer, vooraf geschaald voor een scherp beeld.
std::vector<QPixmap> loadFrames(const QString& base, double scale);

// Laadt <base>WalkRight01.png, <base>WalkDown01.png, ... <base>DeathRight01.png, ... uit de resources.
UnitFrames loadUnitFrames(const QString& base, double scale);

// Maakt een sprite-item klaar voor beelden uit UnitFrames (die zijn groter ingeladen dan ze getoond worden).
void prepareSprite(QGraphicsPixmapItem* sprite);

// Legt een zachte schaduw onder de voeten. Maten in pixels van het ingeladen beeld; 'lift' = hoe ver de voeten boven de
// onderkant van het beeld staan.
void addShadow(QGraphicsPixmapItem* sprite, double width, double lift = 0.0);

// Zet een beeld in het sprite-item. De onderkant (midden) staat op de positie van het item; 'mirror' spiegelt het beeld
// om die positie.
void showFrame(QGraphicsPixmapItem* sprite, const QPixmap& frame, bool mirror);

}

#endif  // KTD_SPRITEFRAMES_H
