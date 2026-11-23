# Empire Earth Re-Vision mod - uninstaller: puts back everything the installer changed.
param([string]$GameDir = '')
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
function Say($msg, $color = 'Gray') { Write-Host $msg -ForegroundColor $color }

if (-not $GameDir) {
    foreach ($c in @((Split-Path $here -Parent), $here)) {
        if (Test-Path (Join-Path $c 'Empire Earth.exe')) { $GameDir = $c; break }
    }
}
$backup = Join-Path $GameDir 'EE2K-backup'
if (-not $GameDir -or -not (Test-Path $backup)) { Say 'No Empire Earth Re-Vision installation found.' Yellow; exit 1 }

$orig = Join-Path $backup 'Empire Earth.exe'
if (Test-Path $orig) { Copy-Item $orig (Join-Path $GameDir 'Empire Earth.exe') -Force; Say 'Restored Empire Earth.exe' }

$manifestPath = Join-Path $backup 'manifest.txt'
if (Test-Path $manifestPath) {
    foreach ($rel in Get-Content $manifestPath) {
        if (-not $rel) { continue }
        $p = Join-Path $GameDir $rel
        $b = Join-Path $backup "files\$rel"
        if (Test-Path $b) { Copy-Item $b $p -Force } elseif (Test-Path $p) { Remove-Item $p -Force }
    }
}
# 3.4: the original "Epoch" texts (Language.dll and the multiplayer room's texts)
$lang = Join-Path $backup 'Language.dll.original'
if (Test-Path $lang) { Copy-Item $lang (Join-Path $GameDir 'Language.dll') -Force; Say 'Restored Language.dll' }
$lobbyBackup = Join-Path $backup 'lobby'
if (Test-Path $lobbyBackup) {
    foreach ($f in Get-ChildItem $lobbyBackup -Filter '*.cfg') { Copy-Item $f.FullName (Join-Path $GameDir "Data\WONLobby Resources\$($f.Name)") -Force }
    Say 'Restored the multiplayer room texts'
}
foreach ($p in 'Language.dll.rv-old', 'Language.dll.rv-new') { $q = Join-Path $GameDir $p; if (Test-Path $q) { Remove-Item $q -Force -ErrorAction SilentlyContinue } }
foreach ($f in 'ee2k_renderer.log') { $p = Join-Path $GameDir $f; if (Test-Path $p) { Remove-Item $p -Force } }
$sc = Join-Path $backup 'shortcuts.txt'                     # the launcher's shortcuts (v2.8.1)
# 3.9.9: the copies share one shortcut: when another copy with Re-Vision stays, the shortcut opens its launcher
$other = $null
$copies = 'HKCU:\Software\Re-Vision\Copies'
if (Test-Path $copies) {
    $cp = Get-ItemProperty -Path $copies -ErrorAction SilentlyContinue
    foreach ($n in 'EE', 'NeoEE', 'AoC', 'NeoAoC') {
        $d = $cp.$n
        if (-not $d) { continue }
        if ($d.TrimEnd('\') -ieq $GameDir.TrimEnd('\')) { Remove-ItemProperty -Path $copies -Name $n -ErrorAction SilentlyContinue; continue }
        if (-not $other -and (Test-Path (Join-Path $d 'Re-Vision Launcher.exe'))) { $other = $d }
    }
}
if (Test-Path $sc) {
    foreach ($l in Get-Content $sc) {
        if (-not $l -or -not (Test-Path $l)) { continue }
        $keep = $false
        if ($other) {
            try {
                $s = (New-Object -ComObject WScript.Shell).CreateShortcut($l)
                $s.TargetPath = Join-Path $other 'Re-Vision Launcher.exe'
                $s.WorkingDirectory = $other
                $s.IconLocation = "$($s.TargetPath),0"
                $s.Save()
                $keep = $true
            } catch { }
        }
        if (-not $keep) { Remove-Item $l -Force }
    }
}
# 3.9.3: the launcher's hotkeys file (Data\db\dbButtons.dat): another mod's file back, or none
$hkAct = Join-Path $GameDir 'EE2K\hotkeys\active.txt'
if (Test-Path $hkAct) {
    $hkCur = Join-Path $GameDir 'Data\db\dbButtons.dat'
    $hkBase = Join-Path $GameDir 'EE2K\hotkeys\dbbuttons.base.dat'
    if (Test-Path $hkBase) { Copy-Item $hkBase $hkCur -Force; Remove-Item $hkBase -Force } elseif (Test-Path $hkCur) { Remove-Item $hkCur -Force }
    Remove-Item $hkAct -Force -ErrorAction SilentlyContinue
    Say 'Removed the hotkeys file'
}
$ee2k = Join-Path $GameDir 'EE2K'                          # empty folders the mod created (deepest first)
if (Test-Path $ee2k) {
    Get-ChildItem $ee2k -Recurse -Directory | Sort-Object { $_.FullName.Length } -Descending |
        ForEach-Object { if (-not (Get-ChildItem $_.FullName -Force)) { Remove-Item $_.FullName -Force } }
}
foreach ($d in 'EE2K', 'Data\Textures', 'Data\db') {         # folders the mod created, if now empty
    $sub = Join-Path $GameDir $d
    if ((Test-Path $sub) -and -not (Get-ChildItem $sub -Force)) { Remove-Item $sub -Force }
}
Say 'Removed the Re-Vision menus, HUD layout, launcher and renderer'

if (Test-Path (Join-Path $backup 'dgvoodoo_installed.txt')) {
    foreach ($f in 'DDraw.dll', 'D3DImm.dll', 'dgVoodoo.conf') {
        $p = Join-Path $GameDir $f
        if (Test-Path $p) { Remove-Item $p -Force }
    }
    Say 'Removed dgVoodoo2'
}

# 3.5: NeoEE is its own copy of the game; its Empire Earth.exe keeps its settings under Software\Neo\Empire Earth
function Get-GameKey([string]$exePath) {
    try {
        $t = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($exePath))
        if ($t.Contains("Software\Neo\Empire Earth`0")) { return 'HKCU:\Software\Neo\Empire Earth' }
    } catch { }
    return 'HKCU:\Software\SSSI\Empire Earth'
}
$regBackup = Join-Path $backup 'registry.txt'
if (($env:OS -eq 'Windows_NT') -and (Test-Path $regBackup)) {
    $key = Get-GameKey (Join-Path $GameDir 'Empire Earth.exe')
    foreach ($line in Get-Content $regBackup) {
        $n, $v = $line -split '=', 2
        if ($v -eq '') { Remove-ItemProperty -Path $key -Name $n -ErrorAction SilentlyContinue; continue }
        if ($n -eq 'Rasterizer Name') { Set-ItemProperty -Path $key -Name $n -Value $v -Type String }
        else { Set-ItemProperty -Path $key -Name $n -Value ([int]$v) -Type DWord }
    }
    $layers = 'HKCU:\Software\Microsoft\Windows NT\CurrentVersion\AppCompatFlags\Layers'
    Remove-ItemProperty -Path $layers -Name (Join-Path $GameDir 'Empire Earth.exe') -ErrorAction SilentlyContinue
    Say 'Restored your previous video settings'
}

Remove-Item $backup -Recurse -Force
Say 'Empire Earth Re-Vision has been removed.' Green
