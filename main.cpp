// Copyright 2026 K. See LICENSE.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "game.h"
#include "monitor.h"
#include "policy.h"
#include <algorithm>
#include <shellapi.h>
#include <string>
#include <windows.h>
using std::to_wstring;
using std::wstring;
constexpr auto title = L"Keyboard Engine";
constexpr auto ink = RGB(31, 32, 37), sub = RGB(84, 86, 97),
               bg = RGB(244, 245, 248), white = RGB(255, 255, 255),
               accent = RGB(95, 66, 187);
HWND win, action, reset, about, mode, display;
Session game;
wstring screenInfo;
int previous = -1;
unsigned previousTime = 0, peak = 0;
wstring transition = L"Try C then V";
void gameUpdate() {
  auto old = game.note;
  game.poll();
  if (old != game.note)
    InvalidateRect(win, nullptr, FALSE);
  auto text = game.process ? L"Turn off" : L"Enable game mode";
  wchar_t buf[50]{};
  GetWindowTextW(mode, buf, 50);
  if (wcscmp(buf, text))
    SetWindowTextW(mode, text);
}
HICON logo;
int dpi;
int px(int x) { return MulDiv(x, dpi, 96); }
State current{};
Lease lease;
bool ready = false, external = false;
constexpr wchar_t keys[] = L"WASDCVR123";
bool held[10]{};
DWORD down[10]{};
unsigned taps = 0, ups = 0, last = 0;
bool readState(State &s) {
  FILTERKEYS f{};
  f.cbSize = sizeof f;
  if (!SystemParametersInfoW(SPI_GETFILTERKEYS, sizeof f, &f, 0))
    return false;
  s = {f.dwFlags, f.iWaitMSec, f.iDelayMSec, f.iRepeatMSec, f.iBounceMSec};
  return true;
}
bool setState(State expected, State desired) {
  // Re-read directly before changing the setting. No persistent profile writes
  // or broadcast.
  State actual{};
  if (!readState(actual) || !(actual == expected))
    return false;
  FILTERKEYS f{sizeof(FILTERKEYS), desired.flags,  desired.wait,
               desired.delay,      desired.repeat, desired.bounce};
  return SystemParametersInfoW(SPI_SETFILTERKEYS, sizeof f, &f, 0) != FALSE;
}
void repaint() { InvalidateRect(win, nullptr, FALSE); }
void scan() {
  State s{}, proposed{};
  bool ok = readState(s);
  if (ok && lease.live && !lease.canUndo(s)) {
    lease.observe(s);
    external = true;
  }
  if (ready != ok || !(current == s))
    repaint();
  current = s;
  ready = ok;
  bool enable = ok && (lease.canUndo(s) || plan(s, proposed));
  if (bool(IsWindowEnabled(action)) != enable)
    EnableWindow(action, enable);
  auto caption = lease.live ? L"Restore delay" : L"Remove delay";
  wchar_t old[64]{};
  GetWindowTextW(action, old, 64);
  if (wcscmp(old, caption))
    SetWindowTextW(action, caption);
}
bool restore() {
  if (!lease.live)
    return true;
  scan();
  if (!ready)
    return false;
  if (!lease.live)
    return true;
  if (!setState(lease.applied, lease.before))
    return false;
  lease.live = false;
  scan();
  repaint();
  return ready && current == lease.before;
}
void change() {
  State initial = current, target{};
  if (lease.live) {
    if (!restore())
      MessageBoxW(win,
                  L"Restore could not be verified. Check FilterKeysSetter or "
                  L"sign out of Windows to reload your saved settings.",
                  title, MB_ICONWARNING);
    return;
  }
  if (!ready || !plan(initial, target))
    return;
  wstring msg =
      L"Reduce the Windows key acceptance delay from " +
      to_wstring(initial.wait) +
      L" ms to 0 ms for this session?\n\nThis affects all apps. Keep your "
      L"delay if you rely on Slow Keys. Leave Keyboard Engine open. Closing "
      L"normally restores the delay unless settings change elsewhere.\n\nAvoid "
      L"changing FilterKeysSetter during this step.";
  if (MessageBoxW(win, msg.c_str(), title,
                  MB_YESNO | MB_DEFBUTTON2 | MB_ICONQUESTION) != IDYES)
    return;
  if (!setState(initial, target)) {
    scan();
    MessageBoxW(win,
                L"Windows rejected the request or your settings changed. "
                L"Review the current values.",
                title, MB_ICONWARNING);
    return;
  }
  external = false;
  lease.start(initial, target);
  scan();
  repaint();
  if (!ready || !lease.live)
    MessageBoxW(
        win,
        L"Could not verify the requested values. Check FilterKeysSetter. "
        L"Signing out reloads saved Windows settings.",
        title, MB_ICONWARNING);
}
void box(HDC dc, int x, int y, int w, int h, int r, COLORREF color) {
  auto b = CreateSolidBrush(color);
  auto ob = SelectObject(dc, b);
  auto op = SelectObject(dc, GetStockObject(NULL_PEN));
  RoundRect(dc, px(x), px(y), px(x + w), px(y + h), px(r * 2), px(r * 2));
  SelectObject(dc, op);
  SelectObject(dc, ob);
  DeleteObject(b);
}
void label(HDC dc, int x, int y, int w, int h, const wstring &str, int size,
           COLORREF c, int weight = 400, UINT align = DT_LEFT) {
  HFONT f =
      CreateFontW(-px(size), 0, 0, 0, weight, FALSE, FALSE, FALSE,
                  DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
  auto old = SelectObject(dc, f);
  SetBkMode(dc, TRANSPARENT);
  SetTextColor(dc, c);
  RECT rc{px(x), px(y), px(x + w), px(y + h)};
  DrawTextW(dc, str.c_str(), -1, &rc,
            align | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
  SelectObject(dc, old);
  DeleteObject(f);
}
wstring ms(unsigned val) { return to_wstring(val) + L" ms"; }
void draw(HDC dc) {
  box(dc, 0, 0, 620, 650, 0, bg);
  DrawIconEx(dc, px(24), px(6), logo, px(60), px(60), 0, nullptr, DI_NORMAL);
  label(dc, 96, 15, 320, 42, title, 25, ink, 700);
  label(dc, 422, 16, 170, 40, L"Created by K", 15, sub, 600, DT_RIGHT);
  box(dc, 24, 74, 572, 152, 16, white);
  label(dc, 46, 89, 347, 33,
        game.process && game.activations
            ? L"Minecraft Java   /   " + to_wstring(game.activations) +
                  (game.activations == 1 ? L" activation" : L" activations")
            : L"Minecraft Java",
        21, ink, 700);
  label(dc, 46, 127, 524, 23, game.note, 14, game.process ? accent : sub, 500);
  box(dc, 46, 161, 528, 1, 0, bg);
  label(dc, 46, 174, 355, 34, screenInfo, 14, sub, 500);
  box(dc, 24, 238, 572, 155, 16, white);
  bool on = ready && (current.flags & FKF_FILTERKEYSON);
  State p{};
  wstring status = !ready             ? L"Settings unavailable"
                   : lease.live       ? L"Delay removed"
                   : !on              ? L"Filter Keys is off"
                   : current.bounce   ? L"Bounce Keys is on"
                   : !current.wait    ? L"No acceptance delay"
                   : plan(current, p) ? L"Acceptance delay detected"
                                      : L"Custom settings";
  label(dc, 46, 253, 360, 32, status, 19, ink, 650);
  label(dc, 46, 290, 524, 26,
        !ready ? L"Read failed. Tuning is paused."
        : external
            ? L"External change detected. Your newer settings take priority."
        : lease.live ? L"Temporary change. Keep this app open while you play."
        : !on ? L"No active Filter Keys delay. Saved values are inactive."
        : current.bounce
            ? L"Repeated taps may be ignored. Your filter is preserved."
        : !current.wait
            ? L"Windows accepts the first press without a Filter Keys wait."
            : L"Repeat speed and delay will stay as configured.",
        14, sub);
  const wchar_t *captions[] = {L"First press", L"Repeat delay",
                               L"Repeat interval", L"Bounce"};
  unsigned values[] = {current.wait, current.delay, current.repeat,
                       current.bounce};
  for (int i = 0; i < 4; i++) {
    int x = 46 + i * 134;
    label(dc, x, 328, 130, 20, captions[i], 13, sub);
    label(dc, x, 349, 130, 30, ready ? ms(values[i]) : L"\u2014", 19,
          on ? ink : sub, 600);
  }
  box(dc, 24, 406, 572, 182, 16, white);
  label(dc, 46, 419, 250, 28, L"Key test", 18, ink, 600);
  label(dc, 160, 419, 412, 28, L"Press the keys below with this window active.",
        14, sub, 400, DT_RIGHT);
  for (int i = 0; i < 10; i++) {
    int x = 46 + 53 * i, y = 459 + (held[i] ? 3 : 0);
    box(dc, x, y, 46, 38, 7, held[i] ? accent : RGB(235, 236, 241));
    label(dc, x, y, 46, 38, wstring(1, keys[i]), 16, held[i] ? white : ink, 600,
          DT_CENTER);
  }
  label(dc, 46, 504, 430, 35,
        to_wstring(taps) + L" presses     " + to_wstring(ups) +
            L" releases     Last hold: " + (ups ? ms(last) : L"\u2014"),
        14, sub);
  label(dc, 46, 541, 526, 28,
        L"Peak held: " + to_wstring(peak) + L"     /     " + transition +
            L"     /     Tap timing only",
        14, sub);
  label(dc, 28, 598, 420, 36, L"\u00a9 2026 K   /   v2.0.0   /   Offline", 13,
        sub);
}
void input(UINT msg, WPARAM key, LPARAM flags, DWORD time) {
  for (int i = 0; i < 10; i++)
    if (key == WPARAM(keys[i])) {
      if (msg == WM_KEYDOWN && !(flags & (1L << 30)) && !held[i]) {
        held[i] = true;
        down[i] = time;
        ++taps;
        peak = std::max(peak, unsigned(std::count(held, held + 10, true)));
        if (previous >= 0 && previous != i) {
          auto elapsed = switchGap(time, previousTime);
          transition = elapsed < 2000
                           ? wstring(1, keys[previous]) + L" \u2192 " +
                                 wstring(1, keys[i]) + L"  " + ms(elapsed)
                           : L"Try C then V";
        }
        previous = i;
        previousTime = time;
      } else if (msg == WM_KEYUP && held[i]) {
        held[i] = false;
        last = time - down[i];
        ++ups;
      } else
        return;
      repaint();
      return;
    }
}
void clearKeys() {
  previous = -1;
  for (bool &v : held)
    v = false;
  repaint();
}
LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT: {
    PAINTSTRUCT ps{};
    auto dest = BeginPaint(h, &ps);
    auto dc = CreateCompatibleDC(dest);
    auto bmp = CreateCompatibleBitmap(dest, px(620), px(650));
    auto old = SelectObject(dc, bmp);
    draw(dc);
    BitBlt(dest, 0, 0, px(620), px(650), dc, 0, 0, SRCCOPY);
    SelectObject(dc, old);
    DeleteObject(bmp);
    DeleteDC(dc);
    EndPaint(h, &ps);
    return 0;
  }
  case WM_DRAWITEM: {
    auto d = reinterpret_cast<DRAWITEMSTRUCT *>(l);
    if (d->CtlType != ODT_BUTTON)
      break;
    bool primary = (d->hwndItem == action || d->hwndItem == mode),
         disabled = d->itemState & ODS_DISABLED;
    int width = primary || d->hwndItem == display ? 164 : 96,
        height = primary ? 38 : 32;
    wchar_t text[64]{};
    GetWindowTextW(d->hwndItem, text, 64);
    box(d->hDC, 0, 0, width, height, 8,
        disabled                      ? RGB(238, 239, 243)
        : d->itemState & ODS_SELECTED ? RGB(112, 98, 180)
        : primary                     ? accent
                                      : RGB(228, 227, 238));
    label(d->hDC, 0, 0, width, height, text, 14,
          disabled                                   ? sub
          : primary || (d->itemState & ODS_SELECTED) ? white
                                                     : ink,
          600, DT_CENTER);
    if (d->itemState & ODS_FOCUS) {
      RECT r = d->rcItem;
      InflateRect(&r, -4, -4);
      DrawFocusRect(d->hDC, &r);
    }
    return TRUE;
  }
  case WM_TIMER:
    if (w == 1)
      scan();
    if (w == 2)
      gameUpdate();
    return 0;
  case WM_EXITSIZEMOVE:
  case WM_DISPLAYCHANGE:
    if (win) {
      screenInfo = displayInfo(win);
      repaint();
    }
    return 0;
  case WM_ACTIVATE:
    if (LOWORD(w) == WA_INACTIVE)
      clearKeys();
    return 0;
  case WM_COMMAND:
    if (HIWORD(w) != BN_CLICKED)
      break;
    if ((HWND)l == mode) {
      toggleGame(h, game);
      gameUpdate();
      repaint();
    }
    if ((HWND)l == display) {
      if ((INT_PTR)ShellExecuteW(h, L"open", L"ms-settings:display-advanced",
                                 nullptr, nullptr, SW_SHOWNORMAL) <= 32)
        MessageBoxW(h, L"Open Settings > System > Display > Advanced display.",
                    title, MB_OK);
    }
    if ((HWND)l == action)
      change();
    if ((HWND)l == reset) {
      taps = ups = last = peak = 0;
      transition = L"Try C then V";
      clearKeys();
    }
    if ((HWND)l == about)
      MessageBoxW(
          h,
          L"Keyboard Engine 2.0.0\nCreated by K\n\n\u00a9 2026 K. All rights "
          L"reserved.\nPersonal use only. No redistribution, modification, "
          L"resale or false attribution without written permission from K, "
          L"subject to applicable law and GitHub terms. Provided as is. See "
          L"LICENSE in the repository.\n\nOnly the ten displayed keys are "
          L"tested while focused. Hold duration is the time between Windows "
          L"press and release messages, not hardware latency. No logs or "
          L"network access.",
          title, MB_OK);
    return 0;
  case WM_CLOSE:
    if (!game.stop() &&
        MessageBoxW(h,
                    L"Priority restore could not be verified. Restart "
                    L"Minecraft to reset it. Close anyway?",
                    title, MB_YESNO | MB_DEFBUTTON2 | MB_ICONWARNING) != IDYES)
      return 0;
    if (!restore() &&
        MessageBoxW(h,
                    L"Windows did not confirm restoration. Close anyway? Sign "
                    L"out to reload your saved settings.",
                    title, MB_YESNO | MB_DEFBUTTON2 | MB_ICONWARNING) != IDYES)
      return 0;
    DestroyWindow(h);
    return 0;
  case WM_DESTROY:
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProcW(h, m, w, l);
}
HWND button(int id, const wchar_t *text, int x, int y, int width, int height) {
  return CreateWindowW(L"BUTTON", text,
                       WS_VISIBLE | WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, px(x),
                       px(y), px(width), px(height), win, (HMENU)(INT_PTR)id,
                       GetModuleHandleW(nullptr), nullptr);
}
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR args, int show) {
  bool test = wcscmp(args, L"--self-test") == 0;
  auto mutex = CreateMutexW(nullptr, FALSE, L"Local\\K.KeyboardEngine.1");
  if (!mutex || GetLastError() == ERROR_ALREADY_EXISTS) {
    if (!test)
      MessageBoxW(nullptr, L"Keyboard Engine is already open or unavailable.",
                  title, MB_OK);
    return 1;
  }
  HDC screen = GetDC(nullptr);
  dpi = GetDeviceCaps(screen, LOGPIXELSY);
  ReleaseDC(nullptr, screen);
  RECT area{};
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
  if (area.bottom > area.top)
    dpi = std::min(dpi, int((area.bottom - area.top) * 96 / 725));
  logo = (HICON)LoadImageW(inst, MAKEINTRESOURCEW(1), IMAGE_ICON, px(60),
                           px(60), 0);
  WNDCLASSW wc{};
  wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
  wc.lpfnWndProc = proc;
  wc.hInstance = inst;
  wc.lpszClassName = L"KKeyboardEngine";
  wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  if (!logo || !RegisterClassW(&wc))
    return 2;
  DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
  RECT r{0, 0, px(620), px(650)};
  AdjustWindowRect(&r, style, FALSE);
  win = CreateWindowW(wc.lpszClassName, title, style, CW_USEDEFAULT,
                      CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
                      nullptr, nullptr, inst, nullptr);
  if (!win)
    return 3;
  action = button(101, L"Remove delay", 410, 250, 164, 38);
  reset = button(102, L"Reset", 478, 504, 96, 32);
  about = button(103, L"License", 498, 600, 96, 32);
  screenInfo = displayInfo(win);
  mode = button(104, L"Enable game mode", 410, 87, 164, 38);
  display = button(105, L"Display settings", 410, 175, 164, 32);
  if (!action || !reset || !about || !mode || !display)
    return 4;
  scan();
  ShowWindow(win, test ? SW_SHOWNOACTIVATE : show);
  UpdateWindow(win);
  if (test) {
    if (!ready || !IsWindowVisible(win))
      return 5;
    State original = current;
    input(WM_KEYDOWN, 'W', 0, 100);
    input(WM_KEYDOWN, 'W', 1L << 30, 125);
    input(WM_KEYUP, 'W', 0, 149);
    if (taps != 1 || ups != 1 || last != 49 || held[0])
      return 6;
    input(WM_KEYDOWN, 'C', 0, 300);
    input(WM_KEYDOWN, 'V', 0, 352);
    if (peak != 2 || transition.find(L"52 ms") == wstring::npos ||
        screenInfo.empty())
      return 9;
    clearKeys();
    if (held[4] || held[5] || previous != -1)
      return 10;
    SendMessageW(reset, BM_CLICK, 0, 0);
    if (taps || ups)
      return 7;
    SendMessageW(win, WM_CLOSE, 0, 0);
    State after{};
    return !IsWindow(win) && readState(after) && after == original ? 0 : 8;
  }
  if (!SetTimer(win, 1, 1500, nullptr) || !SetTimer(win, 2, 500, nullptr))
    return 11;
  MSG msg{};
  while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
    if ((msg.message == WM_KEYDOWN || msg.message == WM_KEYUP) &&
        (msg.hwnd == win || IsChild(win, msg.hwnd)))
      input(msg.message, msg.wParam, msg.lParam, msg.time);
    if (!IsDialogMessageW(win, &msg)) {
      TranslateMessage(&msg);
      DispatchMessageW(&msg);
    }
  }
  CloseHandle(mutex);
  return 0;
}
