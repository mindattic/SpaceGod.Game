---
layer: design
status: living
---
# 14. Session and technology

Solo and co-op, saves, rewind, determinism, architecture, packaging, tools, targets and release order. Paths are from
the repo root.

## 14.1 Solo and co-op

**For the player.** The same game alone or with friends on one host's clock. Status: solo built; co-op built for the
loop, with its proofs still open (MS-148).

- A listen server; the host owns the simulation (date, warp, pause). Up to **4 players** (`CoopPeer::MaxPlayers`;
  `multiplayer.maxPlayers` 2 to 4). UDP port **7777** unless `-Port=`.
- Join from the menu or with `-CoopJoin=<address>`; host with `-CoopHost`, or `Host` in the console mid-game.
  `open <ip>` joins one. `-CoopName=` sets the name.
- The network model is host-authoritative lockstep over frames; a client that falls behind asks for a resync.
- **Shared settings:** Gameplay (difficulty), Streaming, Simulation, FTL, Civilizations, AI, Dogfighting, Broadsides,
  Weapons, Economy and Developer groups follow the host (`Coop/CoopSettings.cpp`).
- **Seats:** one holder each (gun, fighter, station, repair robot, mech, satellite; one helm per hull).
  `Core/Session/SeatAuthority` is the only writer. Letting go hands the seat back to the AI.
- Scale, orbits, labels, HUD layout and audio are per player. A CO-OP panel lists seats, selections and stances.

## 14.2 Saves

**For the player.** F5 quicksave, F8 quickload, F6 slots, plus autosaves. Status: built. Format:
[PERSISTENCE.md](../PERSISTENCE.md).

| Item | Value |
|---|---|
| Slots | `quicksave`, `slot-*` (manual), `autosave-*` |
| Autosaves kept | 3 by default, 1 to 10 (`gameplay.autosaveSlots`) |
| Autosave triggers | timer (off or 2 to 30 min), docking, before a jump, return to title and quit |
| File | magic `USS-SAVE`, format 2, header (slot, label, time, date, system, ship, credits, setup), then the object graph, raw DEFLATE |
| Compatibility | format 1 still loads; saves load across versions (SPEC non-functional) |

Autosave is off under `-demo`, `-capture` and `-tour`. Profiles keep their own saves folder.

## 14.3 Rewind

One timeline; playing on replaces the old future. Status: built; see [REWIND.md](../REWIND.md). Branching and ghost
replays are never in the product.

**Keyframe rewind** (US-T99): Shift+F8, again within a few seconds to go further. Keyframes are kept 1 minute apart for
the last hour, 10 minutes for a day, 1 hour for a week, 1 day for 90 days, then a week; 10 s apart for 15 minutes of
battle (`RewindRing`). Memory budget 512 MB, with optional spill to disk (US-T484).

**Hold to rewind** (US-T409): Shift+R held. Constants in `UnitySpaceApp::HoldRewindTuning`:

| Constant | Value |
|---|---|
| `WindowS` / `CooldownS` | 10 s / 10 s |
| `StartRate` to `TopRate` over `RampS` | 0.25 to 3 over 0.8 s |
| `BrakeS`, `ReleaseEaseS`, `MinHoldS` | 0.6, 0.12, 0.15 |
| `AnchorS` | 0.5 s between resume points |
| `KeepReplacedMax` | 4 replaced fights |

A time already rewound through is never revisited. In co-op every player must hold. Barriers that stop a hold include
moving to another body's frame. Effect clouds already gone are not brought back. `-norewind` turns it off.

## 14.4 Determinism and the Bench

The simulation (`SpaceGodCore`) is engine-independent and deterministic. `tools/bench.ps1` runs it headless over five
scenarios (`Bench/scenarios.json`: sol-idle, high-warp, economy-year, battle, galaxy-ftl; seed 1977) and compares
digests to `Bench/expected-digests.json`. A change that moves a digest is re-recorded in its own commit (LAW-2). Views,
audio and captions must not change the simulation.

## 14.5 Architecture

| Part | Holds |
|---|---|
| `Cpp/Source/SpaceGodCore/` | pure C++20 simulation on `Cs/Cs.h`, no Unreal types |
| `Cpp/Source/SpaceGod/` | `UnitySpaceApp` and its partials, `UI/`, `Views/`, `Rendering/`, `Audio/`, `Voice/`, `Input/`, `Camera/`, `Coop/`, `Game/`, `Tour/`, `UnityCompat/` |
| `Shared/Plugins/SpaceGodRender/` | shaders, materials, imported resources |
| `Data/` | `Lore/` (Prose pulls), `Vehicles/`, `ModularParts.json` |
| `Bench/`, `tools/` | headless runner; build, package, play and import scripts |

No level: the game plays on `/Engine/Maps/Entry` and builds everything at run time. Unreal Engine 5.8, VS 2022 C++
tools. The one sibling dependency is the `MindAttic.Media.Capture` plugin checkout.
`tools/check-lightsociety-boundary.ps1`
keeps the Light Society library separable.

## 14.6 Build, packaging and deploy

| Script | Does |
|---|---|
| `tools/build.ps1`, `tools/build-core.ps1` | editor target; Core unit tests |
| `tools/package.ps1 -Configuration Shipping [-Verify]` | UAT cook and stage; exe renamed `SpaceGod.exe`; adds `Capture/`, `Lore/`, `Vehicles/`, `Piper/` |
| `run.ps1` / `run.bat` | menu: Redeploy, Run Debug, Run Release, Tour; `-Redeploy`, `-RunRelease`, `-RunTour`, `-DryRun` |
| `deploy.bat` | Deploy and Run, or Run; `--deploy` only deploys |
| `tools/play.ps1 -Mode` | solo, host, join, smoke, shots, views, viewshot, demo, fidelity, coop-smoke, audit, dogfight |

The deployed copy is `<Release folder>\SpaceGod.Game`. A packaged run records nothing by default (US-T991).

## 14.7 Capture and tour

`-capture` turns on recording through MindAttic.Media.Capture ([CAPTURE.md](../CAPTURE.md)): video, periodic
screenshots,
event rules (replays of victories, defeats and lost ships), Alt+F9 / F10 / F11. Output:
`R:\MindAttic\Media\Capture\SpaceGod\`. `-demo` plays the scripted tour; `-tour` (or `--tour`) loops the showcase film
for recording, with title and caption only, no FPS counter and no autosave; Esc quits (US-T1178). `sg.Tour` runs it from
the console.

## 14.8 Developer tools

- **Developer screen** (Settings > Developer, not in Shipping unless `-dev`): every design setting plus flags
  `dev.invulnerable`, `dev.oneHitKills`, `dev.noWeaponCooldown`, `dev.noHeat`, `dev.unlimitedFtlFuel`,
  `dev.instantFtlSpool`, `dev.revealEveryStar`, `dev.infiniteCredits`, `dev.aiIgnoresPlayer`, `dev.freezeAi`; also
  `dev.console`, `dev.logVerbosity`, `dev.statsOverlay`.
- **Dev menu:** Shift+F1, Shift+F2. **Console:** backquote while `dev.console` is on.
- **Developer Scene** (US-T1186) and the Studio sign-off board (SGS-T57): in progress.

| Area | Console commands |
|---|---|
| Settings | `sg.Get`, `sg.Set`, `sg.Toggle`, `sg.Reset`, `sg.Settings`, `sg.Bindings`, `sg.Help`, `sg.Find` |
| Play | `sg.Cheat`, `sg.Missions`, `sg.Objectives`, `sg.Inhabit`, `sg.Possess`, `sg.StandDown`, `sg.Squadron`, `sg.BigBattle`, `sg.GFight`, `sg.DogfightDemo`, `sg.PlayLoop` |
| World | `sg.Sim`, `sg.Civ`, `sg.LightSociety`, `sg.Society`, `sg.Frontier`, `sg.Harvest`, `sg.Lore`, `sg.Radio`, `sg.Comms` |
| Views | `sg.Effects`, `sg.Ambience`, `sg.Sky`, `sg.SkyMode`, `sg.Skybox`, `sg.Lighting`, `sg.HullLighting`, `sg.HullMaster`, `sg.Lod`, `sg.Manalith`, `sg.BioMass`, `sg.Tether`, `sg.Berths`, `sg.Shine` |
| Test and capture | `sg.LaunchTest`, `sg.Rewind`, `sg.HoldRewind`, `sg.Shot`, `sg.Tour`, `sg.Stage`, `sg.Feel`, `sg.ExportVehicles`, `sg.Assemble`, `sg.IndexKitParts` |

Also `stat SpaceGodRadio`, `SpaceGod.ShipLineup <dir>`.

## 14.9 Performance targets

| Target | Now |
|---|---|
| Playable frame rate, five carriers a side, Shipping, both scales (US-T896) | not met: 20 fps game scale, 29 fps real (chapter 13) |
| Radio within 0.25 ms a frame | designed in |
| Rewind within 512 MB | built |
| No hitch on load of skies and assets | threaded; second-long hitches still measured in fights |

**After a crash** (US-T1203, `CrashReport.*`). A marker file stands while the game runs and a clean exit removes it. When
a start finds one left behind, it gathers that run's error and call stack, its log and the engine's dump into
`Saved/CrashReports/<date>` (the newest 5 are kept). The main menu says the game did not close properly, names the folder
and opens it. A shipped build has no log file. Nothing is sent anywhere, and there is no telemetry.

## 14.10 Release sequence

| Milestone | Content | State |
|---|---|---|
| MS-14, 1.0 | playable Fly-this loop (US-T942, US-T891, US-T893); acceptance: build and Bench clean, Shipping exe, owner plays the loop at both scales | active |
| MS-148, 1.1 | the loop in co-op (US-T1006) | next |
| MS-149, 1.2 | the finished game (US-T1015), ending with the owner's full playthrough (US-T1022) | later |

See [RELEASE.md](../RELEASE.md) and [SPEC.md](../SPEC.md). Never in the product (SPEC 2.2): walkable interiors,
procedural art where a prebuilt fits, split timelines, ghost loops, named civilisation crises, new roles, run-time LLM
stories, soak and audit loops.

## Gaps

| Gap | What it should do | Where | Size |
|---|---|---|---|
| Plays as a normal game | Title and loading screen, shader cache, clean first start of the package (US-T993) | `Config/`, `Game/`, `tools/package.ps1` | M |
| Co-op proofs | Run and fix the co-op smokes and the three-fight rewind proof before 1.1 | `Coop/CoopSmoke*`, `tools/play.ps1` | M |
