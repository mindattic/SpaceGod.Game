---
layer: design
status: living
---
# 08. Lore

The game opens on 1 January 3026. `docs/HISTORY.md` is the canon for dates and powers. Read it before writing any game
text. This chapter summarises it and describes how lore reaches the player.

Paths are relative to `Cpp/Source/SpaceGodCore/` unless they start with `SpaceGod/`, `docs/`, `Data/` or `tools/`.

## 8.1 History to 3026

| Years | Era | What happened |
|---|---|---|
| 2100-2160 | Long Recovery | Earth leaves the climate century. Shackleton Station crewed for good (2118, first child 2124). Solar power satellite (2131). Orbital Accords (2146). First Mars stay, Arcadia Planitia (2157). |
| 2160-2290 | Cislunar Age | The Ascension Tether, "the Thread", at Isla Isabela (2163-2191). Tycho City (2204). Kepler Freight Lines (2238). Fusion torch (2251). Ares Prime (2266). Aphrodite Aerostat and Caloris Works (2280s). |
| 2290-2420 | Expansion | Ceres Hub (2296), the Belt rush, Jupiter settlements from 2341, Stickney Depot, Kraken Port (2394). The Sol Authority (2302) governs. |
| 2420-2560 | Charter Wars | Ceres Strike (2423). Belt Consortium (2431). First Charter War to 2449, Treaty of Vesta. Sol Federation (2452). Outer Reach Compact (2489). Second Charter War (2503-2531). Independents (2520s). |
| 2560-2700 | Lightless Crossing | Sleeper ship Lantern leaves (2566), reaches Alpha Centauri (2611). Eleven more ships; three are lost. Cruise drive (2614). Proxima settlement (2640s). |
| 2700-2810 | Gate Century | First jump gate, L1 to Proxima (2709). Biomass found at Barnard's Star (2734). Gate Protocol (2748). Carolina Fall and the Exclusion (2751). |
| 2810-2960 | Long Frontier | Frontier Charter (2822). Black Banner (2840s). Gate War (2870-2874). Navies build carriers (2900s). |
| 2960-3026 | Threshold | Humanity passes 1e16 W, Type I (2968). Compact refuses to renew the Charter (3009). Third Federation-Compact war (3019), still on in 3026. |

## 8.2 Powers, factions and species

Canon powers in 3026 (`docs/HISTORY.md`):

| Power | Tag | Founded | Seat | Character |
|---|---|---|---|---|
| Sol Federation | SFS | 2452 | Earth Orbital | Earth, Moon, Mars, the inner system and its frontier |
| Belt Consortium | BCS | 2431 | Ganymede Union | Rich on trade, neutral when that pays |
| Outer Reach Compact | ORS | 2489 | Kraken Port | Saturn and outward; at war with the Federation since 3019 |
| Independents | MV | 2520s | none | Free traders and unaligned crews |
| Black Banner | none | 2840s | havens (Blackwater, on Deimos) | Pirate confederation of the long lanes |

Beyond Sol, with the founding year of each (US-T1244). HISTORY tells how each began, and `Lore/Canon.cpp` repeats it for the
Encyclopedia's Origins section and the universe export.

| System | Governed by | Companies and traders | Raiders |
|---|---|---|---|
| Alpha Centauri | Centauri Accord, 2716, from New Kentaurus | Toliman Combine 2733, Kentaurus Free Traders 2721, Kentaurus Carrying Company 2748, Toliman Bulk 2740, Proxima Line 2712 | Long Dark 2795 |
| Barnard's Star | Sol Federation, a province since 2742 | Arrowhead Metals 2824, Runaway Star Traders 2730 | The Drift 2851 |
| Luhman 16 | Twin Dark Authority, 2771, from Cloudbreak | Cloudline Extraction 2826, Ember Lantern Traders 2790 |  |
| Wolf 359 | Wolf Flare Accord, 2784, from Flarewall | Leo Mining Combine 2829, Flarewatch Free Traders 2788 |  |
| Lalande 21185 | Ursa Commonwealth, 2922, from Ursa Station | Hearthstone Combine 2822, Great Bear Carriers 2850 |  |
| Sirius | Sirian Directorate, 2760, from Canicula | Canis Major Foundries 2831, Dogstar Free Traders 2775 |  |
| Epsilon Eridani | Eridani Union, 2744, from Eridanus | Aegir Deepworks 2835, River Traders 2749 | Wave Daughters 2876 |
| Ross 128 | Ross Landing Council, 2756, from Calm Harbour | Virgo Quarrying 2840, Quiet Star Freight 2770 |  |
| Epsilon Indi | Indus Protectorate, 2912, from Indus Station | Indus Gas and Ore 2838, Peacock Free Traders 2860 |  |
| Tau Ceti | Ceti Federation, 2766, from Cetus Station | Whale Road Mining 2827, Cetus Free Traders 2780 |  |
| GJ 1061 | Horologe Council, 2868, from Tidewater | Clockwork Metals 2845, Escapement Carriers 2872 |  |
| Luyten's Star | Sonar Assembly, 2797, from Sonar Landing | Canis Minor Mining 2843, Signal Free Traders 2801 |  |
| Teegarden's Star | Aries Settlement Board, 2806, from Golden Fleece | Ramshorn Mining 2848, Fleece Carriers 2855 |  |

Species. Canon has humans and the Biomass. There are no aliens. The Biomass is never explained: do not give it an origin,
mind or plan.

Unexplained things met in play, which HISTORY does not cover:

- Void Raiders: their story is told in stages as news and ends on descendants of crews that never arrived
  (`Systems/VoidRaiders.cpp`).
- The Watcher: told in stages, never shown (`Systems/VoidWatcher.cpp`).
- Unison: a silent 3 km cube at the heart of the Wolf 359 Muster, "a vessel of the Unison, the many-in-one"
  (`Systems/Graveyards.cpp`, US-T85).
- Frontier relics that "nobody living built" (chapter 09), read in three chains (US-T1242, HISTORY.md "The relics").
- The Somnolith at Nightglass is an easter egg outside canon.

## 8.3 Notable people, ships and places

Canon has seventeen people of history, about two to an era, and seven articles on its famous ships (US-T1245, `docs/HISTORY.md` "People and
ships", `Lore/Canon.cpp`). Each has an Encyclopedia article, opened by selecting or flying to a world that remembers them,
or by entering their system. Four fields hold what is left of the ships: Lantern's Rest (Alpha Centauri), Kittiwake's Berth
(Barnard's Star), Testament Field (Epsilon Eridani) and Sparrows' Roost (Tau Ceti). They are real wrecks that can be
visited, laid the first time a helm comes in. A save where a system's graveyard was already laid keeps what it had.

People met in play are generated: pilots, families, houses,
leaders (chapter 07). Career call signs and raider names are generated too.

Places with canon dates: Shackleton Station, Isla Isabela (the Thread), Earth Orbital, Tycho City, Ares Prime, Ceres Hub,
Kraken Port, Stickney Depot, Aphrodite Aerostat, Caloris Works, Blackwater, the Exclusion.

Other Sol settlements in the game: Conamara Station, Ganymede Union, Valhalla Mines, Loki Sulphide Works,
Skamandrios Diggings, Queta Camp, Tiger Stripe, Gertrude Base, Oberon Deep, Triton Station, Charon Outpost.

Alpha Centauri: New Kentaurus, Ember Station, Far Reach, Rigil Gate, Aurora Skimmer, Toliman Forge, Blackhollow.

## 8.4 Tone and naming rules

From `docs/HISTORY.md` and the code:

- Dates come from HISTORY. Add them there when a new one is needed.
- Before 2100 is real history. Nothing from GLMZ. Nothing about the Manalith in canon. Keep the Biomass small.
- It is "Somnolith" in player-facing prose and "Manalith" in code (US-T998).
- Made-from-seed systems are named "SGC XXXX-XXXX" (`Systems/ProceduralSystems.cpp`).
- Secession powers are "<system> Free State" and similar (chapter 07).
- Lore ids are slugs.
- Never in the product (`docs/SPEC.md` 2.2): walkable interiors, stories written by a language model at run time.

## 8.5 How lore reaches the player

| Channel | What the player does | Rules and source | Status |
|---|---|---|---|
| Encyclopedia | Shift+I; search; follow links | `Lore/Encyclopedia.h` (US-T271, T272, T288) | built |
| Manual | Help (H or F1, main menu, Esc menu) | `GameManual.cpp`, `SpaceGod/UI/HelpScreen.cpp` | built |
| Scan text | Scan a target | `Lore/ScanTabs` (US-T239) | built; text for every system, planet, moon, station and hull class, the founding factions, the settlements, 32 Sol ships and 13 organisations |
| Books and logs | Shift+L | `LoreBooks` (US-T261) | built; 145 approved books |
| Encounters | Answer a hail | encounter screen (US-T239) | built |
| Barks and radio | Listen | `Radio/ChatterLines`; approved pools by situation and faction first (US-T1243) | built, no approved text |
| Society news | Shift+G | Civilization Narrator | built |
| Discoveries | Shift+O | DiscoveryLog (US-T259) | built |

Encyclopedia categories: Controls, Guides, Lore, Astronomy, Commerce, Factions, Ships, Stations, Settlements, Systems,
Pilots, Society. Entries unlock as the player discovers things; knowledge is saved with the galaxy. Every
faction the game starts with has its founding (`Lore/Canon.cpp`); one founded in play has none.

History (US-T1246): eight era articles and twenty-one event articles beside the people and ships. Each opens when the player
selects or flies to a world it happened at, or enters its star system. An era's article lists everything in it, so a
player can see what is still to be found. The texts and their places are `Lore/Canon.cpp`.

Manual: chapters cover play and end with "History" (US-T862), a nine-century summary.

Scan tabs: Star, World, Station, Settlement, Ship, Warship, Pilot. A tab with nothing says "No record on file."

Books: a ship's log is recovered by salvaging or prizing it; a settlement's records on docking clearance.

Encounter kinds: hail, trader, patrol, pirate, distress, surrender, station. Lookup order is pilot, then faction, then
`spacegod/encounter-kind`, then encounter-hail. Line tags include rumours, advice, news, trade, buy, story, threaten,
accept-surrender, plunder, let-go, refuse-surrender, sign-off.

Radio situations (`ChatterSituation`): Idle, DockingRequest, Clearance, Departure, PatrolCheckIn, ContactReport,
TradeQuote, ConvoyCall, Distress, BattleCallout, BattleOver, PirateTaunt, BountyNotice, RelayBulletin. Each has 8
built-in variants in two manners, and an approved bark pool replaces them: the faction's `radio-<situation>`, then
everybody's (US-T1243, keys in `docs/PROSE.md`). At most 8 lines a pump, 64 backlog. Radio travels at light speed and is spoken by Piper, or the
Windows voice (`SpaceGod/Voice`).

A player who brings their own Anthropic key can have story calls reworded in a chosen persona (US-T139,
`Comms/StoryVoice.h`, `SpaceGod/GameVoice.cpp`; `sg.Voice`). Without a key the built-in pools are used.

Society news uses Prose bark pools `spacegod/social-<slug>` when present, else built-in sentences.

Discovery kinds: star charted or visited, body, settlement, haven, graveyard, derelict station, sight, sighting (Biomass,
Void Raider, Watcher), pilot met, phenomenon (US-T449).

## 8.6 The lore data pipeline

Full reference: `docs/PROSE.md`.

1. `tools/universe-export.ps1` writes the simulated universe to `Data/Prose/spacegod.universe.json` (not committed).
2. The Prose kit pushes it (`push --map --prune`).
3. Drafts are written in Prose. Only the owner approves them.
4. A pull lands in `Data/Prose/pending`; `tools/prose_apply.py` writes `Data/Lore/<kind>/<id>.json` and logs to
   `Data/Prose/applied.jsonl`.
5. The game loads the lore from the first of these that exists: `SPACEGOD_LORE_DIR`, the packaged `Lore/` folder,
   the repo's `Data/Lore` (`GameLore.h`).

Schema `spacegod-text/1` has four kinds: description, book, bark, conversation. Debug commands: `sg.Lore`, `sg.LoreView`,
`sg.ScanView`, `sg.EncounterView`.

`Data/Lore` holds the texts the owner has approved (US-T1247, US-T1276, US-T1292, US-T1295, US-T1299): 705 descriptions, 145
books, the encounter conversations and the society bark pools. The descriptions cover every system, planet, moon, station and
hull class, the founding factions, every settlement a new game opens with but the hidden havens, 32 of the 78 Sol ships
that have logs, and the 13 organisations that form in a default game's first month and last. The books are 78 Sol ship logs, 66 port
records and one shared by the void stations' assay camps. There are no pilot barks or radio pools yet, and a key with no
text shows its fallback.

Status: built (pipeline), partly built (content).

## Gaps

| gap | what it should do (concrete enough to code from) | where in the code it would go | size |
|---|---|---|---|
| Some entities have no lore | Draft in Prose, owner approves, pull and commit: descriptions for stars, asteroids, void stations, megastructures, organisations, named ships and pilots, logs for more ships, pilot and radio barks | `Data/Lore/<kind>/`, via `tools/prose_apply.py` | L |
