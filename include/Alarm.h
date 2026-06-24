#pragma once

#include <cstdint>
#include <cstring>

enum AlarmMode
{
    ALARM_ONCE = 0,
    ALARM_DAILY,
    ALARM_WEEKLY,
    ALARM_MONTHLY
};

enum AlarmState
{
    ALARM_DISABLE = 0,
    ALARM_ENABLE
};

struct Alarm
{
    int ID;
    char Name[32];
    char Comment[256];
    int Mode;
    char SetTime[64];
    int State;
    std::int64_t NextTriggerTime;
    int SnoozeCount;

    Alarm()
        : ID(0), Mode(ALARM_ONCE), State(ALARM_DISABLE), NextTriggerTime(0), SnoozeCount(0)
    {
        Name[0] = '\0';
        Comment[0] = '\0';
        SetTime[0] = '\0';
    }
};
