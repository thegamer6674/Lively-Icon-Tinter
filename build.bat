@echo off
rem Builds LivelyIconTinter.exe and RestoreIcons.exe with MinGW-w64 (g++ and windres must be on PATH).
rem   build.bat          normal build
rem   build.bat admin    build the tinter so that it always asks for administrator rights (UAC prompt)
setlocal
cd /d "%~dp0"

set RC=app.rc
if /i "%~1"=="admin" set RC=app_admin.rc

rem A running copy locks the exe, so stop it first (harmless if it is not running)
taskkill /F /IM LivelyIconTinter.exe >nul 2>&1

echo [1/3] Compiling resources (%RC%)...
windres %RC% -O coff -o app_res.o || goto :fail

echo [2/3] Building LivelyIconTinter.exe...
g++ -std=c++17 -O2 -municode -mwindows -static LivelyIconTinter.cpp app_res.o -lgdiplus -lshell32 -lole32 -luuid -lgdi32 -luser32 -o LivelyIconTinter.exe || goto :fail

echo [3/3] Building RestoreIcons.exe...
windres app.rc -O coff -o app_res_plain.o || goto :fail
g++ -std=c++17 -O2 -municode -mwindows -static RestoreIcons.cpp app_res_plain.o -lshell32 -lole32 -luuid -luser32 -o RestoreIcons.exe || goto :fail

echo.
echo Build OK.
goto :eof

:fail
echo.
echo Build FAILED.
exit /b 1
