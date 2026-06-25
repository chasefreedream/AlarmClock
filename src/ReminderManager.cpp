#include "pch.h"
#include "../include/ReminderManager.h"
#include <algorithm>

ReminderManager::ReminderManager()
{
}

const std::vector<ReminderListItem>& ReminderManager::GetPendingItems() const
{
    return m_pendingItems;
}

bool ReminderManager::HasPendingItems() const
{
    return !m_pendingItems.empty();
}

bool ReminderManager::Enqueue(int alarmId, int displayNo, std::time_t triggerTime, const Alarm& alarm)
{
    if (IsPending(alarmId))
        return false;

    ReminderListItem item;
    item.AlarmId = alarmId;
    item.DisplayNo = displayNo;
    item.TriggerTime = triggerTime;
    item.AlarmData = alarm;
    m_pendingItems.push_back(item);
    return true;
}

bool ReminderManager::Remove(int alarmId)
{
    const auto oldSize = m_pendingItems.size();
    m_pendingItems.erase(std::remove_if(m_pendingItems.begin(), m_pendingItems.end(),
        [alarmId](const ReminderListItem& item) {
            return item.AlarmId == alarmId;
        }), m_pendingItems.end());
    return m_pendingItems.size() != oldSize;
}

bool ReminderManager::UpdateDisplayNo(int alarmId, int displayNo)
{
    for (auto& item : m_pendingItems)
    {
        if (item.AlarmId == alarmId)
        {
            if (item.DisplayNo == displayNo)
                return false;
            item.DisplayNo = displayNo;
            return true;
        }
    }
    return false;
}

std::vector<ReminderProcessResult> ReminderManager::ProcessAction(const std::vector<int>& alarmIds, ReminderAction action)
{
    std::vector<ReminderProcessResult> results;
    if (alarmIds.empty() || m_pendingItems.empty())
        return results;

    for (int alarmId : alarmIds)
    {
        auto it = std::find_if(m_pendingItems.begin(), m_pendingItems.end(), [alarmId](const ReminderListItem& item) {
            return item.AlarmId == alarmId;
        });
        if (it == m_pendingItems.end())
            continue;

        ReminderProcessResult result;
        result.AlarmId = it->AlarmId;
        result.ScheduleAction = ResolveScheduleAction(*it, action);
        result.TriggerTime = it->TriggerTime;
        results.push_back(result);
        m_pendingItems.erase(it);
    }

    return results;
}

std::vector<ReminderProcessResult> ReminderManager::ProcessAutoAction()
{
    std::vector<ReminderProcessResult> results;
    results.reserve(m_pendingItems.size());

    for (const auto& item : m_pendingItems)
    {
        ReminderProcessResult result;
        result.AlarmId = item.AlarmId;
        result.ScheduleAction = ResolveScheduleAction(item, REMINDER_ACTION_AUTO);
        result.TriggerTime = item.TriggerTime;
        results.push_back(result);
    }

    m_pendingItems.clear();
    return results;
}

void ReminderManager::Clear()
{
    m_pendingItems.clear();
}

bool ReminderManager::IsPending(int alarmId) const
{
    return std::any_of(m_pendingItems.begin(), m_pendingItems.end(), [alarmId](const ReminderListItem& item) {
        return item.AlarmId == alarmId;
    });
}

ReminderScheduleAction ReminderManager::ResolveScheduleAction(const ReminderListItem& item, ReminderAction action)
{
    if ((action == REMINDER_ACTION_SNOOZE || action == REMINDER_ACTION_AUTO) && item.AlarmData.SnoozeCount < 2)
        return REMINDER_SCHEDULE_SNOOZE;

    return REMINDER_SCHEDULE_CONFIRM;
}
