#pragma once

#include "include/Alarm.h"
#include "include/AlarmConfig.h"
#include <ctime>
#include <vector>

constexpr UINT WM_REMINDER_ACTION = WM_APP + 120;
enum ReminderAction
{
    REMINDER_ACTION_CONFIRM = 1,
    REMINDER_ACTION_SNOOZE = 2,
    REMINDER_ACTION_AUTO = 3
};

struct ReminderListItem
{
    int AlarmId = 0;
    int DisplayNo = 0;
    Alarm AlarmData;
    std::time_t TriggerTime = 0;
};

class CAlarmReminderDlg : public CDialogEx
{
public:
    CAlarmReminderDlg(CWnd* pParent = nullptr);

    BOOL CreateModeless(CWnd* pParent = nullptr);
    void SetReminderItems(const std::vector<ReminderListItem>& items, bool resetCountdown = false);
    std::vector<int> GetActionAlarmIds();
    void ShowReminderWindow();
    void HideReminderWindow();
    bool IsReminderVisible() const;

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_ALARM_REMINDER_DIALOG };
#endif

    DECLARE_DYNAMIC(CAlarmReminderDlg)

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    afx_msg void OnDestroy();
    afx_msg void OnTimer(UINT_PTR nIDEvent);
    afx_msg void OnLvnItemchangedTriggeredAlarms(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnBnClickedOk();
    afx_msg void OnBnClickedSnooze10();
    virtual void OnCancel();
    virtual void OnOK();
    DECLARE_MESSAGE_MAP()

private:
    void RefreshList();
    void EnsureColumns();
    void UpdateCheckedCache();
    void RestoreCheckedCache();
    void UpdateCountdownDisplay();
    void UpdateActionControls();
    bool HasCheckedItems() const;
    bool CanSnoozeCheckedItems() const;
    void NotifyParentAction(ReminderAction action);
    CString FormatSnoozeText() const;

    std::vector<ReminderListItem> m_items;
    std::vector<int> m_checkedIds;
    UINT_PTR m_autoActionTimerId = 0;
    int m_autoActionRemainingSeconds = 0;
    CStatic m_staticTitle;
    CStatic m_staticCountdown;
    CListCtrl m_listTriggeredAlarms;
    CButton m_buttonSnooze10;
};
