cmake_minimum_required(VERSION 3.20)
project(LC_dy LANGUAGES CXX)

set(DY_ENGINE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/external/dy_engine")

add_executable(LC
    src/main.cpp
    src/App.cpp
    src/Systems/GameClock.cpp
    src/Gameplay/Player.cpp
    src/Render/Sprites.cpp
    src/World/TileMap.cpp
)
target_compile_features(LC PRIVATE cxx_std_17)
target_include_directories(LC PRIVATE src "${DY_ENGINE_ROOT}/include")
target_link_directories(LC PRIVATE "${DY_ENGINE_ROOT}/lib")
# DY_SIMD_ENABLED는 엔진 빌드의 DY_ENABLE_SIMD=ON과 Math.h 경로를 맞춘다.
target_compile_definitions(LC PRIVATE DY_SIMD_ENABLED=1 LC_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
target_link_libraries(LC PRIVATE dy_engine vulkan)
