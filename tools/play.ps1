[CmdletBinding()]
param(
  [ValidateSet('solo', 'host', 'join', 'smoke', 'shots', 'views', 'viewshot', 'demo', 'fidelity', 'coop-smoke', 'audit', 'dogfight')][string]$Mode = 'solo',
  # -Mode dogfight only (US-T88): a heavy fighter's helm instead of a light fighter's.
  [switch]$Heavy,
  [string]$CaptureDir = '',
  [string]$Address = '127.0.0.1',
  # SpaceGod.Unreal.Cpp is the C++ game only (the C# track lives on in SpaceGod.Unreal.CSharp).
  [ValidateSet('Cpp')][string]$Track = 'Cpp',
  [string]$EngineVersion = '5.8',
  # -Mode coop-smoke only (US-T64): run a packaged game's exe (tools/package.ps1's folder, e.g. Builds/Cpp/Windows, Development or
  # Shipping) instead of the editor binaries.
  [string]$PackageDir = '',
  # -Mode audit only (US-T70): also run this copy's own facade probes (text.*, viewer.*: US-T52, US-T53), which the C#
  # copies have no counterpart of; without it the audit is the 85 probes every copy runs, row for row.
  [switch]$AuditFacade,
  # -Mode coop-smoke only (US-T72, docs/CAPTURE.md section 7): the host also runs with "-capture video" (in a 960x540
  # window, not headless: MindAttic.Media.Capture records the game's window), so the smoke's join, resync, trade, hail, party
  # trip and load raise their capture events; the script lists the [capture] event lines the host wrote.
  [switch]$CaptureHost,
  # -Mode coop-smoke only (US-T1132): which script the two instances play: 'main' (the US-T43 run and its holds) or 'seats'
  # (Coop/CoopSeatsSmoke.cpp: who holds which machine seat, 'seats: PASS <n>' and 'seats: summary k/n' on host and client).
  [ValidateSet('main', 'seats')][string]$CoopScript = 'main',
  # -Mode coop-smoke -CoopScript seats only (US-T1134): both instances play in this scale ('gameplay' or 'realistic'; each
  # logs 'seats: scale <it>'); empty: the scale the game starts in.
  [ValidateSet('gameplay', 'realistic')][string]$CoopScale = '',
  # US-T163: headless capture. -Offscreen runs -Mode solo or dogfight with -RenderOffScreen (the GPU renders, no window
  # opens on anyone's screen, no sound plays) under "-capture $Capture"; MindAttic.Media.Capture records the game's own frames
  # (read back from the GPU into the capture host, README.md "Recording") into the usual session folder. -Seconds stops the
  # game after that long (the host then exports the session); -ExecCmds runs a scenario (e.g. "sg.Tour auto");
  # -CaptureStats logs the game's frame rate and the frame feed's cost every 5 s ([MindAttic.Media.Capture] feed: ...).
  # US-T233, US-T234: this goes through the shared headless launcher, ..\Unreal.Shared\tools\Start-Headless.ps1, so it
  # is the MindAtticShared plugin's --headless run: an ordinary session on scripted input past the main menu, which logs
  # MINDATTIC_HEADLESS_READY SpaceGod once up. A test or CI script can call that launcher itself
  # (-Project Cpp/SpaceGod.uproject -Map /Engine/Maps/Entry -Wait), or set MINDATTIC_HEADLESS=1.
  [switch]$Offscreen,
  # US-T991: no capture unless asked (-Capture 'video hq', or -FixedStep); everyday capture is MindAttic.Media.Capture's
  # tray, which records registered apps when they start.
  [string]$Capture = '',
  [int]$Seconds = 0,
  [string]$ExecCmds = '',
  [int]$ResX = 1600,
  [int]$ResY = 900,
  [switch]$CaptureStats,
  # US-T944: -Offscreen only. The game steps exactly 1/60 s per rendered frame (-capture-fixed=60, CaptureFixedStep.cpp)
  # and never runs faster than real time, so the frame feed takes every frame; -Capture defaults to lossless 'video'
  # instead of 'video hq'. The game runs as slow as it renders: end the run with the scenario (e.g. "sg.Tour auto quit"),
  # not -Seconds, which counts real seconds. docs/CAPTURE.md "The 1920x1080 tour video".
  [switch]$FixedStep
)

<#
.SYNOPSIS
Run SpaceGod (the C++ game, Cpp/) in game mode from the editor binaries: solo, as the co-op host, or joining a host.
-Mode smoke runs headless (-nullrhi): the UI tour (every screen, clicking the real buttons) and the app loop with a
scripted keyboard and mouse (warp key, camera move, selection, save/load round trip), logged under LogSpaceGod, then
quits; the log is Cpp/Saved/Logs/<project>.log.
-Mode views / viewshot / shots: images are named cpp-*.png.

.EXAMPLE
  ./tools/play.ps1                          # solo, windowed
  ./tools/play.ps1 -Mode host               # listen server on port 7777
  ./tools/play.ps1 -Mode join -Address 192.168.1.20
  ./tools/play.ps1 -Mode smoke              # headless smoke (US-T38)
  ./tools/play.ps1 -Mode shots              # docs/images/cpp-ui-*.png
  ./tools/play.ps1 -Mode demo               # the -demo scene tour (US-T58)
  ./tools/play.ps1 -Mode dogfight [-Heavy]  # the dogfight demo: a fighter's helm against four pirates (US-T88)
  ./tools/play.ps1 -Mode coop-smoke         # headless: a host and a client on localhost, their digests compared (US-T44)
  ./tools/play.ps1 -Mode coop-smoke -PackageDir Builds/Cpp/Windows # the same from a package, Shipping too (US-T64)
  ./tools/play.ps1 -Mode coop-smoke -CoopScript seats # the seats scenario: one holder per seat (US-T1132)
  ./tools/play.ps1 -Mode coop-smoke -CoopScript seats -CoopScale realistic # the same in realistic scale (US-T1134)
  ./tools/play.ps1 -Mode audit              # headless: the smoke, then a probe per binding, PASS/FAIL each (US-T48)
  ./tools/play.ps1 -Mode dogfight -Offscreen -Seconds 30          # no window: a 30 s video of the dogfight demo (US-T163)
  ./tools/play.ps1 -Offscreen -ExecCmds "sg.Tour auto quit"       # no window: the showcase tour, recorded
  ./tools/play.ps1 -Offscreen -FixedStep -ResX 1920 -ResY 1080 -ExecCmds "sg.Tour auto quit" # lossless 1080p60 tour (US-T944)
  ./tools/play.ps1 -Offscreen                                     # no window: an ordinary --headless session (the shared
                                                                   # Start-Headless.ps1), ready for a test/CI harness (US-T234)
#>

$ErrorActionPreference = 'Stop'
. "$PSScriptRoot/engine.ps1"
$repo = Split-Path -Parent $PSScriptRoot
$project = Get-ChildItem -LiteralPath (Join-Path $repo $Track) -Filter '*.uproject' | Select-Object -First 1
if (-not $project) { throw "No .uproject in $Track/." }
$engine = Find-UnrealEngine $EngineVersion
# Images are named after the track (cpp-ui-hud.png, csharp-ui-hud.png) so the two can be compared side by side.
$prefix = $Track.ToLowerInvariant()

if ($Offscreen) {
  # US-T163: the game with no window, recorded from its own frames. The same as typing
  #   UnrealEditor.exe Cpp/SpaceGod.uproject /Engine/Maps/Entry -game -RenderOffScreen -ResX=1600 -ResY=900 -nosound
  #     -capture video hq [-dogfight] [-ExecCmds="sg.Tour auto quit"]
  # Under -RenderOffScreen Unreal opens no window, so the game feeds the capture host its read-back frames instead of
  # the host recording a window (the MindAttic.Media.Capture.Unreal plugin's frame feed). -nullrhi would render nothing
  # at all.
  if ($Mode -notin 'solo', 'dogfight') { throw '-Offscreen runs -Mode solo or dogfight (-ExecCmds for a scenario, e.g. "sg.Tour auto quit").' }
  # US-T234: launched through the shared headless launcher (Unreal.Shared/tools/Start-Headless.ps1, cloned next to this
  # repo), which runs UnrealEditor.exe <project> /Engine/Maps/Entry -game -Multiprocess --headless -RenderOffScreen
  # -unattended -nosplash -nosound -abslog=<log>; --headless is the MindAtticShared plugin's switch, and the game's own
  # opt-ins (scripted input, straight past the main menu: Bootstrap.cpp, GameLaunch.cpp) key off it. The game logs
  # MINDATTIC_HEADLESS_READY SpaceGod once it is up. Everything below is passed to the game unchanged.
  $launcher = Join-Path $repo '..\Unreal.Shared\tools\Start-Headless.ps1'
  if (-not (Test-Path -LiteralPath $launcher)) { throw "-Offscreen needs Unreal.Shared cloned next to this repo ($launcher)." }
  $gameArgs = @("-ResX=$ResX", "-ResY=$ResY", '-log')
  if ($FixedStep) {
    if (-not $PSBoundParameters.ContainsKey('Capture')) { $Capture = 'video' }
    $gameArgs += '-capture-fixed=60'
  }
  # -Capture '' -CaptureStats: the same run with no capture at all, for the frame rate to compare against.
  if ($Capture) { $gameArgs += @('-capture') + @($Capture -split '\s+' | Where-Object { $_ }) }
  if ($Mode -eq 'dogfight') { $gameArgs += $(if ($Heavy) { '-dogfight-heavy' } else { '-dogfight' }) }
  if ($ExecCmds) { $gameArgs += "-ExecCmds=$ExecCmds" } # the launcher quotes a value with spaces
  if ($CaptureStats) { $gameArgs += '-CaptureStats' }
  # A log of this run's own (other runs may share Saved/Logs/SpaceGod.log).
  $logs = Join-Path $project.DirectoryName 'Saved\Logs'
  New-Item -ItemType Directory -Force -Path $logs | Out-Null
  $log = Join-Path $logs ("Offscreen-{0}-{1}.log" -f (Get-Date).ToString('yyyyMMdd-HHmmss'), $PID)
  "offscreen capture: log $log"
  $t0 = Get-Date
  # -PassThru by name: the game's own -flags never reach PowerShell's parameter binding (-log would bind -LogPath).
  $p = (& $launcher -Project $project.FullName -EngineRoot $engine -Map '/Engine/Maps/Entry' -LogPath $log -PassThru $gameArgs).Process
  try {
    if ($Seconds -gt 0) {
      # From the moment the capture host answers (the editor binaries take a while to load), so the video is that long.
      $deadline = (Get-Date).AddMinutes(10)
      while (-not $p.HasExited -and (Get-Date) -lt $deadline -and
        -not ((Test-Path -LiteralPath $log) -and (Select-String -LiteralPath $log -Pattern 'Frame feed reading back|Capture disabled|capture is off|baseline:' -Quiet))) { Start-Sleep -Milliseconds 500 }
      if (-not $p.WaitForExit($Seconds * 1000)) { Stop-Process -Id $p.Id -Force } # the host sees the game end and exports
    }
    else { $p.WaitForExit() }
  }
  finally { if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue } }
  if (Test-Path -LiteralPath $log) { Select-String -LiteralPath $log -Pattern '\[MindAttic\.Media\.Capture\]' | ForEach-Object { $_.Line -replace '^\[[^\]]*\]\[\s*\d+\]', '' } }
  # The host (and the detached "capture finalize" it hands the tape to) exports after the game ends.
  $deadline = (Get-Date).AddMinutes(5)
  while ((Get-Date) -lt $deadline -and (Get-Process -Name capture -ErrorAction SilentlyContinue | Where-Object { $_.StartTime -ge $t0 })) { Start-Sleep -Seconds 1 }
  # US-T697: the root moved to R:\MindAttic\Media\Capture; the old R:\MindAttic\Capture is still looked in for one release.
  $roots = @('R:\MindAttic\Media\Capture\SpaceGod', 'R:\MindAttic\Capture\SpaceGod', (Join-Path ([Environment]::GetFolderPath('MyVideos')) 'MindAttic\Capture\SpaceGod'))
  $session = Get-ChildItem -LiteralPath $roots -Directory -ErrorAction SilentlyContinue | Where-Object LastWriteTime -ge $t0 |
    Sort-Object LastWriteTime | Select-Object -Last 1
  if ($session) {
    "offscreen capture: session $($session.FullName)"
    Get-ChildItem -LiteralPath $session.FullName -Recurse -File | Where-Object Extension -in '.mp4', '.mkv', '.png', '.jpg', '.webm' | ForEach-Object FullName
  }
  else { Write-Warning "offscreen capture: no session folder written (see $log)" }
  exit 0
}

if ($Mode -eq 'shots') {
  # -Mode shots: a window and the UI's screenshot tour (main menu, HUD, Help, galaxy map, market + cargo, pause menu),
  # each saved as docs/images/<track>-ui-*.png; the game quits when done.
  # US-T45: deterministic, so the two tracks' shots can be diffed (tools/imgdiff.py): both start the game at the same
  # fixed moment with a seeded UnityEngine.Random, and every frame is 1/60 s of game time (-UseFixedTimeStep -FPS=60),
  # however long it took to draw.
  $editor = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor.exe'
  $images = Join-Path $repo 'docs\images'
  $p = Start-Process -FilePath $editor -PassThru -Wait -ArgumentList @("`"$($project.FullName)`"", '/Engine/Maps/Entry', '-game',
    '-windowed', '-ResX=1600', '-ResY=900', '-nosound', '-unattended', '-log', '-UseFixedTimeStep', '-FPS=60', '-SpaceGodUiShots', "`"-capturedir=$images`"")
  Get-ChildItem -LiteralPath $images -Filter "$prefix-ui-*.png" -ErrorAction SilentlyContinue | ForEach-Object FullName
  exit $p.ExitCode
}

if ($Mode -eq 'fidelity') {
  # -Mode fidelity (CSharp, US-T40): a window and FidelityShots (asteroid belt, Kenney craft, model viewer, spawn-grid
  # thumbnails), each saved as docs/images/csharp-fidelity-*.png (or -CaptureDir), frame times logged; then quits.
  # -Track Cpp (US-T53): the model viewer's shot, docs/images/cpp-fidelity-model-viewer.png (Smoke/SpaceGodSmoke.cpp).
  $editor = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor.exe'
  if (-not $CaptureDir) { $CaptureDir = Join-Path $repo 'docs\images' }
  $p = Start-Process -FilePath $editor -PassThru -Wait -ArgumentList @("`"$($project.FullName)`"", '/Engine/Maps/Entry', '-game',
    '-windowed', '-ResX=1600', '-ResY=900', '-nosound', '-unattended', '-log', '-SpaceGodFidelityShots', "`"-capturedir=$CaptureDir`"")
  Get-ChildItem -LiteralPath $CaptureDir -Filter "$prefix-fidelity-*.png" -ErrorAction SilentlyContinue | ForEach-Object FullName
  exit $p.ExitCode
}

if ($Mode -eq 'demo') {
  # -Mode demo (either track: US-T40 C#, US-T58 C++): Unity.SpaceGod's -demo SceneTour (CaptureRunner) end to end in a
  # window, -capturedir saving every stop as <Track>/Saved/Screenshots/Tour/<stop>.png (or -CaptureDir); the game quits
  # when the tour ends. No -capture: that would start the MindAttic.Media.Capture plugin's host as well.
  $editor = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor.exe'
  if (-not $CaptureDir) { $CaptureDir = Join-Path $project.DirectoryName 'Saved\Screenshots\Tour' }
  $t0 = Get-Date
  $p = Start-Process -FilePath $editor -PassThru -Wait -ArgumentList @("`"$($project.FullName)`"", '/Engine/Maps/Entry', '-game',
    '-windowed', '-ResX=1600', '-ResY=900', '-nosound', '-unattended', '-log', '-demo', "`"-capturedir=$CaptureDir`"")
  $shots = @(Get-ChildItem -LiteralPath $CaptureDir -Filter '*.png' -ErrorAction SilentlyContinue | Where-Object LastWriteTime -ge $t0)
  $shots | ForEach-Object FullName
  "demo ($Track): $($shots.Count) tour stops captured"
  exit $p.ExitCode
}

if ($Mode -eq 'views' -or $Mode -eq 'viewshot') {
  # US-T27: the ported views without the app (ASpaceGameMode.RunViews / ViewsSmoke): Sol's bodies, sky, starfield,
  # interstellar stars, every ship's model, an orbit line; one frame headless (-Mode views) or a window that saves a
  # screenshot (-Mode viewshot).
  if ($Mode -eq 'views') {
    $cmd = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    & $cmd $project.FullName '/Engine/Maps/Entry' -game -nullrhi -nosound -unattended -nosplash -stdout -FullStdOutLogOutput -SpaceGodViews |
      Select-String -Pattern 'LogSpaceGod|Error:|Fatal' | ForEach-Object Line
    exit $LASTEXITCODE
  }
  $editor = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor.exe'
  $shot = Join-Path $repo "docs\images\$prefix-views-sol.png"
  $p = Start-Process -FilePath $editor -PassThru -Wait -ArgumentList @("`"$($project.FullName)`"", '/Engine/Maps/Entry', '-game',
    '-windowed', '-ResX=1600', '-ResY=900', '-nosound', '-unattended', '-log', "`"-SpaceGodShot=$shot`"")
  if (Test-Path -LiteralPath $shot) { $shot }
  exit $p.ExitCode
}

# US-T39 co-op: the host's save goes to each client that joins (a few MB) over reliable RPCs; at Unreal's default rates
# (about 100 KB/s a client) that takes a minute, so the host and its clients raise them (no Config/*.ini change).
$coopNet = '-ini:Engine:[/Script/Engine.Player]:ConfiguredInternetSpeed=100000000,[/Script/Engine.Player]:ConfiguredLanSpeed=100000000,' +
  '[/Script/OnlineSubsystemUtils.IpNetDriver]:MaxClientRate=100000000,[/Script/OnlineSubsystemUtils.IpNetDriver]:MaxInternetClientRate=100000000'

if ($Mode -eq 'coop-smoke') {
  # -Mode coop-smoke (either track: US-T39 C#, US-T44 C++): two headless instances on localhost, a listen server (-SpaceGodCoopSmoke=host) and a
  # client (-SpaceGodCoopSmoke=client). The client joins and loads the host's save, presses '.' (warp) and '3' (select),
  # takes a station's seat through the picker, keeps it through a deliberate resync, flies a freighter's helm, trades at
  # Earth, takes a fighter's cockpit in a fight and uses its keys, takes the party to another star and has the host load
  # its quicksave (US-T43 on the C# track, US-T44 on the C++ track's), and says bye; both log a digest of the shared state every
  # 60 frames and this script compares them. Logs: <Track>/Saved/Logs/CoopSmokeHost-<run>.log and CoopSmokeClient-<run>.log.
  # US-T47: each run has its own log names and a free UDP port of its own, and every instance it started is stopped on any
  # way out (try/finally), so a host left over from an earlier run can neither be joined nor hold the logs.
  # US-T64: -PackageDir runs a package's own game exe (not its launcher, which returns at once) with no project argument.
  # A Shipping build logs nothing, so each instance also writes its co-op lines to a file of their own
  # (-SpaceGodCoopLog=CoopSmoke<Host|Client>-<run>.coop.log; the C# track's since US-T67) and the checks read those. A Shipping
  # build also ignores -ini: overrides; both tracks' net rates are in <Track>/Config/DefaultEngine.ini.
  $cmd = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
  $projectArg = @("`"$($project.FullName)`"")
  $logs = Join-Path $project.DirectoryName 'Saved\Logs'
  if ($PackageDir) {
    $package = (Resolve-Path -LiteralPath $PackageDir).Path
    $cmd = Get-ChildItem -LiteralPath (Join-Path $package "$($project.BaseName)\Binaries\Win64") -Filter "$($project.BaseName)*.exe" -ErrorAction SilentlyContinue |
      Where-Object Name -match "^$([regex]::Escape($project.BaseName))(-Win64-(Shipping|Test|DebugGame))?\.exe$" | Select-Object -First 1 -ExpandProperty FullName
    if (-not $cmd) { throw "No $($project.BaseName) game exe under $package." }
    $projectArg = @()
    $logs = Join-Path $package "$($project.BaseName)\Saved\Logs"
    "co-op smoke: package $cmd"
  }
  New-Item -ItemType Directory -Force -Path $logs | Out-Null
  $run = (Get-Date).ToString('yyyyMMdd-HHmmss') + '-' + $PID
  $hostLog = Join-Path $logs "CoopSmokeHost-$run.log"
  $clientLog = Join-Path $logs "CoopSmokeClient-$run.log"
  $hostCoopLog = Join-Path $logs "CoopSmokeHost-$run.coop.log"
  $clientCoopLog = Join-Path $logs "CoopSmokeClient-$run.coop.log"
  # A free UDP port (Unreal's IpNetDriver): one no socket holds now, from a range away from the default 7777.
  $port = $null
  foreach ($candidate in (Get-Random -InputObject (17800..18799) -Count 50)) {
    try { $u = New-Object System.Net.Sockets.UdpClient($candidate); $u.Close(); $port = $candidate; break } catch { }
  }
  if (-not $port) { throw 'co-op smoke: no free UDP port in 17800..18799' }
  "co-op smoke: run $run on port $port; logs $hostLog, $clientLog"
  $hostP = $null; $clientP = $null
  $result = 1
  try {
  $common = @('-game', '-nullrhi', '-nosound', '-unattended', '-nosplash', $coopNet)
  # US-T46: SPACEGOD_RACE_DIR set, each instance's frames and net totals go to <dir>/<track>-coop-<host|client>-<run>.json
  # (the shared sampler's -SpaceGodRaceAuto; docs/RACE.md).
  $race = @{ host = @(); client = @() }
  if ($env:SPACEGOD_RACE_DIR) {
    foreach ($side in 'host', 'client') { $race[$side] = @("`"-SpaceGodRaceAuto=$(Join-Path $env:SPACEGOD_RACE_DIR "$prefix-coop-$side-$run.json")`"") }
  }
  # US-T64: a package is told to host and join with -CoopHost / -CoopJoin=<address> (a Shipping game ignores the map URL).
  $hostUrl = if ($PackageDir) { @('-CoopHost') } else { @('/Engine/Maps/Entry?listen') }
  $clientUrl = if ($PackageDir) { @("-CoopJoin=127.0.0.1:$port") } else { @("127.0.0.1:$port") }
  $hostCommon = $common
  $captureStart = Get-Date
  if ($CaptureHost) { $hostCommon = @($common | Where-Object { $_ -ne '-nullrhi' }) + @('-windowed', '-ResX=960', '-ResY=540', '-capture', 'video') }
  $script = @(if ($CoopScript -ne 'main') { "-CoopSmokeScript=$CoopScript" }) + @(if ($CoopScale) { "-CoopSmokeScale=$CoopScale" })
  $hostArgs = $projectArg + $hostUrl + $hostCommon + $race.host + $script + @("-port=$port", '-SpaceGodCoopSmoke=host', "`"-abslog=$hostLog`"",
    "`"-SpaceGodCoopLog=$hostCoopLog`"")
  # Not -WindowStyle (ShellExecute): CreateProcess, so the instances inherit the PATH with the private .NET SDK on it.
  $hostP = Start-Process -FilePath $cmd -PassThru -NoNewWindow -ArgumentList $hostArgs -RedirectStandardOutput "$hostLog.out"
  # The client starts once the host's app is up (two UnrealSharp startups at once contend for the managed build).
  $deadline = (Get-Date).AddMinutes(4)
  function HostUp { foreach ($l in @($hostLog, $hostCoopLog)) { if ((Test-Path -LiteralPath $l) -and (Select-String -LiteralPath $l -Pattern 'UnitySpaceApp up in|host app up' -Quiet)) { return $true } }; $false }
  while (-not (HostUp)) {
    if ($hostP.HasExited -or (Get-Date) -gt $deadline) {
      throw "The co-op host did not come up (see $hostLog)."
    }
    Start-Sleep -Seconds 2
  }
  $clientArgs = $projectArg + $clientUrl + $common + $race.client + $script + @('-SpaceGodCoopSmoke=client', "`"-abslog=$clientLog`"",
    "`"-SpaceGodCoopLog=$clientCoopLog`"")
  $clientP = Start-Process -FilePath $cmd -PassThru -NoNewWindow -ArgumentList $clientArgs -RedirectStandardOutput "$clientLog.out"
  $deadline = (Get-Date).AddMinutes(11)
  while (-not ($hostP.HasExited -and $clientP.HasExited)) {
    if ((Get-Date) -gt $deadline) {
      foreach ($p in @($hostP, $clientP)) { if (-not $p.HasExited) { Stop-Process -Id $p.Id -Force } }
      Write-Warning 'co-op smoke: timed out; both instances stopped'
      break
    }
    Start-Sleep -Seconds 2
  }
  # A package's lines are read from its co-op logs (a Shipping build writes no other; either track's, US-T67 for C#).
  if ($PackageDir) {
    if (Test-Path -LiteralPath $hostCoopLog) { $hostLog = $hostCoopLog }
    if (Test-Path -LiteralPath $clientCoopLog) { $clientLog = $clientCoopLog }
  }
  $digests = @{ host = @{}; client = @{} }
  foreach ($side in @(@{ Name = 'host'; Log = $hostLog }, @{ Name = 'client'; Log = $clientLog })) {
    if (-not (Test-Path -LiteralPath $side.Log)) { Write-Warning "no $($side.Name) log"; continue }
    foreach ($line in (Get-Content -LiteralPath $side.Log | Where-Object { $_ -match 'SpaceGodCoop:|Error:|Fatal' })) {
      "[$($side.Name)] " + ($line -replace '^\[[^\]]*\]\[\s*\d+\]', '')
      if ($line -match 'digest frame (\d+) = ([0-9A-F]{16}) \(') { $digests[$side.Name][[long]$Matches[1]] = $Matches[2] }
    }
  }
  $frames = @($digests.client.Keys | Where-Object { $digests.host.ContainsKey($_) } | Sort-Object)
  $same = @($frames | Where-Object { $digests.host[$_] -eq $digests.client[$_] })
  $range = if ($frames.Count -gt 0) { " (frames $($frames[0])..$($frames[-1]))" } else { '' }
  "co-op smoke: $($frames.Count) frames with both digests, $($same.Count) identical$range"
  $differ = @($frames | Where-Object { $digests.host[$_] -ne $digests.client[$_] })
  # US-T43 (both tracks; the C++ track's since US-T44): every digest must match (nothing writes the Core outside the frames any more), and the only
  # syncs are the deliberate ones: the join, the client's asked-for resync (its seat kept through it on both peers) and
  # the host's load.
  $hostText = if (Test-Path -LiteralPath $hostLog) { Get-Content -LiteralPath $hostLog -Raw } else { '' }
  $clientText = if (Test-Path -LiteralPath $clientLog) { Get-Content -LiteralPath $clientLog -Raw } else { '' }
  $syncs = @([regex]::Matches($hostText, 'sync #(\d+) at frame (\d+) \(([^)]*)\)') | ForEach-Object { "#$($_.Groups[1].Value) at $($_.Groups[2].Value): $($_.Groups[3].Value)" })
  function Both([string]$pattern) { ($hostText -match $pattern) -and ($clientText -match $pattern) }
  # The client's own clock catching up to the host's (CoopSmoke.cpp's warp line and its done line), and how far behind
  # the host's frames the client's backlog ever got: CoopPeer::MaxBacklog (900) is where the client would ask for a
  # resync, so staying under it here means its clock shared the host's without ever falling that far behind.
  $warpShared = [regex]::Match($clientText, "smoke: client's warp (\S.*?) -> (\S.*?) \(the host's clock\) at frame (\d+)")
  $clockDone = [regex]::Match($clientText, '(\d+) clock corrections, at most (\d+) frames behind the host')
  $maxBacklog = 900
  $mostBehind = if ($clockDone.Success) { [int]$clockDone.Groups[2].Value } else { -1 }
  "co-op smoke: clock shared: $(if ($clockDone.Success) { $clockDone.Groups[1].Value } else { '?' }) corrections, at most $mostBehind frames behind the host"
  $checks = if ($CoopScript -eq 'seats') {
    # US-T1132: the seats script (Coop/CoopSeatsSmoke.cpp): each step's verdict on both peers, the contested take refused on both.
    [ordered]@{
      'every digest identical'                       = $frames.Count -ge 3 -and $differ.Count -eq 0
      'no DESYNC'                                    = -not ($hostText -cmatch 'DESYNC at')
      'seats 1: one holder (both peers)'             = Both 'seats: PASS 1: '
      'seats 1: the other''s take refused (both peers)' = Both 'take refused: .* is held by '
      'seats: every step passed (both peers)'        = Both 'seats: summary (\d+)/\1\b'
      'seats: no step failed'                        = -not (($hostText + $clientText) -match 'seats: FAIL ')
      'seats: both peers in the asked-for scale'     = -not $CoopScale -or (($hostText -match "seats: scale $CoopScale on the host") -and ($clientText -match "seats: scale $CoopScale on the client"))
    }
  } else { [ordered]@{
    'every digest identical'                    = $frames.Count -ge 10 -and $differ.Count -eq 0
    'no DESYNC'                                 = -not ($hostText -cmatch 'DESYNC at')
    'syncs only the join, the asked-for one and the load' = $syncs.Count -eq 3 -and $syncs[0] -match 'joined' -and $syncs[1] -match 'deliberate resync' -and $syncs[2] -match 'loaded a save'
    'seat kept through the resync (both peers)' = Both 'keeps seat \d+ \(.*\) through the sync'
    'helm taken in the frames (both peers)'     = Both 'takes the helm of .*Sandbox Freighter'
    'helm flown on the client''s input'         = ($clientText -match '(\d+) helm inputs sent') -and [int]([regex]::Match($clientText, '(\d+) helm inputs sent').Groups[1].Value) -gt 100
    'trade carried out (both peers)'            = Both "action 'buy "
    'cockpit keys carried out (both peers)'     = Both "cockpit key 'n 7'"
    'party trip (both peers), arrival'          = (Both "action 'travel ") -and ($clientText -match 'arrived in .* with the host''s frame')
    'client load asked of the host'             = $hostText -match "asked: load quick"
    'client shares the host''s clock (warp caught up, backlog under the resync threshold)' = $warpShared.Success -and $clockDone.Success -and $mostBehind -ge 0 -and $mostBehind -lt $maxBacklog
    # US-T47: the galaxy map's screens and the hail, from the client, carried out on both peers.
    'speaker picked in the frames (both peers)' = Both "action 'speak "
    'strategy orders (both peers)'              = (Both "action 'production ") -and (Both "action 'objective ")
    'hail (both peers)'                         = (Both "action 'hail ") -and (Both 'hail: The ')
    'diplomacy action (both peers)'             = Both "action 'gift "
    'statecraft carried out on the client'      = $clientText -match 'smoke: statecraft .*carried out: True'
    # US-T423: the hold rewind in co-op: one player alone holding does nothing; every player holding plays it on both peers,
    # at the same frames, and both play on from the same resume point (the same fight digest).
    'hold rewind: one player alone does not rewind' = $clientText -match 'smoke: client held Shift\+R alone for 90 frames .*the rewind played on 0 of them'
    'hold rewind: every player holding plays it (both peers)' = (Both 'hold rewind: every player holds Shift\+R at frame \d+') -and (Both 'hold rewind: plays the past back from frame \d+')
    'hold rewind: same press and resume on both peers' = (& {
      $hp = [regex]::Matches($hostText, 'hold rewind: (every player holds.*?frame \d+|played on [^\r\n]*)') | ForEach-Object { $_.Groups[1].Value }
      $cp = [regex]::Matches($clientText, 'hold rewind: (every player holds.*?frame \d+|played on [^\r\n]*)') | ForEach-Object { $_.Groups[1].Value }
      $hp.Count -ge 2 -and ($hp -join '|') -eq ($cp -join '|') })
    # US-T424: a fight born in the window (off Neptune, in the frames) held back past its start by every player: every
    # peer takes it back and plays on from before it, at the same frame (the check above compares every resume line).
    'hold rewind: a fight born in the window taken back (both peers)' = (Both 'hold rewind smoke: born ') -and
      (Both 'hold rewind: played on from [\d.]+ s back[^\r\n]*: before [^\r\n]* began') -and
      ($clientText -match 'smoke: after the birth hold the war holds the born fights: False')
    # US-T1117: three fights: the second born while the first hold's fight is kept, one hold back past both starts takes
    # both back, newest first, on every peer, and watches the first again (still in the war).
    'hold rewind: three fights, both newborns taken back, the first watched again (both peers)' =
      (Both 'hold rewind: played on from [\d.]+ s back[^\r\n]*: before [^:\r\n]+ began \([^)]+ watched again\): before [^:\r\n]+ began \([^)]+ watched again\)') -and
      ($clientText -match 'smoke: after the birth hold the war holds the born fights: False \([^)]*\), the first fight: True')
    # US-T1145: the seated hold (US-T1116, the third hold): both peers play on at the same frame with the same fight digest and
    # the same seats, the client is back in a cockpit after it, and no desync follows it.
    'seated hold: played on at the same frame, fight digest and seats (both peers)' = (& {
      $hp = @([regex]::Matches($hostText, 'hold rewind: played on [^\r\n]*') | ForEach-Object { $_.Value })
      $cp = @([regex]::Matches($clientText, 'hold rewind: played on [^\r\n]*') | ForEach-Object { $_.Value })
      $hp.Count -ge 3 -and $cp.Count -eq $hp.Count -and $hp[-1] -eq $cp[-1] -and $hp[-1] -match 'at frame \d+; fight digest [0-9A-F]+; seats ' })
    'seated hold: client back in a cockpit after it' = $clientText -match 'smoke: seated hold: the client plays on with [^\r\n]*\(a cockpit\)'
    'seated hold: no desync after it' = (& {
      $last = [regex]::Matches($hostText, 'hold rewind: played on [^\r\n]* at frame (\d+);')
      if ($last.Count -lt 3) { return $false }
      $at = [long]$last[$last.Count - 1].Groups[1].Value
      $after = @($frames | Where-Object { $_ -gt $at })
      $after.Count -ge 1 -and @($after | Where-Object { $digests.host[$_] -ne $digests.client[$_] }).Count -eq 0 -and
        -not ($hostText.Substring($last[$last.Count - 1].Index) -cmatch 'DESYNC at') })
    # US-T1139: the shared Fly-this fight: host and client each in a fighter of their own (the same seats line on both), in
    # different scales, the fight ended in the frames and settled alike (the same fight, career and debriefing lines on
    # both), the board opened on the debriefing on both, and the client back at command once it closed it.
    'fly this: two distinct fighter seats (both peers)' = (& {
      $h = [regex]::Match($hostText, 'smoke: fly this seats: host [^\r\n]*; different fighters: True')
      $c = [regex]::Match($clientText, 'smoke: fly this seats: host [^\r\n]*; different fighters: True')
      $h.Success -and $c.Success -and $h.Value -eq $c.Value })
    'fly this: the peers fly it in different scales' = (& {
      $h = [regex]::Match($hostText, 'smoke: fly this \(host\): flies in (\w+) scale')
      $c = [regex]::Match($clientText, 'smoke: fly this \(client\): flies in (\w+) scale')
      $h.Success -and $c.Success -and $h.Groups[1].Value -ne $c.Groups[1].Value })
    'fly this: fight resolved (both peers)' = (& {
      $h = [regex]::Match($hostText, 'smoke: fly this fight: [^\r\n]* over: True, winner side \d+')
      $c = [regex]::Match($clientText, 'smoke: fly this fight: [^\r\n]* over: True, winner side \d+')
      $h.Success -and $c.Success -and $h.Value -eq $c.Value })
    'fly this: career line identical on both logs' = (& {
      $h = [regex]::Match($hostText, 'smoke: fly this career: [^\r\n]*, sorties [^\r\n]*')
      $c = [regex]::Match($clientText, 'smoke: fly this career: [^\r\n]*, sorties [^\r\n]*')
      $h.Success -and $c.Success -and $h.Value -eq $c.Value })
    'fly this: debrief shown, the same debriefing (both peers)' = (& {
      $h = [regex]::Match($hostText, 'smoke: fly this debriefing: [0-9A-F]{16} [^\r\n]*')
      $c = [regex]::Match($clientText, 'smoke: fly this debriefing: [0-9A-F]{16} [^\r\n]*')
      $h.Success -and $c.Success -and $h.Value -eq $c.Value -and (Both 'smoke: fly this \((host|client)\): [^\r\n]*debrief shown: True') })
    'fly this: client back at command' = $clientText -match 'smoke: fly this: client closed its debrief and is back at command: True'
  } }
  "co-op smoke: syncs: $($syncs -join '; ')"
  foreach ($k in $checks.Keys) { "co-op smoke: $($k): $($checks[$k])" }
  if ($CaptureHost) {
    # US-T72: the host's [capture] event lines, from its log or (a Shipping game logs nothing) its session's .game.log.
    $events = @([regex]::Matches($hostText, '\[capture\] event (\S+)') | ForEach-Object { $_.Groups[1].Value })
    $where = 'the host log'
    if ($events.Count -eq 0) {
      $roots = @('R:\MindAttic\Media\Capture\SpaceGod', 'R:\MindAttic\Capture\SpaceGod', (Join-Path ([Environment]::GetFolderPath('MyVideos')) 'MindAttic\Capture\SpaceGod'))
      $gameLog = Get-ChildItem -LiteralPath $roots -Recurse -Filter '*.game.log' -ErrorAction SilentlyContinue |
        Where-Object LastWriteTime -ge $captureStart | Sort-Object LastWriteTime | Select-Object -Last 1
      if ($gameLog) {
        $events = @(Select-String -LiteralPath $gameLog.FullName -Pattern '\[capture\] event (\S+)' | ForEach-Object { $_.Matches[0].Groups[1].Value })
        $where = $gameLog.FullName
      }
    }
    $counts = $events | Group-Object | ForEach-Object { "$($_.Name) x$($_.Count)" }
    "co-op smoke: capture events ($where): $($events.Count): $($counts -join ', ')"
  }
  $result = if (@($checks.Values | Where-Object { -not $_ }).Count -gt 0) { 1 } else { 0 }
  }
  finally {
    foreach ($p in @($hostP, $clientP)) { if ($p -and -not $p.HasExited) { Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue } }
  }
  exit $result
}

if ($Mode -eq 'audit') {
  # -Mode audit (either track, US-T48): the smoke, then FeatureAudit's probes (Runtime/Audit/FeatureAudit.cs, C++
  # Smoke/FeatureAudit.cpp): each presses one of the original's bindings on the scripted device and checks the state the
  # original's code changes, logging 'AUDIT <id> PASS|FAIL: ...'. Same ids on both tracks; docs/FAITHFULNESS.md records them.
  # No -nosound (US-T50): the audio probes read the master volume back from Unreal's main audio device (the game plays
  # no clips, so nothing is heard).
  $cmd = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
  $facade = @(if ($AuditFacade) { '-SpaceGodAuditFacade' })
  $lines = & $cmd $project.FullName '/Engine/Maps/Entry' -game -nullrhi -unattended -nosplash -stdout -FullStdOutLogOutput -SpaceGodSmoke -SpaceGodAudit @facade |
    Select-String -Pattern 'AUDIT |Error:|Fatal' | ForEach-Object Line
  $lines
  $pass = @($lines | Where-Object { $_ -match 'AUDIT \S+ PASS' }).Count
  $fail = @($lines | Where-Object { $_ -match 'AUDIT \S+ FAIL' }).Count
  "audit ($Track): $pass PASS, $fail FAIL"
  if ($fail -gt 0 -or $pass -eq 0) { exit 1 }
  exit 0
}

if ($Mode -eq 'smoke') {
  $cmd = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
  & $cmd $project.FullName '/Engine/Maps/Entry' -game -nullrhi -nosound -unattended -nosplash -stdout -FullStdOutLogOutput -SpaceGodSmoke |
    Select-String -Pattern 'LogSpaceGod|Error:|Fatal' | ForEach-Object Line
  exit $LASTEXITCODE
}

$editor = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor.exe'
$map = switch ($Mode) {
  'solo' { '/Engine/Maps/Entry' }
  'host' { '/Engine/Maps/Entry?listen' }
  'join' { $Address }
}
if ($Mode -eq 'dogfight') {
  # -Mode dogfight (US-T88): straight into the dogfight demo, a light fighter's helm against four pirates (-Heavy: a heavy fighter's).
  & $editor $project.FullName '/Engine/Maps/Entry' -game -windowed -ResX=1600 -ResY=900 -log $(if ($Heavy) { '-dogfight-heavy' } else { '-dogfight' })
  exit $LASTEXITCODE
}
if ($Mode -eq 'solo') { & $editor $project.FullName $map -game -windowed -ResX=1600 -ResY=900 -log }
else { & $editor $project.FullName $map -game -windowed -ResX=1600 -ResY=900 -log $coopNet } # US-T39: host / join
