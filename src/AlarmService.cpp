#include "pch.h"
#include "../include/AlarmService.h"
#include "../include/AlarmConfig.h"
#include "../include/TimeManager.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <sstream>

namespace
{
std::string ToLowerCopy(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

std::string FormatTimeText(std::time_t time)
{
    std::tm tm;
#ifdef _WIN32
    localtime_s(&tm, &time);
#else
    localtime_r(&time, &tm);
#endif

    char buffer[32] = {};
    sprintf_s(buffer, "%04d-%02d-%02d %02d:%02d:%02d",
        tm.tm_year + 1900,
        tm.tm_mon + 1,
        tm.tm_mday,
        tm.tm_hour,
        tm.tm_min,
        tm.tm_sec);
    return buffer;
}

bool IsValidHourMinute(int hour, int minute)
{
    return hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
}

std::tm MakeLocalTm(std::time_t time)
{
    std::tm tm;
#ifdef _WIN32
    localtime_s(&tm, &time);
#else
    localtime_r(&time, &tm);
#endif
    return tm;
}

bool IsDigitsOnly(const std::string& value)
{
    return !value.empty() && std::all_of(value.begin(), value.end(), [](unsigned char c) {
        return std::isdigit(c) != 0;
    });
}

int WeekdayToEditIndex(const std::string& token)
{
    std::string lower = ToLowerCopy(token);
    if (lower == "sun" || lower == "sunday") return 0;
    if (lower == "mon" || lower == "monday") return 1;
    if (lower == "tue" || lower == "tuesday") return 2;
    if (lower == "wed" || lower == "wednesday") return 3;
    if (lower == "thu" || lower == "thursday") return 4;
    if (lower == "fri" || lower == "friday") return 5;
    if (lower == "sat" || lower == "saturday") return 6;
    if (IsDigitsOnly(token))
    {
        int day = std::stoi(token);
        if (day == 7)
            return 0;
        if (day >= 1 && day <= 6)
            return day;
    }
    return -1;
}

bool ParseEditTimeHM(const std::string& text, int& hour, int& minute)
{
    return sscanf_s(text.c_str(), "%d:%d", &hour, &minute) == 2
        && IsValidHourMinute(hour, minute);
}

bool ParseEditFullDateTime(const std::string& text, int& year, int& month, int& day, int& hour, int& minute)
{
    if (sscanf_s(text.c_str(), "%d-%d-%d %d:%d", &year, &month, &day, &hour, &minute) != 5)
        return false;
    return year >= 1900 && month >= 1 && month <= 12 && day >= 1 && day <= 31 && IsValidHourMinute(hour, minute);
}

std::vector<int> ParseEditWeeklyDays(const std::string& setTime)
{
    std::istringstream iss(setTime);
    std::string token;
    std::vector<int> days;
    while (iss >> token)
    {
        if (token.find(':') != std::string::npos)
            continue;
        int index = WeekdayToEditIndex(token);
        if (index >= 0)
            days.push_back(index);
    }
    return days;
}

std::vector<int> ParseEditMonthlyDays(const std::string& setTime)
{
    std::istringstream iss(setTime);
    std::string token;
    std::vector<int> days;
    while (iss >> token)
    {
        if (token.find(':') != std::string::npos)
            continue;
        if (IsDigitsOnly(token))
        {
            int day = std::stoi(token);
            if (day >= 1 && day <= 31)
                days.push_back(day);
        }
    }
    return days;
}

bool ParseLastTimeToken(const std::string& setTime, int& hour, int& minute)
{
    std::istringstream iss(setTime);
    std::string token;
    while (iss >> token)
    {
        if (token.find(':') != std::string::npos && ParseEditTimeHM(token, hour, minute))
            return true;
    }
    return false;
}

std::string FormatEditTimeOnly(int hour, int minute)
{
    char buffer[16] = {};
    sprintf_s(buffer, "%02d:%02d", hour, minute);
    return buffer;
}

std::string FormatEditDateTime(const AlarmEditOnceFields& once)
{
    char buffer[32] = {};
    sprintf_s(buffer, "%04d-%02d-%02d %02d:%02d",
        once.Year,
        once.Month,
        once.Day,
        once.Hour,
        once.Minute);
    return buffer;
}

std::time_t MakeEditTime(int year, int month, int day, int hour, int minute)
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

bool IsValidEditDate(const AlarmEditOnceFields& once)
{
    return once.Year >= 1900
        && once.Month >= 1 && once.Month <= 12
        && once.Day >= 1 && once.Day <= 31;
}
}

AlarmService::AlarmService()
    : m_alarmScheduler(m_alarmManager)
{
}

std::string AlarmService::GetDefaultAlarmPath()
{
    return "alarms.dat";
}

bool AlarmService::LoadAlarmsOrCreateDefault()
{
    const std::string alarmFile = GetDefaultAlarmPath();
    if (m_alarmManager.LoadAlarms(alarmFile))
        return true;

    Alarm defaultAlarm;
    defaultAlarm.ID = m_alarmManager.GetNextId();
    strcpy_s(defaultAlarm.Name, "Daily Test");
    defaultAlarm.Mode = ALARM_DAILY;
    strcpy_s(defaultAlarm.SetTime, "08:00");
    defaultAlarm.State = ALARM_ENABLE;
    m_alarmManager.AddAlarm(defaultAlarm);
    return m_alarmManager.SaveAlarms(alarmFile);
}

bool AlarmService::SaveAlarms() const
{
    return m_alarmManager.SaveAlarms(GetDefaultAlarmPath());
}

const std::vector<Alarm>& AlarmService::GetAlarms() const
{
    return m_alarmManager.GetAlarms();
}

Alarm* AlarmService::GetAlarm(int alarmId)
{
    return m_alarmManager.GetAlarm(alarmId);
}

int AlarmService::GetNextAlarmId() const
{
    return m_alarmManager.GetNextId();
}

bool AlarmService::AddAlarmAndRefresh(const Alarm& alarm)
{
    if (!m_alarmManager.AddAlarm(alarm))
        return false;
    bool saved = SaveAlarms();
    m_alarmScheduler.RecalculateAll();
    return saved;
}

bool AlarmService::SaveEditedAlarmAndRefresh()
{
    bool saved = SaveAlarms();
    m_alarmScheduler.RecalculateAll();
    return saved;
}

bool AlarmService::RemoveAlarm(int alarmId)
{
    return m_alarmManager.RemoveAlarm(alarmId);
}

AlarmOperationResult AlarmService::DeleteAlarmsAndRefresh(const std::vector<int>& alarmIds)
{
    AlarmOperationResult result;
    if (alarmIds.empty())
        return result;

    for (int alarmId : alarmIds)
    {
        if (m_alarmManager.RemoveAlarm(alarmId))
            result.Success = true;
        result.PendingRemindersChanged = m_reminderManager.Remove(alarmId) || result.PendingRemindersChanged;
    }

    if (result.Success)
    {
        SaveAlarms();
        m_alarmScheduler.RecalculateAll();
    }

    return result;
}

AlarmOperationResult AlarmService::ToggleAlarmStateAndRefresh(int alarmId)
{
    AlarmOperationResult result;
    Alarm* alarm = m_alarmManager.GetAlarm(alarmId);
    if (alarm == nullptr)
        return result;

    if (alarm->State == ALARM_DISABLE)
    {
        if (IsOnceAlarmExpired(*alarm))
        {
            result.Message = "This once alarm has already passed. Please edit its time to a future time first.";
            return result;
        }

        alarm->State = ALARM_ENABLE;
    }
    else
    {
        alarm->State = ALARM_DISABLE;
        result.PendingRemindersChanged = m_reminderManager.Remove(alarmId);
    }

    m_alarmScheduler.RecalculateAlarm(alarmId);
    SaveAlarms();
    result.Success = true;
    return result;
}

bool AlarmService::SortAlarmsAndSave()
{
    m_alarmManager.SortAlarms();
    return SaveAlarms();
}

bool AlarmService::ExportAlarms(const std::string& path, const std::vector<Alarm>& alarms) const
{
    return m_alarmManager.ExportAlarms(path, alarms);
}

std::vector<Alarm> AlarmService::GetFilteredAlarms(const std::string& query) const
{
    std::vector<Alarm> result;
    const auto& alarms = m_alarmManager.GetAlarms();
    result.reserve(alarms.size());
    for (const auto& alarm : alarms)
    {
        if (MatchesAlarmFilter(alarm, query))
            result.push_back(alarm);
    }
    return result;
}

std::vector<AlarmListItemView> AlarmService::BuildAlarmListItems(const std::string& query) const
{
    const std::vector<Alarm> alarms = GetFilteredAlarms(query);
    std::vector<AlarmListItemView> items;
    items.reserve(alarms.size());

    int displayNo = 1;
    for (const auto& alarm : alarms)
    {
        AlarmListItemView item;
        item.AlarmId = alarm.ID;
        item.DisplayNo = displayNo++;
        item.Name = alarm.Name;
        item.SetTime = alarm.SetTime;
        item.NextTriggerText = (alarm.State == ALARM_ENABLE && alarm.NextTriggerTime > 0)
            ? FormatNextTriggerTime(alarm.NextTriggerTime)
            : "-";
        item.ModeText = GetAlarmModeText(alarm.Mode);
        item.StateText = GetAlarmStateText(alarm.State);
        items.push_back(item);
    }

    return items;
}

bool AlarmService::MatchesAlarmFilter(const Alarm& alarm, const std::string& query) const
{
    if (query.empty())
        return true;

    const std::string lowerQuery = ToLowerCopy(query);
    const std::string name = ToLowerCopy(alarm.Name);
    const std::string setTime = ToLowerCopy(alarm.SetTime);
    const std::string comment = ToLowerCopy(alarm.Comment);
    const std::string mode = ToLowerCopy(GetAlarmModeText(alarm.Mode));

    return name.find(lowerQuery) != std::string::npos
        || setTime.find(lowerQuery) != std::string::npos
        || comment.find(lowerQuery) != std::string::npos
        || mode.find(lowerQuery) != std::string::npos;
}

bool AlarmService::IsOnceAlarmExpired(const Alarm& alarm) const
{
    if (alarm.Mode != ALARM_ONCE)
        return false;

    int year, month, day, hour, minute;
    if (sscanf_s(alarm.SetTime, "%d-%d-%d %d:%d", &year, &month, &day, &hour, &minute) != 5)
        return false;

    std::tm tm = {};
    tm.tm_year = year - 1900;
    tm.tm_mon = month - 1;
    tm.tm_mday = day;
    tm.tm_hour = hour;
    tm.tm_min = minute;
    tm.tm_sec = 0;
    std::time_t target = std::mktime(&tm);
    if (target == -1)
        return false;

    return target <= TimeManager::GetCurrentTime();
}

std::string AlarmService::GetAlarmModeText(int mode)
{
    switch (mode)
    {
    case ALARM_ONCE: return "Once";
    case ALARM_DAILY: return "Daily";
    case ALARM_WEEKLY: return "Weekly";
    case ALARM_MONTHLY: return "Monthly";
    default: return "";
    }
}

std::string AlarmService::GetAlarmStateText(int state)
{
    return state == ALARM_ENABLE ? "Enable" : "Disable";
}

std::string AlarmService::FormatNextTriggerTime(std::int64_t timeValue)
{
    if (timeValue <= 0)
        return "-";

    return FormatTimeText(static_cast<std::time_t>(timeValue));
}

AlarmEditViewModel AlarmService::BuildAlarmEditViewModel(const Alarm& alarm)
{
    AlarmEditViewModel model;
    model.Name = alarm.Name;
    model.Comment = alarm.Comment;
    model.Mode = alarm.Mode;

    std::tm current = MakeLocalTm(TimeManager::GetCurrentTime());
    model.Once.Year = current.tm_year + 1900;
    model.Once.Month = current.tm_mon + 1;
    model.Once.Day = current.tm_mday;
    model.Once.Hour = current.tm_hour;
    model.Once.Minute = current.tm_min;
    model.Daily.Hour = current.tm_hour;
    model.Daily.Minute = current.tm_min;
    model.Weekly.Hour = current.tm_hour;
    model.Weekly.Minute = current.tm_min;
    model.Monthly.Hour = current.tm_hour;
    model.Monthly.Minute = current.tm_min;

    const std::string setTime = alarm.SetTime;
    if (alarm.Mode == ALARM_ONCE)
    {
        int year = 0, month = 0, day = 0, hour = 0, minute = 0;
        if (ParseEditFullDateTime(setTime, year, month, day, hour, minute))
        {
            model.Once.Year = year;
            model.Once.Month = month;
            model.Once.Day = day;
            model.Once.Hour = hour;
            model.Once.Minute = minute;
        }
    }
    else if (alarm.Mode == ALARM_DAILY)
    {
        ParseEditTimeHM(setTime, model.Daily.Hour, model.Daily.Minute);
    }
    else if (alarm.Mode == ALARM_WEEKLY)
    {
        model.Weekly.Weekdays = ParseEditWeeklyDays(setTime);
        ParseLastTimeToken(setTime, model.Weekly.Hour, model.Weekly.Minute);
    }
    else if (alarm.Mode == ALARM_MONTHLY)
    {
        model.Monthly.Days = ParseEditMonthlyDays(setTime);
        ParseLastTimeToken(setTime, model.Monthly.Hour, model.Monthly.Minute);
    }

    AlarmEditInput previewInput;
    previewInput.Mode = model.Mode;
    previewInput.Once = model.Once;
    previewInput.Daily = model.Daily;
    previewInput.Weekly = model.Weekly;
    previewInput.Monthly = model.Monthly;
    model.PreviewText = BuildAlarmEditPreview(previewInput);
    return model;
}

std::string AlarmService::BuildAlarmEditPreview(const AlarmEditInput& input)
{
    static const char* weekdayText[] = {
        "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"
    };

    if (input.Mode == ALARM_ONCE)
    {
        if (input.Once.Year <= 0 || input.Once.Month <= 0 || input.Once.Day <= 0)
            return {};
        if (!IsValidHourMinute(input.Once.Hour, input.Once.Minute))
            return {};
        return FormatEditDateTime(input.Once);
    }

    if (input.Mode == ALARM_DAILY)
    {
        if (!IsValidHourMinute(input.Daily.Hour, input.Daily.Minute))
            return {};
        return FormatEditTimeOnly(input.Daily.Hour, input.Daily.Minute);
    }

    if (input.Mode == ALARM_WEEKLY)
    {
        if (input.Weekly.Weekdays.empty() || !IsValidHourMinute(input.Weekly.Hour, input.Weekly.Minute))
            return {};

        std::string result;
        for (size_t i = 0; i < input.Weekly.Weekdays.size(); ++i)
        {
            int index = input.Weekly.Weekdays[i];
            if (index < 0 || index >= 7)
                continue;
            if (!result.empty())
                result += " ";
            result += weekdayText[index];
        }
        if (result.empty())
            return {};

        result += " ";
        result += FormatEditTimeOnly(input.Weekly.Hour, input.Weekly.Minute);
        return result;
    }

    if (input.Mode == ALARM_MONTHLY)
    {
        if (input.Monthly.Days.empty() || !IsValidHourMinute(input.Monthly.Hour, input.Monthly.Minute))
            return {};

        std::string result;
        for (size_t i = 0; i < input.Monthly.Days.size(); ++i)
        {
            int day = input.Monthly.Days[i];
            if (day < 1 || day > 31)
                continue;
            if (!result.empty())
                result += " ";
            result += std::to_string(day);
        }
        if (result.empty())
            return {};

        result += " ";
        result += FormatEditTimeOnly(input.Monthly.Hour, input.Monthly.Minute);
        return result;
    }

    return {};
}

AlarmEditBuildResult AlarmService::BuildAlarmFromEditInput(const AlarmEditInput& input, const Alarm& originalAlarm, bool isEdit)
{
    AlarmEditBuildResult result;
    result.AlarmData = originalAlarm;

    if (input.Name.empty())
    {
        result.ErrorMessage = "Please enter a name.";
        return result;
    }

    std::string timeText;
    bool oncePassed = false;
    if (input.Mode == ALARM_ONCE)
    {
        if (!IsValidEditDate(input.Once) || !IsValidHourMinute(input.Once.Hour, input.Once.Minute))
        {
            result.ErrorMessage = "Please select a valid date and time.";
            return result;
        }

        timeText = BuildAlarmEditPreview(input);
        if (MakeEditTime(input.Once.Year, input.Once.Month, input.Once.Day, input.Once.Hour, input.Once.Minute) <= TimeManager::GetCurrentTime())
            oncePassed = true;
    }
    else if (input.Mode == ALARM_DAILY)
    {
        if (!IsValidHourMinute(input.Daily.Hour, input.Daily.Minute))
        {
            result.ErrorMessage = "Please select a valid time.";
            return result;
        }

        timeText = BuildAlarmEditPreview(input);
    }
    else if (input.Mode == ALARM_WEEKLY)
    {
        timeText = BuildAlarmEditPreview(input);
        if (timeText.empty())
        {
            result.ErrorMessage = "Please choose at least one weekday and a valid time.";
            return result;
        }
    }
    else if (input.Mode == ALARM_MONTHLY)
    {
        timeText = BuildAlarmEditPreview(input);
        if (timeText.empty())
        {
            result.ErrorMessage = "Please choose at least one day and a valid time.";
            return result;
        }
    }
    else
    {
        result.ErrorMessage = "Unknown alarm mode.";
        return result;
    }

    strncpy_s(result.AlarmData.Name, input.Name.c_str(), _TRUNCATE);
    strncpy_s(result.AlarmData.Comment, input.Comment.c_str(), _TRUNCATE);
    strncpy_s(result.AlarmData.SetTime, timeText.c_str(), _TRUNCATE);
    result.AlarmData.Mode = input.Mode;

    if (!isEdit)
    {
        if (result.AlarmData.Mode == ALARM_ONCE)
            result.AlarmData.State = oncePassed ? ALARM_DISABLE : ALARM_ENABLE;
        else
            result.AlarmData.State = ALARM_ENABLE;
    }
    else if (result.AlarmData.Mode == ALARM_ONCE && result.AlarmData.State == ALARM_ENABLE && oncePassed)
    {
        result.AlarmData.State = ALARM_DISABLE;
    }

    if (oncePassed && result.AlarmData.Mode == ALARM_ONCE && result.AlarmData.State == ALARM_DISABLE)
        result.WarningMessage = "This once alarm has already passed. It will be saved as disabled.";

    result.Success = true;
    return result;
}

void AlarmService::RecalculateAll()
{
    m_alarmScheduler.RecalculateAll();
}

void AlarmService::RecalculateAlarm(int alarmId)
{
    m_alarmScheduler.RecalculateAlarm(alarmId);
}

bool AlarmService::ScanAlarms()
{
    return m_alarmScheduler.Scan();
}

const std::vector<TriggeredAlarmInfo>& AlarmService::GetTriggeredAlarms() const
{
    return m_alarmScheduler.GetTriggeredAlarms();
}

bool AlarmService::ConfirmAlarm(int alarmId)
{
    return m_alarmScheduler.ConfirmAlarm(alarmId);
}

bool AlarmService::SnoozeAlarm(int alarmId, int seconds, std::time_t baseTime)
{
    return m_alarmScheduler.SnoozeAlarm(alarmId, seconds, baseTime);
}

const std::vector<ReminderListItem>& AlarmService::GetPendingReminders() const
{
    return m_reminderManager.GetPendingItems();
}

bool AlarmService::HasPendingReminders() const
{
    return m_reminderManager.HasPendingItems();
}

bool AlarmService::EnqueueTriggeredAlarm(const TriggeredAlarmInfo& info, int displayNo)
{
    Alarm* alarm = m_alarmManager.GetAlarm(info.AlarmId);
    if (alarm == nullptr)
        return false;

    return m_reminderManager.Enqueue(info.AlarmId, displayNo, info.TriggerTime, *alarm);
}

bool AlarmService::UpdateReminderDisplayNo(int alarmId, int displayNo)
{
    return m_reminderManager.UpdateDisplayNo(alarmId, displayNo);
}

AlarmOperationResult AlarmService::ProcessReminderAction(const std::vector<int>& alarmIds, ReminderAction action)
{
    AlarmOperationResult result;
    if (alarmIds.empty() || !m_reminderManager.HasPendingItems())
        return result;

    const std::vector<ReminderProcessResult> scheduleResults = m_reminderManager.ProcessAction(alarmIds, action);
    for (const auto& scheduleResult : scheduleResults)
    {
        if (scheduleResult.ScheduleAction == REMINDER_SCHEDULE_SNOOZE)
            m_alarmScheduler.SnoozeAlarm(scheduleResult.AlarmId, AlarmConfig::kSnoozeSeconds, scheduleResult.TriggerTime);
        else
            m_alarmScheduler.ConfirmAlarm(scheduleResult.AlarmId);
    }

    if (!scheduleResults.empty())
    {
        SaveAlarms();
        result.Success = true;
        result.PendingRemindersChanged = true;
    }

    return result;
}

AlarmOperationResult AlarmService::ProcessAutoReminderAction()
{
    AlarmOperationResult result;
    if (!m_reminderManager.HasPendingItems())
        return result;

    const std::vector<ReminderProcessResult> scheduleResults = m_reminderManager.ProcessAutoAction();
    for (const auto& scheduleResult : scheduleResults)
    {
        if (scheduleResult.ScheduleAction == REMINDER_SCHEDULE_SNOOZE)
            m_alarmScheduler.SnoozeAlarm(scheduleResult.AlarmId, AlarmConfig::kSnoozeSeconds, scheduleResult.TriggerTime);
        else
            m_alarmScheduler.ConfirmAlarm(scheduleResult.AlarmId);
    }

    if (!scheduleResults.empty())
    {
        SaveAlarms();
        result.Success = true;
        result.PendingRemindersChanged = true;
    }

    return result;
}

bool AlarmService::RemovePendingReminder(int alarmId)
{
    return m_reminderManager.Remove(alarmId);
}

void AlarmService::ClearPendingReminders()
{
    m_reminderManager.Clear();
}

AlarmOperationResult AlarmService::ClearPendingRemindersAndRecalculate()
{
    AlarmOperationResult result;
    result.PendingRemindersChanged = m_reminderManager.HasPendingItems();
    m_reminderManager.Clear();
    m_alarmScheduler.ResetTriggeredAlarms();
    m_alarmScheduler.RecalculateAll();
    SaveAlarms();
    result.Success = true;
    return result;
}
