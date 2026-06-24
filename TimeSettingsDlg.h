#pragma once

#include "include/TimeManager.h"
#include <afxdtctl.h>

class CTimeSettingsDlg : public CDialogEx
{
public:
    CTimeSettingsDlg(CWnd* pParent = nullptr);
    bool WasTimeChanged() const { return m_timeChanged; }

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_TIME_SETTINGS_DIALOG };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    afx_msg void OnBnClickedButtonResetTime();
    afx_msg void OnBnClickedButtonSetVirtualTime();
    afx_msg void OnDateOrTimeChanged(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnTimeEditChanged();
    DECLARE_DYNAMIC(CTimeSettingsDlg)
    DECLARE_MESSAGE_MAP()

private:
    CEdit m_editVirtualTime;
    CButton m_buttonResetTime;
    CButton m_buttonSetVirtualTime;
    bool m_timeChanged = false;
    CDateTimeCtrl m_datePicker;
    CEdit m_hourEdit;
    CSpinButtonCtrl m_hourSpin;
    CEdit m_minuteEdit;
    CSpinButtonCtrl m_minuteSpin;
    CEdit m_secondEdit;
    CSpinButtonCtrl m_secondSpin;
    bool m_controlsReady = false;
    void UpdatePreview();
    static bool ReadNumberControl(const CEdit& edit, int minValue, int maxValue, int& value);
    static void SetNumberControl(CEdit& edit, int value);
    static std::time_t ReadCurrentSelection(const CDateTimeCtrl& dateCtrl, const CEdit& hourEdit, const CEdit& minuteEdit, const CEdit& secondEdit);
};
