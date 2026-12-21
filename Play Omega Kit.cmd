@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Omega Kit 3.23 - Arma Reforger
set "STEAMROOT=%ProgramFiles(x86)%\Steam"
set "GAME=%STEAMROOT%\steamapps\common\Arma Reforger"
set "MODS=%~dp0Mods"
set "SAVES=%USERPROFILE%\Documents\My Games\ArmaReforger-OmegaKit"
set "PATROL="
set "EXTRA="
echo.
echo   1   Omega Kit - normal game with your saved mod selection
echo   2   Skywatch - Everon air patrol in the F-35B
echo   3   Earth - globe, speed test and last flight replay
echo.
choice /C 123 /N /T 7 /D 1 /M "Press 1, 2 or 3. Normal launch in 7 seconds. "
if errorlevel 3 if not errorlevel 4 goto globe
if errorlevel 2 if not errorlevel 3 set "PATROL=1"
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
set "CAMPAIGN="
set "BARRETT="
set "ACMFLIGHT="
if exist "%PACKS%\" set "MODS=%MODS%,%PACKS%"
set "CHOICES=%SAVES%\profile\OmegaKitMods.txt"
if defined PATROL (
  call :enable 6A213917891BFA8E
  if not defined ACMFLIGHT (
    echo Skywatch needs the ACM F-35B and both ACM dependencies.
    goto problem
  )
  if not exist "%~dp0Mods\OmegaFlight\Missions\OmegaSkywatch.conf" goto problem
  if not exist "%~dp0Mods\OmegaFlight\resourceDatabase.rdb" goto problem
  set "EXTRA=-omegaSkywatch %RANDOM%%RANDOM%%RANDOM%"
) else if exist "%CHOICES%" (
  for %%G in (5ABD0CB57F7E9EB1 5AB301290317994A 5CA125536EE7430A 5B3ED33ADA805340 629B2BA37EFFD577 5C721177A220B42F 5B02128D896F7DE8 5D1880C4AD410C14 595F2BF2F44836FB 5D6ABA88F8781C1C 5CF0C3158AB2337E 5B383D4CB27E0D54 5E0AB16BEB16D6A4 5E524E4FEECCA92B 684CE0507D2F8AD2 6A3E76326382FB6A 5CCCC1DFB9C93581 59D64ADD6FC59CBF 5D5A20A8AE33C21E 5C961A93A16EB866 97DD041C5E2A28FB 7CA4A3C1D0F5E201 5AC2954C784671B3 5CA8F34E77DD532C 5AD299F4421F1D6A 5AD6FDAC65418DEA 5CA6BA2F63DE1174 6AFAEDC5936FE7CC 6B1E036CD7AB7C7E 82F0497073CE6269 6B22F4D9CE3EEEDA 6B1F5DC5CE5831C1 6A94CB0D4DB8E511 6A213917891BFA8E 6F35B2C0C0F35B01) do (
    findstr /L /X /C:"%%G" "%CHOICES%" >nul && call :enable %%G
  )
)
if defined SIGHT if exist "%~dp0Mods\OmegaSight\resourceDatabase.rdb" set "LOAD=%LOAD%,72EF9596CA7BD816"
if defined CAMPAIGN set "LOAD=%LOAD%,72EF9596CA7BD817"
if defined BARRETT if exist "%~dp0Mods\OmegaBarrett\resourceDatabase.rdb" set "LOAD=%LOAD%,72EF9596CA7BD818"
if defined ACMFLIGHT if exist "%~dp0Mods\OmegaFlight\resourceDatabase.rdb" set "LOAD=%LOAD%,72EF9596CA7BD819"
if defined PATROL echo Loading Skywatch. Choose Fly route on the briefing screen.
if not defined PATROL echo Choose Campaign and open Operation Omega. Press F8 for the kit and F9 for the map.
start "Arma Reforger" /D "%GAME%" "%GAME%\ArmaReforgerSteam.exe" -profile "%SAVES%" -backendLocalStorage -addonsDir "%MODS%" -addons %LOAD% %EXTRA%
if errorlevel 1 goto problem
exit /b 0
:: Only known IDs reach the command line. Reforger mounts their dependencies.
:enable
set "NEED="
set "MISSING="
if /I "%1"=="5CA125536EE7430A" set "NEED=5AB301290317994A 5ABD0CB57F7E9EB1"
if /I "%1"=="5B3ED33ADA805340" set "NEED=5ABD0CB57F7E9EB1"
if /I "%1"=="5C721177A220B42F" set "NEED=5E389BB9F58B79A6 629B2BA37EFFD577"
if /I "%1"=="5B02128D896F7DE8" set "NEED=5E389BB9F58B79A6 629B2BA37EFFD577"
if /I "%1"=="5D1880C4AD410C14" set "NEED=5E389BB9F58B79A6 629B2BA37EFFD577"
if /I "%1"=="595F2BF2F44836FB" set "NEED=1337C0DE5DABBEEF BADC0DEDABBEDA5E"
if /I "%1"=="5D6ABA88F8781C1C" set "NEED=5ABD0CB57F7E9EB1 5B3ED33ADA805340 5CF0C3158AB2337E 5D0551624969C92E"
if /I "%1"=="5B383D4CB27E0D54" set "NEED=5E389BB9F58B79A6 629B2BA37EFFD577"
if /I "%1"=="5E0AB16BEB16D6A4" set "NEED=5E389BB9F58B79A6 629B2BA37EFFD577"
if /I "%1"=="5E524E4FEECCA92B" set "NEED=5E389BB9F58B79A6 629B2BA37EFFD577"
if /I "%1"=="684CE0507D2F8AD2" set "NEED=629B2BA37EFFD577"
if /I "%1"=="6A3E76326382FB6A" set "NEED=629B2BA37EFFD577"
if /I "%1"=="5CCCC1DFB9C93581" set "NEED=5E389BB9F58B79A6 5F1EE615E7AE3106 629B2BA37EFFD577"
if /I "%1"=="59D64ADD6FC59CBF" set "NEED=5AAF6D5352E5FCAB"
if /I "%1"=="5D5A20A8AE33C21E" set "NEED=5E389BB9F58B79A6 629B2BA37EFFD577"
if /I "%1"=="5C961A93A16EB866" set "NEED=5CCCC1DFB9C93581 5E389BB9F58B79A6 5F1EE615E7AE3106 629B2BA37EFFD577"
if /I "%1"=="97DD041C5E2A28FB" set "NEED=692829D79F7A3D48"
if /I "%1"=="7CA4A3C1D0F5E201" set "NEED=23F7A0944D481D04 6A1502DE87DE7924 6A391ACE98228BA0"
if /I "%1"=="5AC2954C784671B3" set "NEED=5ABD0CB57F7E9EB1"
if /I "%1"=="5CA8F34E77DD532C" set "NEED=5AB301290317994A 5ABD0CB57F7E9EB1"
if /I "%1"=="5AD299F4421F1D6A" set "NEED=5ABD0CB57F7E9EB1"
if /I "%1"=="5AD6FDAC65418DEA" set "NEED=5AB301290317994A 5ABD0CB57F7E9EB1"
if /I "%1"=="5CA6BA2F63DE1174" set "NEED=5AB301290317994A 5ABD0CB57F7E9EB1"
if /I "%1"=="6B1E036CD7AB7C7E" set "NEED=6AD6D366D4544C15 6AD77633B54435A9"
if /I "%1"=="6A213917891BFA8E" set "NEED=6A1502DE87DE7924 6A391ACE98228BA0"
for %%D in (%1 %NEED%) do call :check %%D
if defined MISSING (
  echo Skipping %1 because %MISSING% is missing.
  exit /b 0
)
if /I "%1"=="595F2BF2F44836FB" (
  if not exist "%~dp0Mods\OmegaCampaign\resourceDatabase.rdb" (
    echo Skipping RHS because the campaign compatibility add-on is missing.
    exit /b 0
  )
  set "CAMPAIGN=1"
)
if /I "%1"=="5AC2954C784671B3" set "BARRETT=1"
if /I "%1"=="6A213917891BFA8E" set "ACMFLIGHT=1"
set "LOAD=%LOAD%,%1"
for %%D in (%1 %NEED%) do if /I "%%D"=="629B2BA37EFFD577" set "SIGHT=1"
exit /b 0
:check
for /d %%P in ("%PACKS%\*_%1" "%SAVES%\addons\*_%1") do if exist "%%~fP\*.gproj" if exist "%%~fP\resourceDatabase.rdb" exit /b 0
set "MISSING=%1"
exit /b 0
:problem
pause
exit /b 1

:globe
set "OMEGA_EARTH=%~dp0Earth"
if not exist "%OMEGA_EARTH%\index.html" (
  echo Extract the full Earth folder beside the launcher.
  goto problem
)
if not exist "%SAVES%\profile\OmegaEarthTrack.txt" goto free
rem The snapshot stays beside the player's track, outside the install and ZIP.
powershell.exe -NoLogo -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=Join-Path $env:SAVES 'profile\OmegaEarthTrack.txt'; $d=Get-Item -LiteralPath $p; if ($d.Length -gt 10000000 -or $d.Length -lt 65) { exit 1 }; $b=[Convert]::ToBase64String([IO.File]::ReadAllBytes($p)); $i=Join-Path $env:OMEGA_EARTH 'index.html'; $uri=([uri]$i).AbsoluteUri; $h=[IO.File]::ReadAllText($i).Replace('<!-- BASE_PLACEHOLDER -->',('<base href='+[char]34+$uri+[char]34+'>')).Replace('OMEGA_SNAPSHOT',$b); [IO.File]::WriteAllText((Join-Path $d.DirectoryName 'OmegaEarth.html'),$h,[Text.Encoding]::UTF8)"
if errorlevel 1 goto free
start "" "%SAVES%\profile\OmegaEarth.html"
exit /b 0
:free
start "" "%OMEGA_EARTH%\index.html"
exit /b 0
