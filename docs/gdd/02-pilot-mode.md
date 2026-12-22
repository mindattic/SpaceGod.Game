---
layer: design
status: living
---

# 02. Pilot mode

The player becomes a machine and runs it by hand: a ship's helm, a craft, a gun, a station, a mech, a repair robot or
a satellite. How the god takes a seat is chapter 01, 1.5. Weapons and damage are chapter 03. Paths below are under
`Cpp/Source/`.

## 2.1 Seats

The helm's and cockpit's panels name roll, match speed, drift and flip as they are bound now (`KeyNames.h`, US-T1188).
Every seat is an `IEmbodiable` (`SpaceGodCore/Embodiment/Embodiment.h`). Each shows its own keys in a role panel
(`EmbodimentRoles.cpp`).

| Seat | What the player does | Camera | Status |
|---|---|---|---|
| Ship helm | Flies a hull, orders its guns, wing and boarders | Chase, 2.5 radii | Built |
| Launched craft cockpit | Dogfights, lands on decks | Chase, 7 | Built |
| Turret | Lays and fires one mount | Down the barrel | Built |
| Station (platform, gate fort) | Lays all its guns, launches craft | Chase, 2.5 | Built |
| Mech | Walks a hull or flies on jets, cannon and missiles | Over the shoulder | Built |
| Repair robot | Crawls a hull and welds | Over the shoulder | Built |
| Satellite | Points and nudges itself, sweeps, jams, relays | Chase, 2.5 | Built |
| Rider (`Ctrl+P`) | Watches from a ship that keeps its job | Chase, 6 | Built |

Kinds `Marine` and `EvaPilot` and input profile `Walker` exist in the enums. A marine seat is Not built. SPEC 2.2
rules out walkable interiors and new roles beyond these seats.

Moving between seats: `;` and `'` cycle the seats of a battle (stations included), `/` mans the next gun, `Shift+N`
sends out the hull's mech, `Shift+P` the repair robot, `Shift+/` takes a launched craft, `Backspace` moves up to the
host, `P` hands back.

## 2.2 Common helm controls

Bindings live in `SpaceGod/Input/KeyBindings.cpp`. Each action has 3 slots and may be Press, Hold, DoubleTap (0.3 s)
or LongPress (0.5 s); setting ids are `controls.key.<action>` (`docs/Controls.md`).

| Input | Action |
|---|---|
| Mouse | Steer (virtual stick) |
| `W` / `S` | Thrust or throttle |
| `A` `D` `Q` `E` | Strafe |
| `Shift+A` / `Shift+D` | Lateral boost |
| `Ctrl+A` / `Ctrl+D` | Roll |
| `Z` | Match the locked target's speed |
| `F` | Flight assist on / off |
| `Right Alt` | Flip, or broadside stance |
| `Left Alt` | Drift |
| `Ctrl` held | Docking handling |
| Arrows (`Shift` = all) | Reactor power |
| `J` / `Shift+J` | Tactical cruise hold / cruise drive |
| `Enter`, `PgUp`, `PgDn`, `Del`, `End` | FTL, course, FTL autopilot |
| `F3`, `Shift+F3`, `Tab` | Silent running, dark, sensor ping |
| `Shift+T` | Tractor |
| `Shift+Backspace` held 1 s | Self-destruct |

Mouse settings: `controls.mouseFlight`, `.deadZone` 0.03, `.fullAt` 0.4, `.exponent` 1.5. Gamepad dead zone 0.2.
Joystick input adds roll and strafe (US-T838).

Rules:

- Taking the helm sets real time. In a battle it stays at real time.
- Flight never applies under a stun (EMP) or with the drives knocked out.
- A ship destroyed under the player returns them to command (US-T904).

## 2.3 Flight models

Each hull class belongs to a flight family with a model and a control scheme
(`SpaceGodCore/Combat/FlightModels.h`, `docs/FLIGHT_MODELS.md`, `docs/FlightFeel.md`).

| Classes | Family | Control | How it feels |
|---|---|---|---|
| Fighter | LightFighter | FreeAim | The nose follows the aim from any angle |
| Interceptor, Recon | Interceptor | FreeAim | Quicker, grippier |
| Courier | Runner | FreeAim | Fast, wide turns |
| Gunship, Gate picket | HeavyFighter | DirectNose | Heavier spin-up and settle |
| Bomber, Assault shuttle | Bomber | DirectNose; shuttle: Helm | Slow and steady |
| Freighter, Miner, Explorer, Ore tug, Capture tug, Lane tender | Hauler | Helm | Mass matters |
| Carrier, Battleship, Cruiser, Destroyer, Command cruiser, Frigate, Corvette, Gate breaker | Capital | Helm | Engine telegraph |

### 2.3.1 Piloted figures per hull

`SpaceGodCore/Combat/ShipCatalog.cpp`. These are what the player flies; the AI's battle kinematics are in chapter 03.

| Hull | Top km/s | Turn deg/s | Roll deg/s | Boost x | Boost s | Cruise x | Spool s |
|---|---|---|---|---|---|---|---|
| Fighter | 0.42 | 165 | 247.5 | 2.3 | 15 | 9 | 1.8 |
| Interceptor | 0.48 | 180 | 270 | 2.4 | 12 | 9 | 1.6 |
| Recon | 0.46 | 160 | 240 | 2.4 | 16 | 9 | 1.6 |
| Gunship | 0.40 | 115 | 172.5 | 2.0 | 20 | 9 | 2.2 |
| Bomber | 0.30 | 85 | 127.5 | 1.6 | 12 | 8 | 2.4 |
| Assault shuttle | 0.24 | 60 | 90 | 1.4 | 10 | 8 | 2.6 |
| Courier | 0.52 | 120 | 180 | 2.4 | 45 | 10 | 1.2 |
| Freighter | 0.18 | 75 | 112.5 | 1.6 | 36 | 8 | 6 |
| Miner | 0.16 | 70 | 105 | 1.6 | 38 | 8 | 3 |
| Ore tug | 0.14 | 60 | 90 | 1.5 | 40 | 8 | 3.2 |
| Capture tug | 0.18 | 65 | 97.5 | 1.5 | 34 | 8 | 3 |
| Explorer | 0.22 | 60 | 90 | 1.6 | 26 | 8 | 3 |
| Lane tender | 0.18 | 55 | 82.5 | 1.5 | 30 | 7 | 3.5 |
| Gate picket | 0.30 | 80 | 120 | 1.8 | 22 | 8 | 2.6 |
| Corvette | 0.30 | 34 | 51 | 1.5 | 26 | 7.5 | 3.2 |
| Frigate | 0.38 | 40 | 60 | 1.6 | 30 | 8 | 3 |
| Destroyer | 0.24 | 28 | 42 | 1.5 | 25 | 7 | 3.5 |
| Cruiser | 0.14 | 16 | 24 | 1.4 | 28 | 6 | 4 |
| Command cruiser | 0.12 | 14 | 21 | 1.35 | 30 | 5.5 | 4.5 |
| Battleship | 0.09 | 10 | 15 | 1.3 | 32 | 5 | 4.5 |
| Carrier | 0.07 | 8 | 12 | 1.3 | 30 | 5 | 5 |
| Gate breaker | 0.08 | 9 | 13.5 | 1.25 | 30 | 4.5 | 4.5 |

Tuning multipliers (0.25 to 4) exist for the `freeAim`, `directNose`, `hauler` and `helm` schemes: top speed, turn
rate, roll, boost, boost duration, cruise, cruise ramp (`Combat/PilotTuning.cpp`, group `flight`).

### 2.3.2 Flight assist, drift, boost

| System | Rule | Source / setting |
|---|---|---|
| Assist | Holds the velocity you ask for; off, the keys are raw thrust | `FighterSeat::Control` |
| Time to top / stop, s | LightFighter 2.5/2.0, Interceptor 2.2/1.8, Runner 3/3 | `flight.<family>.toTop/toStop` |
| Time to top / stop, s | Heavy 3.5/3, Bomber 5/4.5, Hauler 8/7 (14/12 full) | same |
| Capital | Telegraph steps, 4 s spool, 6 s to stop | `flight.*` |
| Drift | Hold `Left Alt`: velocity keeps, nose turns. Fighters and bombers only | `controls.driftMode` (Hold/Toggle) |
| Drift numbers | Turn x1.6, spin-up 0.1, boost out 0.6 | `flight.drift.*` |
| Boost pool | 5 s of boost for a small craft, 10 s for a runner; refill 6 s | `dogfight.boost-charge`, `-runner`, `boost-refill` |
| Engine pips | Top speed x0.8 to 1.2; acceleration and refill x0.5 to 1.5 | `dogfight.engine-pips-speed` 0.4 |
| Light fighter roll | 300 deg/s | `flight.lightFighter.roll` |

Family handling (`FlightModels.h`), as grip / strafe / corner speed / overspeed: LightFighter 1 / 0.5 / 0.6 / 0.6;
Interceptor 1.25 / 0.6 / 0.75 / 0.75; Runner 0.6 / 0.35 / 0.4 / 0.45. Bomber grip 0.6, strafe 0.25, throttle 0.6.
Heavy fighter turn cap 0.7, spin-up 0.1, settle 0.5, strafe 0.45. Hauler mass weight 0.6, docking speed 0.1, docking
turn 0.35, strafe 0.25, boost duration 0.25 (`Combat/HaulerFlight.h`).

Capital handling: telegraph FullAstern, Stop, Slow, Half, Full, Flank. Default full astern 0.4, slow 0.25, half 0.5,
pivot 0.25, full 0.7, flank 0.6 (`CapitalHandling`). Spool and come-about per class (`FlightModels.cpp`, `ByClass`):

| Class | Spool s | Come about s |
|---|---|---|
| Carrier | 6 | 18 |
| Battleship | 5 | 14 |
| Cruiser | 4 | 10 |
| Destroyer | 2.5 | 6 |
| Command cruiser | 4.5 | 12 |
| Frigate | 2.5 | 5 |
| Gate breaker | 5.5 | 16 |
| Others | 4 | 10 |

Camera feel: `camera.pilotResponse` 20 Hz (heavy and hauler 12, capital 6), `camera.chaseLagHz` 2.5, damping 0.7,
0.015 per g up to 0.12, `camera.pilotViewLift` 0.22.

Status: built.

## 2.4 Ship helm

The player runs a hull and everyone aboard it.

- Weapons: left mouse guns, right mouse missiles, middle mouse EMP, `Ctrl+M` mine, `R` or `T` lock, hold `R` for the
  subsystem picker.
- Capitals: `Alt+1`-`6` fire an arc (bow, stern, starboard, port, dorsal, ventral), `7` spinal, `8` missiles and
  torpedoes, `9` all. Hold left mouse for a broadside. `Insert` retunes phasers, `Shift+Insert` runs hot,
  `Shift+Del` rolls weak shield patches.
- Captain's orders on `1`-`9`, `0`: 5 line ahead, 6 abreast, 7 echelon or wedge, 8 screen, 9 at will.
- Ability bar on `Shift+1`-`0` (paged past 10): launch or recall squadrons, wing orders, shuttle, breacher, pods,
  stand down, call fire, screen me, paint, fall back, rush repairs, hold fire, cripple, withdraw, demand surrender,
  board it, field pulse (`Embodiment/HelmAbilities.h`).
- Boarding panel on `B` (chapter 03).
- Out of a fight the primary trigger is the mining beam on a hull that can mine (US-T264).
- Gunship and gate picket: fire groups select individual mounts.

Aim: FreeAim craft lead up to 180 degrees of aim; heavy fighters up to 25 degrees with 1.3x look rate; capitals none.

Status: built.

## 2.5 Launched craft cockpit

| Input | Action |
|---|---|
| Throttle | Lever, 0.5 of full a second (`FighterSeat::ThrottlePerSecond`) |
| `1` | Next guided weapon on the second trigger (missiles, torpedoes, rockets, hive); `Alt+n` picks one |
| `2` `3` `4` `5` | Wing: attack my target, cover me, form up, engage at will |
| `6` | Next subsystem or weak point of the lock |
| `7` `8` `9` `0` | Power to weapons, shields, engines, even |
| `T` | Lock the nearest hostile within 30 degrees and 15 km (`LockPickDeg`, `LockPickKm`) |
| `Ctrl` | Flares |
| `Shift+Z` | Wing menu: 1 attack, 2 disable, 3 ignore, 4 cover, 5 form up, 6 at will, 7 return to carrier |

Power: 6 pips, at most 4 to one system. Weapon rate and cooling x0.5 to 1.5; shields regrow the same way with
capacity x0.75 to 1.25 (`Embodiment/CraftPower.h`). Guns heat only for the player: `tune.guns.heatPerDamage` 0.01,
`heatCoolPerS` 0.26, `heatRecoverBelow` 0.35. Ejecting is off (US-T1152): `Shift+Y` says the pilot stays aboard.

Status: built.

## 2.6 Turret

The player lays one mount. Traverse, degrees per second (`Embodiment/MountedTurret.cpp`, `TraverseDegS`):

| Mount | deg/s |
|---|---|
| Point defence, auto turret | 120 |
| Flak | 100 |
| Autocannon, vulcan, fighter guns | 90 |
| Laser turret, phaser | 45 |
| Light railgun | 30 |
| Heavy laser | 25 |
| Plasma | 20 |
| Railgun, coilgun | 10 (gimbal 5 deg when spinal) |
| Tachyon lance | 5 |
| Other | 40 |

Status: built.

## 2.7 Station

A defence platform or gate fort in a fight. The player lays all its guns; the second trigger launches craft. A gate
fort rings its gate at 6 km (`Embodiment/StationSeat.h`). Civilian stations have no seat.

Status: built.

## 2.8 Mech

A walking war machine sent out from a capital ship or station that has repair teams
(`Embodiment/MechWalker.h`).

| Part | Figures |
|---|---|
| Size | 7.2 m high; hit radius 0.55 of height |
| Walk | 5.2 m/s forward, 2.6 back, run x1.6; turn 62 deg/s; accel 3, stop 5.2 m/s2 |
| Torso | Turns +-100 deg at 130/s; pitch -25 to 80 at 110/s |
| Cannon | 14 damage, 7 shots/s, heat 3, range 2 km, 3.5 km/s, 600 rounds |
| Missiles | 70 damage, 1.4 km/s, 8 km, 20 deg cone, salvo of 4, 0.12 s apart, 2.5 s cooldown, heat 24, 32 carried |
| Heat | Sheds 16/s; an overheated gun resumes at 40 |
| Jets | 25 m/s2 (`Space`), 6 s of fuel, refills 0.75/s |
| Landing | Safe to 30 m/s, crash at 250 m/s, damage rises with speed |
| Armour | 1400 |

Hostile guns engage it.

Status: built.

## 2.9 Repair robot

The player crawls the plating and welds with the left mouse button (`Embodiment/RepairWorker.h`). Welding is a timing
game: sweep 0.75 Hz, 0.3 quality per good hit, decays 0.1/s, stall 0.6 s; flat bonus 0.25, skill bonus up to 1.5.
Crawl 0.05 hull lengths/s, jets x2.5, reach 0.06 lengths. Teams exist only on capitals and stations.

Status: built.

## 2.10 Satellite

The player takes a satellite, points it and nudges it; it flies home when handed back
(`Embodiment/SatelliteSeat.cpp`). It has no faction. It has three jobs, each for as long as its trigger is held and each
only on what lies in its beam, 15 degrees either side of where it points and not behind the world (US-T1221,
`Infrastructure/SatelliteWork.h`):

| Job | Trigger | What it does |
|---|---|---|
| Sweep | Left mouse | Its sensors reach 5 times as far and see 3 times as finely, for the player's own picture |
| Jam | Right mouse | Every ship and craft in a fight within 50,000 km loses 40% of its accuracy, on both sides |
| Relay | Left Shift | The power that holds the biggest settlement at that world learns of every ship in the beam |

The numbers are settings (`satellites.*`). Jamming does nothing outside a fight. A lone satellite no player holds does
none of these.

Status: built.

## 2.11 Rider

`Ctrl+P` rides along in a selected ship (US-T954). The view follows; nothing writes to the simulation. A toast shows
the ship's job and phase. `P` takes the helm, `Esc` returns to the god (US-T955).

Status: built.

## 2.12 Landing and docking

| What | Rule | Status |
|---|---|---|
| Deck landing, launched craft | Line up within 0.15 km off axis, 30 deg nose, under 0.2 km/s; auto-land takes over; boost aborts; guidance from 12 km | Built |
| Deck service | `dogfight.deckService` 10 s, `dogfight.deckRearm` on, `dogfight.deckHull` 0.4 | Built |
| Launch tubes | `dogfight.launchTubes` 0 by default (US-T843) | Built |
| Station docking | `Shift+M` in the same body's neighbourhood: the port flies the hull into its berth, then opens the port screen (US-T1212, chapter 6.10); a save keeps the berth (US-T1213) | Built |
| Flying into a berth | Within `pilot.berthGuideKm` (90 km) of a station that will have the ship, the ship moves with the station and the way in to the nearest free berth is marked. Within 0.35 km of the slot, 0.2 km off the line, 30 deg of nose and `pilot.berthSpeed` (60 m/s), tractors take it in and the port opens. Works at every station with berths, not while the port flies the ship in, in a fight or in cruise (US-T1229) | Built |
| Flying a helm ship into a carrier's or station's bay | Only launched craft land on decks | Not built |
| Landing on a world | Within `pilot.landingGuideKm` (400 km) of a port on the ground that will have the ship, the ship turns with the ground and the way down to the pad is marked; gravity still pulls. Within 0.3 km over the pad, 0.8 km of its middle and `pilot.landingSpeed` (80 m/s) it settles and the port opens. The stick lifts it off. Each ringed city has a pad, and so does every colony, mine and known haven with no ring; stations have none. Seen from outside only (US-T1230) | Built |

Source: `Combat/FlightDecks.cpp` (`Capturing`, `Guidance`), `Infrastructure/BerthGuide.cpp`, `SpaceGod/UnitySpaceApp.Berth.cpp`,
`Infrastructure/LandingPorts.cpp`, `SpaceGod/UnitySpaceApp.Landing.cpp`, `SpaceGod/Views/LandingPadView.cpp`,
`SpaceGod/UnitySpaceApp.Port.cpp`.

## 2.13 Travel from the helm

| Drive | Figures |
|---|---|
| Cruise (in system) | 300 km/s to the hull's top (50 to 400 c, US-T1210), rise 1 s, clearance 1.5 s; spool 2.5 s (fighter) to 8 s (carrier) |
| Hyperlane | Strafe 750 km/s, response 0.3 s; keys `1`, `2`-`9`, `Y` back into lane |
| FTL | Align within 3 deg, hold within 8; capital drive 1 ly/day, 7 ly a jump, 6 h spool, 12 h cool; survey drive 2 ly/day, 9 ly; jump ring 1 ly/day, 5 ly, up to 3000 t, 150,000 cr |

Source: `Systems/SystemCruise.h`, `Combat/LaneFlight.h`, `Systems/CruiseDrive.h`.

Status: built.

## 2.14 Letting go

`P` hands the seat back (`SpaceGod/UnitySpaceApp.cpp`, `UnitySpaceApp.Embodiment.cpp`):

- An escort or band ship rejoins its group (US-T956).
- A laden trader flies on to its booked market.
- In a battle the crew takes the unit back. A craft makes a fresh approach and picks a new target.
- Riding a lane, the crew rides on.
- A ship ridden along and then flown goes back to riding.
- The view returns to the god's warp and the focus or viewpoint the god left.
- A self-destruct countdown is cancelled.

Self-destruct fuses: small craft 5 s, light hull 8 s, capital 15 s, station 20 s. Player only; all aboard die
(`Embodiment/SelfDestruct.h`).

## Gaps

| Gap | What it should do | Where in the code | Size |
|---|---|---|---|
