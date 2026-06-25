#include "pch.h"
#include "../include/TimeManager.h"
#include <atomic>
#include <chrono>
#include <sstream>

static std::atomic<long> g_offsetMinutes{0};
static std::atomic<std::int64_t> g_offsetSeconds{0};
static std::atomic<bool> g_hasTestTime{false};
static std::atomic<std::time_t> g_testTime{0};
static std::atomic<long long> g_testStartSteadyNs{0};

void TimeManager::SetOffsetSeconds(std::int64_t seconds)
{
    // 功能: 设置虚拟时间相对系统时间的秒级偏移。
    g_offsetSeconds.store(seconds);
    g_offsetMinutes.store(static_cast<long>(seconds / 60));
}

std::int64_t TimeManager::GetOffsetSeconds()
{
    return g_offsetSeconds.load();
}

void TimeManager::SetOffsetMinutes(long minutes)
{
    SetOffsetSeconds(static_cast<std::int64_t>(minutes) * 60);
}

long TimeManager::GetOffsetMinutes()
{
    return static_cast<long>(g_offsetSeconds.load() / 60);
}

void TimeManager::ResetOffset()
{
    // 功能: 清除虚拟时间偏移，回到系统时间。
    g_offsetMinutes.store(0);
    g_offsetSeconds.store(0);
}

void TimeManager::SetTestTime(std::time_t fixedTime)
{
    // 功能: 测试模式下设置一个会随真实时间推进的固定起点。
    g_testTime.store(fixedTime);
    g_testStartSteadyNs.store(
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
    g_hasTestTime.store(true);
}

void TimeManager::ClearTestTime()
{
    g_hasTestTime.store(false);
}

// 功能: 全项目统一时间入口。
// 主窗口显示、闹钟调度、编辑校验都应该通过这里取时间。
// 返回值等于系统时间或测试时间，再加上虚拟时间偏移。
std::time_t TimeManager::GetCurrentTime()
{
    // 功能: 统一返回当前时间，优先测试时间，再叠加虚拟时间偏移。
    using namespace std::chrono;
    std::time_t t;
    if (g_hasTestTime.load())
    {
        t = g_testTime.load();
        long long startNs = g_testStartSteadyNs.load();
        if (startNs != 0)
        {
            auto nowNs = duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count();
            auto elapsedSeconds = static_cast<std::time_t>((nowNs - startNs) / 1000000000LL);
            t += elapsedSeconds;
        }
    }
    else
    {
        auto now = system_clock::now();
        t = system_clock::to_time_t(now);
    }
    long offset = g_offsetMinutes.load();
    std::int64_t offsetSeconds = g_offsetSeconds.load();
    if (offsetSeconds == 0 && offset != 0)
        offsetSeconds = static_cast<std::int64_t>(offset) * 60;
    return t + static_cast<std::time_t>(offsetSeconds);
}

std::string TimeManager::GetCurrentTimeString()
{
    // 功能: 把统一时间源格式化为可显示字符串。
    std::time_t t = GetCurrentTime();
    std::tm tm;
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[64];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm);
    return std::string(buf);
}
