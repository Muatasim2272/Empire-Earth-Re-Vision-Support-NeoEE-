# Empire Earth Re-Vision 3.9 - The Art of Conquest: the Re-Vision Renderer only (3.9.9: and the launcher, for its
# graphics settings and the game picker that switches between the copies of the game).
# The Art of Conquest (EE-AOC.exe) is a different game build: Re-Vision's menus, HUD, rules and the in-game
# tools that read the game's memory are made for Empire Earth and stay off there. What it can use is the
# renderer (Direct3D 11 graphics, anti-aliasing, shadows, the settings panel on F12): the game loads it as
# one more renderer ("Re-Vision Renderer") from EE2KDisplay.dll next to EE-AOC.exe.
#   -GameDir <folder with EE-AOC.exe>       installs it and makes it the game's renderer
#   -GameDir <folder> -Uninstall            removes it and puts the game's renderer back
param([string]$GameDir = '', [switch]$Uninstall)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
function Say($msg, $color = 'Gray') { Write-Host $msg -ForegroundColor $color }

if (-not $GameDir) { $GameDir = Split-Path $here -Parent }
if (-not (Test-Path (Join-Path $GameDir 'EE-AOC.exe'))) { Say "No EE-AOC.exe in $GameDir" Red; exit 1 }
# GOG / Gold: Software\SSSI\Art of Conquest; NeoEE's copy: Software\Neo\Art of Conquest
$key = if (Test-Path (Join-Path $GameDir 'neoee.dll')) { 'HKCU:\Software\Neo\Art of Conquest' } else { 'HKCU:\Software\SSSI\Art of Conquest' }
$backup = Join-Path $GameDir 'EE2K-backup'
$regBackup = Join-Path $backup 'aoc_registry.txt'
$names = @('Rasterizer Name', 'Game Bit Depth', 'Texture Bit Depth')

if ($Uninstall) {
    if (Test-Path $regBackup) {
        if (-not (Test-Path $key)) { New-Item -Path $key -Force | Out-Null }
        foreach ($l in Get-Content $regBackup) {
            $p = $l -split "`t", 3
            if ($p.Count -lt 3) { continue }
            if ($p[1] -eq '-') { Remove-ItemProperty -Path $key -Name $p[0] -ErrorAction SilentlyContinue }
            elseif ($p[1] -eq 'String') { Set-ItemProperty -Path $key -Name $p[0] -Value $p[2] -Type String }
            else { Set-ItemProperty -Path $key -Name $p[0] -Value ([int]$p[2]) -Type DWord }
        }
        Say 'The game''s renderer setting is back as it was.'
    } else {
        Set-ItemProperty -Path $key -Name 'Rasterizer Name' -Value 'Direct3D Hardware TnL' -Type String -ErrorAction SilentlyContinue
    }
    $copies = 'HKCU:\Software\Re-Vision\Copies'
    if (Test-Path $copies) {
        $cp = Get-ItemProperty -Path $copies -ErrorAction SilentlyContinue
        foreach ($n in 'AoC', 'NeoAoC') { if ($cp.$n -and $cp.$n.TrimEnd('\') -ieq $GameDir.TrimEnd('\')) { Remove-ItemProperty -Path $copies -Name $n -ErrorAction SilentlyContinue } }
    }
    foreach ($f in 'EE2KDisplay.dll', 'ee2k_renderer.ini', 'ee2k_renderer.log', 'ee2k_cursor.txt', 'Re-Vision Launcher.exe') {
        $p = Join-Path $GameDir $f
        if (Test-Path $p) { Remove-Item $p -Force -ErrorAction SilentlyContinue }
    }
    foreach ($d in 'EE2K', 'EE2K-backup') { $p = Join-Path $GameDir $d; if (Test-Path $p) { Remove-Item $p -Recurse -Force -ErrorAction SilentlyContinue } }
    Say "Removed the Re-Vision Renderer from $GameDir" Green
    exit 0
}

New-Item -ItemType Directory -Force -Path $backup | Out-Null
$pkg = $here
$dll = Join-Path $pkg 'files\EE2KDisplay.dll'
if (-not (Test-Path $dll)) { $dll = Join-Path $pkg 'EE2KDisplay.dll' }
Copy-Item $dll (Join-Path $GameDir 'EE2KDisplay.dll') -Force
$ini = Join-Path $GameDir 'ee2k_renderer.ini'
if (-not (Test-Path $ini)) {
    $src = Join-Path $pkg 'files\ee2k_renderer.ini'
    if (-not (Test-Path $src)) { $src = Join-Path $pkg 'ee2k_renderer.ini' }
    Copy-Item $src $ini
}
Say 'Copied the Re-Vision Renderer (EE2KDisplay.dll, ee2k_renderer.ini)'
# 3.9.9: the launcher: The Art of Conquest's graphics settings, and the game picker of every copy
$la = Join-Path $pkg 'files\Re-Vision Launcher.exe'
if (-not (Test-Path $la)) { $la = Join-Path $pkg 'Re-Vision Launcher.exe' }
if (Test-Path $la) {
    try { Copy-Item $la (Join-Path $GameDir 'Re-Vision Launcher.exe') -Force; Say 'Copied the Re-Vision launcher' }
    catch { Say "Could not copy the launcher (is it open?): $($_.Exception.Message)" Yellow }
}
try {
    $copies = 'HKCU:\Software\Re-Vision\Copies'
    if (-not (Test-Path $copies)) { New-Item -Path $copies -Force | Out-Null }
    Set-ItemProperty -Path $copies -Name $(if ($key -like '*\Neo\*') { 'NeoAoC' } else { 'AoC' }) -Value $GameDir -Type String
} catch { }
if (-not (Test-Path $key)) { New-Item -Path $key -Force | Out-Null }
if (-not (Test-Path $regBackup)) {                      # the first install keeps what was there
    $lines = foreach ($n in $names) {
        $v = (Get-ItemProperty -Path $key -Name $n -ErrorAction SilentlyContinue).$n
        if ($null -eq $v) { "$n`t-`t" } elseif ($v -is [string]) { "$n`tString`t$v" } else { "$n`tDWord`t$v" }
    }
    Set-Content -Path $regBackup -Value $lines
}
Set-ItemProperty -Path $key -Name 'Rasterizer Name' -Value 'Re-Vision Renderer' -Type String
Set-ItemProperty -Path $key -Name 'Game Bit Depth' -Value 32 -Type DWord
Set-ItemProperty -Path $key -Name 'Texture Bit Depth' -Value 32 -Type DWord
$layers = 'HKCU:\Software\Microsoft\Windows NT\CurrentVersion\AppCompatFlags\Layers'
if (-not (Test-Path $layers)) { New-Item -Path $layers -Force | Out-Null }
New-ItemProperty -Path $layers -Name (Join-Path $GameDir 'EE-AOC.exe') -Value '~ HIGHDPIAWARE' -PropertyType String -Force | Out-Null
Say "The Art of Conquest now draws with the Re-Vision Renderer ($key)" Green
exit 0
