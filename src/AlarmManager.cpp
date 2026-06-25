#include "pch.h"
#include "../include/AlarmManager.h"
#include "../include/TimeManager.h"
#include <fstream>
#include <algorithm>
#include <cctype>
#include <string>
#include <cstdint>
#include <sstream>

static std::string ToLowerCopy(const std::string& value);

namespace
{
    bool IsDigitsOnly(const std::string& value)
    {
        return !value.empty() && std::all_of(value.begin(), value.end(), [](unsigned char c) {
            return std::isdigit(c) != 0;
        });
    }

    bool ParseTimeHMText(const std::string& token, int& hour, int& minute)
    {
        return sscanf_s(token.c_str(), "%d:%d", &hour, &minute) == 2
            && hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
    }

    bool ParseFullDateTimeText(const std::string& token, int& year, int& month, int& day, int& hour, int& minute)
    {
        if (sscanf_s(token.c_str(), "%d-%d-%d %d:%d", &year, &month, &day, &hour, &minute) != 5)
            return false;
        return year >= 1 && month >= 1 && month <= 12 && day >= 1 && day <= 31 && hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
    }

    bool MatchWeeklyToken(const std::string& token, int& weekday)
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

        if (IsDigitsOnly(token))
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

    bool ParseWeeklySortKey(const std::string& setTime, int& firstWeekday, int& hour, int& minute)
    {
        std::istringstream iss(setTime);
        std::string token;
        bool timeFound = false;
        bool dayFound = false;
        firstWeekday = 7;

        while (iss >> token)
        {
            if (token.find(':') != std::string::npos)
            {
                if (!ParseTimeHMText(token, hour, minute))
                    return false;
                timeFound = true;
                continue;
            }

            int weekday = -1;
            if (!MatchWeeklyToken(token, weekday))
                return false;
            firstWeekday = (weekday < firstWeekday) ? weekday : firstWeekday;
            dayFound = true;
        }
        return timeFound && dayFound;
    }

    bool ParseMonthlySortKey(const std::string& setTime, int& firstDay, int& hour, int& minute)
    {
        std::istringstream iss(setTime);
        std::string token;
        bool timeFound = false;
        bool dayFound = false;
        firstDay = 32;

        while (iss >> token)
        {
            if (token.find(':') != std::string::npos)
            {
                if (!ParseTimeHMText(token, hour, minute))
                    return false;
                timeFound = true;
                continue;
            }

            if (!IsDigitsOnly(token))
                return false;

            int day = std::stoi(token);
            if (day < 1 || day > 31)
                return false;
            firstDay = (day < firstDay) ? day : firstDay;
            dayFound = true;
        }
        return timeFound && dayFound;
    }

    std::time_t MakeSortTime(int year, int month, int day, int hour, int minute)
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

    bool ParseSortTimeHM(const std::string& token, int& hour, int& minute)
    {
        return sscanf_s(token.c_str(), "%d:%d", &hour, &minute) == 2
            && hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
    }

    bool ParseSortFullDateTime(const std::string& token, int& year, int& month, int& day, int& hour, int& minute)
    {
        if (sscanf_s(token.c_str(), "%d-%d-%d %d:%d", &year, &month, &day, &hour, &minute) != 5)
            return false;
        return year >= 1 && month >= 1 && month <= 12 && day >= 1 && day <= 31 && hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
    }

    bool ParseSortWeeklyDays(const std::string& setTime, std::vector<int>& days, int& hour, int& minute)
    {
        std::istringstream iss(setTime);
        std::string token;
        days.clear();
        bool timeFound = false;
        while (iss >> token)
        {
            if (token.find(':') != std::string::npos)
            {
                if (!ParseSortTimeHM(token, hour, minute))
                    return false;
                timeFound = true;
                continue;
            }

            int weekday = -1;
            if (!MatchWeeklyToken(token, weekday))
                return false;
            days.push_back(weekday);
        }
        return timeFound && !days.empty();
    }

    bool ParseSortMonthlyDays(const std::string& setTime, std::vector<int>& days, int& hour, int& minute)
    {
        std::istringstream iss(setTime);
        std::string token;
        days.clear();
        bool timeFound = false;
        while (iss >> token)
        {
            if (token.find(':') != std::string::npos)
            {
                if (!ParseSortTimeHM(token, hour, minute))
                    return false;
                timeFound = true;
                continue;
            }

            if (!IsDigitsOnly(token))
                return false;

            int day = std::stoi(token);
            if (day < 1 || day > 31)
                return false;
            days.push_back(day);
        }
        return timeFound && !days.empty();
    }

    std::time_t GetComparableTriggerTime(const Alarm& alarm, std::time_t now)
    {
        if (alarm.State == ALARM_ENABLE && alarm.NextTriggerTime > 0)
            return static_cast<std::time_t>(alarm.NextTriggerTime);

        const std::string text = alarm.SetTime;
        std::tm currentTm = {};
#ifdef _WIN32
        localtime_s(&currentTm, &now);
#else
        localtime_r(&now, &currentTm);
#endif

        if (alarm.Mode == ALARM_ONCE)
        {
            int year = 0, month = 0, day = 0, hour = 0, minute = 0;
            if (!ParseSortFullDateTime(text, year, month, day, hour, minute))
                return 0;
            return MakeSortTime(year, month, day, hour, minute);
        }

        if (alarm.Mode == ALARM_DAILY)
        {
            int hour = 0, minute = 0;
            if (!ParseSortTimeHM(text, hour, minute))
                return 0;
            std::time_t today = MakeSortTime(currentTm.tm_year + 1900, currentTm.tm_mon + 1, currentTm.tm_mday, hour, minute);
            if (today > now)
                return today;
            return today + 24 * 60 * 60;
        }

        if (alarm.Mode == ALARM_WEEKLY)
        {
            std::vector<int> days;
            int hour = 0, minute = 0;
            if (!ParseSortWeeklyDays(text, days, hour, minute))
                return 0;
            std::sort(days.begin(), days.end());
            for (int offset = 0; offset < 7; ++offset)
            {
                std::tm candidate = currentTm;
                std::time_t candidateTime = std::mktime(&candidate) + offset * 24 * 60 * 60;
                candidate = {};
#ifdef _WIN32
                localtime_s(&candidate, &candidateTime);
#else
                localtime_r(&candidateTime, &candidate);
#endif
                for (int day : days)
                {
                    if (candidate.tm_wday == day)
                    {
                        std::time_t target = MakeSortTime(candidate.tm_year + 1900, candidate.tm_mon + 1, candidate.tm_mday, hour, minute);
                        if (target > now)
                            return target;
                    }
                }
            }
            return 0;
        }

        if (alarm.Mode == ALARM_MONTHLY)
        {
            std::vector<int> days;
            int hour = 0, minute = 0;
            if (!ParseSortMonthlyDays(text, days, hour, minute))
                return 0;
            std::sort(days.begin(), days.end());
            for (int day : days)
            {
                std::tm candidate = currentTm;
                candidate.tm_mday = day;
                candidate.tm_hour = hour;
                candidate.tm_min = minute;
                candidate.tm_sec = 0;
                std::time_t target = std::mktime(&candidate);
                if (target > now && candidate.tm_mon == currentTm.tm_mon)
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
                std::time_t target = std::mktime(&nextMonth);
                if (target > now && nextMonth.tm_mon != currentTm.tm_mon)
                    return target;
            }
            return 0;
        }

        return 0;
    }
}

static std::string ToLowerCopy(const std::string& value)
{
    std::string result = value;
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return result;
}

static const char* ModeToText(int mode)
{
    switch (mode)
    {
    case ALARM_ONCE: return "once";
    case ALARM_DAILY: return "daily";
    case ALARM_WEEKLY: return "weekly";
    case ALARM_MONTHLY: return "monthly";
    default: return "";
    }
}

static const char* StateToText(int state)
{
    return state == ALARM_ENABLE ? "enable" : "disable";
}

static void WriteCsvField(std::ofstream& out, const char* text)
{
    out << '"';
    if (text)
    {
        for (const char* p = text; *p != '\0'; ++p)
        {
            if (*p == '"')
                out << "\"\"";
            else
                out << *p;
        }
    }
    out << '"';
}

static std::string ToLowerStringCopy(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

static std::string GetLowerExtension(const std::string& path)
{
    std::string::size_type slash = path.find_last_of("/\\");
    std::string::size_type dot = path.find_last_of('.');
    if (dot == std::string::npos || (slash != std::string::npos && dot < slash))
        return {};
    return ToLowerStringCopy(path.substr(dot));
}

static void WriteTxtField(std::ofstream& out, const char* text)
{
    if (text == nullptr)
        return;

    for (const char* p = text; *p != '\0'; ++p)
    {
        char ch = *p;
        if (ch == '\t' || ch == '\r' || ch == '\n')
            ch = ' ';
        out << ch;
    }
}

AlarmManager::AlarmManager()
{
}

AlarmManager::~AlarmManager()
{
}

// 功能: 从本地文件加载闹钟数据。
// 文件格式是简单的二进制 count + Alarm 数组，不依赖数据库。
// 加载失败时返回 false，由调用方决定是否创建默认数据。
bool AlarmManager::LoadAlarms(const std::string& path)
{
    // 功能: 从本地二进制文件读取闹钟列表。
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs)
        return false;

    int count = 0;
    ifs.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!ifs)
        return false;

    m_alarms.clear();
    for (int i = 0; i < count; ++i)
    {
        Alarm alarm;
        ifs.read(reinterpret_cast<char*>(&alarm), sizeof(alarm));
        if (!ifs)
            return false;
        m_alarms.push_back(alarm);
    }
    return true;
}

// 功能: 保存当前闹钟列表到本地文件。
// 每次保存会覆盖旧文件，保证磁盘数据和内存中的 m_alarms 保持一致。
// 当前工程把 alarms.dat 作为主要持久化文件。
bool AlarmManager::SaveAlarms(const std::string& path) const
{
    // 功能: 把当前闹钟列表保存到本地二进制文件。
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs)
        return false;

    int count = static_cast<int>(m_alarms.size());
    ofs.write(reinterpret_cast<const char*>(&count), sizeof(count));
    if (!ofs)
        return false;

    for (const Alarm& alarm : m_alarms)
    {
        ofs.write(reinterpret_cast<const char*>(&alarm), sizeof(alarm));
        if (!ofs)
            return false;
    }
    return true;
}

bool AlarmManager::AddAlarm(const Alarm& alarm)
{
    // 功能: 新增闹钟，并保证数量上限和 ID 唯一。
    if (static_cast<int>(m_alarms.size()) >= 512)
        return false;

    // Make sure the alarm has a valid ID assigned
    Alarm newAlarm = alarm;
    if (newAlarm.ID <= 0) {
        newAlarm.ID = GetNextId();
    }

    // Verify ID uniqueness
    if (GetAlarm(newAlarm.ID) != nullptr) {
        // Find next available ID if this one is taken
        newAlarm.ID = GetNextId();
    }

    m_alarms.push_back(newAlarm);
    return true;
}

bool AlarmManager::RemoveAlarm(int alarmId)
{
    auto it = std::find_if(m_alarms.begin(), m_alarms.end(), [alarmId](const Alarm& a) { return a.ID == alarmId; });
    if (it == m_alarms.end())
        return false;
    m_alarms.erase(it);
    return true;
}

Alarm* AlarmManager::GetAlarm(int alarmId)
{
    auto it = std::find_if(m_alarms.begin(), m_alarms.end(), [alarmId](const Alarm& a) { return a.ID == alarmId; });
    return it != m_alarms.end() ? &*it : nullptr;
}

const std::vector<Alarm>& AlarmManager::GetAlarms() const
{
    return m_alarms;
}

void AlarmManager::Clear()
{
    m_alarms.clear();
}

int AlarmManager::GetNextId() const
{
    // 功能: 复用最小可用 ID，避免删除后 ID 一直增长。
    static const int MAX_ALARMS = 512;
    bool used[MAX_ALARMS + 2] = { false };
    for (const auto& alarm : m_alarms)
    {
        if (alarm.ID > 0 && alarm.ID <= MAX_ALARMS)
            used[alarm.ID] = true;
    }
    for (int i = 1; i <= MAX_ALARMS; ++i)
    {
        if (!used[i])
            return i;
    }
    return MAX_ALARMS + 1;
}

// 功能: 对闹钟列表进行显示/管理排序。
// 排序优先使用下一次触发时间，其次使用 ID 和名称作为稳定顺序。
// 最后再把启用闹钟排到禁用闹钟前面，方便用户查看。
void AlarmManager::SortAlarms()
{
    // 功能: 按下一次触发时间排序，并把启用闹钟排在前面。
    std::time_t now = TimeManager::GetCurrentTime();
    std::stable_sort(m_alarms.begin(), m_alarms.end(), [now](const Alarm& lhs, const Alarm& rhs) {
        std::time_t lhsTime = GetComparableTriggerTime(lhs, now);
        std::time_t rhsTime = GetComparableTriggerTime(rhs, now);
        if (lhsTime != rhsTime)
            return lhsTime < rhsTime;

        if (lhs.ID != rhs.ID)
            return lhs.ID < rhs.ID;

        return std::strcmp(lhs.Name, rhs.Name) < 0;
    });

    std::stable_partition(m_alarms.begin(), m_alarms.end(), [](const Alarm& alarm) {
        return alarm.State == ALARM_ENABLE;
    });
}

// 功能: 搜索闹钟并返回匹配结果副本。
// 支持名称、备注、设定时间、模式、启用状态的模糊匹配。
// modeFilter 为 -1 时不过滤模式，否则只返回指定模式。
std::vector<Alarm> AlarmManager::SearchAlarms(const std::string& query, int modeFilter) const
{
    // 功能: 按关键字和模式筛选闹钟。
    std::vector<Alarm> result;
    std::string loweredQuery = ToLowerCopy(query);

    for (const auto& alarm : m_alarms)
    {
        if (modeFilter >= 0 && alarm.Mode != modeFilter)
            continue;

        if (!loweredQuery.empty())
        {
            std::string name = ToLowerCopy(alarm.Name);
            std::string comment = ToLowerCopy(alarm.Comment);
            std::string setTime = ToLowerCopy(alarm.SetTime);
            std::string mode = ModeToText(alarm.Mode);
            std::string state = StateToText(alarm.State);

            bool matched = name.find(loweredQuery) != std::string::npos
                || comment.find(loweredQuery) != std::string::npos
                || setTime.find(loweredQuery) != std::string::npos
                || mode.find(loweredQuery) != std::string::npos
                || state.find(loweredQuery) != std::string::npos;
            if (!matched)
                continue;
        }

        result.push_back(alarm);
    }

    return result;
}

// 功能: 导出闹钟列表到用户选择的文件。
// 根据扩展名决定 txt 或 csv 输出方式，默认按 csv 的字段转义规则写入。
// 主窗口会传入当前筛选后的列表，因此导出内容和界面可见内容一致。
bool AlarmManager::ExportAlarms(const std::string& path, const std::vector<Alarm>& alarms) const
{
    // 功能: 导出指定闹钟列表，支持 txt/csv 格式。
    const std::string ext = GetLowerExtension(path);
    if (ext == ".txt")
    {
        std::ofstream out(path, std::ios::trunc);
        if (!out)
            return false;

        out << "ID,Name,Time,Mode,State,Comment\n";
        for (const auto& alarm : alarms)
        {
            out << alarm.ID << ",";
            WriteTxtField(out, alarm.Name);
            out << ",";
            WriteTxtField(out, alarm.SetTime);
            out << ",";
            WriteTxtField(out, ModeToText(alarm.Mode));
            out << ",";
            WriteTxtField(out, StateToText(alarm.State));
            out << ",";
            WriteTxtField(out, alarm.Comment);
            out << '\n';
        }
        return true;
    }

    std::ofstream out(path, std::ios::trunc);
    if (!out)
        return false;

    out << "ID,Name,Time,Mode,State,Comment\n";
    for (const auto& alarm : alarms)
    {
        out << alarm.ID << ",";
        WriteCsvField(out, alarm.Name);
        out << ",";
        WriteCsvField(out, alarm.SetTime);
        out << ",";
        WriteCsvField(out, ModeToText(alarm.Mode));
        out << ",";
        WriteCsvField(out, StateToText(alarm.State));
        out << ",";
        WriteCsvField(out, alarm.Comment);
        out << "\n";
    }

    return true;
}

bool AlarmManager::ExportAlarms(const std::string& path) const
{
    return ExportAlarms(path, m_alarms);
}
