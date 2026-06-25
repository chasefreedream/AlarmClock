
// AlarmClockDlg.h: 头文件
//

#pragma once

#include "include/AlarmService.h"
#include "AlarmReminderDlg.h"
#include <vector>

struct Config;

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
	AlarmService m_alarmService;
	UINT_PTR m_timerId = 0;
	CString m_searchText;
	bool m_isAlarmScanPaused = false;
	CFont m_timeFontLarge;
	CFont m_timeFontSmall;
	CAlarmReminderDlg m_reminderDlg;

	// 生成的消息映射函数
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnDestroy();
	DECLARE_MESSAGE_MAP()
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

protected:
	bool CollectSelectedAlarmIds(std::vector<int>& ids) const;
	bool EditAlarmById(int alarmId);
	bool DeleteAlarmsByIds(const std::vector<int>& ids);
	int GetAlarmDisplayNo(int alarmId) const;
	void RefreshPendingReminderDisplayNos();
	void SyncReminderWindowItems(bool hideWhenEmpty);
	void EnsureReminderWindow();
	void ShowNextPendingReminder(bool manual = false);
	bool EnqueueTriggeredAlarm(const TriggeredAlarmInfo& info);
	void ProcessReminderAction(const std::vector<int>& ids, ReminderAction action);
	void ProcessAutoReminderAction();
	void RefreshAlarmList();
	void UpdateTimeDisplay();
	void ToggleAlarmState(int alarmId);
	bool IsAutoStartEnabled() const;
	bool SetAutoStartEnabled(bool enable);
	bool LoadAppConfig();
	bool SaveAppConfig() const;
	void ApplyAppConfig(const Config& config);
};
