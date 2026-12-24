@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Omega Kit 3.45 - Arma Reforger
set "STEAMROOT=%ProgramFiles(x86)%\Steam"
set "GAME=%STEAMROOT%\steamapps\common\Arma Reforger"
set "MODS=%~dp0Mods"
set "SAVES=%USERPROFILE%\Documents\My Games\ArmaReforger-OmegaKit"
set "PATROL="
set "ATLAS="
set "EXTRA="
set "CHECK="
set "RECOVERY="
set "OMEGA_FILTER="
set "USE_TESTED="
set "OMEGA_ALL="
set "OMEGA_HMAS="
set "OMEGA_BWRHS="
set "TESTED=%~dp0Workshop\OmegaSets342.txt"
rem A double-click goes straight to the Arma menu with the saved selection.
rem Dry runs use the same argument handling and never launch Steam or the game.
if /I "%~1"=="--check" (
  set "CHECK=1"
  shift /1
)
if /I "%~1"=="--skywatch" set "PATROL=1"
if /I "%~1"=="--atlas" set "ATLAS=1"
if /I "%~1"=="--recover" set "RECOVERY=1"
if /I "%~1"=="--gear" set "OMEGA_FILTER=G"
if /I "%~1"=="--try-all" set "OMEGA_ALL=1"
if /I "%~1"=="--stock-maps" set "OMEGA_FILTER=S"
if defined ATLAS set "PATROL=1"
if defined CHECK goto launch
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
if not defined CHECK if not exist "%SAVES%\" mkdir "%SAVES%"
if not defined CHECK if not exist "%SAVES%\" goto problem
set "PACKS=%USERPROFILE%\Documents\My Games\ArmaReforger-OmegaKit-Packs\addons"
set "LOAD="
if exist "%PACKS%\" set "MODS=%MODS%,%PACKS%"
set "CHOICES=%SAVES%\profile\OmegaKitMods.txt"
set "WORKSHOP=%SAVES%\profile\OmegaWorkshop.txt"
rem Seed portable reference lists once. Never replace a curated local list.
if not defined CHECK if not exist "%WORKSHOP%" if exist "%~dp0Workshop\OmegaWorkshop.txt" (
  if not exist "%SAVES%\profile\" mkdir "%SAVES%\profile"
  if not exist "%SAVES%\profile\OmegaWorkshopItems.txt" copy /B "%~dp0Workshop\OmegaWorkshopItems.txt" "%SAVES%\profile\OmegaWorkshopItems.txt" >nul
  copy /B "%~dp0Workshop\OmegaWorkshop.txt" "%WORKSHOP%" >nul
)
rem The packaged preset is versioned separately from the user's saved choices.
if not defined CHECK if exist "%TESTED%" (
  if not exist "%SAVES%\profile\" mkdir "%SAVES%\profile"
  copy /Y /B "%TESTED%" "%SAVES%\profile\OmegaSets342.txt" >nul
)
rem Keep recovery independent of Workshop metadata and PowerShell availability.
if defined RECOVERY (
  set "LOAD=72EF9596CA7BD813"
  if defined CHECK (
    echo STATUS=SUMMARY^|0^|0
  ) else (
    if not exist "%SAVES%\profile\" mkdir "%SAVES%\profile"
    >"%SAVES%\profile\OmegaModStatus.txt" echo SUMMARY^|0^|0
    if errorlevel 1 goto problem
  )
  goto mounted
)
if not exist "%~dp0tools\resolve_mods.ps1" (
  echo Missing tools\resolve_mods.ps1. Extract the complete Omega Kit folder first.
  goto problem
)
for /f "tokens=1,* delims==" %%A in ('powershell.exe -NoLogo -NoProfile -NonInteractive -File "%~dp0tools\resolve_mods.ps1"') do (
  if "%%A"=="ADDONS" set "LOAD=%%B"
  if "%%A"=="TESTED" set "USE_TESTED=1"
  if "%%A"=="FILTER" set "OMEGA_FILTER=S"
  if "%%A"=="PATCH" if "%%B"=="HMAS" set "OMEGA_HMAS=1"
  if "%%A"=="PATCH" if "%%B"=="BWRHS" set "OMEGA_BWRHS=1"
  if defined CHECK if "%%A"=="PATCH" echo PATCH=%%B
  if defined CHECK if "%%A"=="STATUS" echo STATUS=%%B
)
if not defined LOAD (
  echo Could not prepare the selected mods. See the PowerShell error above.
  echo Use --recover for Omega Kit alone. Saved choices will stay intact.
  goto problem
)
:mounted
if defined USE_TESTED if not defined CHECK echo Conflicting packs held for this session. See F8 Mods for details.
if defined PATROL (
  if not exist "%~dp0Mods\OmegaFlight\Missions\OmegaSkywatch.conf" goto problem
  if not exist "%~dp0Mods\OmegaFlight\resourceDatabase.rdb" goto problem
  set "EXTRA=-omegaSkywatch %RANDOM%%RANDOM%%RANDOM%"
  if defined ATLAS if not exist "%~dp0Mods\OmegaAtlas\Worlds\Atlas\Atlas.terr" goto problem
  if defined ATLAS if not exist "%~dp0Mods\OmegaAtlas\resourceDatabase.rdb" goto problem
  if defined ATLAS set "EXTRA=-omegaAtlas 1 -omegaSkywatch %RANDOM%%RANDOM%%RANDOM%"
)
if defined OMEGA_FILTER if defined PATROL set "EXTRA=%EXTRA% -omegaPackFilter %OMEGA_FILTER%"
if defined OMEGA_FILTER if not defined PATROL set "EXTRA=-omegaPackFilter %OMEGA_FILTER%"
if defined CHECK (
  if defined USE_TESTED echo TESTED=1
  echo ADDONS=%LOAD%
  echo EXTRA=%EXTRA%
  exit /b 0
)
if defined OMEGA_HMAS set "EXTRA=%EXTRA% -omegaHmasRevision 1.0.5"
if defined OMEGA_BWRHS set "EXTRA=%EXTRA% -omegaBwRhs 1"
if defined ATLAS echo Loading Atlas. Choose Start speed run or fly manually.
if defined PATROL if not defined ATLAS echo Loading Skywatch. Choose Fly route on the briefing screen.
if defined RECOVERY echo Open a fresh solo scenario. Use F8 Mods to change your selection, then relaunch.
if defined OMEGA_FILTER echo F8 Mods shows packs held for this session. Your saved selection stays intact.
if not defined PATROL if not defined RECOVERY echo Choose a solo scenario. Press F8 for the kit and F9 for the map.
if defined RECOVERY goto plain
if not exist "%~dp0tools\omega_memory.exe" goto plain
if not exist "%~dp0tools\start_game.ps1" goto plain
powershell.exe -NoLogo -NoProfile -NonInteractive -File "%~dp0tools\start_game.ps1"
if errorlevel 1 goto problem
goto started
:plain
start "Arma Reforger" /D "%GAME%" "%GAME%\ArmaReforgerSteam.exe" -profile "%SAVES%" -backendLocalStorage -addonsDir "%MODS%" -addons %LOAD% %EXTRA%
if errorlevel 1 goto problem
:started
rem The GPT watcher is idle until the solo player opts in under F8, Orders.
set "GPTSCRIPT=%~dp0tools\omega_gpt.py"
if not exist "%GPTSCRIPT%" exit /b 0
set "GPTPY=%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\pythonw.exe"
if exist "%GPTPY%" (
  start "" "%GPTPY%" -I "%GPTSCRIPT%" --profile "%SAVES%\profile" --watch
) else (
  for %%R in (pyw.exe) do if not "%%~$PATH:R"=="" start "" "%%~$PATH:R" -3 -I "%GPTSCRIPT%" --profile "%SAVES%\profile" --watch
)
exit /b 0

:problem
if not defined CHECK pause
exit /b 1
