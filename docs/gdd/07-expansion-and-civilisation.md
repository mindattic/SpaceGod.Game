---
layer: design
status: living
---
# 07. Expansion and civilisation

The galaxy runs itself. Powers hold worlds, settle new ones, build, research, treat and fight. The people on each world
have opinions and lives. The player is a god who watches all of it and can push on almost any part.

Paths are relative to `Cpp/Source/SpaceGodCore/` unless they start with `SpaceGod/`, `Shared/`, `docs/` or `tools/`.
Status is one of: built, partly built, not built.

## 7.1 Polities and factions

For the player: who owns what, who is at war with whom, and whose side each ship is on.

What the player sees: faction liveries on ships and worlds, the Political mode of the galaxy map, and the Encyclopedia.

Rules (`Systems/Polities.h`, `World.cpp`):

- A `PolityKind` is State, Company, FreeTraders or PirateClan.
- One `Faction` object is shared galaxy-wide: treasury, navy, capital and spacers. One `Diplomacy` table covers all.
- A system's holder is the owner of its most populous standing non-pirate settlement (`HolderOf`).

The powers made with Sol (`World.cpp`):

| Power | Tag | Kind | Starting treasury (cr) | Factor |
|---|---|---|---|---|
| Sol Federation | SFS | State | 4e9 | 1.25 |
| Belt Consortium | BCS | State | 2.5e9 | 1.0 |
| Outer Reach Compact | ORS | State | 3.5e9 | 1.15 |
| Independent | MV | FreeTraders | 6e8 | 0.6 |
| Black Banner | none | PirateClan | 2e8 | 1.1 |

A new game starts with the Sol Federation and the Outer Reach Compact at war.

Alpha Centauri has its own powers: Centauri Accord (CAS, State), Toliman Combine (TCV, Company), Kentaurus Free Traders
(KFT) and Long Dark (pirate clan). Each nearby system has its own authority, companies, traders and in some cases raiders
(`Systems/NearbySocieties.cpp`; see chapter 08).

Sol companies: Kepler Freight Lines, Ares Haulage, Jovian Bulk Carriers, Vesta Ore and Haulage, Kraken Hydrocarbon
Company, Meridian Free Traders, Long Haul Carrying Company (`World.cpp`, `Economy/Companies.cpp`).

Pirate clans can split, move and found new havens (`Systems/PirateClans.h`): at most 2 systems each (`MaxSystems`),
expand above 1.2e8 cr (`ExpandTreasury`), founding cost 4e7 cr.

Touches: economy (chapter on trade), war (7.9), diplomacy (7.8), news.

Settings: none of its own.

Status: built.

## 7.2 Territory and the fortunes of powers

For the player: a power grows rich or poor, gains worlds or loses them, and it shows.

Rules (`Systems/Territory.h`, US-T190), reviewed once a day with no random draws. Changes spread as news.

| Constant | Value |
|---|---|
| `MaxChanges` (territory change log) | 96 |
| `HistoryDays` / `TrendDays` | 60 / 30 |
| `RichAt` | 1.5e9 cr |
| `RecruitEveryDays` / `RecruitCostPerPerson` | 60 / 2000 cr |
| `DebtLimit` / `DebtDays` | 2e8 cr / 90 |
| `StationPricePerPerson` / `MinStationPrice` | 1500 cr / 5e7 cr |
| `LossHalfLifeDays` / `RecentDays` | 30 / 90 |

Strength is 1 point per million people, plus 5 per system, plus 1 per 1e8 cr, minus 1 per 1e7 of cargo lost.

Status: built.

## 7.3 Population

For the player: worlds grow, starve, sicken and migrate according to what reaches them.

Rules (`Economy/People.h`):

| Constant | Value | Meaning |
|---|---|---|
| `FoodKg` / `OxygenKg` | 1.76 / 0.89 | per person per day |
| `SabatierWaterKg` / `MedicalKg` | 0.47 / 0.020 | per person per day |
| `GrowthPerDay` / `MaxGrowth` | 0.00011 / 4 | growth rate and its cap |
| `SicknessPerDay` / `FaminePerDay` | 0.0002 / 0.004 | loss when supply fails |
| `MinShare` | 0.25 | floor |
| `WellbeingDays` | 30 | wellbeing window |
| `LabourForceShare` / `IndustrialShare` | 0.45 / 0.5 | who works, and where |
| `MinimumCrew` | 0.25 | |
| `LabourShare` / `WageTaxRate` / `ServiceWageShare` | 0.52 / 0.35 / 0.5 | wages and tax |
| `MigrationPerDay` / `MigrationThreshold` | 0.002 / 0.05 | |
| `CrowdedShare` / `OverflowShare` | 0.6 / 0.05 | |

Touches: industry, economy, colonisation, Light Society, conscription of spacers.

Status: built.

## 7.4 Colonisation and settlement growth

For the player: powers found outposts, outposts become colonies, and failed ones become ruins. Colony ships are real
hulls that can be caught and lost.

Rules (`Economy/Colonisation.h`, U.SPC-T98, T293, T524). Stages: Established, Outpost, Colony, Ruin.

| Constant | Value |
|---|---|
| `PartySize` | 5000 people |
| `FoundingCost` / `ReinforceCost` | 1.5e8 / 4e7 cr |
| `StarterDays` / `MedicineDays` | 180 / 365 |
| `DefaultTravelDays` | 60 |
| `ColonyPopulation` / `ColonyJobs` | 25000 / 1000 |
| `ExpandAt` / `ExpandWellbeing` / `ExpandFactor` | 0.75 / 0.9 / 1.5 |
| `ExpansionCostPerPerson` | 4000 cr |
| `FirstMineShare` / `NextMineShare` | 0.25 / 0.15 |
| `ReinforceWellbeing` / `FailWellbeing` | 0.85 / 0.8 |
| `RuinYears` / `OverdueDays` | 5 / 730 |
| `NewSystemWorth` | 2 |

A site is viable in the habitable zone or where there is ice (`ColonySite::Viable`).

When a new gate opens a system, powers send colony ships through (U.SPC-T293, `InterstellarColonisation`).

Status: built.

## 7.5 Settlement life on a world

For the player: an established system gains satellites, orbital stations and moon bases over the years, and far worlds
may break away.

Rules (`Systems/GalaxyLife.h`, US-T100):

| Constant | Value |
|---|---|
| `ReviewDays` | 30 |
| `FirstWorksDays` / `WorksEveryDays` | 400 (plus a per-world offset) / 365.25 |
| `SatellitesAt` / `SecondShellAt` | 25000 / 1e6 people |
| `StationsFrom` / `MaxStations` | 1e4 people / 4 |
| `MoonBaseAt` / `MoonBaseParty` / `MoonBaseShare` | 2e5 / 2500 / 0.02 |
| Satellite / station / moon base cost | 2.5e7 / 6e7 / 8e7 cr |
| `SecedeLy` / `SecedeYears` / `SecedePopulation` | 4 ly / 30 / 25000 |

A large, old, distant system may secede and found "<system> Free State", "Republic", "Commonwealth", "Free Colonies" or
"Compact" (`Systems/GalaxyLife.cpp`, `Secede`).

Status: built.

## 7.6 Industry, construction and assembly

For the player: settlements make goods, powers build stations and ships, and the god can place structures.

Industry kinds (`Economy/Industry.h`): Mine, Farm, PharmaLab, Smelter, ElectronicsFab, MachineWorks, MunitionsPlant,
Shipyard. `MinorFloor` is 0.55.

Goods and base prices in cr (`Economy/Goods.cpp`): Food 120, Water 30, Medical 2500, He3 3000, NickelIron 40, Copper 300,
Zinc 150, Platinum 20000, RareEarths 4000, Titanium 600, Hydrocarbons 90, Nitrogen 40, Alloys 900, Electronics 6000,
Machinery 3500, Munitions 5000.

Infrastructure structure kinds: Shipyard, Factory, Habitat, CrewedStation, Telescope, Relay, Probe, Depot, Gateway.

Ship building:

- Hulls are assembled from hull categories and hardpoints of size Small, Medium or Large (`Combat/Construction.h`,
  U.SPC-T377, T508).
- The shipyard tier of a design is the power's Shipyards research level.
- A platform costs 3e7 cr (`Combat/War.h`, `PlatformPrice`).

The god's spawn menu (Shift+F2, US-T186) places hulls, stations (shipyard, factory, habitat ring, depot and others),
pirate groups and Biomass.

Status: built.

## 7.7 Gate construction

For the player: rich states survey and build new jump gates over years. Gates under construction show dashed on the
galaxy map. Sites can be sabotaged.

Rules (`Systems/GateConstruction.h` and `.cpp`, U.SPC-T97). Jobs: NewLink, Repair. Stages: Survey, Building, Done,
Abandoned.

| Rule | Value |
|---|---|
| Longest new link (`MaxLinkLy`) | 7 ly |
| Survey time | 60 + 15 per ly, days |
| Build time | 365.25 x (2 + 0.2 per ly), days |
| Alloys / Electronics / Machinery, tonnes | 40000 + 6000 per ly / 5000 + 800 per ly / 8000 + 1200 per ly |
| `ConstructorsPerProject` | 2 |
| `PlanIntervalDays` | 30 |
| `RichTreasury` / `ReserveShare` | 2e9 cr / 0.5 |
| `MinSavedDays` / `FrontierWorthDays` | 1.5 / 6 |
| `ReplaceCrewDays` | 60 |
| `SabotageChancePerDay` | 1/400 |
| `RepairShare` | 0.6 |

Gates never go to a void base, to Nightglass or to an undiscovered star. A new link may open one of the unsettled frontier
systems (`Systems/FrontierSystems.cpp`).

Status: built.

## 7.8 Diplomacy

For the player: in the galaxy map COMMAND panel, the player speaks for a state. They send envoys, offer and demand,
declare war, send gifts (1% of the treasury), read the inbox and break pacts. Only states take part.

Rules (`Systems/Statecraft.h` and `.cpp`, U.SPC-T427; `Combat/Diplomacy.h`):

- Relations are Peace, Ceasefire or War. Embargoes, treaties and blockades exist alongside.
- Opinion runs -100 to 100 and drifts 0.02 x `diplomacy.opinionPace` a day toward a baseline built from war (-50),
  ceasefire (-20), pacts, a common enemy (+20), occupied ground (-25), a navy over 3x theirs (-10) and embargoes (-15).
- A trade pact pays each side 2e4 x sqrt(smaller population / 1e6) cr a day.
- Tribute adds 0.002 unrest a day to the payer, capped at 0.4.
- AI powers act every 30 days (`RoundDays`). Offers wait 30 days (`InboxDays`).

| Pact | Effect | Length |
|---|---|---|
| Non-aggression | No war between the two | 5 years |
| Trade | Daily income to both | until broken |
| Alliance | Peace, and each joins wars the other is attacked in | until broken |
| Tribute | One pays the other monthly | 2 years |
| Vassalage | Vassal pays a share and fights the overlord's wars; is defended | until broken |

Deals: Peace, NonAggression, TradePact, Alliance, OfferTribute, DemandTribute, OfferFealty, DemandFealty.

| Setting | Default | Range |
|---|---|---|
| `diplomacy.ai` | on | on/off |
| `diplomacy.opinionPace` | 1 | 0.25 to 4 |
| `diplomacy.tradeIncome` | 1 | 0 to 5 |
| `diplomacy.vassalLevy` | 0.1 | 0 to 0.5 |

Status: built.

## 7.9 Wars

For the player: fleets march, gates are forced, worlds are invaded and held, and a treaty redraws the map. The player
may take war objectives in the drawer's OBJECTIVES tab or with `sg.Objectives` (single-player only).

How a war starts (`Systems/InterstellarWars.h` and `.cpp`, U.SPC-T92, T93, T474):

- By the player or a pact-breaking declaration.
- On its own: checked every 30 days, while fewer than `war.mostWars` (default 2, 1 to 8, US-T1233) wars are running
  anywhere, between neighbours across a gate link neither of which is at war already, with a
  12% chance (`DeclareChancePerMonth`) and a force ratio of 3 (`DeclareRatio`). Pacts, truces and opinion above 40 stop it.

How it is fought. Missions are invade, second front, relieve and raid. Campaign stages are Marching, Invading, Holding,
Returning, Over.

| Constant | Value |
|---|---|
| `GarrisonPerPerson` / `MinGarrison` | 0.001 / 15 |
| `GateHoldDays` | 2 |
| `GroundRate` / `DugIn` | 0.3 / 1.5 |
| `OccupationUnrest` / `LandingCover` | 0.8 / 0.5 |
| `LaunchRatio` | 1.2 |
| `MaxWarDays` / `StalemateDays` | 365 / 90 |
| `TruceDays` | 730 |

How it ends: relations leave War; all goals are taken; the defender's navy is gone and ground is occupied; the aggressor's
navy is gone; a year passes; or no campaign is active for 90 days. The treaty ("Treaty of <place>") cedes systems where
the winner holds the most populous settlement.

After a war (US-T105, T406, `Systems/LastingConsequences.h`): objectives Take and Hold give the god 150 XP
(`ObjectiveXp`). Refugee tribes flee (share 0.15, at least 500, over 30 days), brew for 180 days and plot about every 240
days, at most 4 plots. Plots are revenge, against the governor, or against SpaceGod; an assassination costs 120 XP.

War settings: the `war.*` family (breaker, breacher, shuttle, interdictor, marine drill, lane picket).

Status: built.

## 7.10 Command, research and build plans

For the player: in COMMAND, pick a power's research track, what its yards favour and what it builds. Set objectives Take,
Hold, Blockade, Escort or Explore.

Rules (`Systems/StrategicCommand.h` and `.cpp`):

| Track | Base cost | Levels | Each level gives |
|---|---|---|---|
| Marine training | 2000 | 5 | +0.1 marine quality (`MarinesPerLevel`) |
| Shipyards | 3000 | 5 | +0.1 navy share (`YardsPerLevel`) and the ship design tier |
| Industry | 2500 | 5 | +0.005 (`IndustryPerLevel`) |

Level n costs base x (n + 1). Points per day are `strategy.researchPace` (default 1, 0 to 10) x 10 x
sqrt(people / 1e6). Changing track drops the points banked. An intelligence agency can steal research and gains a third of a level's cost (`Civilization/Strife.cpp`).

The powers nobody commands choose for themselves (US-T1232, `StrategicCommand::Review`, setting `strategy.aiPlans`, on).
Every 90 days (`ReviewDays`) each military state looks at its wars and its treasury. Poor is under 150 million credits
(`PoorAt`), rich over 1.5 billion (`RichAt`).

| State | Research | Build plan | Production |
|---|---|---|---|
| At war, rich | Shipyards | Mobilise | War |
| At war | Shipyards | Battle line if its index opens battleships, else Strike flotillas | War |
| At war, poor | Shipyards | Screens | War |
| At peace, poor | Industry | Screens | Extraction |
| At peace | Marine training | Balanced fleet | Balanced |

It takes the track of the table to level 2, then whatever is open and costs least, and so works up the technology tree.
It finishes a level that is a fifth done before it changes. A change of plan is news in its home system.

The technology tree (US-T1237, `ResearchTrack::Needs`). A technology is learned once. It opens when what it needs is
known. COMMAND shows all ten behind its Technology button with what each does, its cost or what it waits for, and a click starts it.

| Technology | Needs | Points | What it changes |
|---|---|---|---|
| Automated works | Industry 2 | 24000 | +0.005 growth for every industry |
| Deep-field arrays | Industry 1 | 12000 | Sensor reach x 1.15 (`Faction::SensorReach`) |
| Coherent sensing | Deep-field arrays, Marine training 2 | 36000 | Sensor reach x 1.2 |
| Fast charge | Shipyards 1 | 18000 | FTL spool x 0.75 (`Faction::FtlSpool`) |
| Standing charge | Fast charge, Automated works | 48000 | FTL spool x 0.67 |
| Prefabricated gates | Industry 2 | 30000 | New gate build time x 0.75 (`Faction::GatePace`) |
| Ring foundries | Prefabricated gates, Fast charge | 72000 | New gate build time x 0.75 |
| Composite keels | Shipyards 2 | 24000 | Warship classes open 0.03 sooner (`Faction::YardEdge`) |
| Self-building yards | Composite keels, Automated works | 60000 | Warship classes open 0.05 sooner |
| Planetary ecology | Industry 3 | 36000 | Terraforming x 1.5 (`Faction::TerraformPace`) |

Status: built.

## 7.11 Kardashev tiers

For the player: the galaxy map shows a power's energy rating and the next tier.

Rules (`Systems/Kardashev.h` and `.cpp`, US-T815, T879):

- Index = (log10(watts) - 6) / 10.
- Watts come from people (1e4 W each), industry throughput and structures.
- `ShipyardWattsPerLevel` is 2e9 and `HeftSpan` 0.15.

| Source | Energy |
|---|---|
| He3 | 5.9e17 J per tonne |
| Industry, J per tonne | Mine 5e8, Farm 3e10, Pharma 2e11, Smelter 2.5e10, Fab 1e12, MachineWorks 5e10, Munitions 5e10 |
| Structures, W | Shipyard 2e9, Factory 1e9, Habitat 5e8, Gateway 2e8, Depot 5e7, CrewedStation 1e5, Relay 1e4, Telescope 2e3, Probe 1e3 |

| Index | Unlocks |
|---|---|
| 0.30 | Destroyers |
| 0.40 | Cruisers |
| 0.50 | Carriers |
| 0.60 | Battleships |
| 0.65 | Heavy carriers |
| 0.75 | Heavy battleships |

What the tiers gate: what a navy's yards lay down (US-T1231, `StrategicCommand::NavyClass`, called from
`War::ChooseWarship`). A class whose index is not reached is swapped for the heaviest open class of the build plan, or a
frigate. A command cruiser needs a cruiser's index and a gate breaker a carrier's. This holds for every power, the player's
too. COMMAND lists the classes of the build plan still locked. Hulls already built are kept. The setting is
`strategy.navyTiers` (on). The `sg.Assemble kardashev=` command checks the tiers too.

The Bench does not run this rule or the others that change what powers do (US-T1231 to T1236): each needs
`StrategicCommand::PowersAct`, which only the game turns on.

Status: built.

## 7.12 Society: the god's circle of families and houses

For the player: the Society screen (Shift+G) shows families, houses, businesses, trips, conferences and a feed. The god
can fund, bribe, ruin, send and expose.

Rules (`Systems/Society.h`, US-T273): one house per order of magnitude of population past 1000, at most 6 per world;
`MaxTrips` 240; 6 conferences; `MaxFeed` 400; `RememberYears` 40; `YieldPerYear` 0.08; travel 4 days per ly or 3 days
inside a system. The game creates it (`SpaceGod/UnitySpaceApp.Influence.cpp`); a Core-only run has none.

Status: built.

## 7.13 Civilisation

For the player: every world has a mood and every organisation a history. Events read as sentences in the Society feed.

Rules (`Systems/Civilization/`, US-T274 to T292, US-T863): month of 30 days, at most 800 events and 6 ties per person.

- Per settlement: Approval, Hawk, Liberty, Crime, Infected, Immune, Weariness, PressTrust, Care, Learning, Trend, Drift,
  faith, landmark, monument.
- Organisations: Party, Faith, Syndicate, Union, Bank, Outlet, Team, Charity, Mercenaries, School, Agency, Insurgents.
- People have 12 traits, 8 ambitions and 6 kinds of tie.

| Module | Covers | Limits |
|---|---|---|
| Kinship | families, schools | `MaxSchools` 12, `StudyYears` 4 |
| Politics | elections, talks | term 4 years, talks cooldown 180 days |
| Strife | mercenaries, agencies, sabotage | `MaxMercs` 6 |
| Underworld | crime, rackets, trials | |
| Commerce | banks, businesses | `MonthlyRate` 0.01 |
| Culture | faiths, teams, chronicle, schisms | `MaxFaiths` 8, `MaxTeams` 16, `MaxChronicle` 200 |
| Health | outbreaks, hunger, quarantine | `MaxOutbreaks` 2, `QuarantineDays` 60 |
| Press | news outlets | `MaxOutlets` 12 |
| Witness | what the god is seen to do | devastated at 0.25 share and 5000 people |
| Narrator, Populace | wording; opinions | |

Status: built.

## 7.14 Light Society: what people think

For the player: the galaxy map's OPINION mode and the Society screen show what each world believes. Events move opinion,
and opinion moves approval, unrest and trade. Full reference: `docs/LightSociety.md`.

Rules (`LightSociety/`, `Systems/Civilization/Populace*.cpp`):

- Topics: PolitySupport, PirateFear, GodFaith, TradeTrust, WarHawk. Supporter above 0.2, skeptic below -0.2.
- Priors: mean 0, spread 0.25, stubbornness 0.3.
- News reaches remote worlds late (`News::RelayDays`) at 0.35 strength. Longest step 7 days.

| Cause | Push |
|---|---|
| Pirate raid | PolitySupport -0.3, PirateFear +0.5 |
| Pirates hold | PolitySupport -0.4, PirateFear +0.7 |
| Haven stormed | PolitySupport +0.4, PirateFear -0.6 |
| Battle fought | PolitySupport -0.3 |
| World conquered | PolitySupport -0.7 |
| Scandal | PolitySupport -0.3 |
| Act steered by the god | GodFaith +0.5 |
| Lane robbery | PirateFear +0.3, TradeTrust -0.2 |

Feedback: approval and unrest shift; a monthly poll is published; band events OpinionShift, Panic, TrustCrisis and Revival
(enter 0.5, leave 0.3); TradeTrust books 0.004 x mood and trip dropping uses -0.5 x mood.

War news also moves WarHawk, the appetite for war, but only on the worlds of the powers in it (US-T1234, setting
`civ.warMoods`, on):

| News | WarHawk |
|---|---|
| War declared, on both sides | +0.5 |
| Battle fought, on both sides | -(0.1 + 0.05 a hull lost), at most -0.6 |
| A world taken: the loser's people / the taker's | +0.5 / +0.3 |
| A world devastated, everywhere it is heard | -0.6 |
| Peace, on both sides | -0.3 |

A state's own chance of starting a war is multiplied by 1 + 0.8 (`light.hawkPull`) x its people's mean WarHawk
(`Populace::WarZeal`), and its daily recruiting moves half as far. GodFaith drives the Revival event
and what a world gives or refuses the god (US-T1235, setting `civ.faithCounts`, on; 7.15).

| Setting (`tune.light.*`) | Default |
|---|---|
| `light.agentsPerSettlement` | 64 |
| `light.maxAgents` | 65536 |
| `light.distillDays` | 30 |
| `light.feedbackGain` / `light.feedbackCap` | 0.02 / 0.01 |

Status: built.

## 7.15 What the god can do to a civilisation

For the player: intervene from the Society screen, `sg.Civ`, `sg.Society`, or a co-op seat (`SpaceGod/CivHandCommands.cpp`).

| Area | Verbs |
|---|---|
| People | feud, reconcile, fame, seduce, hire, hit, sway |
| Politics and law | elect, coup, acquit, summit, crackdown, investigate, rig |
| Force and crime | riot, arm, spy, racket |
| Money | takeover, bankrun, donate, fund, bribe, ruin |
| Culture and press | landmark, preach, festival, rumour, slant, expose |
| Life and health | plague, cure, disaster, aid, send |

Views: feuds, regimes, trials, admirals, crime, money, chronicle, exiles, opinion.

The god can also command a polity (7.8, 7.10), spawn things (7.6) and take over craft.

Faith (US-T1235, `Populace::FaithXpOf`, `Populace::Defies`). A world with GodFaith above 0.2 is devoted: each month it gives
5 (`light.faithXp`) x its faith in Influence XP. A world below -0.2 doubts: on 75% (`light.doubtGuard`) x its doubt of days
it shakes off riot, arm, racket, crackdown, landmark, festival, plague, cure, disaster and aid. The roll is made once a day
for each world, so asking again the same day gets the same answer. Sway always works, so faith can be won back. The
galaxy map's Opinion view shows both figures for each world.

Influence (`Embodiment/Influence.h`, US-T140) limits what the god can embody. Levels 1 to 10, XP for level L is
50 x L x (L - 1), titles Whisper, Murmur, Voice, Presence, Hand, Will, Dominion, Sovereign, Ascendant, Godhead. XP comes
from interventions, missions, career, discovery, faith and dev grants. Required level: gunship and corvette 2, frigate and
destroyer 3, cruiser 4, carrier and battleship 5, command cruiser 6, gate breaker 7, gate fort 5, platform 3,
satellite 1, others 1. Turret and repair seats are 2 lower; epic-named hulls are 2 or 3 higher.

Status: built.

## 7.16 Biomass

For the player: a living mass from between the stars that drifts, eats, grows and creeps toward gates. Guns shoot it on
sight. It takes three forms: globules, blooms and tumors. Shipwide it is a nuisance, not a war.

Rules (`Combat/BioMass.h`, US-T125, T192):

| Globules | Value |
|---|---|
| Most per system / seeded at start | 10 / 3 |
| `SeepDays` | 45 |
| Spawn / split / max mass, tonnes | 6e4 / 1.6e6 / 2.4e6 |
| Growth per day | 0.04 |
| HP per tonne / regen per second | 0.2 / 25 |
| Creep | 25 km/s |
| Bite | 60 DPS, floor 0.15 |
| Wreck reach / meal | 25 km / 1.5e5 |
| Station eaten per day | 0.02, floor 0.5 |

| Blooms and tumors | Value |
|---|---|
| Blooms: most / cluster / mass | 18 / 5 / 9e3 |
| Bloom speed / seek / life / rooted life | 140 km/s / 6000 km / 1.5 days / 0.5 days |
| Bloom damage | 14 DPS, floor 0.1 |
| Tumors: most / seep interval | 4 / 110 days |
| Tumor seed / max / shed mass | 2.5e5 / 4e6 / 1.2e6 |
| Tumor growth per day | 0.03 (double on an asteroid) |
| Tumor toughness / drain / eat | 1.5 / 40 / 0.03 |

Defence: stars carry 6 guns, planets 4, moons 2 and gates 3; body guns reach 40000 km plus 2 radii at 180 DPS; gate guns
reach 30000 km; ships engage at 5000 km.

Earth's Exclusion (US-T461 for the view, US-T1236 for the rules, `Combat/Exclusion.h`). Whoever holds most of Earth's
people keeps the burn line. The setting is `biomass.exclusion` (on). The Earth panel shows the line's strength and keeper.

| Burn line | Value |
|---|---|
| Upkeep (`biomass.burnLineUpkeep`) | 200000 cr a day |
| Paid: mends / unpaid: fails | 0.02 / 0.01 a day |
| Chance of a breach each month | 1%, plus 60% x what is missing of the line |
| A breach throws up | 3 globules of 1.2e6 t and 6 blooms, off Earth |
| Pay for a globule burned by another power's hull | 250000 cr |
| Unrest on Earth | +0.08 |

News tells when the line falls under 75, 50 and 25%, when a breach starts and when it is over.

Terraforming (US-T1238, `Economy/Terraforming.h`). For the player: pick a system on the galaxy map, and COMMAND lists the
worlds your power holds there that can be changed. Start, stop and resume it from there. In co-op it is a session command.

- A world must have solid ground, a bare-rock temperature of 180 to 320 K, 0.3 to 2 g and a settlement of 100000 people.
  Earth is left out. The power needs 1 billion credits to begin. In Sol that leaves Mars.
- Three stages, each a third of `economy.terraformYears` (default 12): air, water, life.
- It costs 400000 cr a day from whoever holds the world, and 40 t a day of nitrogen, then water, then machinery from the
  world's biggest port, never more than a tenth of its stock. Without the goods it runs at a quarter of the pace. Without
  the money it stops.
- Each stage done multiplies the people its settlements can house by 1.5 and their farms by 1.25.
- The globe changes with it: a blue rim of air, then haze and a bluer ground, then green (`BodyView::SetTerraformed`).
- Powers with over 1.5 billion credits and no war begin one of their own (`economy.aiTerraforms`, on), one at a time. If a
  world changes hands, the new holder goes on with it.

Status: built.

## 7.17 Threats from the sky and the dark

### Somnolith (code name Manalith)

For the player: a silent relic in the Nightglass system, to be looked at. It is not a threat and has no canon.

Nightglass is 6.4 ly out (RA 75, Dec 45), with the planet Wendmere and its moon Pale Wend. The relic is 3 km across at
21000 km, inclination 28. No gate goes there; only a ship's own FTL. Nightglass bodies cannot be targeted. Visual spec:
`docs/MANALITH_VISUAL_SPEC.md`. Rules: `Systems/ManalithSystem.h` (US-T458, T860).

Status: built.

### Void Raiders

For the player: ghost hulls that strike a ship waiting out its jump cooldown between stars. Tab pings; Shift+F3 runs dark.
What they are is revealed in stages as news.

Rules (`Systems/VoidRaiders.h`, US-T124): `HazardPerDay2` 0.18, `ShelterLy` 0.5, `StalkDays` 0.1, `DarkHazard` 0.25,
`LitHazard` 3, ping and cooldown 0.05, `PassiveSpot` 0.3, `DarkLose` 0.35, `PingBreakOff` 0.4, `ScrambleDays` 0.25,
`GhostWreckCredits` 250000. They never come near a star or void station.

Status: built.

### The Watcher

For the player: dread builds in the void. Contacts, voices, missing stars, lost time and worse. It only affects the
player's own hull.

Rules (US-T178, `Systems/VoidWatcher.h`): +0.05 dread per jump, +0.04 per day in the void, fades over 20 days; 2 signs a
day times dread squared. Stages at 0.15, 0.35, 0.6, 0.85: CALM, UNEASY, WATCHED, HUNTED, SEEN. `HeraldBoost` 2.

Status: built.

## Gaps

| gap | what it should do (concrete enough to code from) | where in the code it would go | size |
|---|---|---|---|
