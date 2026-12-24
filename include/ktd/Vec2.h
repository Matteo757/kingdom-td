#ifndef KTD_VEC2_H
#define KTD_VEC2_H

namespace ktd {

struct Vec2 {
    double x = 0.0;
    double y = 0.0;
};

// Vereiste 33: 33. correct usage of inline function
// Deze operatoren staan volledig in een header die door veel .cpp-bestanden wordt ingevoegd. Zonder inline zou elk van die
// bestanden een eigen definitie bevatten en geeft de linker "multiple definition". Ze zijn ook maar één regel lang en worden
// elke tick vaak gebruikt (Path::pointAt(), Tower::findTarget()), dus de compiler kan de oproep zelf weglaten.
inline Vec2 operator+(const Vec2& a, const Vec2& b) { return {a.x + b.x, a.y + b.y}; }
inline Vec2 operator-(const Vec2& a, const Vec2& b) { return {a.x - b.x, a.y - b.y}; }
inline Vec2 operator*(const Vec2& a, double f) { return {a.x * f, a.y * f}; }

}

#endif  // KTD_VEC2_H
