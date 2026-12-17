@echo off
setlocal

rem ==========================================================
rem  build.bat  -  one-click build for DataStructureProject
rem  Double-click this file, or run:  build.bat
rem  Optional argument: auto  (used by run.bat, no pause at end)
rem ==========================================================

if /i "%~1"=="auto" (set "AUTO=1") else (set "AUTO=0")
set "RC=0"

cd /d "%~dp0"
if errorlevel 1 (
    echo [ERROR] Cannot enter script folder: %~dp0
    set "RC=1"
    goto end
)

echo ============================================
echo   Build DataStructureProject
echo ============================================
echo   Folder: %CD%
echo.

where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] cmake not found in PATH.
    echo         Install CMake, add it to PATH, then reopen the window.
    set "RC=1"
    goto end
)

where gcc >nul 2>nul
if errorlevel 1 (
    echo [WARN] gcc not found in PATH. CMake may fail to find a compiler.
    echo.
)

if not exist "build\CMakeCache.txt" (
    echo [1/2] First build: generating CMake project...
    cmake -S . -B build -G "MinGW Makefiles"
    if errorlevel 1 (
        echo.
        echo [INFO] MinGW Makefiles generator not available, retry with default.
        cmake -S . -B build
    )
    if not exist "build\CMakeCache.txt" (
        echo.
        echo [ERROR] CMake configure failed. See messages above.
        set "RC=1"
        goto end
    )
) else (
    echo [1/2] build folder exists, skip configure.
)

echo.
echo [2/2] Compiling...
cmake --build build
if errorlevel 1 (
    echo.
    echo [ERROR] Compile failed. See messages above.
    set "RC=1"
    goto end
)

echo.
if not exist "build\ds_app.exe" (
    echo [ERROR] build\ds_app.exe was not generated.
    set "RC=1"
    goto end
)

echo BUILD OK
echo   program : build\ds_app.exe
echo   tests   : ctest --test-dir build
echo   run     : double-click run.bat

:end
if "%AUTO%"=="0" (
    echo.
    pause
)
exit /b %RC%
