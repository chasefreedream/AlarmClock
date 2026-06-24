#pragma once

#include "AlarmManager.h"
#include <vector>
#include <cstdint>
#include <string>
#include <ctime>

struct TriggeredAlarmInfo
{
    int AlarmId;
    time_t TriggerTime;
};

class AlarmScheduler
{
public:
    explicit AlarmScheduler(AlarmManager& manager);

    void RecalculateAll();
    void RecalculateAlarm(int alarmId);
    bool Scan();

    const std::vector<TriggeredAlarmInfo>& GetTriggeredAlarms() const;
    std::vector<int> GetTriggeredAlarmIds() const;
    bool IsAlarmTriggered(int alarmId) const;

    bool ConfirmAlarm(int alarmId);
    bool SnoozeAlarm(int alarmId, int seconds = 10, std::time_t baseTime = 0);
    void ResetTriggeredAlarms();

private:
    AlarmManager& m_manager;
    std::vector<TriggeredAlarmInfo> m_triggeredAlarms;

    static std::int64_t CalculateNextTriggerTime(const Alarm& alarm, time_t currentTime);
    static bool ParseWeeklyDays(const std::string& setTime, std::vector<int>& days, int& hour, int& minute);
    static bool ParseMonthlyDays(const std::string& setTime, std::vector<int>& days, int& hour, int& minute);
    static bool ParseTimeHM(const std::string& token, int& hour, int& minute);
    static bool ParseFullDateTime(const std::string& token, int& year, int& month, int& day, int& hour, int& minute);
    static std::tm MakeLocalTm(time_t t);
    static time_t MakeTime(int year, int month, int day, int hour, int minute);
    static bool ContainsAlarm(int alarmId, const std::vector<TriggeredAlarmInfo>& list);
};
