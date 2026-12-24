#include "ktd/ObjModel.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <sstream>

namespace ktd {
namespace {

using Vec3 = std::array<float, 3>;

constexpr Vec3 kDefaultColor = {0.7f, 0.7f, 0.7f};
constexpr float kModelHeight = 2.0f;

// Een driehoek van het bestand: drie nummers van punten en een kleur.
struct Triangle {
    std::array<std::size_t, 3> points;
    Vec3 color;
};

Vec3 readVec3(std::istringstream& line)
{
    Vec3 v{};
    if (!(line >> v[0] >> v[1] >> v[2])) {
        throw ModelError("Invalid number in model file");
    }
    return v;
}

// Leest de kleur (Kd) van elk materiaal (newmtl) uit een MTL-bestand.
std::map<std::string, Vec3> readMaterials(const std::string& mtlText)
{
    std::map<std::string, Vec3> colors;
    std::istringstream file(mtlText);
    std::string text;
    std::string current;
    while (std::getline(file, text)) {
        std::istringstream line(text);
        std::string keyword;
        line >> keyword;
        if (keyword == "newmtl") {
            line >> current;
        } else if (keyword == "Kd") {
            colors[current] = readVec3(line);
        }
    }
    return colors;
}

// Een hoek van een vlak ziet eruit als "5", "5/2" of "5/2/7": alleen het eerste getal (het punt) is hier nodig.
// OBJ telt vanaf 1; een negatief getal telt terug vanaf het laatste punt.
std::size_t readPointIndex(const std::string& corner, std::size_t pointCount)
{
    std::istringstream text(corner);
    long long index = 0;
    text >> index;
    if (index < 0) {
        index += static_cast<long long>(pointCount) + 1;
    }
    if (index < 1 || index > static_cast<long long>(pointCount)) {
        throw ModelError("Face refers to a missing point: " + corner);
    }
    return static_cast<std::size_t>(index - 1);
}

// Zet het model rechtop, in het midden en op een vaste hoogte.
void fitToView(std::vector<Vec3>& points, const std::vector<Triangle>& triangles)
{
    // Alleen punten die echt gebruikt worden tellen mee voor de grootte.
    Vec3 low = points[triangles.front().points[0]];
    Vec3 high = low;
    for (const Triangle& triangle : triangles) {
        for (const std::size_t index : triangle.points) {
            for (std::size_t axis = 0; axis < 3; ++axis) {
                low[axis] = std::min(low[axis], points[index][axis]);
                high[axis] = std::max(high[axis], points[index][axis]);
            }
        }
    }

    std::size_t longest = 0;
    for (std::size_t axis = 1; axis < 3; ++axis) {
        if (high[axis] - low[axis] > high[longest] - low[longest]) {
            longest = axis;
        }
    }
    const float size = high[longest] - low[longest];
    if (!(size > 0.0f) || !std::isfinite(size)) {
        throw ModelError("Model has no size");
    }

    // De assen schuiven door (x, y, z -> y, z, x) tot de langste as de y-as is. Zo wordt het model gedraaid, niet gespiegeld.
    for (Vec3& point : points) {
        Vec3 fitted{};
        for (std::size_t axis = 0; axis < 3; ++axis) {
            const std::size_t source = (longest + axis + 2) % 3;
            fitted[axis] = (point[source] - (low[source] + high[source]) / 2.0f) * kModelHeight / size;
        }
        point = fitted;
    }
}

// De normaal staat loodrecht op de driehoek: het kruisproduct van twee zijden, met lengte 1.
Vec3 normalOf(const Vec3& a, const Vec3& b, const Vec3& c)
{
    const Vec3 u = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
    const Vec3 v = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
    const Vec3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
    const float length = std::hypot(n[0], n[1], n[2]);
    if (length == 0.0f) {
        return {0.0f, 0.0f, 1.0f};
    }
    return {n[0] / length, n[1] / length, n[2] / length};
}

}

std::vector<ModelVertex> parseObj(const std::string& objText, const std::string& mtlText)
{
    const std::map<std::string, Vec3> colors = readMaterials(mtlText);
    std::vector<Vec3> points;
    std::vector<Triangle> triangles;
    Vec3 color = kDefaultColor;

    std::istringstream file(objText);
    std::string text;
    while (std::getline(file, text)) {
        std::istringstream line(text);
        std::string keyword;
        line >> keyword;
        if (keyword == "v") {
            points.push_back(readVec3(line));
        } else if (keyword == "usemtl") {
            std::string name;
            line >> name;
            const auto found = colors.find(name);
            color = found != colors.end() ? found->second : kDefaultColor;
        } else if (keyword == "f") {
            std::vector<std::size_t> corners;
            std::string corner;
            while (line >> corner) {
                corners.push_back(readPointIndex(corner, points.size()));
            }
            if (corners.size() < 3) {
                throw ModelError("Face needs at least 3 corners");
            }
            // Een vlak met meer dan drie hoeken wordt een waaier van driehoeken vanuit de eerste hoek.
            for (std::size_t i = 2; i < corners.size(); ++i) {
                triangles.push_back({{corners[0], corners[i - 1], corners[i]}, color});
            }
        }
    }
    if (triangles.empty()) {
        throw ModelError("Model has no faces");
    }
    fitToView(points, triangles);

    std::vector<ModelVertex> vertices;
    vertices.reserve(triangles.size() * 3);
    for (const Triangle& triangle : triangles) {
        const Vec3& a = points[triangle.points[0]];
        const Vec3& b = points[triangle.points[1]];
        const Vec3& c = points[triangle.points[2]];
        const Vec3 normal = normalOf(a, b, c);
        for (const Vec3& position : {a, b, c}) {
            vertices.push_back({position, normal, triangle.color});
        }
    }
    return vertices;
}

}
