<p align="center"><img src="Graphite.gif" width="190" alt="Graphite keyboard with a tapping Enter key"></p>

# Keyboard Engine

**Created by K** · Windows 11 x64 · Portable · Offline

[Download KeyboardEngine.exe](https://github.com/testmaster7/Keyboard-Engine/releases/latest/download/KeyboardEngine.exe) · [Releases and checksums](https://github.com/testmaster7/Keyboard-Engine/releases/latest)

Open the EXE as a normal user. No installation, account, startup task or service. This build is unsigned. Verify the SHA-256 against the release before opening. Leave Windows security protections enabled.

## Minecraft Java

1. Close older versions of Keyboard Engine. Start Minecraft Java and get to its main menu. Open Keyboard Engine and select **Enable game mode**.
2. Check that the name and process ID belong to your game before confirming. Detection accepts a single visible Java GLFW30 or LWJGL window. Custom launchers can use other names or classes. Close any extra Java games first.
3. Return to Minecraft and leave Keyboard Engine running. While the selected game is in front, the utility requests Above Normal CPU priority. Switching away returns it to Normal. The activation count records successful switches to Above Normal. Focus is checked every half second, subject to Windows scheduling.
4. Compare the same scene with and without the mode, using the same FPS cap and recording setup. Keep it only if frame pacing improves and audio and recording stay smooth. **Turn off** or close normally to end the session. If Keyboard Engine exits unexpectedly, restart Minecraft to clear any change.

The mode can help when other programs compete for CPU time. It can also make competing tasks less responsive. Games already at a different priority are skipped. If the utility observes another priority change it stops managing that process. Windows has no atomic priority ownership check, so avoid two tools managing game priority at once. No High or Realtime mode, processor affinity edits, power plan changes or global timer tweaks.

## Display and key timing

Put this window on the monitor you use for the game. **Display settings** opens Windows Advanced Display. The app shows the desktop refresh interval and flags a faster progressive 32-bit mode if listed for the same resolution. Check the options Windows offers for your display. The app never changes the display mode. A refresh interval is only one component of input-to-screen time.

Try the C and V keys in succession. The arrow shows the elapsed time between two different key presses within two seconds using Windows message timestamps. Peak held counts simultaneous keys among the ten shown. These are measures of your taps in this window, not game or device latency.

## Filter Keys

1. Check **First press**. If Filter Keys is off, displayed settings are inactive. If the active wait is already zero, there is nothing to remove.
2. If Windows requires holding keys before accepting them, **Remove delay** offers a temporary change to 0 ms. This applies across Windows. Keep your existing setting if you use Slow Keys for accessibility.
3. Keep the app open or minimized. Use **Restore delay** or close normally to restore your earlier values. If another utility changes them, its newer values take priority.
4. Try W, A, S, D, C, V, R, 1, 2 or 3 in the active window. Counts ignore automatic repeats. Changing windows clears held indicators. Last hold measures elapsed time between press and release messages, not physical keyboard latency. No input history is saved.

## Compatibility and recovery

The app reads the Windows FILTERKEYS structure, preserves repeat settings and flags, and skips Bounce Keys. It never enables Filter Keys. It calls SystemParametersInfo with zero persistence flags only after confirmation and for restoration. It compares all fields before writing and checks the result. Windows does not provide an atomic compare-and-set here. Finish changes in FilterKeysSetter before applying a change here. Do not adjust both simultaneously.

Keyboard Engine does not hook games, inject keystrokes, change timers or process priorities, install drivers, write registry keys directly, or control ExitLag. Simultaneous use with ExitLag and FilterKeysSetter on specific hardware has not been verified. If the app exits abnormally after a change, reapply your saved profile or save your work and sign out of Windows to reload saved settings.

This utility can remove an existing Windows acceptance wait. It cannot change mechanical switches, keyboard firmware, USB polling, game frame timing or network latency. No fixed speedup is promised.

## Build and test

Use Windows x64 with MinGW-w64 GCC, g++ and windres on PATH. Run `build.cmd`, then `start /wait "" KeyboardEngine.exe --self-test` in Command Prompt. Check `echo %errorlevel%` for zero. The smoke test opens the real window, checks input counters and reset, closes and verifies Filter Keys stayed unchanged. The policy tests exercise changes in memory. The separate runner.cpp integration test is for disposable GitHub-hosted Windows runners only. It exercises priority changes on itself and a temporary Filter Keys round trip. It is excluded from the distributed executable.

[Windows FILTERKEYS documentation](https://learn.microsoft.com/windows/win32/api/winuser/ns-winuser-filterkeys) · [SystemParametersInfo](https://learn.microsoft.com/windows/win32/api/winuser/nf-winuser-systemparametersinfow)

© 2026 K. [Personal use license](LICENSE). Source is available for review. Retain the author credit.
