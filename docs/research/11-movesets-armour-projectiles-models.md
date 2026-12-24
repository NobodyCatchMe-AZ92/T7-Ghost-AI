# Movesets as data, requirements and properties, armour, projectiles, fighter models; special-match flow

What this covers: the layout of a Tekken 7 moveset file (`.tkmvst`), where the exe evaluates requirements and runs
move properties, how armour (power crush) works down to the fighter fields, the projectile system, how fighter models
and their skeleton are laid out in the paks, and what has to be repaired when a moveset converted from an older game is
used in Tekken 7. The running example is a large converted fighter, called "the machine" here.

Unless a line says "confirmed in game", everything in this file is **static only**: read from the exe on disk, the
paks and moveset files, not exercised in a running game.

## Contents

- [Reading a moveset](#reading-a-moveset)
- [Requirements](#requirements)
- [Move properties](#move-properties)
- [Armour (power crush)](#armour-power-crush)
- [Projectiles and hit points](#projectiles-and-hit-points)
- [Fighter model files and skeleton](#fighter-model-files-and-skeleton)
- [Converting a moveset from an older game](#converting-a-moveset-from-an-older-game)
- [Letting a converted moveset's own AI rows drive it](#letting-a-converted-movesets-own-ai-rows-drive-it)
- [The vanilla special-match and boss flow](#the-vanilla-special-match-and-boss-flow)
- [Unused characters in the game's files](#unused-characters-in-the-games-files)
- [Game volume options and a mod's own sounds](#game-volume-options-and-a-mods-own-sounds)

## Reading a moveset

A `.tkmvst` file (the TKMovesets2 export format, Tekken 7 layout) holds 19 tables. In the FILE a reference to a table
row is a ROW INDEX; the loader turns it into a pointer. For scale: Gigas has 2109 moves.

| Table | Row size |
|---|---|
| reactions | 0x70 |
| requirement | 8 |
| hit condition | 0x18 |
| projectile | 0xA8 |
| pushback | 0x10 |
| pushback extra | 2 |
| cancel | 0x28 |
| group cancel | 0x28 |
| cancel extra | 4 |
| extra move property | 12 |
| move start property / move end property | 0x10 |
| move | 0xB0 |
| voice clip | 4 |
| input sequence | 0x10 |
| input | 8 |
| parry | 4 |
| camera data | 12 |
| throw cameras | 0x10 |

List terminators: requirement id 881 (0x371); cancel command 0x8000 (group cancel 0x8001); property id 0.

### Move row (0xB0) = the in-memory move

| Offset | Field |
|---|---|
| `+0x18` | vulnerability |
| `+0x1C` | hit level |
| `+0x20` | cancel list |
| `+0x54` | transition |
| `+0x60` | hit condition list |
| `+0x68` | animation length |
| `+0x80` | extra properties |
| `+0x88` / `+0x90` | start / end properties |
| `+0x98` | flags |
| `+0x9C` | four hit point bytes (see Projectiles and hit points) |
| `+0xA0` / `+0xA4` | first / last active frame |

Hit level values seen: 0x217 mid (the common one), 0x512 high (0x400512 on throws), 0x10F low, 0x707 / 0x806 / 0x907 /
0xB07 the unblockable / item class, 0x31F, 0x41F.

### Cancel row (0x28)

Fields in order: command (direction dword + button dword), requirement list, extra data, input window start / end,
starting frame, target move (u16), option (u16).

- Button dword: 0x40000000 + bits 1 / 2 / 4 / 8 = exactly those attack buttons; 0x10 = the fifth button.
- Target ids 0x8000 + n go through the moveset's 56-entry ALIAS table.

### Hit condition row (0x18)

Fields: requirement list, damage, one unknown field, reaction list.

- Damage: low 14 bits = the damage; **bits 14-15 = a type**. At move start (`0x74C3D6`) the type is copied to fighter
  `+0x468` and the damage to `+0x324` (forced to 0 for type 1).
- **Type 1 = a throw.** In Katarina's file exactly her 10 throw-class moves (nine `Thrmv*` + `Jn_warpN`, hit level
  0x400512) and the running tackle (`Co_runtac00`) have it.

### Reaction row (0x70)

7 pushback pointers, direction words, then 16 move ids in this order: vertical pushback, standing, default, crouch,
counter hit, crouch counter hit, left, crouch left, right, crouch right, back, crouch back, block, crouch block, wall
slump, downed.

These are raw move ids of the ATTACKER's file: **the defender's hit, block, launch and throw-victim moves play out of
the attacker's moveset** (TKMovesets2's importer says the same: the move currently playing may come from the
opponent's moveset).

### Generic moves and alias ids

Generic moves (reactions, falls, guards) exist in every character's file under DIFFERENT raw ids: `dDw_OUC00_` is 212
in Gigas's file and 211 in Katarina's; `cGrd_lR00` is 1732 / 1731. Only alias ids (0x8000 + n) are portable between
files.

### Pitfalls

- A custom moveset must carry the generic reaction moves for its opponent, because the opponent's reactions play out
  of the attacker's file. Those moves must leave through alias ids, or the opponent stays in the wrong file's raw ids.
- Never copy a raw move id from one character's file to another; the same generic move has a different number.

## Requirements

A requirement row is 8 bytes: an id and a parameter. The **evaluator** is a function chunk from `0x6F54EC`, with a
switch at `0x6F55CF` over ids 0..875 (jump table `0x6F9478`). 329 ids share the "false" default at `0x6F56E5`. Register
use inside the cases: the player in rsi, the opponent in r14, the parameter in edi / r13w.

Ids identified from the code:

| Id | Meaning | Notes |
|---|---|---|
| 3-6, 23-26 | throw direction family | helper `0x6FEA00` |
| 85 / 86 / 87 | side class fighter `+0x740` == 1 / 3 / 2 | confirmed in game; see the facing table below |
| 135-141 | health family | helper `0x732F00` |
| 146-151 | one family | helper `0x6FC670`; meaning not read |
| 161 | test on the fighter in slot `parameter` (pointer table `0x34E9970`): its move's `+0x98` bit 0x20 and its `+0x1E4` == 1 | |
| 217-220 | character id family | helper `0x6F46A0` |
| 225 | the player's controller type: parameter 0 = fighter `+0x1570` == 0 (human; plus special cases), parameter N = `+0x1570` == N | confirmed in game |
| 226 | the same as 225 for the opponent | |
| 262 / 263 / 264 | fighter `+0x93C` >= / <= / == parameter | |
| 329-332 | moveset variables fighter `+0x90C .. +0x918` == parameter | confirmed in game |
| 347 / 348 | moveset variables fighter `+0x928` / `+0x92C` == parameter | confirmed in game |
| 543 | "1 in N": true when random(parameter) == 0 | confirmed in game; `0x6D7F80(state, n)` on the game's RNG state `0x6E3730()`, multiplier 0x21131993 |
| 553 | draws a random number too | exact test not read |
| 881 | end of list | |

Names for about 210 more ids are in TKMovesets2's editor data (`editor_t7_requirements.txt`). Useful ones: 35 / 36
distance <= / >=, 44 on hit, 47 on block, 66 / 67 opponent standing / crouching, 126 opponent downed, 135 on death,
138-145 HP tests, 157 in rage, 182 near wall, 217-224 character ids, 225 / 226 controller.

## Move properties

A property is an id plus a value, attached to a frame of a move (extra property) or to its start / end. The **property
executor** is `0x717750(fighter, property *, ...)`. Ids from 0x8001 go through the switch at `0x7198AC` (1234 cases,
default `0x71857F`).

Handlers identified:

| Id | Name | Handler | What it does |
|---|---|---|---|
| 0x81BD | Power Crush | `0x71D0F4` | sets the armour state (see Armour) |
| 0x8410 | "Story Mode Power Crush" | `0x71F33B` | the story bosses' permanent armour (see Armour) |
| 0x837E | "Select Limb for Resizing" | | fighter `+0x668` = bone index |
| 0x837F | "Set Player Model Size" | | fighter `+0x66C` = percent |
| 0x81E4 | "Break Floor" | case `0x71DED3` | calls `0x721D50(fighter, opponent, flag, 0)` |
| 0x83C2 | "Set opponent's floor level" | | calls `0x757C10` |
| 0x81F2 / 0x81F3 / 0x81F4 | laser select / on / off | `0x71B94A` / `0x71B958` / `0x71BACA` | |
| 0x820B | "Spawn Projectile" | `0x71BC39` | value = the projectile row number |
| 0x820C | projectile spawn limb | | set before 0x820B |
| 0x820D / 0x820E / 0x820F | projectile forward / up / side offset | | set before 0x820B |
| 0x833E | character visibility | `0x71E0C0` | |
| 0x8202 | "Rotate Player" | | adds to the committed facing (fighter `+0x1BE`, `+0xEE`, `+0x100`) |
| 0x8406 | set facing | | sets the same three fields and the current yaw `+0x1B8` |

Limb resizing: `0x785FE0` multiplies that ONE bone's matrix (3 rows at matrices + index * 0xA0, the buffer of
`0x76BFA0`) by percent / 100. It is a per-limb scale, not a whole-body one. Both fields are reset at move start
(`0x74C08B`).

Names for about 380 more ids are in TKMovesets2's editor data (`editor_t7_properties.txt`): camera shakes
0x8001-0x800A, ground ripple 0x800B, break tile 0x800E, sounds 0x84C3-0x84C6, hand poses 0x8428-0x842C, change alias
0x83C8 and following.

**Move start** (code around `0x74C0xx..0x74C4xx`, fighter in rdi) resets the per-move state: the limb scale, the
armour bytes (unless the lock `+0xCE9` is set), and `+0x324` / `+0x468` from the hit condition.

## Armour (power crush)

`0x7504D0(defender, attacker)` runs when a hit lands (defender `+0x754` bit 0; attacker = defender `+0x12C8`). It does
the armour check first, then the defender's parry-type cancels (`0x74F040` over the move's cancel list).

### Fighter fields

| Field | Meaning |
|---|---|
| `+0x6C0` | armour on: a hit is ABSORBED and the defender keeps its move |
| `+0x6C1` | != 0 = one-hit armour (the flag clears after the absorbed hit) |
| `+0x6C4` | damage percent: damage taken = hit damage x `+0x6C4` / 100, at least 1 |
| `+0x6C8` | also absorb THROWS (attacker `+0x468` == 1); without it the throw goes through and `+0x6CC` is set |
| `+0x6C9` | also absorb LOWS (hit level 0x10F) |
| `+0x6CA` | also absorb UNBLOCKABLES (hit levels 0x707 / 0x806 / 0x907) |
| `+0x6CB` | != 0 adds an effect (`+0xBC0` = 1, `+0xBC4` = 15) |
| `+0x6CE` | set to 1 on an absorbed hit (with `+0x754` \|= 0x80) |
| `+0x7A8` / `+0x7AC` | written on an absorbed hit: 2 / the damage |
| `+0xCE9` | lock: move start does not wipe `+0x6C0..+0x6CB` (`0x74C150`), and the normal Power Crush property leaves the state alone |
| `+0xC40` bit 12 (0x1000) | allow absorbing a hit that would KO; bit 13 is set when a KO hit was refused |

- A hit that would KO is never absorbed unless `+0xC40` bit 12 is set. With the bit set the hit is absorbed and the
  health stays at exactly 1 point (65536) for ever - the story bosses' "survive at 1". Confirmed in game.
- For a projectile hit (hit data `+0x64` bit 2) the hit level is read from the hit data `+0x68`.
- On an absorbed hit the ATTACKER's hit flags are cleared (`+0x434` -> `+0x633`, `+0x43C` = 0, `+0x754` bit 9 off,
  `+0x4A0` bit 3 off) and attacker `+0x43D` = 1. Expected consequence, not verified: the attacker's on-hit follow-ups
  (throw animation, Rage Art cinematic) do not start.

### Who sets it

- Property 0x81BD (the normal Power Crush): the flag and the percent, optionally the three "also absorb" bytes.
- Property 0x8410 (the story bosses' permanent armour), only where `0x6FD670(4)` allows it: `+0xCE9` (lock), `+0x6C0`,
  `+0x6C4` = percent, `+0x6C8` / `+0x6C9` / `+0x6CA` = 1, `+0x6CB`, `+0x6C1` = 0.

### Recipes

- Full armour from a mod, no hook needed: write those bytes on a fighter every frame. The fighter takes damage but
  never flinches, launches, juggles, wall-splats or gets thrown. Clearing `+0x6C0` every frame does the opposite
  (no power crush at all).
- Ending the round on a fighter that survives at 1: set its health to 0 in the tick the hit was absorbed. The round
  ends as a normal KO with no reaction and no push. Confirmed in game.

### Pitfalls

- Without the lock `+0xCE9` the armour bytes are wiped at every move start; a single write does not last.
- With `+0xC40` bit 12 set and nothing else, the fighter can never be KO'd. A mod that uses it must end the round
  itself.

## Projectiles and hit points

Every Tekken 7 moveset has the projectile system that the customization-item moves use.

### Projectile row (0xA8)

Field names follow TKMovesets2's struct.

| Offset | Field |
|---|---|
| `+0x00` | effect id |
| `+0x08` | effect variation |
| `+0x18` | delay |
| `+0x1C` | vertical velocity |
| `+0x20` | horizontal velocity |
| `+0x24` | enabled |
| `+0x28` | duration |
| `+0x2C` | no collision |
| `+0x30` | size |
| `+0x38` | hit level |
| `+0x50` | voice clip on hit |
| `+0x60` | its own hit condition (damage + reactions) |
| `+0x68` | its own cancel |
| `+0x78` | "can hitbox connect" |
| `+0x84` | gravity |

A projectile is spawned by properties on one frame of the move: 0x820C spawn limb, 0x820D / 0x820E / 0x820F forward /
up / side offset, then 0x820B with the row number.

Gigas's rows (the shared item moves) as working examples:

| Row | Item | Move | Effect id | Hit level | Damage |
|---|---|---|---|---|---|
| 1 | shuriken | `Co_ISyuriken` | 0x1F | 0x217 (mid) | 20 |
| 2 | throwing knife | | 0x3C | | |
| 3 | grenade (arcs with gravity) | `Co_IGrenade` | 8 | 0x707 | 20 |
| 4 | cupid arrow | | 0x30 | 0x806 | 15 |
| 5 | bouquet | | 0x23 | | |
| 6 | fish gun | | 0x40 | 0x31F | |

### Hit point bytes

Move `+0x9C` holds four hit point bytes per move; codes run up to 0x96. Two classifiers in the collision code:

| Function | Result |
|---|---|
| `0x791D40` | 1 for {0x2C-0x31, 0x36, 0x37, 0x5E-0x73}; 0 for 0x74-0x77; the 2-byte table `0x28C9600` for codes <= 0x1C; else 4 |
| `0x791DF0` | 2 for {0x24-0x2B, 0x32, 0x33, 0x93-0x96}; else the same table |

Gigas and Katarina use 1-0x31 (most of them), 0x39, 0x3A, 0x50, 0x56, 0x5B. Codes 0x56..0x5D in all four slots are a
special case at move start (`0x74C1A2`). Which bone / offset a code means was not traced here; see
13-custom-fighter-hits-bones-models.md for work on hit areas.

### Pitfalls

- The picture of a projectile is a GAME effect picked by id. A new look cannot come from the moveset; it needs another
  route (see 14-custom-fighter-camera-effects-sound-hud.md).

## Fighter model files and skeleton

All in pakchunk0.

### Files

A fighter is a set of item meshes under `Character/Item/Meshes/<code>/`. Example Jack-7 (`jac`):

| Asset | What |
|---|---|
| `SK_CH_jac_bdu_1p` | Upper body (1.5 MB, 209 bones, 7 materials) |
| `SK_CH_jac_bdl_1p` | Lower body |
| `SK_CH_jac_fac` | Face |
| `SK_CH_jac_har_1p` | Hair |
| `SKT_CH_<code>` | the skeleton asset |
| `AB_CH_<code>` | the anim blueprint |

- **Each mesh carries its own copy of the whole reference skeleton.**
- Shared skeletons are in `Character/Common/Skeleton/`: `SKT_CH_base_Skeleton`, `SKT_CH_kaz`.
- Gigas = `mrx` (227 bones). Single-mesh story characters: `bs7` (`SK_CH_bs7_bdf`, full body), `dek` (the dummy).
- Material instances come in a small kind (about 5 KB, no own shader map), e.g. `MI_CH_jac_bdu_def_shoulder`, and a
  large kind with an inline shader map, e.g. `MI_CH_jac_bdl_def_pants` (1.4 MB).
- Costumes are item-set assets (see 07-characters-customization-and-unlocks.md). Item sets stream asynchronously, not
  through StaticLoadObject.

### One standard skeleton for every fighter

- Spine: `MODEL_00 > BODY_SCALE__group > BASE > Spine1 > Spine2 > Neck > Head`
- Arms: `Spine2 > L/R_Shoulder > L/R_Arm > ForeArm > Hand > FingerBase > fingers`
- Legs: `BASE > Hip > L/R_UpLeg > Leg > Foot > Toe`
- Plus helper bones (`HLP_*`, `*__offset`, `*_Slide`), attach bones (`ATH_*`), face bones (`*_Joint`) and free `OPT*`
  bones.

Bone TRANSLATIONS are the same for Jack-7, Gigas, the dummy and the boss version of Kazumi (thigh 44, shin 42, hip
16 / 10, upper arm 28.1 ...). A character's size and build are **scales in the reference pose**:

| Bone | Jack-7 | Gigas | Dummy |
|---|---|---|---|
| `BODY_SCALE__group` | 1.05 | 0.98 | 1.00 |
| `Spine1` | 1.40 | 1.04 | 1.05 |
| `Head` | 0.87 | 1.10 | 1.02 |
| `L/R_Hand` | 1.33 | 1.13 | 0.98 |

The game's bystander meshes still use older bone names (`HARA_ROT1` root, `MUNE*` spine, `KOSHI` hips ...).

### Pitfalls

- Fighter meshes carry vertex colours (`bHasVertexColors`). A skeletal mesh reader written for stage meshes stops in
  the LOD data; the header, materials and reference skeleton still read fine.
- Pak entries with `ja4` / `ja6` in the name (`T7_T_MOB_s13ja4_*`, `s13ja6_*`) are 21-bone Jack ragdoll props of stage
  13, not fighters.
- Untried idea: a NEW item set under new paths in a mod's own pak, with the fight's costume load pointed at it, would
  leave the base character's files alone. Where to redirect that load is open, because of the asynchronous streaming.
  The routes that work are in 08-custom-skins-models-voice-face.md.

## Converting a moveset from an older game

TKMovesets2 can convert a moveset of an older game to the Tekken 7 layout. The moves and the animation format carry
over: a converted file plays its animations in Tekken 7 (confirmed in game). Its conditions, effects and reactions do
not carry over completely. The facts below are read from TKMovesets2's source for the conversion from the game before
Tekken 7.

What the conversion leaves undone:

| Part | State after conversion |
|---|---|
| Extra move properties | every one zeroed: sounds, effects, laser, projectile spawns, shakes, floor breaks |
| Projectiles | count 0 |
| Alias table | the first 56 of the original's 69 entries copied as they are; the two games number them differently after index 7 |
| Move ids in cancels and reactions | unchanged |
| Hit point bytes | passed through a small table |
| Requirement ids | remapped only where its table knows an equivalent; all others keep their OLD number |

Requirement ids it does remap (old -> Tekken 7): 35 -> 35, 36 -> 36, 44 -> 44, 45 -> 47, 54 -> 66, 61 -> 72,
108 -> 126, 117 -> 135, 120 / 121 -> 138 / 139, 128 -> 146, 143 -> 182, 152 -> 216, 209 -> 329, 214 -> 352, 297 -> 598,
310 -> 604, 323 / 324 -> 614 / 615, 397 -> 881.

An id that is not remapped is a different test in Tekken 7. Two that matter (candidates: inferred from the Tekken 7
code and the neighbouring pairs, not proven): old 161 "CPU or player" should be 225; old 262 "1 in N" should be 543.

What must be fixed by hand (or by a rewrite pass in the mod that loads the file):

1. Requirements: translate every id the table does not know to its Tekken 7 equivalent, or the row tests something
   unrelated.
2. Properties: put back the effects, sounds, shakes, laser and projectile spawns as Tekken 7 property ids. The
   unconverted original file still holds what was thrown away; use it as the reference.
3. Projectiles: add projectile rows and their spawn properties (see Projectiles and hit points).
4. Aliases: rebuild the alias table in Tekken 7's numbering (entries after index 7 differ).
5. Reactions: give the file the generic reaction moves the opponent needs, reached through alias ids (see Reading a
   moveset).
6. Facing: properties that committed a turn are gone with the rest; see the next section.

## Letting a converted moveset's own AI rows drive it

A moveset can carry its own CPU behaviour: cancel rows guarded by requirements such as "controller type is CPU", "1 in
N", "opponent is at my side". With the requirements repaired, those rows can drive a fighter such as the machine with
no outside AI. Everything in this section is confirmed in game.

### Requirements to build the rows from

- 225 with parameter N: controller type fighter `+0x1570` == N.
- 543: random(parameter) == 0.
- 85 / 86 / 87: side class `+0x740` == 1 / 3 / 2.
- 329-332, 347, 348: the moveset variables `+0x90C .. +0x918`, `+0x928`, `+0x92C` == parameter. A mod can own one of
  them and use it as a gate.

### Keep the game's inputs out

The game's dummy / CPU inputs drive a moveset's plain input rows. Zero the fighter's inputs in the input decode hook
when the moveset's own CPU rows should decide (the hook: see 02-fight-state-input-and-rounds.md).

### Facing

| Field | Meaning |
|---|---|
| word `+0x1BE` (copy `+0x1C0`), word `+0xEE`, float `+0x100` | the committed facing |
| float `+0x1B8` | the current yaw = facing + what the running animation shows |
| word `+0x1BC` | direction to the opponent |
| word `+0x1C2` | current yaw - direction; gives the side class `+0x740` |
| word `+0x1C6` | `+0x1C0` - direction; gives `+0x744` |
| `+0x1C4` / `+0x1C8` | the magnitudes of `+0x1C2` / `+0x1C6` |
| `+0x740` | side class: 0 front, 1 / 3 the two sides, 2 behind (limits from the moveset) |
| `+0x1D4` | the move's timer |

`0x6EBFE0` computes the direction, difference and side class fields every tick. `+0x1C2 - +0x1C6` = the rotation the
animation shows, independent of the opponent.

An animation that turns the body without the game committing the turn falls back when the move ends. This happens in
a converted moveset whose old "commit" property is gone. What works from outside:

1. In the move's LAST frame (timer `+0x1D4` == the move's length) add the shown rotation (`+0x1C2 - +0x1C6`) to the
   committed facing fields.
2. Or do it one tick late, and write the current yaw `+0x1B8` too.
3. Gate the rows that test the side around that moment, with a requirement on a moveset variable the mod owns (e.g.
   347 = `+0x928 == parameter`). Reason: the stance picks its next move in the tick the move ends, before a late
   correction is visible.

### Pitfalls

- When a new match starts the game puts the character's own moveset back on the fighter. A loaded file has to be
  loaded again at battle phase 3 / 4.
- **Game mode global `0x34D67A8` == 2 is NOT "Practice only"**: it also reads 2 in offline VS Battle. Tell Practice
  apart by the battle phase at `0x34CD4E0 + 0x14`: 21 = Practice, 4 = the fight is on, 5 = KO, 8 = win pose, 1 / 3 =
  intro.
- Armour and the KO hit: see Armour (the `+0xC40` bit 12 trap).

## The vanilla special-match and boss flow

The game already has pieces for "a different kind of fight comes up". A mod can reuse them instead of building new
flow.

| Piece | Where | See |
|---|---|---|
| Treasure Battle special matches: kinds 1..7 with pick rates, their own box rates, and fixed-look opponents from `CS_` sets - the game's own "a different fight after some wins" system | | 03-modes-and-fight-setup.md |
| Ghost Battle's next-fight path | `0x439340` | 03-modes-and-fight-setup.md |
| Arcade's boss loading screens, the boss round call and thunder, holding the intro back | | 02-fight-state-input-and-rounds.md, 04-ui-scaleform-and-screens.md |
| A full-armour boss state (the story bosses' "Story Mode Power Crush") | property 0x8410 | Armour, above |

## Unused characters in the game's files

A search of the pak index for unused fighters found no complete hidden character: no extra character folder, moveset
or voice bank. Names that look like one (`ja4`, `ja6`) are stage props. A fighter the vanilla game does not have
cannot be "switched on"; it has to be built on an existing skeleton and moveset slot (see
10-special-skins-and-new-characters.md and 12-custom-fighter-fight-flow-and-fields.md).

## Game volume options and a mod's own sounds

The game's volume options reach Wwise as game parameters set by wide name on object -1, through the exported
`AK::SoundEngine::SetRTPCValue(const wchar_t *, float, ...)`. Confirmed in game.

| Parameter | Range |
|---|---|
| `Master_Volume` | 0-10 (the option steps) |
| `SE_Voice_Volume` | 0-10 |
| `BGM_Volume` | 0-10 |

They are set when the menus load and on every option step, not before the title screen. A sound a mod plays itself
(e.g. through XAudio2) follows the options with level = master / 10 x effects / 10.
