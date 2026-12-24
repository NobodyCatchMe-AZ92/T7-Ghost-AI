# A custom non-playable fighter, part 1: fight flow, scenes, fighter object fields, moveset rows, properties, requirements, AI rows

What this covers: what the engine does to a fighter over a match (phases, round call, K.O., win pose), how to give
intro / win / lose scenes to a fighter that has none of the game's own, which round and match rules a mod can change,
and the fighter object, moveset rows, properties, requirements and CPU decision rows as the engine reads them. The
facts were found while making a large fighter with a moveset converted from an older game work in Tekken 7; it is
called "the machine" here.

Confidence words: "confirmed in game" = seen working in a fight; "live read" = read from the running game; "static
only" = read from the disassembly or the files, not exercised; "candidate" = unsure.

Contents:

- [1. Match and round phases](#1-match-and-round-phases)
- [2. Scenes: intro, win pose, lose pose](#2-scenes-intro-win-pose-lose-pose)
- [3. Round and match rules a mod can change](#3-round-and-match-rules-a-mod-can-change)
- [4. The fighter object](#4-the-fighter-object)
- [5. Moveset rows as the engine reads them](#5-moveset-rows-as-the-engine-reads-them)
- [6. Properties](#6-properties)
- [7. Requirements](#7-requirements)
- [8. CPU decision rows (AI rows)](#8-cpu-decision-rows-ai-rows)
- [9. Converting an older game's moveset: what does not carry over](#9-converting-an-older-games-moveset-what-does-not-carry-over)

## 1. Match and round phases

The battle block is at `0x34CD4E0` (returned by `0x248780()`). Basics of the block are in
02-fight-state-input-and-rounds.md; this section adds the phase machine.

### Battle block fields used here

| Offset | Type | Meaning | Confidence |
|---|---|---|---|
| `+0x8` | int | Round timer in FRAMES (5940 = 99 s). Counted down by the game; time-out at 0 | confirmed in game |
| `+0x10` | int | Frame counter of the current part (used by the phase-8 handler) | static + live read |
| `+0x14` | int | Battle phase as read by a mod | live read |
| `+0x18` | int | Phase value the game writes before calling the phase function (10 for a drama, 8 for the win pose). How `+0x14` and `+0x18` relate is not known | static only |
| `+0x20` / `+0x110` | int | Round win counters; each side's `+0x4C` = 1 won / -1 lost | static only |
| `+0x2A2` | byte | Set by the skip test `0x6EC7D0` | static only |

### Phase values

| Phase | Meaning | Notes |
|---|---|---|
| 1 | Intro part | Ends on the scene-done bit or Start |
| 3 | Round call of EVERY round (not only after the intro) | About 2.8 s; goes 3 -> 4 at "Fight!" |
| 4 | Fight | |
| 5 | K.O. part | Taken as 2980 ms long (timing built on it tested right; not measured directly) |
| 8 | Win pose | See 1.2 |
| 10 | Drama (story scenes) | Handler `0x6DF5C0` |
| 36, 38 | After the match | 8 -> 36 is what Start or a normal Treasure Battle match end does; both seen after 8 |
| 39 | Load | |

### Functions

| Address | What | Notes | Confidence |
|---|---|---|---|
| `0x6DD990` | Fight frame, every frame | Order: `0x724290` (fighter updates; set the hurt-area centres) -> `0x726090` (hurt-area sizes, both fighters, unconditional) -> ... -> hit tests (`0x6DB400` attacks, `0x6E3F10` projectiles / lines; both read fighter `+0xF10`) -> `0x786C50` (animation build) | static only |
| `0x6E25xx` | Phase jump table | Phase 1 = `0x6DF440` (`0x6DF200` named next to it, roles not separated); phase 8 = case `0x6E262A` -> `0x6E0A70` | static |
| `0x6E4490` | Phase function | Case range given as 3..19, although it is also seen called with 1 and 2. No case for 36 | static + confirmed in game |
| `0x6E9A40` | Round-end decision | When the K.O. part is over: `[battle + 0x18]` = 8, tail-calls `0x6DE6A0` once -> `0x6E4490(7 / 8)` | static only |
| `0x6E9C60` | Round-end flags | Section 3 | static; hooked in game |
| `0x6EB580` | Round wins | Section 3 | static; hooked in game |
| `0x6E0A70(f1, f2)` | Phase-8 (win pose) handler | 1.2 | static + live read |
| `0x6DF5C0` | Phase-10 (drama) handler | Two-part scene camera, section 2 | static |
| `0x756300(A, B, r8d, r9d)` | Round-start placement | Section 3 | static + recorded fights |

Because the animation build runs last in the frame, what the hit code takes from the bone buffer is the PREVIOUS
frame's build.

### 1.2 The win-pose part (phase 8) in detail

The handler `0x6E0A70` works off the part's frame counter `[battle + 0x10]`:

| Counter | What happens |
|---|---|
| first frame | The game picks and starts the winner's win-pose move. That move's start properties (voice 0x84CB, subtitle 0x8243, 0x84C2) run in the game's own tick, BEFORE a mod's per-frame code |
| 5 | `0x74EE20(2)` (not read) |
| 30 | `0x6E6750` = the YOU WIN moment: announcer `0x735CD0(0x11)`, HUD manager `[0x3441968]` vtable `+0x10` = show banner 7, `+0x50(1)` = result object `[0x34D68E8]` on |
| 180 | HUD manager vtable `+0x48(0)`, only when the drama id getter `0x6FCF40()` returns 5 or 8 (BS7Lose / MRXLose) |
| every frame | The exit tests below |

The part is left when ANY of the three exits is true, and then only if the busy byte `0x6FD9D0()` is 0:

| Exit | Test | Notes |
|---|---|---|
| 1 | Either fighter's `+0xC40` bit 0x1 (scene done) | Set by a mod it ends the part cleanly |
| 2 | `0x6FD700(obj)`, obj = pointer at view manager `+0x238` (view manager named as `0x34DC4F0`; the handler takes it from `0x6E37B0()`) -> `0x6E6270([obj + 0x168])`: float length `+0x160` > 0 and (length - a constant, 1 per the source comment) < time `+0x154` | = a camera animation that has played to its end. This is what cuts a normal win pose at a fixed time |
| 3 | `0x6EC7D0(f1, f2)` = the skip | Fighter `+0xE10` bit 0x10, P1 / P2 CPU rules, not before frame 10; sets `[battle + 0x2A2]`. (`0x6E7950` was first named for the Start skip, P1 `+0xE10` bit 0x10 when P2 is the CPU; the handler itself calls `0x6EC7D0`) |

On exit the handler calls HUD manager vtable `+0x20(7)`, `+0x20(8)`, `+0x20(9)` (hide), `+0x48`, `+0x50(0)`,
`+0x20(0x11)`.

Exit 2, measured (live read): Leo's win pose 2256 (`un_w01`, picked by a held button) has a camera animation 150
long and the part ended at 2531 / 2531 / 2532 ms, three times. 2257 (`un_w02`, the default) has a 190-long one and
the part ended 192 frames after the pose was (re)started.

Exits 2 and 3 were hooked to answer "no" in game without side effects (confirmed in game).

### Pitfalls

- Calling the phase function `0x6E4490` with 36 falls into a round call (log "8 -> 3"): an endless "final round" with
  the win-pose camera stuck and nobody taking damage. Phase 36 is set somewhere else; no immediate write of 0x24 was
  found.
- A per-round reset keyed on the 3 -> 4 change shows too late: the model keeps the last round's state through the
  whole round call. Do visual resets while the phase is 3.
- At a round's end the game forces a fighter back to its idle stance, and the win pose passes through it too. Whatever
  a stance move does "at round start" (for example clearing flags of its own) therefore also runs in the round-end idle
  and in the win pose. Keep what the MODEL shows apart from the moveset's own flags and reset it only at the real round
  start.

## 2. Scenes: intro, win pose, lose pose

How the game's own fighters get their scenes is in 09-custom-scenes-intros-win-poses.md. This section is about a
fighter whose moveset has no Tekken 7 scene data.

### What the engine does to every fighter

- The game forces move alias 0x8000 on a fighter at the intro, at each round start and at the win pose (confirmed in
  game). In a converted moveset alias 0x8000 may be the older game's router move, and scene moves that end in a stance
  looping on itself never hand over. Fix in the loaded copy: point every cancel of the router and the ends of the
  scene moves at alias 0x8001 (idle).
- Scene-done flag = fighter `+0xC40` bit 0x1. The intro part (phase 1) moves on when it is set, otherwise only Start
  ends it. For phase 8 it is exit 1 of three (1.2).
- Scene moves are drawn at the STAGE ORIGIN, not where the fighter stood. In the machine's intro, win pose and lose
  pose the root bone (slot 0) matrix has translation (~0, y, ~0) and rotation identity (win / lose) or 180 deg
  (intro), while the fight position fields still hold the fight position. Fitted from a pose capture: drawn at (-7, 8)
  facing 3.140 and (12, -23) facing 0.010, rms 27-50 mm (live read; confirmed in game through a camera anchored on
  it).
- The winner's win-pose move is picked and started by the game on phase 8's first frame.
- The YOU WIN moment always comes 30 frames (0.5 s) into the part (1.2).

### Giving a fighter its own scenes

1. Play the scene as a move of the fighter's moveset. Set move flags `+0x98` = 0x203, as every Tekken 7 intro / win
   pose move has. A converted scene move with 0x02000101 started its win pose with a drop from the air and ended with a
   dip through the floor; with 0x203 both were gone (confirmed in game).
2. End the part by setting `+0xC40` bit 0x1 during the scene move's LAST 3 FRAMES (tested: intro frame >= 136 of 139,
   win pose 247 of 250). The cut then lands on the last frame. Set 20 frames after the move had ended, the intro
   paused and the idle showed a jump before the cut.
3. To keep phase 8 open for a sequence of one's own: clear the bit on BOTH fighters every frame (the part ends on
   either fighter's bit) and set it when the sequence is over.
4. A K.O. animation of one's own that should end together with the cut to the next round: start it at (2980 ms - the
   animation's run time - 50 ms) after the K.O. (confirmed in game).
5. The scene camera has to come from the mod: a converted moveset's two camera banks are empty (section 4), and the
   drama handler's camera indexes (`+0xC48` / `+0xC4C`) stay -1 in a normal intro or win pose. See
   14-custom-fighter-camera-effects-sound-hud.md.

### Postponing the game's win pose (another scene first)

Confirmed in game:

1. In a hook on the property executor `0x717750`, hold the winner's properties 0x84C2, 0x84CB, 0x8243 and 0x829F
   (they run on phase 8's first frame, before a per-frame swap of the move could stop them; swapping the move
   afterwards does not undo the voice event, the subtitle or the camera animation).
2. Put the winner into idle (alias 0x8001 of its moveset) and remember the win-pose move the game picked.
3. Keep both scene-done bits clear. Answer "no" for exits 2 and 3.
4. Hold `[battle + 0x10]` at 20 (before the YOU WIN moment at 30).
5. At the handover start the remembered win-pose move again through the fighter's pending-move field `+0xDA0` (it runs
   its properties itself) and set `[battle + 0x10]` = 0. The game then makes its own YOU WIN moment 30 frames into the
   pose and ends the part by the pose's own camera animation.

Simpler variant: replacing the win-pose move with idle on the first frame gives no scene; starting the remembered move
later through `+0xDA0` plays the normal win pose, and its scene ends the part by itself.

### The drama handler's camera (phase 10)

`0x6DF5C0` plays each fighter's scene camera from the camera bank at fighter `+0x14A0`: index `+0xC48` (part 1), then
`+0xC4C` (part 2), then does `or [fighter + 0xC40], 1`. It is NOT what plays the camera of a normal intro or win pose.
What writes `+0xC48` / `+0xC4C` was not found. Which property starts the win-pose camera animation is open (see
15-custom-fighter-traps-tools-open-questions.md).

### Loading screens

Every fight that shows the VS loading screen (SW_UI_Makuai: VS, practice, arcade ...) opens the curtain movie
`Movies\Ui\Makuai_Start.usm` and waits for it. Ghost Battle and Treasure Battle use their own loading screen and never
open that file (live read). A missing file there means a hang while loading; see
15-custom-fighter-traps-tools-open-questions.md.

### Pitfalls

- Do not anchor a scene camera or effect on `+0x1610 / +0x1618` or on a facing re-read after frame 1: the scene is
  drawn at the stage origin, and from the fight start on those fields hold the fight position (the intro's facing read
  3.140 on frame 1 and 2.485 on frames 1-5 re-reads, while the drawn facing stayed 3.140).
- In phase 8 the facing fields `+0x1B8` / `+0x1BE` / `+0x1C0` / `+0xEE` / `+0x100` all read 0 while `+0x1C2` (the
  shown angle) still holds the fight's last value. For a phase-8 scene the anchor yaw is `+0x1B8` (the reset 0).

## 3. Round and match rules a mod can change

### Round timer

Battle block `+0x8`, in frames. Writing 5940 during each round call gives 99-second rounds; the game counts it down
and the time-out comes at 0 (confirmed in game). With the game's "infinite" round time option the game never counts
it.

Pitfall: the game's count also stops in pause, so "no decrement for 2 s" is not proof of the infinite option. A
counter of one's own must stand still while the UI state `0x379B16C` is not 2.

### How a round's end is decided

Two functions are called back to back, once per round end, from their only call sites `0x6DEB16` / `0x6DEB21`
(arguments = the two fighters). Both read each side's health through `0x732F00`.

| Address | What | Details | Confidence |
|---|---|---|---|
| `0x6E9C60` | Round-end flags, stored at `0x34DB82C` | Winner = the one still standing, else the one with more WHOLE health points. Also makes the stats / trophy calls (`0x791070`, `0x72BA10`) for Perfect / Great | static + one log |
| `0x6EB580` | Round wins | Battle block `+0x20` / `+0x110`, each side's `+0x4C` = 1 / -1; same winner rule; a vfunc `+0x38` notify; the round history entry is made from the flags word | static only |
| `0x732F00(fighter + 0x14E0)` | Health getter | The block has the side at `+0`. Result is 16.16 fixed point, > 0 = standing. Helper of the health requirements 135-141 | static; hooked in game |
| `0x732FA0` | Whole health points | (v + 0xFFFF) >> 16 | static only |
| `0x6FD760()` | "Round time is infinite" | False when `[0x34DF52C]` > 0 | static only |
| `0x2D3830` | `OnTimeUp` notify | Compares the health percents `+0x1508`. Not used | static only |
| `0x78B920` | Battle state code | Checks the clock `0x34CD4E8` (= battle block `+0x8`). Not used | static only |

Round-end flags word (`0x34DB82C`):

| Value | Meaning |
|---|---|
| 1 | Time-up (the two logged time-ups won on points had plain 1) |
| 0x20 | Equal points at the time-up (draw) |
| 0x26 | Double K.O. |
| 2 | A winner |
| + 8 | Perfect (winner's health percent `+0x1508` == 100) |
| + 0x10 | Great (that percent < 5) |

Time-up test inside `0x6E9C60` (static only): `0x6FD760()` false, battle block `+0x8` <= 0, both fighters standing.

### Changing who wins a round without writing health

1. Hook `0x6E9C60` and `0x6EB580`; while either runs, mark "the round end is being decided on this thread".
2. Hook `0x732F00`. At every other time / thread pass through. During those two calls report the favoured side's
   health as one whole point above the other's.

Confidence: tested only for time-ups that side also wins by the game's rule (flags 1, wins 0 -> 1 -> 2). The cases
the hooks really change (other side ahead, equal points, both down at the time-up) were NOT exercised in game.

A K.O. dealt by a spawned projectile is an ordinary K.O.: the round ends normally (confirmed in game).

### Round-start placement and start distance

`0x756300(fighter A, fighter B, r8d, r9d)` has one caller, `0x75D045`, in the switch at `0x75CEB8..` (other
placements: `0x755F50` / `0x75ECC0`). It asks the stage for its start point + facing (vtable `+0x58` of
`0x733190()`), puts A at start + facing-turned (-1000, 0) and B at (+1000, 0) (constants `0x278FF30` / `0x27808B4`)
and writes:

| Value | Fighter fields written |
|---|---|
| x | `+0xF4`, `+0x160`, `+0xE0` |
| z | `+0xFC`, `+0x168`, `+0xE8` |
| y = 0 | `+0xE4` |
| yaw (float) | `+0x1B8`, `+0x100` |
| yaw (int16) | `+0x1BE`, `+0xEE` |

It writes nothing else and calls nothing after them. It runs after the intros; the intro phase places the fighters
itself.

Fighters start every round exactly 2 m apart: in phase 3 the two base positions are at +-1000 (+-3 sideways) from the
start point and the game's distance `+0x74C` reads 2002 (live read).

Wider start distance: rewrite the same fields after the game's own call (`+0xE0 / +0xE8`, `+0xF4 / +0xFC`,
`+0x160 / +0x168` of both fighters, on their own line about the same middle; leave the facing alone). Roots 5150 and
4650 mm apart stayed put (at 4650 traced: exactly in place until "Fight!", 170 frames after the placement; confirmed
in game). Larger values do not hold; see 15-custom-fighter-traps-tools-open-questions.md.

## 4. The fighter object

Adds to the field table in 02-fight-state-input-and-rounds.md. Where a row corrects an older reading it says so.

### State and flags

| Offset | Type | Meaning | Confidence |
|---|---|---|---|
| `+0xDC` | int | Character id (posted with per-character sound events) | static only |
| `+0x14D8` | int | Side (0 / 1) | static only |
| `+0x264` | bits | State word. & 0x407 == 2 standing, == 1 crouching; bit 4 = lying on the floor (the game's names: requirement 126 "Opponent is downed", 128 "downed, not airborne"); bit 0x400 = set in a hit reaction. A JUMPING fighter still reads & 0x407 == 2 | live read + confirmed in game |
| `+0x754` | bits | Bit 0x40000 = airborne (sample words: 0x1040000 in the air, 0x9000000 on the ground). Bit 0x10000 is part of the attack-shout condition (`0x7933C0`). Bits 0x13 / 0x14 / 0x15 = foot contacts derived from the animation by `0x789AB0` / `0x7898D0` | live read (airborne); static only (rest) |
| `+0x474` | bits | Bits 2 / 4 = foot contacts (same code) | static only |
| `+0xC40` | bits | Bit 0x1 = scene done (section 2). Bit 0x10 is set by `0x740A70` | confirmed in game (0x1); static only (0x10) |
| `+0xE10` | bits | Bit 0x10 = the Start skip of an intro / win pose | static only |
| `+0x428` | int | == 0xC / 0xD selects the second hurt-size table | static only |
| `+0x49C` | bits | Bit 0x400000 raises two hurt spheres | static only |
| `+0x43D` | byte | "My hit was armoured" (requirement 50) | static only |
| `+0x324` | int | != 0 = the current attack has damage = "is attacking" (requirement 62 reads the opponent's) | confirmed in game |
| `+0x90C` | int | Phase counter of the moveset (requirement 329) | static only |
| `+0x908` | int | Read by requirement 253; never written for the machine | static only |
| `+0x92C` | int | CPU difficulty (requirement 348) | static only |
| `+0x380` | int | Read by requirements 352 / 314, written by property 0x80A6. Also listed as a body point (below); whether both mean the same field is not settled | static only |

### Health

| Offset | Type | Meaning | Confidence |
|---|---|---|---|
| `+0x14E0` | block | Health block passed to the getter `0x732F00`; side at `+0`; value is 16.16 fixed point | static; hooked in game |
| `+0x1508` | int | Health percent (100 = Perfect test, < 5 = Great test) | static only |
| `+0x7A8` / `+0x7AC` | int | Pending-damage override set by properties 0x806A / 0x806B, read by the hit-damage calculation `0x712210` | static only |

### Position and facing

| Offset | Type | Meaning | Confidence |
|---|---|---|---|
| `+0xE0 / +0xE4 / +0xE8` | float x3 | x / y / z of the fighter's BASE position (the root). Not a "root motion accumulator" and not a local offset | live read |
| `+0xF4 .. +0xFC` | float x3 | The position with the move's offset | live read |
| `+0x130` | 4x4 float | The fighter's matrix | live read |
| `+0x160 .. +0x168` | float x3 | Translation row of that matrix = the body point in the bone buffer's world, mm; y = pelvis height, NOT floor height. Start point of a projectile spawned with limb < 0. Copies at `+0x1070` / `+0x1130` / `+0x12F0` / `+0x1310` | static + live read |
| `+0x1B0` | float | Floor height. With x / z of `+0x160` / `+0x168` it is the "floor spot" the dust / quake properties use | static only |
| `+0x1610 / 14 / 18` | float x3 | A body point in world mm, in the SAME space as the camera views (the battle look-at sits between the two fighters' values). NOT the root | live read |
| `+0x74C` | float | (The entry for the opponent) HORIZONTAL distance between the two positions, mm; 2002 at every round start | live read |
| `+0x1B8` | float | Yaw, radians. 0 faces +z, -pi/2 faces -x; forward = (sin yaw, cos yaw) in x / z. Same axes as the hit test's space (against the body's own direction: median 4.0 deg off, p90 13.2, 95 samples) | live read |
| `+0x100` | float | Yaw copy (written with `+0x1B8` by the placement) | static |
| `+0x1BE`, `+0xEE`, `+0x1C0` | int16 | 16-bit yaw; angle = value x pi / 32768 | static + live read |
| `+0x1C2` | int16 | The SHOWN angle; keeps the fight's last value in phase 8 while the others are reset to 0 | live read |
| `+0x1390` | float x4 | Rotation passed with common effect requests | static only |
| `+0x380` / `+0x390` | point | Two "fighter-body points" = LEFT ankle (bone slot 19) / RIGHT ankle (slot 16) minus (0, 100, 0), set at `0x728E73` / `0x728EB0` | static + live read |
| `+0xF10` | records | The 14 hurt cylinders (see 13-custom-fighter-hits-bones-models.md) | static only |
| `+0x10D0` | records | The 8 body-push points (not studied) | static only |
| `+0xB04`, `+0x674`, `+0x678` | float | Three factors multiplied into the hurt sizes | static only |

### Move and animation

| Offset | Type | Meaning | Confidence |
|---|---|---|---|
| `+0x220` | ptr | Current move; used by the per-frame property walker and the hit / cancel code | static only |
| `+0xDA0` | ptr | Move to start (pending move); written with `+0xDB0` = 1 by the forced-move hand-off | confirmed in game |
| `+0x1528` | ptr | The moveset the fighter is playing from RIGHT NOW (the attacker's during a reaction, not always its own) | static; confirmed in game |
| `+0xDA8` | ptr | Pending reaction list | static only |
| `+0xDBC` | int | Chosen reaction | static only |
| `+0xDC8` | bits | Bit 2 = throws | static only |
| `+0x270` | int | Play speed, 4096 = 1.0 (property 0x81D6). Reset to 4096 by the game at every move start | confirmed in game |
| `+0x274` | int | "Speed is not 1.0" flag | static only |
| `+0x278` / `+0x27C` | int | Speed max / min clamp | static only |
| `+0x463` | byte | Attack segment count (2 when the move has hit points; set at `0x74E458`) | static + live read |
| `+0xE50` | records | Attack segment records of 0x30 (`+0x00` point B, `+0x10` point A) | static + live read |
| `+0x788` | byte | How many segments are active this frame (1 or 2; written at `0x78EE6F` in the active frames). The same dword is also known as the cancel window word (bit 0x1000000 = "can act"); both can hold, not reconciled | static + live read |

The move timer runs 1 .. animation length. A per-frame table of one's own must be indexed (timer - 1) % count; timer
% count shows frame 0 on the last frame and is one frame ahead everywhere else (confirmed in game).

A loaded moveset stays on the fighter between the rounds of a match; it is only replaced when a new match starts
(live read).

### Pointers and scene fields

| Offset | Type | Meaning | Confidence |
|---|---|---|---|
| `+0x20` | ptr | Object through which the voice function drives the face; also the target of property 0x84C2 | static only |
| `+0x28` / `+0x30` | ptr | Objects that properties 0x8430 / 0x8431 make the same request on | static only |
| `+0x14A0` | ptr | Moveset camera bank slot 8 (the "static camera" animations) | live read |
| `+0x14A8` | ptr | Moveset camera bank slot 9 (118-133 animations in live Tekken 7 movesets) | live read |
| `+0xC48` / `+0xC4C` | int | Scene camera indexes of part 1 / part 2 for the drama handler `0x6DF5C0`; -1 = none | static + live read |
| `+0x1548` | ptr | The other fighter as "the fighter looked at"; the look-at runs only when it is set. The reaction code takes the attacker's moveset through it | static only |
| `+0x1460` | slot | The fighter slot that `0x740A70` fills | static only |

Related, not in the fighter:

- Per-character info `0x759040(character id)`: `+0x58` = the character's hurt-size table, `+0x60` = a second one. The
  record is shared by every fighter of that character (static only).
- Voiceless character ids: the voice function `0x793620` skips character ids 0x4B and 0x2A. This is the game's own
  way of having a fighter without a voice (static only).

### Pitfalls

- "Standing" by `+0x264` does not mean "on the ground". Test airborne with `+0x754` bit 0x40000.
- `+0x1610` is not the root: an earlier "fighters stand 0.7 m apart at the round start" came from it. The root is
  `+0xE0 / +0xE8`.
- A converted moveset's two camera banks are EMPTY. Throw-camera rows pointing into the empty bank did not crash in
  testing, but the path may simply never have run (candidate: the game range-checks).
- A turn committed from outside must be written BEFORE that frame's bones are built: at the switch out of a turn move
  not yet committed, add the shown rotation to the facing in `+0x1BE` / `+0x1C0` / `+0xEE` / `+0x100` / `+0x1B8`, in
  a pre-build hook of that fighter. A commit one tick late shows a one-frame 180 deg flip whenever the turn move is
  left early through a link (confirmed in game).

## 5. Moveset rows as the engine reads them

The row layouts are in 11-movesets-armour-projectiles-models.md; these are the additions.

### Move row

| Offset | Meaning | Notes | Confidence |
|---|---|---|---|
| `+0x78` | Voice-clip list | Pointer into the voice clip table (4-byte entries, list ends with 0xFFFFFFFF). Entry = category << 24 \| cue; `0x20003E7` (category 2 = the character's own voice table) ends many attack moves' lists. 0 on intro / win-pose moves. Which code plays the list was NOT found | static only |
| `+0x80` | Extra property list | 12-byte entries (frame word, id, value), ended by zeros. Walked per frame by `0x7233B0` | static + hooks |
| `+0x88` | Start list | 16-byte entries ended by 881. Walked by `0x716F60` | static only |
| `+0x98` | Move flags | 0x203 on every Tekken 7 intro / win-pose move | confirmed in game |
| `+0xA0` / `+0xA4` | First / last active frame | `+0xA0` > 0 is the "this is an attack" test of the automatic attack shout (`0x7933C0`) | static only |

Frame word of an extra property entry:

| Frame word | Meaning |
|---|---|
| 0x4000 + N | From frame N on |
| 0x2000 + N | Up to frame N |
| 0x8000 + N | SKIPPED by the per-frame walker (start-of-move entries, run by the game's own move start) |
| anything else | Exactly frame N |

Cancel processing is `0x749560` (static only).

Switching a move's own hit off in a loaded moveset: write first / last active frame (`+0xA0` / `+0xA4`) = 0. The
move plays to its end, never hits, and its on-hit cancel (requirement 44) never fires, so the follow-up never plays
(confirmed in game).

### Hit condition and reaction rows

| Row | Size | Fields | Confidence |
|---|---|---|---|
| Hit condition entry | 0x18 | Damage dword at `+0x08`, reaction list pointer at `+0x10` | confirmed in game |
| Reaction entry | 0x70 | The hit directions' move ids as u16 at `+0x50..+0x62`; 7 pushback pointers, the 7th = the BLOCK pushback | confirmed in game |

- "Always this reaction": copy an entry and set all the move ids at `+0x50..+0x62` to one move.
- Moving a block stagger from one reaction row to another = copy three things: the block move id, the crouch block
  move id and the 7th pushback pointer.

### Moveset header and cancel rows

- A loaded moveset's header (MovesetInfo) has its projectile table at `+0x180` and the row count at `+0x188`; both can
  be rewritten to add rows (confirmed in game).
- Cancel command direction codes: a bare 0x40 = forward, 0x10 = back.
- Cancel options seen in the converted file: 0x41 = a CPU decision row (section 8); 0x101 = a "side-effect" row
  (conditions + properties, never taken as a cancel; section 9); 0x110 also exists. Test for 0x101 exactly: a bit test
  "no 0x40 and 0x100" catches the 0x110 rows too.

## 6. Properties

A property is an (id, value) pair run by the executor. Ids have bit 0x8000 set.

### The executor

`0x717750(fighter, property, arg3)` takes RAW property ids. A mod can call it directly (arg3 = 0) to run a property
on a fighter (confirmed in game for speed, shakes, dust, quake, sound).

| arg3 | Id range | Dispatch |
|---|---|---|
| 0 | `0x8428..0x84C2` | Dispatched from `0x718A82`: byte table `0x71FBE4` + table `0x71FB10` |
| 0 | `0x84C3..0x84CC` | Table `0x71FC80` |
| 0 | every other id | Table `0x71FCA8` indexed by id - 0x8001 (the 1234-case switch at `0x7198AC`) |
| non-zero | up to 0x8069 | Table `0x71FA20` (index id - 0x802E, code at `0x717959`): the "effect at a bone" family 0x802E-0x8069. Bone position by `0x732860`; mostly ends in the common effect request `0x73F840` with ids 6, 7, 0xA, 0xB, 0x12, 0x13 |

Static, confirmed by a live property log.

### Property ids

| Id | Case | What it does | Confidence |
|---|---|---|---|
| 0x8001 - 0x8004 | `0x7198D3..0x719924` | Camera shakes | confirmed in game |
| 0x800B | `0x7199D1` | Dust / quake family | confirmed in game |
| 0x800F | `0x719A3C` | Dust / quake family (the game uses value 0) | confirmed in game |
| 0x8049 | `0x718165` | Item effect | static only |
| 0x8069 | - | On every intro / win-pose move (frame word 0x8001, value 0). Effect not known | live read |
| 0x806A / 0x806B | - | Set the pending-damage override `+0x7A8` / `+0x7AC` | static only |
| 0x80A6 | - | Writes fighter `+0x380` | static only |
| 0x8196 | - | = 1 on intro moves. Effect not known | live read |
| 0x81D4 | - | As 0x81D5 + a camera / throw reset | static only |
| 0x81D5 | `0x71B16F` | "Force Move on Opponent" = `0x749EE0(fighter, opponent, move, 0)`: opponent `+0x1528` = the fighter's moveset, opponent `+0xDA0` = the move (lookup `0x758B40`), `+0xDB0` = 1 ... = the throw-style hand-off. Only forces the OPPONENT; there is no "force a move on myself" in it | confirmed in game |
| 0x81D6 | `0x71B331` | "Set Player Speed": writes `+0x270` (4096 = 1.0), clamped by `+0x278` / `+0x27C`. The game's own movesets use 1092-16384 | confirmed in game |
| 0x81E4 | - | "Break Floor" (NOT a sound property in Tekken 7) | static only |
| 0x8243 | `0x71C2CA` | Clear the subtitles + show the line NAMED LIKE THE MOVE | confirmed in game (held in a hook) |
| 0x8244 | `0x71C35A` | Clear the subtitles only | static only |
| 0x829F | `0x71C370` | Clear + subtitle by number | static only |
| 0x8357 | - | Sets an item effect up on the owner; value = id << 16 \| bone | static only |
| 0x8428 - 0x842C | - | Hand-pose ids. 0x8429 = case `0x718AF6` -> `0x740A70(fighter, 0, value >> 8, N or 0 when [battle block] < 2)`, which also sets `+0xC40` bit 0x10 and fills fighter slot `+0x1460`; called all through a fight with small values | static only |
| 0x8430 / 0x8431 | - | The `0x74ADD0` request (see 0x84C2) on the objects at fighter `+0x28` / `+0x30` | static only |
| 0x8438 / 0x8439 / 0x843A | - | No-ops in the switch at `0x7198AC` | static; no effect in game |
| 0x84C2 | `0x718D08` | `0x7235C0(fighter)`, then on the object at fighter `+0x20`: `[obj + 0x20]` = the value's low word, `[obj + 0x24]` = 0.0, `[obj + 0x28]` = 2, `0x749A50(obj)` (together = `0x74ADD0`), then byte `[obj + 0x2E]` = 1. Before the table jump 0x84C1 / 0x84C2 also set byte `[obj + 0x2D]`. What the request shows is unknown. It is NOT the scene camera, voice or subtitle | static + live read |
| 0x84C4 / 0x84C6 | `0x719777` (0x84C4) | Sound; value = category << 24 \| cue | confirmed in game |
| 0x84CB | `0x71983A` | "Voice by move name": calls `0x7402E0(fighter, the current move's NAME)` (return address `0x71987B`), which queues event 0x21. Every intro / win pose runs it on its first frame; this is where the win-pose voice comes from | confirmed in game (held in a hook) |
| 0x8050, 0x80B7, 0x8036 | - | Not Tekken 7 properties / no-ops in the main switch (section 9) | static only |

The subtitle properties are skipped by the game when `0x6FD670(2)` is true or for character id 0x4B.

### What a scene move carries

- Every Tekken 7 intro / win-pose move: 0x8069 (frame word 0x8001, value 0); intros also 0x8196 = 1; and 0x84C2 with
  value 0x4000 + N together with 0x84CB = 0 (seen: 0x4005 on a player's intro, 0x4009 on the win pose).
- More properties seen passing on the first frame of Leo's win pose, not identified: 0x8435, 0x842E / 0x842F, 0x82A3 /
  0x82A4.
- Skipping 0x84C2 stopped neither the voice (0x84CB) nor the subtitle (0x8243), and the game's win-pose camera
  animation still ran.

### Recipes

- Per-move slow motion / speed-up: run 0x81D6 through the executor at each move start (the game puts `+0x270` back to
  4096 at every move start by itself). 6144 = x1.5; x0.25 and x0.5 also worked.
- Make the opponent play a move out of your fighter's moveset (a reaction to something that is not a hit): 0x81D5.
- Reaction + damage without a hit: no property deals damage outside a hit, so the mod writes the health itself.

### Pitfalls

- Read the right case table. Two early readings ("0x8439 writes `+0xC48`", "0x808A does `mov [f+0xC48], value`") and
  a later one (subtitles = 0x8312 / 0x8313 / 0x836E; those are the default case `0x71857F`) came from applying the
  wrong table or ignoring a byte index table. `0x71FA20` is only the arg3 != 0 table. A tool that follows only the
  `0x7198AC` switch prints the default for 0x84C3..0x84CC.
- 0x84C2 was read twice as "`0x718AF6` -> `0x740A70`" and as the win-pose camera request. Both rest on the wrong case
  (that one is 0x8429). 0x84CB was first read as a no-op; it is the scene voice.

## 7. Requirements

A requirement is an (id, parameter) entry in a list attached to a cancel row or other row; all must hold.

### The evaluator

`0x6F5490` = bool(requirement entry rcx, fighter rdx, opponent r8); 6 callers.

- An id with bit 0x8000 (a property inside a requirement list) returns true at once, before the switch.
- Then `cmp r10d, 0x36B` + `ja 0x6F56E5`. The `ja` is at `0x6F55C2` (6 bytes; the 13 bytes from `0x6F55BB` are
  `41 81 FA 6B 03 00 00 0F 87 1D 01 00 00`). It sends every id above 875 to "false".
- The switch writes its answer to bl; all cases end at `0x6F56E7` (epilogue, returns bl).
- Registers in the body: id = r10d, fighter = rsi, opponent = r14, parameter = edi (r13w its low half), rbp =
  opponent + 0x230; rsp is 16-aligned.

### Private requirement ids (a mod's own conditions)

No game moveset holds an id above 875, so that one `ja` gives a private id range with no effect on other fighters,
modes or online play (confirmed in game; the mod uses 900-918).

1. Redirect the `ja` to a stub: change only the jump's rel32 (4 bytes at `0x6F55C4`, aligned, so one interlocked
   write). Do it only while the fight that needs it runs.
2. The stub passes rsi / r14 / r10d / edi to a C function for ids in the private range, puts the answer in bl and
   jumps to `0x6F56E7`. Other ids go on to `0x6F56E5`.
3. In the handler, test WHICH fighter is asking and answer false otherwise. While the opponent plays a move out of
   your fighter's file (its reactions, the K.O.), the evaluator runs that move's lists with the opponent as "fighter"
   (seen: 3 calls of a private id for the player's fighter at a K.O.).

Gating single rows without touching shared lists: point a cancel row at its own copy of its requirement list with one
extra private-id entry in front (the gate). Two rewrites of every entry can be kept side by side and switched live
(confirmed in game).

### Requirement ids read in the exe

| Id | Test | Confidence |
|---|---|---|
| 44 | Hit | used in game |
| 47 | On block | - |
| 50 | The fighter's own `+0x43D` ("my hit was armoured") | static only |
| 62 | Opponent `+0x324` != 0 (the opponent's current attack has damage = "opponent is attacking") | confirmed in game |
| 66 / 67 | Opponent `+0x264` & 0x407 == 2 / 1 (standing / crouching) | confirmed in game |
| 85 / 86 / 87 | Opponent at a side / behind | static only |
| 126 | Opponent `+0x264` bit 4 ("Opponent is downed"); the parameter is ignored | static only |
| 130 | "On Counter Hit" (name from TKMInterface) | confirmed in game |
| 135 - 141 | Health requirements (helper `0x732F00`). 138 = health >= parameter << 16, 139 = the < test; ABSOLUTE health points | static only |
| 196 | A float / geometry test (not read further) | static only |
| 225 | CPU (1) / player (0) | static only |
| 253 | Fighter `+0x908` >= parameter | static only |
| 314 | `+0x380` <= parameter | static only |
| 329 | `+0x90C` == (phase counter) | static only |
| 330 / 331 / 332 | Three flags | static only |
| 348 | `+0x92C` == (CPU difficulty) | static only |
| 352 | `+0x380` == parameter | static only |
| 543 | A chance of "1 in N" | static only |
| 607 | "Opponent is Airborne" (case `0x6F85C8`): opponent `+0x754` bit 0x40000 or `+0x264` bit 0x400 | confirmed in game |
| 35 / 36 | Distance, mm | static only |

## 8. CPU decision rows (AI rows)

A converted moveset can carry its original CPU logic as cancel rows with option 0x41, each holding the "is CPU"
requirement (225 with parameter 1 after conversion) plus conditions (distance, opponent state, chance, phase counter,
flags). The engine evaluates them like any cancel row, so a CPU-controlled fighter with such rows plays by itself once
the requirement numbers mean the right thing (section 9).

- Walking: the stance lists end with rows "command 0x40 (forward) -> walk move" and "0x10 (back) -> walk-back move";
  the walk moves loop while forward is held from frame 36 and go to a stop move on release. A CPU fighter walks when
  the mod holds facing-relative forward in windows of 10-30 frames. Holding it through attacks works too: the walk row
  fires at any decision point inside a window (confirmed in game).
- When it decides: a CPU driven by its own rows decides in the frame an attack ENDS, mostly not from a stance. In one
  fight 32 of 265 decisions came out of a stance move; it acts 1-4 frames after becoming free (median 1) (live read).
- So an input or flag that should steer the next decision must already be there while the attack still runs. A random
  roll made "when a stance starts" gave 1 walk in 265 decisions.
- A requirement that should flip every frame can be answered from a private handler, for example as (frame counter + a
  per-round value) mod N.

## 9. Converting an older game's moveset: what does not carry over

The cancel table's structure survives conversion exactly: for the machine, 2,513 cancel rows with 0 mismatches against
the original in row count, order, frame window, transition frame, option and target move. Only the requirement NUMBERS
differ, so a rewrite pass can pair converted rows with the original's by position.

### Requirement ids: older game -> Tekken 7

| Older id | Tests | Converter gives | Correct in Tekken 7? |
|---|---|---|---|
| 161 | CPU (1) / player (0) | 225 | Yes |
| 262 | A chance in PER MILLE (bigger = likelier) | 543 ("1 in N") | No: inverted, not equivalent |
| 175 | CPU difficulty == | 348 (`+0x92C ==`) | Yes |
| 121 / 120 | Own health < / >= value / 1000 of the bar | 139 / 138 | No: those compare absolute points (wrong scale) |
| 209 | Phase counter == | 329 (`+0x90C`) | Yes |
| 210 / 211 / 212 | Three flags | 330 / 331 / 332 | Yes |
| 54 / 55 | Opponent standing / crouching | 66 / 67 | Yes (identical test) |
| 74 / 75 / 76 | Opponent at a side / behind | 85 / 86 / 87 | Yes |
| 108 | Opponent state & 4 | 126 | Yes (the same bit) |
| 44 | Hit | 44 | Yes |
| 45 | COUNTER hit | 47 ("on block") | No: use 130 |
| 50 | Opponent is attacking | 50 | No: another test in Tekken 7; use 62 |
| 253 | A switch that flips every frame | 253 | No: reads `+0x908` in Tekken 7 |
| 196 | A loop counter <= | 196 | No: another test in Tekken 7 |
| 214 | - | 352 | - |
| 35 / 36 | Distance (mm) | 35 / 36 | Yes |

The corrected rules were confirmed in game.

### Properties and events

| Older-game item | Tekken 7 | Notes |
|---|---|---|
| 0x8001 - 0x8004, 0x800B, 0x800F (shake / dust / quake) | Same ids | Run from the mod at the event's frame (id + value, arg3 = 0) they played correctly. The game's own use in 4 moveset dumps: 0x8001 x48, 0x8002 x59, 0x8003 x327, 0x8004 x6, 0x800B x433, 0x800F x50 |
| 0x81E4 / 0x81E5 (sound, value = category << 24 \| cue) | 0x84C4 / 0x84C6, same value form | Translate the id, keep the value; the shared cues then played. Tekken 7's 0x81E4 is "Break Floor" |
| 0x80BA (speed) | 0x81D6 | Same thing; the converter maps it |
| 0x8050 ("damage N" at the start of a reaction move) | None | Not a Tekken 7 property (pre-switch case) |
| 0x80B7 ("give the opponent reaction N"), 0x8036 | No-ops | Use 0x81D5 for a forced reaction |

### Pitfalls

- Side-effect rows (cancel option 0x101) do nothing useful in Tekken 7. The older game ran the properties of such a
  row when its conditions held (speed changes, shock waves); in Tekken 7 the property entries just read as "true" in
  the evaluator. The effects must be re-made by the mod from the original event data. One part of this stays unclear;
  see 15-custom-fighter-traps-tools-open-questions.md.
- Alias 0x8000 is forced by the game at every scene and round start (section 2); make sure it does not land on the
  older game's router move.
- Scene moves need move flags 0x203 (section 2).
- Health-fraction conditions and per-mille chances convert to ids with a different scale or sense; rewrite them (a
  private requirement id is the simplest way, section 7).
