# True scale: how hulls are drawn at real length (audit US-T713; built by US-T715 and US-T716)

The goal: a 1.8 m soldier, a 16 m fighter and a 3.2 km carrier drawn side by side at their real proportions (the fighter
1/200 of the carrier, the soldier 1/9 of the fighter), a cockpit drawn at 1 Unreal unit = 1 cm with no jitter, and nothing
drawn that cannot be seen, while the simulation keeps every hull's state whether it is on screen or not. Both follow-on tasks are built:
US-T715 (render-side real hull lengths, the `scale.trueScale` setting, on by default) and US-T716 (render scale round
the seat). This page records how a length becomes pixels, the real length table, where the simulation reads hull
lengths, and how the render side is built. Check it live with `sg.Scale` and `sg.Origin`.

## 1. How a length becomes pixels

Three conversions, all linear for hardware:

1. **Drawn length.** The catalog length (`CombatSpec::LengthKm`, `Combat/CombatSpecs.cpp`, one per design;
   `Ship::LengthKm()` returns it) is what the simulation reads. What is drawn is `ScaleModel::DrawnLengthKm(ship)`: the
   real length (`ScaleModel::RealLengthM`) when the `scale.trueScale` setting is on (Graphics, "True-scale hulls",
   default on), else the catalog length.
2. **Scene units** (`ScaleModel::ShipLength`, `Cpp/Source/SpaceGodCore/ScaleModel.cpp`):
   `LogLerp(km / 1000, GameShipScale (7) x seatZoom x km, blend)`. Free view at gameplay blend: 7 units per km.
   `seatZoom = clamp((InhabitedSizeKm / 4) ^ 0.4, 0.04, 1)` (`ScaleModel::SeatZoomFor`, US-T434).
   The battle space uses the same map: `UnitySpaceApp::BattleKmScale() = ShipLength(1.0)`.
3. **Unreal units** (`UnrealSpace::ToUnreal`, `Cpp/Source/SpaceGod/UnrealSpace.h`): `UnrealSpace::CmPerUnit()` UU per
   scene unit. It is a runtime value, 100 until a game sets it, then following the seat (section 5.2).

With `CmPerUnit` at 100, a hull of L km is `700 x zoom x L` cm in Unreal. The tables below are at that scale; in game
the factor of section 5.2 multiplies every camera-relative position and size about the eye, so the picture is the same.

## 2. Real lengths against the catalog

"Real" is the length drawn (`ScaleModel::RealLengthM`, US-T715). Capital and mid-size hulls keep their catalog length
(`RealLengthM` returns 0 for them and `TrueLengthM` falls back to the catalog); only the strike craft, small boats and
pickets are shorter (the catalog fighter is 100 m, 6x a real one and 55 persons long). Strike-craft numbers follow the wing craft the battles already fly at true size (`FighterAI::FighterLengthKm`
0.016 and `BomberLengthKm` 0.024, `Combat/Fighters.h`).

Columns: catalog km (sim); real m (drawn with `scale.trueScale` on, the default); drawn in the free view with it off
(gameplay units / Unreal cm at 100 cm per unit); drawn in the free view with it on; seat zoom with it off (catalog
length) and on (real length) when that hull is held.

| ShipClass | Catalog km | Real m | Off: units / cm | On: units / cm | Zoom off | Zoom on |
|---|---|---|---|---|---|---|
| Carrier | 3.2 | 3200 | 22.40 / 2240 | 22.40 / 2240 | 0.915 | 0.915 |
| Battleship | 2.4 | 2400 | 16.80 / 1680 | 16.80 / 1680 | 0.815 | 0.815 |
| GateBreaker | 2.0 | 2000 | 14.00 / 1400 | 14.00 / 1400 | 0.758 | 0.758 |
| CommandCruiser | 1.6 | 1600 | 11.20 / 1120 | 11.20 / 1120 | 0.693 | 0.693 |
| Defence platform (not a class) | 1.4 | 1400 | 9.80 / 980 | 9.80 / 980 | 0.657 | 0.657 |
| Cruiser | 1.2 | 1200 | 8.40 / 840 | 8.40 / 840 | 0.618 | 0.618 |
| Freighter | 0.6 | 600 | 4.20 / 420 | 4.20 / 420 | 0.468 | 0.468 |
| Destroyer | 0.45 | 450 | 3.15 / 315 | 3.15 / 315 | 0.417 | 0.417 |
| Frigate | 0.32 | 320 | 2.24 / 224 | 2.24 / 224 | 0.364 | 0.364 |
| Miner (ore hauler) | 0.3 | 300 | 2.10 / 210 | 2.10 / 210 | 0.355 | 0.355 |
| LaneTender | 0.26 | 260 | 1.82 / 182 | 1.82 / 182 | 0.335 | 0.335 |
| Explorer | 0.22 | 220 | 1.54 / 154 | 1.54 / 154 | 0.313 | 0.313 |
| Corvette | 0.22 | 220 | 1.54 / 154 | 1.54 / 154 | 0.313 | 0.313 |
| OreTug | 0.2 | 200 | 1.40 / 140 | 1.40 / 140 | 0.302 | 0.302 |
| GatePicket | 0.12 | 60 | 0.84 / 84 | 0.42 / 42 | 0.246 | 0.186 |
| CaptureTug | 0.12 | 45 | 0.84 / 84 | 0.32 / 32 | 0.246 | 0.166 |
| Gunship (heavy fighter) | 0.14 | 40 | 0.98 / 98 | 0.28 / 28 | 0.262 | 0.158 |
| Courier | 0.08 | 40 | 0.56 / 56 | 0.28 / 28 | 0.209 | 0.158 |
| AssaultShuttle | 0.12 | 30 | 0.84 / 84 | 0.21 / 21 | 0.246 | 0.141 |
| Bomber | 0.14 | 22 | 0.98 / 98 | 0.154 / 15.4 | 0.262 | 0.125 |
| Fighter | 0.1 | 16 | 0.70 / 70 | 0.112 / 11.2 | 0.229 | 0.110 |
| Recon | 0.08 | 14 | 0.56 / 56 | 0.098 / 9.8 | 0.209 | 0.104 |
| Interceptor | 0.07 | 12 | 0.49 / 49 | 0.084 / 8.4 | 0.198 | 0.098 |

Not hulls (always drawn true; listed for proportion):

| Thing | Length m | Source | Free-view units / cm | Seat zoom |
|---|---|---|---|---|
| Humanoid repair robot (the EVA worker) | 1.8 | `InhabitedSizes::PersonKm` (`Embodiment/Embodiment.h`) | 0.0126 / 1.26 | 0.046 |
| Mech | 7.2 (height) | `MechWalker::HeightKm` | 0.050 / 5.0 | 0.080 |
| Satellite | 8 | `InhabitedSizes::SatelliteKm` | 0.056 / 5.6 | 0.083 |
| EVA torpedo | 9 | `EvaPilot::TorpedoLengthKm` | 0.063 / 6.3 | - |
| Launched fighter (wing craft) | 16 | `FighterAI::FighterLengthKm` | 0.112 / 11.2 | 0.110 |
| Launched bomber (wing craft) | 24 | `FighterAI::BomberLengthKm` | 0.168 / 16.8 | 0.129 |
| Cargo pod | 14 | proportion sheet | 0.098 / 9.8 | - |
| Breacher round | 60 (real 18) | `BreacherBays` | 0.42 / 42 | - |

Ratios with true-scale hulls on: carrier / fighter = 200, carrier / person = 1778, fighter / person = 8.9, carrier /
interceptor = 267. A Fighter *hull* (`ShipClass::Fighter`) and a *launched* fighter (wing craft) of the same role are
both 16 m; with the setting off the hull is its 100 m catalog length, 6x apart.

What the seat does to the drawn size (gameplay blend, cm in Unreal):

| Seat held | Zoom | Held hull | Carrier beside it |
|---|---|---|---|
| Fighter helm, setting off (100 m) | 0.229 | 16 cm | 513 cm |
| Fighter helm, on (16 m) | 0.110 | 1.23 cm | 246 cm |
| Repair robot on the plating | 0.046 | 0.058 cm | 103 cm |

That last table is why US-T716 exists: at 100 cm per unit a real-length cockpit is about one centimetre of Unreal
space, so the near plane (`GNearClippingPlane`, floored at 0.01 cm in `AUnitySpaceAppActor::ApplyCamera`) would be a
large fraction of the cockpit, and every shadow, light radius and depth bias authored in centimetres would be a thousand
times too coarse for it. Section 5.2 is the fix.

## 3. What the simulation reads from catalog lengths

`CombatSpec::LengthKm` is simulation data, not a drawing hint. Changing a catalog length changes outcomes and the
saved format, so the Bench digests (`Bench/expected-digests.json`) would move. Readers in `SpaceGodCore`:

- **Separation and collision**: `Fleet::SafeDistanceKm` (`3 + 4 x (La + Lb)`), the true-size separation solve
  (`Fleet.cpp`, body radius `0.5 x LengthKm x ShipLod::ExtentFactor`, weight = length), `SectionColliders` capsules,
  `Collisions`, station cores (`Berths::SolidKm`).
- **Battle layout**: `Battle::AddShip` passes `ship->LengthKm()` to `NewUnit` (the catalog length, never the drawn
  one); a unit's local frame is scaled by its length; platforms use `CombatSpec::PlatformLengthKm`.
- **Class tiers by length**: `Choreography` (capital and light thresholds on `u->LengthKm`), `Formations`
  (`Slot(..., leadLengthKm)`, reach in lead lengths), `FlightDecks` (deck half-length in ship lengths).
- **Handling**: `CombatSpec::PitchYawInertia` and `RollInertia` (mass x length squared), so turn response.
- **Wrecks, salvage, boarding, broadsides, dogfighting, alpha strikes, self-destruct, mech and EVA** read unit or
  hull lengths for reach, blast radius and approach points.
- **Persistence**: `LengthKm` is saved on `CombatSpec`, battle units and wrecks (`Persistence/Registrations/Combat.cpp`).

View-only readers in `SpaceGodCore`, which do not reach `Fleet::StateOf` and so are digest-safe to change:

- `Fleet`'s drawn separation solve (`Fleet.cpp`, the second solve after "The view": `drawnHalf` from
  `ScaleModel::DrawnLengthKm(s)` through `ScaleModel::GameplayShipLength` at `DrawnSeatZoom` and `DrawnBlend`), stored
  in `drawnSeparation` and only added by `DrawnOffsetOf`.
- `IEmbodiable::InhabitedSizeKm` and `ScaleModel::SeatZoom` ("drawing only: nothing in the simulation reads it").
- `RenderLod` / `ShipLod` tiers, by apparent pixels.

**Decision (as built)**: real lengths are a render-side table. The catalog, masses, handling and every sim reader stay as they
are; `tools/bench.ps1` keeps matching. Fighters keep flying their km/s numbers, so a 16 m fighter now covers 6x more
of its own lengths per second on screen than the 100 m drawing did: the speed reads as a fighter's.

## 4. Where scene positions become floats

The floating origin already exists, rebasing every frame rather than past a threshold:

- Every position is a double `DVec3` in scene units, Sun at the origin (`ScaleModel::Layout`, `MapNear`,
  `TransitScene`, `LaneScene`).
- `UnitySpaceApp::Relative(DVec3)` (`UnitySpaceApp.Main2.cpp`) subtracts `SpaceCamera->ScenePosition` in double and
  only then casts to the float `UnityCompat::Vector3` (about 80 call sites). `ToVector` (same file) casts directions and
  camera-relative offsets, the same way.
  `Camera/SpaceCamera.h` and `Camera/StarTravel.h` have their own `ToVector` for poses.
- `Transform::localPosition` (`UnityCompat/UnityRuntime.h`) is float, camera-relative. `UnrealSpace::ToUnreal`
  multiplies by `CmPerUnit()` into an LWC `FVector` when it reaches a scene component. The Unreal camera only ever turns
  at the origin (`AUnitySpaceAppActor::ApplyCamera`).

So float precision near the camera is relative to the camera. A float position 2.5 units out (a carrier's
length at fighter zoom) is exact to about 1e-7 units. The jitter and clipping a true-scale cockpit would show do not
come from that cast. They come from **absolute Unreal size**: a 1.2 cm cockpit against a near plane floored at
0.01 cm, Lumen and shadows tuned in centimetres, and `UpdateClipPlanes` putting the near plane at a quarter of the
nearest surface. Section 5.2 answers that. The rule to keep is that nothing casts an absolute scene position to float
before the camera is subtracted. The paths that carry their own `V()`/`ToV3()` helpers, and so are the ones to check,
are `Smoke/*`, `GodInsideCommand.cpp`, `EffectsCommand.cpp` and `SeatScaleCommand.cpp`.

## 5. How it is built: near field and far field

Three parts. Each is image-invariant except the hull lengths, so the views change only where intended.

### 5.1 Real hull lengths, render side (US-T715)

- `ScaleModel::RealLengthM(ShipClass)` is the "Real m" column above: the nine strike craft, boats and pickets, 0 for
  every other class. `ScaleModel::TrueLengthM(ShipClass)` returns it, or the catalog length where there is none.
- The `scale.trueScale` toggle (`ScaleModel::TrueScale()`, Graphics, default on). The drawn length of a hull is
  `ShipLength(DrawnLengthKm(ship))`, where `DrawnLengthKm` (overloads for a `Ship` and a `BattleUnit`) is the real
  length when the toggle is on, else the catalog length. **`ShipLength(km)` itself does not change**, so
  `BattleKmScale()`, the altitude mapping and every structure, gate and wreck keep their scale. Only per-hull drawn
  lengths shrink.
- Callers that use `DrawnLengthKm`: the main ship render (`UnitySpaceApp.Main2.cpp`, `shipLength[i]` and the drawn
  radius), `FighterViews` for `UnitKind::Ship` units (wing craft already pass 16/24 m), `BattleFx`, `DebrisFields`
  (wrecks), `ShipView`, `HullLighting`, `Tour/TourStops`, `FlybyCommand`, `Embodiment/EmbodimentRoles` and `Fleet`'s
  drawn separation solve. That solve uses the same drawn length, so small craft do not keep the spacing of 100 m hulls.
  Hardpoint, turret and engine positions are fractions of length, so they follow. The assembler's `LengthM` for a class
  is `TrueLengthM` (`Assembly/ModularAssembler.cpp`).
- Seat zoom: `UnitySpaceApp::InhabitedSizeKm()` for a piloted hull returns its `DrawnLengthKm`, and the app eases
  `ScaleModel::SeatZoomFor` of that, so the fighter helm zooms at 0.110, not 0.229.
- Render limits follow on their own: `RenderLod` tiers are by apparent pixels (`RenderLod::ApparentPx` of the drawn
  length), so a 16 m fighter becomes an impostor or is culled at 1/6 of the old distance, and full models are drawn
  only where they cover pixels.
- `sg.Scale` prints the table from the code: per class its catalog km, real m and drawn units at the current blend and
  seat zoom, then the person's row. It also says whether the toggle is on.

### 5.2 Render scale round the seat (US-T716)

The floating origin is per frame (section 4). What a true-scale cockpit needs is **Unreal units per scene unit that
follow the seat**, so the near field is drawn at 1 UU = 1 cm of true size. `UnitySpaceApp::UpdateClipPlanes` calls
`UnrealSpace::SetRenderScale(Scale()->ShipLength(1.0))` every frame, and `CmPerUnit()` becomes:

    CmPerUnit = sg.Origin.CmPerTrueKm / ShipLength(1.0)        // CmPerTrueKm 100 000: 1 true km of hardware = 1e5 UU

At gameplay blend that is `100 000 / (7 x zoom)`: 14 286 in the free view, 130 000 at a fighter's helm, 310 000 for the
repair robot, against the old fixed 100. Scaling every camera-relative position and size by one factor about the eye
changes nothing on screen: angles and depth order are the same. `CmPerUnit()` is one runtime value, 100 until a game
sets it (and 100 when `sg.Origin.CmPerTrueKm` is 0, which switches the follow off). It eases with the seat zoom (it
moves with `ShipLength(1.0)`, which already eases in log space over 0.6 s), and `UnrealSpace::ScaleRevision()` is bumped
when it changes, for what keeps converted values (material positions). It costs one multiply per conversion. With it:

- Cockpit near plane: while a seat is held (`InhabitedSizeKm() > 0`) `UpdateClipPlanes` floors the near plane at
  `sg.Origin.CockpitNearCm` (default 5) true cm, converted with the same factor. The 0.01 cm floor in `ApplyCamera`
  stays as the last guard.
- Everything authored in cm scales with it: light attenuation radii (`Rendering/HullLighting.cpp`), material positions
  (`UnityCompat/ShaderBinding.cpp`) and scene transforms (`UnityCompat/UnityScene.cpp`). Audio already works in scene
  units.
- `UnrealSpace::FromUnreal` (mouse picks, imported-mesh bounds) divides by the same factor.
- `sg.Origin` prints `CmPerUnit`, cm per true km, the near plane and the far field, then the camera's scene position
  (the origin), the near plane in scene units, whether a seat is held and its size, the seat zoom and the blend.

### 5.3 The far field

Multiplying by `CmPerUnit()` pushes far objects out. In the free view Neptune's 4.5e6 units become 6.4e10 cm, inside
Unreal's large-world limit (`UE_LARGE_WORLD_MAX`, about 8.8e12 cm). At the realistic blend (`ShipLength(1) = 0.001`,
factor 1e8) they would not be. So past `sg.Origin.FarFieldCm` (default 1e11 cm = 1 million km), a position is drawn
log-compressed along its own direction, and its size is shrunk by the same ratio (`UnrealSpace::FarField(cm, shrink)`):

    d' = FarFieldCm x (1 + ln(d / FarFieldCm)),   scale' = scale x d' / d

Angular size and the depth order between far objects are kept. Only depth inside one far object is squashed, which no
one can see at that range. It is applied where positions reach the engine, in `UnityCompat/UnityScene.cpp` (scene
transforms, with the size shrunk by `shrink`) and `UnityCompat/ShaderBinding.cpp` (material positions). It is a branch
and a log per far object per frame, and only worlds, orbits and lane curves ever reach it.

### 5.4 What is drawn, what is simulated

- **Near field**: hulls close to the seat or camera are drawn as full or simplified models at real length, by
  `RenderLod`'s pixel tiers. There is no separate near-field distance setting: the tiers decide.
- **Beyond**: impostor, icon, aggregate or culled, as `RenderLod` already decides. Real lengths make small craft fall
  through those tiers sooner, so a 100-ship launch draws its far wings as impostors and marks, not 100 models.
- **Simulation**: unchanged and independent of what is drawn. Every star system is stepped on the shared clock; only
  the active one has views (`UnitySpaceApp` class comment). Nothing in 5.1 to 5.3 is read by the simulation or written
  into the lockstep frames, and each co-op peer draws round its own seat.

### 5.5 Launch tubes (US-T843, US-T854)

A true-scale carrier launches a whole wing at once the way the Galactica does: through rows of launch tubes, each a
true-size bore (`FlightDecks::TubeWidthKm` 18 m by `TubeHeightKm` 12 m, `TubeWallKm` 6 m of hull between bores, at most
`TubesPerTier` 10 to a tier) running in from its mouth 0.15 ship lengths, at most 200 m. A tube is a launch-only
`FlightDeck` (`Tube >= 0`): craft are fired out of its mouth and never land in it, so recovery stays on the flight decks.

Where a hull's tubes come from:

- **Its design.** `SubsystemDef::LaunchTubes` on a hangar with a mouth (`MouthAxis`) lays that many tubes in tiers across
  the mouth, as many to a tier as its width holds. An assembled hull (US-T765) gets it from `VehicleData::FromDesign`:
  a hangar section's kit sockets named `tube*` count as its tubes (and are never picked as its mouth); a part with none
  takes the design's opt-in count, `FactionStyle::LaunchTubes` (`launchTubes` in a Data/FactionStyles.json scale style,
  `tubes=<n>` on `sg.Assemble`), copied to `ModularDesign::LaunchTubes`. `VehicleData::ApplyGeometry` gives the count to
  the first Hangar placed on that mouth. Every built-in design and style has none, so the Bench is unchanged.
- **The setting.** A carrier whose design has none gets `dogfight.launchTubes` (default 0, up to 120) in two flight pods
  off its flanks, half each side.

The flight deck view draws a tube by its mouth alone (no breech frame), so dozens of small mouths read as rows of
ports and not as a lattice of nested frames. How a tube fires its craft is in docs/FlightFeel.md.

### 5.6 Mass launch test (US-T783)

`sg.LaunchTest [game|real|here] [carriers=N] [tubes=N] [seconds=N] [quit]` (`game`, the default, and `real` set the
scale blend to the gameplay or the realistic scale for the run; `here` keeps the current one) lays out N carriers a side off Uranus (5: ten
capitals, 18 squadron craft and 2 recon each, 200 craft), gives every carrier N launch tubes (20, so each craft has a tube
of its own) for the run only, and starts the fight: every squadron goes out through the launch sequencer (US-T779), a wave
every `FlightDecks::TubeCycleSeconds`. The camera sits off one carrier's starboard beam. The setting is put back as soon as
the decks are built, and nothing else is changed, so the Bench is untouched. Once a second the log has a line
(`sg.LaunchTest: t=...`) with the craft at the breech, in the tubes, out and on deck, and that second's mean and worst frame
times; at the end (`seconds`, 40 by default) a summary: frames, mean ms and fps, worst ms, frames over 16.7 ms and over 33.3
ms. `quit` exits after the summary.

Shipping (US-T1170): a Shipping package has no console, no `stat unit`, and `-ExecCmds` is compiled out
(`UnrealEngine.cpp` keeps it under `!UE_BUILD_SHIPPING`), so the command line carries the run instead:
`SpaceGod.exe -LaunchTest="game seconds=30 quit"` (the same words as the console command) starts it once the engine is up, in
any configuration. Shipping has no log (the installed engine refuses `bUseLoggingInShipping`, US-T1172), so every
configuration appends the lines to `Saved/Profiling/LaunchTest.txt` (a Shipping package writes it under
`%LOCALAPPDATA%\SpaceGod\Saved`). The mean, worst
and over-16.7/33.3 ms figures stand in for `stat unit`.

How to measure, one heavy process on the machine at a time, a Development build, the window at the resolution played:

1. `stat unit` and `stat unitgraph`: Game, Draw, GPU and Frame through the launch. Game is the simulation and the views;
   Draw the render thread; a launch should not move Draw much past the fight before it.
2. `stat gpu`: the passes. Lumen and the translucency (glows, trails, line lists) are the ones the launch adds to.
3. `stat scenerendering`: draw calls and mesh draws; the launch's craft models, glows and trails should add a few draws,
   not one per craft.
4. `sg.Lod`: the render budget's tiers and the ship pool's in use, parked, spawned and reused.
5. An Insights trace: start the game with `-trace=cpu,gpu,frame,bookmark` (or `trace.start` in the console), run
   `sg.LaunchTest seconds=30 quit`, and open the `.utrace` in Unreal Insights. Look at the worst frames in the first ten
   seconds (the wing coming out), `FTSTicker` (the test and the game's own tick), `UnitySpaceApp` Update and the battle step.

What the pass changed (render only):

- Fighter views are built at most `FighterViews::MaxCreatesPerFrame` (8) a frame, so the launch's 200 craft models are
  built over 25 frames rather than in one; the views' live and gone bookkeeping is a frame stamp, not two hash sets built
  every frame.
- Every launch tube's mouth is drawn into one line list (as the trails are, US-T822) instead of three line strips a tube:
  ten carriers with 20 tubes each were 600 strips, now one draw.
- The engine exhaust emitter's `FxHull` keeps its lists between hulls (`FxHull::Reset`), so the craft exhausts allocate
  nothing a frame.

Read and found already bounded: the render budget (sorted candidates in grow-only arrays), the ship view pool (parked
views held to the drawn caps), the instanced glows and batched trails, and the sequencer's per-frame work (a few vector
operations a craft). `FlightDecks::Catapult` counts the craft already launching from the carrier by walking the battle's
units, once per craft launched: 200 craft is some 20 000 checks in the launch frame, a one-off, left as it is.

Numbers (to be filled in by the owner; this machine, Development, 2560x1440, Epic unless noted):

| Measure | Before the fight | Launch (first 10 s) | After (wings out) |
|---|---|---|---|
| Frame ms mean (`sg.LaunchTest` log) | | | |
| Frame ms worst | | | |
| Game ms (`stat unit`) | | | |
| Draw ms (`stat unit`) | | | |
| GPU ms (`stat unit`) | | | |
| Draw calls (`stat scenerendering`) | | | |
| Worst frame's top cost (Insights) | | | |

Shipping numbers (US-T1171): the package built at 41905d2 (R:\Apps\SpaceGod.Game), 1280x720 windowed,
`SpaceGod.exe -windowed -ResX=1280 -ResY=720 -LaunchTest="<scale> seconds=40 quit"`, 5 carriers a side (210 units, 200 craft),
both runs exit 0. Not a fully quiet machine (other agents working other repos): no cl.exe, UnrealEditor or UnrealBuildTool
running, six dotnet.exe, about 8.9 GB RAM free at the start.

| Scale | Frames | Mean ms (fps) | Worst ms | Over 16.7 ms | Over 33.3 ms |
|---|---|---|---|---|---|
| game | 799 | 50.11 (20.0) | 1605.99 | 799 | 744 |
| real | 1168 | 34.25 (29.2) | 1936.63 | 1152 | 422 |

The worst figures are single-frame hitches, not the steady state: game's is the last logged frame (t=39, one frame after
the wings were out, ahead of the quit); real's is one frame at t=26 (a 992.79 ms second mean over one frame). Steadily, game
ran 35 to 58 ms a frame with per-second worsts of 42 to 83 ms, apart from 235.63 ms in the first second (the wing coming out)
and 321.54 ms at t=30; real had one more 236.73 ms frame at t=29. Game scale is the slower of the two here (about 15 ms a
frame more than real). The 30 s game-scale run on 2026-12-08 (734 frames, 40.90 ms mean, 423.82 ms worst) is in the same
range. Per-second lines are in each run's `LaunchTest.txt`.

Top three costs (US-T1174): a Development build (the editor binaries run with `-game`; there is no packaged Development
exe) of e298eb5e, 2026-12-24, the same 1280x720 windowed run with `-statnamedevents -trace=cpu,gpu,frame,bookmark
-ExecCmds="stat unit, stat SpaceGodRadio"`. The figures are ms per frame over the 40 s watch, exported from the Insights
traces (`UnrealInsights.exe -NoUI`, `TimingInsights.ExportTimerStatistics`); they stand for `stat unit`'s Game, GPU and
Draw, whose on-screen values were not recorded. `-statnamedevents` adds some overhead. No build or editor was running.

| Scale | Frames | Mean ms (fps) | Worst ms | 1. Game thread: the app's tick | 2. GPU frame | 3. Render thread, waits excluded |
|---|---|---|---|---|---|---|
| game | 1166 | 34.33 (29.1) | 1080.47 | 27.7 | 13.9 | 8.5 |
| real | 1297 | 30.86 (32.4) | 156.37 | 24.6 | 11.1 | 7.1 |

1. The `UnitySpaceApp` actor's tick (simulation and views) is the frame: 24.8 ms (game) and 22.9 ms (real) of it is its own
   time, which has no scopes inside, so the trace does not split it further.
2. GPU: scene rendering is most of it, and temporal super resolution the largest named pass (3.7 ms game, 2.7 ms real).
3. Render thread: the deferred renderer (4.6 and 3.9 ms) and primitive updates (2.5 and 2.1 ms).

`stat SpaceGodRadio`: the whole radio tick is about 0.03 ms a frame.

Hitches: the Shipping runs' 1.6 to 1.9 s single frames (game t=39, real t=26) did not recur here. The worst Development
frames were in the app's tick too: game's 1080 ms in the first second of the launch, real's 156 ms at t=27. What caused the
Shipping ones is not known.

The largest cost, fixed (US-T898). Scopes added round the app's Update, view updates and end-of-frame sync (`SG_*`,
kept) show that the tick's "own time" was mostly `UnityScene::Sync`, the copy of the scene to Unreal's components: 18.8 ms a
frame in game scale, over the simulation and views (9.0 ms). Its largest part was line meshes (the trails' one list of some
9700 vertices, the launch tube mouths, the deck lines): every change rebuilt the whole ribbon mesh and, for the component,
a new scene proxy; only triangle meshes were rewritten in place (US-T62). Lines with unchanged indices are now rewritten in
place too. Same build type, flags, resolution and run as above, over the 40 s watch:

| Scale | Mean ms (fps) before (US-T1174) | Mean ms (fps) after | App tick ms before / after | Over 33.3 ms before / after |
|---|---|---|---|---|
| game | 34.33 (29.1) | 27.45 (36.4) | 27.7 / 22.4 | 547 of 1166 / 59 of 1458 |
| real | 30.86 (32.4) | 22.72 (44.0) | 24.6 / 18.9 | 322 of 1297 / 29 of 1761 |

A game-scale run with only the scopes added ran 35.09 ms a frame (tick 28.1 ms, `UnityScene::Sync` 18.8 ms); after the fix
`UnityScene::Sync` is 13.3 ms (game) and 10.6 ms (real). The after runs had two exited game processes from earlier captures
still held by Windows (idle, no CPU). Game scale's worst frame after was 1581.72 ms, in the launch's first two seconds
(1080.47 before, 268.43 in the scopes-only run): the launch hitch is not addressed. Still in the sync: meshes whose vertex
count changes (battle and world effects) are converted afresh.

The launch freeze (US-T1277). Same build type, flags and resolution, `sg.LaunchTest game seconds=12`, the game process
stopped by its id once the summary was logged; `loadtime` added to the trace channels. In the one reproduction (1606.38 ms
worst, in the launch's first frame) 1.75 s of a 1.9 s game-thread tick was `StaticMeshCompilationStall StaticMaterials`
under `UnityScene::Sync`: three waits (1029, 533 and 189 ms) on imported ship meshes the uncooked editor binaries were still
building in the background, because the copy asks each component for its materials the frame it gets its mesh. A cooked
package has its meshes built, so this wait is Development's (`-game`) alone. `UnityScene::Sync` now leaves a mesh that is
still compiling until it is done (the component draws nothing for those frames).

| Runs (worst frame ms) | DDC as left | Static meshes rebuilt (`-DDC-All-MissTypes=StaticMesh`) |
|---|---|---|
| Before | 1606.38, 266.75 | 167.11, 173.73 |
| After | 272.51, 196.26, 183.26 | 205.01, 175.27, and 173.16 with `Editor.AsyncAssetCompilationMaxConcurrency=1` |

None of the six after traces has a `StaticMaterials` wait. The freeze came in one before run of four, so
the after runs alone do not prove it gone; the trace's cause and the guard do. What remains in the worst launch frame
(a warm before run, 258 ms) is mostly the game thread waiting on the render thread (156 ms). `RenderData` waits of the same
kind are still there while the game loads, before the fight starts. The Shipping runs' 1.6 to 1.9 s hitches later on are a
different thing and their cause is still unknown.

Effect meshes whose count changes (US-T1278, tried and rejected). Temporary per-mesh timers, game scale, ms a frame in the
copy of dynamic meshes: converting afresh 3.30 and `SetMesh` 0.88, of which battle effects 1.31 + 0.31, world smoke
0.99 + 0.21 and world glows 0.55 + 0.16; rewriting in place 4.68, of which the trails 2.36, hyperlanes 0.71, deck lines
0.77 and tube mouths 0.44. The attempt gave a triangle mesh whose count kept changing a fixed list of three-corner
triangles with room to grow (the spare ones collapsed to a point), rewritten in place. It was slower, so it is not in the
code. Same build type, flags, resolution and 40 s run as above, three captures a side, before at e49bd371:

| Value (three captures) | Game before | Game after | Real before | Real after |
|---|---|---|---|---|
| Mean ms | 26.60, 25.91, 26.17 | 27.54, 26.78, 28.74 | 24.25, 23.16, 24.90 | 24.20, 24.26, 24.63 |
| `UnityScene::Sync` ms | 12.42, 12.19, 12.40 | 13.91, 13.58, 14.25 | 11.02, 10.40, 11.12 | 11.83, 11.92, 11.87 |
| App tick ms | 21.51, 21.13, 21.27 | 23.00, 22.36, 23.63 | 19.62, 18.49, 19.36 | 19.78, 19.93, 20.48 |
| Frames over 33.3 ms | 45, 57, 51 | 68, 48, 109 | 48, 36, 44 | 40, 41, 45 |

Not established: why. The likely reason is that a rewrite that changes uvs costs far more a vertex than one that moves
positions only (the trails' 9126 vertices take 2.36 ms, the hyperlanes' 22 000 take 0.71), and the effects change their
uvs every frame; the split between the rewrite and `FastNotifyPositionsUpdated` was not timed. That split is the next
thing to measure, since it also decides what the trails cost.

The upload, split (US-T1286). Temporary timers, game scale, one 40 s run, ms a frame: `Refill` 0.89 and
`FastNotifyPositionsUpdated` 4.18, so the engine's upload was the cost, not the rewrite. By mesh (`Refill` / upload):
trails 0.45 / 2.44 (about 10 000 line vertices, 34 000 render vertices), hyperlanes 0.27 / 0.43, the two decks' lines
0.06 / 0.64 (5 vertices a mesh, some 28 rewrites a frame), launch tube mouths 0.07 / 0.36. A component with one material
has one render buffer, which the engine rewrites on the game thread alone; several buffer sets it rewrites in parallel
(the bounds task it also waits on ran 0.12 ms a frame in all). A mesh of more than 2048 triangles rewritten in place now
has its buffers split into sets of that many (`SplitRenderBuffers`, `UnityScene.cpp`): the trails' upload is then 0.50 and
the hyperlanes' 0.13, all uploads 1.82. Same build type, flags, resolution and 40 s run as above, three captures a side,
the before ones being those of the table above (e49bd371):

| Value (three captures) | Game before | Game after | Real before | Real after |
|---|---|---|---|---|
| Mean ms | 26.60, 25.91, 26.17 | 23.74, 24.14, 23.08 | 24.25, 23.16, 24.90 | 20.72, 21.65, 21.80 |
| `UnityScene::Sync` ms | 12.42, 12.19, 12.40 | 10.13, 10.25, 9.97 | 11.02, 10.40, 11.12 | 8.69, 8.93, 9.15 |
| App tick ms | 21.51, 21.13, 21.27 | 18.58, 19.00, 18.10 | 19.62, 18.49, 19.36 | 16.28, 16.71, 17.19 |
| Frames over 33.3 ms | 45, 57, 51 | 42, 41, 28 | 48, 36, 44 | 30, 25, 26 |

Left as they are: the small meshes' fixed cost a rewrite, and the effects meshes, whose count changes.

The Shipping hitches, repeated (US-T1285): they did not happen again, and no cause was found. A Shipping package of
d168fa4c, the same 1280x720 windowed `-LaunchTest="<scale> seconds=40 quit"`, 2026-12-24, three runs a scale. The machine
was shared with other agents' work (CPU 10 to 41% busy before a run), and some runs overlapped their builds or games:

| Scale, run | Frames | Mean ms (fps) | Worst ms (second) | Next worst second over 100 ms | Over 33.3 ms | Overlapped |
|---|---|---|---|---|---|---|
| game 1 | 2061 | 19.41 (51.5) | 270.00 (t=1) | 147.63 (t=30) | 18 | desktop apps only |
| game 2 | 2085 | 19.19 (52.1) | 279.38 (t=1) | 162.95 (t=30) | 15 | a dotnet build, Unity |
| game 3 | 2189 | 18.28 (54.7) | 171.35 (t=1) | 153.11 (t=30) | 9 | builds, a universe export, a game |
| real 1 | 2229 | 17.95 (55.7) | 154.97 (t=27) | none | 9 | games, a dotnet build |
| real 2 | 2269 | 17.63 (56.7) | 163.70 (t=27) | none | 9 | none |
| real 3 | 2209 | 18.11 (55.2) | 155.85 (t=27) | none | 11 | none |

No frame in the six reached 300 ms. Which change since 41905d2 removed the 1.6 to 1.9 s frames, or whether something else
on the machine caused them in the US-T1171 runs, is not established. Each run still has one frame of about 150 to 165 ms
at t=30 (game) or t=27 (real).

That frame is a rewind keyframe (US-T1298). The six US-T1286 Development traces (the upload split's after runs) have it too,
one frame of 129 to 156 ms 30 s into the 40 s watch in every one. In the two exported (game, real) the app's Update takes
116 and 136 ms, of which the first 110 and 131 ms, before the clock steps, have no scope: the world step, the galaxy,
the views and the GPU are not in it. `UpdateRewind` runs there, and takes its keyframe by walking the whole world on the
game thread (`CaptureSave`, `RewindRing::Capture`; docs/REWIND.md, open problem 2: 110 to 490 ms). `-norewind`, which
takes no keyframes (and has no hold rewind), removes the frame. Same 1280x720 windowed 40 s run, 2026-12-25, the Shipping
package of d168fa4c and, for Development, the editor binaries with `-game`:

| Build, scale | Rewind on: the frame (second) | `-norewind`: worst frame after t=1 |
|---|---|---|
| Shipping, game (one run a side) | 165.89 ms (t=30) | 59.03 ms (t=24) |
| Shipping, real (rewind on only) | 154.15 ms (t=27) | not run |
| Development, game (one run a side) | 152.16 ms (t=28) | 5556.87 ms at t=6, not explained; none over 82 ms after it |

Not fixed: a cheaper, incremental or off-thread capture is not a contained change (US-T1300). The frame stays, and recurs
in play wherever a keyframe is due. Why the second keyframe lands near 30 s when the floor between two is 20 s
(`MinWallGapS`) is not established. No code changed, so there is no after figure.

## Settings this plan introduces

| Setting | Default | Where |
|---|---|---|
| `scale.trueScale` (real hull lengths) | on | `ScaleModel::TrueScale`, Graphics (US-T715) |
| Real length per class | the "Real m" column | `ScaleModel::RealLengthM` / `TrueLengthM` (US-T715) |
| `sg.Origin.CmPerTrueKm` (render cm per true km of hardware; 0 = fixed 100 cm per unit) | 100 000 | console variable, `UnrealSpace.cpp` (US-T716) |
| `sg.Origin.CockpitNearCm` (near plane while a seat is held, true cm) | 5 | console variable, `UnitySpaceApp::UpdateClipPlanes` (US-T716) |
| `sg.Origin.FarFieldCm` | 1e11 | console variable, `UnrealSpace::FarField` (US-T716) |
| Launch tubes per carrier without its own (`dogfight.launchTubes`, 0 to 120) | 0 (none) | `FlightDecks::LaunchTubes` (US-T843) |
