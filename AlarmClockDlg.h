
// AlarmClockDlg.h: 头文件
//

#pragma once

#include "include/AlarmManager.h"
#include "include/AlarmScheduler.h"
#include "include/ConfigManager.h"
#include "AlarmReminderDlg.h"
#include <ctime>
#include <deque>
#include <vector>

// CAlarmClockDlg 对话框
class CAlarmClockDlg : public CDialogEx
{
// 构造
public:
	CAlarmClockDlg(CWnd* pParent = nullptr);	// 标准构造函数

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ALARMCLOCK_DIALOG };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 支持


// 实现
protected:
	HICON m_hIcon;
	AlarmManager m_alarmManager;
	AlarmScheduler m_alarmScheduler;
	UINT_PTR m_timerId = 0;
	CString m_searchText;
	bool m_isAlarmScanPaused = false;
	CFont m_timeFontLarge;
	CFont m_timeFontSmall;
	CAlarmReminderDlg m_reminderDlg;
	std::vector<ReminderListItem> m_pendingReminders;

	// 生成的消息映射函数
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnDestroy();
	DECLARE_MESSAGE_MAP()
public:
public:
	afx_msg void OnNMDblclkAlarmList(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnNMClickAlarmList(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnNMRClickAlarmList(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnContextMenuAdd();
	afx_msg void OnContextMenuEdit();
	afx_msg void OnContextMenuDelete();
	afx_msg void OnBnClickedButtonAdd();
	afx_msg void OnBnClickedButtonReminder();
	afx_msg void OnTimeDisplayClicked();
	afx_msg void OnBnClickedButtonSearch();
	afx_msg void OnBnClickedButtonExport();
	afx_msg void OnBnClickedButtonSort();
	afx_msg void OnBnClickedCheckAutostart();
	afx_msg LRESULT OnReminderAction(WPARAM wParam, LPARAM lParam);
	CStatic m_timeDisplay;
	CStatic m_dateDisplay;
	CEdit m_searchEdit;
	CButton m_searchButton;
	CButton m_exportButton;
	CButton m_checkAutoStart;
	CButton m_sortButton;
	CButton m_reminderButton;
	CListCtrl m_alarmList;
	bool CollectSelectedAlarmIds(std::vector<int>& ids) const;
	bool EditAlarmById(int alarmId);
	bool DeleteAlarmsByIds(const std::vector<int>& ids);
	int GetAlarmDisplayNo(int alarmId) const;
	void RefreshPendingReminderDisplayNos();
	void EnsureReminderWindow();
	void ShowNextPendingReminder(bool manual = false);
	bool EnqueueTriggeredAlarm(const TriggeredAlarmInfo& info);
	bool IsReminderPending(int alarmId) const;
	void ProcessReminderAction(const std::vector<int>& ids, ReminderAction action);
	void ProcessAutoReminderAction();
	void RemovePendingReminder(int alarmId);
	void RefreshAlarmList();
	void UpdateTimeDisplay();
	void ToggleAlarmState(int alarmId);
	bool MatchesAlarmFilter(const Alarm& alarm) const;
	bool IsAutoStartEnabled() const;
	bool SetAutoStartEnabled(bool enable);
	bool LoadAppConfig();
	bool SaveAppConfig() const;
	void ApplyAppConfig(const Config& config);
};
