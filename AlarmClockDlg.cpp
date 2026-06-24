// AlarmClockDlg.cpp: implementation file
//

#include "pch.h"
#include "framework.h"
#include "AlarmClock.h"
#include "AlarmClockDlg.h"
#include "AlarmEditDlg.h"
#include "AlarmReminderDlg.h"
#include "include/AlarmConfig.h"
#include "include/ConfigManager.h"
#include "TimeSettingsDlg.h"
#include "include/TimeManager.h"
#include "afxdialogex.h"
#include <atlconv.h>
#include <ctime>
#include <fstream>
#include <algorithm>
#include <cctype>
#include <vector>
#include <string>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

static CString FormatCurrentTimeDisplay()
{
    std::time_t time = TimeManager::GetCurrentTime();
    std::tm tm;
#ifdef _WIN32
    localtime_s(&tm, &time);
#else
    localtime_r(&time, &tm);
#endif
    static const wchar_t* weekdays[] = { L"Sunday", L"Monday", L"Tuesday", L"Wednesday", L"Thursday", L"Friday", L"Saturday" };
    CString weekday = weekdays[tm.tm_wday];
    CString result;
    result.Format(L"%04d-%02d-%02d %02d:%02d:%02d %s",
        tm.tm_year + 1900,
        tm.tm_mon + 1,
        tm.tm_mday,
        tm.tm_hour,
        tm.tm_min,
        tm.tm_sec,
        weekday.GetString());
    return result;
}

static CString FormatCurrentTimeOnly()
{
    std::time_t time = TimeManager::GetCurrentTime();
    std::tm tm;
#ifdef _WIN32
    localtime_s(&tm, &time);
#else
    localtime_r(&time, &tm);
#endif
    CString result;
    result.Format(L"%02d:%02d:%02d", tm.tm_hour, tm.tm_min, tm.tm_sec);
    return result;
}

static CString FormatCurrentDateOnly()
{
    std::time_t time = TimeManager::GetCurrentTime();
    std::tm tm;
#ifdef _WIN32
    localtime_s(&tm, &time);
#else
    localtime_r(&time, &tm);
#endif
    static const wchar_t* weekdays[] = {
        L"\u661f\u671f\u65e5",
        L"\u661f\u671f\u4e00",
        L"\u661f\u671f\u4e8c",
        L"\u661f\u671f\u4e09",
        L"\u661f\u671f\u56db",
        L"\u661f\u671f\u4e94",
        L"\u661f\u671f\u516d"
    };
    CString result;
    result.Format(L"%04d\u5e74%02d\u6708%02d\u65e5 %s",
        tm.tm_year + 1900,
        tm.tm_mon + 1,
        tm.tm_mday,
        weekdays[tm.tm_wday]);
    return result;
}

static std::string ToLowerString(const CString& text)
{
    CT2A utf8(text);
    std::string result(utf8);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

static CString FormatTimeCString(std::time_t time)
{
    std::tm tm;
#ifdef _WIN32
    localtime_s(&tm, &time);
#else
    localtime_r(&time, &tm);
#endif
    CString result;
    result.Format(L"%04d-%02d-%02d %02d:%02d:%02d",
        tm.tm_year + 1900,
        tm.tm_mon + 1,
        tm.tm_mday,
        tm.tm_hour,
        tm.tm_min,
        tm.tm_sec);
    return result;
}

static bool IsOnceAlarmExpired(const Alarm& alarm)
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

static CString FormatNextTriggerCString(std::int64_t timeValue)
{
    if (timeValue <= 0)
        return L"-";

    return FormatTimeCString(static_cast<std::time_t>(timeValue));
}

static std::string GetConfigPath()
{
    return "config.dat";
}

class CAboutDlg : public CDialogEx
{
public:
    CAboutDlg();

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_ABOUTBOX };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(IDD_ABOUTBOX)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()

CAlarmClockDlg::CAlarmClockDlg(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_ALARMCLOCK_DIALOG, pParent)
    , m_alarmScheduler(m_alarmManager)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CAlarmClockDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_STATIC_TIME_DISPLAY, m_timeDisplay);
    DDX_Control(pDX, IDC_STATIC_DATE_DISPLAY, m_dateDisplay);
    DDX_Control(pDX, IDC_EDIT_SEARCH, m_searchEdit);
    DDX_Control(pDX, IDC_BUTTON_SEARCH, m_searchButton);
    DDX_Control(pDX, IDC_BUTTON_EXPORT, m_exportButton);
    DDX_Control(pDX, IDC_CHECK_AUTOSTART, m_checkAutoStart);
    DDX_Control(pDX, IDC_BUTTON_SORT, m_sortButton);
    DDX_Control(pDX, IDC_BUTTON_REMINDER, m_reminderButton);
    DDX_Control(pDX, IDC_ALARM_LIST, m_alarmList);
}

BEGIN_MESSAGE_MAP(CAlarmClockDlg, CDialogEx)
    ON_WM_SYSCOMMAND()
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_WM_TIMER()
    ON_WM_DESTROY()
    ON_BN_CLICKED(IDC_BUTTON_ADD, &CAlarmClockDlg::OnBnClickedButtonAdd)
    ON_BN_CLICKED(IDC_BUTTON_REMINDER, &CAlarmClockDlg::OnBnClickedButtonReminder)
    ON_BN_CLICKED(IDC_BUTTON_SEARCH, &CAlarmClockDlg::OnBnClickedButtonSearch)
    ON_BN_CLICKED(IDC_BUTTON_EXPORT, &CAlarmClockDlg::OnBnClickedButtonExport)
    ON_BN_CLICKED(IDC_BUTTON_SORT, &CAlarmClockDlg::OnBnClickedButtonSort)
    ON_BN_CLICKED(IDC_CHECK_AUTOSTART, &CAlarmClockDlg::OnBnClickedCheckAutostart)
    ON_NOTIFY(NM_DBLCLK, IDC_ALARM_LIST, &CAlarmClockDlg::OnNMDblclkAlarmList)
    ON_NOTIFY(NM_CLICK, IDC_ALARM_LIST, &CAlarmClockDlg::OnNMClickAlarmList)
    ON_NOTIFY(NM_RCLICK, IDC_ALARM_LIST, &CAlarmClockDlg::OnNMRClickAlarmList)
    ON_CONTROL(STN_CLICKED, IDC_STATIC_TIME_DISPLAY, &CAlarmClockDlg::OnTimeDisplayClicked)
    ON_CONTROL(STN_CLICKED, IDC_STATIC_DATE_DISPLAY, &CAlarmClockDlg::OnTimeDisplayClicked)
    ON_COMMAND(ID_ALARM_ADD, &CAlarmClockDlg::OnContextMenuAdd)
    ON_COMMAND(ID_ALARM_EDIT, &CAlarmClockDlg::OnContextMenuEdit)
    ON_COMMAND(ID_ALARM_DELETE, &CAlarmClockDlg::OnContextMenuDelete)
    ON_MESSAGE(WM_REMINDER_ACTION, &CAlarmClockDlg::OnReminderAction)
END_MESSAGE_MAP()

BOOL CAlarmClockDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
    ASSERT(IDM_ABOUTBOX < 0xF000);

    CMenu* pSysMenu = GetSystemMenu(FALSE);
    if (pSysMenu != nullptr)
    {
        BOOL bNameValid;
        CString strAboutMenu;
        bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
        ASSERT(bNameValid);
        if (!strAboutMenu.IsEmpty())
        {
            pSysMenu->AppendMenu(MF_SEPARATOR);
            pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
        }
    }

    SetIcon(m_hIcon, TRUE);
    SetIcon(m_hIcon, FALSE);

    m_alarmList.ModifyStyle(0, LVS_REPORT);
    m_alarmList.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    m_alarmList.InsertColumn(0, L"\u5e8f\u53f7", LVCFMT_LEFT, 55);
    m_alarmList.InsertColumn(1, L"Name", LVCFMT_LEFT, 125);
    m_alarmList.InsertColumn(2, L"Time", LVCFMT_LEFT, 180);
    m_alarmList.InsertColumn(3, L"Next", LVCFMT_LEFT, 180);
    m_alarmList.InsertColumn(4, L"Mode", LVCFMT_LEFT, 70);
    m_alarmList.InsertColumn(5, L"State", LVCFMT_LEFT, 70);

    {
        LOGFONT lf = {};
        CFont* baseFont = GetFont();
        if (baseFont != nullptr)
            baseFont->GetLogFont(&lf);
        CClientDC dc(this);
        int dpi = dc.GetDeviceCaps(LOGPIXELSY);
        lf.lfHeight = -MulDiv(15, dpi, 72);
        wcsncpy_s(lf.lfFaceName, _countof(lf.lfFaceName), L"Microsoft YaHei UI", _TRUNCATE);
        m_timeFontLarge.CreateFontIndirect(&lf);
        lf.lfHeight = -MulDiv(10, dpi, 72);
        m_timeFontSmall.CreateFontIndirect(&lf);
    m_timeDisplay.SetFont(&m_timeFontLarge);
    m_dateDisplay.SetFont(&m_timeFontSmall);
    }

        m_sortButton.SetWindowText(L"\u6392\u5e8f");

    {
        std::string alarmFile = "alarms.dat";
        if (!m_alarmManager.LoadAlarms(alarmFile))
        {
            Alarm defaultAlarm;
            defaultAlarm.ID = m_alarmManager.GetNextId();
            strcpy_s(defaultAlarm.Name, "Daily Test");
            defaultAlarm.Mode = ALARM_DAILY;
            strcpy_s(defaultAlarm.SetTime, "08:00");
            defaultAlarm.State = ALARM_ENABLE;
            m_alarmManager.AddAlarm(defaultAlarm);
            m_alarmManager.SaveAlarms(alarmFile);
        }
    }

    LoadAppConfig();
    m_alarmScheduler.RecalculateAll();

    EnsureReminderWindow();
    RefreshAlarmList();
    UpdateTimeDisplay();
    m_checkAutoStart.SetCheck(IsAutoStartEnabled() ? BST_CHECKED : BST_UNCHECKED);
    m_timerId = SetTimer(1, 1000, nullptr);
    return TRUE;
}

void CAlarmClockDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
    if ((nID & 0xFFF0) == IDM_ABOUTBOX)
    {
        CAboutDlg dlgAbout;
        dlgAbout.DoModal();
    }
    else
    {
        CDialogEx::OnSysCommand(nID, lParam);
    }
}

void CAlarmClockDlg::OnPaint()
{
    if (IsIconic())
    {
        CPaintDC dc(this);

        SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        int x = (rect.Width() - cxIcon + 1) / 2;
        int y = (rect.Height() - cyIcon + 1) / 2;

        dc.DrawIcon(x, y, m_hIcon);
    }
    else
    {
        CDialogEx::OnPaint();
    }
}

HCURSOR CAlarmClockDlg::OnQueryDragIcon()
{
    return static_cast<HCURSOR>(m_hIcon);
}

void CAlarmClockDlg::OnTimer(UINT_PTR nIDEvent)
{
    if (nIDEvent == m_timerId)
    {
        UpdateTimeDisplay();
        if (m_isAlarmScanPaused)
        {
            CDialogEx::OnTimer(nIDEvent);
            return;
        }
        if (m_alarmScheduler.Scan())
        {
            const auto triggered = m_alarmScheduler.GetTriggeredAlarms();
            bool added = false;
            for (const auto& info : triggered)
            {
                added = EnqueueTriggeredAlarm(info) || added;
            }
            if (added)
            {
                ShowNextPendingReminder(false);
            }
        }
    }

    CDialogEx::OnTimer(nIDEvent);
}

void CAlarmClockDlg::OnDestroy()
{
    if (m_timerId != 0)
        KillTimer(m_timerId);

    if (m_timeFontLarge.GetSafeHandle() != nullptr)
        m_timeFontLarge.DeleteObject();
    if (m_timeFontSmall.GetSafeHandle() != nullptr)
        m_timeFontSmall.DeleteObject();

    if (m_reminderDlg.GetSafeHwnd() != nullptr)
        m_reminderDlg.DestroyWindow();

    m_alarmManager.SaveAlarms("alarms.dat");
    SaveAppConfig();
    CDialogEx::OnDestroy();
}

void CAlarmClockDlg::RefreshAlarmList()
{
    m_alarmList.DeleteAllItems();
    const auto& alarms = m_alarmManager.GetAlarms();
    std::vector<const Alarm*> displayAlarms;
    displayAlarms.reserve(alarms.size());
    for (const auto& a : alarms)
    {
        if (!MatchesAlarmFilter(a))
            continue;
        displayAlarms.push_back(&a);
    }

    int idx = 0;
    for (const Alarm* alarm : displayAlarms)
    {
        const Alarm& a = *alarm;
        CString seqStr;
        seqStr.Format(L"%d", idx + 1);
        int item = m_alarmList.InsertItem(idx, seqStr);
        m_alarmList.SetItemText(item, 1, CString(CA2W(a.Name)));
        m_alarmList.SetItemText(item, 2, CString(CA2W(a.SetTime)));
        CString nextText = (a.State == ALARM_ENABLE && a.NextTriggerTime > 0)
            ? FormatNextTriggerCString(a.NextTriggerTime)
            : L"-";
        m_alarmList.SetItemText(item, 3, nextText);
        CString modeStr;
        switch (a.Mode)
        {
        case ALARM_ONCE: modeStr = L"Once"; break;
        case ALARM_DAILY: modeStr = L"Daily"; break;
        case ALARM_WEEKLY: modeStr = L"Weekly"; break;
        case ALARM_MONTHLY: modeStr = L"Monthly"; break;
        default: modeStr = L""; break;
        }
        m_alarmList.SetItemText(item, 4, modeStr);
        m_alarmList.SetItemText(item, 5, (a.State == ALARM_ENABLE) ? L"Enable" : L"Disable");
		m_alarmList.SetItemData(item, a.ID);
        ++idx;
    }

    RefreshPendingReminderDisplayNos();
}

bool CAlarmClockDlg::CollectSelectedAlarmIds(std::vector<int>& ids) const
{
    ids.clear();
    POSITION pos = m_alarmList.GetFirstSelectedItemPosition();
    while (pos != nullptr)
    {
        int item = m_alarmList.GetNextSelectedItem(pos);
        if (item < 0)
            continue;
        int id = static_cast<int>(m_alarmList.GetItemData(item));
        if (id > 0)
            ids.push_back(id);
    }

    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    return !ids.empty();
}

bool CAlarmClockDlg::EditAlarmById(int alarmId)
{
    Alarm* alarm = m_alarmManager.GetAlarm(alarmId);
    if (alarm == nullptr)
        return false;

    CAlarmEditDlg dlg(*alarm, true, this);
    if (dlg.DoModal() != IDOK)
        return false;

    m_alarmManager.SaveAlarms("alarms.dat");
    m_alarmScheduler.RecalculateAll();
    RefreshAlarmList();
    return true;
}

int CAlarmClockDlg::GetAlarmDisplayNo(int alarmId) const
{
    for (int i = 0; i < m_alarmList.GetItemCount(); ++i)
    {
        if (static_cast<int>(m_alarmList.GetItemData(i)) == alarmId)
            return i + 1;
    }
    return alarmId;
}

void CAlarmClockDlg::RefreshPendingReminderDisplayNos()
{
    bool changed = false;
    for (auto& reminder : m_pendingReminders)
    {
        int displayNo = GetAlarmDisplayNo(reminder.AlarmId);
        if (displayNo != reminder.DisplayNo)
        {
            reminder.DisplayNo = displayNo;
            changed = true;
        }
    }

    if (changed && m_reminderDlg.GetSafeHwnd() != nullptr)
        m_reminderDlg.SetReminderItems(m_pendingReminders, false);
}

bool CAlarmClockDlg::DeleteAlarmsByIds(const std::vector<int>& ids)
{
    if (ids.empty())
        return false;

    CString prompt;
    prompt.Format(L"Delete %d selected alarm(s)?", static_cast<int>(ids.size()));
    int res = AfxMessageBox(prompt, MB_YESNO | MB_ICONQUESTION);
    if (res != IDYES)
        return false;

    for (int alarmId : ids)
    {
        m_alarmManager.RemoveAlarm(alarmId);
        RemovePendingReminder(alarmId);
    }

    m_alarmManager.SaveAlarms("alarms.dat");
    m_alarmScheduler.RecalculateAll();
    RefreshAlarmList();
    return true;
}

void CAlarmClockDlg::UpdateTimeDisplay()
{
    m_timeDisplay.SetWindowText(FormatCurrentTimeOnly());
    m_dateDisplay.SetWindowText(FormatCurrentDateOnly());
}

void CAlarmClockDlg::EnsureReminderWindow()
{
    if (m_reminderDlg.GetSafeHwnd() == nullptr)
    {
        if (!m_reminderDlg.CreateModeless(this))
        {
            AfxMessageBox(L"Failed to create reminder window.", MB_OK | MB_ICONERROR);
            return;
        }
        m_reminderDlg.HideReminderWindow();
    }
}

bool CAlarmClockDlg::IsReminderPending(int alarmId) const
{
    return std::any_of(m_pendingReminders.begin(), m_pendingReminders.end(), [alarmId](const ReminderListItem& info) {
        return info.AlarmId == alarmId;
    });
}

bool CAlarmClockDlg::EnqueueTriggeredAlarm(const TriggeredAlarmInfo& info)
{
    if (!IsReminderPending(info.AlarmId))
    {
        Alarm* alarm = m_alarmManager.GetAlarm(info.AlarmId);
        if (alarm == nullptr)
            return false;

        ReminderListItem item;
        item.AlarmId = info.AlarmId;
        item.DisplayNo = GetAlarmDisplayNo(info.AlarmId);
        item.TriggerTime = info.TriggerTime;
        item.AlarmData = *alarm;
        m_pendingReminders.push_back(item);
        return true;
    }
    return false;
}

void CAlarmClockDlg::ShowNextPendingReminder(bool manual)
{
    if (m_pendingReminders.empty())
    {
        if (m_reminderDlg.IsReminderVisible())
            m_reminderDlg.HideReminderWindow();
        return;
    }

    EnsureReminderWindow();
    if (m_reminderDlg.GetSafeHwnd() == nullptr)
        return;

    m_reminderDlg.SetReminderItems(m_pendingReminders, !manual);
    if (manual || !m_reminderDlg.IsReminderVisible())
        m_reminderDlg.ShowReminderWindow();
}

void CAlarmClockDlg::ProcessReminderAction(const std::vector<int>& ids, ReminderAction action)
{
    if (ids.empty() || m_pendingReminders.empty())
        return;

    for (int alarmId : ids)
    {
        auto it = std::find_if(m_pendingReminders.begin(), m_pendingReminders.end(), [alarmId](const ReminderListItem& info) {
            return info.AlarmId == alarmId;
        });
        if (it == m_pendingReminders.end())
            continue;

        if (action == REMINDER_ACTION_SNOOZE)
        {
            if (it->AlarmData.SnoozeCount >= 2)
                m_alarmScheduler.ConfirmAlarm(it->AlarmId);
            else
                m_alarmScheduler.SnoozeAlarm(it->AlarmId, AlarmConfig::kSnoozeSeconds, it->TriggerTime);
        }
        else
            m_alarmScheduler.ConfirmAlarm(it->AlarmId);

        m_pendingReminders.erase(it);
    }

    m_alarmManager.SaveAlarms("alarms.dat");
    RefreshAlarmList();
    m_reminderDlg.SetReminderItems(m_pendingReminders, false);
    if (m_pendingReminders.empty())
        m_reminderDlg.HideReminderWindow();
    else if (m_reminderDlg.IsReminderVisible())
        m_reminderDlg.ShowReminderWindow();
}

void CAlarmClockDlg::ProcessAutoReminderAction()
{
    if (m_pendingReminders.empty())
        return;

    const auto reminders = m_pendingReminders;
    for (const auto& item : reminders)
    {
        if (item.AlarmData.SnoozeCount >= 2)
            m_alarmScheduler.ConfirmAlarm(item.AlarmId);
        else
            m_alarmScheduler.SnoozeAlarm(item.AlarmId, AlarmConfig::kSnoozeSeconds, item.TriggerTime);
    }

    m_pendingReminders.clear();
    m_alarmManager.SaveAlarms("alarms.dat");
    RefreshAlarmList();
    m_reminderDlg.SetReminderItems(m_pendingReminders, false);
    m_reminderDlg.HideReminderWindow();
}

void CAlarmClockDlg::RemovePendingReminder(int alarmId)
{
    auto oldSize = m_pendingReminders.size();
        m_pendingReminders.erase(std::remove_if(m_pendingReminders.begin(), m_pendingReminders.end(),
            [alarmId](const ReminderListItem& info) {
                return info.AlarmId == alarmId;
            }), m_pendingReminders.end());

    if (m_pendingReminders.size() != oldSize)
    {
        m_reminderDlg.SetReminderItems(m_pendingReminders, false);
        if (m_pendingReminders.empty())
            m_reminderDlg.HideReminderWindow();
    }
}

void CAlarmClockDlg::ToggleAlarmState(int alarmId)
{
    Alarm* alarm = m_alarmManager.GetAlarm(alarmId);
    if (alarm == nullptr)
        return;

    if (alarm->State == ALARM_DISABLE)
    {
        if (IsOnceAlarmExpired(*alarm))
        {
            AfxMessageBox(L"This once alarm has already passed. Please edit its time to a future time first.", MB_OK | MB_ICONWARNING);
            return;
        }
        alarm->State = ALARM_ENABLE;
    }
    else
    {
        alarm->State = ALARM_DISABLE;
        RemovePendingReminder(alarmId);
    }

    m_alarmScheduler.RecalculateAlarm(alarmId);
    m_alarmManager.SaveAlarms("alarms.dat");
    RefreshAlarmList();
}

bool CAlarmClockDlg::MatchesAlarmFilter(const Alarm& alarm) const
{
    if (m_searchText.IsEmpty())
        return true;

    std::string query = ToLowerString(m_searchText);
    CString nameW(alarm.Name);
    CString setTimeW(alarm.SetTime);
    CString commentW(alarm.Comment);
    std::string name = ToLowerString(nameW);
    std::string setTime = ToLowerString(setTimeW);
    std::string comment = ToLowerString(commentW);
    std::string modeStr;
    switch (alarm.Mode)
    {
    case ALARM_ONCE: modeStr = "once"; break;
    case ALARM_DAILY: modeStr = "daily"; break;
    case ALARM_WEEKLY: modeStr = "weekly"; break;
    case ALARM_MONTHLY: modeStr = "monthly"; break;
    default: modeStr = ""; break;
    }

    return (name.find(query) != std::string::npos)
        || (setTime.find(query) != std::string::npos)
        || (comment.find(query) != std::string::npos)
        || (modeStr.find(query) != std::string::npos);
}

bool CAlarmClockDlg::IsAutoStartEnabled() const
{
    HKEY hKey = nullptr;
    LONG result = RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_READ, &hKey);
    if (result != ERROR_SUCCESS)
        return false;
    WCHAR value[512];
    DWORD valueSize = sizeof(value);
    result = RegQueryValueExW(hKey, L"AlarmClock", nullptr, nullptr, reinterpret_cast<LPBYTE>(value), &valueSize);
    RegCloseKey(hKey);
    return (result == ERROR_SUCCESS);
}

bool CAlarmClockDlg::SetAutoStartEnabled(bool enable)
{
    HKEY hKey = nullptr;
    LONG result = RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, nullptr, 0, KEY_WRITE, nullptr, &hKey, nullptr);
    if (result != ERROR_SUCCESS)
        return false;

    if (enable)
    {
        WCHAR path[MAX_PATH];
        GetModuleFileNameW(nullptr, path, MAX_PATH);
        result = RegSetValueExW(hKey, L"AlarmClock", 0, REG_SZ, reinterpret_cast<const BYTE*>(path), (DWORD)((wcslen(path) + 1) * sizeof(WCHAR)));
    }
    else
    {
        result = RegDeleteValueW(hKey, L"AlarmClock");
    }
    RegCloseKey(hKey);
    return (result == ERROR_SUCCESS);
}

bool CAlarmClockDlg::LoadAppConfig()
{
    Config config;
    if (!ConfigManager::LoadConfig(GetConfigPath(), config))
    {
        m_checkAutoStart.SetCheck(IsAutoStartEnabled() ? BST_CHECKED : BST_UNCHECKED);
        return false;
    }

    ApplyAppConfig(config);
    return true;
}

void CAlarmClockDlg::ApplyAppConfig(const Config& config)
{
    TimeManager::SetOffsetSeconds(config.OffsetSecond);

    if (SetAutoStartEnabled(config.AutoStart != 0))
        m_checkAutoStart.SetCheck(config.AutoStart != 0 ? BST_CHECKED : BST_UNCHECKED);
    else
        m_checkAutoStart.SetCheck(IsAutoStartEnabled() ? BST_CHECKED : BST_UNCHECKED);
}

bool CAlarmClockDlg::SaveAppConfig() const
{
    Config config;
    config.OffsetSecond = TimeManager::GetOffsetSeconds();
    config.AutoStart = (m_checkAutoStart.GetCheck() == BST_CHECKED) ? 1 : 0;
    return ConfigManager::SaveConfig(GetConfigPath(), config);
}

void CAlarmClockDlg::OnTimeDisplayClicked()
{
    CTimeSettingsDlg dlg(this);
    m_isAlarmScanPaused = true;
    dlg.DoModal();
    m_isAlarmScanPaused = false;
    UpdateTimeDisplay();
    if (dlg.WasTimeChanged())
    {
        m_pendingReminders.clear();
        m_reminderDlg.SetReminderItems(m_pendingReminders, false);
        m_reminderDlg.HideReminderWindow();
        m_alarmScheduler.RecalculateAll();
        RefreshAlarmList();
        SaveAppConfig();
    }
}

LRESULT CAlarmClockDlg::OnReminderAction(WPARAM wParam, LPARAM lParam)
{
    ReminderAction action = static_cast<ReminderAction>(wParam);
    (void)lParam;
    if (action == REMINDER_ACTION_AUTO)
        ProcessAutoReminderAction();
    else
        ProcessReminderAction(m_reminderDlg.GetActionAlarmIds(), action);
    return 0;
}

void CAlarmClockDlg::OnBnClickedButtonReminder()
{
    if (m_pendingReminders.empty())
    {
        AfxMessageBox(L"No pending reminders.", MB_OK | MB_ICONINFORMATION);
        return;
    }

    EnsureReminderWindow();
    ShowNextPendingReminder(true);
}

void CAlarmClockDlg::OnBnClickedButtonSearch()
{
    m_searchEdit.GetWindowText(m_searchText);
    RefreshAlarmList();
}

void CAlarmClockDlg::OnBnClickedButtonExport()
{
    CString filter = L"Text File(*.txt)|*.txt|CSV File(*.csv)|*.csv|All Files(*.*)|*.*||";
    CFileDialog dlg(FALSE, L"txt", L"alarms.txt", OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, filter, this);
    dlg.m_ofn.nFilterIndex = 1;
    if (dlg.DoModal() != IDOK)
        return;

    CString path = dlg.GetPathName();
    CT2A pathA(path);
    std::vector<Alarm> exportAlarms;
    for (const auto& alarm : m_alarmManager.GetAlarms())
    {
        if (!MatchesAlarmFilter(alarm))
            continue;
        exportAlarms.push_back(alarm);
    }

    if (!m_alarmManager.ExportAlarms(pathA.m_psz, exportAlarms))
    {
        AfxMessageBox(L"Export failed.", MB_OK | MB_ICONERROR);
        return;
    }

    AfxMessageBox(L"Export succeeded.", MB_OK | MB_ICONINFORMATION);
}

void CAlarmClockDlg::OnBnClickedButtonSort()
{
    m_alarmManager.SortAlarms();
    m_alarmManager.SaveAlarms("alarms.dat");
    RefreshAlarmList();
}

void CAlarmClockDlg::OnBnClickedCheckAutostart()
{
    bool enable = (m_checkAutoStart.GetCheck() == BST_CHECKED);
    if (!SetAutoStartEnabled(enable))
    {
        AfxMessageBox(L"Failed to set autostart.", MB_OK | MB_ICONERROR);
        m_checkAutoStart.SetCheck(enable ? BST_UNCHECKED : BST_CHECKED);
        return;
    }

    SaveAppConfig();
}

void CAlarmClockDlg::OnBnClickedButtonAdd()
{
    Alarm alarm;
    alarm.ID = m_alarmManager.GetNextId();
    alarm.State = ALARM_ENABLE;
    CAlarmEditDlg dlg(alarm, false, this);
    if (dlg.DoModal() == IDOK)
    {
        m_alarmManager.AddAlarm(alarm);
        m_alarmManager.SaveAlarms("alarms.dat");
        m_alarmScheduler.RecalculateAll();
        RefreshAlarmList();
    }
}

void CAlarmClockDlg::OnNMDblclkAlarmList(NMHDR* pNMHDR, LRESULT* pResult)
{
    LPNMITEMACTIVATE pItem = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
    if (pItem->iItem >= 0)
    {
        int id = static_cast<int>(m_alarmList.GetItemData(pItem->iItem));
        EditAlarmById(id);
    }
    *pResult = 0;
}

void CAlarmClockDlg::OnNMClickAlarmList(NMHDR* pNMHDR, LRESULT* pResult)
{
    LPNMITEMACTIVATE pItem = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
    if (pItem != nullptr && pItem->iItem >= 0)
    {
        LVHITTESTINFO hit = {};
        hit.pt = pItem->ptAction;
        int item = m_alarmList.SubItemHitTest(&hit);
        if (item >= 0 && hit.iSubItem == 5)
        {
            int id = static_cast<int>(m_alarmList.GetItemData(item));
            ToggleAlarmState(id);
        }
    }
    *pResult = 0;
}

void CAlarmClockDlg::OnNMRClickAlarmList(NMHDR* pNMHDR, LRESULT* pResult)
{
    LPNMITEMACTIVATE pItem = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
    if (pItem == nullptr)
    {
        *pResult = 0;
        return;
    }

    LVHITTESTINFO hit = {};
    hit.pt = pItem->ptAction;
    int item = m_alarmList.SubItemHitTest(&hit);
    CPoint point = pItem->ptAction;
    m_alarmList.ClientToScreen(&point);

    CMenu menu;
    menu.CreatePopupMenu();

    if (item < 0)
    {
        menu.AppendMenu(MF_STRING, ID_ALARM_ADD, L"Add");
    }
    else
    {
        bool clickedSelected = (m_alarmList.GetItemState(item, LVIS_SELECTED) & LVIS_SELECTED) != 0;
        if (!clickedSelected)
        {
            m_alarmList.SetItemState(-1, 0, LVIS_SELECTED);
            m_alarmList.SetItemState(item, LVIS_SELECTED, LVIS_SELECTED);
        }

        std::vector<int> selectedIds;
        CollectSelectedAlarmIds(selectedIds);
        if (selectedIds.size() <= 1)
        {
            menu.AppendMenu(MF_STRING, ID_ALARM_EDIT, L"Edit");
            menu.AppendMenu(MF_STRING, ID_ALARM_DELETE, L"Delete");
        }
        else
        {
            menu.AppendMenu(MF_STRING, ID_ALARM_DELETE, L"Delete");
        }
    }

    menu.TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, this);
    *pResult = 0;
}

void CAlarmClockDlg::OnContextMenuAdd()
{
    OnBnClickedButtonAdd();
}

void CAlarmClockDlg::OnContextMenuEdit()
{
    std::vector<int> selectedIds;
    if (!CollectSelectedAlarmIds(selectedIds) || selectedIds.size() != 1)
        return;

    EditAlarmById(selectedIds.front());
}

void CAlarmClockDlg::OnContextMenuDelete()
{
    std::vector<int> selectedIds;
    if (!CollectSelectedAlarmIds(selectedIds))
        return;
    DeleteAlarmsByIds(selectedIds);
}
