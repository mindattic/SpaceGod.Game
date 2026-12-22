---
layer: design
status: living
---
# 4. Economy

Status: built. The gaps are listed at the end.

The player buys, hauls, mines, sells and invests in a market that runs whether or not they are in it. Prices come
from stock and demand at each settlement, so news, war, piracy and strikes move them.

Code: `Cpp/Source/SpaceGodCore/Economy/`, port screens `Cpp/Source/SpaceGod/UI/Hud.Port.cpp`, `Hud.Boards.cpp`,
`Hud.Trade.cpp`, `Hud.Harvest.cpp`.

## 4.1 What the player does

| Action | Control |
|---|---|
| Request docking, open the port screen | Shift+M alongside a port |
| Market / cargo hold | M / I |
| Contracts / bounties / outfitting | F7 / F4 / F2 |
| Trade desk (runs, brokers, news, charters, insurance, warehouses, back door) | `\` |
| Your fleet | F10 |
| Tractor a cargo pod in | Shift+T |
| Cut rock with a mining laser | hold left mouse near a rock |
| Gas giant contract / raid a skimmer | Home / Shift+Home at a giant |

Port screen tabs: Market, Outfitting (yards only), repair, Contracts, Bounties, Fleet, Trade desk, Crew, Locals, News.
Docking takes a berth at the port's station, and the port flies the hull in (US-T1212). With every berth taken the hull holds in line (US-T435, US-T266).

## 4.2 Goods

16 goods (`Economy/Goods.cpp`). Base price is credits per tonne.

| Good | Base | Category |
|---|---|---|
| Food | 120 | Essential |
| Water | 30 | Essential |
| Medical supplies | 2,500 | Essential |
| Helium-3 | 3,000 | Volatile |
| Hydrocarbons | 90 | Volatile |
| Nitrogen | 40 | Volatile |
| Nickel-iron ore | 40 | Mineral |
| Copper | 300 | Mineral |
| Zinc | 150 | Mineral |
| Platinum-group metals | 20,000 | Mineral |
| Rare earth elements | 4,000 | Mineral |
| Titanium | 600 | Mineral |
| Refined alloys | 900 | Industrial |
| Electronics | 6,000 | Industrial |
| Machinery | 3,500 | Industrial |
| Munitions | 5,000 | Military |

## 4.3 Production and consumption

Recipes are per day at level 1 (`Economy/Industry.cpp`). Amounts are tonnes.

| Industry | Inputs | Output | Workers |
|---|---|---|---|
| Farm | Water 700, Nitrogen 60, He-3 0.4 | Food 420 | 1,440 |
| Pharma lab | Water 60, Hydrocarbons 50, Rare earths 0.6 | Medical 22 | 600 |
| Smelter | Nickel-iron 2,200, Titanium 90, He-3 0.8 | Alloys 800 | 930 |
| Electronics fab | Copper 160, Zinc 40, Rare earths 9, Platinum 1.2, Alloys 25 | Electronics 55 | 2,500 |
| Machine works | Alloys 280, Electronics 18, Copper 40 | Machinery 190 | 1,200 |
| Munitions plant | Alloys 90, Hydrocarbons 60, Electronics 8 | Munitions 55 | 900 |
| Shipyard | Alloys 300, Electronics 25, Machinery 40 | Build points | 4,000 |
| Mine | Machinery and He-3 in proportion to output | Ore | by ore |

- Mine inputs per tonne of output: Machinery 0.0012, He-3 0.00008. Bulk ore needs 365 workers per 12,000 t/day; copper,
  zinc and titanium 10 times that per tonne; platinum, rare earths and He-3 1,000 times.
- An input that is at least 2% of the total limits output. A smaller one only cuts efficiency, down to 0.55.
- A captured world is disrupted: `min(1, 0.25 + days/60)`. Unrest idles up to half. Farms and water or nitrogen mines
  ignore strikes and capture. Full storage throttles.
- Shipyard build points equal alloys consumed, capped at 400,000.
- Wages are value added x utilisation x 0.52. Wage tax 0.35 goes to the owner's treasury. Havens pay none.

### Industry review

Every 10 days each works is reviewed. Margin above 1.4 (1.0 if favoured), use above 0.8 and staffing at least 0.95
grow it 3%. Margin below 0.7 (0.4) or use below 0.2 shrinks it 2%. Level stays between 0.4x and 3x its start.

### Population

Per person per day: food 1.76 kg. Growth 0.00011/day, famine 0.004/day, sickness 0.0002/day. Population stays between
0.25x and 4x. Labour share 0.45. Migration 0.002/day.

## 4.4 Prices and markets

Price at a settlement (`Economy/Settlement.cpp`, `PriceAt`):

- target = daily flow x 20 days cover. With no flow the price is base x 0.25.
- ratio = target / (stock + 0.12 x target).
- price = base x ratio^0.75. With no demand, x 0.6. Clamped to base x 0.2 .. base x 6.
- A port keeps a reserve of 0.35 x target where it has demand. Storage holds 90 days. 90 days of history is kept
  (US-T263).
- Port tax is 4% on every sale and purchase (`Economy::PortTax`).
- The player's standing changes the price: up to 10% cheaper at +50, up to 30% dearer at -50 (chapter 5).

### Market shocks

`MarketShocks`: mine accident (0.0006/day), depletion, blight (0.00025/day), strike (cost of living above 1.3x wages,
120 day lag), rationing, blockade, embargo (war goods, 45 day memory). A price spike starts at 2.5x (system-wide 1.8x)
and clears at 1.6x (1.3x). The market panel shows what is happening now.

### Markets outside the trade

Local traffic (buses, taxis, skiffs, runabouts, tourers; at most 60 per system) is unarmed and outside the markets.

## 4.5 Freighters and trade routes

### AI trade

- A trader picks the best profit per day among its top few options. A run costs running cost, propellant and lane
  tolls; days are padded by 1.
- Running cost per day: courier 400, miner 1,200, others 1,500. Minimum load 2 t.
- Freighter carries 20,000 t (8 pods of 2,500 t) and any good. Miner 30,000 t: minerals, water, nitrogen,
  hydrocarbons. Courier 400 t: medical, electronics, platinum, rare earths, He-3.
- Essential goods below 0.7 of target earn a relief bonus from a lawful owner:
  shortfall x (600,000 + tonnes x base x 1.5).
- Dangerous routes are discounted.
- Interstellar runs need a 12% margin after a 3% per light-year markup, which is paid to gate owners
  (`Systems/InterstellarTraffic.h`). At most 4 runs per route (setting on the Economy page) and 25% of a system's
  freighters abroad.
- Couriers carry mail for 60,000 cr per light-year.

### Companies

AI trading companies (`Companies.h`): at most 8, one founded every 60 days, reviewed every 10. Founding capital is
2.2 x a freighter's price. Corporate tax 10%. Payback target 5 years. Resale 0.55, scrap 0.15, debt limit 4,000,000,
bankrupt after 180 days.

### Merchant escorts

Checked every quarter day, at most 60. Light escort 60,000 cr, heavy 140,000 cr, wage 4,000 cr/day.

## 4.6 Contracts

Kinds: Freight, Passengers, Colonists, Escort, Patrol, Survey, Bounty (`Contracts.cpp`). The player takes them at the
F7 board. Havens post none.

| Rule | Value |
|---|---|
| Offer lasts / board holds | 12 days (survey 30) / 14 |
| AI takes an open offer | 60% |
| Bulk lot / parcel | 8,000 t / 8 crates |
| Standing on completion | +2 (urgent +3) |
| Standing on failure / abandonment | -6 / -4 |
| Pay | (base + per AU x AU) x (1 + 2 x danger) x (1 + 0.5 x urgency), rounded to 100 |

| Kind | Base | Per AU |
|---|---|---|
| Freight | goods value x 1.15 + 20,000 | goods value x 0.1 + 30,000 |
| Passengers | 2,500 per head | 3,000 per head |
| Colonists | 150 per head | 200 per head |
| Escort | 60,000 + 2% of cargo value | 40,000 |
| Patrol | 120,000 | 0 |
| Survey | 50,000 | 40,000 |
| Bounty | the total bounty | - |

Delivery time allowed is `2 x sqrt(km / 0.003) / 86400 + 1` days. Contract pay goes to the taker's faction treasury.

## 4.7 Shipyards and hull prices

Hull price is build points x 1,200 cr (`Economy::HullCost`, `HullPrice`).

| Hull | Price | Hull | Price |
|---|---|---|---|
| Carrier | 108 M | Explorer | 6 M |
| Gate breaker | 96 M | Bomber | 5.4 M |
| Battleship | 84 M | Assault shuttle | 4.8 M |
| Command cruiser | 62.4 M | Recon fighter | 4.56 M |
| Cruiser | 36 M | Fighter, gunship, other | 3.6 M |
| Destroyer | 14.4 M | Capture tug | 3.36 M |
| Frigate | 12 M | Gate picket | 3 M |
| Freighter | 10.8 M | Interceptor | 2.64 M |
| Miner | 8.4 M | Courier | 1.8 M |
| Ore tug, lane tender, corvette | 7.2 M | | |

The player buys any class at a lawful port with a shipyard: the buy row in "Your fleet" steps through all 22
(`Holdings::YardClasses`, US-T1195). A warship is sold only to a house in good standing with the yard's owner:
`economy.warshipStanding` (5), and `economy.capitalStanding` (25) for a cruiser or anything bigger. The standing counted is
the best of the player's pilot and the house's captains. The price goes from the house account to the yard's owner. The hull is then built (US-T1216): each day the order takes build
points the yard has banked, up to `economy.slipRate` (1,000), until it has the hull's cost, and the ship is launched there.
A courier takes 2 days at that pace, a freighter 9, a battleship 70, and longer at a yard that makes less or is building
for its owner. "Your fleet" shows how far along each order is. Cancelling returns the price of the part not built. A yard
that stops dealing with the house stops work, and one that falls loses the hull. AI yards build with shipyard build
points. Warships and platforms cost 7.8% of hull price a year in upkeep.

"Sell" on a hull's row in "Your fleet" offers both ways out of it (US-T1194). A yard pays 0.55 of the price less the hull's
damage, and the hull flies the yard owner's flag from then on. The breakers pay 0.15 whatever its state. The hull has to
lie at a shipyard that deals with the house, with nobody at its helm, not in a fight and not out on charter. Its cargo is
sold with it, its captain is paid off and its insurance ends.

## 4.8 Fuel, ammunition and repair

- Reaction mass is water or hydrocarbons, with He-3 at 0.0005 t per tonne. Refuel at a port's market or repair tab.
- A tanker can be called: 40,000 cr plus 94.5 cr per tonne. AI tops up below 97%; lane rides burn none.
- At the helm the cruise drive, FTL jumps and the autopilot's run out burn reaction mass.
- So does flying by hand (US-T1211): `cruise.handBurn` (10) times what each change of speed takes by the rocket equation, and
  `cruise.boostBurn` (3) times that again on boost. Coasting burns nothing; flight assist's braking counts. A hull that
  runs dry drifts. It warns at 15%; then refuel at a port or call a tanker. Fighter seats and AI crews are not charged.
- Repair (`Combat/PortRepairs.cpp`, US-T266): hull costs 6,000 t of alloys and 400 t of electronics per km of hull;
  a mount 60 + 20 t per km (at least 0.5); shields 4 per km (at least 0.1); a missile 1.5 t of munitions, a round 0.05.
  Priced at the port's market, plus tax and yard labour.
- Outfitting: labour is 25% of the part's price, trade-in 50%.

## 4.9 Treasuries, taxes and money

Starting treasuries (`World.cpp`):

| Sol faction | cr | Alpha Centauri faction | cr |
|---|---|---|---|
| Sol Federation | 4 bn | Centauri Accord | 900 M |
| Outer Reach Compact | 3.5 bn | Toliman Combine | 700 M |
| Belt Consortium | 2.5 bn | Kentaurus Free Traders | 120 M |
| Independent | 600 M | The Long Dark (pirate) | 80 M |
| Black Banner (pirate) | 200 M | | |

Generated systems scale these. Income: port tax, wage tax, corporate tax, lane tolls, sales. Pirates add 1.5 M cr/day
(Sol). Sinks: warship upkeep, refits, hull building, losses.

Lane toll is 5,000 cr + 0.5 cr per tonne of mass, paid to the lane keeper (the biggest lawful settlement owner at the
ramp). Bulk freighters pay a share (`economy.freighterLaneToll`). Warships, patrols, pirates, tenders, tugs and haulers
pay nothing. The player's hull pays as any other does, on every lane it joins (US-T1193).

A jump gate charges the player's hull `economy.gateToll` (0.5, 0 to 5) of a lane toll for each light-year, plus the 3% per
light-year on bulk cargo that traders pay. Half goes to the owner of each end. Warships cross free. A toll the purse
cannot cover is owed: the purse goes below zero and the ship goes on.

### The player's money

- The player has one account, the house's (US-T1205). Purchases, repairs, refits, fuel, tolls and fines spend it, and
  every sale, contract, bounty and event pays into it, whatever hull they fly. Screens call it "Credits" or "account".
- The account goes with the player from system to system. Ships and property left behind spend and earn in it too.
- Flying another power's hull never touches that power's treasury, but for its service allowance: the power pays for the
  hull's fuel, repairs and ammunition up to `economy.serviceAllowance` (5% of the hull's price) in 30 days. The player
  pays the rest. New equipment is always the player's to pay for. The port screen shows what is left.
- Prize money (US-T1254): when the side the player fights on captures a ship, that side pays them `economy.prizeShare` (5%)
  of the hull's worth as it stands and of its cargo. The rest is the captor's. A staged fight pays nothing.
- A warehouse, plant, share or claim is sold on the fleet board (US-T1254) for `economy.propertyResale` (60%) of what it
  cost, a share by its worth today. A warehouse's goods go to the port's market with it (goods the port won't buy are moved out first);
  goods the port has no use for are given up. Its plants are sold first.
- A player who takes a first helm with no money and no ships gets `economy.openingPurse` (250,000 cr), once.
- Every reward goes into the purse the port takes payment from (`World::PayPlayer`, US-T1192): pirate kill pay, survey,
  derelict and wreck pay, and harvest contracts. A trade over the comms is paid from it too. Each hull also keeps a
  running profit (`Ship::Credits`), which is only its books.
- A Freighter captain start (US-T247) gives a freighter under the house flag and 250,000 cr.

## 4.10 Player property

| Property | Rules (`Holdings.h`) |
|---|---|
| Captain | 600 cr/day, skill 0.5 .. 1.5; quits after 5 unpaid days |
| Standing orders | Hold, Trade route, Mining, Escort, Patrol, Free trade |
| Repair | from 25% damage, 0.2/day |
| Warehouse | 2 M cr, 1,500 cr/day, 20,000 t |
| Station share | population x 250 x share, at most half; the button buys 5% |
| Claim | yield x base x 60; 300 cr/day; yield 4,000 x sqrt(40/base) t/day |
| Plant (US-T265) | price 90 days of output at base; 100 cr per worker per day + 2,000; idle cost 25%; 10 days of stock; raid 5%/day at full danger takes 30%, plant down 3 days |

A flown hull that is not the house's can be bought from its owner or stolen (US-T1196, chapter 5). Its cargo comes with it.
Neither works on a pirate hull, an escort, a wreck, a hull in battle or one already owned.

## 4.11 Trade desk

Ranks by net worth: Peddler 0, Hauler 20 M, Merchant 100 M, Shipowner 400 M, Magnate 1.5 bn, Merchant Prince 5 bn.
Each rank cuts broker fees 10% and insurance 5%.

| Setting (Settings > Economy) | Default | Range |
|---|---|---|
| `trade.charterHire` | 0.6 | 0.2 .. 1.2 |
| `trade.insuranceRate` (per year) | 0.05 | 0 .. 0.25 |
| `trade.insuranceCover` | 0.8 | 0.2 .. 1 |
| `trade.riskLoading` | 4 | 0 .. 10 |
| `trade.intelHalfLife` (days) | 8 | 1 .. 60 |
| `trade.brokerFee` (cr) | 40,000 | 0 .. 500,000 |
| `trade.customs` | 0.2 | 0 .. 1 |
| `trade.backDoorPremium` | 1.5 | 1 .. 4 |

- Premium per day = cover x rate / 365.25 x (1 + loading x risk) x (1 - discount). Above risk 0.85 nobody insures.
- Charters: posted every 5 days, open 15 days, at most 8, term 30 to 120 days, recall costs 10 days' hire.
- The back door (smuggling) and black market are in chapter 5.

## 4.12 Mining and harvesting

### Hand mining (US-T264)

Miners and tugs carry a grade 2 laser; yards fit up to grade 3. Ore goes to the grid hold as crates. A rare element
(under 1% of the rock) is enriched by the laser's vein factor, up to 5% share. Field ore adds 3%. Cutting on another's
claim is claim jumping.

| Grade | Range km | Seconds per fracture | Tonnes | Vein factor |
|---|---|---|---|---|
| 1 | 2 | 6 | 15 | 60 |
| 2 | 3.5 | 4 | 25 | 150 |
| 3 | 5 | 3 | 40 | 300 |

### Belt mining

Asteroid classes: carbonaceous, stony, metallic, cometary ice. Two capture tugs take about 24 days per rock of 40 to
140 m; backlog 4. Grinding runs at 20,000 t/day, 90% efficient. Ore leaves in 40,000 t convoys or after 30 days. Open
space holds 20 M t at most. Heavy lanes carry up to 150 M t at 600 km/s. Convoy theft 0.5%/day; escort cuts it by 75%.
Megastructures: shipyard, space elevator, Dyson ring.

### Gas harvesting (US-T146)

Every gas giant has 3 to 6 platforms. Platform tank 9,000 t, tanker 4,000 t. Contracts pay 45,000 cr per orbit (3
orbits by default), standing +3 or -5. Platforms are raided by pirates, bio mass, void raiders and rivals; the player
can raid one (piracy).

### Colonisation

Parties of 5,000. Founding costs 150 M, a reinforcement 40 M. An outpost becomes a colony at 25,000 people and 1,000
jobs.

## 4.13 Cargo hold

Each hull has a personal grid hold, in cells (`CargoHold.cpp`).

| Hull | Cells | Hull | Cells |
|---|---|---|---|
| Carrier | 10 x 8 | Destroyer | 6 x 5 |
| Battleship | 9 x 7 | Corvette | 5 x 4 |
| Command cruiser | 8 x 6 | Frigate | 4 x 3 |
| Cruiser, Miner | 7 x 6 | Courier | 3 x 3 |
| Gate breaker | 7 x 6 | Fighter, tugs | 2 x 2 |

A freighter's grid is 6 cells wide with rows for each pod.

## 4.14 Balance

- Sources: production, trade margins, contracts, bounties, salvage, mining, property income.
- Sinks: port tax, wages, tolls, upkeep, repairs, fuel, insurance, fines, hull purchases, raids.
- A freighter costs 43 times the Freighter captain's starting purse.
- At the helm the cruise drive crosses a system in minutes and burns reaction mass (chapter 6). AI haulers take days.

## Gaps

None.

