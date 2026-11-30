#include "Gameplay/Player.h"
#include "World/TileMap.h"
#include <cmath>

namespace lc
{
void Player::SetMoveInput(Vec2 input)
{
    if(input.LengthSquared() > 1) input = input.Normalized();
    m_moveInput = input;
    if(input.LengthSquared() > 0) m_facing = input.Normalized();
}

void Player::FixedUpdate(const TileMap& map, float dt)
{
    const Vec2 step = m_moveInput * (moveSpeed * dt);
    if(!Overlaps(map, {m_position.x + step.x, m_position.y})) m_position.x += step.x;
    if(!Overlaps(map, {m_position.x, m_position.y + step.y})) m_position.y += step.y;
}

bool Player::Overlaps(const TileMap& map, Vec2 p) const
{
    // 경계에 딱 닿은 경우는 겹침으로 보지 않는다.
    constexpr float edge = 1e-4f;
    const int x0 = static_cast<int>(std::floor(p.x - HalfSize));
    const int x1 = static_cast<int>(std::floor(p.x + HalfSize - edge));
    const int y0 = static_cast<int>(std::floor(p.y - HalfSize));
    const int y1 = static_cast<int>(std::floor(p.y + HalfSize - edge));
    for(int y = y0; y <= y1; ++y)
        for(int x = x0; x <= x1; ++x)
            if(map.IsBlocked(x, y)) return true;
    return false;
}
}
