@echo off
setlocal
cd /d "%~dp0"
title Building MCK RAINBOW KICK ENGINE
echo ============================================================
echo   MCK RAINBOW KICK ENGINE  -  build script
echo   First build downloads JUCE and takes about 5-15 minutes.
echo ============================================================
echo.

set "CMAKE=cmake"
where cmake >nul 2>nul
if %errorlevel%==0 goto havecmake
set "CMAKE=C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if exist "%CMAKE%" goto havecmake
set "CMAKE=C:\Program Files\Microsoft Visual Studio\2022\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if exist "%CMAKE%" goto havecmake
echo ERROR: CMake was not found.
echo Install Visual Studio 2022 with "Desktop development with C++"
echo (it includes CMake) or install CMake from https://cmake.org/download/
pause
exit /b 1

:havecmake
echo Using CMake: %CMAKE%
echo.
echo [1/2] Configuring project...
"%CMAKE%" -S . -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 goto failed

echo.
echo [2/2] Compiling VST3 (Release)...
"%CMAKE%" --build build --config Release --target MCKRainbowKickEngine_VST3 --parallel
if errorlevel 1 goto failed

echo.
echo ============================================================
echo   SUCCESS!
echo   Your plugin is here:
echo   %~dp0build\MCKRainbowKickEngine_artefacts\Release\VST3\MCK RAINBOW KICK ENGINE.vst3
echo.
echo   Next: right-click install_vst3.bat and choose "Run as administrator"
echo ============================================================
pause
exit /b 0

:failed
echo.
echo ************************************************************
echo   BUILD FAILED. Scroll up and read the first line containing
echo   the word "error". Copy it and send it to me and I will fix it.
echo ************************************************************
pause
exit /b 1
