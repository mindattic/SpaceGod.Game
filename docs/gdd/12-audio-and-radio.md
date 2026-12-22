---
layer: design
status: living
---
# 12. Audio and radio

Music, effects, ambience, radio, voices, mixing and captions. Code paths are under `Cpp/Source/SpaceGod/Audio/`,
`Voice/` and `Cpp/Source/SpaceGodCore/Radio/` unless noted.

There are **no sound files**. Every sound and every music layer is synthesised in code at start-up, at 44.1 kHz
(`SynthSound.h`, US-T240). Audio is silent in scripted runs unless `-GameAudio`, and with `-muted`.

## 12.1 Mixing

**For the player.** Settings > Audio controls how loud each kind of sound is and where it goes. Status: built.

| Setting | Values |
|---|---|
| `audio.masterVolume` and Music, Effects, Interface, Ambience, Voice volumes | one bus each under Master |
| `audio.dynamicRange` | Full / Night |
| `audio.soundWhilePaused` | Play / Duck (0.3) / Mute (the interface bus is never ducked) |
| `audio.muteInBackground` | on by default |
| `audio.outputDevice` | device list |
| `audio.speakerMode` | Auto / Headphones / Stereo / Mono / 5.1 / 7.1 |
| `audio.spatialSound` | Off / Binaural / Windows |
| `audio.quality` | Low / Medium / High |

## 12.2 Music

**For the player.** A score that follows what is happening (US-T243). Status: built.

| State | When |
|---|---|
| Menu | the main menu and while loading |
| Exploration | in a system with nothing pressing; fuller arpeggio at the helm than in the god view |
| Void | between the stars on FTL or deep in the hyperspace toll: a low drone, shimmer and wind as dread rises, a heartbeat at its worst |
| Combat | the player's (or followed) hull in an unfinished battle: ostinato and drums, brass louder with more enemies |
| Silent | audio off or not yet built |

Layers crossfade (fast into a fight, slow out). A victory or defeat sting plays over the ducked score. Music is local to
each co-op peer and never changes the simulation.

## 12.3 Sound effects

All built.

| Group (file) | Sounds |
|---|---|
| Combat (`CombatSounds`, US-T241) | autocannon, vulcan, railgun, laser, point defence, phaser, plasma, tachyon lance, homing missile, rocket, hive, torpedo, flak, EMP, mine laid, shield hit, hull hit, round shot down, section lost, mine or EMP burst, hull explosion; voice caps, distance falloff, far sounds low-passed; played reversed under a hold rewind (US-T427) |
| Flight (`FlightSounds`, US-T242) | engine loop by role and mass, afterburner and ignition, drift murmur, RCS puffs, flip, launch catapult, cruise spool / engage / drop / cancel, lane entry and exit, gate crossing, FTL spool / jump / arrival and loops, passing engines, hull thud (at most every 0.12 s) |
| Alerts (Interface bus) | missile lock, inbound, shields collapse, hull critical, propellant low and dry, self-destruct, Bio Mass contact |
| Interface (`InterfaceSounds`, US-T244) | button hover and press, panel open and close, toast, news, incoming hail, comms line, contract taken / completed / failed, credits, save done, hit cues (Shield, Hull, WeakPoint, Kill, Disabled), pip change, focus sweep |

## 12.4 Ambience

**For the player.** A bed of sound for where they are (US-T448). Status: built. Full table and picking rules in
[Ambience.md](../Ambience.md).

Beds: Void, Star, Planet, Nebula, Port, Belt, Between, Deep, Hull, Suit. Each is a seamless 8 s loop, mixed four times a
second from the listener's place (`AmbientMix.h`, tunables `Ambient::Tune`). Inside a hull, space sounds drop to 40%
(cockpit 55%, suit 70%). Tour: `sg.Ambience tour [quit]`.

## 12.5 Radio

**For the player.** The system is full of traffic that arrives at light speed; they can tune in (US-T677). Status:
built, except docking traffic. Design and costs: [COMMS_RADIO.md](../COMMS_RADIO.md).

- Messages travel at light speed from where they were sent (`RadioLog`: cap 8192, 15 min buckets, 64 pops a frame,
  0.25 ms budget). Ambient chatter pauses above 1000x warp.
- **Channels** (`RadioChannels.h`): Guard (121.5 MHz), Civil, Relay, Traffic, Fleet, Pirate.
- **Tuner** (Shift+C): dial, activity, tune, monitor or mute each channel, presets 1 to 8, scan.
- **Situations** (8 lines each): Idle, DockingRequest, Clearance, Departure, PatrolCheckIn, ContactReport, TradeQuote,
  ConvoyCall, Distress, BattleCallout, BattleOver, PirateTaunt, BountyNotice, RelayBulletin.
- The world raises no arrival or departure at a settlement, so docking and undocking traffic never plays
  (`ChatterEvents.h`, TODO US-T577).
- Settings: `radio.chatterDensity`, `radio.minPriority`, `radio.subtitles`, `radio.effect`, `radio.squelch`.
  Console `sg.Radio`; stats `stat SpaceGodRadio`.

## 12.6 Voices and TTS

**For the player.** Comms and radio lines are spoken. Status: built.

- Engine order: **Piper**, else Windows **SAPI** (`Voice/TtsService.cpp`). Synthesis runs on a background thread; queue
  16; cache 32 MB in memory and 256 MB on disk (`Saved/VoiceCache`).
- Piper is found through `SPACEGOD_PIPER_DIR`, the package's `Piper/`, or `Vendor/Piper` in the editor.
  `tools/fetch-piper.ps1` fetches Piper 2023.11.14-2 (MIT) and `en_US-libritts_r-medium` (CC BY 4.0, 904 speakers).
- **Casting** gives each faction a slice of speakers and the player's own people the top ones.
- **Radio effect:** 300 to 3400 Hz band-pass, soft clip, static at -30 dB, 40 ms squelch.
- **Arbiter:** comms first; urgent lines cut in; quiet above warp 10; `comms.maxVoices` 1 to 3.
- **Optional rewording** (US-T139): with the player's own key (`SPACEGOD_LLM_KEY` or `api-key.txt`, plus
  `SPACEGOD_LLM_MODEL`, `SPACEGOD_LLM_URL`, persona), distress calls can be reworded by an LLM. `sg.Voice on|off|clear`
  (`Voice/GameVoice.cpp`). Off without a key. It changes wording only; no story is generated.

## 12.7 Captions

**For the player.** Text for what is said and for alerts (US-T636, US-T637). Status: built, off by default.

`access.captions` Off / Comms / Comms and sounds. Comms captions last 2.5 to 8 s, sound captions 2.5 s; at most 4 are
kept (`Captions.h`). Size and background are settings. Radio lines are not captions: they show through
`radio.subtitles`.

## Gaps

| Gap | What it should do | Where | Size |
|---|---|---|---|
| Docking and undocking radio traffic | Raise arrival and departure events at settlements and play DockingRequest, Clearance, Departure | `SpaceGodCore/Radio/ChatterEvents.h`, Fleet events | M |
| No sound for mech, repair robot or possession | Mech footsteps and jump jets, repair torch, the possession energy crossing | `Audio/FlightSounds.cpp` (or new `SeatSounds`), from `Views/MechView`, `EvaWorkerView`, `PossessionFx` | M |
| Stale Piper log message | Say "falling back to Windows SAPI" instead of "it stays silent" | `Voice/PiperTts.cpp:60` | S |
