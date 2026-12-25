// GetMonitorInfo, which Windows 95 doesn't have.
#ifndef DX7_MONITORINFO_H
#define DX7_MONITORINFO_H

#include "../common/Types.h"

#include <windows.h>

struct HMONITOR__;

#ifndef MONITORINFOF_PRIMARY
#define MONITORINFOF_PRIMARY 1
#endif

// VC6's headers have it only for Windows 98 and later
struct MonitorInfo {
    DWORD cbSize;
    RECT rcMonitor;
    RECT rcWork;
    DWORD dwFlags;
};

bool GetInfoOfMonitor(HMONITOR__ *monitor, MonitorInfo *info);
void FindMonitorFunctions(U32 osType);

#endif
