#include "pch.h"
#include "../include/AlarmScheduler.h"
#include "../include/TimeManager.h"
#include <algorithm>
#include <sstream>
#include <cctype>

static std::string ToLowerCopy(const std::string& value)
{
    std::string result = value;
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return result;
}

static bool MatchWeeklyToken(const std::string& token, int& weekday)
{
    std::string lower = ToLowerCopy(token);
    struct TokenEntry { const char* text; int day; };
    static const TokenEntry entries[] = {
        { "sun", 0 }, { "mon", 1 }, { "tue", 2 }, { "wed", 3 }, { "thu", 4 }, { "fri", 5 }, { "sat", 6 },
        { "sunday", 0 }, { "monday", 1 }, { "tuesday", 2 }, { "wednesday", 3 }, { "thursday", 4 }, { "friday", 5 }, { "saturday", 6 },
    };

    for (const auto& entry : entries)
    {
        if (lower == entry.text)
        {
            weekday = entry.day;
            return true;
        }
    }

    bool numeric = !token.empty() && std::all_of(token.begin(), token.end(), [](unsigned char c) { return std::isdigit(c) != 0; });
    if (numeric)
    {
        int day = std::stoi(token);
        if (day == 7)
        {
            weekday = 0;
            return true;
        }
        if (day >= 1 && day <= 6)
        {
            weekday = day;
            return true;
        }
    }

    return false;
}

std::tm AlarmScheduler::MakeLocalTm(time_t t)
{
    std::tm tm;
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    return tm;
}

time_t AlarmScheduler::MakeTime(int year, int month, int day, int hour, int minute)
{
    std::tm tm = {};
    tm.tm_year = year - 1900;
    tm.tm_mon = month - 1;
    tm.tm_mday = day;
    tm.tm_hour = hour;
    tm.tm_min = minute;
    tm.tm_sec = 0;
    return std::mktime(&tm);
}

bool AlarmScheduler::ParseTimeHM(const std::string& token, int& hour, int& minute)
{
    if (sscanf_s(token.c_str(), "%d:%d", &hour, &minute) != 2)
        return false;
    return hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
}

bool AlarmScheduler::ParseFullDateTime(const std::string& token, int& year, int& month, int& day, int& hour, int& minute)
{
    if (sscanf_s(token.c_str(), "%d-%d-%d %d:%d", &year, &month, &day, &hour, &minute) != 5)
        return false;
    if (year < 1900 || month < 1 || month > 12 || day < 1 || day > 31)
        return false;
    return hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
}

bool AlarmScheduler::ParseWeeklyDays(const std::string& setTime, std::vector<int>& days, int& hour, int& minute)
{
    // 功能: 解析每周闹钟的星期列表和时间。
    std::istringstream iss(setTime);
    std::string token;
    days.clear();
    bool timeFound = false;
    while (iss >> token)
    {
        if (token.find(':') != std::string::npos)
        {
            if (!ParseTimeHM(token, hour, minute))
                return false;
            timeFound = true;
            continue;
        }

        int weekday;
        if (!MatchWeeklyToken(token, weekday))
            return false;
        days.push_back(weekday);
    }
    return timeFound && !days.empty();
}

bool AlarmScheduler::ParseMonthlyDays(const std::string& setTime, std::vector<int>& days, int& hour, int& minute)
{
    // 功能: 解析每月闹钟的日期列表和时间。
    std::istringstream iss(setTime);
    std::string token;
    days.clear();
    bool timeFound = false;
    while (iss >> token)
    {
        if (token.find(':') != std::string::npos)
        {
            if (!ParseTimeHM(token, hour, minute))
                return false;
            timeFound = true;
            continue;
        }

        int day = std::stoi(token);
        if (day < 1 || day > 31)
            return false;
        days.push_back(day);
    }
    return timeFound && !days.empty();
}

bool AlarmScheduler::ContainsAlarm(int alarmId, const std::vector<TriggeredAlarmInfo>& list)
{
    return std::any_of(list.begin(), list.end(), [alarmId](const TriggeredAlarmInfo& info) { return info.AlarmId == alarmId; });
}

AlarmScheduler::AlarmScheduler(AlarmManager& manager)
    : m_manager(manager)
{
}

// 功能: 重新计算所有闹钟的 NextTriggerTime。
// 程序启动、虚拟时间变化、批量修改闹钟后会调用这里。
// 禁用闹钟会清空触发时间，已过期的单次闹钟会自动关闭。
void AlarmScheduler::RecalculateAll()
{
    // 功能: 重新计算全部闹钟的下一次触发时间。
    time_t current = TimeManager::GetCurrentTime();
    for (auto& alarm : const_cast<std::vector<Alarm>&>(m_manager.GetAlarms()))
    {
        if (alarm.State != ALARM_ENABLE)
        {
            alarm.NextTriggerTime = 0;
            alarm.SnoozeCount = 0;
            continue;
        }
        if (alarm.Mode == ALARM_ONCE && CalculateNextTriggerTime(alarm, current) == 0)
        {
            alarm.NextTriggerTime = 0;
            alarm.SnoozeCount = 0;
            if (!IsAlarmTriggered(alarm.ID))
                alarm.State = ALARM_DISABLE;
            continue;
        }
        alarm.NextTriggerTime = CalculateNextTriggerTime(alarm, current);
        alarm.SnoozeCount = 0;
    }
}

void AlarmScheduler::RecalculateAlarm(int alarmId)
{
    // 功能: 重新计算单个闹钟的下一次触发时间。
    Alarm* alarm = m_manager.GetAlarm(alarmId);
    if (!alarm)
        return;

    if (alarm->State != ALARM_ENABLE)
    {
        alarm->NextTriggerTime = 0;
        alarm->SnoozeCount = 0;
        return;
    }

    time_t current = TimeManager::GetCurrentTime();
    alarm->NextTriggerTime = CalculateNextTriggerTime(*alarm, current);
    alarm->SnoozeCount = 0;
}

// 功能: 每秒扫描闹钟是否触发。
// 只检查启用状态且 NextTriggerTime 有效的闹钟。
// 命中的闹钟只加入触发列表，不直接弹窗，弹窗由 UI 层统一处理。
bool AlarmScheduler::Scan()
{
    // 功能: 扫描所有启用闹钟，找出已经到点的闹钟。
    m_triggeredAlarms.clear();
    time_t current = TimeManager::GetCurrentTime();
    for (const auto& alarm : m_manager.GetAlarms())
    {
        if (alarm.State != ALARM_ENABLE)
            continue;
        if (alarm.NextTriggerTime <= 0)
            continue;
        if (current >= alarm.NextTriggerTime)
        {
            if (!ContainsAlarm(alarm.ID, m_triggeredAlarms))
                m_triggeredAlarms.push_back({ alarm.ID, alarm.NextTriggerTime });
        }
    }
    return !m_triggeredAlarms.empty();
}

const std::vector<TriggeredAlarmInfo>& AlarmScheduler::GetTriggeredAlarms() const
{
    return m_triggeredAlarms;
}

std::vector<int> AlarmScheduler::GetTriggeredAlarmIds() const
{
    std::vector<int> ids;
    ids.reserve(m_triggeredAlarms.size());
    for (const auto& info : m_triggeredAlarms)
        ids.push_back(info.AlarmId);
    return ids;
}

bool AlarmScheduler::IsAlarmTriggered(int alarmId) const
{
    return ContainsAlarm(alarmId, m_triggeredAlarms);
}

// 功能: 确认一个已经触发的闹钟。
// 单次闹钟确认后关闭；周期闹钟确认后计算下一轮时间。
// 同时会把该闹钟从当前触发列表中移除。
bool AlarmScheduler::ConfirmAlarm(int alarmId)
{
    // 功能: 确认闹钟；单次闹钟关闭，周期闹钟切到下一次。
    Alarm* alarm = m_manager.GetAlarm(alarmId);
    if (!alarm)
        return false;

    alarm->SnoozeCount = 0;
    if (alarm->Mode == ALARM_ONCE)
    {
        alarm->State = ALARM_DISABLE;
        alarm->NextTriggerTime = 0;
    }
    else
    {
        alarm->NextTriggerTime = CalculateNextTriggerTime(*alarm, TimeManager::GetCurrentTime());
    }
    m_triggeredAlarms.erase(std::remove_if(m_triggeredAlarms.begin(), m_triggeredAlarms.end(), [alarmId](const TriggeredAlarmInfo& info) { return info.AlarmId == alarmId; }), m_triggeredAlarms.end());
    return true;
}

// 功能: 延迟一个已经触发的闹钟。
// baseTime 表示本次响铃的基准触发时间，避免用用户点击时刻造成累计漂移。
// 当前实现最多允许延迟两次，超过后由确认逻辑结束本轮提醒。
bool AlarmScheduler::SnoozeAlarm(int alarmId, int seconds, std::time_t baseTime)
{
    // 功能: 延迟当前闹钟，并限制最多延迟两次。
    Alarm* alarm = m_manager.GetAlarm(alarmId);
    if (!alarm)
        return false;

    if (alarm->SnoozeCount >= 2)
        return false;

    alarm->SnoozeCount += 1;
    time_t current = TimeManager::GetCurrentTime();
    time_t reference = (baseTime > 0) ? baseTime : current;
    time_t target = reference + seconds;
    if (target <= current && seconds > 0)
    {
        time_t elapsed = current - reference;
        time_t intervals = elapsed / seconds + 1;
        target = reference + intervals * seconds;
    }
    alarm->NextTriggerTime = target;
    m_triggeredAlarms.erase(std::remove_if(m_triggeredAlarms.begin(), m_triggeredAlarms.end(), [alarmId](const TriggeredAlarmInfo& info) { return info.AlarmId == alarmId; }), m_triggeredAlarms.end());
    return true;
}

void AlarmScheduler::ResetTriggeredAlarms()
{
    m_triggeredAlarms.clear();
}

// 功能: 根据闹钟模式计算下一次未来触发时间。
// 单次闹钟只接受未来时间；每天、每周、每月闹钟会跳过已过去的时间点。
// 返回 0 表示无法计算有效的下一次触发时间。
std::int64_t AlarmScheduler::CalculateNextTriggerTime(const Alarm& alarm, time_t currentTime)
{
    // 功能: 按闹钟模式计算下一次未来触发时间。
    time_t base = currentTime;
    std::tm currentTm = MakeLocalTm(base);

    if (alarm.Mode == ALARM_ONCE)
    {
        int year, month, day, hour, minute;
        if (!ParseFullDateTime(alarm.SetTime, year, month, day, hour, minute))
            return 0;
        time_t target = MakeTime(year, month, day, hour, minute);
        if (target <= base)
            return 0;
        return target;
    }

    int hour = 0;
    int minute = 0;
    if (alarm.Mode == ALARM_DAILY)
    {
        if (!ParseTimeHM(alarm.SetTime, hour, minute))
            return 0;
        time_t today = MakeTime(currentTm.tm_year + 1900, currentTm.tm_mon + 1, currentTm.tm_mday, hour, minute);
        if (today > base)
            return today;
        return today + 24 * 60 * 60;
    }

    if (alarm.Mode == ALARM_WEEKLY)
    {
        std::vector<int> days;
        if (!ParseWeeklyDays(alarm.SetTime, days, hour, minute))
            return 0;
        for (int offset = 0; offset < 7; ++offset)
        {
            std::tm candidate = currentTm;
            time_t candidateTime = std::mktime(&candidate) + offset * 24 * 60 * 60;
            candidate = MakeLocalTm(candidateTime);
            for (int d : days)
            {
                if (candidate.tm_wday == d)
                {
                    time_t target = MakeTime(candidate.tm_year + 1900, candidate.tm_mon + 1, candidate.tm_mday, hour, minute);
                    if (target > base)
                        return target;
                }
            }
        }
        return 0;
    }

    if (alarm.Mode == ALARM_MONTHLY)
    {
        std::vector<int> days;
        if (!ParseMonthlyDays(alarm.SetTime, days, hour, minute))
            return 0;
        std::sort(days.begin(), days.end());
        for (int day : days)
        {
            if (day < 1 || day > 31)
                continue;
            std::tm candidate = currentTm;
            candidate.tm_mday = day;
            candidate.tm_hour = hour;
            candidate.tm_min = minute;
            candidate.tm_sec = 0;
            time_t target = std::mktime(&candidate);
            if (target > base && candidate.tm_mon == currentTm.tm_mon)
                return target;
        }
        std::tm nextMonth = currentTm;
        nextMonth.tm_mday = 1;
        nextMonth.tm_mon += 1;
        nextMonth.tm_hour = hour;
        nextMonth.tm_min = minute;
        nextMonth.tm_sec = 0;
        std::mktime(&nextMonth);
        for (int day : days)
        {
            nextMonth.tm_mday = day;
            time_t target = std::mktime(&nextMonth);
            if (target > base && nextMonth.tm_mon != currentTm.tm_mon)
                return target;
        }
        return 0;
    }

    return 0;
}
