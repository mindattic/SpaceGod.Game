---
layer: design
status: living
---
# 11. Interface and controls

Every screen, the HUD, the control schemes and the settings. Code paths are under `Cpp/Source/SpaceGod/` unless noted.
Companion docs: [HUD.md](../HUD.md), [Controls.md](../Controls.md).

## 11.1 Menus

**Main menu** (`UI/MainMenu.cpp`). Status: built.

Continue, New Game..., Quick Start, Load Game, Co-op, Options, Help, Credits, Extras, Exit Game, a Profiles button and a
version line. Keys: Up / Down or W / S, Enter or Space, Esc.

| Page | Content |
|---|---|
| Load | the save slots |
| Profiles | player profiles, names 1 to 64 characters |
| NewGame | date, seed, situation, difficulty (chapter 10) |
| Co-op | Host Co-op or Join Co-op |
| Host | your name, this machine's addresses and UDP port; host a new game, Continue or a save |
| Join | address, recent hosts; a failed join returns here saying why |
| Extras | Tutorial, Dogfight Demo, Dogfight (Heavy), Showcase Tour |
| Help, Credits | the manual; the rolling credits (US-T246) |

**Pause menu** (`UI/PauseMenu.cpp`). Resume, Return to command (P), Save Game, Load Game, Options, Help,
Encyclopedia, Society, Showcase Tour, Credits, Return to Title, Exit Game. Return to command is greyed away from the
controls (US-T928); Save is greyed with the reason. It stops the simulation. Pages: Main, Settings (search, per-setting
and per-group reset), Display (Apply, 10 s revert), Credits, Developer (not in Shipping, or with `-dev`). Status: built.

## 11.2 Full screens and panels

| Screen | Opens with | What it holds |
|---|---|---|
| Help (`HelpScreen`) | H, F1 | manual chapters, the key list, the Ship catalog |
| Encyclopedia | Shift+I | Controls, Guides, Lore, Astronomy, Commerce, Factions, Ships, Stations, Settlements, Systems, Pilots, Society; search |
| Recovered logs | Shift+L | books and radio lines |
| Discoveries | Shift+O | everything found by kind and day |
| Society | Shift+G | Feed, Houses, People, Organisations, Worlds, Watched, Your hand, This month; C compares, S sorts |
| Galaxy map | [ | modes Political, Trade, Exploration, Danger, Society, Opinion; diplomacy and command; pins Ctrl+1..9; Ctrl+F; Home |
| System map | Shift+[ | the system plan |
| Ship catalog | from Help | hulls |
| Dev menu | Shift+F1 (Shift+F2 opens Spawn) | All, Spawn, Enemies, Travel, Helm, Combat, Embodiment, Presentation, Showcase, Developer |
| Port | Shift+M | tabs Market (M), Outfitting (F2, yards), Repair and Rearm, Contracts (F7), Bounties (F4), Fleet and property (F10), Trade desk (\), Crew, Locals, News (X); number keys |
| Trade desk | \ | tabs Runs, News, Charters, Insurance, Warehouses |
| Missions | Shift+F7 | the pilot's callsign, rank, medals and tally, the missions on offer, the last debriefing |
| Comms | Shift+H (envoy F12) | hail and replies; wing orders Shift+Z; radio tuner Shift+C |

## 11.3 The HUD

**For the player.** A quiet screen with the reticle and alerts; everything else is one key away (US-T438 to US-T441).
Status: built.

- **Minimal HUD** (how a game starts): reticle, flight and world markers, combat overlays, pinned drawers, urgent
  alerts,
  and whatever a key opened.
- **HUD mode** (Caps Lock): the cursor is freed and every drawer is shown or has an edge tab.
- **U** hides the panels; **F11** clears all but the reticle.
- **Drawers** can be pulled out, collapsed, moved, docked, grouped as tabs or stacks, pinned and closed. The full list
  and starting places are in [HUD.md](../HUD.md).
- **Layouts:** Default, Combat, Commerce, Piracy, Exploration; save, rename, delete, reset; five unbound keys; an option
  to follow the situation (Settings > Gameplay, off).

**God versus pilot.** In command the HUD offers the navigator, selection card, opportunities, ship list, notices and
objectives. At the controls it adds reactor, sensors, radar (in a fight), target, helm and seat drawers, and overlays:
lock box and lead pip, combat gauges, hit markers, damage arcs, kill feed. A seat has its own sight and role panel.
Co-op adds a CO-OP panel at the top right and player tags.

## 11.4 Control schemes

### Keyboard and mouse

`Input/MouseFlight.h`. Two styles: Aim, or Virtual stick (dead zone 0.03, full deflection at 0.4, exponent 1.5,
60 degrees per half screen), with auto-level. Left mouse always fires and right mouse is always the second trigger.

### Gamepad

`Input/Gamepad.h` (US-T250). Left stick moves, right stick aims at 180 degrees per second. In HUD mode the pad drives
the GUI. Settings `controls.pad.*`: deadZone 0.2, outer 0, curve Linear / Smooth / Precise / Custom, exponent 1.5,
aimSensitivity, invertAim, invertMove, swapSticks, triggerDeadZone, vibration, prompts Auto / Xbox / PlayStation.

### Joystick and HOTAS

`Input/Joystick.h` (US-T825). Up to 8 axes mapped to Pitch, Yaw, Roll, StrafeX, StrafeY and Throttle, each with source,
invert, inner and outer dead zones and exponent. Up to 128 buttons and 4 hats a stick can be bound in any slot with any
trigger mode, like a key; a hat is four inputs, and a diagonal is two of them at once. Each binding belongs to the stick it
was pressed on, so button 1 of the stick and button 1 of the throttle are different (`Input/JoystickButtons.h`, US-T1223).
Two sticks of the same model count as one. Status: built.

### Rebinding

Settings > Controls > Key bindings. Three slots per action; keys, mouse buttons and pad inputs; trigger modes Press,
Hold, Double-tap, Long press. Status: built.

### A controller unplugged

The pad or joystick in use going away opens the pause menu, which says which one is gone. Plugging it back in closes the
menu and play goes on; Resume goes on without it. In co-op a line says so and the session runs on. A spare that has not
been used never stops the game. `gameplay.pauseOnControllerLoss`, on by default (`Input/ControllerWatch.*`, US-T1199).

## 11.5 Key table

From `Input/KeyBindings.cpp`. The number row is shared: a captain's order, hail reply or lane choice; Shift for an
ability slot, Alt for a fire group, Alt+Shift for its fire mode.

### Both (command and controls)

| Action | Default | Id |
|---|---|---|
| Move: forward / thrust | W | `moveForward` |
| Move: back / retro | S | `moveBack` |
| Move: strafe left | A | `strafeLeft` |
| Move: strafe right | D | `strafeRight` |
| Move: up | E, RightBracket | `rise` |
| Move: down | Q, C | `sink` |
| Move: boost | LeftShift, RightShift, pad A | `boost` |
| Move: fine / docking | LeftCtrl, RightCtrl | `slow` |
| Sensors: silent running | F3 | `silentRunning` |
| Combat: self-destruct | Shift+Backspace | `selfDestruct` |
| Seats: embody / let go | P, pad LeftStick | `pilot` |
| Seats: repair robot | Shift+P | `embodyCrew` |
| Seats: mech out of the bay | Shift+N | `deployMech` |
| Seats: next seat | Quote | `nextSeat` |
| Seats: previous seat | Semicolon | `prevSeat` |
| Seats: man the next gun | Slash | `manGun` |
| Seats: into a launched craft | Shift+Slash | `jumpToCraft` |
| Seats: take-charge picker | F9 | `picker` |
| Time: pause | Space, Pause | `pause` |
| Time: faster | Period, Equals, NumpadPlus | `timeFaster` |
| Time: slower | Comma, Minus, NumpadMinus | `timeSlower` |
| Time: gameplay / realistic scale | G | `scale` |
| View: orbits | O | `orbits` |
| View: labels | L | `labels` |
| View: hyperlanes | N | `lanes` |
| View: satellites | K | `satellites` |
| View: next skybox | Shift+K, NumpadMultiply | `skyNext` |
| View: previous skybox | Shift+Alt+K, NumpadDivide | `skyPrev` |
| View: HUD | U | `hud` |
| View: clear screen | F11 | `clearScreen` |
| View: HUD mode | CapsLock | `hudMode` |
| View: HUD layout 1 | unbound | `layout1` |
| View: HUD layout 2 | unbound | `layout2` |
| View: HUD layout 3 | unbound | `layout3` |
| View: HUD layout 4 | unbound | `layout4` |
| View: HUD layout 5 | unbound | `layout5` |
| Screen: back / pause menu | pad Menu | `pauseMenu` |
| Screen: help | H, F1, pad View | `help` |
| Screen: comms | Shift+H | `comms` |
| Screen: bottom drawer | Shift+U | `drawer` |
| Screen: galaxy map | LeftBracket | `galaxyMap` |
| Screen: system map | Shift+LeftBracket | `systemMap` |
| Screen: market | M | `market` |
| Screen: dock / port | Shift+M | `dockPort` |
| Screen: cargo | I | `cargo` |
| Screen: outfitting | F2 | `outfit` |
| Screen: bounty board | F4 | `bounties` |
| Screen: contracts | F7 | `contracts` |
| Screen: missions | Shift+F7 | `missions` |
| Screen: photo mode | Ctrl+Shift+P | `photoMode` |
| Screen: fleet | F10 | `fleet` |
| Screen: trade desk | Backslash | `trade` |
| Screen: envoy (hail polity) | F12 | `hail` |
| Screen: recovered logs | Shift+L | `logs` |
| Screen: discoveries | Shift+O | `discoveries` |
| Screen: encyclopedia | Shift+I | `encyclopedia` |
| Screen: society | Shift+G | `society` |
| Screen: notice history | Shift+X | `notices` |
| Screen: battle plot | Shift+F10 | `battlePlot` |
| Screen: spawn & pilot | V | `spawnPilot` |
| Screen: practice fighter | Shift+V | `spawnPractice` |
| Game: quicksave | F5 | `quickSave` |
| Game: quickload | F8 | `quickLoad` |
| Game: rewind | Shift+F8 | `rewind` |
| Game: hold to rewind | Shift+R | `holdRewind` |
| Game: save slots | F6 | `saves` |
| Game: dev menu | Shift+F1 | `devMenu` |
| Game: dev spawn menu | Shift+F2 | `spawnMenu` |
| Game: developer console | Backquote | `console` |
| Numbers: 1 | Digit1 | `number1` |
| Numbers: 2 | Digit2 | `number2` |
| Numbers: 3 | Digit3 | `number3` |
| Numbers: 4 | Digit4 | `number4` |
| Numbers: 5 | Digit5 | `number5` |
| Numbers: 6 | Digit6 | `number6` |
| Numbers: 7 | Digit7 | `number7` |
| Numbers: 8 | Digit8 | `number8` |
| Numbers: 9 | Digit9 | `number9` |
| Numbers: 0 | Digit0 | `number0` |
| Pad steps: left | pad DPadLeft | `padStepLeft` |
| Pad steps: up | pad DPadUp | `padStepUp` |
| Pad steps: right | pad DPadRight | `padStepRight` |
| Pad steps: down | pad DPadDown | `padStepDown` |
| Screen: radio tuner | Shift+C | `radioTuner` |

### At the controls

| Action | Default | Id |
|---|---|---|
| Flight: roll left | Ctrl+A, pad LeftBumper | `rollLeft` |
| Flight: roll right | Ctrl+D, pad RightBumper | `rollRight` |
| Flight: flip (manoeuvre) | RightAlt, pad X | `manoeuvre` |
| Flight: tactical cruise | J | `cruise` |
| Flight: cruise drive | Shift+J | `systemCruise` |
| Flight: drift | LeftAlt, pad B | `drift` |
| Flight: flight assist | F, pad RightStick | `flightAssist` |
| Flight: match speed | Z | `matchSpeed` |
| Flight: jump jets (mech) | Space | `jumpJets` |
| Combat: fire | pad RightTrigger | `fire` |
| Combat: second trigger | pad LeftTrigger | `secondaryFire` |
| Combat: lock target | T, pad Y | `lockTarget` |
| Combat: lock attacker | Shift+B | `lockAttacker` |
| Combat: target / subsystems | R | `targetSubsystems` |
| Combat: tractor beam | Shift+T | `tractor` |
| Combat: drop mine | Ctrl+M | `dropMine` |
| Combat: tune phasers | Insert | `tunePhasers` |
| Combat: run hot | Shift+Insert | `runHot` |
| Sensors: active ping | Tab | `sensorPing` |
| Sensors: go dark / power up | Shift+F3 | `powerToggle` |
| Reactor: a pip to weapons | LeftArrow | `powerWeapons` |
| Reactor: a pip to shields | UpArrow | `powerShields` |
| Reactor: a pip to engines | RightArrow | `powerEngines` |
| Reactor: even share | DownArrow | `powerBalance` |
| Reactor: all to weapons | Shift+LeftArrow | `powerAllWeapons` |
| Reactor: all to shields | Shift+UpArrow | `powerAllShields` |
| Reactor: all to engines | Shift+RightArrow | `powerAllEngines` |
| Travel: jump gate / rejoin lane | Y | `activateGate` |
| Travel: eject | Shift+Y | `eject` |
| Travel: FTL spool | Enter, NumpadEnter | `engageFtl` |
| Travel: FTL autopilot | End | `ftlAutopilot` |
| Travel: plot next star | PageDown | `nextFtlTarget` |
| Travel: plot previous star | PageUp | `prevFtlTarget` |
| Travel: clear course | Delete | `clearFtlCourse` |
| Combat: roll shield patches | Shift+Delete | `rollPatches` |
| Seats: up to the helm | Backspace | `moveToHost` |
| Combat: boarding panel | B | `boarding` |
| Combat: wing comms menu | Shift+Z | `wingComms` |

### In command (god view)

| Action | Default | Id |
|---|---|---|
| Seats: ride along | Ctrl+P | `rideAlong` |
| Command: focus | F, pad Y | `focus` |
| Command: system view | Home, Backspace | `home` |
| Command: next ship | Tab | `cycleShips` |
| Command: previous ship | Shift+Tab | `cycleBackward` |
| Command: watch a battle | B | `watchBattle` |
| Command: back to the game's start | T | `resetTime` |
| Command: auto-reorient | R | `reorient` |
| Command: news feed | X | `news` |

## 11.6 Accessibility and comfort

Settings ids are in `AccessibilityOptions.cpp` and `PlayerOptions.cpp`.

| Setting | Values (default) |
|---|---|
| `access.colorBlindMode` | Off / Protanopia / Deuteranopia / Tritanopia (Off) |
| `access.colorBlindStrength` | 0 to 100% (100) |
| `access.colorBlindCorrect` | correct or simulate (correct) |
| `access.captions` | Off / Comms / Comms and sounds (Off) |
| `access.captionSize` | Small / Medium / Large (Medium) |
| `access.captionBackground` | opacity (60) |
| `access.highContrast` | toggle |
| `access.reduceFlashes` | "Reduce flashes and shake": also calms motion and camera |
| `access.stancePalette` | Red, grey, green / Colour-blind safe |
| `access.textSize` | 80 to 150% |
| `access.uiScale` | 75 to 200% |
| `access.hudOpacity` | 30 to 100% |

Also: `gameplay.cameraFeel` (0 to 200), `gameplay.cameraShake`, `gameplay.seatTransition` (0 to 5 s, 2.4). The profile's
reduce-motion option is also honoured (`UI/UiMotion.cpp`). Status: built.

## 11.7 Settings pages

Groups, in order (`Core/Settings/GameSetting.cpp`): Gameplay, Graphics, Render pipeline, LOD and render budget,
Streaming, Simulation, FTL, Civilizations, AI, Dogfighting, Broadsides, Weapons, Economy, Controls, Audio, Multiplayer,
Interface, Developer. Also Display, Accessibility, Key bindings and the "Tuning:" areas (camera, battle, sensors,
combat,
light, guns, law, missiles, flight).

| Page | Main settings |
|---|---|
| Gameplay (`gameplay.`) | autosaveInterval (Off / 2 / 5 / 10 / 15 / 30 min), autosaveSlots (1 / 3 / 5 / 10), autosaveOnDock, autosaveBeforeJump, difficulty, freePossession, pauseOnFocusLoss, pauseOnControllerLoss, confirmQuit, clockFormat, dateOrder, distanceUnits, notices, cinematicLaunch |
| Graphics (`graphics.`) | quality preset, anti-aliasing, resolution scale 50 to 100%, upscaler Spatial / TSR, FOV (flight 60, cockpit 70, free 60, person 70, turret 55), bloom, depth of field, motion blur, lens flares, AO, anisotropy, chromatic aberration, grain, sharpening, vignette, space dust, hardware ray tracing, frame-rate cap, `scale.trueScale`, sky brightness, default sky, nebula resolution |
| Display (`display.`) | background and menu frame caps, brightness, HDR and peak nits, low latency |
| Interface | `comms.maxVoices` 1 to 3; `interface.`: crosshair colour and style, hit markers, off-screen indicators, safe zone, show FPS, target labels, velocity marker angle, wing comms menu time; `radio.`: chatterDensity, minPriority, subtitles |
| Multiplayer (`multiplayer.`) | hostPort 7777, maxPlayers 2 to 4, playerName, rememberRecentHosts, showPlayerNames |
| Audio | chapter 12 |
| Developer | chapter 14 |

## 11.8 Photo mode

Ctrl+Shift+P stops the world, takes the HUD away and frees the camera (`UnitySpaceApp.Photo.cpp`, US-T1224). W A S D, Q
and E move, the mouse turns, the wheel or Up / Down zooms the lens (5 to 110 degrees), Left / Right tilts, and B steps the
blur of what is out of focus (off, light, medium, strong), focused on what the middle of the picture meets. A click or
Enter takes a picture into `Saved/Photos`, without the strip of keys; O opens the folder. On a pad: the sticks, the d-pad,
A to take, X blur, Y the strip, B back. Esc or the key again puts the camera back and time runs on. It is refused in co-op
(time is everyone's) and between the stars.

## 11.9 Loading and languages

### Loading screen (US-T993)

The game's picture stands on screen while the program starts (`Content/Splash/Splash.bmp`, made by `tools/make_splash.py`).
While a scene is made (start-up, New Game, Load, back to the menu) the loading screen shows the name, a moving mark and
"Loading", drawn off the game thread (`UI/LoadingScreen.cpp`). Travel within a game never shows it, nor does a scripted run.
The game opens on its menu.

### Other languages (US-T1248)

Options, Interface, Language: English, Español, Français or Deutsch. The change is at once and is kept with the profile.

- Text stays English in the code. As it is drawn, it is looked up in `Data/Languages/<code>.json`; a text the table lacks is drawn in English.
- A table's `{0}` stands for a name or number, so "Reset {0}" covers every group. Lines, and parts joined by a middle dot, are looked up one by one.
- Covered now: the main menu, the pause menu, the settings pages' names and the main HUD labels, about 320 texts. Still English: most setting descriptions, the help pages, the boards' longer text, the radio and the news.
- `sg.Language missing` writes the texts drawn so far that the language in use lacks. To add a language, add its file and its name in `UI/Language.cpp`.
- Scripted runs stay in English.

A setting's row in Options is as tall as its description needs (US-T1252).

## Gaps

None.
