<p align="center"><img src="Graphite.gif" width="190" alt="Graphite keyboard with a tapping Enter key"></p>

# Keyboard Engine

**Created by K** · Windows 11 x64 · Portable · Offline

[Download KeyboardEngine.exe](https://github.com/testmaster7/Keyboard-Engine/releases/latest/download/KeyboardEngine.exe) · [Releases and checksums](https://github.com/testmaster7/Keyboard-Engine/releases/latest)

Open the EXE as a normal user. No installation, account, startup task or service. This build is unsigned. Verify the SHA-256 against the release before opening. Leave Windows security protections enabled.

## How to use it

1. Check **First press**. If Filter Keys is off, displayed settings are inactive. If the active wait is already zero, there is nothing to remove.
2. If Windows requires holding keys before accepting them, **Remove delay** offers a temporary change to 0 ms. This applies across Windows. Keep your existing setting if you use Slow Keys for accessibility.
3. Keep the app open or minimized. Use **Restore delay** or close normally to restore your earlier values. If another utility changes them, its newer values take priority.
4. Try W, A, S, D, C, V, R, 1, 2 or 3 in the active window. Counts ignore automatic repeats. Changing windows clears held indicators. Last hold measures elapsed time between press and release messages, not physical keyboard latency. No input history is saved.

## Compatibility and recovery

The app reads the Windows FILTERKEYS structure, preserves repeat settings and flags, and skips Bounce Keys. It never enables Filter Keys. It calls SystemParametersInfo with zero persistence flags only after confirmation and for restoration. It compares all fields before writing and checks the result. Windows does not provide an atomic compare-and-set here. Finish changes in FilterKeysSetter before applying a change here. Do not adjust both simultaneously.

Keyboard Engine does not hook games, inject keystrokes, change timers or process priorities, install drivers, write registry keys directly, or control ExitLag. Simultaneous use with ExitLag and FilterKeysSetter on specific hardware has not been verified. If the app exits abnormally after a change, reapply your saved profile or save your work and sign out of Windows to reload saved settings.

This utility can remove an existing Windows acceptance wait. It cannot change mechanical switches, keyboard firmware, USB polling, game frame timing or network latency. No fixed speedup is promised.

## Build and test

Use Windows x64 with MinGW-w64 GCC, g++ and windres on PATH. Run `build.cmd`, then `start /wait "" KeyboardEngine.exe --self-test` in Command Prompt. Check `echo %errorlevel%` for zero. The smoke test opens the real window, checks input counters and reset, closes and verifies Filter Keys stayed unchanged. The policy tests exercise changes in memory.

[Windows FILTERKEYS documentation](https://learn.microsoft.com/windows/win32/api/winuser/ns-winuser-filterkeys) · [SystemParametersInfo](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-systemparametersinfow)

© 2026 K. [Personal use license](LICENSE). Source is available for review. Retain the author credit.
