# Empire Earth Re-Vision - HUD size and screen size (Re-Vision 3.1)
# HUD: 100% = normal, 115% = large, 130% = extra large. The in-game HUD (panels, icons, counters and its
# text) grows by this much; menu text grows half as much, because the menus' boxes and lists were
# laid out for the normal size.
# Screen: 1920x1080, 2560x1440, 3440x1440 (ultrawide) or 3840x2160. The game runs at that resolution
# and the menus and HUD use the interface data made for it (EE2K\screen\<size>\<hud>). Empty = keep
# the current one, or on a first install the monitor's own size when it is one of the four.
# Only files in Data\db change, all of them part of the mod. The launcher does the same.
param(
    [string]$GameDir = '',
    [string]$Size = '',            # 100, 115 or 130; empty = ask (or keep, when not interactive)
    [string]$Screen = '',          # 1920x1080, 2560x1440, 3440x1440, 3840x2160; empty = keep / the monitor's
    [switch]$Quiet
)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$onWindows = ($env:OS -eq 'Windows_NT')
function Say($msg, $color = 'Gray') { if (-not $Quiet) { Write-Host $msg -ForegroundColor $color } }

if (-not $GameDir) {
    foreach ($c in @((Split-Path $here -Parent), $here)) {
        if (Test-Path (Join-Path $c 'Empire Earth.exe')) { $GameDir = $c; break }
    }
}
if (-not $GameDir -or -not (Test-Path (Join-Path $GameDir 'Empire Earth.exe'))) {
    Write-Host 'Could not find "Empire Earth.exe". Put the Empire-Earth-Re-Vision folder inside your Empire Earth folder.' -ForegroundColor Red
    exit 1
}
$backup = Join-Path $GameDir 'EE2K-backup'
if (-not (Test-Path (Join-Path $backup 'manifest.txt'))) {
    Write-Host 'Empire Earth Re-Vision is not installed yet: run "Install Re-Vision.bat" first.' -ForegroundColor Red
    exit 1
}
$screens = @('1920x1080', '2560x1440', '3440x1440', '3840x2160')
$saved = Join-Path $backup 'hudsize.txt'
$current = '100'
if (Test-Path $saved) { $current = (Get-Content $saved -TotalCount 1).Trim() }

# ---- screen size
# 3.5: NeoEE is its own copy of the game; its Empire Earth.exe keeps its settings under Software\Neo\Empire Earth
function Get-GameKey([string]$exePath) {
    try {
        $t = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($exePath))
        if ($t.Contains("Software\Neo\Empire Earth`0")) { return 'HKCU:\Software\Neo\Empire Earth' }
    } catch { }
    return 'HKCU:\Software\SSSI\Empire Earth'
}
$key = Get-GameKey (Join-Path $GameDir 'Empire Earth.exe')
$regScreen = ''
if ($onWindows -and (Test-Path $key)) {
    $p = Get-ItemProperty -Path $key -ErrorAction SilentlyContinue
    if ($p.'Game Window Width' -and $p.'Game Window Height') { $regScreen = "$($p.'Game Window Width')x$($p.'Game Window Height')" }
}
if (-not $Screen) {
    if ($regScreen -in $screens -and (Test-Path (Join-Path $backup 'screen.txt'))) { $Screen = $regScreen }
    else {
        $Screen = '2560x1440'
        if ($onWindows) {
            try {
                $vc = Get-CimInstance Win32_VideoController -ErrorAction Stop | Where-Object { $_.CurrentHorizontalResolution } | Select-Object -First 1
                $mon = "$($vc.CurrentHorizontalResolution)x$($vc.CurrentVerticalResolution)"
                if ($mon -in $screens) { $Screen = $mon }
            } catch { }
        }
    }
}
if ($Screen -notin $screens) { Write-Host "Unknown screen size '$Screen' (use $($screens -join ', '))." -ForegroundColor Red; exit 1 }

# ---- HUD size
if (-not $Size) {
    $interactive = $true
    try { if ([Console]::IsInputRedirected) { $interactive = $false } } catch { }
    if ($interactive -and -not $Quiet) {
        Write-Host ''
        Write-Host 'HUD and text size' -ForegroundColor Cyan
        Write-Host '  1 = 100%  normal'
        Write-Host '  2 = 115%  large'
        Write-Host '  3 = 130%  extra large'
        $a = Read-Host "Type 1, 2 or 3 and press Enter (just Enter keeps $current%)"
        switch ($a.Trim()) { '1' { $Size = '100' } '2' { $Size = '115' } '3' { $Size = '130' } default { $Size = $current } }
    } else { $Size = $current }
}
if ($Size -notin @('100', '115', '130')) { Write-Host "Unknown size '$Size' (use 100, 115 or 130)." -ForegroundColor Red; exit 1 }

$src = Join-Path $GameDir "EE2K\screen\$Screen\$Size"
if (-not (Test-Path (Join-Path $src 'dbuicontrols.dat'))) {
    Write-Host "Missing $src - run the installer again." -ForegroundColor Red; exit 1
}
$dst = Join-Path $GameDir 'Data\db'
foreach ($f in Get-ChildItem $src -Filter 'dbui*.dat') { Copy-Item $f.FullName (Join-Path $dst $f.Name) -Force }
# NeoEE's own rules for the diplomacy window go back on the new menu file (the launcher does it, also on Linux/Wine)
$launcherExe = Join-Path $GameDir 'Re-Vision Launcher.exe'
if ($onWindows -and (Test-Path $launcherExe) -and ((Get-GameKey (Join-Path $GameDir 'Empire Earth.exe')) -like '*\Neo\*')) {
    try { Start-Process -FilePath $launcherExe -ArgumentList '--age-text' -WorkingDirectory $GameDir -Wait | Out-Null } catch { }
}
Set-Content -Path $saved -Value $Size
Set-Content -Path (Join-Path $backup 'screen.txt') -Value $Screen
if ($onWindows) {
    if (-not (Test-Path $key)) { New-Item -Path $key -Force | Out-Null }
    $w, $h = $Screen -split 'x'
    Set-ItemProperty -Path $key -Name 'Game Window Width' -Value ([int]$w) -Type DWord
    Set-ItemProperty -Path $key -Name 'Game Window Height' -Value ([int]$h) -Type DWord
}
Say "Screen size: $Screen, HUD and text size: $Size%" Green
