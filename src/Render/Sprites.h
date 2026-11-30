#pragma once
#include <dyf/Image.h>
#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace lc
{
// 같은 종류 이웃 여부로 모서리·변·가운데 칸을 고르는 9칸 묶음.
struct NineSlice
{
    std::array<dyf::Image, 9> cells; // 행 우선: 위 0..2, 가운데 3..5, 아래 6..8

    const dyf::Image& Pick(bool north, bool south, bool west, bool east) const;
};

// assets/sprites의 PNG로 타일과 오브젝트 이미지를 만든다. 파일이 없으면 빈 이미지로 두고 그리는 쪽이 색으로 대신한다.
class Sprites
{
public:
    static constexpr uint32_t TileSize = 48; // 시트의 칸 크기(px), 월드 1단위

    void Load(const std::string& directory);
    // 위치마다 정해진 잔디 변형. 가끔 풀 무더기 칸이 나온다.
    const dyf::Image& Grass(int x, int y) const;
    const dyf::Image& Object(const std::string& name) const;

    NineSlice lawn, water, road;

private:
    std::vector<dyf::Image> m_grass, m_tufts;
    std::unordered_map<std::string, dyf::Image> m_objects;
    dyf::Image m_empty;
};
}
