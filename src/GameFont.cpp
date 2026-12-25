#include "ktd/GameFont.h"

#include <QDebug>
#include <QFontDatabase>
#include <QString>
#include <QStringList>
#include <algorithm>
#include <cmath>

namespace ktd {

namespace {

constexpr double kSizeFactor = 1.2;   // de letters van Grenze Gotisch vallen kleiner uit dan die van Arial

// De naam van het geladen lettertype, of leeg als het niet lukte.
QString loadFamily()
{
    const int id = QFontDatabase::addApplicationFont(":/assets/fonts/GrenzeGotischKD.ttf");
    const QStringList families = QFontDatabase::applicationFontFamilies(id);
    if (families.isEmpty()) {
        qWarning() << "Lettertype van het spel niet gevonden: Arial wordt gebruikt";
        return {};
    }
    return families.front();
}

}

QFont gameFont(double pixelSize)
{
    static const QString family = loadFamily();   // één keer laden volstaat
    QFont font(family.isEmpty() ? QString("Arial") : family);
    font.setBold(family.isEmpty());               // Grenze Gotisch is al vet genoeg
    const double size = family.isEmpty() ? pixelSize : pixelSize * kSizeFactor;
    font.setPixelSize(std::max(1, static_cast<int>(std::lround(size))));
    return font;
}

}
