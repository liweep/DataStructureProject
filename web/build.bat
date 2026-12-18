@echo off
rem One-click build for the web frontend: npm install (first run) + vite build -> dist
setlocal
cd /d "%~dp0"

where npm >nul 2>nul
if errorlevel 1 (
  echo [ERROR] npm not found. Please install Node.js 18+ first.
  exit /b 1
)

if not exist node_modules (
  echo [1/2] Installing dependencies ...
  call npm install
  if errorlevel 1 goto :error
) else (
  echo [1/2] Dependencies already installed.
)

echo [2/2] Building dist ...
call npm run build
if errorlevel 1 goto :error

echo.
echo Build finished: %~dp0dist
exit /b 0

:error
echo.
echo [ERROR] Build failed, check the log above.
exit /b 1
