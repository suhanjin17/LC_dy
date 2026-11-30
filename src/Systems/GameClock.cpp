#include "Systems/GameClock.h"

namespace lc
{
ClockChanges GameClock::Tick(float realSeconds)
{
    if(m_paused || realSeconds <= 0) return {};
    m_accumulator += realSeconds * m_timeScale;
    const int minutes = static_cast<int>(m_accumulator / RealSecondsPerGameMinute);
    m_accumulator -= minutes * RealSecondsPerGameMinute;
    return AddMinutes(minutes);
}

ClockChanges GameClock::AddMinutes(int minutes)
{
    ClockChanges changes;
    if(minutes <= 0) return changes;

    const int previousWeek = GetWeek();
    const DayPhase previousPhase = m_phase;
    changes.minute = true;

    m_minute += minutes;
    changes.hour = m_minute >= 60;
    m_hour += m_minute / 60;
    m_minute %= 60;
    if(m_hour >= DayEndHour)
    {
        m_hour = DayStartHour;
        m_minute = 0;
        ++m_day;
        changes.day = true;
    }

    m_phase = PhaseAt(m_hour);
    changes.phase = m_phase != previousPhase;
    changes.week = GetWeek() != previousWeek;
    return changes;
}

DayPhase GameClock::PhaseAt(int hour)
{
    if(hour >= 6 && hour < 9) return DayPhase::Morning;
    if(hour >= 9 && hour < 10) return DayPhase::Meal1;
    if(hour >= 10 && hour < 13) return DayPhase::Afternoon;
    if(hour >= 13 && hour < 14) return DayPhase::Meal2;
    if(hour >= 14 && hour < 17) return DayPhase::Evening;
    return DayPhase::Night;
}

const char* GameClock::PhaseName(DayPhase phase)
{
    switch(phase)
    {
    case DayPhase::Morning: return "아침";
    case DayPhase::Meal1: return "식사";
    case DayPhase::Afternoon: return "점심";
    case DayPhase::Meal2: return "식사";
    case DayPhase::Evening: return "저녁";
    case DayPhase::Night: return "밤";
    }
    return "";
}

const char* GameClock::WeekdayName(int weekday)
{
    static const char* const names[] = {"월", "화", "수", "목", "금", "토", "일"};
    return weekday >= 0 && weekday < 7 ? names[weekday] : "";
}
}
