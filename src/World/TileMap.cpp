#include "World/TileMap.h"
#include <stdexcept>

namespace lc
{
namespace
{
// '.' 잔디, ',' 밭, '=' 길, '~' 물, '#' 벽, '_' 실내 바닥, 'P' 시작 위치(잔디).
Tile ParseTile(char c)
{
    switch(c)
    {
    case ',': return Tile::Dirt;
    case '=': return Tile::Road;
    case '~': return Tile::Water;
    case '#': return Tile::Wall;
    case '_': return Tile::Floor;
    case '.': case 'P': return Tile::Grass;
    }
    throw std::invalid_argument(std::string("TileMap: unknown tile '") + c + "'");
}
}

TileMap TileMap::FromAscii(const std::vector<std::string>& rows)
{
    TileMap map;
    map.m_height = static_cast<int>(rows.size());
    map.m_width = rows.empty() ? 0 : static_cast<int>(rows[0].size());
    map.m_tiles.reserve(static_cast<size_t>(map.m_width) * map.m_height);
    for(int y = 0; y < map.m_height; ++y)
    {
        const std::string& row = rows[y];
        if(static_cast<int>(row.size()) != map.m_width)
            throw std::invalid_argument("TileMap: row " + std::to_string(y) + " has a different width");
        for(int x = 0; x < map.m_width; ++x)
        {
            map.m_tiles.push_back(ParseTile(row[x]));
            if(row[x] == 'P') map.m_spawn = {x + 0.5f, y + 0.5f};
        }
    }
    return map;
}

// Village·School 씬을 옮기기 전까지 쓰는 임시 배치다.
TileMap TileMap::CreatePlaceholderVillage()
{
    TileMap map = FromAscii({
        "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
        "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
        "........................................",
        "..##########..........#######...#######.",
        "..#________#..........#_____#...#_____#.",
        "..#________#..........#_____#...#_____#.",
        "..#________#..........#_____#...#_____#.",
        "..#________#..........###_###...###_###.",
        "..#________#.............=.........=....",
        "..#####_####.............=.........=....",
        ".......=.................=.........=....",
        ".......=.................=.........=....",
        "========================================",
        "........................................",
        "..,,,,,,,,......=.......................",
        "..,,,,,,,,......=.......................",
        "..,,,,,,,,......=...P...................",
        "..,,,,,,,,......=.......................",
        "................=.......................",
        "........................................",
        "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
        "~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~",
    });
    map.m_landmarks = {
        {"학교", {3.0f, 4.0f}},
        {"상점", {23.0f, 4.0f}},
        {"조직", {33.0f, 4.0f}},
        {"밭", {2.0f, 13.0f}},
    };
    return map;
}

Tile TileMap::At(int x, int y) const
{
    if(x < 0 || y < 0 || x >= m_width || y >= m_height) return Tile::Wall;
    return m_tiles[static_cast<size_t>(y) * m_width + x];
}

bool TileMap::IsBlocked(int x, int y) const
{
    const Tile tile = At(x, y);
    return tile == Tile::Water || tile == Tile::Wall;
}
}
