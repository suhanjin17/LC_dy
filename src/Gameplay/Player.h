#pragma once
#include "Core/Vec2.h"

namespace lc
{
class TileMap;

// PlayerController2D의 이동 부분 포팅. 위치는 충돌 상자 중심(타일 단위)이다.
class Player
{
public:
    static constexpr float HalfSize = 0.3f; // 충돌 상자 반 크기

    float moveSpeed = 4; // PlayerController2D.fallbackMoveSpeed (unit/s)

    void SetPosition(Vec2 position) { m_position = position; }
    Vec2 GetPosition() const { return m_position; }
    Vec2 GetFacing() const { return m_facing; }

    // Update에서 입력을 받아 둔다(ReadMovementInput). 길이는 1로 제한한다.
    void SetMoveInput(Vec2 input);
    // 고정 간격 이동(FixedUpdate). 축을 나눠 이동해 벽을 따라 미끄러진다.
    void FixedUpdate(const TileMap& map, float dt);

private:
    bool Overlaps(const TileMap& map, Vec2 position) const;

    Vec2 m_position, m_moveInput;
    Vec2 m_facing{0, 1}; // Unity의 Vector2.down
};
}
