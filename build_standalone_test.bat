@echo off
REM Optional: builds a normal .exe version so you can test the sound without FL Studio.
setlocal
cd /d "%~dp0"
set "CMAKE=cmake"
where cmake >nul 2>nul
if not %errorlevel%==0 set "CMAKE=C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
"%CMAKE%" -S . -B build -G "Visual Studio 17 2022" -A x64
"%CMAKE%" --build build --config Release --target MCKRainbowKickEngine_Standalone --parallel
echo.
echo Standalone app: %~dp0build\MCKRainbowKickEngine_artefacts\Release\Standalone\MCK RAINBOW KICK ENGINE.exe
pause
