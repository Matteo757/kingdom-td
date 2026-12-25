#ifndef KTD_GAMEFONT_H
#define KTD_GAMEFONT_H

#include <QFont>

namespace ktd {

// Het lettertype van alle tekst in het spel (assets/fonts). Het zit in het programma zelf, dus het moet niet op de pc
// geïnstalleerd zijn. Lukt het laden niet, dan wordt het Arial.
QFont gameFont(double pixelSize);

}

#endif  // KTD_GAMEFONT_H
