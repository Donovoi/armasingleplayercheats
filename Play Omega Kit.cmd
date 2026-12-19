@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Omega Kit 3.3 - Arma Reforger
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
set "PACKS=%USERPROFILE%\Documents\My Games\ArmaReforger-OmegaKit-Packs\addons"
set "LOAD=72EF9596CA7BD813"
set "SIGHT="
if exist "%PACKS%\" set "MODS=%MODS%,%PACKS%"
set "CHOICES=%SAVES%\profile\OmegaKitMods.txt"
if exist "%CHOICES%" (
  for %%G in (5ABD0CB57F7E9EB1 5AB301290317994A 5CA125536EE7430A 5B3ED33ADA805340 629B2BA37EFFD577 5C721177A220B42F 5B02128D896F7DE8 5D1880C4AD410C14) do (
    findstr /L /X /C:"%%G" "%CHOICES%" >nul && call :enable %%G
  )
)
if defined SIGHT if exist "%~dp0Mods\OmegaSight\resourceDatabase.rdb" set "LOAD=%LOAD%,72EF9596CA7BD816"
echo Choose Campaign and open Operation Omega. Press F8 for the kit and F9 for the map.
start "Arma Reforger" /D "%GAME%" "%GAME%\ArmaReforgerSteam.exe" -profile "%SAVES%" -backendLocalStorage -addonsDir "%MODS%" -addons %LOAD%
if errorlevel 1 goto problem
exit /b 0
:: Only known IDs reach the command line. Reforger mounts their dependencies.
:enable
for /d %%P in ("%PACKS%\*_%1" "%SAVES%\addons\*_%1") do if exist "%%~fP\*.gproj" (
  set "LOAD=%LOAD%,%1"
  if /I "%1"=="629B2BA37EFFD577" set "SIGHT=1"
  exit /b 0
)
echo Skipping unavailable pack %1
exit /b 0
:problem
pause
exit /b 1
