---
layer: design
status: living
---

# 03. Combat

Fights happen in the running universe between hulls, small craft and armed stations. The player can watch, or take any
seat in one (chapter 02). Paths below are under `Cpp/Source/SpaceGodCore/Combat/` unless given. Figures are code
defaults; every weapon figure is further scaled by the settings in 3.14.

## 3.1 How a battle runs

- Units are of three kinds: ship, platform (defence platform or gate fort) and fighter (`Battle.h`, `UnitKind`).
- A battle steps every unit: think, move, fire, then missiles, mechs, rounds, mines, decoys, boarding and surrenders
  (`Battle::Step`).
- Two sides. A battle ends when nobody can fight on, and no boarding, craft or surrender is pending, or after 4 hours
  (`Battle::CheckOver`, `MaxSeconds`).
- Fights the player is not looking at may run in coarse 15 s steps (`CoarseStep`).
- The player starts a fight anywhere by locking and firing (US-T957), or joins one with `B` or a seat.
- A hull past `battle.escapeKm` (55) has left.

Status: built.

## 3.2 Weapons

`CombatSpecs.cpp` (`WeaponSpec`), `EnergyWeapons.cpp`, `SpinalMounts.cpp`, `TachyonLances.cpp`, `AlphaStrike.cpp`.
Range km, damage per hit, cooldown s. Accuracy is the base hit chance.

| Weapon | Range | Damage | Cooldown | Accuracy | Ammo / salvo | Speed km/s | Notes |
|---|---|---|---|---|---|---|---|
| Laser turret | 16 | 45 | 3 | 0.8 | - | beam | |
| Heavy laser | 24 | 190 | 9 | 0.72 | - | beam | |
| Point defence | 3.5 | 10 | 0.35 | 0.5 | - | beam | Shoots missiles and craft |
| Fighter guns | 1.6 | 14 | 0.3 | 0.55 | - | 3.5 | |
| Autocannon | 1.6 | 14 | 0.3 | 0.55 | - | 3.5 | |
| Auto turret | 1.8 | 9 | 0.25 | 0.6 | - | 3.5 | Fires by itself |
| Vulcan cannon | 1.2 | 5 | 0.06 | 0.45 | - | 3.2 | 1 s spin-up |
| Light railgun | 6 | 80 | 2 | 0.85 | - | 9 | |
| Railgun (turret) | 30 | 260 | 12 | 0.85 | - | 14 | |
| Spinal railgun | 50 | 900 | 30 | 0.9 | - | 22 | 10 deg cone; fixed down the keel |
| Spinal coilgun | 44 | 520 | 15 | 0.85 | - | 14 | |
| Spinal plasma | 22 | 1800 | 40 | 0.8 | - | bolt | Falls to 35 percent at full range |
| Tachyon lance | 60 | 650 | 60 | 0.95 | - | instant | Draws power from shields |
| Phaser, lance | 20 | 100 | 5 | - | - | beam | Hull burning |
| Phaser, sweep | 6 | 16 | 0.5 | - | - | beam | Fighters and missiles |
| Plasma cannon | 9 | 480 | 10 | - | - | bolt | Falls to 20 percent at full range |
| Flak cannon | 5 | 30 | 0.8 | 0.6 | burst 0.4 km | - | Screen |
| Missile launcher | 40 | 260 | 24 | 1 | 16 / 2 | 1.4 | Guided |
| Dogfight missile | 3.5 | 70 | 3 | 1 | 2 / 1 | 1.1 | Seeks small craft |
| Bomber torpedo | 4 | 420 | 40 | 1 | 2 / 1 | 0.9 | |
| Heavy torpedo (tube) | 32 | 900 | 45 | 1 | 6 / 1 | 1.0 | |
| Antimatter torpedo | 20 | 1600 | 35 | 1 | 4 / 1 | 1.3 | |
| Frigate anti-ship missile | 50 | 300 | 30 | 1 | 24 / 2 | 1.6 | |
| Frigate magazine torpedo | 20 | 1600 | 35 | 1 | 8 / 1 | 1.3 | |
| Interceptor missile | 14 | 80 | 3 | 1 | 20 / 1 | 3.2 | Screen |
| Hive missile | 8 | 24 | 10 | 1 | 4 / 1 | 1.3 | Splits into 8 after 1 s |
| Rocket pod | 3 | 45 | 2.5 | 1 | 24 / 4 | 2.4 | Unguided |
| EMP launcher | 5 | 0 | 18 | 1 | 4 / 1 | 1.6 | 8 s stun, 0.5 km radius |
| Mine layer | blast 0.6 | 300 | 3 | 1 | 6 | - | See 3.6 |
| Flares | - | - | 2 | - | 5 | - | Decoy |
| Boarding pods | 10 | 60 | 50 | 1 | 6 / 2 | 0.8 | 12 marines a pod |

Weapon families set how a hit lands (`WeaponSystems.cpp`):

| Family | vs shield | vs hull | Armour ignored |
|---|---|---|---|
| Laser | 1.35 | 0.8 | 0 |
| Plasma | 0.65 | 1.4 | 0.1 |
| Missile | 1.0 | 1.1 | 0 |
| Torpedo | 0.75 | 1.35 | 0.3 |
| Railgun | 0.7 | 1.15 | 0.6 |
| Flak | 0.6 | 1.0 | 0 |
| Kinetic | 0.85 | 1.0 | 0.15 |
| Tachyon lance | 1.15 | 1.0 | 0 |

Every gun aims inside its own fire cone (`FireCones`). Gun gimbals are 12 deg, spinal railgun 5 (`Gunnery.h`).
Nanite repair and broadcast array are modules, not weapons.

Status: built.

## 3.3 Hulls

Battle figures per hull (`CombatSpecs.cpp`). Speed km/s and turn deg/s here are the AI's; piloted figures are in
chapter 02.

| Hull | Length km | Hull | Shield | Regen | Armour | Speed | Turn | Crew | Armament |
|---|---|---|---|---|---|---|---|---|---|
| Carrier | 3.2 | 26000 | 11000 | 75 | 6 | 0.07 | 4 | 3800 | 2 laser, 2 missile, 4 PD, antimatter, pods, 3 hangars |
| Battleship | 2.4 | 30000 | 13000 | 90 | 10 | 0.09 | 5 | 2400 | 3 heavy laser, 2 laser, 2 missile, 4 PD, 2 tube, antimatter, spinal rail and coil |
| Gate breaker | 2.0 | 34000 | 12000 | 80 | 14 | 0.075 | 4.5 | 2200 | 8 plasma, 4 PD, pods, hangar |
| Command cruiser | 1.6 | 17000 | 9000 | 70 | 7 | 0.12 | 7 | 1400 | 2 laser, 2 missile, 4 PD |
| Cruiser | 1.2 | 13000 | 6000 | 54 | 6 | 0.14 | 8 | 900 | 2 laser, 2 missile, 2 PD, tube, pods |
| Destroyer | 0.45 | 5500 | 2500 | 30 | 3 | 0.24 | 14 | 280 | rail, missile, 2 PD, 2 flak, interceptor, pods |
| Frigate | 0.32 | 2600 | 1400 | 20 | 1 | 0.38 | 20 | 120 | 4 missile, 2 antimatter, 2 PD |
| Corvette | 0.22 | 3200 | 1500 | 20 | 3 | 0.30 | 18 | 70 | light rail, 2 laser, missile, 2 PD |
| Freighter | 0.6 | 4500 | 750 | 9 | 0 | 0.05 | 3 | 40 | none |
| Ore hauler | 0.3 | 6500 | 500 | 6 | 4 | 0.04 | 3 | 30 | none |
| Lane tender | 0.26 | 3400 | 1500 | 16 | 3 | 0.2 | 12 | 30 | none |
| Explorer | 0.22 | 2600 | 1600 | 20 | 2 | 0.3 | 20 | 40 | autocannon, PD |
| Ore tug | 0.2 | 5000 | 400 | 5 | 6 | 0.05 | 4 | 12 | none |
| Gunship | 0.14 | 2600 | 1100 | 16 | 10 | 0.3 | 20 | 8 | light rail, 2 laser, PD, missile |
| Bomber | 0.14 | 3200 | 1100 | 14 | 3 | 0.26 | 18 | 3 | 2 tube, autocannon, PD |
| Gate picket | 0.12 | 1500 | 1100 | 16 | 1 | 0.3 | 22 | 14 | autocannon, PD |
| Assault shuttle | 0.12 | 3000 | 900 | 10 | 4 | 0.22 | 14 | 2 | PD; 24 marines |
| Capture tug | 0.12 | 2600 | 220 | 4 | 4 | 0.07 | 6 | 8 | none |
| Fighter | 0.1 | 1800 | 700 | 12 | 1 | 0.32 | 26 | 2 | 2 autocannon, missile |
| Courier | 0.08 | 1300 | 600 | 12 | 0 | 0.35 | 30 | 6 | autocannon, EMP |
| Recon | 0.08 | 900 | 500 | 12 | 0 | 0.36 | 30 | 2 | autocannon |
| Interceptor | 0.07 | 1100 | 450 | 10 | 0 | 0.36 | 32 | 1 | 2 autocannon, missile |
| Defence platform | platform | 21000 | 11000 | 66 | 8 | 0 | 0 | 220 | 2 heavy laser, 2 missile, 4 PD |

Craft that fly from a carrier are smaller designs of their own (`Dogfighting.cpp`, `FighterCraft`):

| Craft | Hull | Shield | Armour | Speed | Turn | Weapons |
|---|---|---|---|---|---|---|
| Interceptor | 175 | 75 | 0 | 0.49 | 150 | 2 guns, 1 missile rack, flares |
| Fighter | 250 | 110 | 0.5 | 0.45 | 125 | 2 guns, 2 racks, flares |
| Heavy fighter | 350 | 150 | 1 | 0.42 | 112 | 2 guns, 2 racks, flares |
| Bomber | 325 | 125 | 1 | 0.36 | 100 | 1 gun, torpedo, flares |
| Recon fighter | 160 | 100 | 0 | 0.48 | 138 | 1 gun, flares, jammers |
| Assault shuttle | 200 | 70 | 2 | 0.2 | 60 | flares |

Status: built.

## 3.4 Damage model

What happens to one hit (`Battle::ApplyDamage`):

1. Difficulty and `combat.weaponDamage` scale it.
2. The shield field over the patch struck takes it. Shields are emitters on the hull, not facing arcs
   (`ShieldEmitters`). The weapon family sets how fast the field drains.
3. What gets through is scaled vs hull. A weak point struck from its open side multiplies it.
4. On a capital: brace cuts it, and a slanted hit meets thicker armour (`ArmourAngling`).
5. Armour is subtracted; at least 15 percent always gets through. `combat.hullStrength` divides.
6. A hit on a subsystem puts 65 percent into the mount and the rest into the hull. A buried bridge takes less.
7. The hull section struck may tear away with its modules (`ModularHull`, `SectionColliders`).

| Rule | Value | Source / setting |
|---|---|---|
| Shield regen delay after a hit | 8 s | `shield.regenDelay` |
| Gunners go for the weakest field | 2 | `shield.focusFire` |
| Brace | 0.5 reduction, 3 s, 12 s cooldown | `broadside.brace` |
| Angling | strength 0.4, up to 3x thickness | `broadside.armourAngling`, `maxObliquity` |
| Torpedo on a capital's bare hull | x3 | `dogfight.torpedoBareHull` |
| Weak point damage | x1 of the point's multiplier | `dogfight.weakPointDamage` |
| Reactor destroyed | Hull destroyed | `ApplyDamage` |
| Hangar destroyed | 6 craft lost | `ApplyDamage` |
| Bridge destroyed | Accuracy x0.6, slower retargeting | `Battle::Fire` |

Subsystems: each has hit points (base x3 for most mounts) and stops working when destroyed (`SubsystemDef::BaseHp`):
engines, shield emitters, bridge, hangar, reactor, radiators and every weapon.

Heat: big ships build heat from guns and engines; past `heat.throttleAt` 0.6 the guns slow to as little as 0.15, and
crew and systems burn (`Radiators`; `heat.sinks` 90 s).

Collisions: hulls push apart and both take damage on the section struck (US-T177).

Status: built.

## 3.5 Missiles, decoys and point defence

- A lock takes 1.5 s inside a 4 deg cone and holds to 35 deg; head-on targets take longer (`missiles.headOnLock`
  1.8). The tone quickens as it builds (`Gunnery`).
- Point defence, flak and interceptor missiles engage incoming rounds. Flak bursts; interceptors hunt
  (`ScreenWeapons`; `weapons.interceptorReliability` 0.85, `flakBurst` 1, `antimatterToughness` 60).
- Flares last 4 s, reach 3 km, and seduce a missile with chance `dogfight.countermeasures` 0.65; torpedoes far less.
  AI throws them when a missile is within 2.2 km.
- Warnings on screen name the threat: MISSILE, EMP or TORPEDO.

Status: built.

## 3.6 Mines and EMP

- A mine arms after 1.5 s, lasts 240 s, trips at `battle.mineTriggerKm` 0.12 and blasts with falloff over 0.6 km.
  `Ctrl+M` lays one.
- A mine has 20 hit points (`battle.mineHp`). Point defence shoots the nearest hostile mine in reach when no missile is
  coming in, flak bursts hurt every mine in them, and a gun laid by hand breaks one its shot passes within
  `battle.mineHitKm` (0.03). A broken mine does no harm. Warship crews steer round mines `battle.mineAvoidKm` (0.6)
  outside their trigger; dogfighters do not (US-T1198).
- EMP stuns every enemy in radius: no guns or drive, and shield fields halve. The time shortens for hulls over 200 m.

Status: built.

## 3.7 Fire control and fleet command

Capitals (`Broadsides`): each gun fires at will, holds, joins a volley or chains. The captain chooses focus or spread
fire, braces, sets the damage control focus and orders a formation (line ahead, abreast, echelon, wedge, screen, at
will). AI captains use the same commands (`broadside.aiVolleys`, `aiFocusFire`).

Command ships (`FleetCoordination`, `command.*`): within 20 km, better accuracy (0.08 per computer), faster
retargeting, a shared sensor picture and focused fire. Losing the command ship costs 0.2 accuracy for 90 s.

Electronic warfare (`ElectronicWarfare`, `dogfight.jam*`, `paint*`): recon fighters jam (0.3 accuracy within 8 km) and
paint targets (guidance x2.5 within 12 km).

A helm can also call: fire on my target, screen me, paint, fall back, rush repairs, hold fire, cripple, withdraw,
demand surrender.

Status: built.

## 3.8 Enemy AI

| Level | Behaviour | Source |
|---|---|---|
| Target choice | Nearest, adjusted for command ships, called targets, prizes, roles; keeps its mark unless a rival is clearly better (0.7) | `Battle::PickTarget` |
| Fighters | Merge, break, extend; reaction and aim error per pilot | `Battle::Dogfight`, `DogfightManeuvers` |
| Fighter roles | Interceptors screen bombers; bombers run torpedoes; recon stands off | `Fighters`, `Choreography` |
| Capitals | Turn to the bearing with most guns, show fresh shields | `BroadsideFacing`, `CapitalManeuver` |
| Frigates | Hold the salvo, loose it, run out 32 km | `AlphaStrike`, `frigate.*` |
| Squadrons | Lead and wingmen in squadrons of 6: interceptor, fighter, bomber, heavy | `FighterAI`, `CarrierWings` |
| Raiders | Rob before they kill; leave when the take is done | `RaidDoctrine`, `Pursuit` |

Retreat: a ship runs if it is a merchant, under 25 percent hull, unarmed and unable to board, or if after 120 s its
side is under 22 percent of the enemy's strength (`Battle::Think`, `Routed`). Running means spooling a jump that
enough damage to hull or drive cancels (`EscapeJumps`, US-T98).

Morale (`Morale.cpp`): pressure = (0.55 damage + 0.45 outgunned) / resolve. Resolve: pirates 0.55, military 1.35,
others 0.5, times crew morale. A hull needs at least 0.2 damage toll before it can strike its colours.

Surrender: the captor picks 1 demand cargo, 2 take the ship, 3 let go. The player gets 15 s, the AI 4 s. Pirates take
cargo 85 percent of the time.

Difficulty (`../Difficulty.cpp`), applied to hulls the player holds: Story halves incoming damage, fire accuracy 0.6,
lock time x2, pilot reaction x1.6; Hard is damage x1.5, accuracy x1.3, lock x0.6, reaction x0.65. Also Normal and
Custom.

Status: built.

## 3.9 Carriers

- A carrier's wing is real ships in its hangar (U.SPC-T526). Damage carries over until a yard mends it; losses are
  gone until built.
- Launch needs a standing hangar. Recon launches last and keeps to itself.
- Craft land on flight decks, are serviced and relaunch (chapter 02, 2.12).
- Stranded craft find another deck or port (`StrandedWings`).

Status: built.

## 3.10 Boarding and capture

Ways aboard: boarding pods (once shields on a hull are nearly down), a hull's own approach and latch, assault shuttles
(`war.shuttleTeam` 24, `shuttleLatch` 12 s, `shuttleRange` 40 km), Breacher rounds (`war.breacherTeam` 70,
`breacherReady` 120 s, `breacherRange` 15 km). An AI hull needs 15 marines available to try.

The fight runs compartment by compartment (`Boarding.cpp`):

| Rule | Value |
|---|---|
| Lethality | 0.012 |
| Defender advantage | x1.4 |
| Bridge and engineering fortified | x1.6 |
| Vented compartment defence | x0.7 |
| Crew fighting strength | 0.15 |
| Capture | Boarders hold both bridge and engineering |

The player commands either side on `B`: auto, push to an objective, hold, or go over the hull (US-T82; 60 s walk).
Allies share a prize (`PrizeSettlement`). Stuck pods left adrift can be salvaged (`DriftingRounds`).

Status: built.

## 3.11 Damage control and repair

| Who | What | Limit |
|---|---|---|
| Damage control teams | 1 per 250 crew, up to 8, 1.5 hp/s each; focus balanced, weapons, shields or engines | Mounts to 85 percent (`broadside.damageControl`) |
| Emergency repair | Brings back shot-away emitters and mounts | Returns at 0.3 health (`broadside.restoredHealth`) |
| Rush repairs (helm call) | Faster work, guns reload at half speed | |
| Nanite module | 0.4 percent of hull, sections and mounts a second | Hull to `nanite.hullCap` 0.75 |
| Repair robot | Player welds (chapter 02) | |
| Port yard, player | Itemised quote: hull, mounts, shields, munitions, propellant | Needs stock and credits (`PortRepairs`) |
| Navy and pirate refit | Own-port resupply; yard repairs, rearms, replaces marines and craft | Treasury and stock (`War::Refit`) |

Status: built.

## 3.12 Resolution and write-back

When a battle ends (`War::Resolve`):

- Hull, mount and section damage, rounds and losses stay on each ship.
- Dead platforms are struck off. Boarders on hulls not taken are gone.
- Pirate winners haul 60 percent of a dead trader's cargo, less what was already taken. Wrecks remain to salvage.
- Captured hulls go to the captor or are shared.
- Survivors resume their schedules; losers withdraw for 6 days. A navy may trail raiders home.
- Wings are recovered. Escape pods drift for 10 days of air and are rescued, ransomed, taken prisoner or lost
  (`Crews`).
- The log records the winner and losses.
- A fight the player flew in moves both sides' crew morale and the pilot's standing (US-T809,
  `TacticalWriteBack`): won +0.03 morale and +2 standing, +0.5 a hull killed, +0.1 a craft, +1.5 a capital.

Status: built.

## 3.13 Feedback

`Cpp/Source/SpaceGod/UI/Hud.Hits.cpp`, `Audio/CombatSounds.cpp` (US-T257).

| Event | Player sees or hears |
|---|---|
| Hit | Four ticks round the reticle; a broken ring on a shield hit; 0.22 s. Toggle: hit markers option |
| Kill or disable | Callout, mark, sound, feed line |
| Feed | Up to 5 lines, 5 s |
| Incoming hit | Direction arc, 1.4 s; edge pulses for shield down and hull under 25 percent |
| After the fight | After-action card with a timeline of up to 16 moments (US-T303, US-T364) |
| Effects | Beams, rounds, shield patches, impacts, section loss, explosions, mine, EMP and flak bursts, sounds per weapon |

Camera shake: `CameraShake` player option.

Status: built.

## 3.14 Stations and balance

Only defence platforms and gate forts fight and can be destroyed (`War.cpp`, `AddPlatform`, `AddFort`). A
settlement's platforms join a battle at its body. Shipyards, factories, habitats and other stations are not battle
units. A siege of a settlement counts days only while it has no platforms, no battle and no guard (`War::Sieges`); a
haven falls to an assault order (`War::AssaultHaven`).

Balance rules:

- AI and player use the same weapon, damage and morale rules. Player-only: gun heat, reactor split, difficulty.
- Mounts, cargo and damage persist; nothing respawns free.
- Multipliers, all 1 by default: `combat.weaponDamage`, `weaponRange`, `rateOfFire`, `projectileSpeed`,
  `shieldStrength`, `shieldRegen`, `hullStrength`.
- Fleet makeup: `patterns.wealth` 25, `patterns.spread` 0.5, `patterns.lanceShare` 0.25.

Status: built, apart from the items below.

**A port's stations fight and fall (US-T1228).** Shipyards, factories, habitats and depots stand in any fight that reaches
them, with a hull, shields, point defence, a few laser turrets and a garrison. A navy at an enemy's world with nothing else
to fight falls on its stations, and the fight is held at the station. At a helm, select an enemy's station and pull the
trigger within reach.

- Hurt, a station works less. Below 12% hull it stops.
- Stopped, it can be boarded. The captor holds it: it flies the captor's livery and pays the captor, not its port. It goes
  home when it is retaken, when peace is made, or after a while with no warship of the captor's over it. Pirates strip it
  and leave it dead.
- Destroyed, it is a dark wreck in its orbit until its port has paid to rebuild it.
- A port loses its yard's hulls, a share of its factory's industry, a share of all industry with a habitat, and part of its
  propellant storage with a depot. Ships cannot berth at a wreck or a held station.

It is on by default (Settings > Simulation, "Stations fight and fall"), with the shares, prices and days beside it. Only the
game turns it on: the balance bench runs without it. Gateways, relays, real spacecraft and stations at Lagrange points stay
out of fights, and a station's own guns cannot be taken over by hand as a defence platform's can.

## Gaps

| Gap | What it should do | Where in the code | Size |
|---|---|---|---|
