@echo off
setlocal
cd /d "%~dp0"
net session >nul 2>&1
if not %errorlevel%==0 (
  echo.
  echo This needs Administrator rights.
  echo Close this window, then RIGHT-CLICK install_vst3.bat and choose "Run as administrator".
  echo.
  pause
  exit /b 1
)
set "SRC=%~dp0build\MCKRainbowKickEngine_artefacts\Release\VST3\MCK RAINBOW KICK ENGINE.vst3"
set "DST=%CommonProgramFiles%\VST3\MCK RAINBOW KICK ENGINE.vst3"
if not exist "%SRC%" (
  echo The built plugin was not found. Run build.bat first.
  pause
  exit /b 1
)
echo Copying plugin to %CommonProgramFiles%\VST3 ...
xcopy "%SRC%" "%DST%\" /E /I /Y >nul
if errorlevel 1 (
  echo Copy failed.
  pause
  exit /b 1
)
echo.
echo Installed: %DST%
echo Now open FL Studio and re-scan plugins (see INSTALL_GUIDE.txt, step 7).
pause
