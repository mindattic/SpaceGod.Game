---
layer: design
status: living
---
# 13. Art and effects

Art direction, asset sources, lighting, every effect and the performance rules. Code paths are under
`Cpp/Source/SpaceGod/` unless noted. Companion docs: [ThirdPartyArt.md](../ThirdPartyArt.md),
[Vehicles.md](../Vehicles.md), [Effects.md](../Effects.md), [ScaleProportions.md](../ScaleProportions.md),
[TrueScale.md](../TrueScale.md), [MANALITH_VISUAL_SPEC.md](../MANALITH_VISUAL_SPEC.md).

## 13.1 Direction and laws

- A real solar system and a dark sky: hard light from the star, colour from the nebula, lit windows and nav lights.
- **Prebuilt art first** (BIBLE LAW-4, US-T149): the purchased packs are used whole; procedural art is a fallback.
  Third-party assets are never committed.
- Both scales for everything (LAW-1). Tunables are settings (LAW-6).
- Machines only: no people to inhabit, no walkable interiors.
- A sign-off board is in progress: a "Developer Scene" that stages one asset at a time, looping (US-T1186, `-DevScene`,
  `sg.DevScene`, `Data/Assets/Assets.json`), and the Studio board that signs assets off (SGS-T57).

## 13.2 Art sources

| Source | Draws | Import | Switch off |
|---|---|---|---|
| Ultimate Spaceships Creator (USC) | every ship hull, turrets, thruster bells, cargo | `tools/import-usc.ps1` | `-NoUSC` |
| Star Sparrow | the fallback kit for ships and small craft | `tools/import-starsparrow.ps1` | `-NoStarSparrow` |
| Space Station Creator (SSC) | stations, factories, depots, habitats, gateways, shipyards, platforms, derelicts | `tools/import-ssc.ps1` | `-NoSSC` |
| Kenney Space Kit (CC0) and `ShipMeshFactory` | fallback hulls | committed | - |
| Quaternius (CC0) | the mech | `tools/bake_mech.py` | - |
| Meshy PBR | the Manalith | `tools/import-manalith.ps1` | - |

Order: USC, then Star Sparrow, then procedural. Without a pack, headless or with `-nullrhi`, the procedural hulls draw.

**Ship rules.** Each class flies a fixed pack ship (`UscKit::PickOf`); picking draws no random numbers. Navies use
Galactic Leopard capitals, pirates Void Whale; fighters Hyper Falcon, bombers Night Aye, gunships Strider Ox, local
traffic Force Badger. Warships come as bow and stern cut at `ShipMeshFactory::SplitZ` so they break in two. Liveries are
the pack colour nearest the faction's hue, pirates black, civilians white. Every hardpoint is skinned (US-T1000).

**Vehicle data.** `Data/Vehicles/Vehicles.json` holds engine ports and hardpoints and moves them in game.
`sg.ExportVehicles` writes it; SpaceGod.Studio edits it. `Data/ModularParts.json` catalogues 298 kit parts for the
seeded hull assembler (`sg.Assemble`).

## 13.3 Materials and lighting

- **Lit hulls** (US-T172, `Rendering/HullLighting`): `M_USCShipLit`, `M_SSCStationLit`, `M_StarSparrowShipLit` with the
  packs' PBR maps. One hard directional key light from the star with cascaded and contact shadows and eclipse cut-off;
  an
  unshadowed companion or fill light; sky light from the system sky; planetshine; rim and ambient floor; emissive
  windows; nav lights (red port, green starboard, white strobe and stern, red beacon on big hulls); headlights on the
  nearest small craft. Tuned by `sg.HullLighting.*`; `-LegacyHullLighting` for the old path.
- **Hull master** (US-T850, `M_HullMaster`, `sg.HullMaster`): panel lines, wear, grime, window lights and damage in 8
  keel sections. Built by `tools/build-hull-material.ps1`.
- **Renderer** (US-T790, `Rendering/SpaceLighting`): deferred, Lumen, MegaLights, virtual shadow maps, held off per
  preset by Settings > Graphics. `sg.SpaceLighting.ExposureEv`, `LumenReachM`, `ShadowReachKm`.
- **Other materials:** `M_Fx` (glows, rings, shields), `M_Smoke` (clouds), `M_HullShield`, `M_ManalithLit`,
  `M_ManalithShard`. SpaceGodRender shaders are in `Shared/Plugins/SpaceGodRender/`.

## 13.4 Sky and space

| Thing | What draws it |
|---|---|
| Skybox (U.SPC-T595) | `Views/SkyView`: catalogue panoramas, drop-in 2:1 .jpg or .png, Shift+K cycles |
| Painted skies beyond Sol (US-T132) | `Rendering/SystemSkies`: 2048 x 1024, made from the biome on worker threads |
| Layered sky (US-T145) | `Views/SkyLayers`: infinite Milky Way, the system painting as a volume, jump stars, warp tunnel; `sg.SkyMode` |
| Stars | `Views/Starfield` point cloud, galactic plane in the right place |
| Bodies | `Views/BodyView`: spheres, rings, coronas, Venus super-rotation, god view from inside as wireframe (US-T442) |
| Between stars | `Views/InterstellarView`: real positions, gate lattice, blockades |
| Nebulae and ice, graveyards, belts | `SpaceFeaturesView`, `GraveyardView`, `AsteroidBelt`, `DebrisFields` |
| Space dust (US-T729) | `Views/DustField`: speed cue round the camera; setting `graphics.spaceDust` |
| Orbital works | `StructureViews`, `HarvesterView` (gas works), `SatelliteSwarm`, `TetherView` (Earth's 104,000 km tether) |

## 13.5 Effects

Every effect is drawing only; the simulation never reads it.

| Effect | How it should look | Drawn by |
|---|---|---|
| Engine flame and clouds | hot drive-blue at birth cooling to pale vapour; fighter 0.9 s, capital 3.0 s; curving trails | `HullThrusters`, `WorldFx`, `M_Smoke` (US-T447) |
| RCS and retros | small cold white puffs | `HullThrusters`, `WorldFx` |
| Boost, cruise engage | kick ring and flash; stern shock ring | `WorldFx` |
| Venting and breaches | gas and fire from holes, each following the bow or stern it is in when a hull splits (US-T1201); wrecks smoke | `ShipView`, `WorldFx` |
| Laser | faction-tinted beam sweeping on in the first 30% of its 0.22 s (0.35 s heavy), scorch on hit | `BattleFx` |
| Railgun | thin near-white streak, 0.16 s | `BattleFx` |
| Tachyon lance | whole violet-white line at once, 0.6 s | `BattleFx::DrawLance` |
| Phaser | amber line with white core; lance 0.5 s, sweep 0.12 s | `BattleFx` |
| Plasma | green-white bolt that travels; splash grows with damage carried | `BattleFx` |
| Guns / vulcan / point defence | tracers 0.1 / 0.07 / 0.08 s; vulcan orange-red | `BattleFx` |
| Flak | tracer, flash, hanging grey puff (capped 34 px, US-T216) | `BattleFx` |
| Missiles, rounds, mines, EMP, hive split | trails; fireball and ring; blue crackling shell; amber split | `BattleFx` |
| Shield hit | hex lattice ripple on the struck arc, coloured by emitter | `BattleFx`, `M_HullShield` |
| Hull hit sparks | at the hull and, for your craft, streaks by the camera (US-T880) | `WorldFx`, `HullSparks` |
| Section lost | bow or stern tumbles away, burning, 7 s | `ShipView`, `BattleFx` |
| Explosion by hull size | fireball grows with the hull, capped near 160 px (flash 240 px), 3.2 s; shockwaves, embers, cloud 8 s; a part lost is a third the size | `BattleFx`, `WorldFx` |
| FTL spool, abort, jump | cold blue pulse; hot collapse; flash, ring, streak | `BattleFx`, `WorldFx` |
| Jump gate | violet fold ring, white flash, streak | `GateView`, `WorldFx` |
| Hyperlane | ribbon, ring gates, pulses, translucent tunnel (US-T195) | `LaneView`, `LaneTunnel` |
| Hyperspace toll | screen distortion by exposure (US-T191) | `Rendering/HyperspaceToll` |
| Possession | 22 motes cross from the eye into the hull, halo and sweep; enter 2.7 s, leave 2.0 s | `PossessionFx` (US-T446) |
| Other player's hull | additive shine | `EmbodiedShine` |
| Biomass | soft-body meat, mouths, bone, hair, ripple on a hit; Earth's walled Exclusion | `BioMassView`, `EarthBiomassView` |
| Manalith | 3 km PBR stone, closed-form tumble, blue Fresnel rim #7590C8, continuous shard tail | `ManalithView` |
| Mech, repair robot | 13-part walker; suited figure | `MechView`, `EvaWorkerView` |

Comfort: **Reduce flashes and shake** dims flashes, drops sweeping rings and keeps 40% of sparks.

## 13.6 Both scales

`ScaleModel` (`Cpp/Source/SpaceGodCore`) holds real hull lengths; gameplay scale draws 7 units per km. `G` switches
drawing only. `scale.trueScale` is on by default. Seat zoom is clamp((size / 4 km)^0.4, 0.04, 1). Stations have berths
(`Berths.h`). Effects are held a few pixels wide so a battle reads from across the system.

## 13.7 LOD and performance budgets

A thing is drawn as Full, Simplified, Icon, Aggregate or Culled (`Core/RenderLod.h`).

| Setting | Default | Meaning |
|---|---|---|
| `lod.fullCap` / `simplifiedCap` / `iconCap` | 40 / 150 / 2000 | most ships per tier; target, wing, attackers first |
| `lod.hysteresis` | 0.15 | swap margin |
| `lod.simplifyPx` | 48 | full to hull only |
| `lod.shipIconPx` | 5 | model to faction icon |
| `lod.cullPx` | 1 | smallest drawn |
| `lod.aggregatePx` | 14 | merge icons |
| `lod.worldEffects`, `lod.battleEffects` | 100% (25 to 200%) | effect budgets |

Effect pools: 5,000 clouds, 3,000 sparks, 400 flashes, 260 clouds a hull; exhaust LOD between 7 and 220 px. Kit hull
pieces are Nanite. `AssetStreamer` loads off the game frame and warms the next system.

**Target:** a playable frame rate in a five-carrier fight in Shipping at both scales (US-T896). **Measured**
(TrueScale.md, US-T1171, 1280x720, 210 units): game scale mean 50.11 ms (20 fps), real 34.25 ms (29.2 fps), with
single-frame hitches over 1 s. **The target is not met.**

## Built since this chapter

- **Every ship's drives show** (US-T1200): cruise and FTL flashes for AI hulls as for the hull at the helm
  ([Effects.md](../Effects.md)).
- **Hangar doors and spinal guns from the kit** (US-T1249, `Rendering/UscKit.cpp`): with the Ultimate Spaceships Creator
  pack there, a hangar's lit mouth has an armoured frame and a door run half up, and a spinal gun is a trunk, breech and
  barrel of kit modules with its lit coils standing out of them. Without the pack both are the procedural parts, as before.
- **Fittings sit on the hull that is drawn** (US-T1253, `Rendering/MountSeats.cpp`): a layout places its hardpoints for the
  plain hull, so on a kit hull each turret, launcher, emitter and hangar mouth moves to the nearest spot of skin that will
  hold it, and its shots start there. The fight still aims and hits by the layout's own places.
- **Each spacecraft has its own shape** (US-T1250): a relay, a probe, Hubble, Webb, the ISS and Tiangong are told apart at a
  glance.

## Gaps

| Gap | What it should do | Where | Size |
|---|---|---|---|
| Fight frame rate | Hold 30 fps at minimum (16.7 ms preferred) in the five-carrier fight at both scales; remove the second-long hitches; record the top costs (US-T896) | `Views/FighterViews`, `BattleFx`, `WorldFx`, sim profile | L |
