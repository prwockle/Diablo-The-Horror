<#
  LOCAL CO-OP ON ONE PC: 2-4 windows of Diablo: The Horror, tiled so they fill the screen like split-screen, with a WATCHDOG that keeps them that way.
  (The game has no real split-screen: every window is a normal multiplayer player, joined over the PC's own network.)

    .\tools\local-coop.ps1                     2 players side by side
    .\tools\local-coop.ps1 -Players 4          4 players, 2x2 tiles
    .\tools\local-coop.ps1 -Players 3          2 on top, 1 along the bottom
    .\tools\local-coop.ps1 -Pads -1,0,1,2      game controllers: player 1 none (keyboard + mouse), player 2 = XInput pad 0, player 3 = pad 1, player 4 = pad 2 (the default)
    .\tools\local-coop.ps1 -Pads 0,1           two players, each on a pad (player 1 on pad 0)
    .\tools\local-coop.ps1 -Frame              keep the window frames (title bars; also switches the tile watch off)
    .\tools\local-coop.ps1 -MusicAll           music in every window (by default only player 1's window plays music: four copies of the same tune on top of each other are too much)
    .\tools\local-coop.ps1 -Mute               no sound at all in windows 2-4 (by default every window has its own sound effects, but music only in window 1)
    .\tools\local-coop.ps1 -KeepTaskbar        tile only the area above the taskbar (default: the whole screen, on top of the taskbar)
    .\tools\local-coop.ps1 -NoLock             never lock the keyboard and mouse to window 1 (the tile watch still runs)
    .\tools\local-coop.ps1 -Stop               close every co-op window (only the copies in coop\, never your normal game)

  HOW TO PLAY
   1. Player 1 (top-left window) hosts: Multi Player, pick or make a hero, Local Area Network (UDP), Create Game.
   2. Every other window: Multi Player, pick or make a hero, Local Area Network (UDP), and the game of player 1 is in the list: select it, OK.
      (Click a window to give it the keyboard and mouse. The menus need the mouse or keyboard; a game controller plays once the window is in the game.)
   3. Windows asks about the firewall the first time a copy joins: "Allow access" (private networks is enough). One question per window.
  To leave: quit the game in window 1. When window 1 is gone, every other window is closed with it.

  THE WATCHDOG (this script keeps running behind the windows and checks about five times a second)
   * TILES: a window that was moved or resized (Win+arrows, Alt+Space ...) is put back on its tile.
   * FOCUS LOCK, window by window: as soon as a window of players 2-4 is IN THE GAME (the game writes "game loop: start" to its horror.log) it is switched off for the mouse and keyboard,
     so a misclick on a controller player's window cannot take the keyboard and mouse away from player 1 (the click does nothing; the focus goes to window 1). A window that is still in its
     menus (hero choice, joining) stays clickable, so you can click through the menus of every window. Window 1 is never switched off. Another program (Discord ...) can still have the
     focus: the watchdog leaves it alone, and window 1 gets it back when you click a game window.
   * A window's lock lifts by itself when it leaves the game (death screen, menu) and returns when it is back in.
   * At the start window 1 gets the focus (after this console has hidden itself, which is what used to hand the focus to the last window).
   * SCROLL LOCK is the escape hotkey: press it to switch the lock off or on again (a low beep = free, a high beep = locked).
  Each window is a copy of the game in coop\p1 ... coop\p4 (the big data files are hard links, so nothing is copied twice), with a config.ini of its own made from your normal
  config.ini at every start, and its own heroes. The copy of the game files is refreshed from the game folder at every start.
  Only the host (player 1, the default network ports) can create the game; players 2-4 listen on ports of their own so they can live on the same PC.
#>
param(
  [ValidateRange(2, 4)][int]$Players = 2,
  [int[]]$Pads = @(),                           # XInput pad (0-3) for each player, -1 = none. Default: -1,0,1,2
  [string]$GameFolder = '',                     # where DH.exe and your normal config.ini are (default: build\ next to this tools folder, or the folder above it)
  [string]$CoopFolder = '',                     # where the window copies live (default: coop\)
  [int]$ScreenW = 0, [int]$ScreenH = 0,         # the area to tile (default: the whole primary screen)
  [int]$OriginX = 0, [int]$OriginY = 0,         # its top-left corner
  [switch]$Frame,                               # keep the window frames
  [switch]$MusicAll,                            # music in every window
  [switch]$Mute,                                # windows 2-4 without any sound
  [switch]$KeepTaskbar,                         # tile only the area above the taskbar
  [switch]$NoLock,                              # never lock the keyboard and mouse to window 1
  [switch]$KeepConsole,                         # keep this console window visible (default: it hides itself once the game windows are up)
  [switch]$Stop,                                # close every co-op window and quit
  [switch]$NoLaunch                             # (debug) only prepare the folders and the config files
)
$root = Split-Path -Parent $PSScriptRoot
if (-not $GameFolder) { $GameFolder = if (Test-Path (Join-Path $root 'build\DH.exe')) { Join-Path $root 'build' } else { $root } }   # source tree, or a release folder
if (-not $CoopFolder) { $CoopFolder = Join-Path $root 'coop' }
$CoopFolder = [IO.Path]::GetFullPath($CoopFolder)
$GameFolder = [IO.Path]::GetFullPath($GameFolder)
Add-Type -AssemblyName System.Windows.Forms, System.Drawing

function Get-CoopProcesses {
  Get-CimInstance Win32_Process -Filter "Name='DH.exe'" | Where-Object { $_.ExecutablePath -and $_.ExecutablePath.StartsWith($CoopFolder, [StringComparison]::OrdinalIgnoreCase) }
}
if ($Stop) {
  $n = 0; foreach ($p in @(Get-CoopProcesses)) { try { Stop-Process -Id $p.ProcessId -Force; $n++ } catch {} }
  "closed $n co-op window(s)"; return
}
if (@(Get-CoopProcesses).Count -gt 0) { 'Co-op windows are already open. Close them first (quit in window 1, or run this script with -Stop).'; return }
if (-not (Test-Path (Join-Path $GameFolder 'DH.exe'))) { throw "DH.exe not found in $GameFolder" }

# ---- the area to tile and the tile of each player --------------------------------------------------------------------
if ($ScreenW -le 0 -or $ScreenH -le 0) {
  if ($KeepTaskbar) { $b = [Windows.Forms.Screen]::PrimaryScreen.WorkingArea } else { $b = [Windows.Forms.Screen]::PrimaryScreen.Bounds }
  $ScreenW = $b.Width; $ScreenH = $b.Height; $OriginX = $b.X; $OriginY = $b.Y
}
$hw = [int]($ScreenW / 2); $hh = [int]($ScreenH / 2)
$tiles = switch ($Players) {                    # each tile: x, y, width, height
  2 { @(@($OriginX, $OriginY, $hw, $ScreenH), @(($OriginX + $hw), $OriginY, ($ScreenW - $hw), $ScreenH)) }
  3 { @(@($OriginX, $OriginY, $hw, $hh), @(($OriginX + $hw), $OriginY, ($ScreenW - $hw), $hh), @($OriginX, ($OriginY + $hh), $ScreenW, ($ScreenH - $hh))) }
  default { @(@($OriginX, $OriginY, $hw, $hh), @(($OriginX + $hw), $OriginY, ($ScreenW - $hw), $hh), @($OriginX, ($OriginY + $hh), $hw, ($ScreenH - $hh)), @(($OriginX + $hw), ($OriginY + $hh), ($ScreenW - $hw), ($ScreenH - $hh))) }
}
if ($Pads.Count -eq 0) { $Pads = @(-1, 0, 1, 2) }

Add-Type @'
using System; using System.Runtime.InteropServices;
public static class HC {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  [DllImport("kernel32.dll")] public static extern IntPtr GetConsoleWindow();
  [DllImport("kernel32.dll")] public static extern uint GetCurrentThreadId();
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool BringWindowToTop(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll")] public static extern bool AttachThreadInput(uint a, uint b, bool attach);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr after, int x, int y, int w, int hgt, uint flags);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr h);
  [DllImport("user32.dll")] public static extern bool IsWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool EnableWindow(IntPtr h, bool enable);
  [DllImport("user32.dll")] public static extern bool IsWindowEnabled(IntPtr h);
  [DllImport("user32.dll")] public static extern short GetAsyncKeyState(int vk);
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("kernel32.dll", CharSet = CharSet.Unicode)] public static extern bool CreateHardLink(string newFile, string existing, IntPtr sec);
}
'@

# ---- one folder per player: the game files (data hard-linked), and a config.ini made from yours ----------------------
function Sync-GameFiles($dest) {
  New-Item -ItemType Directory -Force $dest | Out-Null
  foreach ($f in Get-ChildItem $GameFolder -File) {
    $target = Join-Path $dest $f.Name
    $ext = $f.Extension.ToLowerInvariant()
    if ($ext -in '.mor', '.mpq') {                                   # the big data files: a hard link, never a second copy
      if (-not (Test-Path $target)) {
        if (-not [HC]::CreateHardLink($target, $f.FullName, [IntPtr]::Zero)) { Copy-Item $f.FullName $target -Force }   # (a copy only if the two folders are on different drives)
      }
    } elseif ($ext -in '.exe', '.dll', '.sn2') {                      # the program: refreshed when the game folder has a newer one
      $t = Get-Item $target -ErrorAction SilentlyContinue
      if (-not $t -or $t.Length -ne $f.Length -or $t.LastWriteTimeUtc -ne $f.LastWriteTimeUtc) { Copy-Item $f.FullName $target -Force }
    }
  }
  foreach ($sub in 'ambient', 'voiceover') {                          # your own sound files: ambient tracks and voice packs
    Get-ChildItem (Join-Path $GameFolder $sub) -Recurse -File -Filter *.ogg -ErrorAction SilentlyContinue |
      Where-Object { $_.FullName -notlike '*\voiceover\reference\*' } | ForEach-Object {
        $target = Join-Path $dest $_.FullName.Substring($GameFolder.Length).TrimStart('\')
        New-Item -ItemType Directory -Force (Split-Path $target) | Out-Null
        Copy-Item $_.FullName $target -Force
      }
  }
}

function Write-CoopConfig($dest, $index, $tile, $pad) {
  $mine = [ordered]@{
    'HorrorMultiInstance' = 'on'; 'HorrorNetSlot' = "$index"; 'HorrorControllerSlot' = "$pad"
    'screenwidth' = "$($tile[2])"; 'screenheight' = "$($tile[3])"; 'fullscreen' = 'winoff'
    'HorrorWindowX' = "$($tile[0])"; 'HorrorWindowY' = "$($tile[1])"; 'HorrorBorderless' = $(if ($Frame) { 'off' } else { 'on' })
    'HorrorNoMusic' = $(if ($index -gt 0 -and -not $MusicAll) { 'on' } else { 'off' })      # players 2-4: no music (the same tune four times on top of each other), sound effects stay
  }
  if ($index -gt 0 -and $Mute) { $mine['sound'] = 'off' }
  $src = Join-Path $GameFolder 'config.ini'
  $lines = if (Test-Path $src) { @(Get-Content $src) } else { @() }
  $out = New-Object System.Collections.ArrayList
  foreach ($l in $lines) {
    $skip = $false
    foreach ($k in $mine.Keys) { if ($l -match ('^\s*set\s+' + [regex]::Escape($k) + '(\s|$)')) { $skip = $true; break } }
    if (-not $skip) { [void]$out.Add($l) }
  }
  [void]$out.Add('')
  [void]$out.Add('// ---- local co-op: written by tools\local-coop.ps1 at every start, do not edit here (edit the config.ini of the game folder) ----')
  foreach ($k in $mine.Keys) { [void]$out.Add("set $k $($mine[$k])") }
  [IO.File]::WriteAllLines((Join-Path $dest 'config.ini'), [string[]]$out, (New-Object Text.UTF8Encoding($false)))
}

$dirs = @()
for ($i = 0; $i -lt $Players; $i++) {
  $d = Join-Path $CoopFolder ("p{0}" -f ($i + 1)); $dirs += $d
  Sync-GameFiles $d
  $pad = -1; if ($i -lt $Pads.Count) { $pad = $Pads[$i] }
  Write-CoopConfig $d $i $tiles[$i] $pad
}
if ($NoLaunch) { "prepared $Players folder(s) in $CoopFolder"; return }

# ---- start the windows ------------------------------------------------------------------------------------------------
# (the game starts itself a second time and the first process ends, so the window of a player is looked up by the exe path of that player's folder)
function Find-PlayerProcess($dir) {
  $exe = Join-Path $dir 'DH.exe'
  $p = Get-CimInstance Win32_Process -Filter "Name='DH.exe'" | Where-Object { $_.ExecutablePath -ieq $exe } | Sort-Object CreationDate -Descending | Select-Object -First 1
  if ($p) { Get-Process -Id $p.ProcessId -ErrorAction SilentlyContinue }
}
$logStart = @(0) * $Players          # size of each horror.log before the game started: only what is written after it counts
for ($i = 0; $i -lt $Players; $i++) {
  $lg = Join-Path $dirs[$i] 'horror.log'; if (Test-Path $lg) { $logStart[$i] = (Get-Item $lg).Length }
  $pad = -1; if ($i -lt $Pads.Count) { $pad = $Pads[$i] }
  $padText = 'keyboard + mouse'; if ($pad -ge 0) { $padText = "XInput pad $pad" }
  $soundText = if ($i -eq 0 -or $MusicAll) { 'sound + music' } elseif ($Mute) { 'silent' } else { 'sound effects, no music' }
  $t = $tiles[$i]
  "player $($i + 1): tile $($t -join ' x ')   $padText   $soundText   $(if ($i -eq 0) { 'HOSTS the game' } else { 'joins' })"
  [void](Start-Process (Join-Path $dirs[$i] 'DH.exe') -WorkingDirectory $dirs[$i])
  Start-Sleep -Seconds $(if ($i -eq 0) { 8 } else { 5 })
}

# every window is waited for (up to 60 s)
$sw = [Diagnostics.Stopwatch]::StartNew(); $handles = @([IntPtr]::Zero) * $Players
while ($sw.Elapsed.TotalSeconds -lt 60 -and @($handles | Where-Object { $_ -eq [IntPtr]::Zero }).Count -gt 0) {
  for ($i = 0; $i -lt $Players; $i++) {
    if ($handles[$i] -ne [IntPtr]::Zero) { continue }
    $p = Find-PlayerProcess $dirs[$i]
    if ($p -and $p.MainWindowHandle -ne [IntPtr]::Zero) { $handles[$i] = $p.MainWindowHandle }
  }
  Start-Sleep -Milliseconds 500
}
$missing = @(0..($Players - 1) | Where-Object { $handles[$_] -eq [IntPtr]::Zero })
if ($missing.Count) { "no window yet for player(s): $(($missing | ForEach-Object { $_ + 1 }) -join ', ')  (the game may still be loading, or it stopped: see coop\pN\horror.log)" }
$topmost = (-not $KeepTaskbar) -and (-not $Frame)
if ($topmost) {
  foreach ($h in $handles) { if ($h -ne [IntPtr]::Zero) { [void][HC]::SetWindowPos($h, [IntPtr](-1), 0, 0, 0, 0, 0x0013) } }      # HWND_TOPMOST, no move, no resize, no activate
}

# ---- the watchdog -----------------------------------------------------------------------------------------------------
# Window 1 gets the keyboard and mouse. Windows only lets the foreground process do that, so the same trick as the game's test tools is used: attach to the input of the window that has it now.
function Give-Focus([IntPtr]$h) {
  if ($h -eq [IntPtr]::Zero -or -not [HC]::IsWindow($h)) { return $false }
  $fg = [HC]::GetForegroundWindow(); $pid1 = [uint32]0
  $t1 = [HC]::GetWindowThreadProcessId($fg, [ref]$pid1); $t2 = [HC]::GetCurrentThreadId()
  if ($t1 -ne 0 -and $t1 -ne $t2) { [void][HC]::AttachThreadInput($t2, $t1, $true) }
  [HC]::keybd_event(0x12, 0, 0, [UIntPtr]::Zero); [HC]::keybd_event(0x12, 0, 2, [UIntPtr]::Zero)       # a tap on Alt: counts as input of ours
  [void][HC]::BringWindowToTop($h); [void][HC]::SetForegroundWindow($h)
  if ($t1 -ne 0 -and $t1 -ne $t2) { [void][HC]::AttachThreadInput($t2, $t1, $false) }
  return ([HC]::GetForegroundWindow() -eq $h)
}
if ($KeepConsole) { 'All windows are up. The watchdog is running (Scroll Lock = focus lock off/on). Press Enter here, or quit the game in window 1, to close every window.' }
else { $con = [HC]::GetConsoleWindow(); if ($con -ne [IntPtr]::Zero) { [void][HC]::ShowWindow($con, 0) } }
# "re-check the focus": window 1 must really have it after the start. This comes AFTER the console is hidden: hiding it hands the focus to the next window in line, which used to be
# the last of the (topmost) game windows, so you had to click window 1 first. Tried a few times: the game windows also take the focus while they load.
Start-Sleep -Milliseconds 500
for ($try = 0; $try -lt 6 -and $handles[0] -ne [IntPtr]::Zero; $try++) { if (Give-Focus $handles[0]) { break }; Start-Sleep -Milliseconds 400 }

# what each window has written to horror.log since the start: "game loop: start" / "game loop: end" tell whether the window is in the game
$offset = @($logStart); $starts = @(0) * $Players; $ends = @(0) * $Players
function Update-GameState {
  for ($i = 0; $i -lt $Players; $i++) {
    $lg = Join-Path $dirs[$i] 'horror.log'
    try {
      $fs = [IO.File]::Open($lg, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::ReadWrite)
      try {
        if ($fs.Length -lt $offset[$i]) { $offset[$i] = 0 }                         # the log was replaced
        if ($fs.Length -gt $offset[$i]) {
          [void]$fs.Seek($offset[$i], [IO.SeekOrigin]::Begin)
          $buf = New-Object byte[] ($fs.Length - $offset[$i]); $n = $fs.Read($buf, 0, $buf.Length)
          $text = [Text.Encoding]::ASCII.GetString($buf, 0, $n)
          $starts[$i] += ([regex]::Matches($text, 'game loop: start')).Count
          $ends[$i] += ([regex]::Matches($text, 'game loop: end')).Count
          $offset[$i] += $n
        }
      } finally { $fs.Dispose() }
    } catch {}
  }
}
function Beep-Safe([int]$hz) { try { [Console]::Beep($hz, 90) } catch {} }

$lockWanted = -not $NoLock              # Scroll Lock flips this (polled every 25 ms inside the wait at the end of the loop)
$ourPids = @()
$lastToggle = 0
$lockedWin = @($false) * $Players       # which windows are switched off right now
$scrollWasDown = $false
$gone = 0; $loops = 0
$statusFile = Join-Path $CoopFolder 'watchdog.txt'
while ($true) {
  if ($KeepConsole -and [Console]::KeyAvailable) { [void][Console]::ReadKey($true); break }
  # window 1 gone for 3 s = the game is over: close the rest (the game's own restart at the start takes a moment, so not at once)
  $p1 = Find-PlayerProcess $dirs[0]
  if (-not $p1) { $gone++ } else { $gone = 0; if ($p1.MainWindowHandle -ne [IntPtr]::Zero) { $handles[0] = $p1.MainWindowHandle } }
  if ($gone -ge 15) { break }
  $loops++
  # the windows of the other players, looked up again now and then (cheap enough every second)
  if ($loops % 5 -eq 1) {
    $ourPids = @(); if ($p1) { $ourPids += [uint32]$p1.Id }
    for ($i = 1; $i -lt $Players; $i++) { $p = Find-PlayerProcess $dirs[$i]; if ($p) { $ourPids += [uint32]$p.Id; if ($p.MainWindowHandle -ne [IntPtr]::Zero) { $handles[$i] = $p.MainWindowHandle } } }
    if (@(Get-CoopProcesses).Count -eq 0) { break }
  }
  # TILES: put a window back on its tile when it was moved or resized
  if (-not $Frame) {
    for ($i = 0; $i -lt $Players; $i++) {
      $h = $handles[$i]; if ($h -eq [IntPtr]::Zero -or -not [HC]::IsWindow($h) -or [HC]::IsIconic($h)) { continue }
      $r = New-Object HC+RECT; [void][HC]::GetWindowRect($h, [ref]$r); $t = $tiles[$i]
      if ([math]::Abs($r.L - $t[0]) -gt 2 -or [math]::Abs($r.T - $t[1]) -gt 2 -or [math]::Abs(($r.R - $r.L) - $t[2]) -gt 2 -or [math]::Abs(($r.B - $r.T) - $t[3]) -gt 2) {
        [void][HC]::SetWindowPos($h, [IntPtr]$(if ($topmost) { -1 } else { 0 }), $t[0], $t[1], $t[2], $t[3], 0x0050)       # SWP_NOACTIVATE | SWP_SHOWWINDOW
      }
    }
  }
  # FOCUS LOCK, window by window: a window of players 2-4 is switched off for the mouse and keyboard as soon as IT is in the game (the others may still be in their menus, which
  # need the mouse). Window 1 is never switched off.
  if ($loops % 3 -eq 0) { Update-GameState }
  $changed = $false
  for ($i = 1; $i -lt $Players; $i++) {
    $want = $lockWanted -and (($starts[$i] - $ends[$i]) -gt 0) -and ($handles[$i] -ne [IntPtr]::Zero)
    if ($want -ne $lockedWin[$i] -and $handles[$i] -ne [IntPtr]::Zero -and [HC]::IsWindow($handles[$i])) {
      [void][HC]::EnableWindow($handles[$i], -not $want); $lockedWin[$i] = $want; $changed = $true
    }
  }
  $anyLocked = @($lockedWin | Where-Object { $_ }).Count -gt 0
  if ($changed -and $anyLocked) { [void](Give-Focus $handles[0]) }                    # a window was just locked: the keyboard and mouse go to window 1
  if ($anyLocked) {
    # Nothing has the focus (a click on a switched-off window leaves no foreground window) or a window of ours that is switched off: window 1 gets it.
    # A window of ours that is still in its menus keeps it (that is where you are clicking), and a foreign program having the focus is left alone.
    $fg = [HC]::GetForegroundWindow()
    if ($fg -eq [IntPtr]::Zero) { [void](Give-Focus $handles[0]) }
  }
  if ($loops % 10 -eq 0) {
    try { [IO.File]::WriteAllText($statusFile, ("{0}  lockWanted={1} inGame={2} locked={3}" -f (Get-Date -Format 'HH:mm:ss'), $lockWanted, ((0..($Players - 1) | ForEach-Object { ($starts[$_] - $ends[$_]) -gt 0 }) -join ','), (($lockedWin | ForEach-Object { [bool]$_ }) -join ','))) } catch {}
  }
  for ($w = 0; $w -lt 8; $w++) {
    Start-Sleep -Milliseconds 25
    $d = ([HC]::GetAsyncKeyState(0x91) -band 0x8000) -ne 0
    if ($d -and -not $scrollWasDown) { $lockWanted = -not $lockWanted; Beep-Safe $(if ($lockWanted) { 880 } else { 440 }); $scrollWasDown = $true; $lastToggle = $loops }
    if (-not $d) { $scrollWasDown = $false }
  }
}
# leaving: give the windows back their input (they are closed next anyway)
for ($i = 1; $i -lt $Players; $i++) { if ($handles[$i] -ne [IntPtr]::Zero -and [HC]::IsWindow($handles[$i])) { [void][HC]::EnableWindow($handles[$i], $true) } }
foreach ($p in @(Get-CoopProcesses)) { try { Stop-Process -Id $p.ProcessId -Force } catch {} }
