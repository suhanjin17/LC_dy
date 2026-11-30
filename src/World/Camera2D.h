#pragma once
#include "Core/Vec2.h"
#include <algorithm>
#include <cmath>

namespace lc
{
// CameraFollow2D의 포팅. position(월드, 타일 단위)이 화면 중앙에 온다.
struct Camera2D
{
    Vec2 position;
    float pixelsPerUnit = 48; // LC 스프라이트 PPU
    float smoothTime = 0.12f; // CameraFollow2D.smoothTime
    Vec2 velocity;

    void SnapTo(Vec2 target) { position = target; velocity = {}; }
    void Follow(Vec2 target, float dt)
    {
        if(smoothTime <= 0) { SnapTo(target); return; }
        position.x = SmoothDamp(position.x, target.x, velocity.x, dt);
        position.y = SmoothDamp(position.y, target.y, velocity.y, dt);
    }

    // 화면 크기 기준으로 월드 원점이 놓일 픽셀. 정수로 맞춰 타일 사이 틈을 없앤다.
    Vec2 ScreenOrigin(Vec2 screenSize) const
    {
        return {std::round(screenSize.x * 0.5f - position.x * pixelsPerUnit),
                std::round(screenSize.y * 0.5f - position.y * pixelsPerUnit)};
    }
    Vec2 WorldToScreen(Vec2 world, Vec2 screenSize) const { return ScreenOrigin(screenSize) + world * pixelsPerUnit; }

private:
    // Unity Mathf.SmoothDamp와 같은 임계 감쇠 근사다.
    float SmoothDamp(float current, float target, float& speed, float dt) const
    {
        if(dt <= 0) return current;
        const float omega = 2 / std::max(0.0001f, smoothTime);
        const float x = omega * dt;
        const float decay = 1 / (1 + x + 0.48f * x * x + 0.235f * x * x * x);
        const float change = current - target;
        const float temp = (speed + omega * change) * dt;
        speed = (speed - omega * temp) * decay;
        float output = target + (change + temp) * decay;
        if((target - current > 0) == (output > target)) { output = target; speed = 0; } // 목표를 지나치지 않는다.
        return output;
    }
};
}
