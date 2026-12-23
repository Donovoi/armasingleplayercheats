@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Omega Kit 3.37 - Arma Reforger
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
set "TESTED=%~dp0Workshop\OmegaSets337.txt"
if /I "%~1"=="--check" (
  set "CHECK=1"
  if "%~2"=="2" set "PATROL=1"
  if "%~2"=="3" set "ATLAS=1"
  if "%~2"=="4" set "RECOVERY=1"
  if "%~2"=="5" set "OMEGA_FILTER=G"
  if "%~2"=="6" set "OMEGA_FILTER=A"
  goto selected
)
echo.
echo   Choices 1 to 3 load your saved mods.
echo   1   Arma menu - Conflict, Combat Ops and campaign
echo   2   Skywatch - Everon air patrol in the F-35B
echo   3   Atlas - playable Earth map in Arma with the F-35B
echo   4   Recover - Omega Kit only. Keep saved mod choices.
echo   5   Gear - items and vehicles only for stuck map loads
echo   6   Arland - expanded mod selection for Conflict
echo.
choice /C 123456 /N /T 7 /D 1 /M "Press 1 to 6. Normal launch in 7 seconds. "
if errorlevel 6 if not errorlevel 7 set "OMEGA_FILTER=A"
if errorlevel 5 if not errorlevel 6 set "OMEGA_FILTER=G"
if errorlevel 4 if not errorlevel 5 set "RECOVERY=1"
if errorlevel 3 if not errorlevel 4 set "ATLAS=1"
if errorlevel 2 if not errorlevel 3 set "PATROL=1"
:selected
if defined ATLAS set "PATROL=1"
if defined OMEGA_FILTER (
  if not exist "%TESTED%" goto problem
  set "EXTRA=-omegaPackFilter %OMEGA_FILTER%"
)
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
set "LOAD=72EF9596CA7BD813"
set "SIGHT="
set "CAMPAIGN="
set "BARRETT="
set "ACMFLIGHT="
set "DRIFTUSY="
if exist "%PACKS%\" set "MODS=%MODS%,%PACKS%"
set "CHOICES=%SAVES%\profile\OmegaKitMods.txt"
set "BASE_SELECTION="
set "PRESENT=OMEGA_%RANDOM%_%RANDOM%"
set "OPTIONAL="
rem Mount the saved selection even when starting a flight. It stays mounted across scenario switches.
if exist "%CHOICES%" (
  for %%G in (5ABD0CB57F7E9EB1 5AB301290317994A 5CA125536EE7430A 5B3ED33ADA805340 629B2BA37EFFD577 5C721177A220B42F 5B02128D896F7DE8 5D1880C4AD410C14 595F2BF2F44836FB 5D6ABA88F8781C1C 5CF0C3158AB2337E 5B383D4CB27E0D54 5E0AB16BEB16D6A4 5E524E4FEECCA92B 684CE0507D2F8AD2 6A3E76326382FB6A 5CCCC1DFB9C93581 59D64ADD6FC59CBF 5D5A20A8AE33C21E 5C961A93A16EB866 97DD041C5E2A28FB 7CA4A3C1D0F5E201 5AC2954C784671B3 5CA8F34E77DD532C 5AD299F4421F1D6A 5AD6FDAC65418DEA 5CA6BA2F63DE1174 6AFAEDC5936FE7CC 6B1E036CD7AB7C7E 82F0497073CE6269 6B22F4D9CE3EEEDA 6B1F5DC5CE5831C1 6A94CB0D4DB8E511 6A213917891BFA8E 6F35B2C0C0F35B01) do (
    set "OMEGA_BASE_%%G=1"
    findstr /L /X /C:"%%G" "%CHOICES%" >nul && call :queue %%G
  )
)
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
  copy /Y /B "%TESTED%" "%SAVES%\profile\OmegaSets337.txt" >nul
)
if defined RECOVERY goto mounted
if exist "%CHOICES%" if exist "%TESTED%" if /I not "%~3"=="all" call :conflicts
if defined USE_TESTED if not defined OMEGA_FILTER if not defined CHECK (
  echo.
  if "%USE_TESTED%"=="COPY" echo   Both Copy Paste mods register the same project.
  if "%USE_TESTED%"=="BOMBER" echo   ACM B-2 conflicts with WCS SpaceCore. Use the B-2 preset for the bomber.
  if "%USE_TESTED%"=="LIMIT" echo   This selection is larger than the tested maximum.
  echo   T loads the Max subset of your choices. A tries all and can fail to start.
  echo   Your saved choices stay unchanged. F8 Mods has alternate presets.
  choice /C TA /N /T 7 /D T /M "Press T or A. Max subset in 7 seconds. "
  if errorlevel 2 if not errorlevel 3 set "USE_TESTED="
)
if defined BASE_SELECTION goto scan
if defined PATROL goto scan
if not exist "%WORKSHOP%" goto mounted
if not exist "%CHOICES%" goto mounted
:scan
call :workshop
for %%G in (%BASE_SELECTION%) do call :enable %%G
if defined OPTIONAL set "LOAD=%LOAD%,%OPTIONAL%"
:mounted
if defined PATROL (
  if not defined ACMFLIGHT call :enable 6A213917891BFA8E
  if not defined ACMFLIGHT (
    echo This flight needs the ACM F-35B and both ACM dependencies.
    goto problem
  )
  if not exist "%~dp0Mods\OmegaFlight\Missions\OmegaSkywatch.conf" goto problem
  if not exist "%~dp0Mods\OmegaFlight\resourceDatabase.rdb" goto problem
  set "EXTRA=-omegaSkywatch %RANDOM%%RANDOM%%RANDOM%"
  if defined ATLAS if not exist "%~dp0Mods\OmegaAtlas\Worlds\Atlas\Atlas.terr" goto problem
  if defined ATLAS if not exist "%~dp0Mods\OmegaAtlas\resourceDatabase.rdb" goto problem
  if defined ATLAS set "EXTRA=-omegaAtlas 1 -omegaSkywatch %RANDOM%%RANDOM%%RANDOM%"
)
if defined SIGHT if exist "%~dp0Mods\OmegaSight\resourceDatabase.rdb" set "LOAD=%LOAD%,72EF9596CA7BD816"
if defined CAMPAIGN set "LOAD=%LOAD%,72EF9596CA7BD817"
if defined BARRETT if exist "%~dp0Mods\OmegaBarrett\resourceDatabase.rdb" set "LOAD=%LOAD%,72EF9596CA7BD818"
if defined ACMFLIGHT if exist "%~dp0Mods\OmegaFlight\resourceDatabase.rdb" set "LOAD=%LOAD%,72EF9596CA7BD819"
if defined ACMFLIGHT if defined DRIFTUSY if exist "%~dp0Mods\OmegaFlight\resourceDatabase.rdb" if exist "%~dp0Mods\OmegaRescue\resourceDatabase.rdb" set "LOAD=%LOAD%,72EF9596CA7BD828"
if defined ATLAS set "LOAD=%LOAD%,72EF9596CA7BD821"
if defined CHECK (
  if defined USE_TESTED echo TESTED=1
  echo ADDONS=%LOAD%
  echo EXTRA=%EXTRA%
  exit /b 0
)
if defined ATLAS echo Loading Atlas. Choose Start speed run or fly manually.
if defined PATROL if not defined ATLAS echo Loading Skywatch. Choose Fly route on the briefing screen.
if defined RECOVERY echo Open a fresh solo scenario. Use F8 Mods to change your selection, then relaunch.
if defined OMEGA_FILTER echo F8 Mods shows packs held for this session. Your saved selection stays intact.
if "%OMEGA_FILTER%"=="A" echo Choose Scenarios, Conflict - Arland, then resume your save.
if not defined PATROL if not defined RECOVERY echo Choose a solo scenario. Press F8 for the kit and F9 for the map.
start "Arma Reforger" /D "%GAME%" "%GAME%\ArmaReforgerSteam.exe" -profile "%SAVES%" -backendLocalStorage -addonsDir "%MODS%" -addons %LOAD% %EXTRA%
if errorlevel 1 goto problem
rem The watcher is idle until the solo player opts in under F8, Orders.
set "GPTSCRIPT=%~dp0tools\omega_gpt.py"
if not exist "%GPTSCRIPT%" exit /b 0
set "GPTPY=%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\pythonw.exe"
if exist "%GPTPY%" (
  start "" "%GPTPY%" -I "%GPTSCRIPT%" --profile "%SAVES%\profile" --watch
) else (
  for %%R in (pyw.exe) do if not "%%~$PATH:R"=="" start "" "%%~$PATH:R" -3 -I "%GPTSCRIPT%" --profile "%SAVES%\profile" --watch
)
exit /b 0
:: Only known IDs reach the command line. Reforger mounts their dependencies.
:queue
set "BASE_SELECTION=%BASE_SELECTION% %1"
exit /b 0
:enable
rem Apply the same preset to the original vehicle catalog and Workshop rows.
if defined USE_TESTED (
  findstr /L /B /C:"%1|M" "%TESTED%" >nul
  if errorlevel 1 exit /b 0
)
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
if /I "%1"=="6F35B2C0C0F35B01" set "DRIFTUSY=1"
set "LOAD=%LOAD%,%1"
for %%D in (%1 %NEED%) do if /I "%%D"=="629B2BA37EFFD577" set "SIGHT=1"
exit /b 0
:check
if defined %PRESENT%_%1 exit /b 0
set "MISSING=%1"
exit /b 0
rem Only fixed reason codes leave PowerShell. User choices stay on disk.
:conflicts
for /f "delims=" %%R in ('powershell.exe -NoLogo -NoProfile -NonInteractive -Command ^
  "$saved=@{}; foreach ($id in [IO.File]::ReadLines($env:CHOICES)) {if ($id -cmatch '^[A-F0-9]{16}$') {$saved[$id]=$true}};" ^
  "if ($saved['60CC94C046837439'] -and $saved['6AE154B835197EE7']) {'COPY'; exit};" ^
  "$size=0; $known=0; foreach ($row in [IO.File]::ReadLines($env:TESTED)) {" ^
  " $fields=$row.Split('|'); if ($fields.Count -ne 3) {continue}; if ($fields[1].StartsWith('M')) {$size++};" ^
  " if (!$saved[$fields[0]]) {continue}; $known++;" ^
  " if ($fields[2] -eq 'WCS' -and $saved['6BB5803AA1E87B9F']) {'BOMBER'; exit}" ^
  "}; if ($size -and $known -gt $size) {'LIMIT'}"') do (
  if "%%R"=="COPY" set "USE_TESTED=COPY"
  if "%%R"=="BOMBER" set "USE_TESTED=BOMBER"
  if "%%R"=="LIMIT" set "USE_TESTED=LIMIT"
)
exit /b 0
rem Read data in PowerShell. No label, folder name or raw manifest field
rem is ever interpreted by cmd. Only selected hexadecimal IDs can be emitted.
:workshop
set "BRIDGE=%~dp0Mods\OmegaAirCrew"
set "CAMPAIGN_PATH=%~dp0Mods\OmegaCampaign"
for /f "tokens=1,2 delims==" %%A in ('powershell.exe -NoLogo -NoProfile -NonInteractive -Command ^
  "$ErrorActionPreference='Stop'; $installed=@{}; $selected=@{}; $extra=@(); $sight=$false;" ^
  "foreach ($root in $env:PACKS,(Join-Path $env:SAVES 'addons')) {" ^
  " if (![IO.Directory]::Exists($root)) {continue};" ^
  " foreach ($dir in Get-ChildItem -LiteralPath $root -Directory) {" ^
  "  if ($dir.Name -cnotmatch '_([A-F0-9]{16})$' -or ($dir.Attributes -band [IO.FileAttributes]::ReparsePoint)) {continue};" ^
  "  $id=$Matches[1]; if ($id -in '6B2AD6725E657A37','A392BDBB82E3211F') {continue}; if ($installed.ContainsKey($id)) {$installed[$id]=$false; continue}; $installed[$id]=$false;" ^
  "  try {" ^
  "   $projects=@(Get-ChildItem -LiteralPath $dir.FullName -File -Force -Filter '*.gproj');" ^
  "   if ($projects.Count -ne 1 -or $projects[0].Extension -ne '.gproj' -or $projects[0].Length -gt 1048576) {continue};" ^
  "   $db=Get-Item -LiteralPath (Join-Path $dir.FullName 'resourceDatabase.rdb') -Force;" ^
  "   if ($db.PSIsContainer -or ($db.Attributes -band [IO.FileAttributes]::ReparsePoint) -or ($projects[0].Attributes -band [IO.FileAttributes]::ReparsePoint)) {continue};" ^
  "   $guids=[regex]::Matches([IO.File]::ReadAllText($projects[0].FullName),'(?m)^[ \t]*GUID[ \t]+\x22([A-Fa-f0-9]{16})\x22[ \t]*\r?$');" ^
  "   $installed[$id]=$guids.Count -eq 1 -and $guids[0].Groups[1].Value -eq $id" ^
  "  } catch {continue}" ^
  " }" ^
  "}; foreach ($id in $installed.Keys) {if ($installed[$id]) {'INSTALLED='+$id}};" ^
  "if (![IO.File]::Exists($env:CHOICES) -or ![IO.File]::Exists($env:WORKSHOP)) {exit};" ^
  "foreach ($id in [IO.File]::ReadLines($env:CHOICES)) {if ($id -cmatch '^[A-F0-9]{16}$') {$selected[$id]=$true}};" ^
  "if ($env:USE_TESTED -or $env:OMEGA_FILTER) { $keep=@{}; foreach ($row in [IO.File]::ReadLines($env:TESTED)) {$f=$row.Split('|'); if ($f.Count -eq 3 -and $selected[$f[0]] -and (!$env:USE_TESTED -or $f[1].StartsWith('M')) -and (!$env:OMEGA_FILTER -or $f[1].Contains($env:OMEGA_FILTER))) {$keep[$f[0]]=$true}}; $selected=$keep };" ^
  "foreach ($row in [IO.File]::ReadLines($env:WORKSHOP)) {" ^
  " $f=$row.Split([char]124); if ($f.Count -ne 4 -or !$f[1] -or !$f[3]) {continue}; $id=$f[0];" ^
  " if ($id -cnotmatch '^[A-F0-9]{16}$' -or $id.StartsWith('72EF9596CA7BD8') -or $id -eq '6566A2D70498DA6B') {continue};" ^
  " if (!$selected[$id] -or !$installed[$id] -or $extra.Contains($id) -or [Environment]::GetEnvironmentVariable('OMEGA_BASE_'+$id)) {continue};" ^
  " $deps=$f[2].Split([char[]]' ',[StringSplitOptions]::RemoveEmptyEntries); $ready=$true;" ^
  " foreach ($dep in $deps) {if ($dep -cnotmatch '^[A-F0-9]{16}$' -or $dep -eq $id -or !$installed[$dep]) {$ready=$false}};" ^
  " if (!$ready) {continue};" ^
  " if ($deps -contains '595F2BF2F44836FB') {if (![IO.File]::Exists((Join-Path $env:CAMPAIGN_PATH 'resourceDatabase.rdb'))) {continue}; 'RHS=1'};" ^
  " if ($deps -contains '5AC2954C784671B3') {'M82=1'};" ^
  " if ($id -eq '689EDED542F881AF') {" ^
  "  if (!$installed['631EE12D448D7FCC'] -or ![IO.File]::Exists((Join-Path $env:BRIDGE 'addon.gproj')) -or ![IO.File]::Exists((Join-Path $env:BRIDGE 'resourceDatabase.rdb'))) {continue};" ^
  "  if (!$extra.Contains('631EE12D448D7FCC')) {$extra+='631EE12D448D7FCC'}; $extra+=$id; $extra+='72EF9596CA7BD829'" ^
  " } else {$extra+=$id}; if ($deps -contains '629B2BA37EFFD577') {$sight=$true}" ^
  "}; if ($sight) {'SIGHT=1'}; if ($extra.Count) {'EXTRA='+($extra -join ',')}"') do (
  if "%%A"=="INSTALLED" set "%PRESENT%_%%B=1"
  if "%%A"=="SIGHT" set "SIGHT=1"
  if "%%A"=="RHS" set "CAMPAIGN=1"
  if "%%A"=="M82" set "BARRETT=1"
  if "%%A"=="EXTRA" set "OPTIONAL=%%B"
)
exit /b 0
:problem
if not defined CHECK pause
exit /b 1
