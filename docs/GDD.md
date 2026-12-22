---
layer: design
status: living
---
# SpaceGod: game design document

The recipe for the whole game: what it is, how every part plays, what the numbers are, and what is still to build. This
page is the way in; the detail is in fourteen chapters under [gdd/](gdd/). A chapter says what is **built** and points
at the code that does it; where a chapter and the code differ, the code wins and the chapter is fixed. What is not built
is in each chapter's Gaps table and in the build list at the end of this page, one ticket for each.

What belongs in the product and what never does is [SPEC.md](SPEC.md). The rules that keep the game coherent are
[BIBLE.md](BIBLE.md). The dates and the powers are [HISTORY.md](HISTORY.md).

## The game in a paragraph

It is 1 January 3026. The Sol system is real, every planet where it will be on that date, and the stars beyond it are
settled by people who trade, vote, worship, rob and go to war whether or not anyone is watching. You are watching. You
are the SpaceGod: an unseen eye that can go anywhere, bend time, lean on a world's opinion, and drop into any machine in
the galaxy and fly it with your own hands. Alone or with friends, in true scale or in a scale made for playing.

## Pillars

Every feature serves one of these. One that serves none is cut.

1. **Flying is fun.** The first ten seconds in any seat feel good before anything is explained. When realism and feel
   disagree, there is a setting, and feel is the default.
2. **The world does not wait.** Prices, wars, opinions and pirates move by themselves, for reasons the player can find.
   Nothing is spawned for show that the simulation does not own.
3. **Anything you can see, you can be.** If it is a machine and it is on screen, you can take its seat. One place, one
   clock, no loading between the galaxy and the cockpit.
4. **Two scales, one game.** True scale is awe; the playable scale is the game. One button swaps them and every rule
   holds in both.
5. **The past can be put right.** Hold to rewind, on one timeline. Failure costs seconds, so risk is worth taking.

## Loops

| How long | The loop |
|---|---|
| Seconds | Aim, manage power and heat, use the ship's drift; read a hit by its light and sound ([2](gdd/02-pilot-mode.md), [3](gdd/03-combat.md)) |
| Minutes | See something from the god view, take a seat, fight or haul or rob, see what it changed, go back up ([1](gdd/01-god-mode.md), [10](gdd/10-missions-and-career.md)) |
| An hour | Earn money, rank and standing; buy a hull; go one system further out ([4](gdd/04-economy.md), [6](gdd/06-travel.md)) |
| Many hours | Build a house, a name with a power or a clan, and a galaxy that turned out this way because of you ([5](gdd/05-piracy-and-law.md), [7](gdd/07-expansion-and-civilisation.md)) |

## The player's way through

1. **First ten minutes.** Quick Start opens on Sol from above. The tutorial walks the camera, a selection, a ride-along
   and one fight, and ends with the player in a fighter that has just won.
2. **First evening.** Missions, a first port, a first trade and a first bounty. The player finds out that a crime needs a
   witness, that a price has a reason, and that holding one key undoes a death.
3. **First week.** Their own hulls, a rank, a side in a war, gates to other stars, a god's nudge that swings an election.
4. **After that.** The frontier past fifty light years, relics, a house that runs itself, and a campaign to finish.

## Two ways to play, one world

**God mode** is looking, choosing and leaning: free camera, time from paused to years a second, selection cards, map
layers, influence spent on societies, and orders. **Pilot mode** is hands on: one seat, its instruments, its limits.
The change between them is a key and a second of flight through the machine's hull. The simulation is the same in both;
the god sees everything, the pilot sees what the seat's sensors see.

## The chapters

| | Chapter | What it covers |
|---|---|---|
| [01](gdd/01-god-mode.md) | God mode | The free camera, the map, time, selection, the unseen hand, taking a machine |
| [02](gdd/02-pilot-mode.md) | Pilot mode | Every seat: helm, craft, gun, station, mech, repair robot, satellite; flight models |
| [03](gdd/03-combat.md) | Combat | Battles, weapons, damage, subsystems, shields, boarding, carriers, the war AI |
| [04](gdd/04-economy.md) | Economy | Goods, markets, haulage, mining, contracts, the house and its fleet, money |
| [05](gdd/05-piracy-and-law.md) | Piracy and law | Crimes, witnesses, bounties, patrols, clans, smuggling, robbery |
| [06](gdd/06-travel.md) | Travel | Cruise, hyperlanes, jump gates, FTL, docking, fuel, the two scales |
| [07](gdd/07-expansion-and-civilisation.md) | Expansion and civilisation | Powers, colonies, war, diplomacy, research, opinion, belief |
| [08](gdd/08-lore.md) | Lore | History to 3026, the powers, the Exclusion, the Encyclopedia, how text gets in |
| [09](gdd/09-galaxy-and-frontier.md) | Galaxy and frontier | Sol, real stars, made systems, survey, relics, anomalies |
| [10](gdd/10-missions-and-career.md) | Missions and career | Rewards, ranks, missions, events, the tutorial, hour one to hour fifty |
| [11](gdd/11-interface-and-controls.md) | Interface and controls | Menus, HUD, panels, every control scheme, settings |
| [12](gdd/12-audio-and-radio.md) | Audio and radio | Music, effects, ambience, radio, voices, captions |
| [13](gdd/13-art-and-effects.md) | Art and effects | Art direction, sources, lighting, every effect, performance |
| [14](gdd/14-session-and-technology.md) | Session and technology | Co-op, saves, rewind, architecture, packaging, releases |

## How something new gets in

1. **It is written here first**, in its chapter: what the player does, what it changes, its numbers, where the code goes.
2. **It gets a ticket**, and its row moves from a Gaps table into the chapter's text when it is built.
3. **Its numbers are settings**, in `Data/GameSettings.json`'s schema or the feature's own tune file, never bare
   constants.
4. **If a player sees it, it gets a line in the asset catalogue** (`Data/Assets/Assets.json`): a name, what it should look
   like, and the stage that shows it. Then it can be shown alone in the Developer Scene
   ([DeveloperScene.md](DeveloperScene.md)) and signed off.

## Sign-off: when an asset is ready to publish

An asset is a hull, a station, a weapon, an explosion, a shield, a drive, a signal or a world: anything whose look can be
wrong. Code being finished does not make one ready. The owner does:

1. The Developer Scene takes its stills: `sg.DevScene shots <folder>`; they are kept in `Data/Assets/Shots/`.
2. SpaceGod.Studio's **Assets** tab shows each asset's stills, or its YouTube video when a link has been pasted, with what
   it is supposed to look like.
3. **Launch in the game** opens the Developer Scene on that one asset, to see it move.
4. The owner approves it, or sends it back with a note. The word is kept in `Data/Assets/Signoff.json`.
5. If an approved asset's stills are taken again and differ, its approval lapses and it asks to be looked at again.

The game's art is publish-ready when the tab says every asset is approved.

## Still to build

Everything the chapters describe that the code does not do, under US-T1184. Size: S is under a day of work for one
person, M a few days, L a week or more. The order is by what a player would miss first.

### First: small things a player meets

| Ticket | What | Chapter | Size | When it is done |
|---|---|---|---|---|
| US-T1188 | Key names in the help match the bindings (built) | [11](gdd/11-interface-and-controls.md) | S | The role panels, tutorial, manual, drift help and HUD-mode text name roll, match speed and drift as they are bound now, read from the live bindings where they can be |
| US-T1189 | A key and a badge for the Missions board (built) | [10](gdd/10-missions-and-career.md) | S | One key opens the Missions board, and the quiet HUD shows a badge when an offer arrives |
| US-T1190 | Set the callsign in the game (built) | [10](gdd/10-missions-and-career.md) | S | A text field on the Missions board's pilot line sets the callsign |
| US-T1191 | Opportunity pay follows the difficulty (built) | [10](gdd/10-missions-and-career.md) | S | Event director payments go through Difficulty::PayFor, as contracts do |
| US-T1192 | Every reward is money the player can spend (built) | [4](gdd/04-economy.md) | S | Pirate kill, survey, derelict and harvest pay reaches the purse a port takes payment from |
| US-T1193 | The player pays lane and gate tolls (built) | [4](gdd/04-economy.md) | S | Joining a lane and crossing a gate charge the hull the toll the AI pays, and a crossing takes its days on the clock |
| US-T1194 | Sell or scrap a hull the house owns (built) | [4](gdd/04-economy.md) | S | The fleet panel sells a hull at a yard for part of its price less damage, or scraps it |
| US-T1195 | Buy every hull a yard builds (built) | [4](gdd/04-economy.md) | S | The buy list offers each class the yard builds, warships gated by standing |
| US-T1196 | Taking another power's hull or money is theft (built) | [5](gdd/05-piracy-and-law.md) | S | Enlisting a hull or draining a purse the house does not own needs payment or records a crime with its bounty |
| US-T1197 | Powers ban goods (built) | [5](gdd/05-piracy-and-law.md) | S | Each power has a banned list that patrols seize, back doors pay for and the market panel shows |
| US-T1198 | Mines can be shot (built) | [3](gdd/03-combat.md) | S | Mines have hit points and point defence and guns clear them |
| US-T1199 | Losing a controller pauses the game (built) | [11](gdd/11-interface-and-controls.md) | S | A pad or stick unplugged in play pauses and says so, and play goes on when it returns |
| US-T1200 | Cruise and FTL effects on every ship (built) | [13](gdd/13-art-and-effects.md) | S | AI hulls show the cruise and FTL flashes the helm's hull shows |
| US-T1201 | Vents follow the halves of a split wreck (built) | [13](gdd/13-art-and-effects.md) | S | Fire and gas come from the drifting bow and stern, not from where the hull was |
| US-T1202 | Stations are drawn from inside (built) | [1](gdd/01-god-mode.md) | S | The god's inside view shows a station's decks as it does a hull's |
| US-T1203 | A crash leaves a report (built) | [14](gdd/14-session-and-technology.md) | S | The next start after a crash says so and names the folder with the log and dump |
| US-T1204 | The Piper message says what happens (built) | [12](gdd/12-audio-and-radio.md) | S | The log says Windows speech takes over when Piper is missing |

### Second: systems that make the hours worth it

| Ticket | What | Chapter | Size | When it is done |
|---|---|---|---|---|
| US-T1205 | One wallet for the player (built) | [4](gdd/04-economy.md) | L | The player has one purse that ports, fines, repair and fuel spend, and a navy hull no longer hands over its navy's treasury |
| US-T1206 | More kinds of mission, paid (built) | [10](gdd/10-missions-and-career.md) | M | Recon, salvage, ferry and strike missions, paid in credits by difficulty, with the pay on the board |
| US-T1207 | A campaign to finish (built) | [10](gdd/10-missions-and-career.md) | L | A chain of objectives over war, frontier and relics with a visible end and a reward |
| US-T1208 | A pirate career (built) | [5](gdd/05-piracy-and-law.md) | L | Join a clan at a haven, take its jobs, rise in it, share its plunder and be hunted for betraying it |
| US-T1209 | Surrender to the law (built) | [5](gdd/05-piracy-and-law.md) | M | A wanted player can give up cargo and money or serve time, or pay a fine in parts |
| US-T1210 | The cruise drive has a cost and a limit (built) | [6](gdd/06-travel.md) | M | Crossing a system burns reaction mass by mass and distance, at a speed set by the hull |
| US-T1211 | Flying by hand burns reaction mass (built) | [4](gdd/04-economy.md) | M | Thrust and boost use propellant, so refuelling matters away from FTL |
| US-T1212 | Dock by flying there (built) | [6](gdd/06-travel.md) | M | Docking needs the hull close and slow, with an automatic approach on the same key |
| US-T1213 | The berth survives a save (built) | [2](gdd/02-pilot-mode.md) | M | A docked hull loads docked and leaves from its berth |
| US-T1214 | Tow a hull (built) | [6](gdd/06-travel.md) | M | The tractor takes a derelict or crippled hull to a yard for salvage or rescue pay |
| US-T1215 | Plan a whole trip (built) | [6](gdd/06-travel.md) | M | One route to any port over lanes, gates and FTL with its time, fuel and toll, flown by one autopilot |
| US-T1216 | A bought hull is built (built) | [4](gdd/04-economy.md) | M | A hull ordered at a yard takes its build points and is delivered when done |
| US-T1217 | Orders from the god view (built) | [1](gdd/01-god-mode.md) | L | Select ships and order them to move, attack, defend, follow or hold, limited by Influence |
| US-T1218 | Select several ships (built) | [1](gdd/01-god-mode.md) | M | Shift click or a box picks several ships and orders go to all of them |
| US-T1219 | Stage a battle (built) | [1](gdd/01-god-mode.md) | M | Pick hulls, sides and a place, start the fight and replay it |
| US-T1220 | Powers on a thing (built) | [1](gdd/01-god-mode.md) | L | Influence buys the god a mend, a shield, a silence or a strike on what is selected |
| US-T1221 | The satellite seat has a job (built) | [2](gdd/02-pilot-mode.md) | M | A satellite can sweep for contacts, relay or jam |
| US-T1222 | A pilot sees only what the seat senses (built) | [1](gdd/01-god-mode.md) | M | Weapon fire, wrecks, craft and mechs outside the seat's contacts are not drawn |
| US-T1223 | Joystick buttons and hats (built) | [11](gdd/11-interface-and-controls.md) | M | Buttons and hats can be bound in any slot |
| US-T1224 | Photo mode (built) | [11](gdd/11-interface-and-controls.md) | M | A free camera with time stopped, the HUD off, lens and roll, and a picture key |
| US-T1225 | Docking talk on the radio (built) | [12](gdd/12-audio-and-radio.md) | M | Arrivals and departures are heard asking for and getting clearance |
| US-T1226 | Sound for the mech, the repair robot and possession (built) | [12](gdd/12-audio-and-radio.md) | M | Footfalls, jump jets, the torch and the crossing are heard |
| US-T1227 | Achievements (built) | [10](gdd/10-missions-and-career.md) | M | A list on the profile fed by the tally, medals, discoveries and contracts |

### Third: depth

| Ticket | What | Chapter | Size | When it is done |
|---|---|---|---|---|
| US-T1228 | Stations fight and fall (built) | [3](gdd/03-combat.md) | L | Yards, factories, habitats and depots join a battle, can be disabled or taken, and lose output when hurt |
| US-T1229 | Fly a ship into its berth (built) | [2](gdd/02-pilot-mode.md) | L | A helm hull is flown into a berth or a bay with guidance, and the port opens on arrival |
| US-T1230 | Land on a planet (built) | [2](gdd/02-pilot-mode.md) | L | Approach a surface port, land, trade and lift off, seen from outside |
| US-T1231 | Kardashev tiers gate the navies (built) | [7](gdd/07-expansion-and-civilisation.md) | M | A power builds a class of warship only once its index unlocks it |
| US-T1232 | AI powers choose research and build plans (built) | [7](gdd/07-expansion-and-civilisation.md) | S | A strategy review picks a research track and a build plan that fit the war and the purse |
| US-T1233 | More than one war at a time (built) | [7](gdd/07-expansion-and-civilisation.md) | S | Powers not already fighting can go to war while another war runs, up to a set number |
| US-T1234 | War opinion moves the war (built) | [7](gdd/07-expansion-and-civilisation.md) | S | War news moves WarHawk, and WarHawk moves the odds of war and recruiting |
| US-T1235 | Faith in the god counts (built) | [7](gdd/07-expansion-and-civilisation.md) | M | Devoted worlds grow Influence and doubting worlds resist the god's hand |
| US-T1236 | The Earth Exclusion has upkeep and breaches (built) | [7](gdd/07-expansion-and-civilisation.md) | S | The burn line costs its keepers, and a breach is an event to fight |
| US-T1237 | A technology tree (built) | [7](gdd/07-expansion-and-civilisation.md) | L | Named technologies with prerequisites, each changing a real number |
| US-T1238 | Terraforming (built) | [7](gdd/07-expansion-and-civilisation.md) | L | A long project that makes a world more livable, and shows it |
| US-T1239 | Moons beyond Sol (built) | [9](gdd/09-galaxy-and-frontier.md) | M | Planets of other systems have moons with real orbits |
| US-T1240 | Known planets round real stars (built) | [9](gdd/09-galaxy-and-frontier.md) | M | Catalogue stars carry their confirmed planets |
| US-T1241 | Colonies beyond the gates (built) | [9](gdd/09-galaxy-and-frontier.md) | L | Powers settle discovered systems by colony ship, so the frontier fills |
| US-T1242 | Relic chains (built) | [9](gdd/09-galaxy-and-frontier.md) | M | Pieces from several sites make a story and a reward |
| US-T1243 | Radio lines can come from the lore library (built) | [8](gdd/08-lore.md) | S | Chatter reads a bark pool by situation and faction, falling back to the built-in lines |
| US-T1244 | Canon for the powers beyond Sol (built) | [8](gdd/08-lore.md) | M | History, founding and seat for the Centauri powers and the nearby societies |
| US-T1245 | Famous people and ships (built) | [8](gdd/08-lore.md) | M | Figures and ships of each era with an article, and a wreck or museum where one survives |
| US-T1246 | History by era in the Encyclopedia (built) | [8](gdd/08-lore.md) | M | Articles per era and event, opened by visiting their place |
| US-T1247 | Approved lore ships with the game | [8](gdd/08-lore.md) | L | The Prose drafts the owner approves are pulled in for every faction, place, hull and book |
| US-T1248 | Other languages (built) | [11](gdd/11-interface-and-controls.md) | L | UI and help text in string tables with a language setting |
| US-T1249 | Hangar doors and spinal guns from the kit (built) | [13](gdd/13-art-and-effects.md) | S | Both use kit parts when the pack is present |

Also open, from before this document: loading screen, shader cache and a clean first start (US-T993), and the frame rate
of the five-carrier fight (US-T896).

## Questions only the owner can settle

The document and the code disagree here on what the game is meant to be. Nothing has been changed.

| Question | SPEC.md says | The code does |
|---|---|---|
| Named civilisation crises | Never in the product (2.2) | Famine, plague, secession and others run (`GalaxyLife.cpp`, `Culture.cpp`, `Politics.cpp`, `Health.cpp`) and the god can cause some (`CivHandCommands.cpp`) |
| Text reworded by a language model at run time | Never in the product (2.2) | `GameVoice.cpp` can, off unless turned on (US-T139) |
