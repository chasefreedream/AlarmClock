# C++ 数字时钟与闹钟管理系统开发设计书 V1.0

---

# 1. 项目概述

## 1.1 项目目标

开发一个基于 Visual Studio 2017 + MFC 的数字时钟与闹钟管理系统。

系统支持：

* 实时时间显示
* 虚拟时间模式
* 最多 512 个闹钟
* 单次/每天/每周/每月闹钟
* 闹钟延迟提醒
* 闹钟搜索
* 当前列表导出
* 开机自启动
* 本地文件存储

系统设计必须满足：

* 前后台分离
* 无数据库
* 低资源占用
* 便于后续 Qt 移植

---

# 2. 系统约束

## 2.1 时间系统约束

系统统一采用 TimeManager 提供时间。

CurrentTime 定义：

CurrentTime = SystemTime + OffsetMinute

支持：

* 系统时间模式
* 虚拟时间模式

调整虚拟时间后：

* 关闭所有提醒窗口
* 重新计算全部闹钟 NextTriggerTime
* 跳过所有历史触发点

---

## 2.2 调度约束

统一由 AlarmScheduler 调度。

触发条件：

CurrentTime >= NextTriggerTime

系统扫描周期：

1 秒

时间精度：

分钟级

08:00:00 ~ 08:00:59

均视为 8:00。

---

## 2.3 数据存储约束

禁止使用：

* MySQL
* SQLServer
* SQLite
* Access

采用本地文件：

alarms.dat

config.dat

---

## 2.4 架构约束

严格前后台分离。

UI 仅负责：

* 显示
* 用户输入

所有业务逻辑必须由 Backend 实现。

---

## 2.5 性能约束

最大闹钟数量：

512

CPU 占用：

<= 5%

内存占用：

<= 50MB

---

# 3. 系统架构

+--------------------------------------------------+
| UI 层（MFC）                                     |
+--------------------------------------------------+

↓

+--------------------------------------------------+
| Backend 业务层                                   |
+--------------------------------------------------+

↓

+--------------------------------------------------+
| Model 数据层                                     |
+--------------------------------------------------+

---

# 4. 模块设计

## 4.1 UI 层

### MainDlg

主窗口。

负责：

* 显示当前时间
* 显示日期
* 显示星期
* 显示闹钟列表
* 添加闹钟
* 编辑闹钟
* 删除闹钟
* 搜索闹钟
* 导出当前列表
* 设置虚拟时间
* 重置时间
* 设置开机自启动

---

### AlarmEditDlg

闹钟编辑窗口。

支持：

* 新增
* 编辑

---

### AlarmSearchDlg

搜索窗口。

支持：

* 名称模糊搜索
* 运行模式筛选

---

### AlarmTriggerDlg

提醒窗口。

支持：

* 自动弹出
* 手动打开

显示：

当前所有已触发闹钟。

支持：

* 单选确认
* 批量确认
* 单选延迟
* 批量延迟

---

## 4.2 Backend 层

### TimeManager

统一时间源。

职责：

* 获取系统时间
* 管理时间偏移量
* 提供 CurrentTime
* 重置虚拟时间

---

### AlarmManager

负责闹钟生命周期管理。

职责：

* 新增
* 编辑
* 删除
* 查询
* 搜索
* 导出
* 保存
* 加载

---

### AlarmScheduler

系统核心调度器。

职责：

* 扫描闹钟
* 判断触发
* 计算 NextTriggerTime
* 延迟处理
* 自动确认
* 自动延迟
* 周期切换
* ONCE 自动关闭

---

### FileManager

负责文件读写。

职责：

* alarms.dat 读取
* alarms.dat 保存
* config.dat 读取
* config.dat 保存
* txt 导出

---

### AutoStartManager

负责开机启动。

职责：

* 设置开机启动
* 取消开机启动
* 查询当前状态

实现方式：

Windows 注册表

HKCU\Software\Microsoft\Windows\CurrentVersion\Run

---

# 5. Alarm 结构

```cpp
struct Alarm
{
    int ID;

    char Name[32];

    char Comment[256];

    int Mode;

    char SetTime[64];

    int State;   // 对应闹钟的开和关。关闭闹钟不会响铃，只有开启的闹钟能响铃；正在响铃的闹钟被关闭时，直接结束当前提醒。对于 ONCE 闹钟，一旦运行完成直接关闭。

    __int64 NextTriggerTime;

    int SnoozeCount;
};
```

补充说明：

1. 8:00 闹钟响铃，无论是人为选择延迟，还是自动延迟，都是指基于 8:00 延迟 10 分钟。

   8:10 第二次响铃，这次同样无论是人为选择延迟，还是自动延迟，都是指基于 8:10 延迟 10 分钟。

   8:20 第三次响铃。最后一次自动确认仅结束本次触发，不影响后续周期。

2. 打开软件，进入软件主界面。

   主界面有：显示系统时间、年月日、星期、闹钟列表、添加功能、闹钟搜索功能、当前列表导出功能、开机自启动功能。

   点击显示的时间可以设置虚拟时间或重置时间。

   设置虚拟时间成功后，主界面将更新显示修改后的虚拟时间以及年月日星期；点击重置后，将时间重置回系统时间。

   在闹钟列表中，点击闹钟开关可以切换打开/关闭；点击闹钟可以编辑，编辑违反规则则弹出警告，否则编辑成功并更新闹钟列表。

   可以单个/批量删除闹钟，成功后更新闹钟列表。

   闹钟响铃后，弹出响铃提醒窗口，有确认和延迟十分钟提醒两种选择。

   选择延迟，或 60 秒内未确认，将自动进入 10 分钟延迟提醒。

   10 分钟后第二次弹出相同窗口，选择延迟，或 60 秒内未确认，将自动进入 10 分钟延迟提醒。

   10 分钟后第三次弹出窗口，这是最后一次，窗口没有延迟选择，只能选择确认；60 秒内不确认，将自动确认。

   点击添加，如果闹钟数超过 512 则弹出警告；否则选择闹钟类型，设定闹钟信息。如果有违规信息则弹出警告，否则添加成功并更新闹钟列表。

   点击闹钟搜索，可以按名称（模糊搜索）、运行模式等进行搜索。

   搜索后，闹钟列表更新为符合条件的闹钟。每次闹钟列表更新后，都可以通过点击“当前列表导出”功能导出当前列表内容。

   点击开机自启动可以设置开启或关闭开机自启动。

3. 调整时间导致跨越的历史闹钟全部跳过；调整时间后，重新计算未来触发时间。

4. AlarmScheduler 每秒扫描一次全部开启的闹钟：

   CurrentTime >= NextTriggerTime -> 加入 TriggeredAlarmList -> 弹出 AlarmTriggerDlg。

   AlarmTriggerDlg 不管理闹钟，只显示 TriggeredAlarmList 中的所有闹钟。

   支持：多个闹钟同时触发、统一提醒、窗口批量确认、批量延迟。

   每次确认、延迟、删除、关闭闹钟、编辑闹钟后，TriggeredAlarmList 都会更新。

   当 TriggeredAlarmList 为空时，AlarmTriggerDlg 自动关闭。

5. 已经存在于 TriggeredAlarmList 中的闹钟，AlarmScheduler 不得重复加入。

6. alarms.dat 采用二进制结构体保存。读取时，先读取 4 字节，得到 AlarmCount；然后循环 AlarmCount 次，每次读取 sizeof(Alarm) 字节。

   文件格式：

   [AlarmCount=2] [Alarm1 二进制] [Alarm2 二进制]

   config.dat 直接保存配置：

   Config{ OffsetMinute = 120; AutoStart = TRUE; }

---

## 字段说明

### ID

唯一 ID。

规则：

始终使用最小未使用编号。

示例：

已有：

1 2 3 4

删除：

2

新增：

2

---

### Name

最大 32 字节。

允许：

* 中文
* 英文
* 数字
* 符号

允许重复。

---

### Comment

最大 256 字节。

用于备注说明。

---

### Mode

支持：

ONCE

DAILY

WEEKLY

MONTHLY

---

### SetTime

ONCE：yyyy-mm-dd hh:mm，例如：2030-01-01 08:00。

DAILY：hh:mm，例如：08:00。

WEEKLY：xxxx xxxx hh:mm，例如：周一 周三 周五 08:00，对应 0001 0101 08:00。

MONTHLY：xxxx ... xxxx hh:mm。

1 号、15 号 08:00 对应 0100 0000 0000 0001 08:00。

配合 Mode 选择解析方式。MONTHLY 位图固定 32 位，bit0 = 1 号，bit30 = 31 号。

### State

闹钟开关状态。

ENABLE

DISABLE

关闭闹钟：

不参与调度。

---

### NextTriggerTime

闹钟下一次触发时间。

调度依据：

CurrentTime >= NextTriggerTime

---

### SnoozeCount

当前周期已延迟次数。

范围：

0~2

---

# 6. Config 结构

```cpp
struct Config
{
    long OffsetMinute;

    BOOL AutoStart;
};
```

---

## OffsetMinute

虚拟时间偏移量。

单位：

分钟

示例：

+60

表示时间快 1 小时。

---

## AutoStart

开机启动状态。

TRUE

FALSE

---

# 7. TriggeredAlarmList

系统运行期数据。

不保存文件。

用于记录：

当前正在提醒的闹钟。

```cpp
CArray<DWORD,DWORD> TriggeredAlarmList;
```

---

职责：

* 提醒窗口显示来源
* 防止重复触发
* 批量确认
* 批量延迟

---

# 8. 闹钟运行流程

程序启动

↓

读取 alarms.dat

↓

读取 config.dat

↓

初始化 TimeManager

↓

AlarmScheduler::RecalculateAll()

↓

显示主窗口

---

# 9. 调度流程

每秒执行：

```cpp
Scan();
```

遍历全部开启闹钟。

判断：

CurrentTime >= NextTriggerTime

成立：

加入 TriggeredAlarmList

弹出 AlarmTriggerDlg

---

# 10. 延迟机制

首次触发：

SnoozeCount = 0

↓

延迟

↓

SnoozeCount = 1

↓

NextTriggerTime + 10 分钟

---

第二次触发：

SnoozeCount = 1

↓

延迟

↓

SnoozeCount = 2

↓

NextTriggerTime + 10 分钟

---

第三次触发：

SnoozeCount = 2

↓

仅允许确认

↓

确认后进入下一周期

---

# 11. 自动处理机制

提醒窗口打开后启动 60 秒计时器。

60 秒无操作：

SnoozeCount < 2

↓

自动延迟

---

60 秒无操作：

SnoozeCount = 2

↓

自动确认

---

# 12. 特殊业务规则

## 多个闹钟同时触发

允许。

系统仅弹出一个提醒窗口。

窗口内显示所有已触发闹钟。

---

## 删除正在提醒闹钟

立即关闭当前提醒。

从 TriggeredAlarmList 移除。

---

## 编辑正在提醒闹钟

立即关闭当前提醒。

重新计算 NextTriggerTime。

---

## 关闭正在提醒闹钟

立即结束当前提醒。

---

## 调整虚拟时间

立即关闭全部提醒。

重新计算全部 NextTriggerTime。

---

## 关闭软件

直接退出。

不保留提醒状态。

退出前自动保存配置。

---

# 13. 文件存储

## alarms.dat

保存：

全部 Alarm 数据

二进制格式。

---

## config.dat

保存：

OffsetMinute

AutoStart

二进制格式。

---

## export.txt

导出：

当前显示列表

格式：

一行一个闹钟

字段使用逗号分隔

支持转义。

---

# 14. 异常处理

## 超限异常

超过 512 个闹钟：

拒绝新增。

---

## 存储失败

保存失败：

弹出错误提示。

---

## 文件不存在

自动创建默认文件。

---

## 文件损坏

提示用户。

重新创建默认文件。

---

# 15. 测试要求

覆盖：

* ONCE
* DAILY
* WEEKLY
* MONTHLY

全部模式。

---

覆盖：

* 添加
* 编辑
* 删除
* 搜索
* 导出
* 开机启动

---

覆盖：

* 延迟提醒
* 自动延迟
* 自动确认

---

覆盖：

* 虚拟时间调整
* 多闹钟同时触发
* 正在提醒时删除
* 正在提醒时编辑
* 正在提醒时关闭

---

# 16. 后续 Qt 移植原则

UI 全部替换为 Qt。

Backend 代码保持不变。

仅修改：

MainDlg

AlarmEditDlg

AlarmSearchDlg

AlarmTriggerDlg

其余逻辑模块保持一致。

## 2026-06-22 补充规则记录

这一部分记录今天和开发过程中重新确认过的项目规则，方便后续对照实现。

### 界面与提醒窗口

- 主界面时间分为两行显示，上面显示时分秒，下面显示年月日和星期。
- 提醒窗口使用触发闹钟列表形式展示，支持手动打开，也支持有新闹钟触发时自动弹出。
- 提醒列表前面使用勾选框进行批量选择，不再依赖鼠标焦点高亮。
- 勾选状态不会因为点击确认或延迟按钮而丢失。
- 提醒窗口中的倒计时只针对这一批待处理提醒，不会因为中途确认或延迟而重新开始。

### 响铃处理规则

- 闹钟触发后，可以选择确认或延迟。
- 延迟次数按闹钟自身记录。
- 第 1 次、第 2 次可以延迟；第 3 次及以后只允许确认，不再允许延迟。
- 如果当前勾选的闹钟里有任何一条不能再延迟，那么“延迟”按钮会直接禁用。
- 自动处理到时间后，会根据每条闹钟当前的延迟次数决定继续延迟还是直接确认。
- 如果主界面把一个正在响铃的闹钟关闭，该闹钟会从提醒列表中同步移除。

### 虚拟时间规则

- 设置虚拟时间时会暂停扫描，避免出现时间切换过程中的误触发。
- 虚拟时间设置成功后，时间设置窗口会自动关闭。
- 重置为现实时间后，时间设置窗口也会自动关闭。
- 虚拟时间修改完成后，会重新计算所有闹钟的触发时间。

### 时间输入限制

- `Once` 闹钟输入格式为 `YYYY-MM-DD HH:MM`，例如 `2026-06-22 12:30`。
- `Daily` 闹钟输入格式为 `HH:MM`，例如 `08:00`。
- `Weekly` 闹钟输入格式为“星期 + 时间”，例如 `Mon Fri 12:30`，也可以用数字表示星期。
- `Monthly` 闹钟输入格式为“日期 + 时间”，例如 `1 15 12:30`。
- 所有模式都只按分钟级别解析输入，秒不在输入里配置。
- 输入格式不合法时，会弹出警告并拒绝保存。

### 闹钟列表规则

- 列表排序优先按照下一次触发时间排序。
- 启用状态优先于禁用状态。
- 启用但当前没有下一次触发时间的闹钟排在后面。
- 再往后使用 ID 作为兜底排序。
- 支持单个删除和批量删除。
- 支持搜索、导出和开机自启动。

### 时间与延迟配置

- 延迟时间使用秒作为单位，更方便调试和调整。
- 例如设置成 5，表示延迟 5 秒。
- 例如设置成 10，表示延迟 10 秒。

### 说明

- 以上规则是当前版本的设计约定，如果后面需求再变，可以继续在这里补充。

## 2026-06-23 输入控件规则记录

这一部分记录当前准备采用的选择式输入方案，方便后续实现时对照。

### 闹钟添加输入

- `Once` 闹钟采用选择式输入，不再依赖手动输入完整时间字符串。
- `Once` 的输入项包括年、月、日、时、分。
- 年份采用可编辑数字框，不做固定下拉列表。
- 年份采用可编辑数字框，并增加上下微调按钮，方便快速调整。
- 年份不采用循环回绕，达到边界后保持在合法范围内。
- 月、日、时、分采用数字框或可选控件。
- 时采用 `0-23`，分采用 `0-59`。
- 时、分支持循环微调，越界后回到另一端。
- 界面上保留最终结果预览，便于用户确认。

### 各模式输入规则

- `Daily` 只需要选择时、分。
- `Weekly` 需要选择星期和时、分。
- `Monthly` 需要选择日期和时、分。
- `Weekly` 的星期允许多选。
- `Monthly` 的日期允许多选。
- 所有模式都必须通过校验后才能保存。

### 警告条件

- 年份为空或非法时，拒绝保存。
- 月份不在合法范围内时，拒绝保存。
- 日期不合法时，拒绝保存。
- 时超出 `0-23` 时，拒绝保存。
- 分超出 `0-59` 时，拒绝保存。
- `Weekly` 未选择任何星期时，拒绝保存。
- `Monthly` 未选择任何日期时，拒绝保存。
- `Once` 组合出来的时间如果已经早于当前时间，则弹出警告，但仍然允许保存，并自动设为关闭状态。

### 虚拟时间输入

- 虚拟时间也采用选择式输入。
- 虚拟时间输入项包括年、月、日、时、分、秒。
- 年份采用可编辑数字框，不做固定下拉列表。
- 年份采用可编辑数字框，并增加上下微调按钮，方便快速调整。
- 年份不采用循环回绕，达到边界后保持在合法范围内。
- 时、分、秒采用可选数字控件，并支持循环微调。
- 设置虚拟时间时会暂停扫描，避免误触发。
- 设置成功后会自动关闭时间设置窗口。
- 重置为现实时间后也会自动关闭时间设置窗口。

### 虚拟时间警告

- 年、月、日、时、分、秒任一项非法时，拒绝保存。
- 组合后的时间无效时，弹出警告。
- 设置虚拟时间失败时，不改变当前时间状态。

## 2026-06-23 日期时间控件断言记录

在把“添加闹钟”和“虚拟时间设置”改成日期时间选择控件之后，曾经出现过 `Debug Assertion Failed`，断言位置在 `afxdtctl.inl` 第 39 行。

这个问题的原因是 `CDateTimeCtrl::SetFormat()` 在当前控件初始化状态下不够稳定。控件看起来已经创建出来了，但内部还没有完全进入可安全设置格式的阶段，所以一调用格式接口就会断言。

最后的处理方式是：

- 保留日期时间选择控件本身，让它负责日期和时间选择。
- 取消对 `CDateTimeCtrl::SetFormat()` 的调用，避免触发断言。
- 让预览文本框负责显示最终格式，这样界面效果不受影响。
- 同时在应用初始化里加入 `ICC_DATE_CLASSES`，确保日期时间控件能够正常创建。

这样处理后，控件可以稳定工作，既保留了选择式输入体验，也避免了运行时断言问题。

## 2026-06-23 界面细化记录

这部分记录今天进一步确认并落地的添加闹钟界面规则，便于后续继续扩展时保持一致。

### 模式页签

- 添加闹钟界面改为 `Tab Control` 方式切换模式。
- `模式：` 标签放在页签左侧，和名称、时间等字段保持同一层级。
- `Once`、`Daily`、`Weekly`、`Monthly` 分别放在独立子页中，避免所有控件挤在同一块区域。

### 周与月选择

- `Weekly` 的显示顺序采用星期一到星期天。
- `Weekly` 和 `Monthly` 都采用带勾选框的列表方式，方便多选。
- 列表表头不再使用英文 `Item`，而是显示中文 `星期` 和 `月号`。
- 预览框会随着勾选状态和时分输入实时更新。

### Once 过期规则

- `Once` 闹钟如果设置时间已经早于当前时间，不再直接拒绝保存。
- 这类闹钟会先给出警告，再继续保存。
- 保存后的状态会自动变成关闭。
- 这条规则只提示一次，不会重复弹出相同警告。

### 添加时间粒度

- 四种闹钟模式的实际保存都只精确到分钟，不保存秒。
- `Once` 仍然使用日期加时分。
- `Daily`、`Weekly`、`Monthly` 也都只保存到分钟。
- 秒只保留给虚拟时间设置使用，不参与普通闹钟的保存逻辑。

## 2026-06-24 排序规则补充

- 闹钟列表排序分两步完成。
- 第一步先把所有闹钟都放到同一个时间视角里，按“下一次有效触发时间”升序排列，相同则按 `ID` 升序排列。
- 第二步再把真正启用的闹钟整体稳定地提到上半区，但不改变组内原有顺序。
- 最终效果是：启用闹钟在上，关闭闹钟在下；两个分组内部都已经按时间先后排好。
- 这一规则只影响列表展示顺序，不改变闹钟本身的状态和触发逻辑。

## 2026-06-24 第一阶段前后端分离记录

本阶段先对项目进行了代码学习和结构梳理，随后按“小步修改、逐步验证”的方式完成第一阶段前后端分离。

### 本阶段约定

- 保持现有功能和界面效果不变。
- 每一步只做有限范围的结构调整。
- 每一步完成后都进行 `Debug|x64` 编译验证。
- 不主动修改、删除或覆盖 `alarms.dat` 和 `config.dat`。
- 后端尽量使用普通 C++ 类型，避免依赖 `CString`、`CDialogEx`、`CListCtrl`、`CButton` 等 MFC 类型。
- UI 层负责窗口、控件、用户输入、消息框和界面刷新。
- Backend 层负责闹钟管理、调度、提醒队列、配置、自启动、搜索过滤和业务判断。

### 已完成的结构调整

- 新增 `ReminderManager`，用于管理待提醒队列、提醒去重、提醒确认、延迟和自动处理规则。
- 将 `ReminderAction`、`ReminderListItem` 等提醒相关通用结构从 UI 头文件迁移到后端。
- `AlarmClockDlg` 不再直接持有 `m_pendingReminders`。
- 使用现有 `AutoStartManager` 接管开机自启动注册表操作，UI 层不再直接调用注册表 API。
- 扩展 `ConfigManager`，由它负责默认配置路径、配置构造、配置读写和虚拟时间偏移应用。
- 新增 `AlarmService` 作为后端统一入口。
- `AlarmClockDlg` 不再直接持有 `AlarmManager`、`AlarmScheduler`、`ReminderManager`，改为通过 `AlarmService` 协调。
- 将闹钟加载、保存、新增、编辑后保存、删除、排序、导出、扫描、确认、延迟等操作逐步收口到 `AlarmService`。
- 将搜索过滤、一次性闹钟过期判断、模式文本、状态文本、下一次触发时间格式化迁移到 `AlarmService`。
- 清理了过渡接口，避免 UI 层继续通过 `GetAlarmManager()`、`GetAlarmScheduler()`、`GetReminderManager()` 直接访问底层对象。

### 当前分层状态

UI 层：

- `AlarmClockDlg`
- `AlarmEditDlg`
- `AlarmReminderDlg`
- `TimeSettingsDlg`

后端入口：

- `AlarmService`

后端业务与工具：

- `AlarmManager`
- `AlarmScheduler`
- `ReminderManager`
- `ConfigManager`
- `AutoStartManager`
- `TimeManager`

### 当前结论

- 当前项目已经形成比较清晰的前后端分离结构。
- `AlarmClockDlg` 主要负责界面事件、控件刷新、弹窗和 UI 与后端之间的数据适配。
- 核心业务逻辑已经明显集中到 Backend 层，已经具备后续 Qt 迁移的基础。
- 这仍属于第一阶段分离；`AlarmEditDlg` 的编辑规则已在后续补充阶段继续收口到后端，后续如果要进一步推进 Qt 迁移级分离，应继续处理 `AlarmClockDlg`、`TimeSettingsDlg` 等窗口中的业务编排和数据适配。

### 后续建议

- 可新增输入解析、规则校验和显示模型相关后端类。
- 可进一步设计 ViewModel/DTO，让未来 Qt UI 只负责展示和收集输入。
- 继续保持“一步修改、一轮编译、一轮运行验证”的节奏。

## 2026-06-25 AlarmEditDlg 前后端分离补充记录

本阶段聚焦 `AlarmEditDlg`，目标是在保持界面效果、交互文案和 `alarms.dat` 二进制格式不变的前提下，将编辑窗口中的闹钟规则、校验、预览和反填逻辑收口到后端。

### 本阶段约定

- 保持当前 MFC 编辑窗口界面不变。
- 保持 `Alarm` 结构体和 `alarms.dat` 文件格式不变。
- 只聚焦 `AlarmEditDlg`，不主动重构 `AlarmClockDlg`。
- 尽量少新增文件，编辑相关后端入口合入现有 `AlarmService`。
- 每一步完成后进行 `Debug|x64` 编译验证，并手动验证新增和编辑闹钟行为。

### 已完成的结构调整

- 新增 `AlarmEditModel.h`，定义 `AlarmEditInput`、`AlarmEditViewModel`、`AlarmEditBuildResult` 等普通 C++ DTO。
- 新增 `AlarmService::BuildAlarmEditPreview()`，由后端统一生成 once/daily/weekly/monthly 的 `SetTime` 预览文本。
- 新增 `AlarmService::BuildAlarmFromEditInput()`，由后端负责编辑输入校验、`SetTime` 生成、`Alarm` 字段写回、新增/编辑状态决策和过期单次闹钟提示。
- 新增 `AlarmService::BuildAlarmEditViewModel()`，由后端根据已有 `Alarm` 生成编辑窗口反填模型。
- `AlarmEditDlg::UpdatePreview()` 不再直接拼接 `SetTime` 字符串，只负责读取控件并调用后端预览接口。
- `AlarmEditDlg::ValidateAndApply()` 不再直接校验业务规则或写 `Alarm` 字段，只负责收集控件输入、调用后端、显示错误/警告并接收结果。
- `AlarmEditDlg::OnInitDialog()` 不再解析 `Alarm.SetTime`，只负责把后端 ViewModel 写入 MFC 控件。
- 清理了 `AlarmEditDlg` 中旧的 `ParseWeeklyTokens`、`ParseMonthlyDays`、`ParseTimeHM`、`ParseFullDateTime`、`BuildWeeklyText`、`BuildMonthlyText` 等 UI 层业务 helper。
- 清理了 `AlarmEditDlg.h` 中未使用的消息函数声明和状态成员。

### 当前 AlarmEditDlg 职责边界

`AlarmEditDlg` 现在主要负责：

- 创建和销毁编辑窗口子页面。
- 初始化 MFC 控件、页签、列表和 spin 控件。
- 从控件读取用户输入。
- 将用户输入组装成 `AlarmEditInput`。
- 调用 `AlarmService` 获取预览、校验结果和最终 `Alarm`。
- 显示后端返回的错误和警告消息。
- 将 `AlarmEditViewModel` 写回日期、时间、星期和月号控件。

`AlarmEditDlg` 不再负责：

- 解析 `SetTime` 字符串。
- 拼接 once/daily/weekly/monthly 的 `SetTime` 文本。
- 判断单次闹钟是否已过期。
- 决定新增闹钟或编辑闹钟的启用/禁用状态。
- 直接写入 `m_alarm.Name`、`m_alarm.Comment`、`m_alarm.SetTime`、`m_alarm.Mode`、`m_alarm.State`。

### 手动验证清单

- 新增 Once/Daily/Weekly/Monthly 闹钟，确认保存后主列表显示正确。
- 编辑已有 Once/Daily/Weekly/Monthly 闹钟，确认日期、时分、星期勾选和月号勾选正确反填。
- 切换页签、修改时分、勾选星期/月号时，确认预览文本正常刷新。
- 空名称提示 `Please enter a name.`。
- Once 非法日期时间提示 `Please select a valid date and time.`。
- Daily 非法时分提示 `Please select a valid time.`。
- Weekly 未勾选星期或时分非法时提示 `Please choose at least one weekday and a valid time.`。
- Monthly 未勾选日期或时分非法时提示 `Please choose at least one day and a valid time.`。
- Once 设置为过去时间时提示 `This once alarm has already passed. It will be saved as disabled.`，保存后状态为 `Disable`。
- 关闭程序后重新打开，确认已保存闹钟仍能正确显示和反填。

### 当前结论

- `AlarmEditDlg` 已经完成 Qt 迁移准备意义上的前后端分离。
- 编辑窗口业务规则已集中到 `AlarmService` 和 `AlarmEditModel` 相关 DTO。
- `AlarmEditDlg` 仍然保留必要的 MFC 控件辅助函数，例如控件读写、列表勾选、页面切换和消息框，这些属于 UI 适配层职责。
- 后续如果继续推进，应另起阶段处理 `AlarmClockDlg` 的主流程编排和显示模型。
