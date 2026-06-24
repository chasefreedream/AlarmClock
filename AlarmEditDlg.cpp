#include "pch.h"
#include "framework.h"
#include "AlarmClock.h"
#include "AlarmEditDlg.h"
#include "include/TimeManager.h"
#include <afxdtctl.h>
#include <atlconv.h>
#include <algorithm>
#include <cctype>
#include <sstream>
#include <string>
#include <vector>

CAlarmEditPageDlg::CAlarmEditPageDlg(UINT templateId, CAlarmEditDlg* owner)
    : CDialogEx(templateId, owner)
    , m_owner(owner)
{
}

BOOL CAlarmEditPageDlg::OnCommand(WPARAM wParam, LPARAM lParam)
{
    UINT notifyCode = HIWORD(wParam);
    if (m_owner && (notifyCode == EN_CHANGE || notifyCode == LBN_SELCHANGE || notifyCode == CBN_SELCHANGE))
        m_owner->RequestPreviewRefresh();
    return CDialogEx::OnCommand(wParam, lParam);
}

BOOL CAlarmEditPageDlg::OnNotify(WPARAM wParam, LPARAM lParam, LRESULT* pResult)
{
    NMHDR* hdr = reinterpret_cast<NMHDR*>(lParam);
    if (m_owner && hdr && (hdr->code == DTN_DATETIMECHANGE || hdr->code == LVN_ITEMCHANGED))
        m_owner->RequestPreviewRefresh();
    return CDialogEx::OnNotify(wParam, lParam, pResult);
}

namespace
{
    const wchar_t* kWeekdayText[] = {
        L"Mon", L"Tue", L"Wed", L"Thu", L"Fri", L"Sat", L"Sun"
    };

    HWND GetListHwnd(CWnd* parent, int listId)
    {
        if (!parent)
            return nullptr;
        CWnd* wnd = parent->GetDlgItem(listId);
        return wnd ? wnd->GetSafeHwnd() : nullptr;
    }

    bool ReadNumber(CWnd* parent, int id, int minValue, int maxValue, int& value)
    {
        if (!parent)
            return false;

        CString text;
        parent->GetDlgItemText(id, text);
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

    void WriteNumber(CWnd* parent, int id, int value)
    {
        CString text;
        text.Format(L"%02d", value);
        if (parent)
            parent->SetDlgItemText(id, text);
    }

    bool ReadDateTime(CWnd* parent, int dateId, SYSTEMTIME& st)
    {
        if (!parent)
            return false;
        LRESULT result = parent->SendDlgItemMessage(dateId, DTM_GETSYSTEMTIME, 0, reinterpret_cast<LPARAM>(&st));
        return result == GDT_VALID;
    }

    void WriteDateTime(CWnd* parent, int dateId, const SYSTEMTIME& st)
    {
        SYSTEMTIME copy = st;
        if (parent)
            parent->SendDlgItemMessage(dateId, DTM_SETSYSTEMTIME, GDT_VALID, reinterpret_cast<LPARAM>(&copy));
    }

    bool IsDigitsOnly(const std::string& value)
    {
        return !value.empty() && std::all_of(value.begin(), value.end(), [](unsigned char c) { return std::isdigit(c) != 0; });
    }

    int WeekdayToIndex(const std::string& token)
    {
        std::string lower = token;
        std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

        if (lower == "sun" || lower == "sunday") return 0;
        if (lower == "mon" || lower == "monday") return 1;
        if (lower == "tue" || lower == "tuesday") return 2;
        if (lower == "wed" || lower == "wednesday") return 3;
        if (lower == "thu" || lower == "thursday") return 4;
        if (lower == "fri" || lower == "friday") return 5;
        if (lower == "sat" || lower == "saturday") return 6;
        if (IsDigitsOnly(token))
        {
            int day = std::stoi(token);
            if (day == 7)
                return 0;
            if (day >= 1 && day <= 6)
                return day;
        }
        return -1;
    }

    CString FormatDateTimeString(const SYSTEMTIME& dateSt, const SYSTEMTIME& timeSt)
    {
        CString result;
        result.Format(L"%04d-%02d-%02d %02d:%02d",
            dateSt.wYear, dateSt.wMonth, dateSt.wDay, timeSt.wHour, timeSt.wMinute);
        return result;
    }

    CString FormatTimeOnlyString(int hour, int minute)
    {
        CString result;
        result.Format(L"%02d:%02d", hour, minute);
        return result;
    }

    std::vector<CString> ParseWeeklyTokens(const CString& text)
    {
        CStringA utf8(text);
        std::istringstream iss(utf8.GetString());
        std::string token;
        std::vector<CString> result;
        while (iss >> token)
        {
            if (token.find(':') != std::string::npos)
                continue;
            int idx = WeekdayToIndex(token);
            if (idx >= 0)
                result.emplace_back(kWeekdayText[idx]);
        }
        return result;
    }

    std::vector<int> ParseMonthlyDays(const CString& text)
    {
        CStringA utf8(text);
        std::istringstream iss(utf8.GetString());
        std::string token;
        std::vector<int> result;
        while (iss >> token)
        {
            if (token.find(':') != std::string::npos)
                continue;
            if (IsDigitsOnly(token))
            {
                int day = std::stoi(token);
                if (day >= 1 && day <= 31)
                    result.push_back(day);
            }
        }
        return result;
    }

    bool ParseTimeHM(const CString& text, int& hour, int& minute)
    {
        CStringA utf8(text);
        return sscanf_s(utf8.GetString(), "%d:%d", &hour, &minute) == 2
            && hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
    }

    bool ParseFullDateTime(const CString& text, int& year, int& month, int& day, int& hour, int& minute)
    {
        CStringA utf8(text);
        if (sscanf_s(utf8.GetString(), "%d-%d-%d %d:%d", &year, &month, &day, &hour, &minute) != 5)
            return false;
        return year >= 1900 && month >= 1 && month <= 12 && day >= 1 && day <= 31 && hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
    }

    time_t MakeTime(int year, int month, int day, int hour, int minute)
    {
        std::tm tm = {};
        tm.tm_year = year - 1900;
        tm.tm_mon = month - 1;
        tm.tm_mday = day;
        tm.tm_hour = hour;
        tm.tm_min = minute;
        tm.tm_sec = 0;
        return std::mktime(&tm);
    }

    void EnsureCheckListView(CWnd* parent, int listId)
    {
        HWND hwnd = GetListHwnd(parent, listId);
        if (!hwnd)
            return;
        DWORD style = static_cast<DWORD>(GetWindowLongPtr(hwnd, GWL_STYLE));
        if ((style & LVS_REPORT) == 0)
        {
            style &= ~(LVS_LIST | LVS_ICON | LVS_SMALLICON | LVS_LIST);
            style |= LVS_REPORT;
            SetWindowLongPtr(hwnd, GWL_STYLE, style);
        }

        ListView_SetExtendedListViewStyle(hwnd, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_LABELTIP);

        LPCWSTR headerText = L"\u9879\u76EE";
        if (listId == IDC_WEEKLY_LIST)
            headerText = L"\u661F\u671F";
        else if (listId == IDC_MONTHLY_LIST)
            headerText = L"\u6708\u53F7";

        LVCOLUMN column = {};
        column.mask = LVCF_TEXT | LVCF_WIDTH;
        column.cx = 120;
        column.pszText = const_cast<LPWSTR>(headerText);
        if (ListView_GetColumn(hwnd, 0, &column) == FALSE)
        {
            ListView_InsertColumn(hwnd, 0, &column);
        }
    }

    bool GetCheckedItems(CWnd* parent, int listId, std::vector<int>& values)
    {
        values.clear();
        HWND hwnd = GetListHwnd(parent, listId);
        if (!hwnd)
            return false;

        int count = ListView_GetItemCount(hwnd);
        if (count <= 0)
            return false;

        for (int i = 0; i < count; ++i)
        {
            if (ListView_GetCheckState(hwnd, i))
                values.push_back(i);
        }
        return !values.empty();
    }

    void PopulateWeeklyList(CWnd* parent, int listId)
    {
        HWND hwnd = GetListHwnd(parent, listId);
        if (!hwnd)
            return;
        ListView_DeleteAllItems(hwnd);
        EnsureCheckListView(parent, listId);
        for (const auto* text : kWeekdayText)
        {
            int index = ListView_GetItemCount(hwnd);
            LVITEM item = {};
            item.mask = LVIF_TEXT;
            item.iItem = index;
            item.pszText = const_cast<LPWSTR>(text);
            ListView_InsertItem(hwnd, &item);
            ListView_SetCheckState(hwnd, index, FALSE);
        }
    }

    void PopulateMonthlyList(CWnd* parent, int listId)
    {
        HWND hwnd = GetListHwnd(parent, listId);
        if (!hwnd)
            return;
        ListView_DeleteAllItems(hwnd);
        EnsureCheckListView(parent, listId);
        for (int day = 1; day <= 31; ++day)
        {
            CString text;
            text.Format(L"%d", day);
            int index = ListView_GetItemCount(hwnd);
            LVITEM item = {};
            item.mask = LVIF_TEXT;
            item.iItem = index;
            item.pszText = const_cast<LPWSTR>((LPCTSTR)text);
            ListView_InsertItem(hwnd, &item);
            ListView_SetCheckState(hwnd, index, FALSE);
        }
    }

    std::time_t GetCurrentDateTimeOnly()
    {
        return TimeManager::GetCurrentTime();
    }

    SYSTEMTIME TimeToSystemTime(std::time_t t)
    {
        std::tm tm = {};
#ifdef _WIN32
        localtime_s(&tm, &t);
#else
        localtime_r(&t, &tm);
#endif
        SYSTEMTIME st = {};
        st.wYear = static_cast<WORD>(tm.tm_year + 1900);
        st.wMonth = static_cast<WORD>(tm.tm_mon + 1);
        st.wDay = static_cast<WORD>(tm.tm_mday);
        st.wHour = static_cast<WORD>(tm.tm_hour);
        st.wMinute = static_cast<WORD>(tm.tm_min);
        st.wSecond = static_cast<WORD>(tm.tm_sec);
        return st;
    }

    CString BuildWeeklyText(CWnd* parent, int listId, int hourId, int minuteId)
    {
        std::vector<int> selected;
        if (!GetCheckedItems(parent, listId, selected))
            return L"";

        int hour = 0;
        int minute = 0;
        if (!ReadNumber(parent, hourId, 0, 23, hour) || !ReadNumber(parent, minuteId, 0, 59, minute))
            return L"";

        std::vector<CString> tokens;
        for (int idx : selected)
        {
            if (idx >= 0 && idx < 7)
                tokens.emplace_back(kWeekdayText[idx]);
        }

        CString result;
        for (size_t i = 0; i < tokens.size(); ++i)
        {
            if (i > 0)
                result += L" ";
            result += tokens[i];
        }
        if (!result.IsEmpty())
        {
            result += L" ";
            result += FormatTimeOnlyString(hour, minute);
        }
        return result;
    }

    CString BuildMonthlyText(CWnd* parent, int listId, int hourId, int minuteId)
    {
        std::vector<int> selected;
        if (!GetCheckedItems(parent, listId, selected))
            return L"";

        int hour = 0;
        int minute = 0;
        if (!ReadNumber(parent, hourId, 0, 23, hour) || !ReadNumber(parent, minuteId, 0, 59, minute))
            return L"";

        CString result;
        for (size_t i = 0; i < selected.size(); ++i)
        {
            CString token;
            token.Format(L"%d", selected[i] + 1);
            if (i > 0)
                result += L" ";
            result += token;
        }
        if (!result.IsEmpty())
        {
            result += L" ";
            result += FormatTimeOnlyString(hour, minute);
        }
        return result;
    }

    void SetSpinRange(CWnd* parent, int spinId, int minValue, int maxValue, int buddyId)
    {
        if (!parent)
            return;
        CWnd* spin = parent->GetDlgItem(spinId);
        CWnd* buddy = parent->GetDlgItem(buddyId);
        if (spin)
        {
            spin->SendMessage(UDM_SETRANGE32, minValue, maxValue);
            if (buddy)
                spin->SendMessage(UDM_SETBUDDY, reinterpret_cast<WPARAM>(buddy->GetSafeHwnd()), 0);
        }
    }
}

CAlarmEditDlg::CAlarmEditDlg(Alarm& alarm, bool isEdit, CWnd* pParent)
    : CDialogEx(IDD_ALARM_EDIT_DIALOG, pParent)
    , m_alarm(alarm)
    , m_isEdit(isEdit)
{
}

CAlarmEditDlg::~CAlarmEditDlg()
{
    DestroyPages();
}

void CAlarmEditDlg::DestroyPages()
{
    auto destroy = [](CDialogEx*& dlg)
    {
        if (dlg)
        {
            if (dlg->GetSafeHwnd())
                dlg->DestroyWindow();
            delete dlg;
            dlg = nullptr;
        }
    };
    destroy(m_oncePage);
    destroy(m_dailyPage);
    destroy(m_weeklyPage);
    destroy(m_monthlyPage);
}

void CAlarmEditDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_EDIT_NAME, m_editName);
    DDX_Control(pDX, IDC_EDIT_TIME, m_editTime);
    DDX_Control(pDX, IDC_TAB_MODE, m_tabMode);
    DDX_Control(pDX, IDC_EDIT_NOTES, m_editNotes);
}

BEGIN_MESSAGE_MAP(CAlarmEditDlg, CDialogEx)
    ON_BN_CLICKED(IDOK, &CAlarmEditDlg::OnBnClickedOk)
    ON_NOTIFY(TCN_SELCHANGE, IDC_TAB_MODE, &CAlarmEditDlg::OnTcnSelchangeMode)
END_MESSAGE_MAP()

void CAlarmEditDlg::ShowActivePage(int modeSel)
{
    CDialogEx* pages[] = { m_oncePage, m_dailyPage, m_weeklyPage, m_monthlyPage };
    for (int i = 0; i < 4; ++i)
    {
        if (pages[i] && pages[i]->GetSafeHwnd())
            pages[i]->ShowWindow(i == modeSel ? SW_SHOW : SW_HIDE);
    }
    m_activePage = modeSel;
}

void CAlarmEditDlg::SyncModeVisibility(int modeSel)
{
    ShowActivePage(modeSel);
}

void CAlarmEditDlg::RequestPreviewRefresh()
{
    UpdatePreview();
}

BOOL CAlarmEditDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    SetWindowText(m_isEdit ? L"Edit Alarm" : L"Add Alarm");
    m_editName.SetWindowText(CA2W(m_alarm.Name));
    m_editNotes.SetWindowText(CA2W(m_alarm.Comment));
    m_editTime.SetReadOnly(TRUE);

    m_tabMode.DeleteAllItems();
    TCITEM item = {};
    item.mask = TCIF_TEXT;
    item.pszText = const_cast<LPWSTR>(L"Once");
    m_tabMode.InsertItem(0, &item);
    item.pszText = const_cast<LPWSTR>(L"Daily");
    m_tabMode.InsertItem(1, &item);
    item.pszText = const_cast<LPWSTR>(L"Weekly");
    m_tabMode.InsertItem(2, &item);
    item.pszText = const_cast<LPWSTR>(L"Monthly");
    m_tabMode.InsertItem(3, &item);

    CRect tabRect;
    m_tabMode.GetWindowRect(&tabRect);
    ScreenToClient(&tabRect);
    CRect pageRect;
    m_tabMode.GetClientRect(&pageRect);
    m_tabMode.AdjustRect(FALSE, &pageRect);
    pageRect.OffsetRect(tabRect.TopLeft());

    m_oncePage = new CAlarmEditPageDlg(IDD_ALARM_EDIT_ONCE_PAGE, this);
    m_dailyPage = new CAlarmEditPageDlg(IDD_ALARM_EDIT_DAILY_PAGE, this);
    m_weeklyPage = new CAlarmEditPageDlg(IDD_ALARM_EDIT_WEEKLY_PAGE, this);
    m_monthlyPage = new CAlarmEditPageDlg(IDD_ALARM_EDIT_MONTHLY_PAGE, this);

    m_oncePage->Create(IDD_ALARM_EDIT_ONCE_PAGE, this);
    m_dailyPage->Create(IDD_ALARM_EDIT_DAILY_PAGE, this);
    m_weeklyPage->Create(IDD_ALARM_EDIT_WEEKLY_PAGE, this);
    m_monthlyPage->Create(IDD_ALARM_EDIT_MONTHLY_PAGE, this);

    CDialogEx* pages[] = { m_oncePage, m_dailyPage, m_weeklyPage, m_monthlyPage };
    for (auto* page : pages)
    {
        if (!page || !page->GetSafeHwnd())
            continue;
        page->SetParent(this);
        page->MoveWindow(pageRect);
        page->ShowWindow(SW_HIDE);
    }

    SetSpinRange(m_oncePage, IDC_ONCE_HOUR_SPIN, 0, 23, IDC_ONCE_HOUR);
    SetSpinRange(m_oncePage, IDC_ONCE_MINUTE_SPIN, 0, 59, IDC_ONCE_MINUTE);
    SetSpinRange(m_dailyPage, IDC_ONCE_HOUR_SPIN, 0, 23, IDC_ONCE_HOUR);
    SetSpinRange(m_dailyPage, IDC_ONCE_MINUTE_SPIN, 0, 59, IDC_ONCE_MINUTE);
    SetSpinRange(m_weeklyPage, IDC_WEEKLY_HOUR_SPIN, 0, 23, IDC_WEEKLY_HOUR);
    SetSpinRange(m_weeklyPage, IDC_WEEKLY_MINUTE_SPIN, 0, 59, IDC_WEEKLY_MINUTE);
    SetSpinRange(m_monthlyPage, IDC_MONTHLY_HOUR_SPIN, 0, 23, IDC_MONTHLY_HOUR);
    SetSpinRange(m_monthlyPage, IDC_MONTHLY_MINUTE_SPIN, 0, 59, IDC_MONTHLY_MINUTE);

    PopulateWeeklyList(m_weeklyPage, IDC_WEEKLY_LIST);
    PopulateMonthlyList(m_monthlyPage, IDC_MONTHLY_LIST);

    std::time_t now = GetCurrentDateTimeOnly();
    SYSTEMTIME current = TimeToSystemTime(now);
    CString alarmText(CA2W(m_alarm.SetTime));

    SYSTEMTIME onceDate = current;
    int onceHour = current.wHour;
    int onceMinute = current.wMinute;
    int dailyHour = current.wHour;
    int dailyMinute = current.wMinute;
    int weeklyHour = current.wHour;
    int weeklyMinute = current.wMinute;
    int monthlyHour = current.wHour;
    int monthlyMinute = current.wMinute;

    std::vector<CString> weeklyTokens;
    std::vector<int> monthlyDays;

    switch (m_alarm.Mode)
    {
    case ALARM_ONCE:
    {
        int onceYear = 0, onceMonth = 0, onceDay = 0;
        if (ParseFullDateTime(alarmText, onceYear, onceMonth, onceDay, onceHour, onceMinute))
        {
            onceDate.wYear = static_cast<WORD>(onceYear);
            onceDate.wMonth = static_cast<WORD>(onceMonth);
            onceDate.wDay = static_cast<WORD>(onceDay);
        }
        break;
    }
    case ALARM_DAILY:
        ParseTimeHM(alarmText, dailyHour, dailyMinute);
        break;
    case ALARM_WEEKLY:
        weeklyTokens = ParseWeeklyTokens(alarmText);
        {
            CStringA narrow(alarmText);
            std::istringstream iss(narrow.GetString());
            std::string token;
            while (iss >> token)
            {
                if (token.find(':') != std::string::npos && ParseTimeHM(CString(token.c_str()), weeklyHour, weeklyMinute))
                    break;
            }
        }
        break;
    case ALARM_MONTHLY:
        monthlyDays = ParseMonthlyDays(alarmText);
        {
            CStringA narrow(alarmText);
            std::istringstream iss(narrow.GetString());
            std::string token;
            while (iss >> token)
            {
                if (token.find(':') != std::string::npos && ParseTimeHM(CString(token.c_str()), monthlyHour, monthlyMinute))
                    break;
            }
        }
        break;
    default:
        break;
    }

    WriteDateTime(m_oncePage, IDC_DYNAMIC_DATE, onceDate);
    WriteNumber(m_oncePage, IDC_ONCE_HOUR, onceHour);
    WriteNumber(m_oncePage, IDC_ONCE_MINUTE, onceMinute);
    WriteNumber(m_dailyPage, IDC_ONCE_HOUR, dailyHour);
    WriteNumber(m_dailyPage, IDC_ONCE_MINUTE, dailyMinute);
    WriteNumber(m_weeklyPage, IDC_WEEKLY_HOUR, weeklyHour);
    WriteNumber(m_weeklyPage, IDC_WEEKLY_MINUTE, weeklyMinute);
    WriteNumber(m_monthlyPage, IDC_MONTHLY_HOUR, monthlyHour);
    WriteNumber(m_monthlyPage, IDC_MONTHLY_MINUTE, monthlyMinute);

    auto selectWeekday = [this](const CString& token)
    {
        if (!m_weeklyPage || !m_weeklyPage->GetSafeHwnd())
            return;
        for (int i = 0; i < 7; ++i)
        {
            if (token == kWeekdayText[i])
                ListView_SetCheckState(GetListHwnd(m_weeklyPage, IDC_WEEKLY_LIST), i, TRUE);
        }
    };
    for (const auto& token : weeklyTokens)
        selectWeekday(token);

    if (m_monthlyPage && m_monthlyPage->GetSafeHwnd())
    {
        for (int day : monthlyDays)
        {
            if (day >= 1 && day <= 31)
                ListView_SetCheckState(GetListHwnd(m_monthlyPage, IDC_MONTHLY_LIST), day - 1, TRUE);
        }
    }

    int modeIndex = m_alarm.Mode;
    if (modeIndex < 0)
        modeIndex = 0;
    if (modeIndex > ALARM_MONTHLY)
        modeIndex = ALARM_MONTHLY;
    m_tabMode.SetCurSel(modeIndex);

    m_controlsReady = true;
    ShowActivePage(modeIndex);
    UpdatePreview();
    return TRUE;
}

void CAlarmEditDlg::OnTcnSelchangeMode(NMHDR* /*pNMHDR*/, LRESULT* pResult)
{
    int modeSel = m_tabMode.GetCurSel();
    if (modeSel < 0)
        modeSel = ALARM_ONCE;
    ShowActivePage(modeSel);
    UpdatePreview();
    *pResult = 0;
}

void CAlarmEditDlg::UpdatePreview()
{
    if (!m_controlsReady)
        return;

    int modeSel = m_tabMode.GetCurSel();
    CString preview;

    if (modeSel == ALARM_ONCE && m_oncePage)
    {
        SYSTEMTIME dateSt = {};
        if (ReadDateTime(m_oncePage, IDC_DYNAMIC_DATE, dateSt))
        {
            int hour = 0, minute = 0;
            if (ReadNumber(m_oncePage, IDC_ONCE_HOUR, 0, 23, hour) && ReadNumber(m_oncePage, IDC_ONCE_MINUTE, 0, 59, minute))
            {
                SYSTEMTIME timeSt = {};
                timeSt.wHour = static_cast<WORD>(hour);
                timeSt.wMinute = static_cast<WORD>(minute);
                preview = FormatDateTimeString(dateSt, timeSt);
            }
        }
    }
    else if (modeSel == ALARM_DAILY && m_dailyPage)
    {
        int hour = 0, minute = 0;
        if (ReadNumber(m_dailyPage, IDC_ONCE_HOUR, 0, 23, hour) && ReadNumber(m_dailyPage, IDC_ONCE_MINUTE, 0, 59, minute))
            preview = FormatTimeOnlyString(hour, minute);
    }
    else if (modeSel == ALARM_WEEKLY && m_weeklyPage)
    {
        preview = BuildWeeklyText(m_weeklyPage, IDC_WEEKLY_LIST, IDC_WEEKLY_HOUR, IDC_WEEKLY_MINUTE);
    }
    else if (modeSel == ALARM_MONTHLY && m_monthlyPage)
    {
        preview = BuildMonthlyText(m_monthlyPage, IDC_MONTHLY_LIST, IDC_MONTHLY_HOUR, IDC_MONTHLY_MINUTE);
    }

    m_editTime.SetWindowText(preview);
}

bool CAlarmEditDlg::ValidateAndApply()
{
    CString name, notes;
    m_editName.GetWindowText(name);
    m_editNotes.GetWindowText(notes);

    if (name.IsEmpty())
    {
        AfxMessageBox(L"Please enter a name.", MB_OK | MB_ICONWARNING);
        return false;
    }

    int modeSel = m_tabMode.GetCurSel();
    if (modeSel < 0)
        modeSel = ALARM_ONCE;

    CString timeText;
    bool oncePassed = false;
    if (modeSel == ALARM_ONCE && m_oncePage)
    {
        SYSTEMTIME dateSt = {};
        int hour = 0, minute = 0;
        if (!ReadDateTime(m_oncePage, IDC_DYNAMIC_DATE, dateSt) ||
            !ReadNumber(m_oncePage, IDC_ONCE_HOUR, 0, 23, hour) ||
            !ReadNumber(m_oncePage, IDC_ONCE_MINUTE, 0, 59, minute))
        {
            AfxMessageBox(L"Please select a valid date and time.", MB_OK | MB_ICONWARNING);
            return false;
        }

        SYSTEMTIME timeSt = {};
        timeSt.wHour = static_cast<WORD>(hour);
        timeSt.wMinute = static_cast<WORD>(minute);
        timeText = FormatDateTimeString(dateSt, timeSt);
        if (MakeTime(dateSt.wYear, dateSt.wMonth, dateSt.wDay, hour, minute) <= TimeManager::GetCurrentTime())
        {
            oncePassed = true;
        }
    }
    else if (modeSel == ALARM_DAILY && m_dailyPage)
    {
        int hour = 0, minute = 0;
        if (!ReadNumber(m_dailyPage, IDC_ONCE_HOUR, 0, 23, hour) ||
            !ReadNumber(m_dailyPage, IDC_ONCE_MINUTE, 0, 59, minute))
        {
            AfxMessageBox(L"Please select a valid time.", MB_OK | MB_ICONWARNING);
            return false;
        }
        timeText = FormatTimeOnlyString(hour, minute);
    }
    else if (modeSel == ALARM_WEEKLY && m_weeklyPage)
    {
        timeText = BuildWeeklyText(m_weeklyPage, IDC_WEEKLY_LIST, IDC_WEEKLY_HOUR, IDC_WEEKLY_MINUTE);
        if (timeText.IsEmpty())
        {
            AfxMessageBox(L"Please choose at least one weekday and a valid time.", MB_OK | MB_ICONWARNING);
            return false;
        }
    }
    else if (modeSel == ALARM_MONTHLY && m_monthlyPage)
    {
        timeText = BuildMonthlyText(m_monthlyPage, IDC_MONTHLY_LIST, IDC_MONTHLY_HOUR, IDC_MONTHLY_MINUTE);
        if (timeText.IsEmpty())
        {
            AfxMessageBox(L"Please choose at least one day and a valid time.", MB_OK | MB_ICONWARNING);
            return false;
        }
    }
    else
    {
        AfxMessageBox(L"Unknown alarm mode.", MB_OK | MB_ICONWARNING);
        return false;
    }

    CW2A nameA(name);
    strncpy_s(m_alarm.Name, nameA, _TRUNCATE);
    CW2A notesA(notes);
    strncpy_s(m_alarm.Comment, notesA, _TRUNCATE);
    CW2A timeA(timeText);
    strncpy_s(m_alarm.SetTime, timeA, _TRUNCATE);
    m_alarm.Mode = modeSel;

    if (!m_isEdit)
    {
        if (m_alarm.Mode == ALARM_ONCE)
        {
            int year = 0, month = 0, day = 0, hour = 0, minute = 0;
            if (ParseFullDateTime(timeText, year, month, day, hour, minute) &&
                MakeTime(year, month, day, hour, minute) <= TimeManager::GetCurrentTime())
            {
                m_alarm.State = ALARM_DISABLE;
            }
            else
            {
                m_alarm.State = ALARM_ENABLE;
            }
        }
        else
        {
            m_alarm.State = ALARM_ENABLE;
        }
    }
    else if (m_alarm.Mode == ALARM_ONCE && m_alarm.State == ALARM_ENABLE)
    {
        int year = 0, month = 0, day = 0, hour = 0, minute = 0;
        if (ParseFullDateTime(timeText, year, month, day, hour, minute) &&
            MakeTime(year, month, day, hour, minute) <= TimeManager::GetCurrentTime())
        {
            m_alarm.State = ALARM_DISABLE;
        }
    }

    if (oncePassed && m_alarm.Mode == ALARM_ONCE && m_alarm.State == ALARM_DISABLE)
    {
        AfxMessageBox(L"This once alarm has already passed. It will be saved as disabled.", MB_OK | MB_ICONWARNING);
    }

    return true;
}

void CAlarmEditDlg::OnBnClickedOk()
{
    if (!ValidateAndApply())
        return;
    CDialogEx::OnOK();
}
