#pragma once

#include <string>
#include <ctime>

class TimeManager
{
public:
    static void SetOffsetSeconds(std::int64_t seconds);
    static std::int64_t GetOffsetSeconds();

    static void SetOffsetMinutes(long minutes);
    static long GetOffsetMinutes();
    static void ResetOffset();

    static void SetTestTime(std::time_t fixedTime);
    static void ClearTestTime();

    static std::time_t GetCurrentTime();
    static std::string GetCurrentTimeString();
};
