#include "pch.h"
#include "framework.h"
#include "AlarmClock.h"
#include "AlarmEditDlg.h"
#include "include/AlarmService.h"
#include <afxdtctl.h>
#include <atlconv.h>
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

    AlarmEditViewModel model = AlarmService::BuildAlarmEditViewModel(m_alarm);
    SYSTEMTIME onceDate = {};
    onceDate.wYear = static_cast<WORD>(model.Once.Year);
    onceDate.wMonth = static_cast<WORD>(model.Once.Month);
    onceDate.wDay = static_cast<WORD>(model.Once.Day);

    WriteDateTime(m_oncePage, IDC_DYNAMIC_DATE, onceDate);
    WriteNumber(m_oncePage, IDC_ONCE_HOUR, model.Once.Hour);
    WriteNumber(m_oncePage, IDC_ONCE_MINUTE, model.Once.Minute);
    WriteNumber(m_dailyPage, IDC_ONCE_HOUR, model.Daily.Hour);
    WriteNumber(m_dailyPage, IDC_ONCE_MINUTE, model.Daily.Minute);
    WriteNumber(m_weeklyPage, IDC_WEEKLY_HOUR, model.Weekly.Hour);
    WriteNumber(m_weeklyPage, IDC_WEEKLY_MINUTE, model.Weekly.Minute);
    WriteNumber(m_monthlyPage, IDC_MONTHLY_HOUR, model.Monthly.Hour);
    WriteNumber(m_monthlyPage, IDC_MONTHLY_MINUTE, model.Monthly.Minute);

    if (m_weeklyPage && m_weeklyPage->GetSafeHwnd())
    {
        for (int index : model.Weekly.Weekdays)
        {
            if (index >= 0 && index < 7)
                ListView_SetCheckState(GetListHwnd(m_weeklyPage, IDC_WEEKLY_LIST), index, TRUE);
        }
    }

    if (m_monthlyPage && m_monthlyPage->GetSafeHwnd())
    {
        for (int day : model.Monthly.Days)
        {
            if (day >= 1 && day <= 31)
                ListView_SetCheckState(GetListHwnd(m_monthlyPage, IDC_MONTHLY_LIST), day - 1, TRUE);
        }
    }

    int modeIndex = model.Mode;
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
    AlarmEditInput input;
    input.Mode = modeSel;
    bool hasInput = false;

    if (modeSel == ALARM_ONCE && m_oncePage)
    {
        SYSTEMTIME dateSt = {};
        if (ReadDateTime(m_oncePage, IDC_DYNAMIC_DATE, dateSt))
        {
            int hour = 0, minute = 0;
            if (ReadNumber(m_oncePage, IDC_ONCE_HOUR, 0, 23, hour) && ReadNumber(m_oncePage, IDC_ONCE_MINUTE, 0, 59, minute))
            {
                input.Once.Year = dateSt.wYear;
                input.Once.Month = dateSt.wMonth;
                input.Once.Day = dateSt.wDay;
                input.Once.Hour = hour;
                input.Once.Minute = minute;
                hasInput = true;
            }
        }
    }
    else if (modeSel == ALARM_DAILY && m_dailyPage)
    {
        int hour = 0, minute = 0;
        if (ReadNumber(m_dailyPage, IDC_ONCE_HOUR, 0, 23, hour) && ReadNumber(m_dailyPage, IDC_ONCE_MINUTE, 0, 59, minute))
        {
            input.Daily.Hour = hour;
            input.Daily.Minute = minute;
            hasInput = true;
        }
    }
    else if (modeSel == ALARM_WEEKLY && m_weeklyPage)
    {
        std::vector<int> selected;
        int hour = 0, minute = 0;
        if (GetCheckedItems(m_weeklyPage, IDC_WEEKLY_LIST, selected) &&
            ReadNumber(m_weeklyPage, IDC_WEEKLY_HOUR, 0, 23, hour) &&
            ReadNumber(m_weeklyPage, IDC_WEEKLY_MINUTE, 0, 59, minute))
        {
            input.Weekly.Weekdays = selected;
            input.Weekly.Hour = hour;
            input.Weekly.Minute = minute;
            hasInput = true;
        }
    }
    else if (modeSel == ALARM_MONTHLY && m_monthlyPage)
    {
        std::vector<int> selected;
        int hour = 0, minute = 0;
        if (GetCheckedItems(m_monthlyPage, IDC_MONTHLY_LIST, selected) &&
            ReadNumber(m_monthlyPage, IDC_MONTHLY_HOUR, 0, 23, hour) &&
            ReadNumber(m_monthlyPage, IDC_MONTHLY_MINUTE, 0, 59, minute))
        {
            for (int index : selected)
                input.Monthly.Days.push_back(index + 1);
            input.Monthly.Hour = hour;
            input.Monthly.Minute = minute;
            hasInput = true;
        }
    }

    CString preview;
    if (hasInput)
        preview = CString(CA2W(AlarmService::BuildAlarmEditPreview(input).c_str()));
    m_editTime.SetWindowText(preview);
}

bool CAlarmEditDlg::ValidateAndApply()
{
    CString name, notes;
    m_editName.GetWindowText(name);
    m_editNotes.GetWindowText(notes);

    int modeSel = m_tabMode.GetCurSel();
    if (modeSel < 0)
        modeSel = ALARM_ONCE;

    AlarmEditInput input;
    input.Name = CW2A(name);
    input.Comment = CW2A(notes);
    input.Mode = modeSel;

    if (modeSel == ALARM_ONCE && m_oncePage)
    {
        SYSTEMTIME dateSt = {};
        int hour = 0, minute = 0;
        if (ReadDateTime(m_oncePage, IDC_DYNAMIC_DATE, dateSt) &&
            ReadNumber(m_oncePage, IDC_ONCE_HOUR, 0, 23, hour) &&
            ReadNumber(m_oncePage, IDC_ONCE_MINUTE, 0, 59, minute))
        {
            input.Once.Year = dateSt.wYear;
            input.Once.Month = dateSt.wMonth;
            input.Once.Day = dateSt.wDay;
            input.Once.Hour = hour;
            input.Once.Minute = minute;
        }
    }
    else if (modeSel == ALARM_DAILY && m_dailyPage)
    {
        int hour = 0, minute = 0;
        if (ReadNumber(m_dailyPage, IDC_ONCE_HOUR, 0, 23, hour) &&
            ReadNumber(m_dailyPage, IDC_ONCE_MINUTE, 0, 59, minute))
        {
            input.Daily.Hour = hour;
            input.Daily.Minute = minute;
        }
    }
    else if (modeSel == ALARM_WEEKLY && m_weeklyPage)
    {
        std::vector<int> selected;
        int hour = 0, minute = 0;
        if (GetCheckedItems(m_weeklyPage, IDC_WEEKLY_LIST, selected) &&
            ReadNumber(m_weeklyPage, IDC_WEEKLY_HOUR, 0, 23, hour) &&
            ReadNumber(m_weeklyPage, IDC_WEEKLY_MINUTE, 0, 59, minute))
        {
            input.Weekly.Weekdays = selected;
            input.Weekly.Hour = hour;
            input.Weekly.Minute = minute;
        }
    }
    else if (modeSel == ALARM_MONTHLY && m_monthlyPage)
    {
        std::vector<int> selected;
        int hour = 0, minute = 0;
        if (GetCheckedItems(m_monthlyPage, IDC_MONTHLY_LIST, selected) &&
            ReadNumber(m_monthlyPage, IDC_MONTHLY_HOUR, 0, 23, hour) &&
            ReadNumber(m_monthlyPage, IDC_MONTHLY_MINUTE, 0, 59, minute))
        {
            for (int index : selected)
                input.Monthly.Days.push_back(index + 1);
            input.Monthly.Hour = hour;
            input.Monthly.Minute = minute;
        }
    }

    AlarmEditBuildResult result = AlarmService::BuildAlarmFromEditInput(input, m_alarm, m_isEdit);
    if (!result.Success)
    {
        AfxMessageBox(CA2W(result.ErrorMessage.c_str()), MB_OK | MB_ICONWARNING);
        return false;
    }

    m_alarm = result.AlarmData;
    if (!result.WarningMessage.empty())
        AfxMessageBox(CA2W(result.WarningMessage.c_str()), MB_OK | MB_ICONWARNING);

    return true;
}

void CAlarmEditDlg::OnBnClickedOk()
{
    if (!ValidateAndApply())
        return;
    CDialogEx::OnOK();
}
