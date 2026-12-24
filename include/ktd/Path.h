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
    const std::vector<Vec2>& waypoints() const;
    double closestDistance(const Vec2& point) const;
private:
    std::vector<Vec2> m_waypoints;
    std::vector<double> m_cumulative;
};

}

#endif  // KTD_PATH_H
