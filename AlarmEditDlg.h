#pragma once

#include "include/AlarmManager.h"
#include <afxdtctl.h>
#include <afxcmn.h>
#include <afxwin.h>
#include <vector>

class CAlarmEditDlg;

class CAlarmEditPageDlg : public CDialogEx
{
public:
    CAlarmEditPageDlg(UINT templateId, CAlarmEditDlg* owner);

protected:
    virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam) override;
    virtual BOOL OnNotify(WPARAM wParam, LPARAM lParam, LRESULT* pResult) override;

private:
    CAlarmEditDlg* m_owner = nullptr;
};

class CAlarmEditDlg : public CDialogEx
{
public:
    CAlarmEditDlg(Alarm& alarm, bool isEdit, CWnd* pParent = nullptr);
    virtual ~CAlarmEditDlg();
    void RequestPreviewRefresh();

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_ALARM_EDIT_DIALOG };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    afx_msg void OnBnClickedOk();
    afx_msg void OnTcnSelchangeMode(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnDateOrTimeChanged(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnTimeEditChanged();
    afx_msg void OnListSelectionChanged();
    DECLARE_MESSAGE_MAP()

private:
    Alarm& m_alarm;
    bool m_isEdit;
    CEdit m_editName;
    CEdit m_editTime;
    CTabCtrl m_tabMode;
    CEdit m_editNotes;
    CDialogEx* m_oncePage = nullptr;
    CDialogEx* m_dailyPage = nullptr;
    CDialogEx* m_weeklyPage = nullptr;
    CDialogEx* m_monthlyPage = nullptr;
    bool m_controlsReady = false;
    int m_currentMode = ALARM_ONCE;
    int m_activePage = 0;

    void SyncModeVisibility(int modeSel);
    void UpdatePreview();
    bool ValidateAndApply();
    void ShowActivePage(int modeSel);
    void DestroyPages();
};
