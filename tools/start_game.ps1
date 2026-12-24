# Keep the handle to this launch. Never select a game by name or newest PID.
$ErrorActionPreference = 'Stop'
$session = Get-Random -Minimum 100000000 -Maximum 1000000000
$arguments = '-profile "{0}" -backendLocalStorage -addonsDir "{1}" -addons {2} {3} -omegaMemory {4}' -f $env:SAVES, $env:MODS, $env:LOAD, $env:EXTRA, $session
$client = Start-Process -FilePath (Join-Path $env:GAME 'ArmaReforgerSteam.exe') -WorkingDirectory $env:GAME -ArgumentList $arguments -PassThru
try {
    $target = Join-Path $env:SAVES 'profile'
    $watch = '{0} {1} "{2}"' -f $client.Id, $session, $target
    Start-Process -FilePath (Join-Path $PSScriptRoot 'omega_memory.exe') -ArgumentList $watch -WindowStyle Hidden
} catch {
    Write-Warning "Native memory monitor unavailable. F8 will use the engine counter where available."
}
# Local report only. The HUD and raw trace also work without Python.
try {
    $report = Join-Path $PSScriptRoot 'omega_report.py'
    $python = Join-Path $env:USERPROFILE '.cache\codex-runtimes\codex-primary-runtime\dependencies\python\pythonw.exe'
    $prefix = ''
    if (!(Test-Path -LiteralPath $python)) {
        $python = (Get-Command pyw.exe -CommandType Application -ErrorAction Stop).Source
        $prefix = '-3 '
    }
    if (Test-Path -LiteralPath $report) {
        $argsReport = $prefix + ('-I -B "{0}" {1} "{2}" "{3}" {4}' -f $report, $client.Id, $target, $env:GAME, $session)
        Start-Process -FilePath $python -ArgumentList $argsReport -WindowStyle Hidden
    }
} catch {
    Write-Warning 'HTML report unavailable. Use F8 > Mods > FPS and OmegaFrames.txt.'
}
exit 0
