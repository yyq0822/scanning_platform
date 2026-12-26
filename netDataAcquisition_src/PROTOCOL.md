# `netDataAcquisition.dll` 逆向分析与 UDP 通信协议文档

本文档基于对 `Ceyear(2)/netDataAcquisition.dll`（PE32+ x86-64，Visual Studio 2017 Release，静态链接 MFC）的静态反汇编分析整理，完整还原了三轴运动平台的底层 UDP 通信协议及全部 16 个导出函数。

---

## 1. 二进制基本信息

- **目标文件**：`Ceyear(2)/netDataAcquisition.dll`（4,080,128 字节，x86-64 PE32+ DLL）
- **原始 PDB 路径**：`D:\work\2026\HuberEPICSpackage\visa\netDataAcquisition\x64\Release\netDataAcquisition.pdb`
- **内部主要 C++ 类（RTTI）**：
  - `CnetDataAcquisitionApp`（`CWinApp`）
  - `CnetDataAcquisitionDlg`（`CDialogEx`，大小 `0x24C8`）
  - `CNetSetDlg`（`CDialogEx`，网卡选择对话框）
- **网络 API 依赖（`WS2_32.dll`）**：
  - `WSASocketA`, `bind`, `setsockopt`, `ioctlsocket`, `sendto`, `recvfrom`, `closesocket`, `htons`, `gethostname`, `gethostbyname`, `WSAStartup`, `WSACleanup`

---

## 2. UDP 网络配置

| 参数 | 值 | 说明 |
|---|---|---|
| 协议 | UDP (`AF_INET`, `SOCK_DGRAM`, `IPPROTO_UDP`) | 非阻塞模式 (`FIONBIO = 1`) + 广播模式 (`SO_BROADCAST = 1`) |
| 本地绑定端口 | **65000** (`0xFDE8`) | 绑定到选定的本机网卡 IPv4 地址 |
| 目标发送地址 | **255.255.255.255:65001** (`0xFDE9`) | 局域网广播发送控制与查询指令 |
| 网卡选择持久化 | `Quick Property Settings` / `curselnet` | 按前 3 个字节（子网前缀）匹配本机 IPv4 列表 |

---

## 3. 下行指令帧格式（PC → 运动平台，18 字节）

### 3.1 运动控制指令（`SendCommand` @ `0x180004780`）

总长固定为 **18 字节（`0x12`）**，小端字节序：

| 偏移 | 长度 | 类型 | 内容 |
|---|---|---|---|
| `0x00` | 4 B | `uint32_t` | 固定帧头 `0xC0A801F0`（字节序 `F0 01 A8 C0`） |
| `0x04` | 1 B | `uint8_t` | 命令操作码 `cmd` |
| `0x05` | 4 B | `int32_t` | 命令参数 `param`（小端） |
| `0x09` | 9 B | `uint8_t[9]` | 保留填充（置 0） |

#### 完整命令操作码表（轴索引 `m ∈ {0: X, 1: Y, 2: Z}`）

| 导出函数 | X 轴 (`m=0`) | Y 轴 (`m=1`) | Z 轴 (`m=2`) | `param` | 说明 |
|---|---|---|---|---|---|
| `NetSetSpeed(m, speed)` | `0x07` | `0x0C` | `0x11` | `speed`（要求 `>= 50`） | 设置脉冲周期（速度） |
| `NetBackward(m)` | `0x08` | `0x0D` | `0x12` | `0` | 连续反向运动 |
| `NetForward(m)` | `0x08` | `0x0D` | `0x12` | `1` | 连续正向运动 |
| `NetStop(m)` | `0x09` | `0x0E` | `0x13` | `0` | 停止指定轴 |
| `NetBackwardn(m, n)` | `0x0A` | `0x0F` | `0x14` | `n > 0 ? n : 0` | 反向步进 `n` 个脉冲 |
| `NetForwardn(m, n)` | `0x0B` | `0x10` | `0x15` | `n > 0 ? n : 0` | 正向步进 `n` 个脉冲 |
| `NetMoveto(m, pos)` | `0x0B` / `0x0A` | `0x10` / `0x0F` | `0x15` / `0x14` | `|pos - cur_pos[m]|` | 对比当前脉冲位置，自动转 `Forwardn` 或 `Backwardn` |

> 内部辅助指令：初始化首帧发送 `cmd = 0x25, param = 0`；若同目录存在 `vcmtpar.txt`（4 行参数），则依次发送 `0x21`, `0x20`, `0x29`, `0x28`。

### 3.2 心跳 / 状态查询帧（`0x180004710`）

初始化时及每 27 个 50 ms 定时器周期（约 1.35 s）发送一次，固定 **18 字节**：

| 偏移 | 长度 | 类型 | 内容 |
|---|---|---|---|
| `0x00` | 4 B | `uint32_t` | 固定帧头 `0xEB90149F`（字节序 `9F 14 90 EB`） |
| `0x04` | 14 B | `uint8_t[14]` | 保留填充（置 0） |

---

## 4. 上行状态帧格式（运动平台 → PC，1024 字节）

`NetRevUDPPacket()`（`0x180003030`）在非阻塞循环中调用 `recvfrom`，仅处理长度严格等于 **1024 字节（`0x400`）** 的数据包：

| 偏移 | 长度 | 说明 |
|---|---|---|
| `0x000..0x003` | 4 B | `uint32_t hdr`：低 16 位为同步字（`0xEB90` 或 `0xEB92`）；**bit 16..17 (`(hdr >> 16) & 3`) 为状态槽位号 `slot ∈ {0, 1, 2, 3}`** |
| `0x004..0x3DB` | 984 B | 采集波形负载区（最多 492 个 `int16_t` 采样点） |
| `0x3DC..0x3DF` | 4 B | 帧元数据（通道/包序号/采样数） |
| `0x3E0..0x3FF` | **32 B** | **设备状态块**，按 `slot` 拷贝至 `uint32_t g_statusWords[32]` 的 `slot * 8 .. slot * 8 + 7` |

### `DevStatus` 字段解码（`NetGetStatus` @ `0x180002d70`）

| `DevStatus` 字段 | 来源（`g_statusWords` 索引 / 原始地址） | 解码公式 |
|---|---|---|
| `m_status[0]` (X 运动状态) | `g_statusWords[0]` (`0x180271240`) | `(word0 >> 1) & 1`（1=移动中, 0=停止） |
| `m_dir[0]` (X 方向) | `g_statusWords[0]` (`0x180271240`) | `(word0 >> 2) & 1`（1=正向, 0=反向） |
| `m_status[1]` (Y 运动状态) | `g_statusWords[0]` (`0x180271240`) | `(word0 >> 3) & 1` |
| `m_dir[1]` (Y 方向) | `g_statusWords[0]` (`0x180271240`) | `(word0 >> 4) & 1` |
| `m_status[2]` (Z 运动状态) | `g_statusWords[0]` (`0x180271240`) | `(word0 >> 5) & 1` |
| `m_dir[2]` (Z 方向) | `g_statusWords[0]` (`0x180271240`) | `(word0 >> 6) & 1` |
| `axispos[0]` (X 轴脉冲位置) | `g_statusWords[16]` (`0x180271280`, Slot 2 Word 0) | `int32_t` |
| `axispos[1]` (Y 轴脉冲位置) | `g_statusWords[23]` (`0x18027129C`, Slot 2 Word 7) | `int32_t` |
| `axispos[2]` (Z 轴脉冲位置) | `g_statusWords[26]` (`0x1802712A8`, Slot 3 Word 2) | `int32_t` |

---

## 5. 连接状态与计数器

- **`GetnetComstatus()`**：
  - `0`：未初始化
  - `1`：已连接（最近 50 ms 定时器周期内收到新 UDP 包，界面绿灯）
  - `2`：未连接（未收到新 UDP 包，界面红灯）
- **`Getmovecount()`** 返回 `int[9]`：
  - `[0..2]`：X/Y/Z 轴 `NetForwardn` 发送次数（`0x0B, 0x10, 0x15`）
  - `[3..5]`：X/Y/Z 轴 `NetBackwardn` 发送次数（`0x0A, 0x0F, 0x14`）
  - `[6..8]`：X/Y/Z 轴连续 `NetForward`/`NetBackward` 发送次数（`0x08, 0x0D, 0x12`）
