@echo off
rem 第 2 期：一键构建并启动「C 服务 + Vue 前端」
rem 本脚本与 web/、server/ 同在 DataStructureProject 目录下
setlocal
set ROOT=%~dp0
cd /d "%ROOT%"

if not exist "build\ds_server.exe" (
  echo [1/3] Building C server ...
  cmake -S . -B build -G "MinGW Makefiles"
  if errorlevel 1 goto :error
  cmake --build build --target ds_server
  if errorlevel 1 goto :error
) else (
  echo [1/3] C server already built.
)

if not exist "%ROOT%web\dist\index.html" (
  echo [2/3] Building frontend ...
  pushd "%ROOT%web"
  if not exist node_modules call npm install
  if errorlevel 1 (
    popd
    goto :error
  )
  call npm run build
  if errorlevel 1 (
    popd
    goto :error
  )
  popd
) else (
  echo [2/3] Frontend dist already built.
)

echo [3/3] Starting http://127.0.0.1:8080
start "" "http://127.0.0.1:8080"
build\ds_server.exe --port 8080
exit /b 0

:error
echo Build failed, please check the log above.
exit /b 1
