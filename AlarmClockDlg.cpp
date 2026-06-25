// AlarmClockDlg.cpp: implementation file
//

#include "pch.h"
#include "framework.h"
#include "AlarmClock.h"
#include "AlarmClockDlg.h"
#include "AlarmEditDlg.h"
#include "AlarmReminderDlg.h"
#include "include/AutoStartManager.h"
#include "include/ConfigManager.h"
#include "TimeSettingsDlg.h"
#include "include/TimeManager.h"
#include "afxdialogex.h"
#include <atlconv.h>
#include <ctime>
#include <algorithm>
#include <vector>
#include <string>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

static CString FormatCurrentTimeOnly()  //格式化当前时间，只显示：HH：mm：ss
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

static CString FormatCurrentDateOnly()   //格式化当前日期和星期，只显示：YYYY年MM月DD日 星期X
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

static std::string ToUtf8String(const CString& text)
{
    CT2A utf8(text);
    return std::string(utf8);
}

static CString ToDisplayCString(const std::string& text)
{
    return CString(CA2W(text.c_str()));
}

static const std::wstring& GetAutoStartAppName()
{
    static const std::wstring appName = L"AlarmClock";
    return appName;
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

CAlarmClockDlg::CAlarmClockDlg(CWnd* pParent /*=nullptr*/)  //主窗口构造函数
    : CDialogEx(IDD_ALARMCLOCK_DIALOG, pParent)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CAlarmClockDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_STATIC_TIME_DISPLAY, m_timeDisplay);  //时间显示
    DDX_Control(pDX, IDC_STATIC_DATE_DISPLAY, m_dateDisplay);  //日期显示
    DDX_Control(pDX, IDC_EDIT_SEARCH, m_searchEdit);           //搜索输入框
    DDX_Control(pDX, IDC_BUTTON_SEARCH, m_searchButton);       //搜索按钮
    DDX_Control(pDX, IDC_BUTTON_EXPORT, m_exportButton);       //导出按钮
    DDX_Control(pDX, IDC_CHECK_AUTOSTART, m_checkAutoStart);   //开机自启复选框
    DDX_Control(pDX, IDC_BUTTON_SORT, m_sortButton);           //排序按钮
    DDX_Control(pDX, IDC_BUTTON_REMINDER, m_reminderButton);   //提醒按钮
    DDX_Control(pDX, IDC_ALARM_LIST, m_alarmList);             //闹钟列表
}

BEGIN_MESSAGE_MAP(CAlarmClockDlg, CDialogEx)
    ON_WM_SYSCOMMAND()
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_WM_TIMER()       //定时器，每秒刷新时间显示和扫描闹钟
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

// 功能: 主窗口初始化入口。
// 负责搭建列表控件、加载闹钟和配置、初始化调度器与提醒窗口。
// 这里完成后，程序会进入每秒一次的时间刷新和闹钟扫描流程。
BOOL CAlarmClockDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();  //先让父类 CDialogEx 完成默认的对话框初始化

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

    // 功能：初始化主界面的闹钟列表列结构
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

    // 功能：加载本地闹钟数据，首次运行时创建一个默认闹钟
    m_alarmService.LoadAlarmsOrCreateDefault();

    // 功能：恢复配置并计算所有闹钟的下一次触发时间
    LoadAppConfig();
    m_alarmService.RecalculateAll();

    // 功能：准备提醒窗口并启动每秒刷新/扫描定时器
    EnsureReminderWindow();  //创建提醒窗口，默认隐藏
    RefreshAlarmList();      
    UpdateTimeDisplay();
    m_checkAutoStart.SetCheck(IsAutoStartEnabled() ? BST_CHECKED : BST_UNCHECKED);
    m_timerId = SetTimer(1, 1000, nullptr);
    return TRUE;
}

void CAlarmClockDlg::OnSysCommand(UINT nID, LPARAM lParam)
{    //处理系统菜单命令，主要是响应“关于”菜单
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
{   //窗口绘制函数，处理最小化时的图标显示，其他情况交给父类处理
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
{   // 当用户拖动最小化窗口时系统调用此函数取得光标
    return static_cast<HCURSOR>(m_hIcon);
}

// 功能: 主窗口定时器回调。
// 每秒刷新时间显示，并调用 AlarmScheduler 扫描已到点闹钟。
// 扫描到的新提醒会进入待提醒队列，再由提醒窗口统一展示。
void CAlarmClockDlg::OnTimer(UINT_PTR nIDEvent)
{
    if (nIDEvent == m_timerId) //确保是我们设置的定时器触发
    {
        // 功能：每秒刷新显示时间，并扫描是否有闹钟到点
        UpdateTimeDisplay();
        if (m_isAlarmScanPaused)
        {   //功能：如果扫描被暂停，直接返回，不扫描闹钟，只刷新时间显示
            CDialogEx::OnTimer(nIDEvent);
            return;
        }
        if (m_alarmService.ScanAlarms())
        {
            // 功能：把调度器检测到的触发闹钟加入待提醒队列
            const auto triggered = m_alarmService.GetTriggeredAlarms();
            bool added = false;
            for (const auto& info : triggered)
            {  //功能：把触发的闹钟加入待提醒队列，如果已经存在则不重复加入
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
    // 功能：窗口关闭时释放资源并保存当前闹钟/配置
    if (m_timerId != 0)
        KillTimer(m_timerId);

    if (m_timeFontLarge.GetSafeHandle() != nullptr)
        m_timeFontLarge.DeleteObject();
    if (m_timeFontSmall.GetSafeHandle() != nullptr)
        m_timeFontSmall.DeleteObject();

    if (m_reminderDlg.GetSafeHwnd() != nullptr)
        m_reminderDlg.DestroyWindow();

    m_alarmService.SaveAlarms();
    SaveAppConfig();
    CDialogEx::OnDestroy();
}

// 功能: 刷新主界面的闹钟列表。
// 该函数只负责把 AlarmManager 中的数据映射到界面，不直接修改闹钟业务状态。
// 搜索、排序、增删改之后都会调用它来同步显示。
void CAlarmClockDlg::RefreshAlarmList()  //刷新主界面闹钟列表
{
    // 功能：根据当前搜索条件重建主界面闹钟列表
    m_alarmList.DeleteAllItems();
    std::vector<AlarmListItemView> displayItems = m_alarmService.BuildAlarmListItems(ToUtf8String(m_searchText));

    int idx = 0;
    for (const auto& itemView : displayItems)
    {
        CString seqStr;
        seqStr.Format(L"%d", itemView.DisplayNo);
        int item = m_alarmList.InsertItem(idx, seqStr);
        m_alarmList.SetItemText(item, 1, ToDisplayCString(itemView.Name));
        m_alarmList.SetItemText(item, 2, ToDisplayCString(itemView.SetTime));
        m_alarmList.SetItemText(item, 3, ToDisplayCString(itemView.NextTriggerText));
        m_alarmList.SetItemText(item, 4, ToDisplayCString(itemView.ModeText));
        m_alarmList.SetItemText(item, 5, ToDisplayCString(itemView.StateText));
		m_alarmList.SetItemData(item, itemView.AlarmId);  //把这一行和闹钟ID绑定
        ++idx;
    }

    RefreshPendingReminderDisplayNos(); //刷新待提醒项的显示序号，确保提醒窗口显示的序号与主界面一致
}

bool CAlarmClockDlg::CollectSelectedAlarmIds(std::vector<int>& ids) const
{  // 功能：收集主界面列表中被选中的闹钟ID，返回是否有选中项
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

bool CAlarmClockDlg::EditAlarmById(int alarmId) //根据闹钟ID打开编辑窗口
{
    // 功能：打开编辑窗口，保存修改后重新计算触发时间
    Alarm* alarm = m_alarmService.GetAlarm(alarmId);
    if (alarm == nullptr)
        return false;

    CAlarmEditDlg dlg(*alarm, true, this);
    if (dlg.DoModal() != IDOK)
        return false;

    m_alarmService.SaveEditedAlarmAndRefresh();
    RefreshAlarmList();
    return true;
}

int CAlarmClockDlg::GetAlarmDisplayNo(int alarmId) const
{  // 功能：根据闹钟ID获取显示序号
    for (int i = 0; i < m_alarmList.GetItemCount(); ++i)
    {
        if (static_cast<int>(m_alarmList.GetItemData(i)) == alarmId)
            return i + 1;
    }
    return alarmId;
}

void CAlarmClockDlg::RefreshPendingReminderDisplayNos()
{  // 功能：刷新待提醒项的显示序号
    bool changed = false;
    for (const auto& reminder : m_alarmService.GetPendingReminders())
    {
        int displayNo = GetAlarmDisplayNo(reminder.AlarmId);
        if (m_alarmService.UpdateReminderDisplayNo(reminder.AlarmId, displayNo))
            changed = true;
    }

    if (changed && m_reminderDlg.GetSafeHwnd() != nullptr)
        m_reminderDlg.SetReminderItems(m_alarmService.GetPendingReminders(), false);
}

void CAlarmClockDlg::SyncReminderWindowItems(bool hideWhenEmpty)
{
    if (m_reminderDlg.GetSafeHwnd() == nullptr)
        return;

    m_reminderDlg.SetReminderItems(m_alarmService.GetPendingReminders(), false);
    if (hideWhenEmpty && !m_alarmService.HasPendingReminders())
        m_reminderDlg.HideReminderWindow();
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

    const AlarmOperationResult result = m_alarmService.DeleteAlarmsAndRefresh(ids);
    if (!result.Success)
        return false;

    if (result.PendingRemindersChanged)
        SyncReminderWindowItems(true);

    RefreshAlarmList();
    return true;
}

void CAlarmClockDlg::UpdateTimeDisplay() //更新时间和日期显示
{
    m_timeDisplay.SetWindowText(FormatCurrentTimeOnly());
    m_dateDisplay.SetWindowText(FormatCurrentDateOnly());
}

void CAlarmClockDlg::EnsureReminderWindow()
{
    // 功能：创建可复用的无模式提醒窗口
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

bool CAlarmClockDlg::EnqueueTriggeredAlarm(const TriggeredAlarmInfo& info)
{   //把检测到的触发的闹钟加入待提醒队列
    // 功能：避免重复加入同一个闹钟的提醒项
    return m_alarmService.EnqueueTriggeredAlarm(info, GetAlarmDisplayNo(info.AlarmId));
}

// 功能: 显示或更新提醒窗口。
// 自动触发时会按提醒规则重置倒计时；手动打开时保留当前倒计时状态。
// 如果没有待提醒项，则隐藏提醒窗口。
void CAlarmClockDlg::ShowNextPendingReminder(bool manual) //显示或更新提醒窗口，manual表示是否是手动打开
{
    // 功能：显示当前待处理提醒，手动打开时不重置倒计时
    if (!m_alarmService.HasPendingReminders())
    {
        if (m_reminderDlg.IsReminderVisible())
            m_reminderDlg.HideReminderWindow();
        return;
    }

    EnsureReminderWindow();
    if (m_reminderDlg.GetSafeHwnd() == nullptr)
        return;

    m_reminderDlg.SetReminderItems(m_alarmService.GetPendingReminders(), !manual);
    if (manual || !m_reminderDlg.IsReminderVisible())
        m_reminderDlg.ShowReminderWindow();
}

// 功能: 处理用户在提醒窗口中选择的确认或延迟操作。
// 它会把操作转发给调度器更新闹钟状态，然后从待提醒队列移除已处理项。
// 操作完成后立即保存 alarms.dat，并刷新主列表和提醒窗口。
void CAlarmClockDlg::ProcessReminderAction(const std::vector<int>& ids, ReminderAction action)
{
    // 功能：处理用户确认或延迟选中的提醒
    if (ids.empty() || !m_alarmService.HasPendingReminders())
        return;

    const AlarmOperationResult result = m_alarmService.ProcessReminderAction(ids, action);
    if (!result.Success)
        return;

    RefreshAlarmList();
    SyncReminderWindowItems(true);
    if (m_alarmService.HasPendingReminders() && m_reminderDlg.IsReminderVisible())
        m_reminderDlg.ShowReminderWindow();
}

// 功能: 处理提醒窗口倒计时结束后的自动动作。
// 前两次自动进入延迟，达到延迟次数上限后自动确认。
// 这是提醒窗口无人操作时保持调度继续前进的兜底流程。
void CAlarmClockDlg::ProcessAutoReminderAction()
{
    // 功能：提醒倒计时结束后自动延迟，最后一次自动确认
    if (!m_alarmService.HasPendingReminders())
        return;

    const AlarmOperationResult result = m_alarmService.ProcessAutoReminderAction();
    if (!result.Success)
        return;

    RefreshAlarmList();
    SyncReminderWindowItems(false);
    m_reminderDlg.HideReminderWindow();
}

void CAlarmClockDlg::ToggleAlarmState(int alarmId)
{
    const AlarmOperationResult result = m_alarmService.ToggleAlarmStateAndRefresh(alarmId);
    if (!result.Message.empty())
    {
        AfxMessageBox(ToDisplayCString(result.Message), MB_OK | MB_ICONWARNING);
        return;
    }

    if (!result.Success)
        return;

    if (result.PendingRemindersChanged)
        SyncReminderWindowItems(true);

    RefreshAlarmList();
}

bool CAlarmClockDlg::IsAutoStartEnabled() const
{  // 功能：判断是否开机自动启动
    return AutoStartManager::IsEnabled(GetAutoStartAppName());
}

bool CAlarmClockDlg::SetAutoStartEnabled(bool enable)
{
    return AutoStartManager::SetEnabled(GetAutoStartAppName(), enable);
}

bool CAlarmClockDlg::LoadAppConfig()
{
    // 功能：从本地配置恢复虚拟时间偏移和开机启动状态
    Config config;
    if (!ConfigManager::LoadConfig(config))
    {
        m_checkAutoStart.SetCheck(IsAutoStartEnabled() ? BST_CHECKED : BST_UNCHECKED);
        return false;
    }

    ApplyAppConfig(config);
    return true;
}

void CAlarmClockDlg::ApplyAppConfig(const Config& config)
{   // 功能：应用配置到程序状态
    ConfigManager::ApplyTimeConfig(config);

    if (SetAutoStartEnabled(config.AutoStart != 0))
        m_checkAutoStart.SetCheck(config.AutoStart != 0 ? BST_CHECKED : BST_UNCHECKED);
    else
        m_checkAutoStart.SetCheck(IsAutoStartEnabled() ? BST_CHECKED : BST_UNCHECKED);
}

bool CAlarmClockDlg::SaveAppConfig() const
{
    // 功能：保存虚拟时间偏移和开机启动设置
    Config config = ConfigManager::BuildConfig((m_checkAutoStart.GetCheck() == BST_CHECKED) ? 1 : 0);
    return ConfigManager::SaveConfig(config);
}

// 功能: 打开虚拟时间设置窗口。
// 虚拟时间变化后会清空当前待提醒项，并重新计算全部闹钟的未来触发点。
// 这样可以避免调整时间时补响已经跨过去的历史闹钟。
void CAlarmClockDlg::OnTimeDisplayClicked()
{
    // 功能：打开虚拟时间设置，变更后清空提醒并重新计算闹钟
    CTimeSettingsDlg dlg(this);
    m_isAlarmScanPaused = true;
    dlg.DoModal();
    m_isAlarmScanPaused = false;
    UpdateTimeDisplay();
    if (dlg.WasTimeChanged())
    {
        m_alarmService.ClearPendingRemindersAndRecalculate();
        SyncReminderWindowItems(true);
        RefreshAlarmList();
        SaveAppConfig();
    }
}

LRESULT CAlarmClockDlg::OnReminderAction(WPARAM wParam, LPARAM lParam)
{  // 功能：处理提醒动作
    ReminderAction action = static_cast<ReminderAction>(wParam);
    (void)lParam;
    if (action == REMINDER_ACTION_AUTO)
        ProcessAutoReminderAction();
    else
        ProcessReminderAction(m_reminderDlg.GetActionAlarmIds(), action);
    return 0;
}

void CAlarmClockDlg::OnBnClickedButtonReminder()
{  //提醒按钮点击事件
    if (!m_alarmService.HasPendingReminders())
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
    // 功能：导出当前列表中可见的闹钟数据
    CString filter = L"Text File(*.txt)|*.txt|CSV File(*.csv)|*.csv|All Files(*.*)|*.*||";
    CFileDialog dlg(FALSE, L"txt", L"alarms.txt", OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, filter, this);
    dlg.m_ofn.nFilterIndex = 1;
    if (dlg.DoModal() != IDOK)
        return;

    CString path = dlg.GetPathName();
    CT2A pathA(path);
    std::vector<Alarm> exportAlarms = m_alarmService.GetFilteredAlarms(ToUtf8String(m_searchText));

    if (!m_alarmService.ExportAlarms(pathA.m_psz, exportAlarms))
    {
        AfxMessageBox(L"Export failed.", MB_OK | MB_ICONERROR);
        return;
    }

    AfxMessageBox(L"Export succeeded.", MB_OK | MB_ICONINFORMATION);
}

void CAlarmClockDlg::OnBnClickedButtonSort()
{
    m_alarmService.SortAlarmsAndSave();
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
    // 功能：新增闹钟并刷新列表
    Alarm alarm;
    alarm.ID = m_alarmService.GetNextAlarmId();
    alarm.State = ALARM_ENABLE;
    CAlarmEditDlg dlg(alarm, false, this);
    if (dlg.DoModal() == IDOK)
    {
        m_alarmService.AddAlarmAndRefresh(alarm);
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


