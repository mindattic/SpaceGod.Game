---
layer: design
status: living
---
# 09. Galaxy and frontier

The player starts in Sol among settled worlds and can go outward without limit: gate network, then real stars with void
stations, then systems made from seed. The farther out, the stranger and richer it gets.

Paths are relative to `Cpp/Source/SpaceGodCore/` unless they start with `SpaceGod/`, `Shared/`, `docs/` or `tools/`.

## 9.1 Sol

For the player: the real solar system on 1 January 3026, with bodies where they would be.

Content (`BodyCatalog.cpp`):

- Sun, Mercury, Venus, Earth, Moon, Mars, Ceres, Jupiter, Saturn, Uranus, Neptune, Pluto, Eris.
- Phobos, Deimos, Io, Europa, Ganymede, Callisto, Enceladus, Titan, Miranda, Titania, Oberon, Triton, Charon.
- Asteroids Psyche, Lutetia, Ida, Hektor, Patroclus, Eurybates.
- A main-belt field of about 111000 real asteroids from a JPL Small-Body Database query
  (`Shared/Plugins/SpaceGodRender/Content/Resources/Data/asteroids.bytes`; typical albedo 0.14).

Ephemeris: planets and small bodies follow two-body Kepler propagation of JPL elements. The Moon uses lunar theory
(ELP-2000/82, Meeus chapter 47), good to a few hundredths of a degree. A new game may start between 1900 and 3100.

Settlements: chapter 08, 8.3.

Status: built.

## 9.2 The running systems

For the player: fourteen systems with people, economies and navies.

`Systems/Galaxy.cpp` (`CreateDefault`, seed 1977): Sol; Alpha Centauri (hand built: A, B, Proxima and planets; stations
Rigil Gate, Toliman Forge, Blackhollow); Barnard's Star, Luhman 16, Wolf 359, Lalande 21185, Sirius, Epsilon Eridani,
Ross 128, Epsilon Indi, Tau Ceti, GJ 1061, Luyten's Star, Teegarden's Star.

Ten more real stars are unsettled frontier systems that a new gate can open (`Systems/FrontierSystems.cpp`): WISE 0855,
Gliese 65, Ross 154, Ross 248, Gliese 887, 61 Cygni, Procyon, Struve 2398, Groombridge 34, DX Cancri.

Status: built.

## 9.3 How systems connect

For the player: jump gates and hyperlanes between settled systems; a ship's own FTL to everywhere else.

Gate network (`Systems/GateNetwork`): each system links to its 2 nearest neighbours within 7 ly, plus a spanning tree and
void bases. Gates have 2 forts. Forcing a gate takes 6 days. A crossing takes 6 hours plus 2 hours per ly.

| Jump gate | Value |
|---|---|
| `RadiusKm` | 5000 |
| `ActivationRangeKm` | 300 |
| `ArrivalInsetKm` | 150 |
| `ApproachInsetKm` | 600 |
| `OperationalIntegrity` | 0.5 |

Hyperlanes (`Systems/Hyperlanes.h`): cruise 12000 km/s, keep out 0.3 AU from a sun, longest ride 5 days, 6 to 240 rings
at 2e6 km spacing.

FTL settings (`Systems/FtlRules.cpp`): `ftl.wellGravity` (1.5 mm/s2, 0.1 to 20: the pull above which a drive drops out),
`ftl.spoolScale` (1, 0 to 4; a capital drive's rated spool is six hours), `ftl.cooldownScale`, `ftl.fuelScale`,
`ftl.crossingSpeedKmS`. A rogue planet's well also pulls a group out of FTL. How each hull class crosses the stars
(own drive, carried or clamped) is in `docs/SHIP_ROSTER.md`.

New gates: chapter 07, 7.7.

Status: built.

## 9.4 Real stars beyond

For the player: the real neighbourhood out to 100 ly, charted or waiting to be discovered.

- About 100 catalogue stars are compiled in (`Systems/CatalogueStars.cpp`, `ChartedToLy` 100, U.SPC-T454). The sphere
  within 20 ly (`RadiusLy`) and 3 ly round each star are kept clear of invented ones. Each is built as a star, its confirmed
  planets and a habitat.
- 77 confirmed planets round 33 of those stars (US-T1240, `Systems/CataloguePlanets.cpp`), with the NASA Exoplanet Archive's
  orbits, masses and radii as read on 22 December 2026. Planets the archive calls controversial are left out, and so are
  those of Gliese 667 C, whose star is not modelled. Their moons are made up (9.5): none has been seen.
- Stars within 21 ly are known from the start (`StarDiscovery::KnownToLy`). Farther ones are discovered when a lookout
  comes within `simulation.discoveryRangeLy` (7 ly, 1 to 20). The first find by the player's hull is survey data.
- Void stations join real stars by legs of at most 7 ly with 1 ly clear (`VoidStations`).

Status: built.

## 9.5 Procedural systems

For the player: keep flying and there is always another system, named "SGC XXXX-XXXX". The same seed gives the same sky.

Rules (`Systems/ProceduralSystems`, `GalacticFrame`, US-T1028):

| Constant | Value |
|---|---|
| Cell size / most per cell | 10 ly / 400 |
| Sun to galactic centre / height | 26673 ly / 68 ly |
| Local density | 0.0032 per cubic ly |
| Disc scale length / height | 8480 / 980 ly |
| Disc radius / edge fade | 50000 / 2000 ly |
| Bulge density / scale | 0.1 / 1500 |

There are no spiral arms. Systems are made on demand and not counted in advance.

Star classes: M 73%, K 12%, G 7%, F 3%, A 0.6%, B 0.13%, white dwarf 5%, L 1.27%.

Planets: Poisson mean 2.6 (0.6 around white dwarfs, 0.5 below 0.08 solar masses, 1.5 above 2). Orbits are spaced 1.4 to 3
times apart, inside 200 AU. 60% are 0.1 to 5 Earth masses, 25% are 5 to 50, 15% are 50 to 3000. A belt has a 15% chance.
There are no settlements and no gate.

Moons (US-T1239, `ProceduralSystems::AddMoons`, numbers in `MoonTune`). Each planet draws its moons from a stream of its own,
so the stars and planets are what they were:

| Planet | Mean | Most | A moon's share of its planet's mass |
|---|---|---|---|
| Rocky, under 8 Earth masses | 0.55 | 2 | 0.0002 to 0.015 |
| Ice giant, 8 to 50 | 2 | 5 | 1e-6 to 8e-5 |
| Gas giant, over 50 | 4.5 | 8 | 1e-6 to 8e-5 |

A moon orbits past 4 planet radii and inside 0.3 of the planet's Hill sphere and 90 radii, so a planet close to its star keeps
none. Its period follows from the two masses, and it shows its planet one face. Where sunlight is under 0.15 of Earth's it
is icy. Each is named after its planet with a Roman numeral, and can be scanned, surveyed and orbited like any body. A
system saved before moons were modelled keeps none. The hand-built systems of 9.2 have none either: no moon of a real planet
there has been confirmed.

Streaming:

| Setting | Default | Range |
|---|---|---|
| `streaming.chartRadiusLy` | 20 | 5 to 60 |
| `streaming.systemRadiusLy` | 3 | 0 to 12 |
| `streaming.maxChartedStars` | 400 | 50 to 3000 |

Explore step 0.25 ly; forget margin 5 ly.

Status: built.

## 9.6 The frontier

For the player: past 50 ly the chart thins and odd systems appear. Full reference: `docs/Frontier.md`.

| Distance from Sol | Name |
|---|---|
| to 50 ly | known space |
| 50 to 100 | near frontier |
| 100 to 200 | far frontier |
| 200 to 400 | deep frontier |
| past 400 | the wilds |

- Depth rises from 0 at 50 ly (`StartLy`) to 1 at 400 ly (`FullLy`).
- Chance of an odd system: 0.06 + 0.5 x depth, capped at 0.6.
- Chart reach shrinks to `chart x (1 - 0.7 x depth)`, never under 5 ly.
- A phenomenon is revealed within 2e7 km or 6000 radii.

| Phenomenon | Weight | Survey value (cr) |
|---|---|---|
| Binary | 18 | 35000 |
| Trinary | 6 + 4d | 70000 |
| Brown dwarfs | 8 | 50000 |
| White dwarf | 9 | 60000 |
| Nebula | 10 | 50000 |
| Comet cloud | 9 | 45000 |
| Wanderers | 10 | 55000 |
| Pulsar | 2 + 8d | 120000 |
| Black hole | 1 + 6d | 200000 |
| Rogue | 4 + 4d | 90000 |
| Relic | 0.5 + 5d | 250000 |

(d = depth.) The Exploration map draws the bands as rings. Test command: `sg.Frontier [shot][salvage][quit]`.

Status: built.

## 9.7 Relics

For the player: find an old structure, cut pieces from it, sell them (US-T1017, `Systems/Relics.h`).

- Approach line 20000 km; salvage within 5000 km, matched to 50 m/s; each cut takes 20 s.
- A relic yields 2 to 8 pieces, more with depth.
- Plate 40000 cr, shard 70000, archive core 150000, drive fragment 220000.
- Sell at a settlement of 20000 or more people; a fence pays 50% at a haven and 80% at a black-market station. Selling
  adds 2 trade standing.
- Relic chains (US-T1242, `Lore/RelicChains.cpp`). The first piece cut from each new relic is also a reading. Three
  readings make a chain, and there are three chains, read in order: The Long Road, The Listening Rings, The Closed Gate.
  Each reading names the nearest uncut relic within 60 ly and puts it on the charts. The text is kept in the Encyclopedia
  under Lore.
- The last reading of a chain fits a part to the hull: a relic drive (4 ly a day, 15 ly a jump, on any hull), a relic ear
  (sensors reach 50% farther), a relic lance coil (the hull's weapons do 25% more). A part is lost with its hull. Any
  shipyard copies the known parts onto the next hull the player flies there.

Status: built.

## 9.8 Exploration and survey

For the player: what you find is data in the hull. Sell it at a market (M). Selling charts maps for that faction.

Rules (`Systems/Exploration`, US-T260):

| Find | Value (cr) |
|---|---|
| Star | 50000 |
| Planet / dwarf / moon / asteroid | 20000 / 12000 / 8000 / 4000 |
| Sight | 30000 (ark 60000, arch 45000, lantern 35000, glass 30000, fountain 25000, other 20000) |
| Anomaly | 25000 |
| Graveyard | 30000 |
| Phenomenon | 60000 |

Value is multiplied by 1 + max(0, ly - 21) / 7. A survey needs 100000 km or 12 radii. Buyers are settlements of 20000 or
more. A star gives 15 XP, other finds 5.

The discovery log (Shift+O, US-T259) lists everything found, with Select, Focus and Plot course.

Status: built.

## 9.9 Sights, wrecks, graveyards and deep space

For the player: the space between stars holds things worth stopping for.

Void sites (`Systems/VoidSites.cpp`): drifting asteroids (stony clump, loose rubble, metal dense, ice), assay camps,
cracked planetoids, sights (crystal moonlet, frozen fountain, derelict ark, stone arch, lantern), nebulae with pirate
havens, megastructures and graveyards.

Graveyards (`Systems/Graveyards.cpp`, US-T131, T85): hulks and derelict stations become real wrecks when the player's hull
arrives. Wolf 359 always holds the Wolf 359 Muster and the Unison cube.

Space features: nebulae and ice clouds (mask 0.12, fly-in 4000 km, ping 40000 km in a nebula).

Battle wrecks last 21 days by default (`Combat/Wreck.h`).

Deep space (`Systems/DeepSpace.h`, `DeepSpaceLife.h`, U.SPC-T421): step 0.05 days, 200 events, 400 objects, routes up to
60 ly with 6 things each. Objects include wrecks, derelicts, rogue planets, ice bodies, relays, listening posts and
missing ships. A nebula cuts sensor range to 0.1. Encounters: FTL interdiction, cruise meeting, wreck salvage (parts
40000 cr), survey finds (0.5 day), ice refuelling (1 day, below half fuel), distress calls (0.1 a day, 4000 cr a soul,
0.2 chance of a lure), outposts and route ambushes.

Anomalies near the player (`Events/EventDirector.cpp`):

| Anomaly | Value (cr) | Also yields |
|---|---|---|
| Ghost transponder | 120000 | |
| Venting ice fragment | 60000 | He3 |
| Lensing ripple | 220000 | |
| Silent pod | 40000 | Platinum |
| Old probe | 150000 | Electronics |

Other opportunities: distress, derelict, wreck, pirate ambush, escort, bounty.

Status: built.

## 9.10 Resources in space

For the player: mine by hand, or watch and raid the industry that does.

| Source | Rules | Constants |
|---|---|---|
| Hand mining | `HandMining` | cone half angle 12 deg; at most 0.05 of a vein; field ore 0.03; jump cooldown 1 day |
| Belt mining | `BeltMining`: operations, convoys, megastructure projects | per day: convoy theft 0.005, warehouse raid 0.0008; raid share 0.35; convoys 0.1 AU a day |
| Gas harvest | `GasHarvest`: platforms and tankers | tank 9000, load 4000; per day: platform raid 0.006, tanker raid 0.008; rebuild 18 days; owner share 0.5; 45000 per orbit |

Status: built.

## 9.11 Galaxy map and system map

For the player: see what is known, not what is true. News arrives late.

- Modes: Political, Trade, Exploration, Danger, Society, Opinion (US-T262, T319, T979).
- Find (US-T306), pins (US-T377), command and diplomacy panels, dashed gate works, pirate activity, trade flow over 60
  days.
- Rules: `Information/GalaxyMap.h`; screens `SpaceGod/UI/GalaxyMapScreen*.cpp`.
- System map: Shift+[.

Status: built.

## 9.12 Colonies beyond the gates

For the player: the frontier fills. Powers with people to spare settle discovered stars that no gate leads to, and their
colony ships can be met, robbed and lost out there (US-T1241, `Systems/InterstellarColonisation.h`).

- Every 90 days the nearest charted star to a crowded port is looked over. A star with nowhere to live is passed over for
  good. An undiscovered star is never picked.
- The colony ship is a freighter fitted with a capital drive for 100 million cr on top of the founding cost. It flies out,
  crosses open space and lands as any other colony ship does. If the site is taken, it flies home the same way.
- A settled system runs for good, so there is a limit. A gate can be built to it later as to any system.

| Setting | Default | Range |
|---|---|---|
| `strategy.driveColonies` | on | |
| `strategy.driveColonyReach` | 20 ly | 5 to 100 |
| `strategy.driveColoniesMost` | 8 systems | 0 to 60 |

The Bench has none (`StrategicCommand::PowersAct`).

Status: built.

## Gaps

None from the build list. US-T1241 closed the last.
