@echo off
rem Local co-op on one PC: 2-4 windows of Diablo: The Horror, tiled on the screen. See tools\local-coop.ps1 for what it does and how to play.
rem   "Horror Local Co-op.bat"          asks how many players
rem   "Horror Local Co-op.bat" 3        3 players
rem   "Horror Local Co-op.bat" stop     closes every co-op window
rem Scroll Lock = focus lock off/on (the launcher locks the keyboard and mouse to window 1 once every window is in the game)
cd /d "%~dp0"
if /i "%~1"=="stop" (
  powershell -NoProfile -ExecutionPolicy Bypass -File "tools\local-coop.ps1" -Stop
  pause
  exit /b
)
set N=%~1
if "%N%"=="" set /p N=How many players on this PC (2-4) [2]:
if "%N%"=="" set N=2
powershell -NoProfile -ExecutionPolicy Bypass -File "tools\local-coop.ps1" -Players %N%
if errorlevel 1 pause
