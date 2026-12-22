---
layer: design
status: living
---
# 5. Piracy and law

Status: built.

The player can rob, smuggle and be hunted, or hunt the people who do. Crimes count only when someone sees them.

Code: `Cpp/Source/SpaceGodCore/Law/`, `Systems/PirateClans.cpp`, `Combat/` (raids, interdictors, salvage),
`Comms/Comms.cpp`, `Economy/Smuggling.cpp`; UI `UI/Hud.Boards.cpp`, `UI/Hud.Trade.cpp`, `UnitySpaceApp.cpp`.

## 5.1 What the player does

| Want to | Do |
|---|---|
| Demand cargo | Shift+H, hail the ship, threaten "cargo or your life" |
| Take spilled cargo | Shift+T (tractor) |
| Board a hull | B |
| Sell plunder | "Sell ... to fences" at a haven or lawless station |
| Sell goods a port will not take | the back door on the trade desk (`\`) |
| Pay a fine when a patrol hails | 1 |
| Give up cargo and money, or serve time, when a patrol hails | 2, 3 |
| Pay a bounty | "Pay bounty" on the port's market panel, even when docking is refused |
| Take a bounty, deliver or ransom prisoners | F7, F4 |
| Answer a pirate's demand | 1 hand over, 2 refuse |
| Take a haven with its defences down | 1 board and take, 2 destroy |
| Join a clan, take its jobs, leave it or pay off its price | the contracts board (F7) at one of its havens |

## 5.2 Law

### Jurisdiction

The biggest lawful settlement owner in a place holds jurisdiction; otherwise the lane keeper.

### Crimes

A crime is recorded only with a witness. Stations see a battle out to about 3 million km, merchants 1 million,
warships 2 million.

| Crime | Notoriety | Standing lost | Bounty cr |
|---|---|---|---|
| Assault | 10 | 15 | 50,000 |
| Piracy | 20 | 25 | 150,000 |
| Smuggling | 5 | 8 | 20,000 |
| Trespass | 3 | 5 | 10,000 |
| Claim jumping | 4 | 6 | 15,000 |
| Stealing a ship | 20 | 30 | 100,000 and the price of the hull |
| Fleeing a scan | 6 | 10 | 30,000 |

| Rule | Value (`Law.cpp`) |
|---|---|
| Docking refused | standing below -25, or bounty 100,000 or more |
| Contracts refused | standing below -10 |
| Bounty lapses | 180 days |
| Notoriety half-life | 90 days |
| Allies of the victim | feel 60% of the standing loss |
| Prices | up to 10% cheaper at +50, 30% dearer at -50 |

A record belongs to the hull's captain (US-T148). Changing hulls leaves the bounty behind. That is by design.

### Taking a hull (US-T1196)

A hull the player flies but does not own belongs to its power or company. "Your fleet" offers two ways to make it the
house's. "Buy" pays its owner the yard price less damage, and a warship needs the same standing as at a yard (chapter 4).
"Steal it" costs nothing. Seen by anyone else, it is a crime, and the bounty holds the price of the hull. Unseen, nobody
posts anything, as with every crime. Pirate hulls cannot be taken this way. Prizes and a new game's own ship are free. A
power's treasury can no longer be moved into the house account.

### Patrols

Patrols are non-escort military ships of a military, non-pirate faction that is not already hostile.

- Hail from 100,000 km; they hold to 180,000 km. A scan takes 20 s, an answer to a hail 30 s.
- Routine scans happen only in the patrol's own jurisdiction. A navy does not stop its own warships. The same patrol
  waits 0.5 days before scanning again; trespass is recorded at most once a day.
- A scan seizes contraband from the personal hold and records Smuggling.
- A wanted hull is interdicted. Pay (1), surrender (2) or serve time (3) before the timer ends, or the patrol attacks.
- Leaving range or dropping off its sensors (silent running, a body in the way) counts as fleeing.

### Paying

Paying clears the bounty and lifts standing to at least -25. The money goes to the faction. A fine to your own faction
is lost as court costs (U.SPC-T389).

### Surrender (US-T1209)

A wanted captain a patrol hails has two more ways out, and both settle the bounty as paying does.

- 2 gives up all the cargo aboard, at base price, and the money the fine still asks. The patrol accepts if that covers
  `law.surrenderShare` (0.5) of the fine.
- 3 serves time: one day for each `law.dayInCells` (5,000 cr), with contraband seized. The clock moves on by those days.
  A fine worth more than `law.longestTerm` (180 days) cannot be served.

At a port, "Pay part" on the market panel takes `law.instalment` (a quarter of what is left, 10,000 cr at least). The rest
stays posted, but that power's patrols leave the captain be for 15 days.

### Rewards for hunting pirates (US-T958)

`law.pirateKillPay`: 0.01 (0 to 0.1) of the hull's price, into the player's purse (US-T1192).
`law.pirateKillStanding`: 2.

### Contraband and smuggling

- Stolen cargo is always contraband.
- Each military power bans outsiders from trading or carrying munitions (US-T1197). At war it bans every good at or above
  `law.warBanWeight` (0.5): munitions and electronics. The list follows its wars, day by day.
- The ban spares the power's own ships, a captain at standing `law.armsLicence` (25) or better, and a freight contract
  bound for one of its ports. The port's market marks a banned good and will not buy or sell it; the back door will.
- A patrol scan seizes banned goods from the personal hold, as it does stolen ones. Independent and corporate powers ban
  nothing. The rule does not touch computer traders, nor the house's own captains.
- The back door works at lawful ports only. The local price is the higher of the market price and half the base price.
  With `trade.backDoorPremium` p (1.5):

| Reason | Pays |
|---|---|
| Blockade | local x p x 1.2 |
| Contraband | max(local, base) x p x 1.3 |
| Embargo | local x p |
| Stolen | local x 0.7 |

- Catch chance is `trade.customs` (0.2), x 1.6 under blockade, x 0.75 for stolen goods, x 1.5 if the watching faction
  wants you; at most 0.95. Caught means the crates are seized and Smuggling is recorded.

### Black markets and fences (US-T962)

- Black market price = base x share x max(0.25, 2 / (1 + held / appetite)). Haven share 0.5, station share 0.8.
  Appetite is 15 days of demand, at least 500 t. It launders 4% of held goods a day.
- A haven fences stock above target at 3% a day and pays half the base price.

## 5.3 Becoming a pirate

- Threaten a merchant. It complies, runs or fights. If it complies the cargo is dropped as pods, or moved to your grid
  hold as stolen crates. Robbery records Piracy and starts a Pirate career at rank 1. Running or fighting can start an
  attack.
- Cargo captured in battle goes to the captor's plunder. A pirate clan gets 30% of base value and the goods go to its
  haven. A navy gets 80% of base value. A prize hull pays 25% of hull price.
- Turning on your own side (US-T959): a pirate hull that fights its clan becomes "Renegades". A lawful hull that fights
  its faction records Assault or Piracy.

### Sailing with a clan (US-T1208)

A haven's contracts board (F7) is the clan's. The bond is the player's own: it holds in any ship they fly, and goes
with their account from system to system, jobs and price included (US-T1261). A job is still done where it was taken.

- Joining costs `clan.stake` (100,000 cr), or nothing at notoriety 20 or more. One clan at a time. Leaving on good terms
  is free, with no jobs in hand and standing not below 0.
- A member docks and trades at the clan's havens under any flag. Its raiders do not chase them, pull them from a lane or
  start a fight with them, and answer hails as friends. The law is not told.
- The board holds one job of each kind and posts when the player is near. A member holds up to three at once.

| Job | Done when | Pay cr, times `clan.jobPay` |
|---|---|---|
| Raid | 1 to 3 merchants robbed, taken or destroyed at a named world | 90,000 each |
| Smuggle | 1 to 4 crates of the haven's stolen goods brought to a lawless station, or a back door if there is none | 40,000 and 40% of their worth |
| Ambush | one laden merchant robbed, taken or destroyed | 100,000 and 5% of its cargo's worth |
| Escort | the player is at the haven within a day of a band coming home; taking the job calls it home | 120,000 |

A clan pays no more than it has.

- Standing: a job done +8, a merchant robbed +0.5, a job failed -8, given up -5, a smuggling run lost -15 and the goods paid
  for. Ranks are Hand, Raider (25), Mate (50), Captain (75) and Right hand (100).
- Share: of all the clan robs in the system the player is in, a member is owed a fifth of `clan.topShare` (5%) per rank,
  the whole of it at the top. It is paid on flying up to a haven of the clan.
- At standing -20 the clan casts the member out.
- Robbing or fighting the clan is treason. The member is cast out, and the clan puts `clan.traitorPrice` (250,000 cr) on
  them, as much again for each rank held. Bounty hunters take it up, and the clan's raiders always give chase. It lapses
  after 180 days, or is paid off at a haven of the clan. A member turns on the clan only by firing on one of its ships.

Source: `Law/PirateCareer.cpp`, `UI/Hud.Boards.cpp` (`DrawClanBoard`).

## 5.4 Pirate clans and havens

Sol's havens are Blackwater on Deimos (15,000 people) and Blackhollow (8,000). A founded haven starts with 5,000
people, one platform and stays hidden until scanned within war scan range.

| Rule (`PirateClans.cpp`, U.SPC-T94) | Value |
|---|---|
| Smuggling run worth it from | 3 M cr, 1 M cr gain |
| Systems per clan | 2 |
| Expands with treasury | 120 M; founding costs 40 M; 2%/day |
| Split | after 180 days, 0.2%/day |
| New raider band | treasury 50 M, 8%/day, costs 40 M |
| Band limit per system | 4 (Alpha Centauri 2) |
| Haven assault / rebuild | 1 day / 180 days |
| Ransom pledge cap | 300 M |

## 5.5 Raids and ambushes

### Lane ambushes

A field projector (900 t, hulls of 8,000 t or more: warships, capitals, freighters) pulses riders out of a lane
(U.SPC-T479). Raider bands fit one for their ambushes. Navy pickets fit one to a destroyer.

| Setting (Settings > AI) | Default | Range |
|---|---|---|
| `war.interdictorRechargeDays` | 1 | 0.1 .. 5 |
| `war.lanePicketChance` | 0.35 | 0 .. 1 |
| `war.pulseHelmReachKm` | 50 | 5 .. 500 |

The player can fire a field pulse from the helm bar beside the lane they left (US-T961, US-T983).

### Raid choice (`RaidDoctrine`, U.SPC-T374)

Raiders weigh prize against risk: nerve 0.8 (to 1.6), a reference haul of 5 M cr, civilians worth taking from 3 M cr,
VIP fares. Gate pickets raise the risk.

### Distress (US-T194)

Responders scramble in 45 s, ride lanes for up to 240 s, burn at 5,000 km/s; two answer.

### Pirates running you down (U.SPC-T273)

Hostiles that see the player chase at 6 km/s. Contact at 320 km, give up at 2,500 km or after 360 s. Their EMP reaches
30 km, charges 3 s and stops drives and cruise for 7 s. At 15 km the battle starts.

### Salvage and prizes

Salvage: clear within 1 km, matched to 0.02 km/s. Prize value shared 50%; breaking a hull pays 25%.

## 5.6 Bounty hunting

### As the hunter

Take a Bounty contract at F7. Sink the target or take prisoners. Deliver or ransom them at a port (F4).

| Rule (`Outlaws.h`, U.SPC-T62, T63) | Value |
|---|---|
| Kill / robbery / ransom bounty | 40,000 / 30,000 / 20,000 |
| "Feared" from | 4 crimes or 6 kills in 120 days; bounty x 1.5 |
| Smallest hunted contract / lasts | 100,000 / 60 days |
| Dead rather than alive | pays 50%; scan the wreck within 2,000 km |
| Prisoner / ransom | 50,000 / 20,000; captor's share 50% |

### As the hunted

Hunters are a cruiser and a destroyer, at most 3 groups, with a guild reserve of 300 M cr. Hunter groups also follow
a priced clan to other systems.

## 5.7 Other dangers: Void Raiders (US-T124)

They hunt hulls between the stars. `HazardPerDay2` is 0.18, shelter within 0.5 ly of a star. Tab pings. Shift+F3
goes dark.

## 5.8 How it connects

Raids cut stock and move prices (chapter 4). Lane danger changes AI routes and insurance. Blockades and war shut gates
(chapter 6). Standing changes prices and who lets you dock.

## Gaps

None.
