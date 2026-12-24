#ifndef KTD_PATH_H
#define KTD_PATH_H

#include <vector>
#include "ktd/Vec2.h"

namespace ktd {

class Path {
public:
    explicit Path(std::vector<Vec2> waypoints);
    
    Path(const Path& other);
    Path(Path&&) = default;
    Path& operator=(const Path&) = default;
    Path& operator=(Path&&) = default;

    double length() const;
    Vec2 pointAt(double distance) const;
    // Het punt naast de route: side px dwars op de looprichting (positief = rechts van wie de weg afloopt).
    Vec2 pointBeside(double distance, double side) const;
    const std::vector<Vec2>& waypoints() const;
    double closestDistance(const Vec2& point) const;
private:
    std::vector<Vec2> m_waypoints;
    // Vereiste 31: 31. useful member variabel
    // m_cumulative[i] is de afstand langs de weg van het begin tot waypoint i. De constructor berekent die één keer. Daarna
    // zoekt pointAt() er het juiste wegstuk in op en is length() gewoon het laatste getal. Zonder dit lid moest elke oproep,
    // voor elke vijand en elke kogel in elke tick, alle wegstukken opnieuw optellen.
    std::vector<double> m_cumulative;
};

}

#endif  // KTD_PATH_H
