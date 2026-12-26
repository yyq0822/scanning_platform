// netDataAcquisition.cpp
// Reconstructed C++/Win32/Winsock2 source code for netDataAcquisition.dll
// Reverse-engineered from Ceyear(2)/netDataAcquisition.dll (PE32+ x86-64).
//
// Wire Protocol Summary:
//   - Local UDP port  : 65000 (0xFDE8), bound to selected local IPv4 adapter
//   - Remote UDP port : 65001 (0xFDE9), broadcast to 255.255.255.255
//   - Outgoing command: 18 bytes -> [0xC0A801F0 (LE)] [cmd:1B] [param:4B LE] [pad:9B]
//   - Heartbeat query : 18 bytes -> [0xEB90149F (LE)] [pad:14B]
//   - Incoming packet : 1024 bytes ->
//       bytes [0..3]    : uint32 header (low 16 bits: 0xEB90 or 0xEB92; bits 16..17: status slot 0..3)
//       bytes [4..987]  : payload (up to 492 x int16 samples)
//       bytes [988..991]: frame metadata
//       bytes [992..1023]: 32-byte status block copied into g_statusSlots[slot]

#define WIN32_LEAN_AND_MEAN
#define _WINSOCK_DEPRECATED_NO_WARNINGS

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "netDataAcquisition.h"

#pragma comment(lib, "ws2_32.lib")

namespace {

constexpr uint16_t kLocalUdpPort   = 65000; // 0xFDE8
constexpr uint16_t kRemoteUdpPort  = 65001; // 0xFDE9
constexpr uint32_t kCmdHeader      = 0xC0A801F0u;
constexpr uint32_t kQueryHeader    = 0xEB90149Fu;
constexpr int      kTxPacketLen    = 18;    // 0x12
constexpr int      kRxPacketLen    = 1024;  // 0x400
constexpr int      kMaxLocalIps    = 10;
constexpr UINT_PTR kTimerId        = 1;
constexpr UINT     kTimerIntervalMs = 50;
constexpr int      kQueryEveryTicks = 27;   // 0x1B * 50ms = 1.35s

// Registry location matching MFC CWinApp::GetProfileInt("Quick Property Settings", "curselnet", 0)
const char* kRegSubKey = "Software\\netDataAcquisition\\Quick Property Settings";
const char* kRegValue  = "curselnet";

// Global state mirroring the original DLL's data section
SOCKET       g_sock = INVALID_SOCKET;
sockaddr_in  g_localAddr  = {};
sockaddr_in  g_remoteAddr = {};
bool         g_wsaStarted = false;
bool         g_initialized = false;
volatile bool g_exitFlag = false;

DWORD        g_netComstatus = 0; // 0=uninit, 1=connected, 2=disconnected
uint32_t     g_curselnet = 0;
uint32_t     g_ipList[kMaxLocalIps] = {};
int          g_ipCount = 0;

// 4 x 32-byte status slots = 128 bytes = 32 uint32 words
// Corresponds to 0x180271240 .. 0x1802712BF in the original DLL
uint32_t     g_statusWords[32] = {};
DevStatus    g_devStatus = {};
int          g_axisPosCache[3] = {};

// 9 move counters: [0..2]=Forwardn X/Y/Z, [3..5]=Backwardn X/Y/Z, [6..8]=Continuous X/Y/Z
int          g_moveCount[9] = {};

// Packet reception monitoring
volatile uint32_t g_rxPacketCount = 0;
uint32_t          g_lastRxPacketCount = 0;
int               g_timerTicks = 0;
bool              g_firstTimerTick = true;

// Background message/timer window & optional diagnostic window
HWND         g_hiddenWnd = nullptr;
HMODULE      g_hModule = nullptr;

// Helper: load/save selected IPv4 address (network byte order uint32) in HKCU
uint32_t LoadSavedNetIp() {
    HKEY hKey = nullptr;
    DWORD val = 0;
    DWORD size = sizeof(val);
    if (RegOpenKeyExA(HKEY_CURRENT_USER, kRegSubKey, 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        RegQueryValueExA(hKey, kRegValue, nullptr, nullptr, reinterpret_cast<LPBYTE>(&val), &size);
        RegCloseKey(hKey);
    }
    return static_cast<uint32_t>(val);
}

void SaveSelectedNetIp(uint32_t ipNetOrder) {
    HKEY hKey = nullptr;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, kRegSubKey, 0, nullptr, 0, KEY_WRITE, nullptr, &hKey, nullptr) == ERROR_SUCCESS) {
        DWORD val = ipNetOrder;
        RegSetValueExA(hKey, kRegValue, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&val), sizeof(val));
        RegCloseKey(hKey);
    }
}

void SendHeartbeatQuery() {
    if (g_sock == INVALID_SOCKET) {
        return;
    }
    uint8_t pkt[kTxPacketLen] = {};
    memcpy(pkt, &kQueryHeader, sizeof(kQueryHeader));
    sendto(g_sock, reinterpret_cast<const char*>(pkt), kTxPacketLen, 0,
           reinterpret_cast<const sockaddr*>(&g_remoteAddr), sizeof(g_remoteAddr));
}

void SendCommand(uint8_t cmd, int32_t param) {
    if (g_sock == INVALID_SOCKET) {
        return;
    }
    uint8_t pkt[kTxPacketLen] = {};
    memcpy(pkt + 0, &kCmdHeader, sizeof(kCmdHeader));
    pkt[4] = cmd;
    memcpy(pkt + 5, &param, sizeof(param));

    sendto(g_sock, reinterpret_cast<const char*>(pkt), kTxPacketLen, 0,
           reinterpret_cast<const sockaddr*>(&g_remoteAddr), sizeof(g_remoteAddr));

    // Track command counts matching original DLL table at 0x1800047ee:
    //   [0..2] Forwardn  (0x0B, 0x10, 0x15)
    //   [3..5] Backwardn (0x0A, 0x0F, 0x14)
    //   [6..8] Move      (0x08, 0x0D, 0x12)
    static const uint8_t kTrackedCmds[9] = {
        0x0B, 0x10, 0x15,
        0x0A, 0x0F, 0x14,
        0x08, 0x0D, 0x12
    };
    for (int i = 0; i < 9; ++i) {
        if (cmd == kTrackedCmds[i]) {
            g_moveCount[i]++;
            break;
        }
    }
}

bool InitUdpSocket() {
    if (g_sock != INVALID_SOCKET) {
        closesocket(g_sock);
        g_sock = INVALID_SOCKET;
    }

    if (!g_wsaStarted) {
        WSADATA wsaData = {};
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            return false;
        }
        g_wsaStarted = true;
    }

    g_sock = WSASocketA(AF_INET, SOCK_DGRAM, IPPROTO_UDP, nullptr, 0, 0);
    if (g_sock == INVALID_SOCKET) {
        MessageBoxA(nullptr, "\xB4\xB4\xBD\xA8\xCC\xD7\xBD\xD3\xD7\xD6\xCA\xA7\xB0\xDC", "netDataAcquisition", MB_OK | MB_ICONERROR);
        return false;
    }

    char hostName[200] = {};
    if (gethostname(hostName, sizeof(hostName)) != 0) {
        closesocket(g_sock);
        g_sock = INVALID_SOCKET;
        return false;
    }

    hostent* he = gethostbyname(hostName);
    if (!he || !he->h_addr_list || !he->h_addr_list[0]) {
        closesocket(g_sock);
        g_sock = INVALID_SOCKET;
        return false;
    }

    g_curselnet = LoadSavedNetIp();
    const uint8_t* savedBytes = reinterpret_cast<const uint8_t*>(&g_curselnet);

    g_ipCount = 0;
    int selectedIdx = 0;
    for (int i = 0; he->h_addr_list[i] != nullptr && g_ipCount < kMaxLocalIps; ++i) {
        uint32_t ip = 0;
        memcpy(&ip, he->h_addr_list[i], sizeof(ip));
        g_ipList[g_ipCount] = ip;
        const uint8_t* b = reinterpret_cast<const uint8_t*>(&ip);
        // Original DLL matches the first 3 octets (subnet) against curselnet
        if (b[0] == savedBytes[0] && b[1] == savedBytes[1] && b[2] == savedBytes[2]) {
            selectedIdx = g_ipCount;
        }
        g_ipCount++;
    }

    if (g_ipCount == 0 || selectedIdx < 0 || selectedIdx >= g_ipCount) {
        closesocket(g_sock);
        g_sock = INVALID_SOCKET;
        return false;
    }

    g_curselnet = g_ipList[selectedIdx];

    memset(&g_localAddr, 0, sizeof(g_localAddr));
    g_localAddr.sin_family = AF_INET;
    g_localAddr.sin_addr.s_addr = g_curselnet;
    g_localAddr.sin_port = htons(kLocalUdpPort);

    memset(&g_remoteAddr, 0, sizeof(g_remoteAddr));
    g_remoteAddr.sin_family = AF_INET;
    g_remoteAddr.sin_addr.s_addr = INADDR_BROADCAST; // 255.255.255.255
    g_remoteAddr.sin_port = htons(kRemoteUdpPort);

    int bcast = 1;
    setsockopt(g_sock, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&bcast), sizeof(bcast));

    u_long nonBlocking = 1;
    if (ioctlsocket(g_sock, FIONBIO, &nonBlocking) != 0) {
        closesocket(g_sock);
        g_sock = INVALID_SOCKET;
        return false;
    }

    if (bind(g_sock, reinterpret_cast<const sockaddr*>(&g_localAddr), sizeof(g_localAddr)) == SOCKET_ERROR) {
        closesocket(g_sock);
        g_sock = INVALID_SOCKET;
        return false;
    }

    g_netComstatus = 2; // Bound, waiting for device packets
    return true;
}

// Optional parameter file vcmtpar.txt loader (matches 0x1800059d0 in original DLL)
void LoadOptionalVcmtParams() {
    FILE* fp = fopen("vcmtpar.txt", "r");
    if (!fp) {
        return;
    }
    int vals[10] = {};
    int count = 0;
    char line[128] = {};
    while (fgets(line, sizeof(line), fp) && count < 10) {
        vals[count++] = atoi(line);
    }
    fclose(fp);

    if (count == 4 &&
        vals[0] >= 0 && vals[0] <= 3125 &&
        vals[1] >= 0 && vals[1] <= 3125 &&
        vals[2] >= 0 && vals[2] <= 3125 &&
        vals[3] >= -3125 && vals[3] <= 3125 &&
        vals[1] <= vals[0]) {
        Sleep(100); SendCommand(0x21, vals[0]);
        Sleep(100); SendCommand(0x20, vals[1]);
        Sleep(100); SendCommand(0x29, vals[2]);
        Sleep(100); SendCommand(0x28, vals[3]);
        Sleep(50);
    }
}

void UpdateDiagnosticWindowText(HWND hWnd) {
    char buf[512] = {};
    const char* statusStr = (g_netComstatus == 1) ? "Connected" :
                            (g_netComstatus == 2) ? "Disconnected" : "Uninitialized";
    snprintf(buf, sizeof(buf),
             "UDP Status: %s (rx=%u)\r\n"
             "X: pos=%d  status=%d  dir=%d\r\n"
             "Y: pos=%d  status=%d  dir=%d\r\n"
             "Z: pos=%d  status=%d  dir=%d\r\n"
             "Local Port: %u -> Broadcast Port: %u",
             statusStr, static_cast<unsigned>(g_rxPacketCount),
             g_devStatus.axispos[0], g_devStatus.m_status[0], g_devStatus.m_dir[0],
             g_devStatus.axispos[1], g_devStatus.m_status[1], g_devStatus.m_dir[1],
             g_devStatus.axispos[2], g_devStatus.m_status[2], g_devStatus.m_dir[2],
             kLocalUdpPort, kRemoteUdpPort);
    SetDlgItemTextA(hWnd, 1001, buf);
}

LRESULT CALLBACK HiddenWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_TIMER:
        if (wParam == kTimerId) {
            if (g_firstTimerTick) {
                g_firstTimerTick = false;
                g_exitFlag = false;
                SendCommand(0x25, 0);
            }
            g_timerTicks++;
            if (g_timerTicks >= kQueryEveryTicks) {
                g_timerTicks = 0;
                SendHeartbeatQuery();
            }
            uint32_t curCount = g_rxPacketCount;
            if (curCount != g_lastRxPacketCount) {
                g_lastRxPacketCount = curCount;
                g_netComstatus = 1; // Connected
            } else {
                g_netComstatus = 2; // Disconnected / no recent packets
            }
            if (IsWindowVisible(hWnd)) {
                NetGetStatus();
                UpdateDiagnosticWindowText(hWnd);
            }
        }
        return 0;

    case WM_CLOSE:
        ShowWindow(hWnd, SW_HIDE);
        return 0;

    case WM_DESTROY:
        KillTimer(hWnd, kTimerId);
        return 0;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// Simple Win32 network adapter selection dialog (replaces CNetSetDlg)
constexpr int kIdComboNet = 2001;
constexpr int kIdBtnOk    = IDOK;
constexpr int kIdBtnCancel = IDCANCEL;

struct NetSelDialogState {
    HWND hCombo = nullptr;
    bool accepted = false;
};

LRESULT CALLBACK NetSelWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<NetSelDialogState*>(GetWindowLongPtrA(hWnd, GWLP_USERDATA));
    switch (msg) {
    case WM_CREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTA*>(lParam);
        st = reinterpret_cast<NetSelDialogState*>(cs->lpCreateParams);
        SetWindowLongPtrA(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));

        CreateWindowA("STATIC", "Select Network Interface (IPv4):",
                      WS_CHILD | WS_VISIBLE, 16, 14, 260, 20, hWnd, nullptr, g_hModule, nullptr);
        st->hCombo = CreateWindowA("COMBOBOX", "",
                                   WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
                                   16, 40, 260, 160, hWnd,
                                   reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdComboNet)),
                                   g_hModule, nullptr);
        CreateWindowA("BUTTON", "OK", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                      96, 84, 80, 28, hWnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdBtnOk)),
                      g_hModule, nullptr);
        CreateWindowA("BUTTON", "Cancel", WS_CHILD | WS_VISIBLE,
                      196, 84, 80, 28, hWnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdBtnCancel)),
                      g_hModule, nullptr);

        int sel = 0;
        for (int i = 0; i < g_ipCount; ++i) {
            const uint8_t* b = reinterpret_cast<const uint8_t*>(&g_ipList[i]);
            char ipStr[32] = {};
            snprintf(ipStr, sizeof(ipStr), "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
            SendMessageA(st->hCombo, CB_INSERTSTRING, i, reinterpret_cast<LPARAM>(ipStr));
            if (g_ipList[i] == g_curselnet) {
                sel = i;
            }
        }
        if (g_ipCount > 0) {
            SendMessageA(st->hCombo, CB_SETCURSEL, sel, 0);
        }
        return 0;
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == kIdBtnOk && st) {
            LRESULT idx = SendMessageA(st->hCombo, CB_GETCURSEL, 0, 0);
            if (idx >= 0 && idx < g_ipCount) {
                g_curselnet = g_ipList[idx];
                SaveSelectedNetIp(g_curselnet);
                InitUdpSocket();
                st->accepted = true;
            }
            DestroyWindow(hWnd);
            return 0;
        }
        if (id == kIdBtnCancel) {
            DestroyWindow(hWnd);
            return 0;
        }
        break;
    }
    case WM_CLOSE:
        DestroyWindow(hWnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

} // namespace

// ============================================================================
// DLL Entry Point
// ============================================================================

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID /*lpReserved*/) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        g_hModule = hModule;
        DisableThreadLibraryCalls(hModule);
    } else if (ul_reason_for_call == DLL_PROCESS_DETACH) {
        g_exitFlag = true;
        if (g_hiddenWnd) {
            DestroyWindow(g_hiddenWnd);
            g_hiddenWnd = nullptr;
        }
        if (g_sock != INVALID_SOCKET) {
            closesocket(g_sock);
            g_sock = INVALID_SOCKET;
        }
        if (g_wsaStarted) {
            WSACleanup();
            g_wsaStarted = false;
        }
    }
    return TRUE;
}

// ============================================================================
// Exported C API (16 functions matching netDataAcquisition.h / .def)
// ============================================================================

extern "C" {

void WINAPI InitNetNWnd(void) {
    if (g_initialized) {
        return;
    }
    g_initialized = true;
    g_exitFlag = false;
    g_firstTimerTick = true;
    g_timerTicks = 0;
    g_rxPacketCount = 0;
    g_lastRxPacketCount = 0;
    memset(g_moveCount, 0, sizeof(g_moveCount));
    memset(g_statusWords, 0, sizeof(g_statusWords));
    memset(&g_devStatus, 0, sizeof(g_devStatus));

    WNDCLASSA wc = {};
    wc.lpfnWndProc = HiddenWndProc;
    wc.hInstance = g_hModule;
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    wc.lpszClassName = "netDataAcquisitionStatusWnd";
    RegisterClassA(&wc);

    g_hiddenWnd = CreateWindowExA(
        0, wc.lpszClassName, "Motion Platform UDP Status",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        CW_USEDEFAULT, CW_USEDEFAULT, 380, 180,
        nullptr, nullptr, g_hModule, nullptr);

    if (g_hiddenWnd) {
        CreateWindowA("STATIC", "", WS_CHILD | WS_VISIBLE | SS_LEFT,
                      12, 12, 340, 120, g_hiddenWnd,
                      reinterpret_cast<HMENU>(1001), g_hModule, nullptr);
        ShowWindow(g_hiddenWnd, SW_HIDE);
    }

    if (InitUdpSocket()) {
        SendHeartbeatQuery();
        LoadOptionalVcmtParams();
    }

    if (g_hiddenWnd) {
        SetTimer(g_hiddenWnd, kTimerId, kTimerIntervalMs, nullptr);
    }
}

void WINAPI NetForwardn(int m, int n) {
    if (m < 0 || m > 2) {
        return;
    }
    int32_t pulses = (n > 0) ? n : 0;
    uint8_t cmd = static_cast<uint8_t>(0x0B + m * 5); // X:0x0B, Y:0x10, Z:0x15
    SendCommand(cmd, pulses);
}

void WINAPI NetBackwardn(int m, int n) {
    if (m < 0 || m > 2) {
        return;
    }
    int32_t pulses = (n > 0) ? n : 0;
    uint8_t cmd = static_cast<uint8_t>(0x0A + m * 5); // X:0x0A, Y:0x0F, Z:0x14
    SendCommand(cmd, pulses);
}

void WINAPI NetInitCount(void) {
    memset(g_moveCount, 0, sizeof(g_moveCount));
}

void WINAPI ShowNetNWnd(void) {
    if (g_hiddenWnd) {
        NetGetStatus();
        UpdateDiagnosticWindowText(g_hiddenWnd);
        ShowWindow(g_hiddenWnd, SW_SHOWNORMAL);
        SetForegroundWindow(g_hiddenWnd);
    }
}

int* WINAPI Getmovecount(void) {
    return g_moveCount;
}

void WINAPI NetSetSpeed(int m, int speed) {
    if (speed < 50) {
        // Matches original MessageBox: "速度不能低于50"
        MessageBoxA(nullptr, "\xCB\xD9\xB6\xC8\xB2\xBB\xC4\xDC\xB5\xCD\xD3\xDA" "50",
                    "netDataAcquisition", MB_OK | MB_ICONWARNING);
        return;
    }
    if (m < 0 || m > 2) {
        return;
    }
    uint8_t cmd = static_cast<uint8_t>(0x07 + m * 5); // X:0x07, Y:0x0C, Z:0x11
    SendCommand(cmd, speed);
}

void WINAPI NetBackward(int m) {
    if (m < 0 || m > 2) {
        return;
    }
    uint8_t cmd = static_cast<uint8_t>(0x08 + m * 5); // X:0x08, Y:0x0D, Z:0x12
    SendCommand(cmd, 0);
}

void WINAPI NetForward(int m) {
    if (m < 0 || m > 2) {
        return;
    }
    uint8_t cmd = static_cast<uint8_t>(0x08 + m * 5); // X:0x08, Y:0x0D, Z:0x12
    SendCommand(cmd, 1);
}

void WINAPI NetStop(int m) {
    if (m < 0 || m > 2) {
        return;
    }
    uint8_t cmd = static_cast<uint8_t>(0x09 + m * 5); // X:0x09, Y:0x0E, Z:0x13
    SendCommand(cmd, 0);
}

void WINAPI NetMoveto(int m, int pos) {
    if (m < 0 || m > 2) {
        return;
    }
    uint32_t cur = static_cast<uint32_t>(g_axisPosCache[m]);
    uint32_t target = static_cast<uint32_t>(pos);
    if (cur < target) {
        int32_t delta = static_cast<int32_t>(target - cur);
        NetForwardn(m, (delta > 0) ? delta : 0);
    } else {
        int32_t delta = static_cast<int32_t>(cur - target);
        NetBackwardn(m, (delta > 0) ? delta : 0);
    }
}

DevStatus WINAPI GetDevStatus(void) {
    return g_devStatus;
}

void WINAPI NetGetStatus(void) {
    // Word 0 (0x180271240): packed status/direction bits for X(bits 1..2), Y(bits 3..4), Z(bits 5..6)
    uint32_t flags = g_statusWords[0];

    g_devStatus.m_status[0] = static_cast<int>((flags >> 1) & 1u);
    g_devStatus.m_dir[0]    = static_cast<int>((flags >> 2) & 1u);

    g_devStatus.m_status[1] = static_cast<int>((flags >> 3) & 1u);
    g_devStatus.m_dir[1]    = static_cast<int>((flags >> 4) & 1u);

    g_devStatus.m_status[2] = static_cast<int>((flags >> 5) & 1u);
    g_devStatus.m_dir[2]    = static_cast<int>((flags >> 6) & 1u);

    // Axis pulse positions:
    //   X: slot 2 word 0 -> g_statusWords[16] (0x180271280)
    //   Y: slot 2 word 7 -> g_statusWords[23] (0x18027129C)
    //   Z: slot 3 word 2 -> g_statusWords[26] (0x1802712A8)
    g_devStatus.axispos[0] = static_cast<int>(g_statusWords[16]);
    g_devStatus.axispos[1] = static_cast<int>(g_statusWords[23]);
    g_devStatus.axispos[2] = static_cast<int>(g_statusWords[26]);

    g_axisPosCache[0] = g_devStatus.axispos[0];
    g_axisPosCache[1] = g_devStatus.axispos[1];
    g_axisPosCache[2] = g_devStatus.axispos[2];
}

void WINAPI NetRevUDPPacket(void) {
    if (g_sock == INVALID_SOCKET || g_exitFlag) {
        return;
    }

    uint8_t recvBuf[2000];
    sockaddr_in fromAddr = {};
    int fromLen = sizeof(fromAddr);

    while (!g_exitFlag) {
        int n = recvfrom(g_sock, reinterpret_cast<char*>(recvBuf), sizeof(recvBuf), 0,
                         reinterpret_cast<sockaddr*>(&fromAddr), &fromLen);
        if (n != kRxPacketLen) {
            break;
        }

        uint32_t hdr = 0;
        memcpy(&hdr, recvBuf, sizeof(hdr));
        uint32_t slot = (hdr >> 16) & 0x3u;

        // Bytes [992..1023] (0x3E0..0x3FF) hold 32 bytes (8 uint32 words) for the selected status slot
        memcpy(&g_statusWords[slot * 8], recvBuf + 0x3E0, 32);

        g_rxPacketCount++;
    }
}

DWORD WINAPI GetnetComstatus(void) {
    return g_netComstatus;
}

void WINAPI ShowNetsel(void) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = NetSelWndProc;
    wc.hInstance = g_hModule;
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    wc.lpszClassName = "netDataAcquisitionNetSelDlg";
    RegisterClassA(&wc);

    NetSelDialogState st;
    HWND hDlg = CreateWindowExA(
        WS_EX_DLGMODALFRAME, wc.lpszClassName, "Network Adapter Selection",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, 310, 160,
        nullptr, nullptr, g_hModule, &st);

    if (!hDlg) {
        return;
    }

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
}

} // extern "C"
