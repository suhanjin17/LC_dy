#pragma once
#include <dyf.h>
#include <dyf/Platform/ActionMap.h>
#include <memory>
#include <string_view>

#include "Gameplay/Player.h"
#include "Render/Sprites.h"
#include "Systems/GameClock.h"
#include "World/Camera2D.h"
#include "World/TileMap.h"

namespace lc
{
// 입력 동작. Unity InputSystem_Actions의 Move 등에 대응한다.
enum Action : dyf::Platform::ActionId { MoveX, MoveY, Pause, CycleTimeScale, Quit };

// 창·렌더러와 게임 루프를 소유한다. 한 프레임은 Update → FixedUpdate(고정 간격) → LateUpdate → Draw 순서다.
class App
{
public:
    App();
    int Run();

private:
    void Update(float dt);
    void FixedUpdate(float dt);
    void LateUpdate(float dt);
    // 카메라 중심을 맵 안쪽으로 제한해 맵 밖이 보이지 않게 한다.
    Vec2 ClampCamera(Vec2 target) const;

    void Draw();
    void DrawGround(Vec2 origin, Vec2 screen);
    void DrawProp(const Prop& prop, Vec2 origin, Vec2 screen);
    void DrawPlayer(Vec2 origin);
    // 시간대 색조와 밤의 창문 불빛.
    void DrawLighting(Vec2 origin, Vec2 screen);
    void DrawLabels(Vec2 origin);
    void DrawHud();
    float MeasureText(std::string_view text) const;

    // 선언 순서대로 만들고 역순으로 정리한다. 창은 Renderer보다 오래 살아 있어야 한다.
    dyf::Platform::Window m_window;
    std::unique_ptr<dyf::Renderer> m_renderer;
    dyf::Canvas m_canvas;
    uint32_t m_canvasWidth = 0, m_canvasHeight = 0;
    std::unique_ptr<dyf::Font> m_font;
    dyf::Platform::ActionMap m_actions;
    dyf::Platform::Time m_time;
    float m_fixedAccumulator = 0;

    Sprites m_sprites;
    GameClock m_clock;
    TileMap m_map;
    Player m_player;
    Camera2D m_camera;
};
}
