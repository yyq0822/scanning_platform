#pragma once

#include <windows.h>

struct DevStatus {
    int axispos[3];  // Current pulse count for X(0), Y(1), Z(2)
    int m_dir[3];    // Direction: 1 = left-to-right (forward), 0 = right-to-left (backward)
    int m_status[3]; // Status: 1 = moving, 0 = stopped
};

#ifdef __cplusplus
extern "C" {
#endif

void WINAPI InitNetNWnd(void);             // Initialize UDP socket, timer, and device communication
void WINAPI NetForwardn(int m, int n);     // Move axis m forward by n pulses
void WINAPI NetBackwardn(int m, int n);    // Move axis m backward by n pulses
void WINAPI NetInitCount(void);            // Reset move command counters (9 ints)
void WINAPI ShowNetNWnd(void);             // Show diagnostic/test status window
int* WINAPI Getmovecount(void);            // Get pointer to int[9] move counters
void WINAPI NetSetSpeed(int m, int speed); // Set axis m speed (pulse period >= 50)
void WINAPI NetBackward(int m);            // Continuous backward move on axis m
void WINAPI NetForward(int m);             // Continuous forward move on axis m
void WINAPI NetStop(int m);                // Stop axis m
void WINAPI NetMoveto(int m, int pos);     // Move axis m to target pulse position
DevStatus WINAPI GetDevStatus(void);       // Get latest decoded DevStatus
void WINAPI NetGetStatus(void);            // Decode latest UDP status slots into DevStatus
void WINAPI NetRevUDPPacket(void);         // Poll non-blocking UDP socket for 1024-byte packets
DWORD WINAPI GetnetComstatus(void);        // 0 = uninit, 1 = connected, 2 = disconnected
void WINAPI ShowNetsel(void);              // Show network adapter selection dialog

#ifdef __cplusplus
}
#endif
