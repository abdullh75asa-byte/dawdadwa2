@echo off
setlocal
chcp 437 >nul
cd /d "%~dp0"
set LOG=%~dp0build_log.txt
echo ==== build %DATE% %TIME% ==== > "%LOG%"

echo [1/5] Checking Visual Studio...
set "VSW=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VS="
if exist "%VSW%" for /f "tokens=*" %%i in ('"%VSW%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set "VS=%%i"
if not defined VS (
  echo [!] Visual Studio 2022/2026 with C++ is NOT installed.
  pause & exit /b 1
)

echo [2/5] Locating CMake...
set "CMAKE="
where cmake >nul 2>&1 && set "CMAKE=cmake"
if not defined CMAKE if exist "%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" set "CMAKE=%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if not defined CMAKE (echo [!] CMake not found & pause & exit /b 1)

echo [3/5] Fetching libraries...
if exist third_party rd /s /q third_party
mkdir third_party
set PS=powershell -NoProfile -ExecutionPolicy Bypass -Command
%PS% "Invoke-WebRequest 'https://github.com/ocornut/imgui/archive/refs/tags/v1.91.8.zip' -OutFile 'd1.zip'; Expand-Archive 'd1.zip' -DestinationPath 'third_party' -Force" >> "%LOG%" 2>&1
%PS% "Invoke-WebRequest 'https://github.com/TsudaKageyu/minhook/archive/refs/tags/v1.3.4.zip' -OutFile 'd2.zip'; Expand-Archive 'd2.zip' -DestinationPath 'third_party' -Force" >> "%LOG%" 2>&1
%PS% "Invoke-WebRequest 'https://raw.githubusercontent.com/nlohmann/json/v3.11.3/single_include/nlohmann/json.hpp' -OutFile 'third_party\json.hpp'" >> "%LOG%" 2>&1

if not exist "third_party\imgui-1.91.8" (echo [!] imgui download failed & pause & exit /b 1)
if not exist "third_party\minhook-1.3.4" (echo [!] minhook download failed & pause & exit /b 1)
if not exist "third_party\json.hpp" (echo [!] json download failed & pause & exit /b 1)

ren "third_party\imgui-1.91.8" "imgui"
ren "third_party\minhook-1.3.4" "minhook"
mkdir third_party\json
move /y "third_party\json.hpp" "third_party\json\json.hpp" >nul
del /q d1.zip d2.zip 2>nul

echo [4/5] Configure...
if exist build rd /s /q build
"%CMAKE%" -B build -A x64 >> "%LOG%" 2>&1
if errorlevel 1 (echo [!] Configure failed - see build_log.txt & pause & exit /b 1)

echo [5/5] Build...
"%CMAKE%" --build build --config Release >> "%LOG%" 2>&1
if errorlevel 1 (echo [!] Build failed - see build_log.txt & pause & exit /b 1)

echo.
echo [OK] Done. Output in build\Release
dir /b build\Release\*.dll build\Release\*.exe
pause