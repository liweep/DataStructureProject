@echo off
setlocal

rem ==========================================================
rem  run.bat  -  one-click run for the music library program
rem  Double-click this file. It builds first if not built yet.
rem ==========================================================

rem --- switch console to UTF-8 so the Chinese output shows correctly ---
for /f "tokens=2 delims=:" %%c in ('chcp') do set "OLDCP=%%c"
set "OLDCP=%OLDCP: =%"
chcp 65001 >nul

cd /d "%~dp0"
if errorlevel 1 (
    echo [ERROR] Cannot enter script folder: %~dp0
    pause
    exit /b 1
)

if not exist "build\ds_app.exe" (
    echo Not built yet, running build.bat first...
    echo.
    call "%~dp0build.bat" auto
    if not exist "build\ds_app.exe" (
        echo.
        echo [ERROR] Build failed, cannot run.
        echo         Double-click build.bat to see the details.
        pause
        exit /b 1
    )
    echo.
)

"build\ds_app.exe"
set "EXITCODE=%ERRORLEVEL%"

echo.
echo Program exited, code = %EXITCODE%
if not "%EXITCODE%"=="0" (
    echo Non-zero code usually means data file load or init failed.
)
echo.

rem --- restore original console code page ---
if defined OLDCP chcp %OLDCP% >nul

pause
exit /b %EXITCODE%
