---
layer: design
status: living
---
# 10. Missions and career

What the player is offered to do, what it pays, and what carries them from minute one to hour fifty. Numbers are from
the code; where a doc differs, the code wins. Core paths are under `Cpp/Source/SpaceGodCore/`, game paths under
`Cpp/Source/SpaceGod/`.

## 10.1 The reward currencies

| Currency | Earned by | Spent or read by | Code |
|---|---|---|---|
| Credits | missions, contracts, opportunities, bounties, harvest protection, trade, salvage, ransom | ships, fittings, trade, charters | `Economy/`, `Law/` |
| Faction standing | missions (+3), contracts, opportunities, pirate kills | who hires and who lets you dock | `Law/Law.cpp` |
| Pilot merit | missions (+10) and battle contribution | rank | `Combat/PilotCareer.cpp` |
| Influence (god XP) | talking a squad down, piloting, contracts, discoveries, objectives | levels 1 to 10 | `Embodiment/` |

## 10.2 Missions (the war's asks)

**For the player.** Short paid jobs. Most drop them straight into a fight; recon, salvage and ferry runs are flown in two
legs. Tickets US-T812 and US-T1206. Status: built.

**Sees and does.** `Shift+F7` opens the Missions board, and a MISSIONS badge at the screen's edge says how many offers
came in since it was last open, in the quiet HUD too (US-T1189). The board lists offers with their kind, patron and pay, and Brief, Accept and Launch. Accept drops the player into the
fight through Fly this. For a recon, salvage or ferry run it selects the world to fly to, marks the goal on the HUD and
says what to do next, and Launch reads Locate. Only one mission is accepted at a time. A result banner ("MISSION COMPLETE" or "FAILED") shows
for 8 s (US-T903), and the debrief is on the board.

**Rules** (`Combat/PilotCareer.h/.cpp`, generated in `World::UpdateAdventures` while a player is present):

| Kind | Offered when | Succeeds when |
|---|---|---|
| `DefendStation` | a live battle has a station on one side | that side wins |
| `StrikeCapital` | a live battle with a capital still standing (and no station) | at least one capital crippled |
| `EscortConvoy` | a director convoy-escort opportunity | the ship is safe and the fight not lost, or the opportunity completed |
| `InterceptRaid` | a director pirate-ambush opportunity | the raid is beaten |
| `StrikeGroup` | a live battle of ships with no station or capital, a lawful side facing two hulls or more | the field is won, or 3 hulls destroyed |
| `Recon` | a charted port whose owner is at war with a lawful power | the ship passes within 20,000 km of its world, then reaches the patron's port |
| `Salvage` | a wreck by a world, its owners' port still standing | the ship passes within 2,000 km of the wreck, then reaches that port |
| `Ferry` | a port under half its wanted stock of a good its owner has spare elsewhere | the ship calls at the port that has it, then at the port that lacks it |

Recon, salvage and ferry runs are on offer one of each at a time, for 2 days. The second leg must be flown in the hull
that flew the first; losing it, or leaving the system in it, fails the mission. What is carried takes no hold space.
A port is reached at the same distance as for a contract.

**Pay** (US-T1206). A mission pays its share of the setting `missions.pay` (100 k cr), capped at what the patron holds,
out of the patron's treasury into the house account, scaled by `Difficulty::PayFor`. The board shows the scaled figure.
Shares: strike capital 2.5, defend station 1.8, strike group 1.4, intercept 0.9, salvage 0.8, recon 0.7, escort 0.6,
ferry 0.5. An escort or intercept also earns its opportunity's own reward when that is seen through.

| Constant | Value |
|---|---|
| Scan interval | 0.002 days |
| `MaxOpen` | 6 |
| `OfferDays` (battle missions) | 0.5 |
| `HistoryCap` | 30 |
| `MissionMerit` | 10 |
| `MissionStanding` | 3 (`Law::Credit`) |

Missions also earn merit and standing. Titles are "Operation" plus one of 16 words (Hammerfall, Lantern,
Iron Veil, Nightjar, Cold Harbor, Sabre, Long Watch, Ember, Black Tide, Kestrel, Bulwark, Far Light, Thunderhead,
Silent Oath, Gauntlet, Meridian). Generation draws no random numbers.

**Opening skirmish** (US-T919). 120 s after the career is made, if there is no battle and no fight on offer, two pirate
destroyers and the Sol frigate "SFS Vigilant" start a fight near the nearest world.

**Console.** `sg.Missions [show|accept <n>|callsign <name>]`.

**Touches.** Fly this (`UnitySpaceApp.Embodiment.cpp`) picks a free fighter or launches one from a carrier, else the
ship's helm, and sets warp 0. Losing the player craft returns to command (US-T904).

## 10.2b The campaign

**For the player.** One chain of nine objectives with an end. Ticket US-T1207. Status: built.

**Sees and does.** The Campaign button on the Missions board opens its page: the objectives by chapter, the one in hand
with its count and a hint, and what each pays. Each one done is a notice and a line in the news. The last opens the page
by itself, reading CAMPAIGN COMPLETE with how long it took and what it paid. The game runs on afterwards.

| Chapter | Objective | Counts | Pay, share of `missions.pay` |
|---|---|---|---|
| The war | Win a fight | the career's victories, every system | 0.5 |
| The war | Fly three missions to success | missions won | 1.5 |
| The war | Cripple an enemy capital | capitals crippled | 2.5 |
| The frontier | Fly to a star 50 light-years from Sol | the system the flown hull is in | 2 |
| The frontier | Make ten first discoveries | the survey ledger's firsts | 2 |
| The relics | Cut into a relic | relics read | 3 |
| The relics | Read a whole relic chain | 3 relics read | 5 |
| The way home | Win three more fights | victories since the last objective | 4 |
| The way home | Bring a relic part home to Sol | a hull with a part, flown in Sol | 5, and `missions.campaignReward` (5 M cr) |

**Rules** (`Combat/PilotCampaign.h/.cpp`, run by `Galaxy::AdvanceTo`, saved with the territory). Only the objective in
hand counts at any moment, but it counts what was done before it was set, so an older save catches up at once and is
paid. Only "Win three more fights" starts from nothing. Pay goes through `Difficulty::PayFor` into the house account.
Each objective gives 25 Influence XP and the last 300 and the Campaign Star medal. In co-op the campaign is shared, and
the flown-hull objectives read the hull at the helm. Nothing is scripted into the world and nothing is drawn at random.

## 10.3 Pilot career

**For the player.** A record that says who they are and how they did. Status: built.

- **Callsign.** Default "Alpha One". The field on the board's pilot line sets it (24 letters at most; Enter or SET keeps
  it, Esc leaves it), as does `sg.Missions callsign <name>`. In co-op it is everyone's (US-T1190).
- **Rank** by merit. Merit also grows from `BattleContribution` standing for any fight, so an unflown fight that earns
  something still gets a "Sortie:" debrief.

| Merit | 0 | 20 | 50 | 100 | 180 | 300 | 500 | 800 |
|---|---|---|---|---|---|---|---|---|
| Rank | Ensign | Lieutenant (j.g.) | Lieutenant | Lt. Commander | Commander | Captain | Commodore | Rear Admiral |

- **Medals** (once each): Combat Wings (first sortie), Ace's Star (5 or more kills, hulls plus craft), Capital Strike
  Cross (a capital crippled), Carrier Shield (carriers saved and won), Medal of Valor (won with 3 or more hull kills),
  Distinguished Service Medal (5 missions won).
- **Tally:** Sorties, Victories, Defeats, Kills, CraftKills, CapitalsCrippled, CarriersSaved, CraftLost, MissionsWon,
  MissionsFailed.

The board (`UI/Hud.Missions.cpp`, 760 wide, US-T906) shows the pilot line, rank, medals, mission rows, the briefing or
newest debrief, and "Back to command".

## 10.4 Opportunities (the event director)

**For the player.** Things that happen nearby that can be answered or ignored. Status: built.

**Sees and does.** The Opportunities drawer and world markers (`UI/Hud.Panels.cpp`, `DrawOpportunityBoard`). Callers'
lines vary through `StoryHooks` (presentation only).

**Rules** (`Events/EventDirector`): at most 5 active; spawned within 0.3 AU (bounties 2 AU); arrival at 150,000 km,
pods at 50 km; scanned every 0.002 days; history 40; bait share 0.35. Priority when choosing: distress and pods,
escort, ambush, bounty, derelict, wreck, anomaly. A patron that will not hire is skipped. The patron pays from its
treasury, capped by it.

| Kind | Pays (cr) | Standing | Ends or expires | Rest days |
|---|---|---|---|---|
| Distress, under attack | 100,000 + 2% of cargo value | 6 | when the battle ends; 0.25 d | 1 |
| Distress, adrift | 60,000 | 3 | on arrival; 1 d | 1 |
| Distress, dry tanks | 50,000 | 3 | pumps 30% of the target's capacity, keeping half your own tanks; at least 5%, or a quarter of your own if less | 1 |
| Distress, lure (bait) | reads as adrift; sprung, an ambush of 300,000 | 8 | 0.5 d | - |
| Derelict | 180,000 military, 60,000 civil, + 15,000 per survivor | +4 per survivor | working the hulk; min(5 d, derelict life + 25) | 1000 |
| Wreck | 25,000 | - | 6 d | 1000 |
| Pirate ambush | 300,000 | 8 (pirate hunters) | 2 d | 4 |
| Convoy escort | 80,000 + 3% of cargo value | 5 | the lane leg ends | 2 |
| Bounty | 650,000 + the law bounty | 10 | 12 d; alive full, dead half on a scanned wreck | 30 |
| Escape pods | 8,000 per person rescued; pirates 20,000 per head | 5 (pirates 3) | at the pod | 1000 |
| Anomalies | Ghost transponder 120,000; venting ice 60,000 + 1 He-3 crate; lensing 220,000; silent pod 40,000 + platinum; old probe 150,000 + electronics | - | 3 d | 1000 |

Credits are scaled by the `pay` difficulty factor, as contract pay is (US-T1191). The patron still pays what it offered.

## 10.5 Contracts (F7 board)

**For the player.** Paid work taken at a port. Status: built.

`ContractKind`: Freight, Passengers, Colonists, Escort, Patrol, Survey, Bounty. States: Open, Taken, Completed, Failed,
Abandoned, Expired. The player takes one at the board alongside the port (`Economy/Contracts.cpp`).

| Rule | Value |
|---|---|
| Board cap | 14 |
| Offer life | 12 days (survey 30) |
| NPC take chance | 0.6 |
| History cap | 200 |
| Standing: complete / urgent / fail / abandon | 2 / 3 / 6 / 4 |
| Minimum standing to take / to dock | -10 / -25 |
| Influence on completion | 40 + min(60, pay / 20,000) |

Price = round to 100 of (base + perAU x AU) x (1 + 2 x danger) x (1 + 0.5 x urgency).

| Kind | Base | Per AU | Deadline (days) |
|---|---|---|---|
| Freight | goods + 20,000 + 15% of goods | 30,000 + 10% of goods | max(5, 3 x travel x (1 - 0.4 x urgency)) |
| Passengers | 2,500 per head | 3,000 per head | max(6, 3 x travel) |
| Colonists | 150 per head | 200 per head | max(6, 3 x travel) |
| Escort (cargo 2,000,000, window 1 d) | 60,000 + 2% of value | 40,000 | - |
| Patrol (station 1 d, danger 0.3) | 120,000 | - | 12 |
| Survey | 50,000 | 40,000 | max(10, 3 x travel) |
| Bounty | the law total (at least 100,000) | - | 60 |

Pay uses `Difficulty::PayFor`. Refusals are `TakeOutcome`: NotOpen, NotOffered, NotHere, NoRoom, Unarmed, NoGoods.

## 10.6 Other paid work

| Work | Rule | Code |
|---|---|---|
| Charters | offers every 5 d, up 15 d, at most 8, term 30 to 120 d, recall costs 10 days' hire; on the trade desk | `Economy/Charters` |
| Gas-harvest protection | 6 d offers, 2 open per works, 45,000 x orbits x (1 + danger), standing +3 / -5; Home takes it, Shift+Home raids a skimmer | `Economy/GasHarvest`, `HarvestPlay.cpp` |
| Pirate kills (US-T958) | 1% of the hull's yard price (`law` knob `pirateKillPay`, 0 to 0.1) and +2 standing | `Law/Law.cpp` |
| Law bounties and prisoners | kill bounty 40,000; robbery 30,000; ransom 20,000; dead pays half; ransom share 0.75, at least 50,000 | `Law/Outlaws` |
| Smuggling and the black market | premium price against customs risk | `Economy/`, `Law/` |
| Relic salvage | within 5,000 km, speed matched to 0.05 km/s, cut 20 s, yields 2 to 8 | `Relics` |
| Exploration surveys | within 100,000 km; Influence 15 per star, 5 per find | `Exploration` |

## 10.7 God objectives and the living war

**For the player.** Strategic asks tied to live wars. Ticket US-T105. Status: built.

One Take or Hold objective per live war: Offered, Accepted, Declined, Completed, Failed or Lapsed. Completion gives 150
Influence. Lasting consequences follow: refugee tribes (share 0.15, at least 500 people, 30 days fleeing, 180 brewing,
a plot every 240). They show in the bottom drawer's Objectives tab (`Systems/LastingConsequences`).

## 10.8 Influence (god progression)

Ticket US-T140. Levels 1 to 10, XP to reach level L is 50 L (L - 1). Titles: Whisper, Murmur, Voice, Presence, Hand,
Will, Dominion, Sovereign, Ascendant, Godhead.

| Source | XP |
|---|---|
| Talk a squad down | 25 |
| Take a pilot for the first time | 10 |
| Pilot interventions | 20 x owned |
| Pilot promotion | 30 + 20 x rank |
| Contract completed | 40 to 100 |
| Discovery: star / other find | 15 / 5 |
| Objective completed | 150 |

Hulls have a tier that Influence unlocks: most hulls 1, gunship and corvette 2, frigate and destroyer 3, cruiser 4,
carrier and battleship 5, command cruiser 6, gate breaker 7; station 3, gate fort 5, satellite 1. The setting
`gameplay.freePossession` ("Free possession", `PlayerOptions.cpp`) is **on by default**, so in solo play the limits do
not apply unless the player turns it off. Co-op always applies them.

## 10.9 Encounters (hails)

Hailing opens a conversation from the Prose pools (Hail, Trader, Patrol, Pirate, Distress, Surrender, Station). Verbs:
Hail, AskAdvice, AskNews, AskTrade, Buy, AskStory, AskRumours, Threaten, AcceptSurrender, RefuseSurrender, Plunder,
LetGo, SignOff. Status: built (`Lore/Encounters`).

## 10.10 New game, situations and difficulty

**New Game** (US-T247) sets:

| Field | Values |
|---|---|
| Date | default 3026-01-01 12:00; years 1900 to 3100 |
| Seed | default 1977; random 1 to 999999; words are hashed |
| Situation | God view by Earth; fighter pilot on patrol; freighter captain ("Wayfarer", 250,000 cr); capital helm in a war zone (the largest lawful capital in a live fight, else a Home Guard cruiser against a destroyer, 2 corvettes, a fighter and an interceptor) |
| Difficulty | see below |

Quick Start skips the page: Sol, god view.

**Difficulty** (US-T253), `gameplay.difficulty`: Story, Normal, Hard, Custom. It affects only units the player holds.
It is saved, and in co-op the host's applies to everyone.

| Factor | Custom key | Range | Story | Normal | Hard |
|---|---|---|---|---|---|
| Damage taken | `gameplay.custom.damageTaken` | 0.25 to 2.5 | 0.5 | 1 | 1.5 |
| Enemy accuracy | `gameplay.custom.accuracy` | 0.25 to 2 | 0.6 | 1 | 1.3 |
| Enemy lock time | `gameplay.custom.lockTime` | 0.25 to 3 | 2.0 | 1 | 0.6 |
| Pirate aggression | `gameplay.custom.pirateAggression` | 0 to 2 | 0.4 | 1 | 1.6 |
| Contract pay | `gameplay.custom.pay` | 0.25 to 3 | 1.25 | 1 | 0.85 |
| Reaction time | `gameplay.custom.reaction` | 0.25 to 3 | 1.6 | 1 | 0.65 |

## 10.11 Teaching the first session

**Tutorial** (US-T254). 13 steps: Swim and look; Select; Focus (F); Time warp; Scale (G); Navigator; Embody
(P / Shift+V); Fly and fire; Lock and missiles (T, right mouse); Hail (Shift+H); Let go (P); Market (M); Galaxy map
([). Offered once per profile after New Game; also from Help and Extras. Shift+Enter skips a step, Shift+Esc ends it.

**Hints** (16 s, once per profile, `controls.tutorialHints`, on by default): first battle, lane, gate, void stop,
boarding.

**First-session prompts** (US-T901, first Quick Start of a profile): Find a fight, Fly this, Let go, Switch scale.
Each completes after 20 s at most.

The tutorial's steps and the first-session prompts name the keys as they are bound now, so rebinding changes them.

## 10.12 What keeps a player going

| Time | Hook | Built by |
|---|---|---|
| Minute 1 | Quick Start, the god view, first prompts | US-T901 |
| Minute 2 to 10 | opening skirmish, Fly this, debrief, first medal | US-T919, US-T812 |
| Hour 1 to 5 | opportunities, contracts, rank, discoveries | director, boards |
| Hour 5 to 20 | ships and fleet, charters, trade, Influence, wars and objectives | economy, US-T105 |
| Hour 20 to 50 | the frontier past 50 ly, relics, society, galaxy-scale war | US-T1017 |

Achievements (US-T1227, `SpaceGod/Achievements.h`): 20 of them, fed by the career's tally, medals, rank and missions,
the god's contracts, discoveries and Influence level, and the ships owned. Each is toasted when earned and kept on the
profile with its date, not in a save; Main menu > Extras > Achievements lists them. An older save earns at once what it
already holds. Scripted runs earn none.

The campaign (10.2b) ties the war, the frontier and the relics together and has an end. Ranks top out at 800 merit, Influence at level 10.

## Gaps

None open.
