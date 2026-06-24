#pragma once

#include "Alarm.h"
#include <vector>
#include <string>

class AlarmManager
{
public:
    AlarmManager();
    ~AlarmManager();

    bool LoadAlarms(const std::string& path);
    bool SaveAlarms(const std::string& path) const;

    bool AddAlarm(const Alarm& alarm);
    bool RemoveAlarm(int alarmId);
    Alarm* GetAlarm(int alarmId);
    const std::vector<Alarm>& GetAlarms() const;
    void Clear();

    int GetNextId() const;
    void SortAlarms();
    std::vector<Alarm> SearchAlarms(const std::string& query, int modeFilter = -1) const;
    bool ExportAlarms(const std::string& path, const std::vector<Alarm>& alarms) const;
    bool ExportAlarms(const std::string& path) const;

private:

private:
    std::vector<Alarm> m_alarms;
};
