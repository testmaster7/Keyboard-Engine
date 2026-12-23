// Copyright 2026 K. One game handle, no hooks or persistent changes.
#pragma once
#include "policy.h"
#include <string>
#include <windows.h>
struct Session {
  HANDLE process = nullptr;
  HWND window = nullptr;
  bool raised = false;
  unsigned activations = 0;
  const wchar_t *note = L"Open Minecraft Java, then enable game mode.";
  void release(const wchar_t *reason) {
    if (process)
      CloseHandle(process);
    process = nullptr;
    window = nullptr;
    raised = false;
    note = reason;
  }
  bool sync(bool focused) {
    if (!process)
      return true;
    if (WaitForSingleObject(process, 0) == WAIT_OBJECT_0) {
      release(L"Minecraft closed. Game mode is off.");
      return true;
    }
    DWORD current = GetPriorityClass(process);
    if (!current) {
      note = L"Could not check priority. Turn off or restart the game.";
      return false;
    }
    Priority observed = current == NORMAL_PRIORITY_CLASS ? Priority::normal
                        : current == ABOVE_NORMAL_PRIORITY_CLASS
                            ? Priority::above
                            : Priority::other;
    Step step = gameStep(raised, focused, observed);
    if (step == Step::stop) {
      release(L"Another priority setting detected. Game mode stopped.");
      return true;
    }
    if (step == Step::keep) {
      note = raised ? L"Above Normal while Minecraft is in front."
                    : L"Ready. Switch to Minecraft to activate.";
      return true;
    }
    bool up = step == Step::raise;
    DWORD next = up ? ABOVE_NORMAL_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS;
    // Never overwrite an observed change between deciding and writing.
    if (GetPriorityClass(process) != current) {
      note = L"Priority changed. Checking again.";
      return false;
    }
    if (!SetPriorityClass(process, next)) {
      if (up)
        release(L"Windows declined the change. Game mode is off.");
      else
        note = L"Restore failed. Turn off or restart the game.";
      return false;
    }
    raised = up;
    DWORD verify = GetPriorityClass(process);
    if (!verify) {
      note = L"Could not verify priority. Turn off or restart the game.";
      return false;
    }
    if (verify != next) {
      release(L"Priority changed elsewhere. Game mode stopped.");
      return false;
    }
    if (up)
      ++activations;
    note = up ? L"Above Normal while Minecraft is in front."
              : L"Ready. Switch to Minecraft to activate.";
    return true;
  }
  bool stop() {
    if (!sync(false) && process)
      return false;
    if (process)
      release(L"Game mode off. Normal priority restored.");
    return true;
  }
  void poll() {
    if (!process)
      return;
    DWORD pid = 0;
    if (!window || !GetWindowThreadProcessId(window, &pid) ||
        pid != GetProcessId(process)) {
      stop();
      return;
    }
    sync(GetForegroundWindow() == window && !IsIconic(window));
  }
};
inline bool javaGame(HWND h, HANDLE p) {
  wchar_t cls[80]{}, path[2048]{};
  DWORD len = 2048, pid = 0;
  if (!IsWindowVisible(h) || !GetWindowThreadProcessId(h, &pid) ||
      pid != GetProcessId(p) || !GetClassNameW(h, cls, 80))
    return false;
  if (wcscmp(cls, L"GLFW30") && wcscmp(cls, L"LWJGL"))
    return false;
  if (!QueryFullProcessImageNameW(p, 0, path, &len))
    return false;
  const wchar_t *exe = wcsrchr(path, L'\\');
  return exe &&
         (!_wcsicmp(exe + 1, L"javaw.exe") || !_wcsicmp(exe + 1, L"java.exe"));
}
struct Match {
  HWND window = nullptr;
  DWORD pid = 0;
  int count = 0;
};
inline BOOL CALLBACK findGame(HWND h, LPARAM arg) {
  if (!IsWindowVisible(h))
    return TRUE;
  wchar_t cls[80]{};
  if (!GetClassNameW(h, cls, 80) ||
      (wcscmp(cls, L"GLFW30") && wcscmp(cls, L"LWJGL")))
    return TRUE;
  DWORD pid = 0;
  GetWindowThreadProcessId(h, &pid);
  HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
  if (p) {
    if (javaGame(h, p)) {
      auto &m = *reinterpret_cast<Match *>(arg);
      m.window = h;
      m.pid = pid;
      m.count++;
    }
    CloseHandle(p);
  }
  return TRUE;
}
inline void toggleGame(HWND owner, Session &game) {
  if (game.process) {
    game.stop();
    return;
  }
  Match m{};
  EnumWindows(findGame, reinterpret_cast<LPARAM>(&m));
  if (m.count != 1) {
    game.note = m.count ? L"Keep one Java game window open, then try again."
                        : L"No Java game found. Start Minecraft and try again.";
    return;
  }
  HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION |
                             PROCESS_SET_INFORMATION | SYNCHRONIZE,
                         FALSE, m.pid);
  if (!p) {
    game.note = L"Windows blocked access. No changes made.";
    return;
  }
  if (!javaGame(m.window, p) || GetPriorityClass(p) != NORMAL_PRIORITY_CLASS) {
    CloseHandle(p);
    game.note = L"Game unavailable or already managed. Left unchanged.";
    return;
  }
  wchar_t name[140]{};
  GetWindowTextW(m.window, name, 140);
  auto msg =
      std::wstring(L"Is this your Minecraft Java window?\n\n") + name +
      L"   (PID " + std::to_wstring(m.pid) +
      L")\n\nGive it Above Normal CPU priority only while it is in front? This "
      L"may help under CPU load or slow other programs. Stop if audio or frame "
      L"pacing gets worse.\n\nNormal priority returns when you switch away or "
      L"turn this off. Restart the game if the utility closes unexpectedly.";
  if (MessageBoxW(owner, msg.c_str(), L"Keyboard Engine",
                  MB_YESNO | MB_DEFBUTTON2 | MB_ICONQUESTION) == IDYES &&
      javaGame(m.window, p) && GetPriorityClass(p) == NORMAL_PRIORITY_CLASS) {
    game.activations = 0;
    game.process = p;
    game.window = m.window;
    game.poll();
  } else {
    CloseHandle(p);
    game.note = L"Game mode off. No changes made.";
  }
}
