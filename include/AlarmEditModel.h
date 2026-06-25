#pragma once

#include "Alarm.h"
#include <string>
#include <vector>

struct AlarmEditTimeFields
{
    int Hour = -1;
    int Minute = -1;
};

struct AlarmEditOnceFields
{
    int Year = 0;
    int Month = 0;
    int Day = 0;
    int Hour = -1;
    int Minute = -1;
};

struct AlarmEditWeeklyFields
{
    std::vector<int> Weekdays;
    int Hour = -1;
    int Minute = -1;
};

struct AlarmEditMonthlyFields
{
    std::vector<int> Days;
    int Hour = -1;
    int Minute = -1;
};

struct AlarmEditInput
{
    std::string Name;
    std::string Comment;
    int Mode = ALARM_ONCE;
    AlarmEditOnceFields Once;
    AlarmEditTimeFields Daily;
    AlarmEditWeeklyFields Weekly;
    AlarmEditMonthlyFields Monthly;
};

struct AlarmEditViewModel
{
    std::string Name;
    std::string Comment;
    int Mode = ALARM_ONCE;
    AlarmEditOnceFields Once;
    AlarmEditTimeFields Daily;
    AlarmEditWeeklyFields Weekly;
    AlarmEditMonthlyFields Monthly;
    std::string PreviewText;
};

struct AlarmEditBuildResult
{
    bool Success = false;
    std::string ErrorMessage;
    std::string WarningMessage;
    Alarm AlarmData;
};
