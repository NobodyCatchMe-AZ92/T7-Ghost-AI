# UI: Scaleform movies, dialogs, menus and the game's screens

What this covers: how Tekken 7's Flash (Scaleform GFx) user interface is reached from a DLL mod - calling into a
movie, reading from it, opening the game's own dialogs, adding menu rows - and, screen by screen, the functions,
objects and fields of Character Select, Stage Select, the result screens, the treasure-chest and notice windows, the
tournament screens, the pause menu and the HUD. The last section explains the order in which the HUD movies and the
fighters are drawn.

## Contents

- [How the UI is built](#how-the-ui-is-built)
- [Ways to change a native menu](#ways-to-change-a-native-menu)
- [Calling into a movie](#calling-into-a-movie)
- [Reading from a movie: GFx values](#reading-from-a-movie-gfx-values)
- [How the game spawns a screen (task lists)](#how-the-game-spawns-a-screen-task-lists)
- [Dialogs (Yes / No windows, result menus, prompts)](#dialogs-yes--no-windows-result-menus-prompts)
- [Adding or renaming menu rows](#adding-or-renaming-menu-rows)
- [Character Select](#character-select)
- [Stage Select](#stage-select)
- [Result screens and the end of a match](#result-screens-and-the-end-of-a-match)
- [Treasure chests](#treasure-chests)
- [Item notices (unlock and money windows)](#item-notices-unlock-and-money-windows)
- [Online Tournament screens, chat box, button guide](#online-tournament-screens-chat-box-button-guide)
- [Arcade's boss screens](#arcades-boss-screens)
- [HUD and its textures](#hud-and-its-textures)
- [Render order: the HUD and the fighters](#render-order-the-hud-and-the-fighters)

## How the UI is built

- The UI is Scaleform GFx: Flash movies written in **ActionScript 3**, run through a custom Unreal Engine 4
  integration (the engine's ScaleformUI plugin). The exe has 17 Scaleform exports; none of them is the Movie API, so
  every function below was found by reverse engineering.
- Each movie is a uasset in the paks: `/Game/UI_common/flash/SW_UI_<Name>/SW_UI_<Name>`. A `*_P.pak` in
  `TEKKEN 7\TekkenGame\Content\Paks\~Mods` can override it.
- The game's C++ code drives a movie through a small set of wrapper functions (gotoAndPlay, Invoke, set text, replace
  image). Almost every screen is built from C++ data this way, not fixed inside the movie.
- Movies talk back to C++ through Flash's `fscommand` / `ExternalInterface.call`:

| Address | What | Notes |
|---|---|---|
| `0x1F59742`, `0x1F59D44` | FSCommand dispatch (the AS `getURL("FSCommand:...")` path) | calls the movie's handler |
| `[movie+0x238]`, virtual slot 1 | the movie's FSCommand handler | `(handler, movie, command, args)` |
| `0x2EDA030` | string next to the ExternalInterface path | used at `0x1F1C723` |
| `[0x34D6C00]` | 8-byte pointer, != 0 while the end-of-match result menu is up | its cursor lives in the movie, not in the exe's data |

## Ways to change a native menu

| Way | How | Trade-off |
|---|---|---|
| Overlay | draw the mod's own menu over the native one, hook the input, script the presses the game needs | needs no game files; never looks fully native |
| Runtime Scaleform | call the movie through the game's wrappers (next section): set texts, replace images, queue Invokes, create clips; intercept the game's cursor / confirm code | native look, no extra file; one wrong call can crash the UI |
| Pak mod | extract the movie from the paks, edit it in a Flash editor (JPEXS FFDec), let new entries send new FSCommands that the DLL catches | native look; a second file to ship, and an edited movie replaces the whole original |

The cheap first step for the last two is the same: log what the screen does while it is used. A logging hook on the
wrapper functions below (clip path, label, text, sound names) is the fastest way to learn a screen; working code is in
the mod's public source. It shows at once whether a menu is built from C++ data (then runtime calls can change it) or
fixed in the movie (then a pak is needed).

## Calling into a movie

The game calls a movie through 19 wrappers (`0x452E40..0x459A30`) that take a movie WRAPPER object. All of them resolve
a clip path with `0x451780(wrapper, std::string *)`.

| fn | What |
|---|---|
| `0x453950`, `0x453AE0` | gotoAndPlay (path, label) |
| `0x453C70` | deferred gotoAndPlay |
| `0x453E70`, `0x454000`, `0x454190` | gotoAndStop |
| `0x450EB0(wrapper, method, Value *, argc)` | Invoke now (ends in the movie's Invoke `0x1DBFDC0`) |
| `0x450F90` | Invoke QUEUED behind the game's other UI commands (command type 0xF, the arguments are copied) |
| `0x450DE0` | Invoke with a return value |
| `0x450C50` | call with no arguments |
| `0x458020(wrapper, var, lang, text, 0, 0, 0x400)` | set a text variable to raw text |
| `0x458250` | text setter used for the button guide's `$Text` |
| `0x4570E0(movie, var, key, ...)` | set a text variable by text-table key |
| `0x458370`, `0x458380(wrapper, texture, "Rep_<name>")` | replace an image resource by name ("ReplaceImages") |
| `0x454D80` | load a UI texture by name (used by the notice window for `CUS_GAU_LIFE/<thumbnail>`) |
| `0x452E40` | GetTextWidth |
| `0x456D10` | SetColor |
| `0x4590F0`, `0x459320`, `0x459A30` | clip X, Y, scale setters (used for the HUD) |
| `0x459550` | hide a movie (this also pauses it - see Pitfalls) |
| `0x459800(wrapper)` | apply the HUD scale / position setting (see HUD) |

Other calls:

| Address | What |
|---|---|
| `0xF42E80([wrapper+0x50])` | returns the GFx movie of a wrapper |
| `0x1DBEE10(movie, Value *, path)` | GetVariable |
| slot `0x170` of `[movie+0x18]`'s vtable (`0x20C1810`) | Movie::CreateObject |
| `0x4D9190(manager, path)` | load a movie; manager = `[0x34D67D8]` |
| `[0x34D67D8]` `+0x28..+0x30` | the movie manager's vector of entries; an entry starts with the std::string asset path |
| `0x441270(sound manager 0x440D10, ...)` | play a UI sound |
| `0x333D90` | text-table lookup by key (see 05-files-paks-tables-saves-sound.md); every UI label by key goes through it |

Adding a clip at run time: CreateObject makes a new instance of one of the movie's linkage classes (for example
`SW_UI_StageSelect_fla.ThumbPanel_mc_33`); then SetMember its name and call the parent's `addChild`.

Pitfalls:

- Immediate Invoke vs the game's queue: when the game queues its own commands for a clip, an immediate call runs first
  and is then overwritten. Use the queued Invoke `0x450F90` in that case.
- A clip that a timeline is animating must not be written by script during the animation. A position write is
  overwritten; other writes can take the clip out of the animation for good (it stays at alpha 0). Move the clip's
  PARENT (which is not animated) instead.
- Hiding a movie with `0x459550` pauses it; its queued commands then run later and override the mod's. To hide a movie
  that must keep running, scale `_root` to 0.
- A movie that the game rebuilds comes back visible at its own scale. Anything hidden by a mod must be hidden again
  (a 0.5 s repeat was enough).

## Reading from a movie: GFx values

GFx Value (Scaleform 4 layout):

| Offset | What |
|---|---|
| `+0x10` | object interface pointer (for object values) |
| `+0x18` | type: 3 int, 4 uint, 5 number, 6 string; bit 6 set = managed |
| `+0x20` | data |

Object interface (vtable of `[value+0x10]`):

| Slot | What |
|---|---|
| `+0x10` | release |
| `+0x20` | GetMember |
| `+0x28` | SetMember |
| `+0x30` | Invoke |
| `+0xD8`, `+0xE0` | GetDisplayInfo, SetDisplayInfo |

DisplayInfo fields: x `0x00`, y `0x08`, xscale `0x18`, yscale `0x20`, alpha `0x28`, visible `0x30`.

Pitfall: GetMember("name") returns a managed string node, not a `char *`.

## How the game spawns a screen (task lists)

Most screens are objects made by a **factory(task list, &data)**. The factory allocates with the game allocator
`0x9C9D70`, runs the constructor and registers `{exec, obj}` in a task list. The object's coroutine then loads its
movie, plays, finishes and is removed.

| Address / field | What |
|---|---|
| `0x9C9D70` | the game's allocator |
| `obj+0x20` | != 0 once the movie is loaded |
| `0x4EE590`, `obj+0x23 = 1` | play |
| `obj+0x24` | finish request |
| `obj+0x21`, `obj+0x22` | finished / done |
| `0x556440(task list, obj)` | remove the object from its task list |
| `[0x34D5B90]` (vtable `0x27DE610`) `+0x50` | a task list that exists on the main menu: the CCharacterSelect owner's. The same object exists on the Ghost Battle result screen |
| `0x2865750` | vtable of the task-container class |
| `0x24DCD0` | std::string destructor the factories run on their data block |

Pitfalls:

- Close a screen the game's way: set `+0x24` (finish), wait for `+0x22` (done), then call `0x556440`. Removing it at
  once leaves the movie loaded.
- A data block handed to a factory is TAKEN by it; the factory destroys the strings inside. Strings must be in the
  game's std::string layout with a buffer from the game's allocator `0x9C9D70`. A string from the mod's own heap
  crashed.

## Dialogs (Yes / No windows, result menus, prompts)

The dialog class:

| Address | What |
|---|---|
| `0x49D600(dialog)` | open / build; called from the dialog update when the countdown at `dialog+0xB8` ends |
| `0x49F010` | cursor |
| `0x49F120(dialog, index)` | plays "Decide" on a button (visual only) |
| `0x49D2F4`, `0x49D39C` | input code |
| `0x49D373` | cursor move |
| `0x49D1E3` | the update skips input while the dialog's timer > 0 |

Buttons are set by a queued Invoke with ("Button_L" / "Button_S" / "None", n); labels go through `0x458020`.

Callers hold a dialog HANDLE (`handle+0x20` = the dialog). Its methods are at `0x2A15xx..0x2A1Bxx`:

| fn | What |
|---|---|
| `0x2A1890` | selected index (`dialog+0xE4`) |
| `0x2A18C0` | decided (`+0xEA`) |
| `0x2A18B0` | reads `+0xE9` |
| `0x2A16D0` | reads `+0xE5` |
| `0x2A19A0` | set the index |
| `0x2A1840`, `0x2A1880` | set / clear `+0xEB` |
| `0x2A1AC0`, `0x2A19B0` | set text by key (for example "stesel_msg_012") |

Who reads a dialog:

| Address | What |
|---|---|
| `0x53D0A9` | the Treasure result menu owner reads its dialog here |
| `0x4F56A3` | the pause menu reads its dialog here (handler `0x4F56B0`) |

Facts about the result window as a dialog:

- Its message line (`DT_Message_mc`) can carry a question with Yes / No rows.
- To change the rows of an open window: SetButtonType, then replay "Start" about 300 ms later.
- Text key `prc_625` = "Return to Character Select?".

## Adding or renaming menu rows

Renaming: labels are set by text-table key, so a row is renamed by answering the key lookup (`0x333D90`) with other
text, or by a pak that overrides the text table or the movie's text. See 05-files-paks-tables-saves-sound.md.

The Offline menu (the main menu's sub-menus):

| Address | What |
|---|---|
| `0x4CE740(menu)` | builds a sub-menu panel |
| `0x4D0941` | return address of the main level's cursor call |
| `0x4D09BB` | return address of the main level's confirm check |
| `0x4D0DF1` | return address of the Offline list's cursor call |
| `0x4D0E50` | return address of the Offline list's confirm check |
| `0x34D67B0` | the battle type; the Offline sub-menu's cursor IS this value |
| `0x34D6780` | the info bar object |

Recipe that works for extra Offline entries: draw the extra rows into the game's own list, and intercept the cursor
and confirm results at the return addresses above (the extra rows get cursor values the game does not know, so the
mod must handle the confirm itself). Confirmed in game with three added modes.

The pause menu:

| Address | What |
|---|---|
| `0x4F6D50` | opener |
| `0x4F5AA0(pause)` | builder; picks the item list by the pause TYPE `[pause+0x458]` |
| `0x4F696C` | the table of 9 item lists, indexed by type; type 4 = Treasure Battle / Ghost Battle |
| `0x4F3F20` | row -> item id (`+0x474` row -> `+0x460` id) |
| `0x4F56B0` | handler (dialog read at `0x4F56A3`) |

Pitfall: `0x4F4DB0` is NOT the pause input.

Menu input, for every menu: the menu input manager `[0x34D5B78]`; held / repeat bits `0x3ED510`, pressed bits
`0x3ED5F0` (171 callers - every menu reads through these two).

## Character Select

The full screen:

| Address | What |
|---|---|
| `[0x34D5B90]` | owner (CCharacterSelect) |
| `0x47E090` | side function |
| `0x484350` | input handler |
| `0x4872E0` | back function |
| `0x488F52` | reads the input manager with player 2 for the P2 side |
| `0x34CE810` | selection manager |
| `0x34D65B8` | grid width |
| `0x3438470` | the exe's character code table (character id -> "PAU", "LAW", ...) |

- Picking more than one character per side (team modes) works by re-opening a side's pick after its confirm.
- Practice leaves Character Select right after P1's pick unless the dummy's pick is kept.

**Simple Select** (`SW_UI_CharacterSelect_Simple`) is the small "change character" screen of the pause menu. It can be
created anywhere a task list exists, which makes it a ready-made character + costume + side picker.

| Address | What |
|---|---|
| `0x3F25B0(owner+0x50, ...)` | creates it (a 0xD78-byte object); called from the pause handler `0x3FA310` and from `0x3F6CB0` |
| `0x476780` | controller constructor; state machine at `obj+0x20` |
| `[0x34D60F8]` | the newest Simple Select object |
| `0x478430` | state function; loads the movie at `0x478473`; movie wrapper at `obj+0x40` |
| `0x47C010(obj, panel)` | character refresh |
| `0x47C5F0(obj, panel)` | side refresh (texts `chasel_msg_012` LEFT / `chasel_msg_013` RIGHT) |
| `0x479D8F..0x47A91C` | row input handler; left `0x479E2D`, right `0x479E76` |
| `0x47C04E` | a character change resets the costume slot here |
| `0x476580(map, &it, &pos)` | list-entry lookup; entry `+0x28` = character id |
| `0x556440` | destroys it (see the task-list section) |

Simple Select object fields:

| Field | What |
|---|---|
| `+0x25C` (`+0x260`) | character id |
| `+0x23C` (`+0x240`) | customized costume slot |
| `+0x218` (`+0x21C`) | side |
| `+0x200` | row cursor |
| `+0x220` | list position; `+0x224` = the position shown. Set `+0x224 = -1` to force a refresh |
| `+0x248` | size of the costume list |
| `+0x5D8` | done |
| `+0x670` | cancelled |
| `+0x678` | map of list entries (size at `+0x680`) |

## Stage Select

The stage tables (records, art codes) are in 06-stages.md. This is the screen.

| Address | What |
|---|---|
| `0x52D840` | set-up / state function: loads the movie, builds the per-stage entries, then loops |
| `0x52F060(obj, ctx)` | cursor refresh. First call about 65-80 ms after the movie appears; the first input is read about 1.06 s in |
| `0x52EE98` | fills the grid thumbnails |
| `0x52F22A..` | fills the preview images on a cursor move |
| `0x52E9FC` | the Random cell's cycling picture |
| `0x52E0A9` | reads the row limits, three rows unrolled |
| `0x52E770` | worker that opens the preview movie |

Stage Select object:

| Field | What |
|---|---|
| `+0x20` | movie wrapper |
| `+0x28..+0x30` | vector of per-stage entry pointers, built at set-up for the selectable stages on the grid |
| `+0x178`, `+0x180` | cursor column |
| `+0x188..+0x194` | current / previous stage and entry index |
| `+0x19C` (3 x 0xC), `+0x1C0`, `+0x1C8` | row limits: a FIXED table for 3 rows |
| `+0x200`, `+0x204` | the Random roulette index |
| `+0x21D`, `+0x21F` | flags |

Per-stage entry:

| Field | What | Asset name pattern |
|---|---|---|
| `+0x08` | stage id | |
| `+0x10` | art code string | |
| `+0x18` | still picture texture | `SS_ST_L_<code>` |
| `+0x20` | Random image | `SS_ST_RND_<code>` |
| `+0x28` | grid thumbnail | `SS_ST_S_<code>` |
| `+0x30` | layout map | `SS_ST_MAP_<code>` |
| `+0x38` | title picture | `SS_ST_NAME_<code>` |
| `+0x48` | the text-name key (stage record `+0x28`) | |

The movie `SW_UI_StageSelect` (AS3):

- `_root.StageSelect_mc` (at 960, 540) contains `ThumbArea_mc`, `StagePanel_mc` (the preview; has `Question_mc`,
  `Icon_Lock_L_mc`) and `InfoPanel_mc`.
- `ThumbArea_mc` holds the grid panels `Panel00..32`, instances of `SW_UI_StageSelect_fla.ThumbPanel_mc_33`; rows are
  93 apart, columns 156 apart. Each panel has `Rep_SS_ST_S_mc` with one frame per image slot (labels `Panel00..32`).
- Panel states (frame labels): "Off" (empty cell), "Normal", "Disable", "Select", "Random".
- Intro animation = `StageSelect_mc`'s own timeline: 68 frames, stops at frame 50 (about 0.87 s). It animates
  ThumbArea (y 174 -> 300, x 172 -> 0, alpha), StagePanel (x 300 -> 164, alpha 0 -> 100 from frame 16) and InfoPanel
  (alpha). The root timeline is static, so moving `_root.StageSelect_mc` itself on frame 1 is safe - for example by
  93 to make room for one more row.

Image slots (replaced with `0x458370`):

| Slot | Gets | When |
|---|---|---|
| `Rep_SS_ST_S_NN` (grid cell NN) | entry `+0x28` of the cell's stage | grid fill (`0x52EE98`) |
| `Rep_SS_ST_L_00` | entry `+0x18` | cursor move |
| `Rep_SS_ST_MAP` | entry `+0x30` | cursor move |
| `Rep_SS_ST_NAME_00` | entry `+0x38` | cursor move |
| `Rep_SS_ST_L_00` | entry `+0x20`, cycling | cursor on the Random cell (`0x52E9FC`) |

There are exactly 33 grid image slots. The vanilla grid uses Random + 30 stages, so added stages can only use the few
cells that are empty in the vanilla grid.

Preview movie: the worker `0x52E770` opens **"StageSelect_<art code>"** through `0x33DF90` (mode 0 -> `0x2583160`
builds `/Game/Movies/` + `Ui/` + name). That is a CRI ManaTexture asset whose `MovieFilePath` (for example
`Ui/StageSelect_20.usm`) is the loose movie file under `Content\Movies`. It is put into `Rep_SS_ST_L_00` with
`0x458380`: the movie REPLACES the still picture once it is open.

Pitfalls:

- A hook on `0x52D840` itself came with crashes inside the set-up. Hook the refresh `0x52F060` instead.
- A stage record without a grid cell at set-up time crashes the set-up.
- The set-up loads every art path (`SS_ST_RND / L / S / MAP / NAME_<code>`), so every record it sees needs a sane art
  code.
- The row limits are a fixed 3-row table and `0x52E0A9` reads three rows unrolled. A 4th row in the game's own data
  overwrites the fields that follow. A 4th row must be the mod's own (extra panels plus its own cursor handling).
- Panels added to the movie before the game's first refresh crashed the game. Added after it, they are fine.

## Result screens and the end of a match

End of a match in Treasure Battle / Ghost Battle, measured:

| Battle phase | What | Length |
|---|---|---|
| 5 | the KO | always 2.98 s |
| 8 | the WIN POSE (skippable with Start) | 0.35 .. 2.9 s |
| - | the result window opens at the end of phase 8 | |

- The fight-money summary and the match stats come up BEFORE the result window. They are the movies `SW_UI_Result`
  and `SW_UI_Result_RankGauge`, loaded with the fight (phase 39) and used only then.
- Hidden every frame during phase 8, those two movies never show. A full-black overlay started when the window opens
  then gives a clean cut at the end of the win pose. Confirmed in game.
- `[0x34D6C00]` (8-byte pointer) != 0 while the result menu is up. Code that runs at the window's open sees the flag go up about 16 ms
  later. Candidate (reasoned, not proven): while the window is rebuilt with other rows the flag reads 0 for a moment -
  anything shown "while the result window is up" should ride out a 400 ms gap.
- The Treasure result's menu owner reads its dialog at `0x53D0A9` (see Dialogs for the handle's methods).

## Treasure chests

The Treasure result's reward routine is **`0x556060(result, data)`**. It spawns the chest / item coroutine `0x5555A0`,
whose order is: wait until the chest object is ready -> start the chests -> wait until done -> item loop
(`0x5556E9..`) -> notices (next section).

The chest object (0x40 bytes):

| Address / field | What |
|---|---|
| `0x5553D0(task list)` | factory (constructor `0x53D290`); the object is kept in `[0x34D6C08]` |
| `obj+0x28` | state: 0 idle, 1 playing, 2 done |
| `0x53D380` | ready check |
| `0x53D310(obj, count, &{type x3})` | start; count = 1..3 chests |
| `0x53D370` | done check |
| `0x53D390` | the chest coroutine |
| `0x53D74C` | wait of 150 frames + 20 per further chest |
| `0x53D76D` | wait of 120 frames |
| `0x53D7F0` | chest sounds |
| `0x53CB90`, `0x53CD40`, `0x53C9A0` | older entry points: show, update, end |

- Movie clips: `_root.HUD_Positioning_mc.TreasureBox_Set_mc`, `TreasureBox_01..03_mc`, and inside them `Box_Hide_mc`,
  `Box_Wood_mc`, `Box_Red_mc`, `Box_Silver_mc`, `Box_Gold_mc`, `Box_Rainbow_mc`; labels Start / End / LostAnm /
  Num1-3; `_root.Lightning_<count>_mc`.
- The two waits can be shortened to skip the opening animation.
- The chest movie also runs on the main menu (factory on the CCharacterSelect owner's task list, `+0x50`).
- The chest opening works outside Treasure Battle (confirmed in game on another mode's result window): hide every
  other loaded movie (and hide again every 0.5 s), draw a full-screen picture UNDER the game's UI (see
  01-foundations-and-hooking.md), then call `0x53D310` with one chest. The chest and the notice window play in front
  of the picture.

Chest pictures (in pakchunk0, readable from the player's paks at run time):

| Asset | Format | What |
|---|---|---|
| `UI_common/flash/SW_UI_Result_Lightning/TresureBox_Rainbow_0..3` (the game's spelling) | DXT5, 360x348 | `_0` the back part, `_1` closed with glow, `_2` half open, `_3` open |
| `UI_common/flash/SW_UI_HUD_TreasureBattle/TreasureBox_Rainbow` | 104x84 | the small HUD chest |

Fight money and unlock bits (used by the chest's item loop):

| Address | What |
|---|---|
| `0x3CE210(money obj, amount)` | add fight money (the end-of-fight award comes from `0x3D2FC2`) |
| `0x3CE3E0` | money-bag award (from `0x544365`) |
| `0x3CDA60([0x34D55A0], 1)` | returns the save record; money at `rec+0x90`, stored encoded - use the game's functions, do not write the field |
| `0x2B0000(profile [0x34CE450])` | save request. Without it a payout is gone after a restart |
| `[0x34CE450] + 0x1718` | the profile's unlock bits |
| `0x2B8590(bits, id, value, notify)` | set an unlock bit (called from the chest loop, returns to `0x5557DD`) |
| `0x2B84A0` | clear an unlock bit |
| `[0x34CEA70]` | the item table (`unlock_list_struct`, see 07-characters-customization-and-unlocks.md); find `0x338A20` |
| `0xB54..0xB9F` | the money-bag item ids |

Pitfalls:

- `0x53D310` with a count of 0 or more than 3 takes an error path that freezes the result screen.
- Never trigger a save request before the player's profile has loaded: the game would save an empty profile over the
  player's save.

## Item notices (unlock and money windows)

"Fight Money Obtained" and "Unlocked Customization Item" windows come from one game-wide NOTICE object,
`[0x34D6C10]` (constructor `0x53EED0`). Its coroutine `0x542E70` runs for the whole session. The movie is
`SW_UI_Dialog_Unlock`, made on demand and released after the windows. The two titles are the text keys
`unlock_msg_020` and `unlock_msg_003` (system.bin), so a game set to another language shows them translated.

Notice object:

| Field | What |
|---|---|
| `+0x20` | movie wrapper (only while windows are up) |
| `+0x28` | = profile `+0xA2F0`: the PENDING table (int count, then 12-byte entries; the byte at entry `+9` is the group) |
| `+0x30..+0x38` | the show queue: 12-byte entries {int id, int value, byte kind at `+8`, byte group at `+9`} |
| `+0x60 .. +0xD8` | one vector per item type of {texture, std::string name, id}; lifebars use `+0xC0` |
| `+0x108` | vector of {id, text} (`0x544A60`) |
| `+0x150` | map of registered window tasks |

How a window is made:

1. A show call copies the pending entries of one GROUP into the show queue and waits until the queue is empty.
2. The coroutine walks the queue and dispatches by KIND through the jump table `0x543644`.
3. The kind's handler loads the picture and name, appends them to its vector and registers a window task with
   `0x544B10(notice, fn, priority)`.
4. The window task shows ONE window per entry, with an OK button, an "n/N" counter and the game's "Skip All".
5. After the windows: the pending entries with the queue's ids are removed (`0x543376`), the profile is saved
   (`0x2B0000`), the queue and vectors are emptied and the movie is released.

Kinds:

| Kind | Handler | What |
|---|---|---|
| 1 | `0x543890` | character (icon `HUD_CH_ICON_L_%s`) |
| 2 | `0x5437F0` | not identified |
| 6, 7, 11 | `0x543A10(notice, ctx, id, kind)` | customization item |
| 8 | `0x544250(notice, ctx, a, amount, 7)` | money bag: picks the icon by amount (< 10,000 / < 100,000 / < 1,000,000 / more), adds the money, queues the window (coroutine `0x542270`) |
| 14 | `0x544420` | not identified |
| others | | queue fixed windows |

The customization-item handler `0x543A10`: ids 600..1999 and ids >= 0xB54 go to other tables. Any other id is looked
up as a lifebar's UNLOCK id in the gauge list:

| fn | What |
|---|---|
| `0x322F70` | name key of the gauge record whose `+0x0A` == id |
| `0x322A50` | that record's index |
| `0x322CF0` | that record's thumbnail name (`+0x18`) |
| `0x454D80` | loads `CUS_GAU_LIFE/<thumbnail>` |
| `0x540640` | the window task |
| `0x5445C0` | confirm / input loop (confirm check `0x54460A`) |

The window (`0x540640`): picture `Rep_Thumb`, sized by the texture's own width / height (`_root.SetRepImageSize`);
title = text key `unlock_msg_003`; body = `"<name>\n(<unlock_msg_008>)"` (`unlock_msg_008` = "Health Gauge").

Show calls and their groups:

| Call site | Call | Group |
|---|---|---|
| Treasure result `0x5558F6` | `0x544FE0(notice, ctx, kindA, kindB, flag *)` | 1 / 5 |
| main menu `0x4CDB27` (in `0x4CDAE0`) | `0x545180(notice, ctx, group, 0)` | 6, once per game start (flag byte `[0x34CE450] + 0xB52E`) |
| main menu start `0x4CFB50`, and every frame of its loop `0x4CFC2F` | | 0 |
| `0x45AD50` | | 7 |
| `0x4DE8F0` | | 3 |
| `0x4A3D01` | | 2 |
| `0x3F6744` | | 5 |

The main menu stands still while a window is up.

Other functions: add a pending entry `0x544EB0`; push to the show queue `0x2DC280(queue, entry)`; a re-locked item
removes its pending entry (`0x5449D0`).

Recipe: show a mod's own items in the game's unlock window, with no save writes (confirmed in game, on the title
screen; the pending table stays untouched):

1. For each item pick a free id below 600 that is not in the pending table.
2. Push {id, 0, kind 6} entries straight into the show queue with `0x2DC280`.
3. Hook `0x543A10`. For the mod's id, point the gauge list's image field at a one-record image for the duration of the
   call: a copy of the default record with unlock id = the mod's id, the mod's name key and the mod's thumbnail name.
4. Answer the name key (and, if wanted, `unlock_msg_003` / `unlock_msg_008`) in the text lookup `0x333D90`.

Notes on the recipe:

- The picture can be any size, and both text keys go through the lookup, so the same window can announce any kind of
  item (a skin, a character) with its own picture and label.
- Answering `unlock_msg_008` differently only while the mod's series of windows is up leaves the game's own windows
  with their text. A longer text such as "(Health Gauge - Equip it in Player Customization)" still fits on one line at
  720p.

## Online Tournament screens, chat box, button guide

The online tournament's screens can be driven directly offline; running the online lobby itself is not needed.

Scene functions (for orientation):

| Address | What |
|---|---|
| `0x423340`, `0x427FD0`, `0x42E890`, `0x42F310` | scene exec functions: Create, Lobby, Quick, Search |
| lobby object `+0xC0` | COnlineTournamentLobby's state index (jump table `0x428238`, 22 states) |
| `0x42C040`, `0x426EF0`, `0x42C0F0` | states init, load_table, lobby |
| `0x42E300`, `0x42DF10` | states warmup_character_select, warmup_battle |
| `0x42D510`, `0x42C5D0`, `0x42C3C0` | states tournament_shuffle, total_result, ranking_table |
| `[0x34D0B80]` | online tournament info object (settings from `+0xA8` by `0x348FD0`; parameter lookup `0x37AD60(obj, id)`) |

The info object also holds the account-picture textures, which gives a mod a way to turn PNG bytes into a texture the
UI can show:

| fn | What |
|---|---|
| `0x3799D0(mgr, std::string id BY VALUE, TArray<uint8> png)` | makes a rooted transient texture from PNG bytes |
| `0x37A770(mgr, id)` | finds it again |

Ids must be shorter than 16 characters; both functions free their id argument.

**Bracket screen**: factory **`0x424690(task list, &{type, 0x78, 5, flag})`**; type 1 = single elimination, 0 =
double. Movies `SW_UI_OnlineTournament_Single` / `_Double` (loaded in `0x4E5F20`; a 0x978-byte object). Creating it
switches the back movie to the blue online one.

| Address / field | What |
|---|---|
| screen `+0xE0` | 28 GFx variable names `$PlayerName1..28`; setter **`0x4E9210`** |
| screen `+0x1C0` | 28 names `$AcqRoundNum1..28` (the round-wins box); setter **`0x4E9070`** |
| screen `+0x5E8` | box clip paths (frame "PL<player>"; `0x4E8EE0`, `0x4E8F70`) |
| screen `+0x6C8`, `+0x7A8` | status clips |
| `0x4E91E0(screen, node, state)` | node state |
| `0x4E9390(screen, idx, state)` | box state: 0 Battle, 1 Battle_Wait, 2 Battle_Select, 3 Select ... |
| `0x4E90D0(screen, idx, char)` | portrait; char < 0 = none |
| `0x4E9270(screen, text, false)` | prize corner (`$PrizeMoneyAmount`) |
| `Rep_AccountIcon0..7` | picture slots, one per PLAYER |

Double-elimination slot map: 0-7 Round 1, 8-11 Loser's Round 1, 12-15 Round 2, 16-19 Loser's Round 2, 20-21 Semi
Finals, 22-23 Loser's Round 3, 24-25 Loser's Final, 26-27 Grand Final.

Other tournament screens:

| Screen | Factory | Notes |
|---|---|---|
| Banner (`SW_UI_OnlineTournament_Obi`) | `0x4249A0(task list, &data)` | constructor `0x4EB8F0`; data `+0` = variant: 0 start, 1 round |
| Congratulations | `0x424790(task list, &{std::string name, int prize, int 5})` | constructor `0x4E95E0`, coroutine `0x4E97E0`; ends by itself after about 5 s |
| Result / ranking | `0x424AA0(task list, &{timer s, variant 5, 0})` | data block constructor `0x424C60`; entries of 0xE8 bytes from `+0x60`: `+0xA8` picture, `+0xB0` 3 chest ints, `+0xC0` rank, `+0xC8` name; apply `0x4EE5A0`, clear `0x426DB0`, close `0x4EED30` |
| Exchange | `0x4EB050` | |
| Player list loader | `0x4E0D80` | not usable offline |

**Chat box**: a game-wide singleton `[0x34D65C8]` (boot `0x3EC0F0` -> factory `0x3EA780`, constructor `0x4874E0`,
coroutine `0x488D70`, movie `SW_UI_ChatWindow`).

| Field / call | What |
|---|---|
| `+0x2C0` | open request |
| `+0x2C4` | layout: 1 lobby, 4 warm-up overlay |
| `+0x2C8` | close |
| `0x450DE0(C+0x70, "_root.AddComment", &result, 6 strings)` | add a message: icon (Off / PL0-7 / System), name colour (Blue / Green / Yellow), username, message colour, text ... |
| `_root.ClearAllComments` | empty the box |

**Button guide and back movie**:

| Address | What |
|---|---|
| `[0x34D5D38]` | the game's SwfButtonHelp object |
| `0x45C310` | show |
| `0x458250` | sets its `$Text` |
| `0x45C470(obj, 5, 0, 0, 0)` | restore the main menu's guide |
| `0x34D5D00` | the back movie object (SwfBackMovie) |

## Arcade's boss screens

Static only (read from the disassembly, not exercised). The full-screen boss introduction of Arcade mode is the class
SwfBossMakuai.

| Address / field | What |
|---|---|
| `0x45A120` | constructor |
| `0x45A240` | picks the movie by `[obj+0x40]` = character id: 6 JIN, 26 BS7, 27 BS7_Devil, 32 MRX, anything else HEI |
| `[obj+0xC]` | 0xB / 5 = the EX / Final variants |
| `0x3DCE50` | the only creator; called from the battle loading `0x3F0E60` and from `0x3E4540` |

- Ghost Battle's next fight never goes through `0x3F0E60`, so the screen never appears there by itself.
- Each movie has its character's artwork baked in (`SW_UI_Makuai_HEI/Heihachi_*.uasset` ...). A character without such
  a movie needs a screen drawn by the mod.
- The screen's thunder is a separate sound event (see 05-files-paks-tables-saves-sound.md). The name on it uses the
  same metal lettering as the Character Select name pictures.

## HUD and its textures

| Address | What |
|---|---|
| `0x34D6660` | the HUD object |
| `0x4C6E20` | HUD set-up; sets the round dots with `gotoAndStop "off"` / "empty" |
| `0x2C8680` | rounds to win (the N used by the set-up) |
| `0x4C5850` | mark a round as won |
| `0x459800(movie wrapper)` | applies the player's HUD scale / position setting |
| `[0x34CE958]` | the list file behind that setting: 24-byte entries from data `+0x10`: `+0` movie, `+8` clip path, `+0x14` float scale |
| `0x4590F0`, `0x459320`, `0x459A30` | clip X, Y, scale setters |

- HUD movies: `SW_UI_HUD_Gauge` (lifebars), `SW_UI_HUD_Rage*`, `SW_UI_HUD` (`HUD_Top_mc`), `SW_UI_HUD_ControlGuide`,
  `SW_UI_HUD_TreasureBattle`.
- `SW_UI_HUD` is AS3. Useful members: `_root.TurnWinMarkOn(side, index, true)`, `WINS_Counter_L` / `WINS_Counter_R`,
  `DT_STAGECOUNT_mc`.
- Round messages ("Round 1", "Fight!", "K.O.") are the movie `SW_UI_GameMessage`. To move or scale it, hook the generic
  movie calls and act on that movie's wrapper.
- The round-start "P1 / P2 / YOU / CPU" markers are NOT Flash. They are textures,
  `/Game/UI_common/Texture2D/Sprite/OperationCH_Guide/OperationCH_Guide_{YOU_Red,YOU_Blue,CPU_L,CPU_R,P1_Red,P2_Blue}`,
  loaded by `0x264D30` into the game's HUD actor and drawn in `0x264870` (a canvas pass).

## Render order: the HUD and the fighters

All of this was confirmed in game. It is what a mod needs to draw something
between two UI movies - for example the fighters in front of the lifebars.

Render targets:

| Target | Format |
|---|---|
| GBuffer pass: 6 colour targets + depth | scene colour R16G16B16A16_FLOAT; GBufferA R10G10B10A2_UNORM (DXGI 24); 4x B8G8R8A8 (DXGI 90) |
| depth | D24S8 (R24G8 typeless, DXGI 44) |
| back buffer | R10G10B10A2, 1920x1080 on the test setup |

A fighter mask for free: **GBufferA's 2-bit alpha marks the fighters**: 1/3 (85) = player 1, 2/3 (170) = player 2,
0 = everything else. Checked on two stages. The stencil is all 0. GBufferB's alpha (shading model) and the 6th
target's alpha depend on the stage, so they are no use as a mask.

How the UI is drawn:

| Address | What |
|---|---|
| `0xF83550` | the engine's window drawing (sets the target with `0xBF92C0`, element batches, `0xBFC3E0` = end drawing viewport / Present). Not Scaleform |
| `0xBFE486` | the RHI list executor, inside `0xBF92C0`. All UI draws are recorded into the immediate RHI list earlier on the render thread and replayed here |
| `0xF41290` | the render command that draws the movies; its own per-frame TArray at `cmd+0x18` {data, num `+8`, flags `+0x10` / `+0x11`}; freed by `0xF38EB0` afterwards |
| `0xF40850(renderer, RHI list, list)` | records the movies one by one, in the list's order |
| `0x1DD4F50` | NextCapture |
| `0x1DE1AC0` | Renderer2D::Display |
| `[0x375D3A0]+0xD8` | the renderer's display counter |

The movie list: items are 0xC0 bytes. `item+0x70` = the movie, `item+0x78` = the display handle (also at
`movie+0x90`), `item+0x80` = the movie wrapper's `+0x50`.

Draw order seen (first = drawn first = underneath):

| Situation | Order |
|---|---|
| Practice | PlayerInformation, HUD_Rage, HUD_Rage_ELZ, HUD_Rage_MRY, Practice_Frames, AttackData, HUD, HUD_Assist, HUD_Gauge, Result_RankGauge, Online_PlayerList, ButtonHelp, one unidentified |
| "Fight!" | GameMessage FIRST, then the HUD group |
| Pause | ... HUD_Gauge, Result_RankGauge, PauseMenu, InformationBar, Online_PlayerList, ButtonHelp, one unidentified |

So the round messages are drawn UNDER the HUD; they just never overlap it.

Recipe: draw something between two movies (used to put the fighters in front of the lifebars):

1. Build the mask from GBufferA's alpha, and keep a copy of the screen taken at the end of the scene, before any UI
   layer (including anything the mod itself draws under the UI).
2. In the hook on `0xF40850`, split the item list in two views. Each view has the header {items, count `+8`, capacity
   `+0xC`, flags `+0x10` / `+0x11`}. Reorder if needed: first view = PlayerInformation, HUD_Rage*, HUD, HUD_Assist,
   HUD_Gauge, HUD_TreasureBattle; second view = everything else.
3. Call the original `0xF40850` with the first view. Each call is a whole begin / end scene.
4. Add the draw of the screen copy through the mask.
5. Lower the display counter `[0x375D3A0]+0xD8` by one (the flagged call raises it by one), then call the original
   with the second view.

Result: the fighters sit in front of the lifebars and behind the round messages, pause menu, results and Practice
panels, in Practice and Arcade.

Pitfalls:

- Renderer2D::Display only QUEUES a movie. Its drawing is emitted at the end scene of the `0xF40850` call (renderer
  virtual `+0x80`). A command added at a Display call therefore runs BEFORE that movie draws - which is why the list
  must be split and the function called twice.
- A movie with a filter can flush the RHI list in the middle of recording (`0xC004EB` < `0xF31B07` ...), so do not
  assume the whole UI is one uninterrupted batch.
- The mask's viewport: take only a viewport that is set WHILE the 6 GBuffer targets are bound. The first viewport set
  after the bind belongs to a later half-size pass (960x540) and makes the mask twice too big.
- Everything in the first view goes behind the fighters, including small HUD parts such as a team mode's round dots.
