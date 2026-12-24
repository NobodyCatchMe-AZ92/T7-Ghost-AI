# A custom non-playable fighter, part 2: hits, damage, projectiles, hurt and hit areas, reactions, armour; bones and models

What this covers: how Tekken 7 decides a hit (hit points, hurt areas), how damage and reactions follow, how
projectiles are spawned, moved and made to hit, and how a fighter's pose travels from the fight simulation's
bone-matrix buffer to Unreal's skeletal mesh. It was worked out while putting a large converted fighter with a
non-human body (called "the machine" here) on a vanilla host character (Jack-7). Everything is a mechanism any DLL
or pak mod can reuse. Armour itself is not covered by new facts here: see 11-movesets-armour-projectiles-models.md.

Contents
- [1. How a hit is decided](#1-how-a-hit-is-decided)
- [2. Hurt areas: 14 cylinders per fighter](#2-hurt-areas-14-cylinders-per-fighter)
- [3. Hit points and attack segments](#3-hit-points-and-attack-segments)
- [4. Damage and reactions](#4-damage-and-reactions)
- [5. Projectiles](#5-projectiles)
- [6. Pitfalls: hits and projectiles](#6-pitfalls-hits-and-projectiles)
- [7. The bone-matrix buffer](#7-the-bone-matrix-buffer)
- [8. The pose code, frame by frame](#8-the-pose-code-frame-by-frame)
- [9. How Unreal gets the pose](#9-how-unreal-gets-the-pose)
- [10. Driving a model whose skeleton differs from the fighters'](#10-driving-a-model-whose-skeleton-differs-from-the-fighters)
- [11. Hiding and showing parts](#11-hiding-and-showing-parts)
- [12. Unreal objects, components and names without an SDK](#12-unreal-objects-components-and-names-without-an-sdk)
- [13. Building the model pak](#13-building-the-model-pak)
- [14. Pitfalls: bones and models](#14-pitfalls-bones-and-models)

Fighter fields used here (`+0x1528`, `+0xE50`, `+0xEE` ...) are offsets in the fighter object; "motion" is the
fighter's motion part (`0x758890(fighter)`). Frame order and the `+0xE50` records are described in
12-custom-fighter-fight-flow-and-fields.md.

---

## 1. How a hit is decided

All of this section is static only (read from the disassembly) unless marked.

| Address | What | Notes |
|---|---|---|
| `0x6DA680(attacker, victim)` | Body attack test | Calls `0x6DB400`: each active segment of the attacker (count: attacker `+0x788`) against the victim's 14 hurt cylinders |
| `0x6DB050` | Segment against one cylinder | Compares \|dx\| and \|dz\| with the radius and \|dy\| with the half-height, then tests finer |
| `0x70F750` (rcx = defender) | Defender's per-frame update | Gathers collision records (via `0x712210` ...) and takes the hit condition for each |
| `0x74A160(attacker, defender, attacker + 0x220)` | Hit condition evaluator, normal move | |
| `0x74A250(attacker, defender, list)` | Hit condition evaluator, projectile | list = the projectile row's `+0x60` |
| `0x6DAD10` (defender) | Runs one frame later | Points `+0x1528` at the ATTACKER's moveset (`+0x1520` / `+0x1538` of `+0x1548`), so the reaction comes from the attacker's file |
| `0x74F430` | Picks the reaction move | From the reaction list's ids at `+0x50..` (standing / crouch / counter / left / right / back / block / downed / wall), chosen by `+0x754`, `+0x264`, `+0x47C`; result -> `+0xDBC`, then played |

Collision record: a flag in `+0x64` marks a projectile record (the notes disagree whether it is bit 4 or bit 2 -
probably the same mask); `+0x10` = the projectile object -> its row (`+0x28` / `+0x58`) -> row `+0x60` = hit
condition list. The chosen hit condition entry's `+0x10` = the reaction list -> defender `+0xDA8` (throws: `+0xDC8`
bit 2 plus their own list).

Facts that follow:
- The attack segments have NO radius. A hit needs the segment LINE to pass through a hurt cylinder. A live probe of
  segment-to-cylinder clearance read <= 0 (down to -380 / -360 mm) on the frames that hit.
- Damage, block, counter hit, K.O. and wall reactions all happen inside this pipeline. Registering a hit by calling
  into it would need a fake collision record inside a whole-fighter update: fragile, not done. Use a projectile
  instead (section 5, "a hit at any point").
- A move with hit level 0 and no hit points deals no body hit at all (useful for a move whose only damage is the
  projectile it spawns).

## 2. Hurt areas: 14 cylinders per fighter

Location: fighter `+0xF10`, 14 records of 0x20 bytes (static + live read).

| Offset | Field |
|---|---|
| `+0x00` | Centre (x, y, z, w), stage space = the bone buffer's world frame, mm |
| `+0x10` | Half-height (float) |
| `+0x14` | Radius squared |
| `+0x18` | Radius |

**Which bone each cylinder follows**: int32 table at `0x28BD160` = {19, 16, 13, 9, 18, 15, 12, 8, 4, 11, 7, 0, 17,
14} (body slot numbers, section 7):

| Area | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Slot | 19 | 16 | 13 | 9 | 18 | 15 | 12 | 8 | 4 | 11 | 7 | 0 | 17 | 14 |
| Part | L ankle | R ankle | L hand | R hand | L knee | R knee | L elbow | R elbow | neck | L shoulder | R shoulder | waist | L thigh | R thigh |

**Centres** are set in the fighter update `0x7278C0` (loop at `0x7294C4`): centre = the world position (slot
`+0x70`) of that bone's slot in the fighter's own bone buffer (`[motion + 0x848]`, fetched with `0x255B90` on motion
`+0x820`). Extras: area 8 (neck) y + 120, area 11 (waist) y + 60 (plus a turn for character 0x43); "areas 9 / 13"
are raised when fighter `+0x49C` & 0x400000. Static only. Consequence: bones a mod writes into the buffer move the
hurt areas, one frame later. Rewritten bone lengths did not break hit detection (confirmed in game).

**Sizes** are set every fight frame by `0x726780(fighter)`: 14 x {half-height, radius} floats from the per-character
table (`0x759040(char id) + 0x58`; `+0x60` when fighter `+0x428` is 0xC / 0xD), multiplied by fighter `+0xB04` x
`+0x674` x `+0x678`. Static only.

**Live values** (mm; half-height = radius everywhere): a normal fighter = 220 / 132 / 390 / 110 / 275 / 330 / 220 /
440 (which area each value belongs to was not recorded); Jack-7 = ankles 275, hands 275, knees 390, elbows 220, neck
297, shoulders 330, waist 440, thighs 440.

**Recipe: per-fighter hurt areas for a non-standard body** (confirmed in game)
1. Hook `0x726780`. Let the original run.
2. For the one fighter concerned, rewrite its `+0xF10` records: sizes, and centres if a part sits elsewhere. The hit
   tests read the records later in the same frame.
3. Compute moved centres from bone-buffer worlds (for example a slot's world x a fixed offset).

New sizes for all 14 areas and three centres moved onto other bones were accepted by the game. Why it is needed: a
hurt area follows its SLOT, whatever the model shows there. On the machine, whose neck and hand slots carry other
parts and whose body is raised above slot 0, the stock centres were 693-1973 mm away from the parts they should
cover; taking the waist from Spine1's world, the neck from Spine2's world x an offset and the wrists from the
elbow's world x a forearm offset brought them to 93-468 mm.

## 3. Hit points and attack segments

- Move `+0x9C` = 4 hit point ids = 2 SEGMENTS (byte 0 - byte 1, byte 2 - byte 3). Static.
- In the fighter update (chunk `0x7279A6`, loop `0x729420`) each point = `0x73A730(id)` + `0x72BB50` (a per-id
  nudge, ids 4..19 only) -> the fighter's `+0xE50` segment records.
- **Point id resolver `0x73A730`** (switch 0..0x96):

| Id | Resolves to |
|---|---|
| plain id | That BONE SLOT's world position (`0x255B90`, slot `+0x70`). A point id is a body slot number |
| 0x09 / 0x0D | The right / left hand slot, or a held item |
| 0x36 / 0x37 | The two fighter-body points = left / right ankle lowered 10 cm |

**Converted movesets keep the old game's meaning of the special ids.** In the machine's source data 0x36 / 0x37
meant two of its own limbs; Tekken 7 reads the same bytes as its ankle points, which on that skeleton lie under the
body - the moves played and never hit. Fix (confirmed in game): in the loaded moveset copy rewrite the bytes to the
plain slot ids of the bones that carry those parts (there 0x36 -> 0x15 = slot 21, 0x37 -> 0x14 = slot 20). Plain ids
above 19 get no nudge.

**Extra reach without touching the moveset** (confirmed in game): hook `0x6DA680` (13 prologue bytes) and move a
segment's end in the attacker's `+0xE50` records before the game's test runs. Mark each segment so a second call in
the same frame does not move it again. 1000 mm further along the facing (forward from the yaw at `+0x1B8`) worked:
one long-range move was then inside a hurt area on 18 of 47 active frames, another on 21 of 48.

## 4. Damage and reactions

- **The game scales follow-up hits by itself** (confirmed in game): stored damages 12 / 6 / 5 / 5 / 4 / 1 on hits a
  few frames apart were dealt as 12 / 4 / 2 / 2 / 1 / 1; a constant 14 came out as 14 / 9 / 7 / 5 / 4; a constant 15
  as 15 / 10 / 7 / 5 / 0.
- **Exact damage**: decide it when the hit REGISTERS - take the health at the end of the last tick minus the wanted
  amount and write it over the game's result. Leave a K.O. the game already gave alone.
- **Scaling a whole moveset's damage** (confirmed in game): multiply the damage of every hit condition of the loaded
  moveset copy (rounded). This scales the moves and every projectile row that uses a move's hit list at once;
  projectile rows with hit lists of their own need their own numbers.
- **Reactions come from the attacker's moveset** (section 1), so a converted file's own reaction lists are used when
  it hits, also for its projectiles.
- **A forced move plus a health write is not a hit** (confirmed in game): an effect built from property 0x81D5 and a
  direct health write has no blocking, no counter hit and no pushback. Fine for a shock wave that only a jump
  avoids; not a general way to hit.
- **Hit levels seen**: 0x217 = blockable; 0x707 = unblockable, also hits a crouching fighter; 0x806 = unblockable
  whose stance bits (level & 7) are 6 = standing / airborne. The game's own files (Gigas / Josie) use 0x806 for the
  item handguns (`Co_IHandGun_Fire..`, `Co_IRevolver`). That a crouch ducks 0x806 was not proven on the level value
  alone (the test mod also skipped the shot while the defender crouched: `+0x264` & 0x407 == 1).

## 5. Projectiles

This adds to and corrects the projectile notes in 11-movesets-armour-projectiles-models.md.

### Projectile rows (in the moveset)

Table at `[fighter + 0x1528] + 0x180`, count at `+0x188`, 0xA8 bytes a row. `+0x1528` is the moveset the fighter is
PLAYING FROM, so a fighter inside someone else's move spawns from that file.

| Row offset | Field | Notes |
|---|---|---|
| `+0x00` | Effect id | The ITEM-effect namespace, not a common effect. The item must be set up on the owner first (property 0x8357, value = id << 16 \| bone). A row copied from Gigas's shuriken (0x1F) on a fighter without that item hits normally and draws nothing |
| `+0x1C` | FORWARD speed | Signed integer, mm a frame (correction: not the up speed) |
| `+0x20` | UP speed | Signed integer, mm a frame; negative = a drop |
| `+0x24` | Number of hits | Correction: not an "enabled" flag |
| `+0x28` | Lifetime | Read at spawn |
| `+0x38` | 0x217 in the shuriken row | Behaves as the hit level: 0x217 blockable, 0x707 unblockable |
| `+0x60` | Hit condition list | |
| `+0x68` | Cancel list | |

Reference row: Gigas's row 1 (the shuriken): effect 0x1F, `+0x1C` = 160, `+0x24` = 1, `+0x28` = 40, `+0x38` = 0x217.
Speeds confirmed in game with 225 ahead / -3 up, and 0 / -148.

### Projectile slots (in the fighter)

24 slots of 0x90 bytes at fighter `+0x28F0`. Slot finder `0x7585F0`: a slot is busy while `+0x34` > 0 or `+0x50` is
set; none free = no spawn. Init `0x75D880`. Tick `0x75FC60`.

| Slot offset | Field |
|---|---|
| `+0x00` | Position (set from owner `+0x160..+0x168` at init) |
| `+0x10` | Velocity |
| `+0x28`, `+0x58` | The row |
| `+0x30` | Hits left (from row `+0x24`) |
| `+0x34` | Lifetime (float, counts down) |
| `+0x50` | "New" flag (not "in use"); cleared by the first update |
| `+0x60` | Owner |
| `+0x68` | Facing |
| `+0x6C` | Limb |
| `+0x70` / `+0x74` / `+0x78` | The spawn offsets |

The FIRST update clears `+0x50` and calls the start routine `0x757760`; after that position += velocity x dt each
frame.

**Start point and velocity (`0x757760`)**: base = the limb's bone position (the bone slot's world translation
`+0x70`, read by `0x255B90`) or, for limb < 0, the slot's `+0x00` (the owner's body point); plus the forward / up /
side offsets (floats) turned by the owner's facing; velocity = the facing turn of (0, row `+0x20`, row `+0x1C`) per
frame. So projectile points live in the bone buffer's world, in mm.

**Facing** = the int16 at fighter `+0xEE` x 9.58738e-5 (2 pi / 65536; the `0x75D880` path without the `+0x100`
flag). The routine builds the rows (cos, 0, -sin) / (0, 1, 0) / (sin, 0, cos) with sinf / cosf (imports at
`0x25BCC7E` / `0x25BCC78`): forward = (sin, 0, cos), "right" = (cos, 0, -sin). The side offset runs OPPOSITE to that
right (sign -1 for a point on the fighter's right). Confirmed in game.

### Spawn properties

| Property | What |
|---|---|
| 0x820B | Spawn row N (case `0x71BC39`) |
| 0x820C | Spawn limb (also resets the offsets); -1 = from the body point |
| 0x820D / 0x820E / 0x820F | Forward / up / side offset; globals read by the next 0x820B |

### Recipe: give any loaded moveset its own projectile rows (confirmed in game)

A converted file may have 0 projectile rows.
1. Allocate a table of 0xA8-byte rows. Point MovesetInfo `+0x180` at it and set `+0x188` to the count.
2. Fill each row from a game row (the shuriken row above).
3. Set `+0x60` to one of the file's own hit condition lists.
4. Set `+0x68` to a cancel list of one end entry (command 0x8000, requirement row 0, extra data row 0, option 0x50 -
   as the game's rows have).

### Recipe: spawn from outside the moveset (confirmed in game)

1. Check that `+0x1528` is the fighter's own set and that the row number < count.
2. Run 0x820C, 0x820D, 0x820E, 0x820F, then 0x820B through the property executor (test values: limb 0, forward 1000,
   up 300 = Gigas's shuriken values).

Result: it flies, deals the hit list's damage with the file's reactions, is blockable at 0x217 and unblockable at
0x707, a sidestep avoids it, several fly at once (slots 0-4 seen in use).

### Steering a projectile (confirmed in game)

Position `+0x00` and velocity `+0x10` take a mod's values from the first frame on which `+0x50` is clear. Before
that the slot holds the owner's body point and speed 0, and the first update works the start out again. The hit is
then where the mod put it; a model piece can ride the slot's position. Watch a shot by its row (`+0x28`), lifetime
(`+0x34` > 0) and hits left (`+0x30` > 0); hits left going to 0 = it hit.

### A hit at any point the mod chooses: the "still" projectile (confirmed in game)

A row with both speeds 0 and lifetime 6, spawned and then placed on one of the defender's bones at its first update.
This turns any shape test of the mod's own (a swept beam, a falling point) into a real game hit with damage,
reaction, block rules and K.O. A pool of 4 such shots served two beams that can hit 2 frames apart.

A workable shape test for a beam: each frame sweep the beam segment (muzzle -> far end) from its last position in 4
steps; point-to-segment distance to each of the defender's 22 body slots (bone buffer world); hit under 250 mm;
re-arm when the beam is more than 400 mm clear; no sweep across a jump of the move's frame. In play it hit only when
the beam pointed at the defender, and a sidestep avoided it.

### Drawing

The row's effect draws only with its item set up (table above). A model piece riding the slot position, or stretched
between two bones (section 10), is the alternative. Glow materials: section 13.

## 6. Pitfalls: hits and projectiles

- **Patching the hurt-area size table changes both sides.** The table belongs to the character, not the fighter; a
  mirror match gets the new sizes too. Rewrite `+0xF10` per fighter in a `0x726780` hook instead.
- **`0x726780` runs for BOTH fighters every frame.** "Once per fight" state in such a hook must not be reset by the
  other fighter's call.
- **A shot's hit taken for a body hit.** Run the "did my shot hit" check before the attacker's own hit check each
  tick.
- **Projectile draws nothing.** Row `+0x00` is an item effect; without the item on the owner the shot is invisible
  but still hits.
- **Two builds of one game frame give different bone positions.** A point carried by Spine2 differed by 260 mm
  (once 713 mm) between builds of the same frame (reason not looked into). A hit test that must agree with the
  picture should use the LAST build before Unreal reads, not whichever build came last before the mod's tick.
- **The stage floor is not y = 0 in the bone buffer's world.** The defender's lowest bone sat between -91 and +53 mm
  over several sessions on one stage; other stages and floor levels differ by metres (section 10, scaling). The
  attacker's own toes are no floor reference on a non-human body. A flat mesh placed at y = 0 clipped into the
  floor; +50 mm was accepted there. Use fighter `+0x1B0` (floor height) where a floor is needed.
- **Special hit point ids of a converted moveset** point at the wrong body part (section 3).
- **Writing only speed / position before the first update is lost**: the first update recomputes the start.

---

## 7. The bone-matrix buffer

The fighter's own buffer = the pointer at motion `+0x848` (= motion `+0x820`, `+0x28`). Slot pointer:
`0x255B90(motion + 0x820, slot)` = `[+0x28] + slot * 0xA0`. Built each frame by the builder
`0x76BFA0(motion, matrices, pose)`; its pose input = motion `+0x10` (23 quaternions x 16 bytes).

**Slot layout (0xA0 bytes)**

| Offset | Field |
|---|---|
| `+0x00` | LOCAL 4x4 (relative to the parent slot) |
| `+0x40` | WORLD 4x4; translation at `+0x70` |

Rows = axes, row 3 = position; millimetres, y up, right-handed. world = local x parent's world exactly, for every
slot in every captured frame. World matrices are STAGE coordinates, not fighter-relative. In a fight the root slot's
rotation rows read as constant: the fighter's facing is not in the root slot, take it from `+0xEE`. In a scene
(intro, win / lose pose) the root slot holds where and how the fighter is DRAWN: translation x / z at `+0x70` /
`+0x78`, forward row in floats 24 / 26; atan2 of the forward row gave 3.140 (intro) and 0 (win / lose pose).

**Slot ranges**

| Slots | What |
|---|---|
| 0-21 | Body |
| 22-40 | RIGHT hand (block 0) |
| 41-59 | LEFT hand (block 1) |
| 60-101 | Face |
| 102 and up | `*__offset`, `ATH_*`, `HLP_*`, `SWG_*` bones. Numbers DIFFER between characters (Master Raven's sword adds four `ATH_kata*`): look bones up by name / parent |

**Body slots** (parent in brackets): 0 BASE / root, 1 Spine1 (0), 2 Spine2 (1), 3 Hip (0), 4 Neck (2), 5 Head (4),
6 R_Shoulder (2), 7 R_Arm (6), 8 R_ForeArm (7), 9 R_Hand (8), 10 L_Shoulder (2), 11 L_Arm (10), 12 L_ForeArm (11),
13 L_Hand (12), 14 R_UpLeg (3), 15 R_Leg (14), 16 R_Foot (15), 17 L_UpLeg (3), 18 L_Leg (17), 19 L_Foot (18),
20 R_Toe (16), 21 L_Toe (19).

**Hand block** (19 slots, parent = body slot 9 / 13): FingerBase, Thumb1-3, Index1-3, Middle, Middle1-3, Ring,
Ring1-3, Pinky, Pinky1-3 (palm chain FingerBase > Middle > Ring > Pinky). Index3 of a hand = 22 + 19 x block + 6
(28 right, 47 left).

**Animation channel -> slot** table at `0x28C8F50`: channel 3 -> slot 0, 4 -> 1, 5 -> 3, 7 -> 4, 8 -> 5, 9-22 ->
6-19; slot 2 is Spine2. An animation's extra channels (23 and up) reach nothing.

**The skeleton description with bone NAMES is in memory** (live read): `[[motion + 0x3D8]]` = a block " NBV": bone
count at `+0x08` (Master Raven: 183), records of 0x4C bytes from `+0x1C`: name (0x40), an int, parent (`+0x44`),
hash (`+0x48`). Record number = slot number in the buffer.

**Where bone lengths come from**: NOT from the worn costume mesh. The matrices are common base lengths (cm: Spine2
13, Neck 28, Head 13.3, arm 19.6 / 28.1 / 21.6, legs 44 / 42) x the CHARACTER's scales (Jack-7: BODY_SCALE 1.05,
Spine1 1.4, Head 0.87, hands 1.33), whatever mesh is worn. Jack-7's captured local translations: Spine2 191.1 = 130
x 1.05 x 1.4, ForeArm 413.7 = 281.4 x 1.47, Leg 462 = 440 x 1.05 (mm). A mesh with other proportions is drawn packed
around the host's joints. Positions in the buffer carry the body scales; the axes do not.

## 8. The pose code, frame by frame

Order (all Tekken code; the same in the round call, the fight and the round end; static + call trace):

1. Builder `0x76BFA0` (main build passes the buffer at `[motion + 0x848]`; caller `0x76B630`).
2. Post stages `0x778B90`, `0x7779B0` (hands), `0x775BA0`.
3. Head-tracking stage `0x76CFE0` (contains the move-change correction).
4. Later: the fighter update (hurt-area centres, hit points).
5. Unreal reads the buffer.

| Address | What | Notes |
|---|---|---|
| `0x76BFA0(motion, mats, pose)` | Bone builder | Also runs on two SCRATCH buffers, see below |
| `0x7779B0` | Hand stage (called at `0x76BEDE`) | Rewrites every FINGER slot's local ROTATION rows each frame (right hand through the quaternion -> matrix routine `0x77AA70`, left hand mirrored at `0x777DE7..DFD`), never the TRANSLATION row |
| `0x773040` | Spine routine (called at `0x76C0FC`) | Touches only the locals of slots 1 / 2 / 3; reads three fixed angles at motion `+0x820` / `+0x824` / `+0x828` (as noted; read at `0x77321A..25`); weights: arg 5 = x of pose channel 6 (motion `+0x70`), arg 6 = motion `+0xBEC` (1.0 all fight), used only when arg 5 is not ~1 |
| `0x76CFE0` | Head-tracking stage | Works on the same buffer after the builder; its tracking amount changes per move. Turns the Head slot |
| `0x76D6B0` | Move-change correction (inside `0x76CFE0`) | At a change of move decodes the old and new moves' poses (`0x72EA30`, into motion `+0x2BC0` / `+0x27C0`) and builds both with the builder (vfunc `+0x20`; calls at `0x76DA14` / `0x76DA23`) into scratch buffers motion `+0xC40` and `+0x1A00` |
| `0x768A20` | Per-bone move-change fade | Fades every bone when motion `+0x13B4` is set (weight motion `+0x13D4`) by per-bone data at motion `+0x3540`, made from the two scratch builds. This is the game's smoothing between moves. Static only |
| `0x7689F0` | Re-orthonormalise (reads Spine1) | In bursts |
| `0x7780B0` (in post stage `0x778AE0` <- `0x76668E`), `0x7863A0` (<- `0x786C00` <- `0x6DDAF8`) | Per-bone output loop | Copies each slot's world and turns its LOCAL into translation + Euler angles (atan2) + scale, one 0x40-byte entry per bone (the drawing side) |
| `0x77E4F0` (<- `0x77B0A0` <- `0x778B54`) | world = local x parent's world | 3 times a frame |
| `0x783900` (<- `0x6DE209`) | Copies the whole frame state into an 8-record ring (0x1E710 a record) | Every frame |

What the game redoes, and when:
- At the builder's entry every slot's LOCAL still holds what was written the frame before (except the hands, slots
  9 / 13), while every WORLD is shifted by the fighter's movement. A "does the slot still hold my value" test must
  compare the local half only.
- The hands' locals (slots 9 / 13) are rewritten after the post-builder passes and before the next build. Values in
  hand slots only show with one more pass at the fighter update (after the stages, before Unreal reads).
- The legs are re-solved from the buffer of the frame before (likely foot-to-floor solving, not traced): with longer
  legs and a raised hip written, leg joints came out 18-25 deg off the animation.
- The arm channels are bent the game's own way: against the animation's data the spine / neck / collarbones match
  within 1-3 deg, hips and legs differ by one fixed alignment (2-6 deg), but the ARMS differ by 15-45 deg with no
  fixed offset. Joint positions still agree within 20 mm.
- Motion `+0x70` is a shared scratch: written by the body decoder (`0x72A363`), read by the builder, then
  overwritten by the hand stage and `0x775BA0`. To record the pose the builder saw, copy the builder's 3rd argument
  inside the builder hook.

## 9. How Unreal gets the pose

The bridge is Tekken 7's own anim node, "TkAnimNode_ModifyBoneArray" (also the string "TekkenBoneID").

| Address / field | What |
|---|---|
| `0x249B9A0(node, component, ..)` | The node's evaluate; calls the per-bone copy for every bone of its list (call sites `0x249BF89` / `0x249CD6E`) |
| `0x249CE60(node, int slot, fighter, slot data, component, context, map, index)` | Per-bone copy from the game's buffer into Unreal's pose. slot data = the buffer's 0xA0 slot (local then world) |
| node `+0x70` | 0 = takes the WORLD half, 1 = the LOCAL half |
| node `+0x74` / `+0x78` / `+0x7C` | Scale / player id (-> fighter through `0x759120`) / offset |
| `0x249CF18` | Unreal's read of a slot (seen by hardware watch) |
| `0x771D1B` | The game's FACE path (90 bones) |

Slot 0 takes the fighter's own transform (fighter `+0x170`). Static only.

Measured relations (live captures):
- **Body**: the mesh's component-space pose = the game's bone matrices of the capture record BEFORE, to 0.0 cm on
  all driven bones, also with rewritten bone lengths. Unreal itself does not blend.
- **Fingers**: taken straight from the buffer's LOCALS, same frame (lag 0). Unreal bone-space rotation = M x game
  local x M with M = diag(1, -1, 1) (error 0.0000 over 22 dumps x 38 bones); translation = game local / 10 with y
  mirrored (mm -> cm; 234.14 / -10.42 / 41.4 mm -> 23.41 / 1.04 / 4.14 cm). A relative transform maps the same way.
- **What reaches the screen follows the LOCAL halves**: writing only world halves showed nothing; writing only
  locals showed the parts. Writes made after the game's own build are what Unreal draws; they held without flicker.
- **Game world -> Unreal component space is a MIRROR, not a rotation**: (x, y, z) mm -> (x, z, y) cm (+ an offset).
  An Unreal bone frame = the game's bone frame with its local Y negated: R_ue = G R_game N, G = swap y / z, N =
  diag(1, -1, 1).
- **Component space is root-relative** (BASE z = 0 in every dump): lifting the ROOT slot changes nothing on screen.
- **Helper bones are computed by the GAME** and handed over like body bones, in world space (`MHM_WorldSpace`,
  scaling 0.1, from `AB_CH_base_Skeleton`), through the slots behind the face. Live read on Julia:
  `HLP_*_ForeArm_Mid / _Btm__offset` turn with the hand's twist (20 / 40 degrees of 60), `HLP_*_Arm_Top / _Mid`
  with the upper arm's, `HLP_*_Elbow / _Knee` half the joint's bend, `HLP_*_CollarBone / _ShldrBlade / _Shldr_B /
  _Pectoral / _Butt / _Inguinal` turn up to 40 degrees, `HLP_*_Shldr_F__offset` turns up to 80 degrees and moves
  1-1.4 cm, `*_Slide__offset` change SCALE (0.16-0.48). A pose test without them is too kind.
- **99 of the 209 bones of a Jack-7 based fighter never moved** over 599 dumps of a real fight: `L_/R_ForeArm__offset`,
  `ATH_L_/ATH_R_ForeArm`, `L_/R_Arm_Btm__offset`, `L_/R_FingerBase`, the finger tips (`*4__null`), the `Spine*` /
  `Neck*` / `Head` / `Hip*` / leg `__offset` bones, `OPT0-3_bust*`, about 45 face bones (Jack-7 has no face
  animation), and the roots `MODEL_00`, `BODY_SCALE__group`, `EDIT__null`, `Deform__null`. A still leaf rides its
  carrier: a piece moved from L_ForeArm to its child `ATH_L_ForeArm` looked identical. The other finger bones DO
  move even when the mesh has no weights on them.
- **All of a fighter's meshes read the slots**: the FACE item's component copies the body's pose (identical
  component-space bones); hats (skinned to Head) and EXTRA items such as Master Raven's sword (`ATH_katanaR` below
  R_Hand, `ATH_sayaL` below L_Hand, `ATH_katasaya` below Spine2) take the fighter's bone slots too. Whoever changes
  bone places at the hand-over must do it for every mesh, and move a body bone's helpers with it. Glasses sit on a
  socket of the face mesh and follow by themselves.
- Unreal holds quaternion + translation + scale per bone (no shear).

**Draw-only correction (candidate, not confirmed in game)**: a corrected copy of the slot data handed to
`0x249CE60` changes only what is drawn, per mesh, without touching the game's buffer (hurt areas, hits and
projectiles read the buffer's world half).

**Reading the final pose** (read-only): mesh component `+0x6D8` / `+0x6E8` = component-space transforms (two
buffers), `+0x880` = bone-space ones; TArray, 48 bytes a bone (quaternion, position `+0x10`, scale `+0x20`).
Component names: UpperMesh, FaceMesh, HairMesh.

## 10. Driving a model whose skeleton differs from the fighters'

A costume mesh has to keep the host's USkeleton (re-parenting bones breaks skeleton compatibility), so the model is
fitted onto the host's bones and the buffer is rewritten each frame. No engine patch is needed - it is the same
mechanism the limb-resize properties 0x837E / 0x837F use.

### Rules for every write (all confirmed in game)

1. **Act only on the main build**: `mats == [motion + 0x848]`. The builder also runs on the two scratch buffers of
   the move-change correction (section 8). A hook that writes a custom skeleton into every build makes the game
   compute its correction from the mod's values and apply it to the real pose (see Pitfalls).
2. **Write after the builder AND after the head-tracking stage**, and once more late in the fighter update (after
   the stages, before Unreal reads) for hand slots. Keep hand-slot writes in every pass: with only the late pass
   the LEFT hand's slots kept the game's values (reason not established).
3. **Write LOCALS, then redo worlds**: local = wanted world x inverse(parent world), parents first; use a full
   affine inverse when a parent is scaled. After moving a slot, redo the locals of the slot and of its children
   (worlds kept). The write is idempotent, so a double call of the build is harmless.
4. **To raise a body, move everything below the root** (the Spine1 and Hip offsets, along world up), not the root.

### Other bone lengths

Rewrite the slots' local offsets and rebuild the worlds: the fighter is drawn with another size and build. Leg slots
then need their rotations written from the animation's own table (relative to Hip), because of the game's leg
re-solve; arms that must match the source animation need Shoulder / Arm / ForeArm written from the animation's
decoded channels (relative to Spine2).

### Carrier slots: extra moving parts

Weight a part's vertices to driven bones the mesh does not otherwise use, and write the part's pose (a per-frame
table, relative to a body slot) into those slots. Frame = move timer `+0x1D4` modulo the animation's length. A
table-driven slot keeps the game's pose for moves without a table entry.

- **A carrier slot must have no mesh-carrying slot below it.** Foreign values in Spine1 / Neck / the shoulders made
  the upper body flicker. Carriers that worked: Neck, Head, both hands, both toes (with the head mesh weighted to
  Spine2 and hand meshes to the forearms), and the finger slots.
- **38 spare bones: the finger slots.** A piece re-skinned rigidly to a finger bone goes wherever that slot's local
  puts it; a piece placed 1.9-2.2 m from its hand slot drew correctly. Leaves that can be treated alone: Thumb3,
  Index3, Middle3, Ring3, Pinky3 per hand. The hand stage rewrites finger ROTATION rows each frame but never the
  translation, so the full local must be rewritten every frame after it.
- **Track-driven piece on a finger bone**: per frame the piece's world = (the finger bone relative to its real
  carrier bone in the mesh reference) x (the piece's track for this frame, in the carrier's slot frame) x the
  carrier slot's world. A leaf whose parent chain was written is placed after that chain.
- **A part stretched between two bones needs no uneven scale**: skin its near-end vertices to bone A and its far-end
  vertices to bone B (neither carrying body mesh) and put the two bones at the two ends - a beam of any length.
- **An unmirrored copy for the other side**: carry the mesh from one wrist bone's frame to the other's (determinant
  +1), instead of mirroring.
- **A sub-rig is flattened by a rigid export**: a part with its own small rig collapses onto one bone; to animate it
  its pieces must be re-skinned onto spare bones.
- **Re-skinning is accepted by the game**: the target bone must be in the LOD's required + active bone lists; only
  the active bone count changes (18 up to 44 used). Up to 14 material sections in one fighter mesh loaded normally.
- **Blend at a change of move**: the game's fade works only on what its own animation builds. For table-driven parts
  an OFFSET blend worked: at the change keep (old pose against the new move's pose) per part as quaternion + mm,
  parent-relative, and fade that offset out over 6 game frames (smoothstep) while the new move plays from its first
  frame. Without it a part jumped 0.8-0.96 m in one frame.
- **A part re-skinned onto another bone loses its own animation channel, the IDLE included.** Check the bind pose
  against the decoded idle, not only against the moves; a per-frame table for the part against its carrier fixes it.
- **The game's head tracking cannot reach a head that is not on the Head slot.**
- **A part rig's rest pose in the source file need not be a pose the game ever shows.** Compare the rest against the
  baked track before taking it as the idle pose.

### A whole figure of another size (skins)

Scale every slot's world position about an origin O and its local offset by the factor; rotations unchanged; build
the meshes from the base's pose x the factor so the skinning comes out scaled (tried with x 1.0556).
- O must be the floor point under the root: (root x, fighter `+0x1B0`, root z). `+0x1B0` = the fighter's floor
  height in the buffer's world. Confirmed in game: slot 0's local translation is zero, so "the parent of slot 0"
  gives the hip, not the floor (feet sank into the floor); and the floor's height differs per stage and level (0 on
  one stage, 7000 on another, where "floor = 0" hung the figure 39 cm in the air).
- Not verified: floor-break stages and jumps (a jump is drawn higher by the same factor).

## 11. Hiding and showing parts

| Method | How | Status |
|---|---|---|
| Shrink the bone | Scale the slot's local axes by 0.001; the engine keeps a bone's SIZE from the buffer. Avoid scale 0 (risk of NaN rotations) | Confirmed in game; the method to use |
| Unreal bone hide | `HideBoneByName` / `UnHideBoneByName` with PBO_None; hides every vertex skinned to the bone and its children | Works, but crashes when used during a load: it is a game-thread call that makes the engine rebuild the mesh's required bones while worker threads may be posing the mesh (see 15-custom-fighter-traps-tools-open-questions.md) |
| Hide a whole fighter | Byte fighter `+0x8` = 0 and float `+0x120C` = 0.0 (shown: 1 / 1.0). The game hides the match LOSER this way in phase 8; writing both fighters every frame swaps who is shown; restore when the phase ends | Confirmed in game |
| Invisible item | A skeletal mesh of ONE zero-area triangle (3 collinear points) on the host's skeleton is accepted as an item's mesh and draws nothing | Confirmed in game |

Not a hide: property 0x833E (character visibility; case `0x71E0C0` -> `0x747240`) writes the float
`[fighter + 0x1400] + 0x508`; it read 0.00 on a visible fighter and writing 0 hid nobody. `+0x13B0` swaps 0x10000 /
0x4000 between the two fighters in phase 8 (meaning not known). There is no per-section hide: ShowMaterialSection is
NOT in the exe.

**Unreal's skinned-mesh natives in the exe** (static; hide / unhide confirmed in game). StaticRegisterNatives at
`0x188C070`.

| Address | Function |
|---|---|
| `0x1431B40` | `HideBoneByName(component, FName, EPhysBodyOp)` (exec thunk `0x19C24D0`; GetBoneIndex, then virtual HideBone(index, op) at vtable `+0x7F8`) |
| `0x143F080` | `UnHideBoneByName` (virtual `+0x800`) |
| `0x1433910` / `0x1433880` | `IsBoneHiddenByName` / `IsBoneHidden` (follows the master pose chain) |
| `0x142BFB0` / `0x142C580` / `0x142E7F0` | `GetBoneIndex` / `GetBoneName` / `GetNumBones` |
| `0x143A410` | `SetMasterPoseComponent` |

Also present: SetBoneTransformByName / SetBoneLocation / Rotation / ScaleByName (UPoseableMeshComponent - not the
fighter's component type) and TransformFromBoneSpace.

## 12. Unreal objects, components and names without an SDK

| Address / field | What |
|---|---|
| `0x3693550` | FUObjectArray (AllocateObjectPool `0x929BC0`): items pointer `+0x10`, max `+0x18`, count `+0x1C`, 24 bytes an item |
| object `+0x0C` | InternalIndex; use it to check that a cached pointer is still the live object |
| object `+0x18` | The object's FName |
| `0x867350(out, wchar *, find type)` | FName from a wide string; 1 = add (as the UFunction setup at `0x1AA97C0` calls it); "find" adds nothing |
| `0x86AD70()` | Returns the name table; entry = `[[table + (index >> 14) * 8] + (index & 0x3FFF) * 8]`, text at entry `+0x10`, bit 0 of the entry's first int = wide |
| `[0x368AF60]` | FName table pointer |
| component `+0x6C8` | SkeletalMesh |
| component `+0x6D0` | Master pose weak pointer |
| component `+0x790` / `+0x798` | BoneVisibilityStates / count |

Finding a fighter's mesh component (confirmed in game): FName of the mesh asset -> the SkeletalMesh object -> every
live non-default object holding it at `+0x6C8`. A one-mesh custom model was on exactly 1 component.

## 13. Building the model pak

### A costume for one fight with no game file replaced (confirmed in game)

1. Preset names live in `customize_preset_table_cs_s3` (see 07-characters-customization-and-unlocks.md). A preset
   name `jac_<x>` loads the item set `/Game/Character/Item/Sets/JAC/CS_JAC_<x>`.
2. Write a new name into the character's first EMPTY entry. Jack-7 (char 11) has `jac_armour`, `jac_excavator`,
   `jac_rock_golem`, `jac_cuberobo`, `jac_1p_c1`, `jac_excavator_c1`, `jac_armour_silver`, then empty entries:
   entry 7 = costume slot 14.
3. Dress the side in that slot and mount a pak with the set (order 1450) only for that fight.
4. Undo entry and pak at the fight's end; the character's regular presets are normal afterwards.

### The set and its items

- Item naming: `CI_<chr>_<slot>_<name>` items point to `SK_CH_` meshes, e.g. `CI_jac_bdf_higeuncle` ->
  `/Game/Character/Item/Meshes/cmn/Full_Body/cmn_bdf_higeuncle/Meshes/SK_CH_jac_bdf_higeuncle`. FULL_BODY is the
  natural slot for a one-mesh model (Jack-7 has 3 such items).
- A set with ONLY a full-body item loads and shows (no FACE item needed). A minimal build was 20 files: item,
  customize item, set, the mesh on the host's full-body template with its OWN reference pose, material instances on
  `M_CH_Aniso`, textures with full mips.
- A set may also hold several items - [FACE, FULL_BODY, UPPER_ACC], all in the set's preload list; the stock
  `CS_KIN_njpw` has the same shape (CommonGroup 'unique'). All under new asset paths. Why a custom fighter wants
  the extra items: see 14-custom-fighter-camera-effects-sound-hud.md.
- A head item is also the hair: with one worn the game shows its `DependencyMesh`, not the hair slot. The empty item
  `CI_<chr>_hed_off` therefore leaves the old hair in the customization preview.
- The costume items hide / scale no bones; all 4189 bones of `SKT_CH_base_Skeleton`'s BoneTree are
  TranslationRetargetingMode Animation.

### The mesh

- Template: Jack-7's `SK_CH_jac_bdf_higeuncle`: 209 bones (105 skinned), 1 LOD, 9 sections, 9412 vertices, 32-byte
  vertices; reference pose BASE (hips) height 115. It round-trips byte-exact through mesh / package tools (meshes
  with vertex colours did not).
- **Triangle facing**: the triangle normal (v1-v0) x (v2-v0) points OPPOSITE to the vertex normals (13777 of 13860
  triangles in the template). The other way round is drawn inside-out.
- **Rig mapping**: use the mirror of section 9, not a pure rotation.
- A material that no triangle uses gets no mesh section; filter the mesh's material list to match.
- Texture coordinates are half floats: whole-number offsets in a source (-16 .. -15) cost precision; bring them to
  0 .. 1.
- Bone names are compared without case by the game (Josie's hair and face meshes name the head bone `HEAD`, her
  body mesh `Head`); a tool that compares with case loses those weights.
- **Sockets**: `SKT_CH_base_Skeleton` has 17 sockets, each exactly on its bone (`Head_Socket` has yaw -90). A MESH
  may carry its own sockets; a mesh's socket is found before the skeleton's socket of the same name. Format: a
  `SkeletalMeshSocket` export whose outer is the mesh, tagged properties SocketName / BoneName / RelativeLocation /
  RelativeRotation, then an int 0; the mesh's `Sockets` array lists them; the mesh's create-before-serialize
  preload list gains the sockets, and each socket's create-before-create is the mesh.
- Checking a re-skin: re-export with the unchanged script first (0 keys different), then only the changed part's
  keys may differ and the new parts together must equal the old vertex set.
- A rebuilt pak is byte-identical except for random GUIDs (textures' LightingGuid) and the hashes over them.

### Materials

- **Character material inputs**: the colour mask (MaskMap) R / G / B = where Color01-03 tint the colour map; the
  normal map's alpha is a gloss-type map. A customize item copied from a full-body template carries `ItemColors`
  rows (run-time tints). Untinted look that worked: no colour rows, mask R = 255 everywhere, Color01-04 white.
- **Unlit, self-lit materials that accept skeletal meshes**:
  `/Game/Character/Common/shader/Material/M_CH_simple_Emissive` (unlit, BLEND_Translucent; parameters `Intensity`
  (default 1), `Color01`, texture `Diffuse`, plus a fixed Fresnel 2 / 6 rim), `M_CH_simple_Emissive_Opaque`,
  `M_CH_simple_Emissive_ten` (MSM_Unlit, translucent; Color01, Intensity, Fade / opacity, Diffuse). Stock instance
  to copy: `MI_CH_kaz_evileeye_emissive` (Intensity 0.2, Color01 (1, 0.064, 0), Diffuse = a DXT5 texture).
- **A glowing part**: an instance with its own Color01 / Intensity and a small DXT5 texture whose ALPHA is the
  opacity (4x4 white is enough for an even glow; no normal map). Values that worked: thin opaque core at Intensity
  3; a halo tube at Intensity 1.5, alpha 90. The brightness formula cannot be read from the cooked file - tune by
  eye. Intensity and texture decide the colour: a white-hot texture at Intensity 3 showed white; a fully red texture
  ((170, 0, 0)) with Color01 (1, 0.05, 0.03) at Intensity 1.2-1.4 showed red.
- **A soft beam glow from flat geometry**: a core tube inside an even translucent sleeve reads as "see-through
  plastic". Better: a thin core (Intensity 6) + 3 crossed strips through the beam's axis with a 64 x 8 ramp
  texture, alpha (1 - x)^1.8 (Intensity 2.5) + a "glow ball" of 3 crossed squares with a radial 64 x 64 fade at
  each end (Intensity 3). The material is one-sided: duplicate the triangles of flat pieces.
- **Triangles can be moved to a new material by texture area** (e.g. all triangles whose three corners map into a
  disc of the colour map get an emissive material); assert the expected count in the build.
- **Dark cloth**: what is darker than about sRGB 20 in colour map x tint comes out plain black (the game's tone
  curve). DXT1 turns very dark cloth into red / blue blotches: store it 2.5 x brighter and take that off in
  `Color01`.
- **Hair**: alpha is a hard cut (`AlphaThreshold`) - alpha must be the haircut's SHAPE, the single hairs belong in
  the colour. Shine follows the tangent frame (`M_CH_AnisoHair_*`): strands = the binormal (V; stock hanging hair:
  \|B.z\| 0.9, \|T.z\| 0.25); mirrored halves flip it at their joint = a crease of light.

### Glasses and hats (items on the head)

- Glasses = run-time slot 4 (file slot 5): `CI_<chr>_gla_*` = `MeshType StaticMeshSocket`, no SocketPosition,
  placed on the skeleton's Head socket. Axes = the model's (x side, y forward, z up) x the Head bone's scale (Josie
  1.028); `ItemOffsets` (Rotation / Translation / Scale3D) are in that frame (Josie's usual (0, 12.1, 3.7)). A face
  of another shape needs moved copies. Master Raven has no default or empty glasses item.
- The ItemOffsets Translation is the mesh's pivot (Eddy's 32 items): most frames pivot at the nose bridge (y
  12.0-12.8 forward, z 5.5-6.4 up from Head), some at about the Head joint, a few halfway; Scale3D sizes each about
  ITS pivot, so a size change moves the second kind.
- A hat is skinned to Head and carried with it, not resized: on a skin whose Head is lower than the base's, every
  hat sits lower by that much; a hat made to rest on the base's tall hair floats above a flatter head.
- Josie's head items: CCIs 1p, 1p_c1, 1p_c2, 1p_cus and 2p all use `CI_mut_hed_1p` (DependencyMesh = her hair
  `SK_CH_mut_har_1p_B`, bDefaultItem 1). The stock `CCI_mut_hed_1p_c1` refers to
  `/Game/Character/Item/PatternTextures/pat/pat`, which no pak has (harmless).

## 14. Pitfalls: bones and models

- **Spine roll and judder at changes of move.** A builder hook that also writes into the scratch builds: 1-2 frame
  flicker at move changes, and in the last ~14 frames of every move that ran to its natural end the spine slots
  1 + 2 rolled up to ~180 degrees, blending back over the next move's first 3 frames. Restrict the hook to the main
  build. No buffer workaround helps (handing the game's values back at various points, blending the carriers,
  holding the last good pose were all tried without effect), because the correction comes from the scratch builds.
- **Upper body flickers at every change of move**: a carrier slot with mesh-carrying children (section 10).
- **Parts on hand slots vanish**: the game rewrites slots 9 / 13 late; add the late pass.
- **Writing at the wrong time**: at the frame start is AFTER Unreal reads (no effect that frame); before the
  builder the values are overwritten.
- **Rig built with a pure rotation**: every part is mirrored inside its own bone (legs folded back, head sunk,
  reference pose upside down). Use the mirror mapping.
- **Asset names ending in `_<digits>`**: Unreal stores a trailing `_<number>` as name + instance number (vanilla
  `CS_JAC_TreasureB_3_JACK_777` = name `CS_JAC_TreasureB_3_JACK` + number 778; package paths too). A tool that
  writes the whole string as one name makes imports that never match: the mesh showed the default checker
  material. Do not end an asset name in `_<digits>`.
- **Cloning a material instance by renaming**: a `MaterialInstanceConstant` with `bHasStaticPermutationResource`
  carries compiled shaders after the properties (hundreds of KB, with absolute file positions). A copy whose header
  has another length gives "Serialization Error: Action Needed / Corrupt data found, please verify your
  installation" and an exit. Use a plain sibling instead (of Master Raven's skin materials `leg` and `foot` are
  plain; Asuka's: all but `face`). Candidate fix, in-game confirmation pending.
- **Dark stripes flickering on one area of a model = two opaque surfaces in one place.** A decal layer of the
  source model (its own material, colour map with alpha, lying 0.000-0.042 units on the armour) was built opaque.
  It was not the bone passes, temporal AA or shadows. Fix: bake the decal into a small opaque material for the
  triangles under it and drop the decal triangles.
- **A hidden part shrunk to 0.001 reads as garbage rotation in a bone capture.** Leave hidden parts out before
  looking for jitter.
- **Pass disagreement is not what flickers**: the same part written with values differing by 60-600 mm between
  passes of one frame looked the same as one consistent value; only the last write before Unreal reads counts.
- **Closing the customization preview with a model shown**: `0x413FD0(self)` -> `0x414960` removes the model, then
  `0x417F50` (take off) for slots 0-18, then the item set. Nothing may be shown between the two (`0x414A30` reads
  the model without a check: crash at `0x57036A`).
- **Skin limit at a re-skinned joint**: a head blended into neighbouring segments on 168 vertices stayed clean up
  to a 60 deg turn about its joint.
