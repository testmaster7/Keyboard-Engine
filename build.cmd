@echo off
setlocal
cd /d "%~dp0"
g++ -std=c++17 -Wall -Wextra -Werror tests.cpp -o checks.exe || exit /b 1
checks.exe || exit /b 1
windres app.rc -O coff -o app.o || exit /b 1
g++ -std=c++17 -O2 -Wall -Wextra -Werror -static -municode -mwindows -s -Wl,--no-insert-timestamp main.cpp app.o -lgdi32 -luser32 -o KeyboardEngine.exe || exit /b 1
