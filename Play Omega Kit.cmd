@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Omega Kit 2 - Arma Reforger
set "STEAMROOT=%ProgramFiles(x86)%\Steam"
set "GAME=%STEAMROOT%\steamapps\common\Arma Reforger"
set "MODS=%~dp0Mods"
set "SAVES=%USERPROFILE%\Documents\My Games\ArmaReforger-OmegaKit"
if not exist "%GAME%\ArmaReforgerSteam.exe" (
  echo Arma Reforger was not found in the main Steam library.
  echo Set GAME in this launcher to the directory containing ArmaReforgerSteam.exe.
  goto problem
)
if not exist "%MODS%\OmegaKit\Scripts\Game\OK_Kit.c" (
  echo Keep the launcher and Mods folder together. If using the ZIP, extract it first.
  goto problem
)
tasklist /FI "IMAGENAME eq ArmaReforgerSteam.exe" /NH | findstr /I /C:"ArmaReforgerSteam.exe" >nul
if not errorlevel 1 (
  echo Exit the running game before starting Omega Kit.
  goto problem
)
tasklist /FI "IMAGENAME eq steam.exe" /NH | findstr /I /C:"steam.exe" >nul
if errorlevel 1 start "" "%STEAMROOT%\steam.exe" -silent
echo Waiting for Steam. Sign in if prompted.
set /a TRIES=0 >nul
:waitForSteam
set "ACTIVE="
for /f "tokens=3" %%S in ('reg query "HKCU\Software\Valve\Steam\ActiveProcess" /v ActiveUser 2^>nul ^| findstr /I "REG_DWORD"') do set "ACTIVE=%%S"
if defined ACTIVE if /I not "%ACTIVE%"=="0x0" goto launch
set /a TRIES+=1 >nul
if %TRIES% GEQ 90 (
  echo Start Steam and sign in, then run this launcher again.
  goto problem
)
timeout /t 2 /nobreak >nul
goto waitForSteam
:launch
if not exist "%SAVES%\" mkdir "%SAVES%"
if not exist "%SAVES%\" goto problem
echo Choose Campaign and open Operation Omega. Press F8 for the kit and F9 for the map.
start "Arma Reforger" /D "%GAME%" "%GAME%\ArmaReforgerSteam.exe" -profile "%SAVES%" -backendLocalStorage -addonsDir "%MODS%" -addons 72EF9596CA7BD813
if errorlevel 1 goto problem
exit /b 0
:problem
pause
exit /b 1
