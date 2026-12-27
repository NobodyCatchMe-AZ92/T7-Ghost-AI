# Fight state, input, round flow, camera, movement

What this covers: where the live fight lives in memory (the two fighter objects, their fields, health, the battle
block), the one function every side's input passes through, the menu input bits, how a round is started and held back,
the camera pipeline, and the game's own root-motion scale. Unless marked otherwise, facts were confirmed in game.

Contents:
- [Fighter objects](#fighter-objects)
- [Fighter fields](#fighter-fields)
- [Health](#health)
- [Battle block and fight globals](#battle-block-and-fight-globals)
- [Fight input](#fight-input)
- [Menu input](#menu-input)
- [Round flow](#round-flow)
- [Camera](#camera)
- [Movement and root motion](#movement-and-root-motion)

## Fighter objects

| Address | What | Notes |
|---|---|---|
| `0x34EA7D0` | live fighter object, P1 | static (not a heap object) |
| `0x34EDE40` | live fighter object, P2 | P1 + `0x3670` |
| `[[0x35037B8] + 8]` | base of a ring of game-state copies | 8 copies, stride `0x1E710`, one copy every 8th frame |
| `0x35037F0` | pose object, P1 | |
| `0x35037E0` / `0x3509090` | motion objects, P1 / P2 | the move timer is at `+0x1D4` in these |

Ring of copies: in each copy the P2 block = P1 block + `0x7840`; a frame counter is at block `+0xA70`; the newest copy
is the one with the highest counter. Copy code `0x7621A0..`, loop `0x7626B7` (instructions at `0x76220B`, `0x7626E5`).
The per-fighter offsets below are the same in the live object and in a ring copy.

Pose functions: `0x76BFA0` turns a pose into bone matrices; `0x73EA30` decodes an animation frame.

## Fighter fields

Offsets into a fighter object.

| Offset | Field | Notes |
|---|---|---|
| +0xDC | character id | not yet filled on the first frame of a fight |
| +0xE0, +0xF4, +0x160 | root motion accumulators | see Movement and root motion |
| +0x1F0 | move timer | |
| +0x218 | current move pointer | |
| +0x2FC | attack damage | |
| +0x329 | attack type (u8) | |
| +0x350 | move id | |
| +0x360 | damage taken | |
| +0x39C | recovery | |
| +0x3D8 | hit outcome | |
| +0x428 / +0x42C | simple state / stun | |
| +0x450 | throw tech | |
| +0x470 | complex state | |
| +0x6C4 | damage percent taken while armoured | NOT the armour flag (`0x7506BA`: damage * it / 100, minimum 1) |
| +0x756 | jump flags | |
| +0x781..+0x787 | rage flags | aura sync fn about `0x722C60` (`+0xC00` written at `0x722CDC` / `0x722DA2`) |
| +0x788 | cancel window | bit `0x1000000` = the frame the fighter can act |
| +0x8E0 | rage effect timer | cycles only while in rage |
| +0xDA0 | next move pointer | |
| +0xDDC | input direction | written by decode_input (also `+0xDD8` / `+0xDE0` / `+0xDE4` / `+0x798` / `+0x8B4`) |
| +0xE10 | button bits read by the intro skip | bit `0x10` = Start |
| +0xE4C | raw held input word | stored every frame (`0x748200`) |
| +0xE70 / +0xE74 / +0xE78 | x / y / z | freeze in some states (juggles): the last grounded spot |
| +0x123C | side | |
| +0x1450 | distance | |
| +0x14CC | facing | |
| +0x14E8 / +0x14F0 | health, encoded (check dword / key qword) | block starts at `+0x14E0`; see Health |
| +0x1508 | health percent 0..100 | derived: rewritten every frame by `0x742C70` |
| +0x1570 | controller type | 0 = human, 1 = CPU (also the Practice dummy); other values exist |
| +0x15B8 | input counter | |
| +0x1610 / +0x1614 / +0x1618 | continuous root position x / height / z | does not freeze like `+0xE70` |
| +0x1A5C | input attack | |
| +0x7780 / +0x7784 | attack startup / startup end | |

Frame advantage = (defender total - defender current) - (attacker total - attacker current).

The health percent offset `0x11E8` found in older TekkenBot-style tables is dead in this build; use `+0x1508`.

More fields, static only (read from the hit and move code; details in 11-movesets-armour-projectiles-models.md):

| Offset | Field | Notes |
|---|---|---|
| +0x220 | move pointer used by the hit and cancel code | cancel list = move `+0x20` |
| +0x1D4 | frame of that move | |
| +0x324 | current hit's damage | taken from the move's hit condition at move start |
| +0x468 | current hit's type | 1 = throw; same source |
| +0x328 / +0x330 | current hit level | encoded like health (decode `0x255A60`) |
| +0x6C0 | armour flag (u8) | |
| +0x6C1 | armour: one hit only | |
| +0x6C8 / +0x6C9 / +0x6CA | armour also absorbs throws / lows / unblockables | |
| +0x6CB | armour effect | |
| +0x6CC | "a throw went through" | |
| +0x6CE | "absorbed a hit" | |
| +0xCE9 | armour lock | |
| +0x668 / +0x66C | limb scale: bone index / percent | |
| +0x12C0 | the incoming hit's data | flag `+0x64` bit 2 = it has its own hit level at `+0x68` (a projectile) |
| +0x12C8 | the incoming hit's attacker | |
| +0x43D | "my hit was armoured" | |
| +0x93C | a value tested by requirements 262-264 | meaning not established |

Requirement 225 compares the controller type `+0x1570` with its parameter.

## Health

Current health is stored encoded, not as a plain number.

| Address / offset | What |
|---|---|
| fighter `+0x14E8` | check dword |
| fighter `+0x14F0` | key qword |
| `0x255A60(check, key)` | decode -> health value; a checksum (`0x2559D0`) must match, else the result is 0 = KO |
| `0x2D0EA0(value, key)` | encode -> the new check dword (the key stays as it is) |
| battle settings `+0xA8` / `+0xAC` | the fight's configured health per side (see 03-modes-and-fight-setup.md) |
| `0x439680` | Treasure Battle's special fights force health 175 |

To set a fighter's health: call the encode function with the wanted value and the fighter's existing key, and store the
returned check at `+0x14E8`. Use the game's own two functions; do not write raw values into the encoded fields.

Scaling a side's maximum health:
- The game writes the bar's maximum at each round's start.
- A new fight writes the same maximum (175) it had before, so "the maximum changed" is not a signal for round 1 of a
  fight. Apply the scaling once per new match as well.
- A much larger maximum than the standard one shows and plays normally; no cap was met.

Detecting a Perfect: the round's winner is at full health at the moment its round-win counter goes up. This matched the
game's own `Play_Perfect` announcer events in every tested match. Not checked: a time-up at full health, a double KO.

Pitfalls:
- Writing the percent at `+0x1508` does nothing: it is recomputed from the encoded value every frame.
- A check / key pair that fails the checksum decodes to 0, which the game treats as a KO.

## Battle block and fight globals

| Address | What | Notes |
|---|---|---|
| `0x34CD4E0` | battle state block | |
| `0x34CD4E0 + 0x8` | round timer | |
| `0x34CD4E0 + 0x14` | round phase | 4 = the fight is on, 5 and up = a round ended |
| `0x34CD4E0 + 0x20` | P1 round wins | |
| `0x34CD4E0 + 0x110` | P2 round wins | |
| `0x34DF530` | rounds to win | set by `0x702950` |
| `0x34DF534` | maximum rounds (2n - 1) | set by `0x702950` |
| `0x34DF550` | stage id of the loaded fight | twin `0x34E9800`; setter `0x702940`; copied at fight set-up `0x25FF20` |
| `0x34E0488` | live CPU level 0..4 | |
| `0x34E048C` | live CPU strength | 0 / 5 / 10 / 17 / 19 |
| `0x379B16C` | UI state | 2 = fight, 3 = after KO / paused |
| `[0x34D6C00]` | 8-byte pointer, != 0 exactly while a result menu is up | Read all 8 bytes: up to v2.0b the mod tested only the upper half (`0x34D6C04`), which is always 0 when the game's memory lies below 4 GB (Linux / Proton). |

Pitfall: the stage id globals change only AFTER the level files have been looked up. A mod that wants to change which
stage loads cannot do it by watching these (see 06-stages.md).

## Fight input

**decode_input = `0x747F50`** `(Player *rcx, int side edx, u32 held r8d, u32 pressed r9d)`.

Every side's input - human AND CPU - passes through it once per frame. It is the hook point to read inputs or to
inject them (replace `held` / `pressed` before calling the original). It writes the fighter's input direction
(`+0xDDC` and the neighbouring fields listed above).

Its caller `0x743060` builds `held` / `pressed` from several providers (`0x75C8F0`, `0x7927D0`, `0x75C620`, `0x7447E0`,
`0x748F00`, `0x712020`, `0x747520`). Both words are zeroed when `0x75B230(player)` returns true.

The raw held word is also stored in the fighter at `+0xE4C` every frame (`0x748200`).

## Menu input

Bits used by the UI's own input readers:

| Bit | Meaning |
|---|---|
| `1` | Up |
| `2` | Down |
| `4` | Left |
| `8` | Right |
| `0x1000` | Confirm |
| `0x2000` | Cancel |

Generic checks: cancel `0x2C3E90`, confirm `0x2C3ED0`. Slot-based readers: `0x3ED510` / `0x3ED5F0(input object, &bits,
slot)` (the controller slots are described in 03-modes-and-fight-setup.md).

The readers are shared by all screens. To filter or feed the input of ONE screen, hook the reader and test the return
address: each screen calls it from its own code.

| Screen | Return addresses |
|---|---|
| Stage Select | held `0x52E0FB`, pressed `0x52E111`, confirm check `0x52E3A5` |
| Offline menu | `0x4D0941`, `0x4D09BB`, `0x4D0DF1`, `0x4D0E50` |
| Item notice | confirm `0x54460F` |
| Character Select | `0x484478`, `0x484482`, `0x484864`, `0x484878`; back checks `0x48736F`, `0x4873B2`, `0x4873E0` |

Pitfall: a keyboard-only player has no pad. A screen a mod draws itself must read XInput AND the keyboard itself.

## Round flow

| Address | What |
|---|---|
| `0x6E4490` | battle phase function (takes the phase to enter) |
| `0x6E4A15` / `0x6E4A1E` | CPU-only jumps inside it; the mod skips them to let a round end normally |
| `0x6E9A40` | next-round function |
| `0x6E9ADC` / `0x6E9AE5` | jumps inside it; the stage's floor break (Devil's Pit) is decided there |
| `0x6E7950` | intro / win-pose skip (see 03-modes-and-fight-setup.md) |

In a Treasure-Battle-based mode Devil's Pit's floor never broke until the jumps in `0x6E9A40` were patched.

Holding the intro back (for a longer black screen, or a screen of the mod's own before the intro):
1. Hook `0x6E4490`.
2. After a fight has loaded, the game asks ONCE for phase 1 (the intro) through `0x6E4490(1)`. It was seen coming from
   phase 39, not only from phase 8. Drop that call.
3. The game now waits on a fully loaded fight. Make the dropped call yourself when ready.

Phases 1 / 3 / 4 mean the intro is running or is over.

Pitfall: if the dropped call is never made, the game stays stuck on the loaded fight.

Round messages and the lifebar HUD: see 04-ui-scaleform-and-screens.md.

## Camera

A camera view is a 0x38-byte slot in .data: eye, look-at, up, fov (default 65).

| Address | What |
|---|---|
| `0x6E2030(dst, src)` | view setter; about 40 views a frame; callers `0x6F43A4`, `0x6E20EF`, `0x6F44DC` |
| `0x34DE6F0` | stage 1: the smoothed battle camera |
| `0x34DE900` | stage 2: stage 1, or a cinematic (Rage Art) blended in |
| `0x34DE4F0` | stage 3: stage 2 plus hit effects = the rendered view; twin `0x34DE530` |
| `0x6F1F40` | round-start camera: copies the final view, recomputes the look-at from the fighters |
| `0x72BCB0` | look-at from the fighters (used by `0x6F1F40`; readers `0x6F2230`, `0x6F2245`, `0x6F2272`, `0x6EEE1E`) |

Hit effects in stage 3: heavy moves take the fov from 65 to 35..45 over about 4 frames with a slight dolly; slow-motion
KOs zoom.

Pitfall: writing a view slot from outside has no effect - every view is recomputed within the frame. Hook the setter
`0x6E2030` and change `src` (select the view by `dst`).

## Movement and root motion

Root motion = the movement a move's animation gives the fighter.

| Address | What |
|---|---|
| fighter `+0x160`, `+0xF4` | root motion accumulators; the player update (called from `0x766551`) has 10 writers of them |
| `0x76A03E` | copies `+0xE0..+0xE8` to `+0xF4..+0xFC` |
| `0x798246` | collision: adds pushes to `+0x160` and `+0xE0` |
| `0x7663A6` | samples the motion every frame into a buffer |
| `0x6E73C0(buffer, player)` | the game's own root-motion scale; 13 callers |
| `0x758C80` / `0x758CA0` | its horizontal / vertical factor |
| `0x717750` | move properties (cases `0x71D0F4` / `0x71D14C`); property id `0x81BD` = power crush with a percent |

To change how far a move travels (for example backdash or sidestep distance), hook `0x6E73C0` and scale there. Patching
the ten writers one by one is not needed.
