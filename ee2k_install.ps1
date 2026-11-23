# Empire Earth Re-Vision (formerly Empire Earth 2K) - installer (Windows PowerShell 5.1+)
# Installs into the game folder that contains this Empire-Earth-Re-Vision folder (or pass -GameDir).
param(
    [string]$GameDir = '',
    [switch]$SkipDgVoodoo,
    [switch]$SkipRegistry,
    [switch]$NoHD,           # skip the AI-upscaled Ultra HD unit/building/terrain textures
    [string]$HudSize = '',   # 100, 115 or 130 (empty = ask; an upgrade keeps the size chosen before)
    [string]$Screen = ''     # 1920x1080, 2560x1440, 3440x1440, 3840x2160 (empty = keep, or the monitor's own size)
)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$onWindows = ($env:OS -eq 'Windows_NT')

function Say($msg, $color = 'Gray') { Write-Host $msg -ForegroundColor $color }

# ---------------------------------------------------------------- locate the game
if (-not $GameDir) {
    foreach ($c in @((Split-Path $here -Parent), $here)) {
        if (Test-Path (Join-Path $c 'Empire Earth.exe')) { $GameDir = $c; break }
    }
}
if (-not $GameDir -or -not (Test-Path (Join-Path $GameDir 'Empire Earth.exe'))) {
    Say 'Could not find "Empire Earth.exe".' Red
    Say 'Put the Empire-Earth-Re-Vision folder inside your Empire Earth folder (next to Empire Earth.exe) and run it again.' Yellow
    exit 1
}
$exe = Join-Path $GameDir 'Empire Earth.exe'
# 3.5: NeoEE is its own copy of the game; its Empire Earth.exe keeps its settings under Software\Neo\Empire Earth
function Get-GameKey([string]$exePath) {
    try {
        $t = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($exePath))
        if ($t.Contains("Software\Neo\Empire Earth`0")) { return 'HKCU:\Software\Neo\Empire Earth' }
    } catch { }
    return 'HKCU:\Software\SSSI\Empire Earth'
}
$gameKey = Get-GameKey $exe
$neo = $gameKey -like '*\Neo\*'
if ($neo) { Say 'This is NeoEE''s copy of Empire Earth (online lobby): Re-Vision installs on it' Cyan }
$backup = Join-Path $GameDir 'EE2K-backup'
Say "Empire Earth folder: $GameDir" Cyan
New-Item -ItemType Directory -Force -Path $backup | Out-Null

# ---------------------------------------------------------------- 1. back up what we touch
if (-not (Test-Path (Join-Path $backup 'Empire Earth.exe'))) {
    Copy-Item $exe (Join-Path $backup 'Empire Earth.exe')
    Say 'Backed up Empire Earth.exe'
}
# ---------------------------------------------------------------- 2. copy the mod data (backing up anything it replaces)
$manifestPath = Join-Path $backup 'manifest.txt'
$manifest = New-Object System.Collections.Generic.HashSet[string]
if (Test-Path $manifestPath) { foreach ($l in Get-Content $manifestPath) { [void]$manifest.Add($l) } }
# upgrading from EE2K 1.x/2.0 (no manifest yet): loose files already in Data are from the old EE2K
$legacy = (Test-Path (Join-Path $backup 'installed.txt')) -and -not (Test-Path $manifestPath)
if ($legacy) {
    foreach ($leaf in 'dbuiback.dat', 'dbuicontrols.dat', 'dbuiforms.dat', 'dbuifonts.dat') {
        $old = Join-Path $backup $leaf
        if (Test-Path $old) {
            $bk = Join-Path $backup "files\Data\db\$leaf"
            New-Item -ItemType Directory -Force -Path (Split-Path $bk -Parent) | Out-Null
            Move-Item $old $bk -Force
        }
    }
}
# upgrading: the new settings file (new keys and explanations) keeps the values the player chose before
function Merge-Ini([string]$newPath, [string]$oldPath) {
    $old = @{}; $sec = ''
    foreach ($l in Get-Content $oldPath) {
        $t = $l.Trim()
        if ($t -match '^\[(.+)\]$') { $sec = $Matches[1].ToLower(); continue }
        if ($t -eq '' -or $t.StartsWith(';') -or $t.StartsWith('#')) { continue }
        $i = $t.IndexOf('='); if ($i -lt 1) { continue }
        $old["$sec|$($t.Substring(0, $i).Trim().ToLower())"] = $t.Substring($i + 1).Trim()
    }
    $out = New-Object System.Collections.Generic.List[string]; $sec = ''; $script:iniKept = 0
    foreach ($l in Get-Content $newPath) {
        $t = $l.Trim()
        if ($t -match '^\[(.+)\]$') { $sec = $Matches[1].ToLower() }
        elseif ($t -ne '' -and -not $t.StartsWith(';') -and -not $t.StartsWith('#')) {
            $i = $l.IndexOf('=')
            if ($i -gt 0) {
                $k = "$sec|$($l.Substring(0, $i).Trim().ToLower())"
                if ($old.ContainsKey($k) -and -not ($k -eq 'update|repo' -and $old[$k] -eq '')) { $l = $l.Substring(0, $i + 1) + $old[$k]; $script:iniKept++ }   # 3.9.6: an empty Repo takes the new one
            }
        }
        $out.Add($l)
    }
    return ,$out.ToArray()
}
# 3.5: an earlier Re-Vision put its WONLobby.cfg over NeoEE's (the lobby then had no servers): NeoEE's comes back
if ($neo -and $manifest.Contains('WONLobby.cfg')) {
    $bk = Join-Path $backup 'files\WONLobby.cfg'
    if (Test-Path $bk) { Copy-Item $bk (Join-Path $GameDir 'WONLobby.cfg') -Force; Say 'Put back NeoEE''s WONLobby.cfg (its online lobby servers)' }
    [void]$manifest.Remove('WONLobby.cfg')
}
$script:iniKept = -1
$sources = @(Join-Path $here 'files')
if (-not $NoHD) { $sources += (Join-Path $here 'files-hd') }
$copied = 0
foreach ($src in $sources) {
    if (-not (Test-Path $src)) { continue }
    $root = (Resolve-Path $src).Path.TrimEnd('\', '/')
    foreach ($f in Get-ChildItem -Path $root -Recurse -File) {
        $rel = $f.FullName.Substring($root.Length + 1)
        $dst = Join-Path $GameDir $rel
        if ((Test-Path $dst) -and -not $manifest.Contains($rel) -and -not $legacy) {
            $bk = Join-Path $backup "files\$rel"
            New-Item -ItemType Directory -Force -Path (Split-Path $bk -Parent) | Out-Null
            Copy-Item $dst $bk -Force                    # someone else's loose file: keep it for uninstall
        }
        if ($rel -ieq 'Data\db\dbtechtree.dat' -and $manifest.Contains($rel) -and -not (Test-Path $dst)) { continue }   # Engineer switched off in the launcher: keep it off
        if ($rel -ieq 'Data\db\dbtechtree.dat' -and $neo -and -not ($manifest.Contains($rel) -and (Test-Path $dst))) { continue }   # NeoEE: the Engineer starts off (online players' rules)
        if ($neo -and $rel -ieq 'WONLobby.cfg') { continue }   # NeoEE: its own lobby servers (titan.neoee.net) stay
        if ($rel -ieq 'ee2k_renderer.ini' -and (Test-Path $dst) -and $manifest.Contains($rel)) {
            $merged = Merge-Ini $f.FullName $dst          # our own settings file from before: keep its values
            [IO.File]::WriteAllLines($dst, $merged)
            $copied++
            continue
        }
        New-Item -ItemType Directory -Force -Path (Split-Path $dst -Parent) | Out-Null
        Copy-Item $f.FullName $dst -Force
        [void]$manifest.Add($rel)
        $copied++
        if ($copied % 400 -eq 0) { Say "  copied $copied files..." }
    }
}
# Re-Vision Renderer: private copy of the original TnL renderer that the new plugin wraps
$base = Join-Path $GameDir 'EE2K\ee2k_tnl_base.dll'
$tnl = Join-Path $GameDir 'DX7HRTnLDisplay.dll'
if ((Test-Path $tnl) -and -not (Test-Path $base)) {
    New-Item -ItemType Directory -Force -Path (Split-Path $base -Parent) | Out-Null
    Copy-Item $tnl $base
}
if (Test-Path $base) { [void]$manifest.Add('EE2K\ee2k_tnl_base.dll') }
Set-Content -Path $manifestPath -Value ($manifest | Sort-Object)
$hdNote = ''
if ($NoHD) { $hdNote = ' (Ultra HD textures skipped)' }
Say "Copied $copied files: menus and HUD for your screen, fonts, HD icons and textures$hdNote"
if ($script:iniKept -ge 0) { Say "Kept your $($script:iniKept) settings in ee2k_renderer.ini (new settings added with their defaults)" }
# ---------------------------------------------------------------- 2b. screen size and HUD size (3.1)
# the game's video settings as they were, for the uninstaller (before the screen size changes them)
if (-not $SkipRegistry -and $onWindows) {
    $key = $gameKey
    if (-not (Test-Path $key)) { New-Item -Path $key -Force | Out-Null }
    $regBackup = Join-Path $backup 'registry.txt'
    if (-not (Test-Path $regBackup)) {
        $props = Get-ItemProperty -Path $key -ErrorAction SilentlyContinue
        $lines = foreach ($n in 'Game Window Width', 'Game Window Height', 'Game Bit Depth', 'Texture Bit Depth', 'Rasterizer Name') {
            "$n=$($props.$n)"
        }
        Set-Content -Path $regBackup -Value $lines
    }
}
& (Join-Path $here 'ee2k_hudsize.ps1') -GameDir $GameDir -Size $HudSize -Screen $Screen

# ---------------------------------------------------------------- 3. patch the exe (menus at 2560x1440 + wider zoom)
# address, original bytes, new bytes   (GOG / Gold "Empire Earth.exe" and NeoEE's: the same code at the same
# addresses, the files are laid out differently - the address is turned into a place in the file below)
$patches = @(
    @(0x538B38, '00030000', 'a0050000', 'menu height 768 -> 1440'),
    @(0x538B3D, '00040000', '000a0000', 'menu width 1024 -> 2560'),
    @(0x65F2F9, '00030000', 'a0050000', 'leaving a game: height 768 -> 1440'),
    @(0x65F304, '00040000', '000a0000', 'leaving a game: width 1024 -> 2560'),
    @(0x65FAC9, '00030000', 'a0050000', 'game teardown: height 768 -> 1440'),
    @(0x65FACE, '00040000', '000a0000', 'game teardown: width 1024 -> 2560'),
    @(0x661358, '00030000', 'a0050000', 'post-game summary: height 768 -> 1440'),
    @(0x66135D, '00040000', '000a0000', 'post-game summary: width 1024 -> 2560'),
    @(0x82C700, '0000a4c1', '000028c2', 'camera zoom -20.5 -> -42'),
    @(0x82C704, '00000c42', '00006842', 'view distance 35 -> 58'),
    @(0x833AFC, '0000d841', 'b0f83242', 'sound fade start 27 -> 44.7'),
    @(0x833B00, '00000c42', '00006842', 'sound fade end 35 -> 58'),
    @(0x833B04, '0000003e', '967b9a3d', 'sound fade slope')
)
function HexToBytes([string]$h) { $o = New-Object byte[] ($h.Length / 2); for ($i = 0; $i -lt $o.Length; $i++) { $o[$i] = [Convert]::ToByte($h.Substring($i * 2, 2), 16) }; return ,$o }
if ($neo) {
    # NeoEE's exe: only the "large address aware" flag (NeoEE's dreXmod, its lobby theme and Re-Vision's renderer
    # together need more than the 2 GB a 32-bit game gets without it). The menus' screen size is set in memory
    # by the renderer; the camera is NeoEE's dreXmod's. The exe as it was stays in EE2K-backup.
    $bytes = [IO.File]::ReadAllBytes($exe)
    $peOff = [BitConverter]::ToInt32($bytes, 0x3C) + 0x16
    if (($bytes[$peOff] -band 0x20) -eq 0) {
        $bytes[$peOff] = $bytes[$peOff] -bor 0x20
        [IO.File]::WriteAllBytes($exe, $bytes)
        Say 'Empire Earth.exe (NeoEE''s) may now use up to 4 GB of memory'
    } else { Say 'Empire Earth.exe (NeoEE''s) already uses up to 4 GB of memory' }
} else {
    $bytes = [IO.File]::ReadAllBytes($exe)
    function FileOffset([int]$va) {
        $pe = [BitConverter]::ToInt32($bytes, 0x3C); $n = [BitConverter]::ToUInt16($bytes, $pe + 6)
        $sec = $pe + 24 + [BitConverter]::ToUInt16($bytes, $pe + 20); $rva = $va - 0x400000
        for ($i = 0; $i -lt $n; $i++) {
            $o = $sec + 40 * $i
            $sva = [BitConverter]::ToInt32($bytes, $o + 12); $raw = [BitConverter]::ToInt32($bytes, $o + 16); $ptr = [BitConverter]::ToInt32($bytes, $o + 20)
            if ($rva -ge $sva -and $rva + 4 -le $sva + $raw) { return $ptr + $rva - $sva }
        }
        return -1
    }
    $changed = 0; $already = 0; $unknown = 0
    foreach ($p in $patches) {
        $off = FileOffset $p[0]; $old = HexToBytes $p[1]; $new = HexToBytes $p[2]
        if ($off -lt 0) { $unknown++; Say "  skipped ($($p[3])): not in this exe build" Yellow; continue }
        $cur = $bytes[$off..($off + 3)]
        if ((Compare-Object $cur $new -SyncWindow 0) -eq $null) { $already++; continue }
        if ((Compare-Object $cur $old -SyncWindow 0) -ne $null) { $unknown++; Say "  skipped ($($p[3])): unexpected bytes in this exe build" Yellow; continue }
        for ($i = 0; $i -lt 4; $i++) { $bytes[$off + $i] = $new[$i] }
        $changed++
    }
    # let the 32-bit game use up to 4 GB of memory on 64-bit Windows (2K textures + DirectX wrapper need room)
    $peOff = [BitConverter]::ToInt32($bytes, 0x3C) + 0x16
    if (($bytes[$peOff] -band 0x20) -eq 0) { $bytes[$peOff] = $bytes[$peOff] -bor 0x20; $changed++ }
    if ($changed -gt 0) { [IO.File]::WriteAllBytes($exe, $bytes) }
    Say "Patched Empire Earth.exe ($changed changes, $already already applied, $unknown skipped)"
}

# ---------------------------------------------------------------- 4. dgVoodoo2 (only for the original renderers)
# The Re-Vision Renderer draws with Direct3D 11 itself (v2.4). dgVoodoo2 is kept as the fallback that lets the
# game's original "Direct3D" / "Direct3D Hardware TnL" renderers run on modern Windows.
if (-not $SkipDgVoodoo) {
    $dd = Join-Path $GameDir 'DDraw.dll'
    if (-not (Test-Path $dd)) {
        try {
            Say 'Downloading dgVoodoo2 (DirectX 7 wrapper)...'
            [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
            $zip = Join-Path $env:TEMP 'dgVoodoo2_87_5.zip'
            if (-not $env:TEMP) { $zip = Join-Path $backup 'dgVoodoo2_87_5.zip' }
            Invoke-WebRequest -UseBasicParsing -Uri 'https://github.com/dege-diosg/dgVoodoo2/releases/download/v2.87.5/dgVoodoo2_87_5.zip' -OutFile $zip
            $tmp = Join-Path $backup 'dgvoodoo_tmp'
            if (Test-Path $tmp) { Remove-Item $tmp -Recurse -Force }
            Expand-Archive -Path $zip -DestinationPath $tmp -Force
            Copy-Item (Join-Path $tmp 'MS\x86\DDraw.dll') $GameDir
            Copy-Item (Join-Path $tmp 'MS\x86\D3DImm.dll') $GameDir
            Remove-Item $tmp -Recurse -Force
            Set-Content -Path (Join-Path $backup 'dgvoodoo_installed.txt') -Value 'yes'
            Say 'dgVoodoo2 installed.'
        } catch {
            Say 'Could not download dgVoodoo2 automatically.' Yellow
            Say '  Get it from https://github.com/dege-diosg/dgVoodoo2/releases and copy MS\x86\DDraw.dll and MS\x86\D3DImm.dll next to Empire Earth.exe.' Yellow
        }
    } else {
        Say 'DDraw.dll already present - keeping your existing DirectDraw wrapper.'
    }
    Copy-Item (Join-Path $here 'dgVoodoo.ee2k.conf') (Join-Path $GameDir 'dgVoodoo.conf') -Force
}

# ---------------------------------------------------------------- 5. game settings: 2560x1440, 32-bit, hardware T&L
if (-not $SkipRegistry -and $onWindows) {
    $key = $gameKey
    if (-not (Test-Path $key)) { New-Item -Path $key -Force | Out-Null }
    Set-ItemProperty -Path $key -Name 'Game Bit Depth' -Value 32 -Type DWord
    Set-ItemProperty -Path $key -Name 'Texture Bit Depth' -Value 32 -Type DWord
    $rast = 'Re-Vision Renderer'
    if (-not (Test-Path (Join-Path $GameDir 'EE2KDisplay.dll'))) { $rast = 'Direct3D Hardware TnL' }
    Set-ItemProperty -Path $key -Name 'Rasterizer Name' -Value $rast -Type String
    # stop Windows display scaling from blurring/cropping the game
    $layers = 'HKCU:\Software\Microsoft\Windows NT\CurrentVersion\AppCompatFlags\Layers'
    if (-not (Test-Path $layers)) { New-Item -Path $layers -Force | Out-Null }
    New-ItemProperty -Path $layers -Name $exe -Value '~ HIGHDPIAWARE' -PropertyType String -Force | Out-Null
    if ($rast -eq 'Re-Vision Renderer') { $rast = 'Re-Vision Renderer (Direct3D 11)' }
    Say "Game set to 32-bit colour, renderer: $rast"

}

# ---------------------------------------------------------------- 6. the launcher and its shortcuts (v2.8.1)
# upgrading from Empire Earth 2K: its launcher and shortcuts are replaced by the Re-Vision ones
$oldLauncher = Join-Path $GameDir 'EE2K Launcher.exe'
if (Test-Path $oldLauncher) { Remove-Item $oldLauncher -Force -ErrorAction SilentlyContinue }
if ($manifest.Remove('EE2K Launcher.exe')) { Set-Content -Path $manifestPath -Value ($manifest | Sort-Object) }
$scList = Join-Path $backup 'shortcuts.txt'
if (Test-Path $scList) { foreach ($l in Get-Content $scList) { if ($l -and (Test-Path $l)) { Remove-Item $l -Force -ErrorAction SilentlyContinue } } }
$launcher = Join-Path $GameDir 'Re-Vision Launcher.exe'
# 3.9.9: one launcher for every copy: each copy is listed for the launcher's game picker, and there is one
# shortcut ("Empire Earth Re-Vision") - it opens the copy picked last in the launcher
if ($onWindows) {
    try {
        $copies = 'HKCU:\Software\Re-Vision\Copies'
        if (-not (Test-Path $copies)) { New-Item -Path $copies -Force | Out-Null }
        Set-ItemProperty -Path $copies -Name $(if ($neo) { 'NeoEE' } else { 'EE' }) -Value $GameDir -Type String
    } catch { }
}
if ($onWindows -and (Test-Path $launcher)) {
    $made = @()
    try {
        $sh = New-Object -ComObject WScript.Shell
        foreach ($dir in @([Environment]::GetFolderPath('Desktop'), [Environment]::GetFolderPath('Programs'))) {
            if (-not $dir -or -not (Test-Path $dir)) { continue }
            $old = Join-Path $dir 'Empire Earth Re-Vision (NeoEE).lnk'          # 3.9.8 and older: one per copy
            if (Test-Path $old) { Remove-Item $old -Force -ErrorAction SilentlyContinue }
            $lnk = Join-Path $dir 'Empire Earth Re-Vision.lnk'
            $s = $sh.CreateShortcut($lnk)
            $s.TargetPath = $launcher
            $s.WorkingDirectory = $GameDir
            $s.IconLocation = "$launcher,0"
            $s.Description = 'Empire Earth Re-Vision - pick the game (GOG, NeoEE, The Art of Conquest), the HUD size and graphics, then play'
            $s.Save()
            $made += $lnk
        }
    } catch { Say "Could not create the shortcuts: $($_.Exception.Message)" Yellow }
    if ($made.Count) {
        Set-Content -Path $scList -Value $made
        Say "Shortcut `"$([IO.Path]::GetFileNameWithoutExtension($made[0]))`" added to the desktop and the Start menu: it opens the launcher."
    }
}

# 3.4: "Age" instead of "Epoch" in the game's text (Language.dll and the multiplayer room's texts);
# the launcher does it and keeps the originals in EE2K-backup ([Text] AgeNotEpoch=0 puts them back)
if ($onWindows -and (Test-Path $launcher)) {
    try {
        $p = Start-Process -FilePath $launcher -ArgumentList '--age-text' -WorkingDirectory $GameDir -Wait -PassThru
        if ($p.ExitCode -eq 0) { Say 'The game now says "Age" where it said "Epoch".' } else { Say 'Could not change "Epoch" to "Age" (is the game running?). The launcher tries again at its next start.' Yellow }
    } catch { Say "Could not run the launcher: $($_.Exception.Message)" Yellow }
}

# 3.5: the settings must be writable for the normal user. Setup runs as administrator, and a game in
# "Program Files" (NeoEE's copy) lets normal users change nothing there: the launcher could not save its
# settings ("Could not save ee2k_renderer.ini"). Like NeoEE's own Setup (its Data and Users folders and its
# settings files), signed-in users may change Re-Vision's settings file, its log, Data and EE2K-backup -
# never the game's program files. Copies Windows made in the VirtualStore while it was read-only go away.
if ($onWindows) {
    $users = '*S-1-5-11'                                      # Authenticated Users (any language of Windows)
    $log = Join-Path $GameDir 'ee2k_renderer.log'
    if (-not (Test-Path $log)) { New-Item -ItemType File -Path $log -Force | Out-Null }
    $granted = 0
    foreach ($f in @((Join-Path $GameDir 'ee2k_renderer.ini'), $log)) {
        if (Test-Path $f) { & icacls.exe $f /grant "${users}:(M)" /C /Q 2>&1 | Out-Null; if ($LASTEXITCODE -eq 0) { $granted++ } }
    }
    foreach ($d in @((Join-Path $GameDir 'Data'), $backup)) {
        if (Test-Path $d) { & icacls.exe $d /grant "${users}:(OI)(CI)(M)" /T /C /Q 2>&1 | Out-Null; if ($LASTEXITCODE -eq 0) { $granted++ } }
    }
    $vs = Join-Path $env:LOCALAPPDATA ('VirtualStore\' + ($GameDir -replace '^[A-Za-z]:\\', ''))
    foreach ($f in 'ee2k_renderer.ini', 'ee2k_renderer.log') { $v = Join-Path $vs $f; if (Test-Path $v) { Remove-Item $v -Force -ErrorAction SilentlyContinue } }
    Say "Settings, log and game data can be changed by the normal user ($granted of 4 permissions set)"
}

Set-Content -Path (Join-Path $backup 'installed.txt') -Value (Get-Date).ToString('s')
if (-not $SkipDgVoodoo -and -not ((Test-Path (Join-Path $GameDir 'DDraw.dll')) -and (Test-Path (Join-Path $GameDir 'D3DImm.dll')))) {
    Say ''
    Say 'Note: dgVoodoo2 is not installed. The Re-Vision Renderer does not need it, but the original renderers' Yellow
    Say '("Direct3D", "Direct3D Hardware TnL") usually crash on modern Windows without it.' Yellow
}
Say ''
Say 'Empire Earth Re-Vision is installed.' Green
Say 'Start it with the "Empire Earth Re-Vision" shortcut, "Re-Vision Launcher.exe" or the game as usual: the launcher' Green
Say 'lets you pick the HUD size, frame rate and graphics before the game starts.' Green
Say 'To undo everything, run "Uninstall Re-Vision.bat".' Gray
