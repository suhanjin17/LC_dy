#include "World/TileMap.h"
#include <algorithm>
#include <cmath>

namespace lc
{
TileMap::TileMap(int width, int height)
    : m_width(width), m_height(height)
    , m_tiles(static_cast<size_t>(width) * height, Tile::Grass)
    , m_propBlocked(static_cast<size_t>(width) * height, 0)
{
}

// Village 씬을 줄인 임시 마을: 위쪽 강, 학교·상점·조직, 큰길, 집과 밭, 아래쪽 연못.
TileMap TileMap::CreateVillage()
{
    TileMap map(64, 40);
    map.Fill(Tile::Water, 0, 0, 64, 4);
    map.Fill(Tile::Water, 0, 37, 64, 40);
    map.Fill(Tile::Road, 0, 23, 64, 25);

    // 큰길 북쪽: 건물 앞 잔디밭과 문으로 이어지는 길.
    map.Fill(Tile::Lawn, 3, 21, 16, 23);
    map.Fill(Tile::Lawn, 21, 21, 33, 23);
    map.Fill(Tile::Lawn, 39, 21, 51, 23);
    map.Fill(Tile::Road, 8, 21, 11, 23);
    map.Fill(Tile::Road, 26, 21, 28, 23);
    map.Fill(Tile::Road, 44, 21, 46, 23);
    map.AddProp({"school", {9.5f, 21}, 11, 7, "학교"});
    map.AddProp({"shop", {27, 21}, 12, 5, "상점"});
    map.AddProp({"office", {45, 21}, 12, 6, "조직"});
    map.AddProp({"house_white", {58.5f, 21}, 10, 6, ""});

    // 큰길 남쪽: 집, 울타리 친 밭.
    map.AddProp({"house_red", {7, 35}, 7, 4, ""});
    map.AddProp({"house_porch", {18, 35}, 9, 4, ""});
    map.Fill(Tile::Farm, 28, 28, 42, 34);
    for(int x = 28; x < 42; ++x) map.AddProp({"fence", {x + 0.5f, 28}, 1, 1, ""});
    static const char* const crops[] = {"crop_cabbage", "crop_radish", "crop_carrot", "crop_berry"};
    for(int y = 29; y < 34; y += 2)
        for(int x = 29; x < 41; ++x)
            map.AddProp({crops[(x - 29) / 3], {x + 0.5f, y + 1.0f}, 0, 0, ""});
    map.AddProp({"", {35, 26}, 0, 0, "밭"});

    // 나무: 1칸짜리 밑동만 막는다. 스프라이트끼리 겹치지 않게 놓았다.
    const struct { const char* sprite; float x, y; } trees[] = {
        {"tree_pine", 1.5f, 12}, {"tree_big", 24, 10}, {"tree_round", 30.5f, 9.5f}, {"tree_round", 18, 19},
        {"tree_pine", 36, 20}, {"tree_round", 52.5f, 12}, {"tree_pine", 1.2f, 36.5f}, {"tree_fruit", 25.5f, 33},
        {"bush", 43.5f, 30}, {"tree_autumn", 49, 34}, {"tree_big", 55, 36.5f}, {"tree_pine", 60.5f, 31},
        {"tree_round", 62.5f, 37}};
    for(const auto& tree : trees) map.AddProp({tree.sprite, {tree.x, tree.y}, 1, 1, ""});

    map.m_spawn = {32, 24};
    return map;
}

void TileMap::Fill(Tile tile, int x0, int y0, int x1, int y1)
{
    for(int y = std::max(y0, 0); y < std::min(y1, m_height); ++y)
        for(int x = std::max(x0, 0); x < std::min(x1, m_width); ++x)
            m_tiles[static_cast<size_t>(y) * m_width + x] = tile;
}

void TileMap::AddProp(Prop prop)
{
    const int left = static_cast<int>(std::floor(prop.base.x - prop.blockWidth * 0.5f));
    const int bottom = static_cast<int>(std::ceil(prop.base.y));
    for(int y = bottom - prop.blockHeight; y < bottom; ++y)
        for(int x = left; x < left + prop.blockWidth; ++x)
            if(Contains(x, y)) m_propBlocked[static_cast<size_t>(y) * m_width + x] = 1;
    // base.y가 같으면 먼저 넣은 것을 먼저 그린다.
    const auto at = std::upper_bound(m_props.begin(), m_props.end(), prop.base.y,
        [](float y, const Prop& other) { return y < other.base.y; });
    m_props.insert(at, std::move(prop));
}

Tile TileMap::At(int x, int y) const
{
    return Contains(x, y) ? m_tiles[static_cast<size_t>(y) * m_width + x] : Tile::Grass;
}

bool TileMap::IsBlocked(int x, int y) const
{
    if(!Contains(x, y)) return true;
    const size_t index = static_cast<size_t>(y) * m_width + x;
    return m_tiles[index] == Tile::Water || m_propBlocked[index];
}
}
