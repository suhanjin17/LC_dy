#pragma once
#include <cstdint>

namespace lc
{
// LC.Systems.TimeOfDay. 수업 슬롯 3개(아침·점심·저녁)와 식사 2번, 밤으로 나뉜다.
enum class DayPhase : uint8_t { Morning, Meal1, Afternoon, Meal2, Evening, Night };

// Tick 한 번 동안 넘어간 단위. Unity의 OnTimeChanged/OnTimeOfDayChanged/OnDayChanged 이벤트와
// TransitionToNextWeek 호출 대신 호출자가 플래그를 확인해 각 시스템을 갱신한다.
struct ClockChanges
{
    bool minute = false, hour = false, phase = false, day = false, week = false;
};

// LC.Systems.TimeManager의 포팅. 하루는 06:00~22:00이며 1일차는 월요일이다.
class GameClock
{
public:
    static constexpr int DayStartHour = 6, DayEndHour = 22;
    // 배속 1 기준 게임 1분에 걸리는 실제 초. Unity 기본 배속 10이면 0.6초다.
    static constexpr float RealSecondsPerGameMinute = 6.0f;

    ClockChanges Tick(float realSeconds);
    // 22시에 도달하면 남은 밤 시간은 버리고 다음 날 06:00으로 넘어간다.
    ClockChanges AddMinutes(int minutes);

    void SetPaused(bool paused) { m_paused = paused; }
    bool IsPaused() const { return m_paused; }
    void SetTimeScale(float scale) { m_timeScale = scale > 0 ? scale : 0; }
    float GetTimeScale() const { return m_timeScale; }

    int GetDay() const { return m_day; }
    int GetWeek() const { return (m_day - 1) / 7 + 1; }
    int GetWeekday() const { return (m_day - 1) % 7; } // 0 = 월요일
    int GetHour() const { return m_hour; }
    int GetMinute() const { return m_minute; }
    DayPhase GetPhase() const { return m_phase; }

    static DayPhase PhaseAt(int hour);
    static const char* PhaseName(DayPhase phase);
    static const char* WeekdayName(int weekday);

private:
    float m_timeScale = 10; // TimeManager.timeScale 기본값
    float m_accumulator = 0;
    int m_day = 1, m_hour = DayStartHour, m_minute = 0;
    DayPhase m_phase = DayPhase::Morning;
    bool m_paused = false;
};
}
