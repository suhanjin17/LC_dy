#include "Render/Sprites.h"
#include <cstdio>
#include <cstring>
#include <utility>

namespace lc
{
namespace
{
using CellIndex = std::pair<uint32_t, uint32_t>; // 열, 행

dyf::Image LoadSheet(const std::string& path)
{
    dyf::Image image;
    if(!dyf::LoadImage(path, image)) std::fprintf(stderr, "LC: sprite not loaded: %s\n", path.c_str());
    return image;
}

dyf::Image Cell(const dyf::Image& sheet, CellIndex cell)
{
    constexpr uint32_t size = Sprites::TileSize;
    const uint32_t x = cell.first * size, y = cell.second * size;
    if(!sheet.IsValid() || x + size > sheet.GetWidth() || y + size > sheet.GetHeight()) return {};
    const auto& source = sheet.GetPixels();
    std::vector<uint8_t> pixels(size * size * 4);
    for(uint32_t row = 0; row < size; ++row)
        std::memcpy(&pixels[row * size * 4], &source[((y + row) * sheet.GetWidth() + x) * 4], size * 4);
    return dyf::Image(size, size, std::move(pixels));
}

// left·top 칸이 바깥 모서리이고, 그다음 칸을 변·가운데로 쓴다.
NineSlice Slice(const dyf::Image& sheet, uint32_t left, uint32_t top, uint32_t right, uint32_t bottom)
{
    NineSlice slice;
    const uint32_t columns[] = {left, left + 1, right}, rows[] = {top, top + 1, bottom};
    for(int r = 0; r < 3; ++r)
        for(int c = 0; c < 3; ++c)
            slice.cells[r * 3 + c] = Cell(sheet, {columns[c], rows[r]});
    return slice;
}
}

const dyf::Image& NineSlice::Pick(bool north, bool south, bool west, bool east) const
{
    const int row = !north ? 0 : !south ? 2 : 1;
    const int column = !west ? 0 : !east ? 2 : 1;
    return cells[row * 3 + column];
}

void Sprites::Load(const std::string& directory)
{
    // ground.png(10x7칸): 올리브색 잔디 채움 칸, 풀 무더기 칸, 밝은 잔디밭 9칸.
    static constexpr CellIndex grass[] = {{2, 3}, {3, 3}, {1, 4}, {2, 4}, {3, 4}, {2, 5}, {3, 5}};
    static constexpr CellIndex tufts[] = {{3, 1}, {6, 1}, {7, 0}, {9, 1}};
    const dyf::Image ground = LoadSheet(directory + "/ground.png");
    for(const CellIndex cell : grass) m_grass.push_back(Cell(ground, cell));
    for(const CellIndex cell : tufts) m_tufts.push_back(Cell(ground, cell));
    lawn = Slice(ground, 5, 2, 9, 6);
    water = Slice(LoadSheet(directory + "/water.png"), 0, 2, 5, 7);
    road = Slice(LoadSheet(directory + "/road.png"), 0, 3, 2, 5);

    static const char* const objects[] = {
        "school", "shop", "office", "house_red", "house_porch", "house_white",
        "tree_big", "tree_round", "tree_autumn", "tree_pine", "tree_fruit", "bush",
        "crop_cabbage", "crop_radish", "crop_carrot", "crop_berry", "fence"};
    for(const char* name : objects) m_objects[name] = LoadSheet(directory + "/" + name + ".png");
}

const dyf::Image& Sprites::Grass(int x, int y) const
{
    uint32_t hash = static_cast<uint32_t>(x) * 73856093u ^ static_cast<uint32_t>(y) * 19349663u;
    hash ^= hash >> 13;
    hash *= 0x5bd1e995u;
    hash ^= hash >> 15;
    if(!m_tufts.empty() && hash % 100 < 8) return m_tufts[(hash / 100) % m_tufts.size()];
    return m_grass.empty() ? m_empty : m_grass[hash % m_grass.size()];
}

const dyf::Image& Sprites::Object(const std::string& name) const
{
    const auto found = m_objects.find(name);
    return found == m_objects.end() ? m_empty : found->second;
}
}
