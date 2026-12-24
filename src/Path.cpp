#include "ktd/Path.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <limits>

namespace ktd {

double Path::closestDistance(const Vec2& point) const
{
    double bestSquared = std::numeric_limits<double>::max();
    double bestDistance = 0.0;
    for (std::size_t i = 1; i < m_waypoints.size(); ++i) {
        const Vec2 a = m_waypoints[i - 1];
        const Vec2 ab = m_waypoints[i] - a;
        const Vec2 ap = point - a;
        const double lengthSquared = ab.x * ab.x + ab.y * ab.y;
        const double t = lengthSquared == 0.0 ? 0.0 : std::clamp((ap.x * ab.x + ap.y * ab.y) / lengthSquared, 0.0, 1.0);
        const Vec2 d = point - (a + ab * t);
        const double squared = d.x * d.x + d.y * d.y;
        if (squared < bestSquared) {
            bestSquared = squared;
            bestDistance = m_cumulative[i - 1] + t * (m_cumulative[i] - m_cumulative[i - 1]);
        }
    }
    return bestDistance;
}

Path::Path(std::vector<Vec2> waypoints)
    : m_waypoints(std::move(waypoints))
{
    if (m_waypoints.size() < 2) {
        throw std::invalid_argument("Path needs at least 2 waypoints");
    }
    m_cumulative.reserve(m_waypoints.size());
    m_cumulative.push_back(0.0);
    for (std::size_t i = 1; i < m_waypoints.size(); ++i) {
        const Vec2 d = m_waypoints[i] - m_waypoints[i - 1];
        m_cumulative.push_back(m_cumulative.back() + std::hypot(d.x, d.y));
    }
}

// Vereiste 23: 23. at least 2 copy constructors
// Kopieert de waypoints en afstanden, zodat de kopie los staat van het originele pad.
Path::Path(const Path& other)
    : m_waypoints(other.m_waypoints)
    , m_cumulative(other.m_cumulative)
    {
}

double Path::length() const
{
    return m_cumulative.back();
}

const std::vector<Vec2>& Path::waypoints() const
{
    return m_waypoints;
}

// Vereiste 29: 29. useful member function
// Vijanden en soldaten onthouden alleen hoe ver ze langs de weg zijn (één getal). pointAt() rekent die afstand om naar een
// punt (x, y) op de kaart. De torens gebruiken dat om te zien of een vijand binnen bereik is, kogels om te mikken en de GUI
// om te tekenen. Het is een memberfunctie omdat ze de private m_waypoints en m_cumulative van dit pad nodig heeft.
Vec2 Path::pointAt(double distance) const
{
    const double d = std::clamp(distance, 0.0, length());
    const auto it = std::upper_bound(m_cumulative.begin(), m_cumulative.end(), d);
    if (it == m_cumulative.end()) {
        return m_waypoints.back();
    }
    const std::size_t next = static_cast<std::size_t>(it - m_cumulative.begin());
    const std::size_t prev = next - 1;
    const double segment = m_cumulative[next] - m_cumulative[prev];
    if (segment == 0.0) {
        return m_waypoints[prev];
    }
    const double t = (d - m_cumulative[prev]) / segment;
    return m_waypoints[prev] + (m_waypoints[next] - m_waypoints[prev]) * t;
}

Vec2 Path::pointBeside(double distance, double side) const
{
    const Vec2 center = pointAt(distance);
    const Vec2 ahead = pointAt(distance + 1.0);
    const Vec2 behind = pointAt(distance - 1.0);
    const Vec2 direction = ahead - behind;
    const double length = std::hypot(direction.x, direction.y);
    if (length == 0.0) {
        return center;
    }
    return {center.x - direction.y / length * side, center.y + direction.x / length * side};
}

}
