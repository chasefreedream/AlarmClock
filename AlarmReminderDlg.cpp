#include "pch.h"
#include "framework.h"
#include "AlarmClock.h"
#include "AlarmReminderDlg.h"
#include "afxdialogex.h"
#include <atlconv.h>
#include <algorithm>

namespace
{
    CString ModeToText(int mode)
    {
        switch (mode)
        {
        case ALARM_ONCE: return L"Once";
        case ALARM_DAILY: return L"Daily";
        case ALARM_WEEKLY: return L"Weekly";
        case ALARM_MONTHLY: return L"Monthly";
        default: return L"Unknown";
        }
    }

    CString FormatTimeText(std::time_t value)
    {
        std::tm tm;
#ifdef _WIN32
        localtime_s(&tm, &value);
#else
        localtime_r(&value, &tm);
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
}

IMPLEMENT_DYNAMIC(CAlarmReminderDlg, CDialogEx)

CAlarmReminderDlg::CAlarmReminderDlg(CWnd* pParent)
    : CDialogEx(IDD_ALARM_REMINDER_DIALOG, pParent)
{
}

BOOL CAlarmReminderDlg::CreateModeless(CWnd* pParent)
{
    if (GetSafeHwnd() != nullptr)
        return TRUE;
    return Create(IDD_ALARM_REMINDER_DIALOG, pParent);
}

// 功能: 更新提醒窗口展示的数据源。
// 主窗口负责维护待提醒队列，本窗口只显示队列并收集用户操作。
// resetCountdown 为 true 时会重新开始自动延迟/确认倒计时。
void CAlarmReminderDlg::SetReminderItems(const std::vector<ReminderListItem>& items, bool resetCountdown)
{
    // 功能: 接收主窗口传入的待提醒列表，并按需要重置自动处理倒计时。
    m_items = items;
    if (GetSafeHwnd() != nullptr)
    {
        if (m_items.empty())
        {
            m_autoActionRemainingSeconds = 0;
        }
        else if (resetCountdown)
        {
            m_autoActionRemainingSeconds = AlarmConfig::kReminderAutoActionSeconds;
        }
        CString title;
        title.Format(L"Triggered alarms (%d)", static_cast<int>(m_items.size()));
        m_staticTitle.SetWindowText(title);
        RefreshList();
        UpdateActionControls();
        UpdateCountdownDisplay();
    }
}

std::vector<int> CAlarmReminderDlg::GetActionAlarmIds()
{
    // 功能: 获取用户勾选的闹钟 ID，供确认或延迟操作使用。
    std::vector<int> ids;
    for (int i = 0; i < m_listTriggeredAlarms.GetItemCount(); ++i)
    {
        if (!m_listTriggeredAlarms.GetCheck(i))
            continue;
        int id = static_cast<int>(m_listTriggeredAlarms.GetItemData(i));
        if (id > 0)
            ids.push_back(id);
    }

    if (ids.empty())
        ids = m_checkedIds;

    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    m_checkedIds = ids;
    return ids;
}

void CAlarmReminderDlg::ShowReminderWindow()
{
    // 功能: 刷新提醒内容并把提醒窗口显示到前台。
    if (GetSafeHwnd() == nullptr)
        return;

    RefreshList();
    UpdateActionControls();
    UpdateCountdownDisplay();
    CString title;
    title.Format(L"Triggered alarms (%d)", static_cast<int>(m_items.size()));
    m_staticTitle.SetWindowText(title);
    RestoreCheckedCache();
    ShowWindow(SW_SHOW);
    BringWindowToTop();
    SetForegroundWindow();
}

void CAlarmReminderDlg::HideReminderWindow()
{
    if (GetSafeHwnd() != nullptr)
        ShowWindow(SW_HIDE);
}

bool CAlarmReminderDlg::IsReminderVisible() const
{
    return GetSafeHwnd() != nullptr && IsWindowVisible();
}

void CAlarmReminderDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_STATIC_REMINDER_TITLE, m_staticTitle);
    DDX_Control(pDX, IDC_STATIC_REMINDER_COUNTDOWN, m_staticCountdown);
    DDX_Control(pDX, IDC_LIST_TRIGGERED_ALARMS, m_listTriggeredAlarms);
    DDX_Control(pDX, IDC_BUTTON_SNOOZE_10, m_buttonSnooze10);
}

BEGIN_MESSAGE_MAP(CAlarmReminderDlg, CDialogEx)
    ON_WM_DESTROY()
    ON_WM_TIMER()
    ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_TRIGGERED_ALARMS, &CAlarmReminderDlg::OnLvnItemchangedTriggeredAlarms)
    ON_BN_CLICKED(IDOK, &CAlarmReminderDlg::OnBnClickedOk)
    ON_BN_CLICKED(IDC_BUTTON_SNOOZE_10, &CAlarmReminderDlg::OnBnClickedSnooze10)
END_MESSAGE_MAP()

BOOL CAlarmReminderDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    // 功能: 初始化提醒列表和操作按钮。
    EnsureColumns();
    m_buttonSnooze10.SetWindowText(FormatSnoozeText());
    RefreshList();
    UpdateActionControls();
    UpdateCountdownDisplay();
    ShowWindow(SW_HIDE);
    return TRUE;
}

void CAlarmReminderDlg::EnsureColumns()
{
    m_listTriggeredAlarms.ModifyStyle(0, LVS_REPORT);
    m_listTriggeredAlarms.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_CHECKBOXES);
    m_listTriggeredAlarms.InsertColumn(0, L"\u5e8f\u53f7", LVCFMT_LEFT, 55);
    m_listTriggeredAlarms.InsertColumn(1, L"Name", LVCFMT_LEFT, 110);
    m_listTriggeredAlarms.InsertColumn(2, L"Trigger", LVCFMT_LEFT, 180);
    m_listTriggeredAlarms.InsertColumn(3, L"Mode", LVCFMT_LEFT, 70);
}

void CAlarmReminderDlg::RefreshList()
{
    // 功能: 根据待提醒项重建提醒窗口中的列表。
    m_listTriggeredAlarms.DeleteAllItems();
    for (size_t i = 0; i < m_items.size(); ++i)
    {
        const auto& item = m_items[i];
        CString idStr;
        idStr.Format(L"%d", item.DisplayNo > 0 ? item.DisplayNo : item.AlarmId);
        int row = m_listTriggeredAlarms.InsertItem(static_cast<int>(i), idStr);
        m_listTriggeredAlarms.SetItemData(row, static_cast<DWORD_PTR>(item.AlarmId));
        CString name = item.AlarmData.Name[0] != '\0' ? CString(CA2W(item.AlarmData.Name)) : L"(no name)";
        m_listTriggeredAlarms.SetItemText(row, 1, name);
        m_listTriggeredAlarms.SetItemText(row, 2, FormatTimeText(item.TriggerTime));
        m_listTriggeredAlarms.SetItemText(row, 3, ModeToText(item.AlarmData.Mode));
    }
    RestoreCheckedCache();
}

bool CAlarmReminderDlg::HasCheckedItems() const
{
    return !m_checkedIds.empty();
}

bool CAlarmReminderDlg::CanSnoozeCheckedItems() const
{
    // 功能: 只有选中项都还能延迟时，才允许点击延迟按钮。
    if (m_checkedIds.empty())
        return false;

    for (int id : m_checkedIds)
    {
        auto it = std::find_if(m_items.begin(), m_items.end(), [id](const ReminderListItem& item) {
            return item.AlarmId == id;
        });
        if (it == m_items.end() || it->AlarmData.SnoozeCount >= 2)
            return false;
    }
    return true;
}

void CAlarmReminderDlg::UpdateCheckedCache()
{
    // 功能: 缓存当前勾选项，避免列表刷新后丢失选择。
    m_checkedIds.clear();
    for (int i = 0; i < m_listTriggeredAlarms.GetItemCount(); ++i)
    {
        if (!m_listTriggeredAlarms.GetCheck(i))
            continue;
        int id = static_cast<int>(m_listTriggeredAlarms.GetItemData(i));
        if (id > 0)
            m_checkedIds.push_back(id);
    }
    std::sort(m_checkedIds.begin(), m_checkedIds.end());
    m_checkedIds.erase(std::unique(m_checkedIds.begin(), m_checkedIds.end()), m_checkedIds.end());
}

void CAlarmReminderDlg::RestoreCheckedCache()
{
    if (m_listTriggeredAlarms.GetSafeHwnd() == nullptr)
        return;

    for (int i = 0; i < m_listTriggeredAlarms.GetItemCount(); ++i)
    {
        int id = static_cast<int>(m_listTriggeredAlarms.GetItemData(i));
        if (id <= 0)
            continue;
        const bool checked = std::find(m_checkedIds.begin(), m_checkedIds.end(), id) != m_checkedIds.end();
        m_listTriggeredAlarms.SetCheck(i, checked);
    }
}

void CAlarmReminderDlg::UpdateActionControls()
{
    if (m_buttonSnooze10.GetSafeHwnd() != nullptr)
        m_buttonSnooze10.EnableWindow(CanSnoozeCheckedItems());
}

// 功能: 更新提醒窗口的自动处理倒计时。
// 有提醒项时确保定时器运行；没有提醒项时关闭定时器并清空显示。
// 倒计时真正到达 0 后，由 OnTimer 通知主窗口处理。
void CAlarmReminderDlg::UpdateCountdownDisplay()
{
    // 功能: 维护自动处理倒计时；无提醒时停止定时器。
    if (m_staticCountdown.GetSafeHwnd() == nullptr)
        return;

    if (m_items.empty())
    {
        m_staticCountdown.SetWindowText(L"");
        if (m_autoActionTimerId != 0)
        {
            KillTimer(m_autoActionTimerId);
            m_autoActionTimerId = 0;
        }
        m_autoActionRemainingSeconds = 0;
        return;
    }

    if (m_autoActionTimerId == 0)
        m_autoActionTimerId = SetTimer(1, 1000, nullptr);

    CString text;
    text.Format(L"Auto action in %d sec", m_autoActionRemainingSeconds);
    m_staticCountdown.SetWindowText(text);
}

void CAlarmReminderDlg::OnBnClickedOk()
{
    UpdateCheckedCache();
    NotifyParentAction(REMINDER_ACTION_CONFIRM);
}

void CAlarmReminderDlg::OnBnClickedSnooze10()
{
    UpdateCheckedCache();
    NotifyParentAction(REMINDER_ACTION_SNOOZE);
}

// 功能: 提醒窗口内部倒计时定时器。
// 倒计时结束后不会直接修改闹钟，而是通知父窗口执行自动动作。
// 这样提醒窗口保持为展示层，业务状态仍由主窗口和调度器处理。
void CAlarmReminderDlg::OnTimer(UINT_PTR nIDEvent)
{
    // 功能: 倒计时结束后通知主窗口执行自动延迟/确认。
    if (m_autoActionTimerId != 0 && nIDEvent == m_autoActionTimerId)
    {
        if (m_items.empty())
        {
            UpdateCountdownDisplay();
            return;
        }

        if (m_autoActionRemainingSeconds > 0)
            --m_autoActionRemainingSeconds;

        if (m_autoActionRemainingSeconds <= 0)
        {
            m_autoActionRemainingSeconds = AlarmConfig::kReminderAutoActionSeconds;
            UpdateCountdownDisplay();
            NotifyParentAction(REMINDER_ACTION_AUTO);
        }
        else
        {
            UpdateCountdownDisplay();
        }
        return;
    }

    CDialogEx::OnTimer(nIDEvent);
}

void CAlarmReminderDlg::OnLvnItemchangedTriggeredAlarms(NMHDR* pNMHDR, LRESULT* pResult)
{
    LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
    if ((pNMLV->uChanged & LVIF_STATE) != 0)
    {
        if (((pNMLV->uNewState ^ pNMLV->uOldState) & LVIS_STATEIMAGEMASK) != 0)
        {
            UpdateCheckedCache();
            UpdateActionControls();
        }
    }
    *pResult = 0;
}

void CAlarmReminderDlg::OnCancel()
{
    HideReminderWindow();
}

void CAlarmReminderDlg::OnOK()
{
    NotifyParentAction(REMINDER_ACTION_CONFIRM);
}

void CAlarmReminderDlg::OnDestroy()
{
    if (m_autoActionTimerId != 0)
    {
        KillTimer(m_autoActionTimerId);
        m_autoActionTimerId = 0;
    }
    CDialogEx::OnDestroy();
}

void CAlarmReminderDlg::NotifyParentAction(ReminderAction action)
{
    CWnd* parent = GetParent();
    if (parent != nullptr && parent->GetSafeHwnd() != nullptr)
        parent->SendMessage(WM_REMINDER_ACTION, static_cast<WPARAM>(action), 0);
}

CString CAlarmReminderDlg::FormatSnoozeText() const
{
    CString text;
    text.Format(L"Delay %d sec", AlarmConfig::kSnoozeSeconds);
    return text;
}
