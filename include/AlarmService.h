#pragma once

#include "AlarmEditModel.h"
#include "AlarmManager.h"
#include "AlarmScheduler.h"
#include "ReminderManager.h"
#include <ctime>
#include <string>
#include <vector>

struct AlarmListItemView
{
    int AlarmId = 0;
    int DisplayNo = 0;
    std::string Name;
    std::string SetTime;
    std::string NextTriggerText;
    std::string ModeText;
    std::string StateText;
};

struct AlarmOperationResult
{
    bool Success = false;
    bool PendingRemindersChanged = false;
    std::string Message;
};

class AlarmService
{
public:
    AlarmService();

    static std::string GetDefaultAlarmPath();

    bool LoadAlarmsOrCreateDefault();
    bool SaveAlarms() const;
    const std::vector<Alarm>& GetAlarms() const;
    Alarm* GetAlarm(int alarmId);
    int GetNextAlarmId() const;
    bool AddAlarmAndRefresh(const Alarm& alarm);
    bool SaveEditedAlarmAndRefresh();
    bool RemoveAlarm(int alarmId);
    AlarmOperationResult DeleteAlarmsAndRefresh(const std::vector<int>& alarmIds);
    AlarmOperationResult ToggleAlarmStateAndRefresh(int alarmId);
    bool SortAlarmsAndSave();
    bool ExportAlarms(const std::string& path, const std::vector<Alarm>& alarms) const;
    std::vector<Alarm> GetFilteredAlarms(const std::string& query) const;
    std::vector<AlarmListItemView> BuildAlarmListItems(const std::string& query) const;
    bool MatchesAlarmFilter(const Alarm& alarm, const std::string& query) const;
    bool IsOnceAlarmExpired(const Alarm& alarm) const;
    static std::string GetAlarmModeText(int mode);
    static std::string GetAlarmStateText(int state);
    static std::string FormatNextTriggerTime(std::int64_t timeValue);
    static AlarmEditViewModel BuildAlarmEditViewModel(const Alarm& alarm);
    static std::string BuildAlarmEditPreview(const AlarmEditInput& input);
    static AlarmEditBuildResult BuildAlarmFromEditInput(const AlarmEditInput& input, const Alarm& originalAlarm, bool isEdit);
    void RecalculateAll();
    void RecalculateAlarm(int alarmId);
    bool ScanAlarms();
    const std::vector<TriggeredAlarmInfo>& GetTriggeredAlarms() const;
    bool ConfirmAlarm(int alarmId);
    bool SnoozeAlarm(int alarmId, int seconds, std::time_t baseTime);
    const std::vector<ReminderListItem>& GetPendingReminders() const;
    bool HasPendingReminders() const;
    bool EnqueueTriggeredAlarm(const TriggeredAlarmInfo& info, int displayNo);
    bool UpdateReminderDisplayNo(int alarmId, int displayNo);
    AlarmOperationResult ProcessReminderAction(const std::vector<int>& alarmIds, ReminderAction action);
    AlarmOperationResult ProcessAutoReminderAction();
    bool RemovePendingReminder(int alarmId);
    void ClearPendingReminders();
    AlarmOperationResult ClearPendingRemindersAndRecalculate();

private:
    AlarmManager m_alarmManager;
    AlarmScheduler m_alarmScheduler;
    ReminderManager m_reminderManager;
};
