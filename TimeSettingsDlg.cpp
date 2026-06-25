#include "pch.h"
#include "framework.h"
#include "AlarmClock.h"
#include "TimeSettingsDlg.h"
#include "afxdialogex.h"
#include <ctime>

namespace
{
    void SetCtrlText(CWnd* wnd, const CString& text)
    {
        if (wnd != nullptr && wnd->GetSafeHwnd() != nullptr)
            wnd->SetWindowText(text);
    }

    CString FormatDateTimeString(const SYSTEMTIME& dateSt, const SYSTEMTIME& timeSt)
    {
        CString result;
        result.Format(L"%04d-%02d-%02d %02d:%02d:%02d",
            dateSt.wYear,
            dateSt.wMonth,
            dateSt.wDay,
            timeSt.wHour,
            timeSt.wMinute,
            timeSt.wSecond);
        return result;
    }

    bool GetCtrlTime(CDateTimeCtrl& ctrl, SYSTEMTIME& st)
    {
        return ctrl.GetTime(&st) == GDT_VALID;
    }

    void SetCtrlTime(CDateTimeCtrl& ctrl, const SYSTEMTIME& st)
    {
        SYSTEMTIME copy = st;
        ctrl.SetTime(&copy);
    }

    bool ReadNumberText(const CEdit& edit, int minValue, int maxValue, int& value)
    {
        CString text;
        const_cast<CEdit&>(edit).GetWindowText(text);
        text.Trim();
        if (text.IsEmpty())
            return false;

        for (int i = 0; i < text.GetLength(); ++i)
        {
            if (!iswdigit(text[i]))
                return false;
        }

        value = _wtoi(text);
        return value >= minValue && value <= maxValue;
    }

    void SetNumberText(CEdit& edit, int value)
    {
        CString text;
        text.Format(L"%02d", value);
        edit.SetWindowText(text);
    }

    SYSTEMTIME GetCurrentDateOnly()
    {
        std::time_t currentTime = TimeManager::GetCurrentTime();
        std::tm tm = {};
#ifdef _WIN32
        localtime_s(&tm, &currentTime);
#else
        localtime_r(&currentTime, &tm);
#endif
        SYSTEMTIME date = {};
        date.wYear = static_cast<WORD>(tm.tm_year + 1900);
        date.wMonth = static_cast<WORD>(tm.tm_mon + 1);
        date.wDay = static_cast<WORD>(tm.tm_mday);
        return date;
    }
}

IMPLEMENT_DYNAMIC(CTimeSettingsDlg, CDialogEx)

CTimeSettingsDlg::CTimeSettingsDlg(CWnd* pParent)
    : CDialogEx(IDD_TIME_SETTINGS_DIALOG, pParent)
{
}

void CTimeSettingsDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_EDIT_VIRTUAL_TIME, m_editVirtualTime);
    DDX_Control(pDX, IDC_BUTTON_RESET_TIME, m_buttonResetTime);
    DDX_Control(pDX, IDC_BUTTON_SET_VIRTUAL_TIME, m_buttonSetVirtualTime);
    DDX_Control(pDX, IDC_VIRTUAL_DATE, m_datePicker);
    DDX_Control(pDX, IDC_VIRTUAL_HOUR, m_hourEdit);
    DDX_Control(pDX, IDC_VIRTUAL_HOUR_SPIN, m_hourSpin);
    DDX_Control(pDX, IDC_VIRTUAL_MINUTE, m_minuteEdit);
    DDX_Control(pDX, IDC_VIRTUAL_MINUTE_SPIN, m_minuteSpin);
    DDX_Control(pDX, IDC_VIRTUAL_SECOND, m_secondEdit);
    DDX_Control(pDX, IDC_VIRTUAL_SECOND_SPIN, m_secondSpin);
}

BEGIN_MESSAGE_MAP(CTimeSettingsDlg, CDialogEx)
    ON_BN_CLICKED(IDC_BUTTON_RESET_TIME, &CTimeSettingsDlg::OnBnClickedButtonResetTime)
    ON_BN_CLICKED(IDC_BUTTON_SET_VIRTUAL_TIME, &CTimeSettingsDlg::OnBnClickedButtonSetVirtualTime)
    ON_NOTIFY(DTN_DATETIMECHANGE, IDC_VIRTUAL_DATE, &CTimeSettingsDlg::OnDateOrTimeChanged)
    ON_EN_CHANGE(IDC_VIRTUAL_HOUR, &CTimeSettingsDlg::OnTimeEditChanged)
    ON_EN_CHANGE(IDC_VIRTUAL_MINUTE, &CTimeSettingsDlg::OnTimeEditChanged)
    ON_EN_CHANGE(IDC_VIRTUAL_SECOND, &CTimeSettingsDlg::OnTimeEditChanged)
END_MESSAGE_MAP()

std::time_t CTimeSettingsDlg::ReadCurrentSelection(const CDateTimeCtrl& dateCtrl, const CEdit& hourEdit, const CEdit& minuteEdit, const CEdit& secondEdit)
{
    SYSTEMTIME dateSt = {};
    if (const_cast<CDateTimeCtrl&>(dateCtrl).GetTime(&dateSt) != GDT_VALID)
        return 0;

    int hour = 0;
    int minute = 0;
    int second = 0;
    if (!ReadNumberText(hourEdit, 0, 23, hour) ||
        !ReadNumberText(minuteEdit, 0, 59, minute) ||
        !ReadNumberText(secondEdit, 0, 59, second))
        return 0;

    std::tm tm = {};
    tm.tm_year = static_cast<int>(dateSt.wYear) - 1900;
    tm.tm_mon = static_cast<int>(dateSt.wMonth) - 1;
    tm.tm_mday = static_cast<int>(dateSt.wDay);
    tm.tm_hour = hour;
    tm.tm_min = minute;
    tm.tm_sec = second;
    return std::mktime(&tm);
}

void CTimeSettingsDlg::UpdatePreview()
{
    // 功能: 把日期和时分秒输入组合成预览文本。
    if (!m_controlsReady)
        return;

    SYSTEMTIME dateSt = {};
    SYSTEMTIME timeSt = {};
    int hour = 0;
    int minute = 0;
    int second = 0;
    if (GetCtrlTime(m_datePicker, dateSt) &&
        ReadNumberText(m_hourEdit, 0, 23, hour) &&
        ReadNumberText(m_minuteEdit, 0, 59, minute) &&
        ReadNumberText(m_secondEdit, 0, 59, second))
    {
        timeSt.wHour = static_cast<WORD>(hour);
        timeSt.wMinute = static_cast<WORD>(minute);
        timeSt.wSecond = static_cast<WORD>(second);
        CString preview = FormatDateTimeString(dateSt, timeSt);
        m_editVirtualTime.SetWindowText(preview);
    }
}

BOOL CTimeSettingsDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    // 功能: 初始化虚拟时间设置窗口，并显示当前统一时间。
    SetWindowText(L"Virtual Time");
    m_editVirtualTime.SetReadOnly(TRUE);
    m_controlsReady = false;

    std::time_t now = TimeManager::GetCurrentTime();
    std::tm tm = {};
#ifdef _WIN32
    localtime_s(&tm, &now);
#else
    localtime_r(&now, &tm);
#endif
    SYSTEMTIME stDate = {};
    stDate.wYear = static_cast<WORD>(tm.tm_year + 1900);
    stDate.wMonth = static_cast<WORD>(tm.tm_mon + 1);
    stDate.wDay = static_cast<WORD>(tm.tm_mday);
    SetCtrlTime(m_datePicker, stDate);
    SetNumberText(m_hourEdit, tm.tm_hour);
    SetNumberText(m_minuteEdit, tm.tm_min);
    SetNumberText(m_secondEdit, tm.tm_sec);

    auto setupSpin = [](CSpinButtonCtrl& spin, int minValue, int maxValue, CEdit& buddy)
    {
        spin.SetRange32(minValue, maxValue);
        spin.SetBuddy(&buddy);
    };
    setupSpin(m_hourSpin, 0, 23, m_hourEdit);
    setupSpin(m_minuteSpin, 0, 59, m_minuteEdit);
    setupSpin(m_secondSpin, 0, 59, m_secondEdit);

    CString current = CA2W(TimeManager::GetCurrentTimeString().c_str());
    m_editVirtualTime.SetWindowText(current);

    m_controlsReady = true;
    UpdatePreview();
    return TRUE;
}

void CTimeSettingsDlg::OnDateOrTimeChanged(NMHDR* /*pNMHDR*/, LRESULT* pResult)
{
    if (!m_controlsReady)
    {
        *pResult = 0;
        return;
    }
    UpdatePreview();
    *pResult = 0;
}

void CTimeSettingsDlg::OnTimeEditChanged()
{
    UpdatePreview();
}

void CTimeSettingsDlg::OnBnClickedButtonResetTime()
{
    // 功能: 重置虚拟时间，恢复为系统当前时间。
    TimeManager::ResetOffset();
    m_timeChanged = true;

    std::time_t now = TimeManager::GetCurrentTime();
    std::tm tm = {};
#ifdef _WIN32
    localtime_s(&tm, &now);
#else
    localtime_r(&now, &tm);
#endif
    SYSTEMTIME stDate = {};
    stDate.wYear = static_cast<WORD>(tm.tm_year + 1900);
    stDate.wMonth = static_cast<WORD>(tm.tm_mon + 1);
    stDate.wDay = static_cast<WORD>(tm.tm_mday);
    SetCtrlTime(m_datePicker, stDate);
    SetNumberText(m_hourEdit, tm.tm_hour);
    SetNumberText(m_minuteEdit, tm.tm_min);
    SetNumberText(m_secondEdit, tm.tm_sec);
    UpdatePreview();

    AfxMessageBox(L"Time reset to system current time.", MB_OK | MB_ICONINFORMATION);
    EndDialog(IDOK);
}

// 功能: 应用用户选择的虚拟时间。
// 本项目不修改系统时间，而是计算目标时间与当前系统时间的偏移量。
// 主窗口收到时间变更后，会重新计算全部闹钟并清空当前提醒。
void CTimeSettingsDlg::OnBnClickedButtonSetVirtualTime()
{
    // 功能: 把用户选择的目标时间转换为系统时间偏移量。
    SYSTEMTIME dateSt = {};
    if (ReadCurrentSelection(m_datePicker, m_hourEdit, m_minuteEdit, m_secondEdit) == 0)
    {
        AfxMessageBox(L"Please select a valid date and time.", MB_OK | MB_ICONWARNING);
        return;
    }

    int hour = 0;
    int minute = 0;
    int second = 0;
    if (!GetCtrlTime(m_datePicker, dateSt) ||
        !ReadNumberText(m_hourEdit, 0, 23, hour) ||
        !ReadNumberText(m_minuteEdit, 0, 59, minute) ||
        !ReadNumberText(m_secondEdit, 0, 59, second))
    {
        AfxMessageBox(L"Please select a valid date and time.", MB_OK | MB_ICONWARNING);
        return;
    }

    std::tm tm = {};
    tm.tm_year = static_cast<int>(dateSt.wYear) - 1900;
    tm.tm_mon = static_cast<int>(dateSt.wMonth) - 1;
    tm.tm_mday = static_cast<int>(dateSt.wDay);
    tm.tm_hour = hour;
    tm.tm_min = minute;
    tm.tm_sec = second;
    std::time_t target = std::mktime(&tm);
    if (target == -1)
    {
        AfxMessageBox(L"Selected virtual time is invalid.", MB_OK | MB_ICONWARNING);
        return;
    }

    std::time_t systemNow = std::time(nullptr);
    TimeManager::SetOffsetSeconds(static_cast<std::int64_t>(target - systemNow));
    m_timeChanged = true;
    UpdatePreview();
    AfxMessageBox(L"Virtual time set successfully.", MB_OK | MB_ICONINFORMATION);
    EndDialog(IDOK);
}
