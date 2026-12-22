# Roles x features (US-T167)

Every system has to work with every way the player can be embodied without colliding with it. This is the matrix: what each
feature does for each role, the rules that keep two features from fighting over a key or a camera, and what the audit
(`-SpaceGodAudit -SpaceGodAuditFacade`, probes `roles.*` in `Smoke/FeatureAudit.cpp`) checks. Key detail lives in
`docs/Controls.md`; this file is about meaning per role.

Marks: **yes** = works as described, **no** = deliberately does nothing (and says so where it matters), **n/a** = the role has
no such thing, **pending (US-Txxx)** = being built by another ticket and not on main yet: the cell is the intended behaviour,
not audited.

## The roles

| Role | How you get it | Code |
|---|---|---|
| Free SpaceGod (command view) | nothing held; P lets go of anything | `AtControls() == false` |
| Rider (US-T954) | Ctrl+P or "Ride along" on a selected ship; Esc back to the god's view. P takes its helm (the gate counts the ridden hull as held); letting go rides on in it, and P or Esc from there is the god (US-T955). The ship keeps its job, the warp keeps running, nothing is held | `IsRiding()`, `RiddenShip()` (`UnitySpaceApp.RideAlong.cpp`); still `AtControls() == false` |
| Fighter (light: fighter, interceptor, courier runner; bomber) | P on a hull, Shift+V practice fighter, V spawn-and-pilot (US-T186) | `ShipHelm`, `FlightFamily::LightFighter / Interceptor / Bomber / Runner` |
| Heavy (gunship) | P on a gunship | `FlightFamily::HeavyFighter` |
| Capital (battleship, cruiser, destroyer) | P on a hull | `FlightFamily::Capital`, `CapitalHandling`, `CapitalManeuver` |
| Carrier | P on a carrier | capital handling plus `CarrierWings`, `FlightDecks` |
| Hauler (freighter, miner) | P on a hull | `FlightFamily::Hauler`, `HaulerFlight` |
| Station | `'` / `;` / `/` onto a settlement defence platform or a gate fort in a fight; in a fight or out of one, Inhabit on a selected station or ring, or F9 (US-T953) | `StationSeat`, `Embodiables::StationsAt` |
| Turret | `/` onto a gun mount of a hull or station in a fight | `MountedTurret` |
| Launched craft | Shift+/ from a carrier helm | `FighterSeat` |
| Repair robot | Shift+P from a capital or station: a humanoid repair robot out on the plating (US-T1152; it was an EVA worker in a suit) | `RepairWorker`, `CycleWorker` |
| Satellite | take-charge picker (F9) | `SatelliteSeat` |
| Ejected pilot, marine | not embodiable: people are never taken while the SpaceGod inhabits machines only (owner, 2026-12-07, US-T1152; `IsMachine`, rule 0 of `Embodiables::MayEmbody`, ahead of any waiver). Shift+Y (eject) only says the pilot stays aboard; `EvaPilot` and its view stay in the code for when people are allowed. A battle's ejected pilots are pod clusters (`Crews`, `StrandedWings`) the player rescues | n/a |

Only machines are taken (US-T1152): ships, launched craft, guns, stations, satellites, mechs and the humanoid repair robots.

"At the controls" is any of the seats above (the helm included). `InputState::Arbitrate` hands each shared key to one owner per
frame: the craft's at the controls, the command view's otherwise.

## Matrix

| Feature | Free SpaceGod | Fighter | Heavy | Capital / carrier | Hauler | Station / turret | Launched craft | Repair robot | Satellite |
|---|---|---|---|---|---|---|---|---|---|
| Camera | free swim (US-T184 swim tuning); F / double-click focus | chase, locked on the hull (`PilotLocked`) | chase | chase, wider | chase | the mount's rig (down the barrel) | chase on the craft | shoulder rig | boresight rig |
| Mouse | look (right-drag), select | string mouse aim (US-T129/T168): nose follows a slack string, left fires | taut string, short lead | steers the heading target, broadside on hold | helm | aims the barrel | as fighter | torch (left = weld) | points the boresight |
| W A S D Q E | swim the camera | thrust, strafe, rise (Shift: lateral boost on light hulls) | same, no boost | W S the engine telegraph, A D Q E turn | telegraph | no | as fighter | walk the hull | station-keeping |
| Roll (Ctrl+A / Ctrl+D) | no | roll | roll | roll; Shift+Del rolls weak patches round; the helm rolls to turn damaged facings away | roll | no | roll | no | no |
| Flight model | n/a | Newtonian dogfight (US-T188): facing apart from velocity, catalog turn, roll, thrust and braking; named manoeuvres | heavier, same model | `CapitalFlightModel`: limited turn rate, come-about when the engaged broadside is depleted (US-T187) | `HaulerFlight`: slow, deliberate | no motion | as fighter | no | station-keeping |
| Flight assist (F) | no: F focuses | toggles assist | toggles | toggles | toggles | no | toggles | no | no |
| Flip (Right Alt hold) | no | turn and burn | turn and burn | broadside stance | no | no | turn and burn | no | no |
| Drift (Left Alt hold) | no (R taps auto-reorient) | yes | yes | no | no | no | yes | no | no |
| Reactor power (arrows) | no | yes | yes | yes | yes | n/a | no | no | no |
| Cruise drive (Shift+J), tactical cruise (J) | no | yes, out of a fight | yes | yes | yes (long haul) | no | no | no | no |
| Drive regime (`DriveRegime`: Normal, CruiseSpool, Cruise, Lane, Ftl) | n/a | all five | all five | all five | all five | n/a | Normal | n/a | n/a |
| Hyper-lane flight (caae6e2, tunnels 33f7c52) | no | ride, steer A D Q E, surge / drop out Shift / Ctrl | yes | yes | yes | no | no | no | no |
| Field pulse beside a lane (US-T961, helm bar) | no | with its band's projector | with its band's projector | with its own or its band's projector | with a projector fitted (9,000 t and up) | no | no | no | no |
| Lane wiring (US-T196) | no | yes | yes | yes | yes | n/a | n/a | n/a | n/a |
| Hyperspace toll (ed7979f) | n/a | paid on entry | paid | paid | paid (cargo-weighted) | n/a | n/a | n/a | n/a |
| FTL (Enter, PgDn, End) | no | no: inside a carrier's hangar | no: inside a carrier's hangar | carriers and gate breakers, past the rim; battleships and command cruisers with the drive fitted; cruisers, destroyers and frigates by gate; corvettes stay in their system | explorers only; the rest by gate | no | no | no | no |
| Tractor (Shift+T) | no | yes (cargo pods) | yes | yes | yes | no | no | no | no |
| Time dial (`,` `.` Space) | yes | yes; held at real time in a fight or when hunted | same | same | same | yes (a seat in a fight holds real time while the battle steps) | same | same | yes |
| Reset time (T) | yes | no: T locks the hull | no | no | no | no | no | no | no |
| Scale (G) and orbit lines (O), labels (L), lanes (N), satellites (K) | yes | yes (view only) | yes | yes | yes | yes | yes | yes | yes |
| Focus (F, 1-9, Home, Tab, double-click, drawer, panel rows) | yes (US-T185 occluders) | never: the camera is the craft's | never | never | never | never | never | never | never |
| HUD | command HUD, selection panel | flight HUD, sights, power, lock | same | helm HUD, broadside, captain's orders | helm, market, cargo | gun reticle, station panel | flight HUD | repair panel, weld bar | satellite panel: sweep, jam, relay (US-T1221) |
| Bottom drawer (Shift+U, US-T200) | yes | yes, with the helm's own panels (cruise, ...) | same | same | same | yes | yes | yes | yes |
| Comms (Shift+H hail any ship) | no | yes | yes | yes | yes | yes | yes | yes (host's) | no |
| Hailing the locked ship (US-T201) | no | yes | yes | yes | yes | n/a | yes | n/a | n/a |
| Weapons (weapon families, US-T189) | no | guns, missiles, EMP, mine | same | broadsides, captain's orders | defensive | station's guns / the barrel | craft's guns | n/a | n/a |
| Lock target (T), boarding (B), self-destruct | no | yes | yes | yes | yes | self-destruct yes | yes | no | no |
| Squadrons (922e43d) | n/a | band captain: Shift+last number stands the band down | same | commands the wings | n/a | n/a | wingman | n/a | n/a |
| Carrier launch (Shift+1..) | n/a | n/a | n/a | yes (carrier) | n/a | station hangars: second trigger | n/a | n/a | n/a |
| Biomass visuals (US-T192), economy / territory (US-T190), fighter visibility (US-T202), spawn-and-pilot (US-T186) | yes | yes | yes | yes | yes | yes | yes | yes | yes |
| Ship catalog handling (7d618e9) | n/a | each hull flies its catalog turn, roll, thrust and braking | same | same | same | n/a | craft's catalog | n/a | n/a |
| Esc | closes panels, then leaves focus, then deselects, then the pause menu | panels, then the pause menu (never leaves the chase) | same | same | same | same | same | same | same |

## Co-op seats (US-T1095)

In a co-op session every peer is a player (`PlayerId`) with its own `EmbodimentSession`, all held by one `SeatAuthority`
(`Session/SeatAuthority.h`) that every peer runs alike on the host's frames. The roles above are the same; what co-op adds
is who may hold them and how a seat is asked for.

- **One holder per seat.** A take (`TakeSeatCommand`, or `MoveToHostCommand` for a gun up to its station) goes through
  `SeatAuthority::Take`. If another player holds the seat it is refused with "<seat> is held by <player>"
  (`CommandRefused`). The asker sees the toast "Can't: ..." and every peer logs the refusal. Taking the seat you already
  hold is not a change. A seat is the same seat for every peer by what it controls (`SeatAuthority::IdOf`), so a fresh
  wrapper round the same gun has the same id.
- **The same embody gate for all.** `Take` weighs the seat against every player's held seat with `Embodiables::MayEmbody`
  (the machines-only rule included), so a refusal is the same on every peer. Free possession is the host's setting, held
  by every peer (docs/Possession.md).
- **Letting go hands the seat back.** `ReleaseSeatCommand` runs `EmbodimentSession::Release`, which calls the seat's
  `HandBack()`: the unit's own AI picks up where the player left it, and `SeatReleased` is raised. A seat that can no
  longer be embodied (its hull destroyed, say) is handed back the same way by `SeatAuthority::Advance`, with the reason;
  that peer returns to the god's view with the reason shown. A release with nothing held is dropped, not sent.
- **The helm is its own path.** A hull's helm is taken and released by an `h` frame entry (`CoopRoutesHelmTake`,
  `CoopRoutesHelmRelease`, `CoopHelmEntry`), not a `TakeSeatCommand`, and the party flies one hull: while one peer has the
  helm (or is in an FTL cruise) another asking gets "<name> has the helm: the party flies one hull (man a gun, a fighter
  or a station meanwhile)". Letting go hands the hull back to its crew. A hull that is gone or cannot be embodied is
  refused.
- **Which seats are shared.** A seat travels as a key (`UnitySpaceApp::CoopSeatKey`, resolved back by
  `CoopResolveSeat`), because each peer numbers seats as the frames name them. Keys exist for a fighter or launched craft
  (`FighterSeat`, `F`), a gun (`MountedTurret`, `T`), a station (`StationSeat`, `S`, or `SB` in a battle), a repair robot
  (`RepairWorker`, `W`), a mech (`MechWalker`, `M`) and a satellite (`SatelliteSeat`, `SAT <constellation> <slot>`,
  resolved back through `SatelliteSeat::Of`, US-T1130), so a satellite is shared in co-op like any other seat. A seat with
  no key is not taken in co-op: the toast says "Can't share ... in co-op". The round trip over all of them is checked by
  `sg.CoopSeatKeys` (`CoopSeatKeysCommand.cpp`).
- **Each seat is flown from its own peer.** A holder's controls go as `SeatControlCommand` (the stick, the reactor split,
  self-destruct and helm ability once each), every peer steps every player's seat, and a peer that has not changed its
  controls sends nothing.
- **Every seat change is the one transition (US-T1153).** A take granted by the host's frame, the helm's included, starts
  the same seat transition as a solo take (docs/Possession.md), on the peer whose own player it is and nowhere else. A
  take asked for from the controls goes seat to seat in a blink instead of a glide.
- **The time dial is the host's.** The clock runs from the host's frames. A peer's `,` `.` Space and a seat taken (which
  drops warp to real time) go to the host as a request, and the host applies it for everyone ("<name>: time ..." toast).
  The slow-to-standstill of a seat change never runs in co-op (docs/Possession.md).
- **Matrix cells.** Every column keeps its cells in co-op, with two differences: the Time dial row is the host's shared
  clock, and a take's cell is "yes, unless a peer holds it" (the helm: unless a peer has it). The free SpaceGod is per
  peer: each peer has its own god's view and selection, and a Rider's view is local and touches no frame.

## Rules that keep the features apart

1. **One owner per input.** At the controls F, T, Backspace, B, X, Tab, R and the number keys are the craft's; in command the
   flight keys (assist, lock, flip, drift, power, self-destruct, ping, cruise, tractor) do nothing (`InputState::Arbitrate`).
2. **Focus never touches a craft's camera.** F, 1-9, Home, Tab, the map's double-click, panel rows and the drawer's rows all
   refuse at the controls (`AtControls()`, not `IsPiloting()`: a gunner or worker is held too). A planet is never grabbed as a
   fighter.
3. **Time.** T (back to the game's start) and the rebuild it can cause refuse at the controls. A helm in a fight holds real time; a hunted
   helm holds real time; lane rides and FTL set the warp for the crossing and hand it back.
4. **Drive regimes are exclusive.** Cruise refuses in a fight, on a lane, between the stars, with the drives out or powered
   down, and deep in a gravity well. The tractor beam refuses (and lets go) in the same regimes it can't work in: on a lane,
   under the cruise drive, between the stars, powered down, latched on a wreck.
5. **Drift is a fighter's.** Light and heavy fighters, bombers, launched craft; a capital or hauler cancels it.
6. **Capital handling.** Turn rate is limited by its catalog; it rolls to turn a damaged facing away and comes about when the
   engaged broadside is depleted; it does not drift, flip-and-burn or lateral-boost.
7. **Panels own the keys.** Comms, the dev menu, the drawer and the tour consume their keys (`Input.Handover()`), so Shift+H
   does not also toggle Help.
8. **Lock and fire starts a fight wherever the target is** (US-T957, `War::TryStartPlayerAttack` / `EngageUnderWay`). A
   ship parked or queued at the helm's frame body is fought there as before. A raider lying in wait beside a lane, or one
   thrown out of it, is fought in a lane-site battle off the system's root, anchored where the helm is; a ship under way
   (a flip-and-burn transit) is fought off the helm's frame body where the helm is. Either needs the target within the
   hull's scanner reach; a ship riding a lane is out of reach. When the fight's frame is not the helm's, the helm moves to
   it in place (no jump). Only the piloted hull takes this path, so the headless sim (and the bench digests) never do.
9. **A lawful hull is paid for pirates** (US-T958, `Law::PayPirateKills`). When a battle ends, every pirate hull killed or
   taken on the side the piloted hull fought against earns the hull `tune.law.pirateKillPay` (default 0.01) of its yard
   price (`Economy::HullPrice`, so a cruiser pays more than an interceptor) in `Ship::Credits`, paid by the battle's
   lawful jurisdiction, and `tune.law.pirateKillStanding` (default 2) standing with it per hull, with a toast. A hull whose
   commander is wanted is left to that bounty (`Outlaws::ClaimInBattle`); a pirate hull, a pilot wanted there, or a
   fight with no lawful jurisdiction is paid nothing. Only the piloted hull is paid, so the bench digests never see it.
10. **Robbed cargo is yours** (US-T962, `War::TakeIntoPilotHold`). When a hull surrenders its cargo, or is looted as a
   prize, and the piloted hull fought on the captor's side (its faction, or the side that faction leads), the whole load
   goes into the pilot's `Ship::Plunder` instead of the clan's haven and treasury (or the lawful captor's prize money),
   with a toast. At a haven or a lawless station (`BlackMarket::Takes`) the market drawer shows the plunder aboard and
   "Sell plunder": every good sold as the clans' smugglers sell (`BlackMarket::SellPlunder`, `BlackMarket::Sell`'s
   prices), paid into `Ship::Credits` and the hull's faction treasury. Only the piloted hull takes this path, so the bench
   digests never see it.
11. **Turning on your own** (US-T959, `Law::Turncoat`). When a battle ends with the piloted hull alive and its own, and
   units of its own faction fought on the other side, and the piloted hull's side started it or killed or took one of them
   (stopped by its own faction's patrol, only killing or taking one counts): a pirate hull and its escorts defect to the
   Renegades clan (founded with `World::Polity` the first time, saved with the other polities), so its old clan, every
   other clan and the law are hostile to it; it keeps its hold and plunder; a toast and a world log line. A lawful hull's
   pilot commits assault (piracy if it took or ransomed one) with its own faction as jurisdiction and victim, so its own
   faction posts the bounty, seen by a surviving victim or anyone in sensor range. Only the piloted hull takes this path,
   so the bench digests never see it.

## Audit

`roles.*` probes (opt-in with `-SpaceGodAuditFacade`, after `input.*`):

| Probe | Checks |
|---|---|
| `roles.fighter / heavy / capital / carrier / hauler .family` | the hull's `FlightFamily` is the one this matrix says |
| `roles.<hull>.focus-never-grabs` | with Earth selected, F, 3 and Home leave the chase locked on the hull |
| `roles.<hull>.drift` | R held drifts a fighter / heavy and never a capital, carrier or hauler |
| `roles.turret / worker / launched-craft .focus-never-grabs` | the same keys leave a seat's camera alone (INFO when no seat could be taken) |
| `roles.free.flight-keys-idle` | Shift+J and Shift+T in command change nothing |
| `roles.free.focus-grabs` | F with Earth selected focuses it |

## Findings from the audit (US-T167)

Fixed here:

- The tractor beam could be locked, and kept, on a lane, under the cruise drive, between the stars and powered down
  (`UnitySpaceApp.Tractor.cpp`): now refused, and a held beam lets go when the regime changes.
- A double-click on a row of the HUD selection list focused the command camera for anyone not at the helm, so a gunner or
  worker lost their seat's view (`UI/Hud.Panels.cpp`): now `AtControls()`.

Filed as tickets (files other agents are editing):

- Bottom drawer rows focus the command camera for a seated player, and its cruise branch only runs for a helm
  (`UI/Hud.Drawer.cpp` checks `IsPiloting()`, not `AtControls()`).

Not changed, by design: a seat in a fight can raise the time warp (the battle steps in sim seconds and the seat's rig follows
it; only a piloted hull is held at real time because it flies in real seconds).
