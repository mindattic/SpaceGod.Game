---
layer: release
status: living
---
# SpaceGod.Unreal — Release charter

> The one finish line this repo is working toward. Every open ticket in this repo sits under one of the epics
> below, and every epic is part of the milestone. Work that does not fit is out of scope until this milestone is
> reached (owner, 2026-11-27, MAT-T319).

## 1. What this is
SpaceGod: a co-op space game in Unreal Engine 5.8 (C++) where an unseen god over a simulated galaxy drops into any
ship or craft and flies it, in true scale or game scale. SpaceGod.Unreal is the one true SpaceGod; every other copy
is an archive.

## 2. The milestone: SpaceGod 1.0, the Fly-this slice {#milestone}
- **Milestone:** MS-14, "SpaceGod 1.0: playable Fly-this combat loop"
- **Published means:** an internal game build at `<Release folder>\SpaceGod.Game\SpaceGod.exe`
  (Shipping), started from the `SpaceGod` Desktop shortcut through `run.ps1`.
- **The natural stopping point:** the owner can sit down and play one complete core loop without help: Quick Start
  in Sol, find a fight or accept a mission from the god view, Fly this into a fighter (launching from a carrier
  where one is present), fight with clear hit and kill feedback, see the fight resolve and the debrief and career
  update, and return to the god view; the same loop works with the scale toggle on either side. It stops here
  because this is the first point where SpaceGod is a game rather than a growing simulation, and every system it
  needs is already on main.

## 3. Done when (acceptance checks)
1. build — `tools/build.ps1` builds the editor target clean on main, and `tools/bench.ps1` matches
   `Bench/expected-digests.json`.
2. exists — `<Release folder>\SpaceGod.Game\SpaceGod.exe` (Shipping) exists and launches.
3. signoff — the owner plays the loop end to end (Quick Start, Fly this or a mission, fight, debrief, back to the
   god view) in both gameplay and realistic scale.

## 4. Epics, in priority order
| Priority | Epic (ticket) | What it delivers | Features |
|---|---|---|---|
| built | US-T964 Light Society foundation | The agent-society foundation of "Modeling Earth-Scale Human-Like Societies with One Billion Agents", self-contained, at game scale, fed by and feeding the live game (closed: US-T965..T967) | — |
| 1000 | US-T942 Live Sol sandbox: inhabit anything | Sol runs live; inhabit any ship, station or mech, ride along or take over; hunt pirates, turn on your own clan, rob ships on the lanes (built: US-T947..T951); then the lossless 1080p60 tour film | US-T943 Final gate: tests then tour film (1010: US-T946 open; US-T944, US-T945 done) |
| 900 | US-T891 Ships as a normal game | Shipping and DebugGame packages installed on R: start like a normal game and hold frame rate in a carrier fight | US-T895 Run menu packages (built), US-T896 Frame budget in a fight (980: US-T897, US-T898), US-T1005 Plays as a normal game (970: US-T993, US-T1003) |
| built | US-T892 The Fly-this loop | Quick Start to a fight or mission, fly it, see it resolve and the debrief, back to the god view | US-T899, US-T902, US-T905 (all closed) |
| 700 | US-T893 Both scales | Every loop step works in gameplay and realistic scale, including toggling mid-fight | US-T907, US-T909 (built), US-T1004 Every loop role at both scales (790: US-T941) |
| built | US-T894 Prebuilt art in the loop | Loop ships and stations drawn from USC, Star Sparrow and SSC prebuilts | US-T912, US-T914 (both closed) |

After this milestone come MS-148 "1.1: the loop in co-op" (epic US-T1006, 600) and MS-149 "1.2: the finished game"
(epic US-T1015, 500); `docs/SPEC.md` holds the whole product.

## 5. Out of scope (not before this milestone)
A new request that lands here is filed `proposed`, never approved automatically. Permanent rejections (walkable
interiors, procedural art where a prebuilt fits, rewind branching, ghost loops, named civilisation crises, new roles,
LLM stories, soak and bughunt loops) are on `docs/SPEC.md` §2.2, "Never in the product".
- Co-op work beyond what already works: MS-148.
- Keeping more than one replaced fight in a rewind (on main, proofs pending): MS-149. Frontier relic salvage and trade
  has landed (US-T1017).
- New galaxy systems (polity, economy, Kardashev, lore, Prose, encyclopedia) beyond what `docs/SPEC.md` lists: not
  in the product unless the owner adds them to the spec.

## 6. Current verified state
- On main: god view and possession (docs/GodView.md, docs/Possession.md), Fly this into a battle (US-T806), carrier
  flight decks, launch tubes and the tube launch view (US-T779, US-T786, US-T843), dogfight AI, hit and kill feedback
  (US-T751, US-T866, US-T867, US-T880), combat radar (US-T853), pilot career and missions with briefings and
  debriefings (US-T812), tactical write-back (US-T809), joystick and pad curves (US-T826, US-T827), USC, SSC and Star
  Sparrow imports (docs/ThirdPartyArt.md), the scale toggle (G, docs/Controls.md).
- Deploy: `run.ps1 -Redeploy` packages Shipping to `<Release folder>\SpaceGod.Game` (`/release`); the Shipping
  package is US-T889 (in progress).
- 884 tickets closed by 2026-11-27.
- Added by 2026-12-07: relic salvage and rare goods (US-T1017, docs/Frontier.md); machines only (US-T1152) and one seat
  transition for every seat change, co-op grants included (US-T1153); satellites shared in co-op (US-T1130); replaced
  fights kept up to four and co-op seats in rewind (US-T1100 to US-T1112), code on main.
- Not yet proved: the rewind self-test with three fights (US-T1111), the co-op smoke runs (US-T1117, US-T1132 to
  US-T1134, US-T1139, US-T1140, US-T1146) and the Shipping package smoke (US-T1105, US-T1110). The owner's
  playthrough (US-T1022, US-T1129) is open.

## 7. Decision record
- 2026-11-27 — the owner chose SpaceGod.Unreal as the one SpaceGod; the milestone is a playable slice of one core
  loop, both scales; civ dynamics and open-ended galaxy systems out of scope; prebuilt art first.
- 2026-11-27 — charter drafted from README, docs, git log and tickets; Legion vote: Approve, 9 of 9 voters (plurality quorum reached, consensus 1.0); no dissent.
- 2026-11-28 — the owner asked directly for the live-Sol sandbox (US-T942): inhabiting stations and mechs and pirate
  play, previously out of scope below, are now in, ahead of the other epics; it ends with the full test suite and a
  lossless 1920x1080 60 fps film of the tour.
- 2026-11-28 — the owner set a goal (US-T964): build the Light Society paper's foundation into the simulation at game
  scale. Agent-society dynamics, which the out-of-scope list below excludes as galaxy-scale civ dynamics, are in for that
  foundation; the named crises (famine, secession and the rest) stay out.
- 2026-11-30 — MAT-T360 consolidation: 16 open → done 2 (US-T939, US-T940), superseded 2 (US-T933, US-T937 by
  US-T941), wont-do 0, kept 12; US-T942 added to MS-14; spec: built 35, active 6, next milestones 8 stories plus 2
  docs tasks (MS-148, MS-149).
- Triage: SpaceGod.Unreal 4 open (US-T873, US-T874, US-T889 kept; US-T890 is the triage job itself) plus 25 new tickets (4 epics incl. US-T891, 9 features, 12 tasks). Archive copies: Unity.SpaceGod 55 open, SpaceGod.Unity.CSharp 1, SpaceGod.Unreal.CSharp 1, SpaceGod.Unreal.Cpp 0, Unreal.SpaceGod 0; all 57 closed wont-do (civ dynamics out of scope, or archive-repo upkeep), none re-filed because none is core to the loop.
- 2026-11-30 — MAT-T462 source-to-sea pass: names made outcome/capability-level, buckets dissolved where present, release-sequence `requires` links added (see SPEC §8).
- 2026-12-07 — the owner: machines only for now, so humanoid robots are acceptable but people (ejected pilots, marines)
  are not embodied (US-T1152); and a seat change from the god, between seats or back to the god is one seamless
  transition, co-op grants included (US-T1153).
