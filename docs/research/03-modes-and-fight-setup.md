# Game modes, scenes and fight set-up

What this covers: the globals that say which mode the game is in, how to request a scene, the objects that hold a
fight's settings (characters, stage, rounds, health, options), Treasure Battle's fight chain, and a how-to for an
offline VS fight in which one side is played by the CPU or by a mod's own AI, including the controller-slot system and
the select screens that get in the way. Unless marked otherwise, facts were confirmed in game.

Contents:
- [Mode globals](#mode-globals)
- [Requesting a scene](#requesting-a-scene)
- [Battle settings object](#battle-settings-object)
- [Game Options object](#game-options-object)
- [Player infos](#player-infos)
- [Treasure Battle](#treasure-battle)
- [VS / Team Battle flow](#vs--team-battle-flow)
- [Controller slots](#controller-slots)
- [A CPU / AI-driven side in VS Battle](#a-cpu--ai-driven-side-in-vs-battle)

## Mode globals

| Address | What | Values |
|---|---|---|
| `0x34D67A8` | game mode (twin at `+4`) | 0 menus, 1 online, 2 practice, 3 replay playback |
| `0x34D67B0` | battle type; also the Offline menu's sub cursor | 0 Arcade, 1 Treasure Battle, 2 VS, 3 Practice |
| `0x34D5B50` | flow mode global (a different numbering) | 3 Arcade, 5 VS; 0x19 / 0x1A also exist (not identified) |
| `0x3447820` | Practice: the dummy is CPU | 0 / 1 |
| `0x3447834` | Practice: CPU difficulty | 0..4 (4 = Ultra Hard) |

## Requesting a scene

`0x20FFB80(mgr, scene)` with `mgr = [0x34D5B58]` requests the next scene (it sets `[mgr + 0x80]`).

| Scene | What |
|---|---|
| 4 | Character Select |
| 5 | issued by one of the game's own flow steps; purpose not identified |
| 1, 2 | others, not identified |

Recipe: call the fade `0x2AAD40(1)`, wait 2 frames, then make the request.

## Battle settings object

The object that holds the next fight's set-up. Get it with: virtual call `+0x10` on `[0x34CE030] + 0x460`, then
virtual call `+0x10` on the result.

| Offset | Field | Setter |
|---|---|---|
| +0x0 | mode | |
| +0xC / +0x10 | character, side 0 / 1 | `0x2C8B90` |
| +0x14 | stage (name string at `+0x18`) | `0x2C8BD0` |
| +0x9C | time | |
| +0xA0 | rounds | `0x1810EE0` |
| +0xA8 / +0xAC | health, side 0 / 1 | |
| +0xB8 + side * 0x460 | costume block | see 07-characters-customization-and-unlocks.md |

To know which characters a fight will have, read them here. The fighters' own character id (fighter `+0xDC`) is not
yet filled on the first frame of a fight.

## Game Options object

`[0x34CE450]`.

| Offset | Field | Notes |
|---|---|---|
| +0xA1DC | Arcade difficulty (int) | 4 = Very Hard, 5 = Ultra Hard |
| +0xA1E0 | rounds | read by VS set-up `0x3E2C30` |
| +0xA1E4 | time limit | read by VS set-up at `0x3E6924` / `0x3E693A` |
| +0x3E0F0 | language index | language code via `0x2AFDD0(index, 0)` |
| +0x2BA8 + char * 0x28C | the player's own costume choice per character | |

Pitfall: read the options only after the game has loaded them. A snapshot taken right at start-up is mostly zeros.

## Player infos

List object at `[0x34D55A0]`.

| Address / offset | What |
|---|---|
| `0x3CDA60(infos, id)` | find an info; id 0 = CPU, 1 = player (VS uses infos 1 and 2 for the two sides) |
| `0x3CD6A0` | set character |
| `0x3CD750` | set stage |
| `0x3CD690` | set costume slot (info `+0xC0A8`) |
| `0x3CD720(info, side)` | set the info's side |
| info `+0x68` | the info's side |
| info `+0x14` | last character |
| info `+0xC298` | custom costume |
| `[[0x34D55A0] + 0] + 8` | "match" data, including `+0x11C` the opponent name |

## Treasure Battle

| Address | What |
|---|---|
| `0x439340` | next fight; switches on the fight type through the jump table at `0x4393E2` |
| `0x439740` | its caller; reads the same fight type |
| `0x43AA10` | ranked-ghost fight (fight types 0 / 4 / 5 / 6) |
| `0x439C90` | apply a ghost record (called from `0x43AA10`) |
| `0x439F20` | special list (fight type 1) |
| `[0x34CEA10]` | ranked ghost list: 8 tiers, a vector at `+0x40 + tier * 0x18`, 0x40-byte records |
| `0x2F45A0` | opponent name setter |
| `0x53CFD0` | result handler: turns the dialog answer into an action at `[obj + 0x31]` |

Fight type 2 = a fixed character (id 0x1B); 7 = other. Treasure Battle is a good base for a mod's own series-of-fights
mode: it already loads fight after fight and has a result dialog.

## VS / Team Battle flow

| Address | What |
|---|---|
| `0x3F4870` | VS / Team Battle flow |
| `0x3FA310` | pause / result handler |
| `0x30F6F0` | the result window's answer (return address in the handler: `0x3FA42C`) |
| `0x3FA39F` | handler: maps controller slot 2 to the loser before the result window |
| `0x3FA4AE` | handler: leaves for the main menu |
| `0x3FA505` | handler: sets Simple Select `+0x641 = 1` right after creating it |

## Controller slots

The menus and select screens do not read devices directly. They read numbered controller SLOTS, and a map says which
controller feeds which slot.

| Address / offset | What |
|---|---|
| `[0x34CE510]` | input system |
| system `+ i * 0xB0` | slot record i: `+0x94` held, `+0x98` previous, `+0x9C` pressed, `+0xA0` repeat |
| `[system + 0x60]` | slot -> controller map (4 ints); device state blocks at map `+0x114 + dev * 0x14` |
| `0x2C5340` | input task: fills the slot records each frame from the map |
| `0x2C21E0(map, reading on)` | fills the device state blocks |
| `0x2BFEE0(map, slot, controller, swap)` | writes one map entry |
| `[0x34D5B78]` | input object used by the menu readers |
| `0x3ED510` / `0x3ED5F0(input object, &bits, slot)` | menu readers |
| `0x3ED6F0(input object)` | reset: default bindings and the slot map back |
| `0x3ED170(bindings, class, port, i, j, -1)` | un-assign one device entry; bindings = `0x2C3130()` |
| `0x2C4840(sys, class)` | device class object (counts from its vtable `+0x50`, `+0x58(port)`, `+0x60(port)`) |

**Slot 2 is the menus' controller.** Stage Select reads slot 2 (`0x52E0F6`), so does the Side Selection screen.

Map values read live: menus and Arcade `(0, 1, 0, 0)` - every press is visible on slots 0, 2, 3. Two-player VS
`(0, 1, 1, 0)`.

The game calls the reset `0x3ED6F0` when leaving for the main menu, each time followed by the main menu's scene
request: at `0x3FA4AE` (VS result window), `0x3FB34D`, `0x30F672`, `0x528C34`; also `0x3E8600` (context not checked).
A mod can hook it to learn that a mode run is over.

## A CPU / AI-driven side in VS Battle

Offline VS Battle is built for two humans. This section shows what decides who controls a side and what must be
handled to play it alone against the CPU, or against an AI that a mod feeds through decode_input (see
02-fight-state-input-and-rounds.md). Working code is in the mod's public source.

### What decides who controls a side

The fighter's **controller type**, fighter `+0x1570`: 0 = human, 1 = CPU.

Writing `+0x1570 = 1` once per match on a side is enough: the game's own CPU plays that side for the whole match. The
game never writes it back. A mod's AI can drive the same side on top by replacing the inputs in decode_input.

CPU strength: the live level `0x34E0488` (0..4) and strength `0x34E048C` (0 / 5 / 10 / 17 / 19). A mod can write the
level from the Arcade difficulty (options `+0xA1DC` minus 1). Not established: whether VS sets the level itself.

The fight is the easy part. The work is in the screens around it, which all assume two controllers.

### Character Select

Select object; per-side blocks at `+ side * 0x440`.

| Offset / address | What |
|---|---|
| select `+0x158` | 1 = the other side is picked after the first (Practice's dummy) |
| select `+0x159` | 1 = each side reads its own controller slot (VS); 0 = both read slot 2 |
| select `+0x169` | VS: run Controller Setup at the start |
| select `+0` / `+1` | Controller Setup: player 1 / 2 registered; `+4` / `+8` = prompt phases |
| side `+0x4FC` | the side has a player; a side without one is not processed |
| side `+0x4FD` | the side's CPU cursor was started |
| side `+0x4FE` | the side confirmed |
| side `+0x1E8` / `+0x200` | big portrait / name clips |
| `0x4841E0(select)` | controller reset at the start of VS's select (called from `0x4805FF`) |
| `0x47F430(select)` | Controller Setup prompt, called every frame at `0x4819CA` while `+0x159` is set |
| `0x47FC90(select, ctx, side)` | start a side's CPU cursor (call at `0x481D5E`, once the other side confirmed) |
| `0x47E090(select, side)` | display call: shows the side's portrait and name (call at `0x481CE5`) |
| `0x480B70` | start-up: waits for a side's player flag |
| `0x480930` | start-up: hides the side clips |
| `0x481A56` | frame loop: skips a side without the player flag, before everything else |
| `0x481E47` | leave check |
| `0x4842F4` / `0x484314` | map slots 0 / 1 |

Practice's values: `+0x158` = 1, `+0x159` = 0, P2 `+0x4FC` = 0.

**Controller Setup.** VS's Character Select resets the controllers when it starts: `0x4841E0` un-assigns every device
entry (`0x3ED170`, looping over classes 0..1), then maps slots 0 / 1 to controllers 0 / 1. After that `0x47F430` shows
"Player 1 / 2: press the button on your controller" (`ControlerSetup_mc`) and gives the first device that presses
controller 0, the second controller 1. Until then no device drives anything.

The side's player flags (`+0x4FC`) are set from outside the select, after its controller reset.

### Recipe

1. Decide the player's side before entering VS (a mod's own menu; the game's Side Selection cannot be used, see
   Pitfalls).
2. Hook `0x4841E0` and `0x47F430`: assign every device to the player's controller, mark Controller Setup as done, and
   switch the select to the Practice flow: `+0x158` = 1, `+0x159` = 0, CPU side `+0x4FC` = 0. The player then picks
   both characters in turn with one controller.
3. Hook `0x2BFEE0` and keep slot 2 on the player's controller for as long as the mode runs.
4. Answer the two `0x3CDA60(list, 0)` lookups of the CPU cursor (preview `0x485979..0x485AD9` and cursor start
   `0x47FC90`, at `0x47FD72`) with the CPU side's VS info (info 1, or info 2 for side 1). Without this the CPU's
   picked costume is lost, see Pitfalls.
5. In the fight, hold the CPU side's `+0x1570` at 1. Optionally write the CPU level and feed an AI through
   decode_input.
6. Result window: because of step 3 the player drives it whoever lost.
7. Simple Select from the result window: keep VS's own screen and route the player's buttons to the CPU's panel once
   the player's panel is decided (see Simple Select below).
8. End the run in a hook on the reset `0x3ED6F0`.
9. If Character Select is reached again from the result window ("Character Select"), it has `+0x169 == 0` (no
   Controller Setup). Run the step 2 set-up there too, without marking the Controller Setup bytes; otherwise both
   cursors come up as in two-player VS.

### The result window

VS's result handler `0x3FA310` maps slot 2 to the LOSER's controller before the window:
`0x2BFEE0(map, 2, winner == 1 ? 0 : 1, 0)` at `0x3FA39F`. That is why the loser drives the window in a normal VS
match. With a CPU side the window waits for player 2's controller whenever player 2 lost, so a one-player mode must
drive it: keep slot 2 on the player (recipe step 3).

A "rematch on another stage" option can be built by writing a new stage into the battle settings and the player infos
and into the flow at `+0x9A` before the rematch.

The game's native list window (used for such option rows): the live cursor row is `+0xE4` (its mover `0x2C42D0`, call
at `0x49D28B`); `+0xB4` is NOT the cursor. Input getters `0x49D480` / `0x49D540`: when `+0xE0 == 0` they read slot
`+0xA0` (or slots 0 | 1 when `+0xF1` is set), else another input object at `[+0x90]`.

### Simple Select

The quick character / costume change reached from the result window is its own class.

| Address / offset | What |
|---|---|
| `0x3F25B0` | creates it (size 0xD78, constructor `0x476780`) |
| `0x478430(obj, ctx)` | its task |
| `0x479C10` | panel input |
| `0x476000..0x47E090` | the class's code range (for return-address tests in the menu readers) |
| obj `+0x640..+0x643` | constructor values 0, 0, 1, 1 |
| obj `+0x640` | 1 = sequential pick, as in Practice |
| obj `+0x641` | 1 = each panel reads its own controller: panel k reads slot k (`0x478AC0`); 0 = slot 2 |
| obj `+0x642` | the CPU's row |
| obj `+0x650` | its own Controller Setup (off) |
| obj `+0x5D8` | done |
| obj `+0x670` | cancelled: back to the result window (a new window is built) |
| obj `+0x688 + k * 0x378` | panel block k |
| panel `+0x256` | 1 = decided |
| panel `+0x220` | position in the character window |
| panel `+0x224` | set to -1 on Cancel |
| panel `+0x259` | 1 = the character window is open (set at `0x47A8B6` by Confirm on the Character row) |
| panel `+0x25C` | the panel's character |
| `0x47C1A0(obj, panel)` | draws the character window each frame |
| `0x47C010` | refresh (call at `0x478EAE`) |

Character window: the task's loop at `0x478AB0` steps `+0x220` with up / down. Confirm (`0x2C3ED0` at `0x478BE0`)
keeps the position. Cancel (`0x2C3E90` at `0x478D1E`) puts it on the FIRST list entry whose character is `+0x25C`
(loop `0x478D42..0x478E36`), then sets `+0x224 = -1` and refreshes.

### Intro and win-pose skip

`0x6E7950(f1, f2)` decides whether Start skips an intro or win pose. It needs every fighter's `+0x151C == 0`, then goes
by the controller types `+0x1570`:

| P1 / P2 type | Result |
|---|---|
| 1 / 1 (both CPU) | no skip possible |
| 0 / 0 (both human) | each side's own `+0xE10` bit `0x10` (Start) skips; a human side without a controller cannot |
| exactly one human | that fighter's Start skips for both |

For a fight where both sides are AI-driven but the viewer should still be able to skip and pause: keep one side at
type 0 and feed its inputs through decode_input, and keep the other at type 1.

### Pitfalls

- **The game's Side Selection screen cannot be used inside VS.** The pre-select step skips it in VS; forcing it shows
  the screen, but it reads slot 2, which gets no input at that point (Controller Setup has not run). The step's
  coroutine then waits forever and the game must be closed. Details below.
- **Result window stuck.** With a CPU side, the window waits for the loser's controller. Keep slot 2 on the player.
- **CPU side's costume lost.** While a side's CPU cursor runs (`+0x4FD`), the preview and the cursor start write the
  costume slot, custom costume and character into **player info 0**, but VS's fight takes them from infos 1 / 2.
- **Simple Select with the constructor's values** (`+0x641 = 0`, `+0x640 = 0`): one controller moves both panels at
  once and the CPU panel's pick does not reach the fight.
- **Simple Select Cancel and entries that share a character id.** Cancel in the character window jumps to the first
  list entry with the panel's character id. If a mod adds a second entry with the same id (for example a skin entry
  that reuses its base character's id), backing out on it lands on the base character's entry; restore the entry
  after the Cancel.
- **A side without the player flag is not drawn.** The frame loop skips it before the display call, so its big
  portrait and name stay hidden (they are hidden at start-up); show them yourself if the mode needs them.
- **Fighter `+0xDC` on the first fight frame** is not filled; take the characters from the battle settings.

### Background: the Side Selection step

Static, with the forced-screen behaviour confirmed in game.

| Address | What |
|---|---|
| `0x3FD6E0(flow, ctx)` | the select chain (referenced by the flow constructor `0x3FCFC0`; global `0x34D5B90`) |
| `0x3FDAC0`, `0x3FD440`, `0x3FD790`, `0x3FD110`, `0x3FD910` | the chain's steps, in order |
| `0x3FD790` | the pre-select step: creates the Side Selection task, then hands out the sides |
| `0x3FCDE0` | creates the task (constructor `0x515680`, state function `0x515750`) |
| `0x3FD7F3` | `cmp eax, 5; je`: the VS check (the `je` is at `0x3FD7F6`) |
| `0x3E6C64` | VS start: maps slot 2 to controller 1 (from `0x3E2074` / `0x3E15C7`) |

The Side Selection screen is `SW_UI_PlaySideSelect`. The pre-select step creates its task unless flow `+0xA0 == 2`, or
the flow mode global `0x34D5B50` is 5 (VS) or 0x19 / 0x1A, or player info 1 `+0xC == 7`. Flow `+0xA0` is 0 on the first
select and 1 when coming back. After the task the step writes the sides with `0x3CD720(player info, side)` into info
`+0x68` (Arcade: info 1 = the chosen side, info 2 = -1). The task reads its input with the menu readers on slot 2.
