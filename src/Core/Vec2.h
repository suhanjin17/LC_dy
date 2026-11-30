#pragma once
#include <cmath>
#include <dyf/Math/Math.h>

namespace lc
{
// 게임 로직용 2D 벡터. 월드 좌표는 타일 단위이며 y는 아래로 증가한다(Canvas와 같은 방향).
struct Vec2
{
    float x = 0, y = 0;

    constexpr Vec2() = default;
    constexpr Vec2(float px, float py) : x(px), y(py) {}

    constexpr Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
    constexpr Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
    constexpr Vec2 operator*(float s) const { return {x * s, y * s}; }

    float LengthSquared() const { return x * x + y * y; }
    float Length() const { return std::sqrt(LengthSquared()); }
    Vec2 Normalized() const { const float l = Length(); return l > 0 ? Vec2{x / l, y / l} : Vec2{}; }
    dyf::Math::float2 ToDyf() const { return {x, y}; }
};
}
