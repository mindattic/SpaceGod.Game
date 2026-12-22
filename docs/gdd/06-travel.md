---
layer: design
status: living
---
# 6. Travel

Status: built. The gaps are listed at the end.

The player crosses a system by cruise drive or hyperlane and reaches other stars by jump gate or FTL drive. AI ships
use the same gates and lanes, on the sim clock.

Code: `Cpp/Source/SpaceGodCore/{Hyperlanes,Trajectories,Fleet,SimClock,ScaleModel}`, `Systems/`, `Combat/`;
UI `Cpp/Source/SpaceGod/UnitySpaceApp.{Cruise,Lanes,Ftl,Course,Tractor,Port}.cpp`.

## 6.1 Controls

| Action | Key |
|---|---|
| Thrust, strafe, rise | W S, A D, Q E |
| Tactical cruise (hold) | J |
| Cruise drive: spool, drop out | Shift+J |
| Lane: come off / carry on | 1 / 2-9 |
| Lane: surge / drop out | Shift / Ctrl |
| Back into a lane | Y |
| Activate a gate | Y |
| Plot an FTL course / clear | PgDn, PgUp / Del |
| FTL spool | Enter |
| FTL autopilot | End |
| Galaxy map / system map | `[` / Shift+`[` |
| Dock | Shift+M |
| Time warp slower, faster, pause | `,` `.` Space |

## 6.2 Speeds at the helm

| Hull | Top km/s | Cruise multiplier / ramp s | Acceleration for AI trips, g |
|---|---|---|---|
| Courier | 0.52 | 10 / 1.2 | 1.2 |
| Destroyer | 0.24 | 7 / 3.5 | 0.3 |
| Freighter | 0.18 | 8 / 6 | 0.06 |
| Miner | 0.16 | 8 / 3 | 0.06 |
| Cruiser | 0.14 | 6 / 4 | 0.3 |
| Carrier | 0.07 | 5 / 5 | 0.3 |

Handling numbers are in `Combat/ShipCatalog.cpp`, accelerations in `Ships.cpp`, and each flight family has tuning
knobs on the settings page. Haulers are heavier when laden (U.SPC-T443).

## 6.3 Tactical cruise

Hold J at 90% throttle or more, nose within 5 degrees of straight. It ramps up to the hull's cruise multiplier. It
ends on boost, a fight, damage, throttling down or a turn. Guns do not fire.

## 6.4 Cruise drive (US-T127)

- Spool is 2.5 + 1.4 x log10(1 + mass in kt x 10) seconds, between 2.5 and 8.
- Speed starts at 300 km/s and multiplies by e each second, up to the hull's top speed (US-T1210): `cruise.topSpeed`
  (500 c) x (1 + 10 x mass in kt)^-0.3, with cargo and fuel in the mass. That is about 400 c for a fighter, 220 c for a
  corvette, 75 c for a full freighter and 50 c for a battleship.
- It burns reaction mass by mass and distance (US-T1210): each AU costs what a burn of `cruise.burnPerAu` (10 km/s) would.
  Earth to Neptune takes about a fifth of a warship's tanks and all of a laden freighter's. Lanes burn none. The readout
  names the cost of the trip, and the drive drops out where the tanks run dry.
- It is bound for the world, station or locked hull on the nose, and slows to drop out short of it.
- It refuses in a fight, on a lane, between the stars, deep in a gravity well, powered down, with dry tanks or with
  drives knocked out. A hit on hull or shields, a hull in the path, or Shift+J drops it.
- It flies in real seconds. AI crews never use it.

## 6.5 Hyperlanes

- Fly through a ramp's ring gate (1,500 km radius) to join. Rings are strung about every 2 million km, 6 to 240 per
  lane (U.SPC-T379).
- Ride time is `min(2 x length / 12,000 km/s, 5 days)`, eased in and out. The clock is set so the ride takes about
  45 real seconds.
- Steer in the tube with A D Q E at 750 km/s. Past the wall the hull is off the lane and bleeds speed for 1.2 to 4.5 s.
- Number keys choose the off-ramp's exit. A route plotted on the system map chooses it for you (US-T258).
- Surge (Shift) rides at 2.5x, once per ride. Drop out (Ctrl). Y rejoins within 100,000 km of where you left.
- Spurs lead to jump gates; the ramp is 200 km short of the gate. AI crews do not ride spurs unless following a
  plotted course.
- Lanes bend away from the Sun, keeping 0.3 AU. Heavy lanes carry up to 150 M t at 600 km/s (U.SPC-T483).
- Tolls are in chapter 4. The piloted hull pays them on each lane it joins (US-T1193).

### Lane upkeep (U.SPC-T481)

Lanes wear and tenders mend them. A worn lane is slower; a failed lane's ring gates go dark and routes avoid it. AI
rides can stall on a worn lane.

| Setting (Settings > Simulation) | Default | Range |
|---|---|---|
| `lanes.decayPerDay` | 0.02 | 0 .. 0.2 |
| `lanes.tendPerDay` | 0.1 | 0 .. 1 |
| `lanes.failAt` | 0.25 | 0.05 .. 0.6 |
| `lanes.slowestSpeed` | 0.4 | 0.1 .. 1 |
| `lanes.worstReliability` | 0.6 | 0 .. 1 |
| `lanes.stallDays` | 0.3 | 0 .. 3 |
| `lanes.tendersPerLane` | 1 | 0 .. 4 |

## 6.6 Jump gates

- A gate opens within 300 km. The player presses Y and comes out the far side 0.25 + ly/12 days later, the days AI ships
  spend inside, with the clock moved on by them. The prompt names the hours and the toll (chapter 4, US-T1193).
- Gates link at most 7 ly, two neighbours each. Void Bases relay.
- A gate is shut to the owner's enemies and, under blockade, to all but the owner. A blockade after raiders lasts 30
  days. A gate below 50% integrity does not work. Gates have two forts.
- The game autosaves before the crossing. Arrival is inset 150 km at the far gate.
- The galaxy map plots a course gate by gate (U.SPC-T516). Fly it or hand it to the crew.
- **The trip planner (US-T1215, `Systems/TripPlan`)** covers the whole way to a port. The system map lists it for a port here, the
  galaxy map for a port in another system (or the nearest open one, where the ports are not known). Each way has its time,
  propellant and tolls: cruise and gates, lanes and gates, or the hull's own FTL. A way that cannot be flown says why.
- One autopilot flies it: up clear of the world (`trip.climb`), cruise to a ramp or gate, the ride, the gate, the FTL run, the
  cruise in and the docking approach. The estimate takes the cruise drive for systems nobody runs yet.
- A trip lifts off or casts off first, and leaves any other port's line. At a port with every berth taken it holds in line and
  docks as one frees (US-T1259).
- A leg broken off is taken up again, 4 times at most (`trip.tries`). A fight, a flight key in cruise, Shift+J or TAKE THE HELM BACK
  ends the trip. A trip is not saved: a load gives the helm back where the hull is.
- AI factions build new gates: 2 constructors, 30 days of planning, 2 years or more (U.SPC-T97).

## 6.7 FTL

### Who can jump (U.SPC-T472)

| Access | Hulls |
|---|---|
| Own drive | Carrier, explorer, gate breaker |
| If the drive facility is fitted | Battleship, command cruiser |
| By gates, or clamped to a carrier | Cruiser, destroyer, frigate, others |
| In a hangar | Fighters, bombers, recon, assault shuttles |
| Never leaves its system | Corvette |

A yard docks a jump ring on a small hull of at most 3,000 t for 150,000 cr (half refunded). A carrier's four clamps
hold 2 destroyers or 4 frigates (U.SPC-T473).

### Drives

| Drive | Ly/day | Jump ly | Spool | Cooldown | Fuel: tanks per charge + per ly |
|---|---|---|---|---|---|
| Capital | 1 | 7 | 6 h | 12 h | 2% + 0.2% |
| Survey | 2 | 9 | 2.4 h | 6 h | 1% + 0.1% |
| Jump ring | 1 | 5 | 12 h | 24 h | 3% + 0.4% |

### Rules

- Jump only from beyond the system's outer rim, clear of planet and moon wells and projector fields, out of a fight,
  and only to another star or beacon (U.SPC-T455).
- Nose within 3 degrees to start; the charge is lost past 8 degrees. The clock compresses the spool to about 8 real
  seconds.
- A longer way is flown as several jumps with void stops (US-T86). A well or projector on the line pulls the hull out;
  it crosses at `ftl.crossingSpeedKmS` and spools again.
- The hull keeps its velocity.
- The autopilot (End) flies out to the rim, aligns, spools and engages. A fight lets go of it (U.SPC-T420).

| Setting (Settings > FTL) | Default | Range |
|---|---|---|
| `ftl.cruiseSpeedScale` | 1 | 0.25 .. 50 |
| `ftl.wellLimitAu` | 2 | 0.25 .. 20 |
| `ftl.wellGravity` | 1.5 | 0.1 .. 20 |
| `ftl.spoolScale`, `ftl.cooldownScale`, `ftl.fuelScale` | 1 | 0 .. 4 |
| `ftl.crossingSpeedKmS` | 3,000 | 100 .. 30,000 |
| `ftl.tripRealSeconds` | 45 | 10 .. 600 |

## 6.8 Time warp

| Level | Sim time per real second |
|---|---|
| 1 to 5 | 1 s, 10 s, 1 min, 10 min, 1 h |
| 6 to 10 | 6 h, 1 day, 1 week, 1 month, 1 year |

Slow motion runs below real time: 1/2, 1/4, 1/10, 1/30 (US-T166).

- A helm in a battle is held at real time. A hunted hull and other fights entered also drop to real time.
- Hand flight and the cruise drive move in real seconds. Lanes and FTL set the warp and restore it.
- A lane interdiction warning slows the clock to give 10 real seconds.

## 6.9 Interdiction and drop-outs

| Cause | Result |
|---|---|
| Field pulse on a lane | out of the lane, into a fight; fight clear, then Y to rejoin |
| Pirate EMP | drives and cruise down 7 s (chapter 5) |
| Hit, or a hull in the path | cruise drive drops |
| Well or projector on an FTL line | pulled out; cross it and spool again |
| Failed lane | ring gates dark |

Capital ships that break off a battle spool an escape jump; damage to the drive cancels it (US-T98).

## 6.10 Docking and berths (US-T266, US-T435)

- Shift+M near a port asks for a berth and starts the docking approach (US-T1212). The port flies the hull round the world
  to its station, turns it nose-in and brings it into the berth, where the port screen opens. It takes about 20 s from the
  far side of a world, at either scale. Shift+M again, the stick or a fight calls it off and gives the berth up.
- Close and slow is within `docking.range` (5 km) of the station's plating as drawn, at under `docking.speed` (0.25 km/s)
  past it. Closer than that the clamps do the work for nothing. From further out the approach uses the cruise drive, so it
  burns reaction mass and needs a working drive. A port with nothing in orbit takes a hull near its world at orbital speed.
- `docking.approachPace` (2.5 s) and `docking.berthingSpeed` (0.4 km/s) set how fast the approach goes.
- In co-op the whole party docks: the port screen opens for the player at the helm, and for the others on Shift+M (US-T1260).
  The hull is docked at the scale the helm's player sees, and each player sees it in its berth at their own (US-T1263).
- A docked hull burns nothing. A save keeps it docked, in the same berth (US-T1213). A save made on the way in, or in line,
  takes the approach up again.
- A station has four piers with a berth every 0.75 km. Lengths: habitat 9 km, gateway 10, shipyard 8, depot 6,
  factory 4.5. Full piers mean a holding line.
- Flying off undocks.
- AI merchants and couriers land through docking rings over cities. The queue spacing is 25 km and the approach at
  least 12 minutes.

## 6.11 Tractor beam (US-T95)

Shift+T locks the nearest cargo pod and hauls it in, or takes a disabled hull in tow.

| Hulls | Reach km | Rated load t |
|---|---|---|
| Strike craft | 3 | 25 |
| Courier, explorer, corvette, frigate, picket, tender | 5 | 80 |
| Freighter, miner | 8 | 400 |
| Destroyer | 7 | 200 |
| Capitals | 12 | 600 |
| Tugs | 15 | 3,000 |

The beam snaps at 1.5 times its reach.

**Towing a hull (US-T1214, `Combat/Towing`).** Shift+T takes a derelict, or a friendly hull that is out of propellant or
disabled: the locked one, else the nearest in reach, unless a pod is nearer. It will not take an escort, a derelict raiders
still hold, or a hull heavier than 50 times the beam's rated load (`tow.rating`). The hull trails astern, off its own schedule,
and stays in tow through a save.

- Speed and thrust are 1 / (1 + hull mass / limit): half at the limit. Hand and cruise burns cost propellant for both masses.
- Lanes, gates, FTL, powering down, the clamps, a fight and leaving the helm let it go. A derelict drifts; a crew goes back to
  its schedule, or waits for its tanker.
- Within 25 km (`tow.handover`) of a port with a shipyard that will trade with you, the yard's tugs take it. A derelict goes to
  the breakers: the yard's owner pays 20% of its price new by the hull left (`tow.salvageShare`). A crippled ship is repaired,
  refuelled and sent on: its flag pays 5% (`tow.rescueShare`). Neither pays more than it has, and nobody pays you for your own.
- What was in a derelict's hold goes with it. Salvage it first.

The Ascension Tether on Earth (US-T459) is scenery. Nothing rides it.

## 6.12 How AI ships travel

- Inside a system: flip-and-burn (torch) or coasting transfers (low thrust, U.SPC-T95), and lanes when cheaper.
- Between systems: gates, or their own drive across open space (U.SPC-T412). Carriers take fighters and clamped
  frigates.

## 6.13 Travel times

The simulation uses true kilometres. The realistic and gameplay scales (G) change only the drawing, so travel times are
the same in both.

| Distance | Freighter burn, 0.06 g | Courier burn, 1.2 g | Lane | Cruise drive, fighter / full freighter |
|---|---|---|---|---|
| Earth to Moon (384,400 km) | 14 h | 3 h | - | about 20 s / 25 s |
| 1 AU | 12 days | 2.6 days | 7 h | about 40 s / 45 s |
| 4.2 AU | 24 days | 5 days | 29 h | about 45 s / 1 min |
| 29 AU | 63 days | 14 days | 5 days | about 1.5 min / 4 min |

Burn times are straight flip-and-burn from rest, ignoring gravity. Lane times ignore the ramps. Cruise times are real
seconds, with spool, from the drive's speed law.

## Gaps

| Gap | What it should do | Where | Size |
|---|---|---|---|
