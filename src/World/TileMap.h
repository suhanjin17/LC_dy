#pragma once
#include "Core/Vec2.h"
#include <cstdint>
#include <string>
#include <vector>

namespace lc
{
// Unity Tilemap 팔레트 자리를 채우는 임시 타일 종류. 스프라이트를 연결하기 전까지 색으로 그린다.
enum class Tile : uint8_t { Grass, Dirt, Road, Water, Wall, Floor };

// 이름 붙은 장소. Unity 씬의 건물·구역 오브젝트 위치를 표시한다.
struct Landmark
{
    std::string name;
    Vec2 position;
};

// 타일 (x, y)는 월드 [x, x+1) × [y, y+1) 영역을 차지한다.
class TileMap
{
public:
    // 모든 행의 길이가 같은 ASCII 배치에서 만든다. 범례는 TileMap.cpp의 ParseTile을 따른다.
    static TileMap FromAscii(const std::vector<std::string>& rows);
    static TileMap CreatePlaceholderVillage();

    int GetWidth() const { return m_width; }
    int GetHeight() const { return m_height; }
    // 맵 밖은 Wall로 취급해 이동을 막는다.
    Tile At(int x, int y) const;
    bool IsBlocked(int x, int y) const;
    Vec2 GetSpawn() const { return m_spawn; }
    const std::vector<Landmark>& GetLandmarks() const { return m_landmarks; }

private:
    int m_width = 0, m_height = 0;
    std::vector<Tile> m_tiles;
    Vec2 m_spawn;
    std::vector<Landmark> m_landmarks;
};
}
