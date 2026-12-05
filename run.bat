@echo off
cd /d "%~dp0"

if not exist "build\Release\AryaInjector.exe" (
  echo [!] الملفات مش مبنية. ببني الاول...
  call build.bat
  if not exist "build\Release\AryaInjector.exe" (
    echo [!] البناء فشل. شوف build_log.txt
    pause & exit /b 1
  )
)

if not exist "build\Release\AryaOverlay.dll" (
  echo [!] الـ DLL مش موجود. شوف build_log.txt
  pause & exit /b 1
)

start "" "%~dp0build\Release\AryaInjector.exe" "%~dp0build\Release\AryaOverlay.dll"
timeout /t 3 >nul