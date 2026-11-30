#include "App.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace lc
{
namespace
{
constexpr uint32_t WindowWidth = 1280, WindowHeight = 720;
constexpr float FixedStep = 0.02f;   // Unity 기본 Fixed Timestep
constexpr float MaxFrameTime = 0.25f; // 멈춘 뒤 한꺼번에 따라잡는 시간의 상한
constexpr float TimeScales[] = {1, 10, 60};

using Color = dyf::Math::float4;

// 스프라이트가 없을 때 쓰는 색.
Color TileColor(Tile tile)
{
    switch(tile)
    {
    case Tile::Grass: return {0.36f, 0.45f, 0.20f, 1};
    case Tile::Lawn: return {0.45f, 0.62f, 0.25f, 1};
    case Tile::Road: return {0.68f, 0.56f, 0.32f, 1};
    case Tile::Water: return {0.16f, 0.45f, 0.45f, 1};
    case Tile::Farm: return {0.45f, 0.32f, 0.20f, 1};
    }
    return {1, 0, 1, 1};
}

// 시간대 색조 (분 단위 키프레임). 낮에는 투명하다.
Color SkyTint(float minute)
{
    struct Key { float minute; Color color; };
    static const Key keys[] = {
        {6 * 60, {1.00f, 0.62f, 0.35f, 0.22f}}, {8 * 60, {1, 0.9f, 0.8f, 0}}, {16 * 60, {1, 0.9f, 0.8f, 0}},
        {18 * 60, {0.95f, 0.45f, 0.25f, 0.22f}}, {19.5f * 60, {0.10f, 0.12f, 0.35f, 0.45f}},
        {22 * 60, {0.04f, 0.06f, 0.20f, 0.60f}}};
    if(minute <= keys[0].minute) return keys[0].color;
    for(size_t i = 1; i < std::size(keys); ++i)
        if(minute <= keys[i].minute)
        {
            const Key& a = keys[i - 1];
            const Key& b = keys[i];
            const float t = (minute - a.minute) / (b.minute - a.minute);
            return {a.color.x + (b.color.x - a.color.x) * t, a.color.y + (b.color.y - a.color.y) * t,
                    a.color.z + (b.color.z - a.color.z) * t, a.color.w + (b.color.w - a.color.w) * t};
        }
    return keys[std::size(keys) - 1].color;
}

// 건물 창문·문 위치 (스프라이트 왼쪽 위 기준 비율). 밤에 불빛을 그린다.
const std::vector<Vec2>& WindowLights(const std::string& sprite)
{
    static const std::unordered_map<std::string, std::vector<Vec2>> lights = {
        {"school", {{0.23f, 0.63f}, {0.50f, 0.63f}, {0.76f, 0.63f}, {0.27f, 0.87f}, {0.72f, 0.87f}, {0.50f, 0.91f}}},
        {"shop", {{0.14f, 0.75f}, {0.34f, 0.75f}, {0.53f, 0.77f}, {0.77f, 0.79f}}},
        {"office", {{0.30f, 0.55f}, {0.68f, 0.55f}, {0.30f, 0.82f}, {0.68f, 0.82f}, {0.41f, 0.83f}}},
        {"house_red", {{0.26f, 0.84f}, {0.68f, 0.63f}}},
        {"house_porch", {{0.30f, 0.82f}, {0.74f, 0.85f}}},
        {"house_white", {{0.50f, 0.47f}, {0.27f, 0.64f}, {0.50f, 0.64f}, {0.73f, 0.64f}, {0.46f, 0.83f}, {0.73f, 0.83f}}}};
    static const std::vector<Vec2> none;
    const auto found = lights.find(sprite);
    return found == lights.end() ? none : found->second;
}
}

App::App()
    : m_window(WindowWidth, WindowHeight, "LC · dy_engine")
    , m_canvas(WindowWidth, WindowHeight)
    , m_canvasWidth(WindowWidth), m_canvasHeight(WindowHeight)
    , m_actions(m_window.GetInput())
    , m_map(TileMap::CreateVillage())
{
    if(!m_window.GetHandle()) throw std::runtime_error("failed to create the window");
    m_renderer = dyf::Renderer::Create(m_window.GetHandle());
    if(!m_renderer) throw std::runtime_error("failed to create the renderer");

    m_font = dyf::Font::Load(LC_ASSET_DIR "/fonts/NanumGothic.ttf", 20);
    if(!m_font) std::fprintf(stderr, "LC: font not loaded; HUD text is disabled.\n");
    m_sprites.Load(LC_ASSET_DIR "/sprites");

    using dyf::Platform::Key;
    m_actions.BindAxis(MoveX, Key::A, Key::D);
    m_actions.BindAxis(MoveX, Key::Left, Key::Right);
    m_actions.BindAxis(MoveY, Key::W, Key::S);
    m_actions.BindAxis(MoveY, Key::Up, Key::Down);
    m_actions.BindButton(Pause, Key::Space);
    m_actions.BindButton(CycleTimeScale, Key::Tab);
    m_actions.BindButton(Quit, Key::Escape);

    m_player.SetPosition(m_map.GetSpawn());
    m_camera.SnapTo(ClampCamera(m_player.GetPosition()));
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
    m_camera.Follow(ClampCamera(m_player.GetPosition()), dt);
}

Vec2 App::ClampCamera(Vec2 target) const
{
    const float ppu = m_camera.pixelsPerUnit;
    const auto axis = [](float value, float half, float size)
        { return size <= half * 2 ? size * 0.5f : std::clamp(value, half, size - half); };
    return {axis(target.x, m_canvasWidth * 0.5f / ppu, static_cast<float>(m_map.GetWidth())),
            axis(target.y, m_canvasHeight * 0.5f / ppu, static_cast<float>(m_map.GetHeight()))};
}

void App::Draw()
{
    m_canvas.Clear({0.05f, 0.06f, 0.08f, 1});
    const Vec2 screen{static_cast<float>(m_canvasWidth), static_cast<float>(m_canvasHeight)};
    const Vec2 origin = m_camera.ScreenOrigin(screen);

    DrawGround(origin, screen);
    // base.y 순으로 그리고, 플레이어는 발 위치에 맞춰 그 사이에 끼운다.
    const float playerY = m_player.GetPosition().y + Player::HalfSize;
    bool playerDrawn = false;
    for(const Prop& prop : m_map.GetProps())
    {
        if(!playerDrawn && prop.base.y > playerY) { DrawPlayer(origin); playerDrawn = true; }
        DrawProp(prop, origin, screen);
    }
    if(!playerDrawn) DrawPlayer(origin);

    DrawLighting(origin, screen);
    DrawLabels(origin);
    DrawHud();
}

void App::DrawGround(Vec2 origin, Vec2 screen)
{
    const float ppu = m_camera.pixelsPerUnit;
    const int x0 = std::max(0, static_cast<int>(std::floor(-origin.x / ppu)));
    const int y0 = std::max(0, static_cast<int>(std::floor(-origin.y / ppu)));
    const int x1 = std::min(m_map.GetWidth(), static_cast<int>(std::ceil((screen.x - origin.x) / ppu)));
    const int y1 = std::min(m_map.GetHeight(), static_cast<int>(std::ceil((screen.y - origin.y) / ppu)));
    for(int y = y0; y < y1; ++y)
        for(int x = x0; x < x1; ++x)
        {
            const Tile tile = m_map.At(x, y);
            const dyf::Rectangle rect{origin.x + x * ppu, origin.y + y * ppu, ppu, ppu};
            // 맵 밖은 같은 종류로 보아 가장자리에 테두리가 생기지 않게 한다.
            const auto same = [&](int dx, int dy)
                { return !m_map.Contains(x + dx, y + dy) || m_map.At(x + dx, y + dy) == tile; };
            const bool n = same(0, -1), s = same(0, 1), w = same(-1, 0), e = same(1, 0);
            const dyf::Image* image = nullptr;
            Color tint{1, 1, 1, 1};
            switch(tile)
            {
            case Tile::Grass: image = &m_sprites.Grass(x, y); break;
            case Tile::Lawn: image = &m_sprites.lawn.Pick(n, s, w, e); break;
            case Tile::Water: image = &m_sprites.water.Pick(n, s, w, e); break;
            case Tile::Road: image = &m_sprites.road.Pick(n, s, w, e); break;
            case Tile::Farm: image = &m_sprites.road.Pick(n, s, w, e); tint = {0.72f, 0.58f, 0.48f, 1}; break;
            }
            if(tile == Tile::Road || tile == Tile::Farm) // 길 가장자리가 투명해서 아래에 잔디를 깐다.
            {
                const dyf::Image& grass = m_sprites.Grass(x, y);
                if(grass.IsValid()) m_canvas.Image(grass, rect);
            }
            if(image && image->IsValid()) m_canvas.Image(*image, rect, tint);
            else m_canvas.FillRect(rect, TileColor(tile));
        }
}

void App::DrawProp(const Prop& prop, Vec2 origin, Vec2 screen)
{
    if(prop.sprite.empty()) return;
    const float ppu = m_camera.pixelsPerUnit;
    const dyf::Image& image = m_sprites.Object(prop.sprite);
    if(!image.IsValid()) // 스프라이트가 없으면 막는 영역만 표시한다.
    {
        m_canvas.FillRect({origin.x + (prop.base.x - prop.blockWidth * 0.5f) * ppu,
            origin.y + (prop.base.y - prop.blockHeight) * ppu, prop.blockWidth * ppu, prop.blockHeight * ppu},
            {0.55f, 0.42f, 0.30f, 1});
        return;
    }
    const float scale = ppu / Sprites::TileSize;
    const float width = image.GetWidth() * scale, height = image.GetHeight() * scale;
    const float x = std::round(origin.x + prop.base.x * ppu - width * 0.5f);
    const float y = std::round(origin.y + prop.base.y * ppu - height);
    if(x > screen.x || y > screen.y || x + width < 0 || y + height < 0) return;
    m_canvas.Image(image, {x, y, width, height});
}

void App::DrawPlayer(Vec2 origin)
{
    // 캐릭터 스프라이트가 없어 도형으로 그린다: 그림자, 교복, 머리, 얼굴.
    const float ppu = m_camera.pixelsPerUnit;
    const Vec2 position = m_player.GetPosition();
    const Vec2 feet{std::round(origin.x + position.x * ppu), std::round(origin.y + (position.y + Player::HalfSize) * ppu)};
    m_canvas.FillCircle({feet.x, feet.y - ppu * 0.05f}, ppu * 0.24f, {0, 0, 0, 0.22f});
    m_canvas.FillRect({feet.x - ppu * 0.2f, feet.y - ppu * 0.62f, ppu * 0.4f, ppu * 0.56f}, {0.20f, 0.30f, 0.55f, 1});
    const Vec2 head{feet.x, feet.y - ppu * 0.82f};
    m_canvas.FillCircle(head.ToDyf(), ppu * 0.24f, {0.36f, 0.22f, 0.12f, 1});
    const Vec2 facing = m_player.GetFacing();
    if(facing.y < -0.5f) return; // 뒤를 보면 머리만 보인다.
    const Vec2 face = head + Vec2{facing.x * ppu * 0.06f, ppu * 0.05f};
    m_canvas.FillCircle(face.ToDyf(), ppu * 0.18f, {0.98f, 0.84f, 0.68f, 1});
    for(const float side : {-1.0f, 1.0f})
        m_canvas.FillCircle({face.x + facing.x * ppu * 0.05f + side * ppu * 0.07f, face.y + ppu * 0.02f},
            ppu * 0.03f, {0.15f, 0.10f, 0.08f, 1});
}

void App::DrawLighting(Vec2 origin, Vec2 screen)
{
    const float minute = m_clock.GetHour() * 60.0f + m_clock.GetMinute();
    const Color tint = SkyTint(minute);
    if(tint.w > 0) m_canvas.FillRect({0, 0, screen.x, screen.y}, tint);

    const float night = std::clamp((minute - 17.5f * 60) / 120.0f, 0.0f, 1.0f);
    if(night <= 0) return;
    const float ppu = m_camera.pixelsPerUnit, scale = ppu / Sprites::TileSize;
    for(const Prop& prop : m_map.GetProps())
    {
        const std::vector<Vec2>& lights = WindowLights(prop.sprite);
        const dyf::Image& image = m_sprites.Object(prop.sprite);
        if(lights.empty() || !image.IsValid()) continue;
        const float width = image.GetWidth() * scale, height = image.GetHeight() * scale;
        const Vec2 topLeft{origin.x + prop.base.x * ppu - width * 0.5f, origin.y + prop.base.y * ppu - height};
        for(const Vec2& light : lights)
        {
            const Vec2 p = topLeft + Vec2{light.x * width, light.y * height};
            if(p.x < -40 || p.y < -40 || p.x > screen.x + 40 || p.y > screen.y + 40) continue;
            m_canvas.FillCircle(p.ToDyf(), 26 * scale, {1.0f, 0.78f, 0.42f, 0.08f * night});
            m_canvas.FillCircle(p.ToDyf(), 15 * scale, {1.0f, 0.78f, 0.42f, 0.14f * night});
            m_canvas.FillCircle(p.ToDyf(), 7 * scale, {1.0f, 0.85f, 0.55f, 0.30f * night});
        }
    }
}

void App::DrawLabels(Vec2 origin)
{
    if(!m_font) return;
    const float ppu = m_camera.pixelsPerUnit, scale = ppu / Sprites::TileSize;
    for(const Prop& prop : m_map.GetProps())
    {
        if(prop.label.empty()) continue;
        const dyf::Image& image = m_sprites.Object(prop.sprite);
        const float top = prop.sprite.empty() || !image.IsValid() ? 0 : image.GetHeight() * scale + 6;
        const float x = std::round(origin.x + prop.base.x * ppu - MeasureText(prop.label) * 0.5f);
        const float y = std::round(origin.y + prop.base.y * ppu - top - m_font->GetLineHeight());
        m_canvas.Text(*m_font, prop.label, {x + 2, y + 2}, {0, 0, 0, 0.6f});
        m_canvas.Text(*m_font, prop.label, {x, y});
    }
}

float App::MeasureText(std::string_view text) const
{
    float width = 0;
    uint32_t previous = 0;
    for(size_t at = 0; at < text.size();)
    {
        const uint32_t codepoint = dyf::DecodeUtf8(text, at);
        dyf::FontGlyph glyph;
        if(!m_font->GetGlyph(codepoint, glyph)) continue;
        if(previous) width += m_font->GetKerning(previous, codepoint);
        width += glyph.advance;
        previous = codepoint;
    }
    return width;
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
