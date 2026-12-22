# The Developer Scene (US-T1186)

One asset alone in empty space, played on a loop: a hull turning, a laser firing at a target, a battleship blowing up. It
is for judging how something looks without having to find it in a running galaxy. SpaceGod.Studio's Assets tab opens it
for the asset being signed off.

## Opening it

| From | How |
|---|---|
| SpaceGod.Studio | Assets tab, **Launch in the game** |
| A command line | `SpaceGod.exe -DevScene=weapon-laser` (Esc then closes the game) |
| The running game | the Developer Scene tab of the developer menu, or the console: `sg.DevScene weapon-laser` |

`sg.DevScene list` prints every id; `sg.DevScene stop` leaves.

## Keys

| Key | Does |
|---|---|
| Left, Right | the asset before, the asset after |
| Space | freeze, and go on |
| Up, Down | faster, slower |
| R | play it again |
| Drag, wheel | look round it, move nearer or further |
| Backspace | the view it opened with |
| L | the list of assets |
| H | hide the caption |
| Esc | leave |

## What it does to the game

The scene is a corner of the real game, not a copy: real hulls from the real catalogue, the real battle code, effects and
light. It stages each asset far from any world, hides the map's lines and labels, and puts the player's view back when it
ends. Nothing is autosaved while it is open. Ships that are staged are gone when it closes.

## The catalogue

`Data/Assets/Assets.json` lists the assets; the package carries a copy. For each: `id`, `name`, `category`, `look` (what it
should look like, which the sign-off is judged against), `seconds` (how long one loop is), `shots` (when in the loop the
stills are taken) and `stage`:

| Field | Meaning |
|---|---|
| `kind` | `scene` (the default), `station`, `tour` (a stop of the showcase) or `console` (a command to run) |
| `subject`, `target` | the hull classes on stage, with `subjectFaction` and `targetFaction` |
| `gapKm` | how far apart they are; left out, a distance that suits their sizes |
| `frame` | what the view holds: `subject`, `target`, `both`, `round` (a missile in flight) or `gate` |
| `azimuth`, `elevation`, `distance`, `turn` | where the eye is, how much of the view the framed thing leaves, and how fast it turns |
| `cues` | what happens and when: `at` seconds, `do` (an effect, or `missile`, `round`, `mine`, `kill`, `shieldsDown`, `hurt`, `boost`, `cruise`, `ftl`...), and how big, how often, how long |

To add one, add its entry and open it with `sg.DevScene <id>`. The code is `Cpp/Source/SpaceGod/DevScene/`.

## Taking the stills

`sg.DevScene shots <folder> [ids...] [quit]` plays each asset (or the ones named) and writes `<id>-1.png`, `<id>-2.png`
and so on at the moments in `shots`. The stills the sign-off uses are in `Data/Assets/Shots/`, as JPEGs of the same names.
Taking an approved asset's stills again asks for its approval again if they changed.
