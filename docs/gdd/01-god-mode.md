---
layer: design
status: living
---

# 01. God mode

The player starts as a god: a free camera over a running universe. From there the player watches, controls time,
selects things, acts on societies, and takes over a machine. Paths below are under `Cpp/Source/`.

Code wins over this chapter. "Not built" marks anything designed or expected that is not in code.

## 1.1 The free god view

The player flies anywhere, through anything. There is no collision for the god (US-T442, `docs/GodView.md`).

What the player does (`docs/Controls.md`; bindings in `SpaceGod/Input/KeyBindings.cpp`):

| Input | Action |
|---|---|
| `W` `A` `S` `D` | Swim |
| `Q` / `E` (or `C` / `]`) | Down / up |
| `Shift` / `Ctrl` | Boost / fine movement |
| Mouse wheel | Swim speed, or zoom when focused |
| Right drag | Look |
| Click / double click | Select / focus |
| `F` | Focus the selection |
| `Home`, `Backspace` | System view |
| `1`-`9`, `0` | Planets; press twice (within 0.45 s) to focus |
| `Tab` | Cycle ships (skips escorts, destroyed and landed ships) |
| `B` | Watch the biggest battle |
| `T` | Back to the start view |
| `R` (tap) | Toggle auto-reorient |
| `O` `L` `N` `K` | Orbits, labels, lanes, satellites |
| `Shift+K` | Sky layers |
| `Esc` | Back out, one layer at a time |

Rules:

- Swim speed follows what is near and never drops below 1 percent of a body's radius or a quarter of a hull's
  half length per second (`SwimDistance`, `SpaceGod/UnitySpaceApp.Main2.cpp`).
- The near clip plane shrinks with that distance (`ClipDistance`), so the god can go right up to plating.
- Inside a body the player sees its skin and a wireframe: latitude and longitude every 15 degrees and layered shells
  (`SpaceGod/Views/BodyView.cpp`, `SetInterior`). The status line reads "inside <body>".
- Inside a hull the skin fades (0.55 to 0.12) and decks about 12 m apart and coloured compartments show
  (`SpaceGod/Views/ShipView.cpp`). This is a look inside, not a walkable interior (SPEC 2.2).
- Inside a station the skin fades the same way. A yard, works, depot or crewed station shows its decks, its lift shaft and
  its holds; a habitat or gateway shows its wheel's decks one inside the other, the hub and the spokes, turning with it
  (`SpaceGod/Views/StructureViews.cpp`, US-T1202).
- Setting: `sg.GodInside`.

Camera settings (`SpaceGod/Camera/SpaceCamera.cpp`): `camera.travelSeconds` 1.6, `camera.quickTravelSeconds` 0.3,
`camera.levelSeconds` 1.4, `camera.lookSensitivity` 0.12, `camera.lockTrack` 0.6. Zoom steps by a factor of 0.82 per
notch. The closest zoom is 1.6 radii for a ship and 1.12 for a body.

Status: built.

## 1.2 Scales and size

Both scales are in the game and the player can switch at any time with `G` (BIBLE law).

| Scale | Rule | Source |
|---|---|---|
| Game scale | Earth radius 255, size exponent 0.45; 1 AU 20000, exponent 0.55; ships drawn x7 | `SpaceGodCore/ScaleModel.h` |
| Realistic scale | 1 unit = 1,000 km (`KmPerUnit` 1000) | `ScaleModel.h` |

- The switch is animated and shows a toast.
- `scale.trueScale` (on by default) draws hulls at true lengths, for example carrier 3200 m, fighter 16 m
  (`docs/TrueScale.md`).
- In a seat the view zooms to the hull (full at 4 km, exponent 0.4, minimum 0.04, eased over 0.6 s).
- The star-system view, galaxy map (`[`) and system map (`Shift+[`) are separate screens.

Status: built.

## 1.3 Time control

The god sets how fast the universe runs (`SpaceGodCore/SimClock.h`).

| Control | Key |
|---|---|
| Pause / resume (eased) | `Space` |
| Slower / faster | `,` / `.` (also `-` / `=`) |

Warp levels: real time, 10 s/s, 1 min/s, 10 min/s, 1 h/s, 6 h/s, 1 day/s, 1 week/s, 1 month/s, 1 year/s. The default
is level 4 (1 h/s); setting `simulation.startingWarp`. Slow motion levels are 1/2, 1/4, 1/10 and 1/30.

Rules:

- Taking the helm or a seat forces real time.
- Watching a battle (`B`) drops warp to real time.
- Speeding up is refused while the player's ship is hunted.
- Hold rewind (`Shift+R`) rewinds up to 10 s at 3x, then needs 10 s rest; `Shift+F8` rewinds further. Single player
  only (`docs/REWIND.md`).
- In co-op the host owns the time dial.

Status: built.

## 1.4 Selection and information panels

The player clicks one thing and reads about it, acts on it, or takes it over.

- A click selects one thing. `Shift`+click adds a ship to the selection or takes it out, and the left button dragged
  across the view boxes ships (at most 60 at once, US-T1218). Each is bracketed; the selection card lists them by name,
  class and side, and a click on one picks it alone (`SpaceGod/UnitySpaceApp.Orders.cpp`, `UI/Hud.Group.cpp`).
- The selection card (`SpaceGod/UI/Hud.Panels.cpp`) has tabs, and the buttons `Focus`, `Deselect`, `Fly this`,
  `Inhabit` and `Ride along`.
- The navigator lists star systems (click to travel), jump gates and construction. The top bar has time controls,
  Start, and the scale toggle and bar.
- Some ships can only be observed, not taken (US-T458).

Screens open from either mode:

| Key | Screen |
|---|---|
| `H` / `F1` | Help |
| `F2` | Outfitting |
| `F4` / `F7` | Bounties / contracts |
| `M` / `I` / `\` | Market / cargo / trade desk |
| `X` | News |
| `F10` | Fleet |
| `F12` | Hail a polity |
| `Shift+C` / `Shift+H` | Radio / comms |
| `Shift+F10` | Battle plot |
| `Shift+G` / `Shift+I` / `Shift+O` / `Shift+L` | Society / encyclopedia / discoveries / logs |
| `Shift+M` | Dock |
| `F5`, `F8`, `F6` | Save |

Status: built.

## 1.5 Possession, from the god's side

The god takes a machine and becomes its mind. Machines only (US-T1152). Seats themselves are in chapter 02.

Ways in:

| Input | Effect |
|---|---|
| `Fly this` (US-T806) | Takes a craft of the selection's side (rules below) |
| `P` | Take or let go of the selected ship's helm |
| `Ctrl+P` | Ride along: camera only, the ship keeps its job (US-T954, US-T955) |
| `;` / `'` | Previous / next seat in the battle in view |
| `/` | Man a gun on the hull in hand |
| `F9` | Seat picker |

`Fly this` picks, in order: the selection itself if it is a free fighter; else the nearest free fighter of its side;
else a craft launched from a carrier (fighters, interceptors, heavy, bombers, recon); else any side; outside a fight,
the helm. Warp goes to real time.

Who may be taken (`SpaceGodCore/Embodiment/Embodiables.cpp`, `MayEmbody`):

1. Machines only.
2. The same body is free.
3. A hull in battle that the player has no hold on is refused.
4. Otherwise the player's Influence must meet the unit's tier.

`gameplay.freePossession` (on by default, US-T952) lifts the Influence requirement. In co-op the host's value applies.

Transition (US-T855): `gameplay.seatTransition` 2.4 s by default (0 is instant, up to 5). Time slows to 2 percent over
the first 30 percent and recovers from 65 percent. `Esc` or a click skips it. Never used in co-op. On letting go the
view drifts back to where the god was, at the god's warp.

The possessed view shows only what the seat's sensors hold (`docs/Possession.md`). Weapon fire, wrecks, launched craft,
mechs and satellites are drawn when near enough to see by eye, or within a tenth of the seat's sensor reach (US-T1222).
Fire is bright, so it is seen from as far as a hull 1 km long.

Status: built.

## 1.6 Influence: the god's limits

Influence is the god's level. It decides what can be possessed when free possession is off
(`SpaceGodCore/Embodiment/Influence.h`).

- Levels 1 to 10. XP for level L is `50 * L * (L - 1)`.
- Titles: Whisper, Murmur, Voice, Presence, Hand, Will, Dominion, Sovereign, Ascendant, Godhead.
- Sources: interventions, missions, career, discoveries, developer.

| Unit | Level needed |
|---|---|
| Other small hulls | 1 |
| Gunship, corvette | 2 |
| Frigate, destroyer | 3 |
| Cruiser | 4 |
| Carrier, battleship | 5 |
| Command cruiser | 6 |
| Gate breaker | 7 |
| Fort / platform / satellite | 5 / 3 / 1 |
| Turret or repair worker | Its hull's level less 2, at least 1 |
| Craft launched without a ship | 1 |
| Feared outlaw's flagship | Level plus 3, at least 6 |
| Epic pilot | Level plus 2, at least 5 |

Status: built.

## 1.7 The god's powers over societies

The god changes people's fortunes from the Society screen (`Shift+G`, `SpaceGod/UI/SocietyScreen.cpp`, "Your hand"
page, US-T371). The verbs are in `SpaceGod/CivHandCommands.cpp`.

| Group | Verbs |
|---|---|
| Relations | feud, reconcile, summit, seduce |
| Power | elect, coup, rig, fund, bribe, takeover |
| Law and crime | acquit, investigate, racket, crackdown, hire, hit, spy, arm, expose |
| Economy | bankrun, ruin, donate, aid |
| Public mind | fame, slant, rumour, preach, sway, send, festival, landmark, riot |
| Fortune | plague, cure, disaster |

Read-only views: feuds, regimes, trials, admirals, crime, money, chronicle, exiles, opinion. In co-op a verb goes
through the `civ` entry so every peer applies it.

Direct powers (US-T1220, `SpaceGodCore/Embodiment/GodActs.h`): the selection card has four acts for the ships selected.

| Act | Effect | Power, for each step of the hull's size |
|---|---|---|
| Mend | Half the hull and hardpoints back | 8 |
| Shield | Every field up at three times its strength; in a fight the extra bleeds away | 6 |
| Silence | In a fight, drives and guns out for 20 seconds. In orbit, the ship and its escorts stay 12 more hours | 10 |
| Strike | A blow worth 40% of the hull; shields soak what they can | 15 |

- The Influence level holds 20 power a level, all of it back in 2 days. The level itself is never spent. A hull's size
  step is the Influence it asks for (1.6), and somebody else's hull also needs that level.
- Every number is a setting (`godActs.*`). The power spent is saved. In co-op the players share it, and an act goes
  through the session command `godact`.
- Refused, with the reason: a hulk, a hull with nothing to mend or no working emitter, silence on a ship under way
  outside a fight, a strike on a ship down at a port, and silence or a strike on the player's own helm outside a fight.
- Nobody is blamed for an act: a strike is no crime and moves no relations.
- The acts are on ships only. Stations, ports and worlds have none. Outside a fight an act has no light of its own.

Status: built.

## 1.8 Commanding from above

- Ships the player owns take standing orders from the fleet board (`F10`, `SpaceGod/UI/Hud.Boards.cpp`): Hold, Trade
  route, Mining, Escort, Patrol, Free trade.
- In a battle, orders are given only from inside a seat (helm abilities, wing comms, boarding panel; chapter 03).
- Orders from the god view (US-T1217, `SpaceGodCore/Combat/GodOrders.h`): the selection card has Move, Attack, Defend,
  Follow, Hold and Release for the ships selected. A button waits for a click on a ship or a world. A right click gives
  the order it means at once: attack an enemy ship or port, follow another ship, go to a world.
  - An order is a group's: an escort's goes to its leader. It lasts until its mark is gone, its port has fallen, or
    Release. Ships still fly their own schedules, so one in port sets out within the hour, one in a lane at the end of
    it, and one in a fight when the fight is over. `Hold` for a ship under way means at the place it is bound for.
  - The player's own ships always obey. Others need the Influence of their hull (1.6; `gameplay.freePossession` lifts
    this), and only 2 groups per Influence level can be under orders at once (`orders.groupsPerLevel`).
  - Refused, with the reason: a hull in a pilot's hands, one bound for another star, colony ships, a works' tugs and
    tenders, attack or defence by a hull that is no warship, an attack on somebody it is not at war with.
  - Orders are saved, and in co-op they go through the `godorder` session command.

Status: built.

## 1.9 Spawning and staging

The god can put hulls into the world with sandbox tools. `V` opens the spawn and pilot grid at the camera and
`Shift+V` spawns a practice fighter with the player at its helm (both also run in co-op). `Shift+F2` opens the dev
menu's Spawn tab and `Shift+F1` the dev menu (`SpaceGod/UnitySpaceApp.Spawn.cpp`, `SpaceGod/UI/CheatMenu.cpp`).

| Content | Detail |
|---|---|
| Factions | Sol, RivalA, RivalB, Reach, Belt, Independents, Pirates |
| Hulls | Every catalog hull: Spawn, or Spawn and pilot |
| Stations | Shipyard, Factory, Habitat, Depot, Gateway, Relay, Crewed station (none can be piloted) |
| Pirate groups | Small, medium, large, capital |
| Bio mass | Globule, blooms, tumor |

Cheat menu categories: Spawn, Enemies, Travel (teleport to world or station, fly to another star), Helm, Combat
(dogfight demos, mend hull, watch battle), Time and scale.

Developer flags: `Invulnerable`, `OneHitKills`, `NoWeaponCooldown`, `NoHeat`, `UnlimitedFtlFuel`, `InstantFtlSpool`,
`RevealEveryStar`, `InfiniteCredits`, `AiIgnoresPlayer`, `FreezeAi`.

Rules: cheat menu entries are refused in co-op ("single-player only") and between stars.

Staging a battle (US-T1219, `SpaceGodCore/Combat/StagedFight.h`, `SpaceGod/UI/Hud.Stage.cpp`): the spawn screen has a
second page, "Stage a battle". Hulls clicked in the grid join one of two sides, each under any flag in the system, at
most 12 a side. The place is ahead of the camera, by the world selected or at the nearest gate. The two lines open 14 km
apart, facing each other, and the camera watches. Both numbers are settings. "Run it again" clears the last fight away
and puts the same hulls back whole at the same spot; the shots fall differently each time. To see the same fight again,
hold the rewind. "Clear it away" ends the fight and takes its ships and wrecks out of the world. A hull the player is
flying or owns stays. A staged fight is a real one: other powers hear of it, and ships nearby may join it. It goes
through the session command `stagefight`, so it works in co-op.

Status: built.

## 1.10 God-only panels

Seats hide what the god sees: the whole-system view, the navigator's travel list, the society "hand" page and the
maps are the god's. The HUD toggles are `U` (HUD), `F11` (clear screen) and `Caps Lock` (HUD mode). `Layout1`-`5`
exist as actions with no default key.

Recording: the `-tour` (or `--tour`) launch flag plays a looping showcase film with title and caption only; `Esc`
quits (US-T1178).

Status: built.

## Gaps

| Gap | What it should do | Where in the code | Size |
|---|---|---|---|
