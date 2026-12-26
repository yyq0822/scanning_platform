# Scanning Platform & Ceyear VNA Control Software

三轴运动扫描平台与中电思仪（Ceyear）矢量网络分析仪联合控制软件完整源码仓库（含 `Pulsecheck` 主程序源码及逆向还原的 `netDataAcquisition` 底层 UDP 通信库源码）。

## 目录结构

```text
.
├── Ceyear(2)/                             # 主程序 Pulsecheck (Ceyear.exe) VS2017 C++ MFC 完整源码
│   ├── Pulsecheck.sln / .vcxproj          # Visual Studio 2017 工程文件
│   ├── PulsecheckView.h / .cpp            # 主界面、2D/3D 自动扫描流程、波形绘制与数据保存
│   ├── NetanDlg.h / .cpp                  # 矢量网络分析仪控制（VISA / SCPI over TCPIP SOCKET）
│   ├── PlatformDlg.h / .cpp               # X/Y/Z 三轴运动平台参数配置与手动控制
│   ├── netDataAcquisition.h / .lib / .dll # 原始底层运动平台 UDP 通信库
│   └── visa.h / visatype.h / visa64.lib   # Keysight / NI-VISA 64 位标准通信库
├── netDataAcquisition_src/                # 逆向还原的 netDataAcquisition 完整 C++ 源码
│   ├── netDataAcquisition.h               # 导出接口头文件（与原 DLL ABI 完全兼容）
│   ├── netDataAcquisition.cpp             # 完整 Win32/Winsock2 UDP 协议与全部 16 个导出函数实现
│   ├── netDataAcquisition.def             # 导出符号与序号定义（@1-@16）
│   ├── netDataAcquisition.vcxproj         # Visual Studio 2017 DLL 工程文件
│   └── PROTOCOL.md                        # 详细逆向分析与 UDP 通信协议规范
└── 运动平台与矢量网络分析仪软件(1).docx   # 原始使用说明文档
```

## 底层 UDP 通信协议速览

详见 [netDataAcquisition_src/PROTOCOL.md](netDataAcquisition_src/PROTOCOL.md)：

- **端口**：本机绑定 UDP `65000`，向局域网广播 `255.255.255.255:65001`
- **控制帧（18 字节）**：`[0xC0A801F0 (4B LE)] [cmd (1B)] [param (4B LE)] [0x00 x 9]`
- **查询心跳帧（18 字节）**：`[0xEB90149F (4B LE)] [0x00 x 14]`
- **状态回报帧（1024 字节）**：帧头 `(hdr >> 16) & 3` 决定状态槽位 `0..3`，末尾 `0x3E0..0x3FF`（32 字节）填入对应状态槽，解析 X/Y/Z 轴脉冲位置、运动状态与方向。

## 编译说明

- **开发环境**：Windows + Visual Studio 2017（`v141` 工具集，x64）
- **依赖**：Keysight IO Libraries Suite（提供运行期 VISA 动态库）
- 可使用 `netDataAcquisition_src/netDataAcquisition.vcxproj` 编译生成开源版 `netDataAcquisition.dll` 与 `netDataAcquisition.lib`，直接替换 `Ceyear(2)/` 中的闭源二进制。
