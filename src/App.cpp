#include "App.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <stdexcept>

namespace lc
{
namespace
{
constexpr uint32_t WindowWidth = 1280, WindowHeight = 720;
constexpr float FixedStep = 0.02f;   // Unity 기본 Fixed Timestep
constexpr float MaxFrameTime = 0.25f; // 멈춘 뒤 한꺼번에 따라잡는 시간의 상한
constexpr float TimeScales[] = {1, 10, 60};

using Color = dyf::Math::float4;

Color TileColor(Tile tile, bool alternate)
{
    Color color;
    switch(tile)
    {
    case Tile::Grass: color = {0.36f, 0.58f, 0.30f, 1}; break;
    case Tile::Dirt: color = {0.50f, 0.36f, 0.22f, 1}; break;
    case Tile::Road: color = {0.72f, 0.66f, 0.52f, 1}; break;
    case Tile::Water: color = {0.20f, 0.42f, 0.70f, 1}; break;
    case Tile::Wall: color = {0.35f, 0.30f, 0.28f, 1}; break;
    case Tile::Floor: color = {0.78f, 0.70f, 0.56f, 1}; break;
    }
    // 이동이 눈에 보이도록 바둑판 무늬로 명도를 살짝 바꾼다.
    if(alternate) { color.x *= 0.94f; color.y *= 0.94f; color.z *= 0.94f; }
    return color;
}
}

App::App()
    : m_window(WindowWidth, WindowHeight, "LC · dy_engine")
    , m_canvas(WindowWidth, WindowHeight)
    , m_canvasWidth(WindowWidth), m_canvasHeight(WindowHeight)
    , m_actions(m_window.GetInput())
    , m_map(TileMap::CreatePlaceholderVillage())
{
    if(!m_window.GetHandle()) throw std::runtime_error("failed to create the window");
    m_renderer = dyf::Renderer::Create(m_window.GetHandle());
    if(!m_renderer) throw std::runtime_error("failed to create the renderer");

    m_font = dyf::Font::Load(LC_ASSET_DIR "/fonts/NanumGothic.ttf", 20);
    if(!m_font) std::fprintf(stderr, "LC: font not loaded; HUD text is disabled.\n");

    using dyf::Platform::Key;
    m_actions.BindAxis(MoveX, Key::A, Key::D);
    m_actions.BindAxis(MoveX, Key::Left, Key::Right);
    m_actions.BindAxis(MoveY, Key::W, Key::S);
    m_actions.BindAxis(MoveY, Key::Up, Key::Down);
    m_actions.BindButton(Pause, Key::Space);
    m_actions.BindButton(CycleTimeScale, Key::Tab);
    m_actions.BindButton(Quit, Key::Escape);

    m_player.SetPosition(m_map.GetSpawn());
    m_camera.SnapTo(m_player.GetPosition());
}

int App::Run()
{
    m_time.Reset();
    while(m_window.IsRunning())
    {
        dyf::Platform::Window::PollEvents();
        if(!m_window.IsRunning()) break;
        m_actions.Update();

        const float dt = std::min(static_cast<float>(m_time.Tick()), MaxFrameTime);
        Update(dt);
        for(m_fixedAccumulator += dt; m_fixedAccumulator >= FixedStep; m_fixedAccumulator -= FixedStep)
            FixedUpdate(FixedStep);
        LateUpdate(dt);

        const auto size = m_window.GetFramebufferSize();
        if(size.width <= 0 || size.height <= 0) continue; // 최소화 중에는 그리지 않는다.
        if(static_cast<uint32_t>(size.width) != m_canvasWidth || static_cast<uint32_t>(size.height) != m_canvasHeight)
        {
            // Canvas는 CPU 명령 목록이라 창 크기가 바뀌면 새 크기로 다시 만든다.
            m_canvasWidth = static_cast<uint32_t>(size.width);
            m_canvasHeight = static_cast<uint32_t>(size.height);
            m_canvas = dyf::Canvas(m_canvasWidth, m_canvasHeight);
        }
        Draw();
        if(!m_renderer->Render(m_canvas)) return 1;
    }
    return 0;
}

void App::Update(float dt)
{
    if(m_actions.WasPressed(Quit)) m_window.RequestClose();
    if(m_actions.WasPressed(Pause)) m_clock.SetPaused(!m_clock.IsPaused());
    if(m_actions.WasPressed(CycleTimeScale))
    {
        const float* current = std::find(std::begin(TimeScales), std::end(TimeScales), m_clock.GetTimeScale());
        const size_t next = current == std::end(TimeScales)
            ? 0 : (static_cast<size_t>(current - std::begin(TimeScales)) + 1) % std::size(TimeScales);
        m_clock.SetTimeScale(TimeScales[next]);
    }

    m_player.SetMoveInput({m_actions.GetAxis(MoveX), m_actions.GetAxis(MoveY)});

    const ClockChanges changes = m_clock.Tick(dt);
    // 시간 단위가 넘어갈 때 각 시스템을 갱신한다(Schedule·Student·Village 포팅 지점).
    if(changes.week) std::printf("LC: %d주차 시작\n", m_clock.GetWeek());
}

void App::FixedUpdate(float dt)
{
    m_player.FixedUpdate(m_map, dt);
}

void App::LateUpdate(float dt)
{
    m_camera.Follow(m_player.GetPosition(), dt);
}

void App::Draw()
{
    m_canvas.Clear({0.05f, 0.06f, 0.08f, 1});
    DrawWorld();
    DrawHud();
}

void App::DrawWorld()
{
    const Vec2 screen{static_cast<float>(m_canvasWidth), static_cast<float>(m_canvasHeight)};
    const float ppu = m_camera.pixelsPerUnit;
    const Vec2 origin = m_camera.ScreenOrigin(screen);

    // 화면에 걸친 타일만 기록한다.
    const int x0 = std::max(0, static_cast<int>(std::floor(-origin.x / ppu)));
    const int y0 = std::max(0, static_cast<int>(std::floor(-origin.y / ppu)));
    const int x1 = std::min(m_map.GetWidth(), static_cast<int>(std::ceil((screen.x - origin.x) / ppu)));
    const int y1 = std::min(m_map.GetHeight(), static_cast<int>(std::ceil((screen.y - origin.y) / ppu)));
    for(int y = y0; y < y1; ++y)
        for(int x = x0; x < x1; ++x)
            m_canvas.FillRect({origin.x + x * ppu, origin.y + y * ppu, ppu, ppu}, TileColor(m_map.At(x, y), (x + y) & 1));

    if(m_font)
        for(const Landmark& landmark : m_map.GetLandmarks())
        {
            const Vec2 p = m_camera.WorldToScreen(landmark.position, screen);
            m_canvas.Text(*m_font, landmark.name, (p + Vec2{2, 2}).ToDyf(), {0, 0, 0, 0.6f});
            m_canvas.Text(*m_font, landmark.name, p.ToDyf());
        }

    // 플레이어: 충돌 상자와 바라보는 방향.
    const Vec2 center = m_camera.WorldToScreen(m_player.GetPosition(), screen);
    const float half = Player::HalfSize * ppu;
    m_canvas.FillRect({center.x - half, center.y - half, half * 2, half * 2}, {0.95f, 0.85f, 0.35f, 1});
    m_canvas.FillCircle((center + m_player.GetFacing() * half).ToDyf(), ppu * 0.08f, {0.15f, 0.10f, 0.05f, 1});
}

void App::DrawHud()
{
    m_canvas.FillRect({12, 12, 300, 64}, {0, 0, 0, 0.55f});
    if(!m_font) return;

    char line[128];
    std::snprintf(line, sizeof(line), "%d주차 %s요일  %02d:%02d",
        m_clock.GetWeek(), GameClock::WeekdayName(m_clock.GetWeekday()), m_clock.GetHour(), m_clock.GetMinute());
    m_canvas.Text(*m_font, line, {24, 20});
    std::snprintf(line, sizeof(line), "%s  ·  x%g%s", GameClock::PhaseName(m_clock.GetPhase()),
        m_clock.GetTimeScale(), m_clock.IsPaused() ? "  (일시정지)" : "");
    m_canvas.Text(*m_font, line, {24, 46}, {0.8f, 0.85f, 0.9f, 1});

    m_canvas.Text(*m_font, "WASD·방향키 이동   Space 일시정지   Tab 배속   Esc 종료",
        {12, static_cast<float>(m_canvasHeight) - 32}, {1, 1, 1, 0.7f});
}
}
