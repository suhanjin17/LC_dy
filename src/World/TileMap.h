#pragma once
#include "Core/Vec2.h"
#include <cstdint>
#include <string>
#include <vector>

namespace lc
{
// 바닥 타일. Unity Tilemap 팔레트 중 마을 분위기에 필요한 종류만 둔다.
enum class Tile : uint8_t { Grass, Lawn, Road, Water, Farm };

// 바닥 위에 세우는 스프라이트(건물·나무·작물·울타리). base는 스프라이트 아래쪽 가운데의 월드 위치다.
struct Prop
{
    std::string sprite; // 비어 있으면 label만 그린다
    Vec2 base;
    int blockWidth = 0, blockHeight = 0; // base 위쪽으로 막는 타일 수 (가로는 base 기준 가운데)
    std::string label;
};

// 타일 (x, y)는 월드 [x, x+1) × [y, y+1) 영역을 차지한다.
class TileMap
{
public:
    TileMap(int width, int height);
    static TileMap CreateVillage();

    // [x0, x1) × [y0, y1)를 tile로 채운다.
    void Fill(Tile tile, int x0, int y0, int x1, int y1);
    void AddProp(Prop prop);

    int GetWidth() const { return m_width; }
    int GetHeight() const { return m_height; }
    bool Contains(int x, int y) const { return x >= 0 && y >= 0 && x < m_width && y < m_height; }
    Tile At(int x, int y) const;
    // 물, Prop 바닥, 맵 밖을 막는다.
    bool IsBlocked(int x, int y) const;
    Vec2 GetSpawn() const { return m_spawn; }
    // base.y 순으로 정렬돼 있어 그대로 그리면 앞뒤가 맞는다.
    const std::vector<Prop>& GetProps() const { return m_props; }

private:
    int m_width = 0, m_height = 0;
    std::vector<Tile> m_tiles;
    std::vector<uint8_t> m_propBlocked;
    std::vector<Prop> m_props;
    Vec2 m_spawn;
};
}
