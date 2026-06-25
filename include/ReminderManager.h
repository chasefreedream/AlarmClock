#pragma once

#include "Alarm.h"
#include <ctime>
#include <vector>

enum ReminderAction
{
    REMINDER_ACTION_CONFIRM = 1,
    REMINDER_ACTION_SNOOZE = 2,
    REMINDER_ACTION_AUTO = 3
};

enum ReminderScheduleAction
{
    REMINDER_SCHEDULE_CONFIRM = 1,
    REMINDER_SCHEDULE_SNOOZE = 2
};

struct ReminderListItem
{
    int AlarmId = 0;
    int DisplayNo = 0;
    Alarm AlarmData;
    std::time_t TriggerTime = 0;
};

struct ReminderProcessResult
{
    int AlarmId = 0;
    ReminderScheduleAction ScheduleAction = REMINDER_SCHEDULE_CONFIRM;
    std::time_t TriggerTime = 0;
};

class ReminderManager
{
public:
    ReminderManager();

    const std::vector<ReminderListItem>& GetPendingItems() const;
    bool HasPendingItems() const;
    bool Enqueue(int alarmId, int displayNo, std::time_t triggerTime, const Alarm& alarm);
    bool Remove(int alarmId);
    bool UpdateDisplayNo(int alarmId, int displayNo);
    std::vector<ReminderProcessResult> ProcessAction(const std::vector<int>& alarmIds, ReminderAction action);
    std::vector<ReminderProcessResult> ProcessAutoAction();
    void Clear();
    bool IsPending(int alarmId) const;

private:
    static ReminderScheduleAction ResolveScheduleAction(const ReminderListItem& item, ReminderAction action);

    std::vector<ReminderListItem> m_pendingItems;
};
