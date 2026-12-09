#ifndef KTD_ROUTEBOUNDS_H
#define KTD_ROUTEBOUNDS_H

#include "ktd/Path.h"
#include "ktd/Vec2.h"

namespace ktd {

// Halve breedte van de begaanbare weg in sceneruimte (de weg op de kaarten is ongeveer 58 px breed;
// we blijven bewust iets smaller zodat een soldaat altijd netjes op het zand staat).
constexpr double kRoadHalfWidth = 32.0;

// Vereiste 2: 2. useful and correct abstraction (explain why)
// RouteBounds verbergt hoe "binnen de weg blijven" berekend wordt (afstand tot de route, afgeronde stukken
// per wegsegment). Buiten de klasse bestaan alleen contains(), clamp() en moveWithin(). BarracksTower gebruikt
// contains() in setFlag() om een vlag naast de weg te weigeren, en Game::canPlaceFlag() gebruikt dezelfde
// regel. Omdat niemand de geometrie kent, kan de berekening vervangen worden (bijvoorbeeld door een
// navigatiemesh) zonder dat Barracks, Game of de GUI aangepast hoeven te worden.
class RouteBounds {
public:
    explicit RouteBounds(const Path& path, double halfWidth = kRoadHalfWidth);

    bool contains(const Vec2& point) const;
    // Het dichtstbijzijnde punt binnen de weg (het punt zelf als het er al binnen ligt).
    Vec2 clamp(const Vec2& point) const;
    // Beweging van from naar to: de eenheid stopt of schuift langs de muur in plaats van er doorheen te gaan.
    Vec2 moveWithin(const Vec2& from, const Vec2& to) const;
    // True als het hele lijnstuk binnen de weg blijft (voor toekomstige pathfinding).
    bool segmentInside(const Vec2& from, const Vec2& to) const;

    double distanceToRoute(const Vec2& point) const;
    double halfWidth() const;

private:
    Vec2 closestOnRoute(const Vec2& point) const;

    Path m_path;
    double m_halfWidth;
};

}

#endif  // KTD_ROUTEBOUNDS_H