#pragma once
#include <string>
#include <windows.h>
inline std::wstring displayInfo(HWND window) {
  MONITORINFOEXW monitor{};
  monitor.cbSize = sizeof monitor;
  DEVMODEW mode{};
  mode.dmSize = sizeof mode;
  if (!GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST),
                       &monitor) ||
      !EnumDisplaySettingsW(monitor.szDevice, ENUM_CURRENT_SETTINGS, &mode) ||
      mode.dmDisplayFrequency <= 1)
    return L"Refresh rate unavailable";
  const auto hz = mode.dmDisplayFrequency;
  DWORD best = hz;
  for (DWORD i = 0;
       i < 4096 && EnumDisplaySettingsW(monitor.szDevice, i, &mode); ++i) {
    if (mode.dmPelsWidth ==
            DWORD(monitor.rcMonitor.right - monitor.rcMonitor.left) &&
        mode.dmPelsHeight ==
            DWORD(monitor.rcMonitor.bottom - monitor.rcMonitor.top) &&
        !(mode.dmDisplayFlags & DM_INTERLACED) && mode.dmBitsPerPel == 32)
      best = std::max(best, mode.dmDisplayFrequency);
  }
  wchar_t out[120]{};
  swprintf(out, 120, L"%lu Hz   /   %.2f ms per refresh", hz, 1000.0 / hz);
  return std::wstring(out) +
         (best > hz + 1 ? L"   /   " + std::to_wstring(best) + L" Hz listed"
                        : L"");
}
