#include <iostream>
#include <cassert>
#include <ctime>
#include <fstream>
#include <cstdio>
#include <iterator>
#include <string>

#include "../include/TimeManager.h"
#include "../include/AlarmManager.h"
#include "../include/AlarmScheduler.h"
#include "../include/AlarmConfig.h"
#include "../include/ConfigManager.h"
#include "../include/AutoStartManager.h"

static std::string FormatTime(std::time_t t)
{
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

static void RemoveFileIfExists(const std::string& path)
{
    std::remove(path.c_str());
}

static std::time_t MakeTime(int year, int month, int day, int hour, int minute, int second = 0)
{
    std::tm tm = {};
    tm.tm_year = year - 1900;
    tm.tm_mon = month - 1;
    tm.tm_mday = day;
    tm.tm_hour = hour;
    tm.tm_min = minute;
    tm.tm_sec = second;
    return std::mktime(&tm);
}

int main()
{
    std::cout << "BackendTest: TimeManager basic tests" << std::endl;

    TimeManager::ResetOffset();
    std::string t0 = TimeManager::GetCurrentTimeString();
    std::cout << "System time: " << t0 << std::endl;

    TimeManager::SetOffsetMinutes(60);
    std::string t1 = TimeManager::GetCurrentTimeString();
    std::cout << "Virtual time (+60min): " << t1 << std::endl;

    std::time_t now0 = TimeManager::GetCurrentTime();
    TimeManager::ResetOffset();
    std::time_t now1 = TimeManager::GetCurrentTime();
    long diff = static_cast<long>(now0 - now1);
    std::cout << "Offset seconds reported: " << diff << std::endl;
    assert(diff == 3600 || diff == 3599 || diff == 3601);

    std::cout << "TimeManager basic checks passed." << std::endl;

    std::cout << "\nBackendTest: AlarmManager basic tests" << std::endl;
    AlarmManager manager;

    Alarm alarm;
    alarm.ID = 1;
    strcpy_s(alarm.Name, "Morning Alarm");
    strcpy_s(alarm.Comment, "Daily wake up");
    alarm.Mode = ALARM_DAILY;
    strcpy_s(alarm.SetTime, "08:00");
    alarm.State = ALARM_ENABLE;
    alarm.NextTriggerTime = 0;
    alarm.SnoozeCount = 0;

    assert(manager.AddAlarm(alarm));
    assert(manager.GetAlarms().size() == 1);

    const Alarm* loaded = manager.GetAlarm(1);
    assert(loaded != nullptr);
    assert(loaded->ID == 1);
    assert(strcmp(loaded->Name, "Morning Alarm") == 0);
    assert(strcmp(loaded->SetTime, "08:00") == 0);

    const std::string filePath = "test_alarms.dat";
    RemoveFileIfExists(filePath);
    assert(manager.SaveAlarms(filePath));

    AlarmManager loader;
    assert(loader.LoadAlarms(filePath));
    assert(loader.GetAlarms().size() == 1);
    const Alarm* loaded2 = loader.GetAlarm(1);
    assert(loaded2 != nullptr);
    assert(strcmp(loaded2->Name, "Morning Alarm") == 0);
    std::cout << "AlarmManager basic save/load checks passed." << std::endl;

    std::cout << "\nBackendTest: AlarmManager ID reuse tests" << std::endl;
    manager.Clear();

    Alarm alarmA;
    alarmA.ID = 1;
    strcpy_s(alarmA.Name, "Alarm A");
    assert(manager.AddAlarm(alarmA));

    Alarm alarmB;
    alarmB.ID = 2;
    strcpy_s(alarmB.Name, "Alarm B");
    assert(manager.AddAlarm(alarmB));

    Alarm alarmC;
    alarmC.ID = 4;
    strcpy_s(alarmC.Name, "Alarm C");
    assert(manager.AddAlarm(alarmC));

    assert(manager.GetNextId() == 3);
    std::cout << "Next available ID before delete: " << manager.GetNextId() << std::endl;

    assert(manager.RemoveAlarm(2));
    assert(manager.GetNextId() == 2);
    std::cout << "Next available ID after delete 2: " << manager.GetNextId() << std::endl;
    std::cout << "AlarmManager ID reuse checks passed." << std::endl;

    std::cout << "\nBackendTest: AlarmManager search/export tests" << std::endl;
    manager.Clear();

    Alarm workAlarm;
    workAlarm.ID = 1;
    strcpy_s(workAlarm.Name, "Work Standup");
    strcpy_s(workAlarm.Comment, "Team sync");
    workAlarm.Mode = ALARM_DAILY;
    strcpy_s(workAlarm.SetTime, "09:30");
    workAlarm.State = ALARM_ENABLE;
    assert(manager.AddAlarm(workAlarm));

    Alarm rentAlarm;
    rentAlarm.ID = 2;
    strcpy_s(rentAlarm.Name, "Pay Rent");
    strcpy_s(rentAlarm.Comment, "Monthly bill");
    rentAlarm.Mode = ALARM_MONTHLY;
    strcpy_s(rentAlarm.SetTime, "01 10:00");
    rentAlarm.State = ALARM_ENABLE;
    assert(manager.AddAlarm(rentAlarm));

    Alarm disabledAlarm;
    disabledAlarm.ID = 3;
    strcpy_s(disabledAlarm.Name, "Disabled Alarm");
    strcpy_s(disabledAlarm.Comment, "Should still be searchable");
    disabledAlarm.Mode = ALARM_WEEKLY;
    strcpy_s(disabledAlarm.SetTime, "Mon 07:00");
    disabledAlarm.State = ALARM_DISABLE;
    assert(manager.AddAlarm(disabledAlarm));

    auto searchText = manager.SearchAlarms("bill");
    assert(searchText.size() == 1 && searchText[0].ID == 2);
    auto searchMode = manager.SearchAlarms("", ALARM_WEEKLY);
    assert(searchMode.size() == 1 && searchMode[0].ID == 3);
    auto searchState = manager.SearchAlarms("disable");
    assert(searchState.size() == 1 && searchState[0].ID == 3);
    std::cout << "AlarmManager search checks passed." << std::endl;

    const std::string exportFile = "test_export.csv";
    RemoveFileIfExists(exportFile);
    assert(manager.ExportAlarms(exportFile, searchText));
    std::ifstream exported(exportFile, std::ios::binary);
    assert(exported);
    std::string exportContent((std::istreambuf_iterator<char>(exported)), std::istreambuf_iterator<char>());
    assert(exportContent.find("ID,Name,Time,Mode,State,Comment") != std::string::npos);
    assert(exportContent.find("Pay Rent") != std::string::npos);
    assert(exportContent.find("monthly") != std::string::npos);
    std::cout << "AlarmManager export checks passed." << std::endl;

    std::cout << "\nBackendTest: ConfigManager tests" << std::endl;
    const std::string configFile = "test_config.dat";
    RemoveFileIfExists(configFile);
    Config config;
    config.OffsetSecond = 120 * 60;
    config.AutoStart = 1;
    assert(ConfigManager::SaveConfig(configFile, config));

    Config loadedConfig;
    assert(ConfigManager::LoadConfig(configFile, loadedConfig));
    assert(loadedConfig.OffsetSecond == 120 * 60);
    assert(loadedConfig.AutoStart == 1);
    std::cout << "ConfigManager save/load checks passed." << std::endl;

    std::cout << "\nBackendTest: AutoStartManager tests" << std::endl;
    const std::wstring testKey = L"AlarmClock_BackendTest_Key";
    bool originalAutoStart = AutoStartManager::IsEnabled(testKey);
    assert(AutoStartManager::SetEnabled(testKey, L"C:\\Fake\\BackendTest.exe", true));
    assert(AutoStartManager::IsEnabled(testKey));
    assert(AutoStartManager::SetEnabled(testKey, L"C:\\Fake\\BackendTest.exe", false));
    assert(!AutoStartManager::IsEnabled(testKey));
    if (originalAutoStart)
    {
        assert(AutoStartManager::SetEnabled(testKey, L"C:\\Fake\\BackendTest.exe", true));
    }
    std::cout << "AutoStartManager logic checks passed." << std::endl;

    std::cout << "\nBackendTest: AlarmManager capacity test" << std::endl;
    AlarmManager capManager;
    for (int i = 1; i <= 512; ++i)
    {
        Alarm item;
        item.ID = i;
        strcpy_s(item.Name, "Cap");
        item.Mode = ALARM_DAILY;
        strcpy_s(item.SetTime, "06:00");
        item.State = ALARM_ENABLE;
        assert(capManager.AddAlarm(item));
    }
    Alarm overflow;
    overflow.ID = 513;
    strcpy_s(overflow.Name, "Overflow");
    overflow.Mode = ALARM_DAILY;
    strcpy_s(overflow.SetTime, "06:01");
    overflow.State = ALARM_ENABLE;
    assert(!capManager.AddAlarm(overflow));
    assert(capManager.GetNextId() == 513);
    std::cout << "AlarmManager capacity checks passed." << std::endl;

    std::cout << "\nBackendTest: AlarmScheduler tests" << std::endl;
    {
        std::time_t fixedTime = MakeTime(2025, 1, 1, 7, 50);
        TimeManager::SetTestTime(fixedTime);
        std::cout << "Test current time set to: " << FormatTime(fixedTime) << std::endl;

        AlarmManager schedulerManager;
        AlarmScheduler scheduler(schedulerManager);

        Alarm daily;
        daily.ID = 10;
        strcpy_s(daily.Name, "Daily Test");
        daily.Mode = ALARM_DAILY;
        strcpy_s(daily.SetTime, "08:00");
        daily.State = ALARM_ENABLE;
        schedulerManager.AddAlarm(daily);
        scheduler.RecalculateAll();

        const Alarm* dailyAlarm = schedulerManager.GetAlarm(10);
        assert(dailyAlarm != nullptr);
        std::time_t dailyTriggerBase = dailyAlarm->NextTriggerTime;
        assert(dailyTriggerBase == MakeTime(2025, 1, 1, 8, 0));
        std::cout << "Daily alarm next trigger: " << FormatTime(dailyTriggerBase) << std::endl;

        dailyAlarm = schedulerManager.GetAlarm(10);
        assert(dailyAlarm != nullptr);
        const_cast<Alarm*>(dailyAlarm)->State = ALARM_DISABLE;
        scheduler.RecalculateAll();
        assert(dailyAlarm->NextTriggerTime == 0);
        std::cout << "Disabled alarm is skipped by recalculation." << std::endl;
        const_cast<Alarm*>(dailyAlarm)->State = ALARM_ENABLE;
        scheduler.RecalculateAll();
        assert(dailyAlarm->NextTriggerTime == MakeTime(2025, 1, 1, 8, 0));

        TimeManager::SetTestTime(fixedTime + 11 * 60);
        std::time_t current = TimeManager::GetCurrentTime();
        std::cout << "Advance time to: " << FormatTime(current) << std::endl;
        assert(scheduler.Scan());
        assert(scheduler.IsAlarmTriggered(10));

        bool snoozed = scheduler.SnoozeAlarm(10, AlarmConfig::kSnoozeSeconds, dailyTriggerBase);
        assert(snoozed);
        const Alarm* snoozedAlarm = schedulerManager.GetAlarm(10);
        assert(snoozedAlarm != nullptr);
        std::time_t expectedSnooze = MakeTime(2025, 1, 1, 8, 1, 0) + AlarmConfig::kSnoozeSeconds;
        assert(snoozedAlarm->NextTriggerTime == expectedSnooze);
        std::cout << "Daily alarm snoozed to: " << FormatTime(snoozedAlarm->NextTriggerTime) << std::endl;

        scheduler.ResetTriggeredAlarms();
        assert(!scheduler.IsAlarmTriggered(10));
        std::cout << "Triggered alarm list reset." << std::endl;

        TimeManager::SetTestTime(MakeTime(2025, 1, 1, 8, 0));
        scheduler.RecalculateAll();
        assert(scheduler.ConfirmAlarm(10));
        dailyAlarm = schedulerManager.GetAlarm(10);
        assert(dailyAlarm != nullptr);
        assert(dailyAlarm->NextTriggerTime == MakeTime(2025, 1, 2, 8, 0));
        std::cout << "Daily confirm rescheduled to next day." << std::endl;

        Alarm oncePast;
        oncePast.ID = 16;
        strcpy_s(oncePast.Name, "Once Past");
        oncePast.Mode = ALARM_ONCE;
        strcpy_s(oncePast.SetTime, "2025-01-01 07:40");
        oncePast.State = ALARM_ENABLE;
        schedulerManager.AddAlarm(oncePast);
        scheduler.RecalculateAll();
        const Alarm* oncePastAlarm = schedulerManager.GetAlarm(16);
        assert(oncePastAlarm != nullptr);
        assert(oncePastAlarm->State == ALARM_DISABLE);
        assert(oncePastAlarm->NextTriggerTime == 0);
        std::cout << "Expired once alarm is disabled and has no next trigger." << std::endl;

        TimeManager::SetTestTime(MakeTime(2025, 1, 1, 7, 39));
        scheduler.RecalculateAll();
        assert(oncePastAlarm->State == ALARM_DISABLE);
        assert(oncePastAlarm->NextTriggerTime == 0);
        std::cout << "Rewound time keeps expired once alarm disabled." << std::endl;

        TimeManager::SetTestTime(fixedTime);
        Alarm once;
        once.ID = 11;
        strcpy_s(once.Name, "Once Test");
        once.Mode = ALARM_ONCE;
        strcpy_s(once.SetTime, "2025-01-01 09:30");
        once.State = ALARM_ENABLE;
        schedulerManager.AddAlarm(once);
        scheduler.RecalculateAll();

        const Alarm* onceAlarm = schedulerManager.GetAlarm(11);
        assert(onceAlarm != nullptr);
        assert(onceAlarm->NextTriggerTime == MakeTime(2025, 1, 1, 9, 30));
        std::time_t onceTriggerTime = onceAlarm->NextTriggerTime;
        std::cout << "Once alarm next trigger: " << FormatTime(onceAlarm->NextTriggerTime) << std::endl;

        Alarm weekly;
        weekly.ID = 12;
        strcpy_s(weekly.Name, "Weekly Test");
        weekly.Mode = ALARM_WEEKLY;
        strcpy_s(weekly.SetTime, "Wed 08:00");
        weekly.State = ALARM_ENABLE;
        schedulerManager.AddAlarm(weekly);
        scheduler.RecalculateAll();

        const Alarm* weeklyAlarm = schedulerManager.GetAlarm(12);
        assert(weeklyAlarm != nullptr);
        assert(weeklyAlarm->NextTriggerTime == MakeTime(2025, 1, 1, 8, 0));
        std::cout << "Weekly alarm next trigger: " << FormatTime(weeklyAlarm->NextTriggerTime) << std::endl;

        Alarm weeklyNumeric;
        weeklyNumeric.ID = 21;
        strcpy_s(weeklyNumeric.Name, "Weekly Numeric Test");
        weeklyNumeric.Mode = ALARM_WEEKLY;
        strcpy_s(weeklyNumeric.SetTime, "3 5 07:00");
        weeklyNumeric.State = ALARM_ENABLE;
        schedulerManager.AddAlarm(weeklyNumeric);
        scheduler.RecalculateAll();

        const Alarm* weeklyNumericAlarm = schedulerManager.GetAlarm(21);
        assert(weeklyNumericAlarm != nullptr);
        assert(weeklyNumericAlarm->NextTriggerTime == MakeTime(2025, 1, 3, 7, 0));
        std::cout << "Weekly numeric alarm next trigger: " << FormatTime(weeklyNumericAlarm->NextTriggerTime) << std::endl;

        Alarm monthly;
        monthly.ID = 13;
        strcpy_s(monthly.Name, "Monthly Test");
        monthly.Mode = ALARM_MONTHLY;
        strcpy_s(monthly.SetTime, "15 09:00");
        monthly.State = ALARM_ENABLE;
        schedulerManager.AddAlarm(monthly);
        scheduler.RecalculateAll();

        const Alarm* monthlyAlarm = schedulerManager.GetAlarm(13);
        assert(monthlyAlarm != nullptr);
        assert(monthlyAlarm->NextTriggerTime == MakeTime(2025, 1, 15, 9, 0));
        std::cout << "Monthly alarm next trigger: " << FormatTime(monthlyAlarm->NextTriggerTime) << std::endl;

        Alarm onceFlexible;
        onceFlexible.ID = 22;
        strcpy_s(onceFlexible.Name, "Once Flexible");
        onceFlexible.Mode = ALARM_ONCE;
        strcpy_s(onceFlexible.SetTime, "2025-1-1 10:15");
        onceFlexible.State = ALARM_ENABLE;
        schedulerManager.AddAlarm(onceFlexible);
        scheduler.RecalculateAll();

        const Alarm* onceFlexibleAlarm = schedulerManager.GetAlarm(22);
        assert(onceFlexibleAlarm != nullptr);
        assert(onceFlexibleAlarm->NextTriggerTime == MakeTime(2025, 1, 1, 10, 15));
        std::cout << "Once flexible alarm next trigger: " << FormatTime(onceFlexibleAlarm->NextTriggerTime) << std::endl;

        TimeManager::SetTestTime(fixedTime + 24 * 60 * 60);
        std::time_t nextDayCurrent = TimeManager::GetCurrentTime();
        std::cout << "Advance time to next day: " << FormatTime(nextDayCurrent) << std::endl;
        assert(!scheduler.IsAlarmTriggered(12));

        std::cout << "\nScenario: Weekly multi-day schedule" << std::endl;
        {
            AlarmManager multiWeeklyManager;
            AlarmScheduler multiWeeklyScheduler(multiWeeklyManager);
            TimeManager::SetTestTime(fixedTime);

            Alarm weeklyMulti;
            weeklyMulti.ID = 14;
            strcpy_s(weeklyMulti.Name, "Weekly Multi");
            weeklyMulti.Mode = ALARM_WEEKLY;
            strcpy_s(weeklyMulti.SetTime, "Mon Wed Fri 07:00");
            weeklyMulti.State = ALARM_ENABLE;
            multiWeeklyManager.AddAlarm(weeklyMulti);
            multiWeeklyScheduler.RecalculateAll();

            const Alarm* weeklyMultiAlarm = multiWeeklyManager.GetAlarm(14);
            assert(weeklyMultiAlarm != nullptr);
            assert(weeklyMultiAlarm->NextTriggerTime == MakeTime(2025, 1, 3, 7, 0));
            std::cout << "Weekly multi-day next trigger: " << FormatTime(weeklyMultiAlarm->NextTriggerTime) << std::endl;
        }

        std::cout << "\nScenario: Monthly multi-date schedule" << std::endl;
        {
            AlarmManager multiMonthlyManager;
            AlarmScheduler multiMonthlyScheduler(multiMonthlyManager);
            TimeManager::SetTestTime(fixedTime);

            Alarm monthlyMulti;
            monthlyMulti.ID = 15;
            strcpy_s(monthlyMulti.Name, "Monthly Multi");
            monthlyMulti.Mode = ALARM_MONTHLY;
            strcpy_s(monthlyMulti.SetTime, "05 15 20 09:00");
            monthlyMulti.State = ALARM_ENABLE;
            multiMonthlyManager.AddAlarm(monthlyMulti);
            multiMonthlyScheduler.RecalculateAll();

            const Alarm* monthlyMultiAlarm = multiMonthlyManager.GetAlarm(15);
            assert(monthlyMultiAlarm != nullptr);
            assert(monthlyMultiAlarm->NextTriggerTime == MakeTime(2025, 1, 5, 9, 0));
            std::cout << "Monthly multi-date next trigger: " << FormatTime(monthlyMultiAlarm->NextTriggerTime) << std::endl;
        }

        std::cout << "\nScenario: One-time alarm confirmation" << std::endl;
        {
            AlarmManager onceManager;
            AlarmScheduler onceScheduler(onceManager);
            TimeManager::SetTestTime(fixedTime);

            onceManager.AddAlarm(once);
            onceScheduler.RecalculateAll();
            TimeManager::SetTestTime(onceTriggerTime + 60);
            std::time_t onceCurrent = TimeManager::GetCurrentTime();
            std::cout << "Once alarm test current time: " << FormatTime(onceCurrent) << std::endl;
            assert(onceScheduler.Scan());
            auto triggeredList = onceScheduler.GetTriggeredAlarms();
            assert(triggeredList.size() == 1);
            assert(triggeredList[0].AlarmId == 11);
            assert(triggeredList[0].TriggerTime == MakeTime(2025, 1, 1, 9, 30));

            bool confirmed = onceScheduler.ConfirmAlarm(11);
            assert(confirmed);
            const Alarm* confirmedOnce = onceManager.GetAlarm(11);
            assert(confirmedOnce != nullptr);
            assert(confirmedOnce->State == ALARM_DISABLE);
            assert(confirmedOnce->NextTriggerTime == 0);
            std::cout << "Once alarm confirmed and disabled." << std::endl;
        }

        std::cout << "\nScenario: Snooze limit" << std::endl;
        {
            AlarmManager snoozeManager;
            AlarmScheduler snoozeScheduler(snoozeManager);
            TimeManager::SetTestTime(fixedTime);

            snoozeManager.AddAlarm(daily);
            snoozeScheduler.RecalculateAll();
            TimeManager::SetTestTime(fixedTime + 11 * 60);
            std::time_t snoozeCurrent = TimeManager::GetCurrentTime();
            std::cout << "Snooze test current time: " << FormatTime(snoozeCurrent) << std::endl;
            assert(snoozeScheduler.Scan());
            assert(snoozeScheduler.IsAlarmTriggered(10));
            auto triggeredList = snoozeScheduler.GetTriggeredAlarms();
            assert(!triggeredList.empty());
            std::time_t snoozeBase = triggeredList[0].TriggerTime;
            assert(snoozeScheduler.SnoozeAlarm(10, AlarmConfig::kSnoozeSeconds, snoozeBase));
            assert(snoozeScheduler.SnoozeAlarm(10, AlarmConfig::kSnoozeSeconds, snoozeBase));
            bool thirdSnooze = snoozeScheduler.SnoozeAlarm(10, AlarmConfig::kSnoozeSeconds, snoozeBase);
            assert(!thirdSnooze);
            std::cout << "Third snooze attempt allowed? no (expected no)" << std::endl;
        }

        std::cout << "\nScenario: Scheduler duplicate guard" << std::endl;
        {
            AlarmManager dupManager;
            AlarmScheduler dupScheduler(dupManager);
            TimeManager::SetTestTime(fixedTime);

            Alarm dupAlarm;
            dupAlarm.ID = 20;
            strcpy_s(dupAlarm.Name, "Dup Test");
            dupAlarm.Mode = ALARM_DAILY;
            strcpy_s(dupAlarm.SetTime, "08:00");
            dupAlarm.State = ALARM_ENABLE;
            dupManager.AddAlarm(dupAlarm);
            dupScheduler.RecalculateAll();
            TimeManager::SetTestTime(fixedTime + 11 * 60);
            std::time_t dupCurrent = TimeManager::GetCurrentTime();
            std::cout << "Duplicate guard test current time: " << FormatTime(dupCurrent) << std::endl;
            assert(dupScheduler.Scan());
            auto firstIds = dupScheduler.GetTriggeredAlarmIds();
            assert(firstIds.size() == 1);
            assert(firstIds[0] == 20);
            assert(dupScheduler.Scan());
            auto secondIds = dupScheduler.GetTriggeredAlarmIds();
            assert(secondIds.size() == 1);
            assert(secondIds[0] == 20);
        }

        std::cout << "\nScenario: Triggered alarm ID list" << std::endl;
        {
            AlarmManager listManager;
            AlarmScheduler listScheduler(listManager);
            TimeManager::SetTestTime(fixedTime);

            listManager.AddAlarm(daily);
            listScheduler.RecalculateAll();
            TimeManager::SetTestTime(fixedTime + 11 * 60);
            std::time_t listCurrent = TimeManager::GetCurrentTime();
            std::cout << "Triggered list test current time: " << FormatTime(listCurrent) << std::endl;
            listScheduler.Scan();
            auto idList = listScheduler.GetTriggeredAlarmIds();
            std::cout << "Triggered alarm IDs:";
            for (int id : idList)
                std::cout << " " << id;
            std::cout << std::endl;
            assert(!idList.empty());
        }
    }

    RemoveFileIfExists(filePath);
    RemoveFileIfExists(exportFile);
    RemoveFileIfExists(configFile);
    if (originalAutoStart)
    {
        AutoStartManager::SetEnabled(testKey, L"C:\\Fake\\BackendTest.exe", true);
    }
    else
    {
        AutoStartManager::SetEnabled(testKey, L"C:\\Fake\\BackendTest.exe", false);
    }

    TimeManager::ClearTestTime();
    std::cout << "AlarmScheduler tests passed." << std::endl;
    return 0;
}
