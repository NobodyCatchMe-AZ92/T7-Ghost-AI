# Stages: the stage table, Stage Select, loading, walls and floors, custom stage slots, level transitions

What this covers: how Tekken 7 describes a stage (the stage table record and its ids), how Stage Select orders and
draws its cells, how a stage is picked, loaded, kept or replaced between fights, where walls, floors and round start
positions really live, how a mod can add stage slots, and how the game switches level sets and plays stage cutscenes
("dramas") between rounds. It ends with a lighting change that works by editing one level file.

## Contents

1. [Stage ids and the stage table](#1-stage-ids-and-the-stage-table)
2. [The Stage Select grid (order list)](#2-the-stage-select-grid-order-list)
3. [How a stage is chosen](#3-how-a-stage-is-chosen)
4. [How a stage is loaded, kept and unloaded](#4-how-a-stage-is-loaded-kept-and-unloaded)
5. [Additional stage slots that reuse or replace a stage](#5-additional-stage-slots-that-reuse-or-replace-a-stage)
6. [Walls, floors, balconies and round start positions](#6-walls-floors-balconies-and-round-start-positions)
7. [Stage Select art and stage sound](#7-stage-select-art-and-stage-sound)
8. [Behaviour tied to a stage id](#8-behaviour-tied-to-a-stage-id)
9. [Level-set switching (example: Mishima Building, stg08)](#9-level-set-switching-example-mishima-building-stg08)
10. [The round action ("drama") system](#10-the-round-action-drama-system)
11. [Changing a stage's lighting](#11-changing-a-stages-lighting)

## 1. Stage ids and the stage table

The stage table is a list object (one of the game's binary table files loaded at start): `stage_list_console.bin`,
44 records of 0x50 bytes. Live object: `[0x34CE998]`.

### Record layout

| Offset | Field | Notes |
|---|---|---|
| `+0x00` | stage id | byte, the rest of the field is FF |
| `+0x08` | level name | text, e.g. `stg02`; the level files are named after it |
| `+0x10` | art code | text; selects the Stage Select art (section 7) |
| `+0x18..+0x27` | parameter block | see below |
| `+0x28` | Stage Select name key | key into the text table |
| `+0x30` | internal English name | |
| `+0x38` | internal Japanese name | |
| `+0x40` | Wwise bank | the stage's sound bank name |
| `+0x48` | DLC entitlement id | u16; FFFF = none |

Parameter block (partly understood):

| Offset | Meaning |
|---|---|
| `+0x18` | flags (u16). Bit 7 = in the random pick / selectable. Bit 5 = in the CPU stage plan. Low byte `F0` = the infinite stages (stg03 / stg20 / stg29); low nibble `2 / 6 / A / E` = walled; `0x10` = "infinite" utility stages; `0x100` = VR variants. `+0x19` bit 0 = in random pick mode 1. |
| `+0x1A, +0x1C, +0x1E, +0x20, +0x22` | signed shorts, equal for same-shaped stages (stg02 = stg26, stg04 = stg27, stg08 = stg11 = stg14 = stg15 = stg05 ...). NOT the arena size (Infinite Azure has the same 1 / 20 as Mishima Dojo). Meaning unknown. |
| `+0x24` | byte 100 / 50 / 25 = weight in the random pick, mode 0 |
| `+0x25` | byte 100 = weight in the random pick, mode 1 |
| `+0x26` | bit 0 = available before the game is fully installed (stages 0, 7, 9) |

The real wall layout is not in the table; it is in the level geometry (section 6).

### All records

Generated from the game's files. Name = the English text of the name key; in brackets = the record's internal name
where the stage has no key. "Cell" = position in the Stage Select order list (0 = Random, 30-32 = the three empty
cells). Columns `+18` (hex) to `+26` are the parameter block.

| id | level | art | name key | name (EN text / internal) | bank | cell | +18 | +1A | +1C | +1E | +20 | +22 | +24 | +25 | +26 | DLC |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 10 | WallStage | - | - | (WALL STAGE) | - |  | 0002 | 0 | 0 | 0 | 0 | 0 | 100 | 100 | 0 |  |
| 0 | stg00 | 00 | sel_stg00 | MISHIMA DOJO | stg00 | 1 | 02C2 | 1 | 20 | 58 | 58 | 0 | 100 | 100 | 1 |  |
| 1 | stg01 | 01 | sel_stg01 | FORGOTTEN REALM | stg01 | 2 | 00A3 | 9 | 22 | -62 | -76 | -45 | 100 | 100 | 0 |  |
| 2 | stg02 | 02 | sel_stg02 | JUNGLE OUTPOST | stg02 | 3 | 00AE | 5 | 24 | -59 | -59 | 0 | 50 | 100 | 0 |  |
| 3 | stg03 | 03 | sel_stg03 | ARCTIC SNOWFALL | stg03 | 5 | 02F0 | 1 | 20 | 69 | 69 | 0 | 100 | 100 | 0 |  |
| 4 | stg04 | 04 | sel_stg04 | TWILIGHT CONFLICT | stg04 | 6 | 00AA | 9 | 28 | -32 | -32 | 0 | 50 | 100 | 0 |  |
| 5 | stg05 | 05 | sel_stg05 | DRAGON'S NEST | stg05 | 8 | 02E2 | 3 | 22 | 56 | 56 | 0 | 100 | 100 | 0 |  |
| 6 | stg06 | 06 | sel_stg06 | SOUQ | stg06 | 9 | 00E2 | -5 | 8 | 45 | 59 | 45 | 100 | 100 | 0 |  |
| 7 | stg07 | 07 | sel_stg07 | DEVIL'S PIT | stg07 | 10 | 00D2 | 1 | 20 | -55 | -55 | 0 | 100 | 100 | 1 |  |
| 8 | stg08 | 08 | sel_stg10 | MISHIMA BUILDING | stg08 | 11 | 00E2 | 3 | 22 | 56 | 56 | 0 | 100 | 100 | 0 |  |
| 9 | stg09 | 09 | sel_stg09 | ABANDONED TEMPLE | stg09 | 12 | 02C2 | 3 | 22 | 56 | 56 | 0 | 100 | 100 | 1 |  |
| 11 | InfiniteStage | - | - | (INFINITE STAGE) | - |  | 0012 | 0 | 0 | 0 | 0 | 0 | 100 | 100 | 0 |  |
| 23 | stgChr_cust | - | - | (CUSTOMIZE STAGE) | - |  | 0002 | 0 | 0 | 0 | 0 | 0 | 100 | 100 | 0 |  |
| 24 | stgChr_view | - | - | (VIEWER STAGE) | - |  | 0002 | 0 | 0 | 0 | 0 | 0 | 100 | 100 | 0 |  |
| 30 | stg10 | 10 | sel_stg11 | DUOMO DI SIRIO | stg10 | 13 | 02AA | 5 | 27 | -71 | -71 | 0 | 100 | 100 | 0 |  |
| 31 | stg11 | 11 | sel_stg12 | ARENA | stg11 | 14 | 00E2 | 3 | 22 | 56 | 56 | 0 | 100 | 100 | 0 |  |
| 32 | stg12 | 12 | sel_stg13 | G CORP. HELIPAD | stg12 | 15 | 00A6 | -6 | 13 | 33 | 33 | 0 | 50 | 100 | 0 |  |
| 33 | stg12a | 12a | sel_stg14 | G CORP. HELIPAD (NIGHT) | stg12 | 16 | 00A6 | -6 | 13 | 33 | 33 | 0 | 50 | 100 | 0 |  |
| 34 | stg13 | 13 | - | (OLD MISHIMA DOJO) | stg00 |  | 0002 | 0 | 0 | 0 | 0 | 0 | 100 | 100 | 0 |  |
| 35 | stg14 | 14 | sel_stg15 | BRIMSTONE & FIRE | stg14 | 17 | 00E2 | 3 | 22 | 56 | 56 | 0 | 100 | 100 | 0 |  |
| 36 | stg15 | 15 | sel_stg16 | PRECIPICE OF FATE | stg15 | 18 | 02E2 | 3 | 22 | 56 | 56 | 0 | 100 | 100 | 0 |  |
| 37 | stg16 | 16 | sel_stg17 | VIOLET SYSTEMS | stg16 | 19 | 00C2 | 5 | 25 | 53 | 53 | 0 | 100 | 100 | 0 |  |
| 38 | stg18 | 18 | - | (AISLE) | stg18 |  | 0006 | 0 | 0 | 0 | 0 | 0 | 100 | 100 | 0 |  |
| 39 | stg19 | 19 | sel_stg18 | KINDER GYM | stg19 | 20 | 00E2 | 8 | 28 | 56 | 56 | 0 | 25 | 100 | 0 |  |
| 40 | stg20 | 20 | sel_stg19 | INFINITE AZURE | stg20 | 22 | 01F0 | 1 | 20 | 69 | 69 | 0 | 100 | 100 | 0 |  |
| 41 | stg21 | 21 | sel_stg24 | GEOMETRIC PLANE | stg21 | 21 | 00C2 | 8 | 28 | 56 | 56 | 0 | 25 | 100 | 0 |  |
| 42 | stg22 | 22 | - | (internal name is Japanese text only: "Noir") | - |  | 0010 | 0 | 0 | 0 | 0 | 0 | 100 | 100 | 0 |  |
| 43 | stg06epi | - | - | (EPISODE SOUQ) | stg06 |  | 0002 | 0 | 0 | 0 | 0 | 0 | 100 | 100 | 0 |  |
| 44 | stg13sty | - | - | (STORY OLD MISHIMA DOJO) | stg00 |  | 0002 | 0 | 0 | 0 | 0 | 0 | 100 | 100 | 0 |  |
| 45 | stg00sty | - | - | (MISHIMA DOJO) | stg00 |  | 0000 | 0 | 0 | 0 | 0 | 0 | 100 | 100 | 0 |  |
| 46 | stg81 | 07 | sel_stg07 | DEVIL'S PIT | stg07 |  | 0110 | 0 | 0 | 0 | 0 | 0 | 100 | 100 | 0 |  |
| 47 | stg08a | - | - | (MISHIMA BUILDING) | stg08 |  | 0042 | 0 | 0 | 0 | 0 | 0 | 100 | 100 | 0 |  |
| 48 | stg12sty | - | - | (G COMPANY BUILDING CLOUDINESS) | stg12 |  | 0002 | 0 | 0 | 0 | 0 | 0 | 100 | 100 | 0 |  |
| 49 | stg80 | 80 | sel_stg19 | INFINITE AZURE | stg20 |  | 0110 | 1 | 20 | 69 | 69 | 0 | 50 | 100 | 0 |  |
| 50 | stg16styLee | - | - | (VIOLET SYSTEMS(STORY)) | stg16 |  | 0002 | 0 | 0 | 0 | 0 | 0 | 100 | 100 | 0 |  |
| 51 | stg23 | 23 | DLC2_002_sel_stg25 | HOWARD ESTATE | stg23 | 24 | 00AE | 4 | 21 | -126 | -126 | 0 | 100 | 100 | 0 | 0x1F5 |
| 52 | stg24 | 24 | DLC_003_sel_stg26 | HAMMERHEAD | stg24 | 25 | 00E2 | -4 | 14 | 61 | 45 | -35 | 100 | 100 | 0 | 0x1F6 |
| 53 | stg26 | 26 | S2_003_sel_stg26 | JUNGLE OUTPOST 2 | stg02 | 4 | 00AE | 5 | 24 | -59 | -59 | 0 | 50 | 100 | 0 |  |
| 54 | stg27 | 27 | S2_003_sel_stg27 | TWILIGHT CONFLICT 2 | stg04 | 7 | 00AA | 9 | 28 | -32 | -32 | 0 | 50 | 100 | 0 |  |
| 55 | stg29 | 29 | S2_003_sel_stg29 | INFINITE AZURE 2 | stg20 | 23 | 00F0 | 1 | 20 | 69 | 69 | 0 | 50 | 100 | 0 |  |
| 56 | stg28 | 28 | S2_003_sel_stg28 | LAST DAY ON EARTH | stg28 | 26 | 00E2 | -5 | 16 | 53 | 53 | 0 | 100 | 100 | 0 | 0x200 |
| 57 | stg30 | 30 | S3_004_sel_stg30 | CAVE OF ENLIGHTENMENT | stg30 | 27 | 00AB | 5 | 26 | -106 | -106 | 0 | 100 | 100 | 0 | 0x24F |
| 58 | stg31 | 31 | S4_001_stagename_000 | VERMILION GATES | stg31 | 28 | 00AA | 9 | 28 | -55 | -55 | 0 | 100 | 100 | 0 | 0x250 |
| 59 | stg32 | 32 | S4_002_stagename_000 | ISLAND PARADISE | stg32 | 29 | 00AA | 5 | 26 | -75 | -75 | 0 | 100 | 100 | 0 | 0x251 |

- Unused ids: 12-22, 25-29 and 60-254. `0xFE` = Random, `0xFF` = empty / default.
- Loadable records that are not on Stage Select: stg13 Old Mishima Dojo, stg18 Aisle, stg22, the story variants
  (`stg06epi`, `stg13sty`, `stg00sty`, `stg12sty`, `stg16styLee`), `stg08a` = Mishima Building rooftop (id 47, bank
  stg08), the VR stages stg80 / stg81, and the utility stages (WallStage 10, InfiniteStage 11, `stgChr_cust` 23,
  `stgChr_view` 24).

### Stage table functions

| Address | What | Notes |
|---|---|---|
| `0x32B7B0(table, id)` | has stage id | includes the DLC check `0x2B82D0` |
| `0x32B860(table, id)` | id -> record | linear search on the id byte; record count = word `+8` of the image |
| `0x32BD20(table, id)` | id -> level name | 2 callers; runs when a stage is set up, BEFORE any file lookup (section 4) |
| `0x32B9C0(table, name)` | level name -> id | |
| `0x32B970` | id of a record | |
| `0x32B920` | art code of a record | |
| `0x32BD80` | name key of a record | |
| `0x32BF70` | record filter | |
| `0x2C8BD0(info, id)` | set a fight's stage | id at info `+0x14`, level name copied to `+0x18`; about 45 call sites |
| `0x2C8C50` | set a fight's stage by name | |
| `0x6FCF60()` | current stage id getter | returns `[0x34DF550]`; 31 call sites (section 8) |

The stage id globals `0x34DF550` / `0x34E9800` change only AFTER the level files were looked up. To learn "this stage
is about to load" in time, hook `0x32BD20`. The stage table has 23 reader functions in total.

## 2. The Stage Select grid (order list)

List object `stage_list_table_cs_s4_dlc2.bin`, live object `[0x34CE9A0]`.

- Image: 33 bytes from `+0x10`, one stage id per grid cell in reading order (11 columns x 3 rows):
  `FE 00 01 02 35 03 04 36 05 06 07 / 08 09 1E 1F 20 21 23 24 25 27 29 / 28 37 33 34 38 39 3A 3B FF FF FF`.
  The last three cells are empty (`FF`).
- The pattern is the same as the Character Select grid's.

| Address | What | Notes |
|---|---|---|
| `0x32A5E0` | row count | word `+8` of the image |
| `0x32CF00(list, col, row)` | cell -> stage id | col <= 10; reads the row arrays at list `+0x40`; 0xFF = empty |
| `0x32CE30(list, id)` | availability of a stage | searches the parallel rows at list `+0x58`, then the DLC rule for ids 0x33-0x34 and 0x38+ |
| `0x32D360` | rebuild the row arrays from the image | callers `0x2A011B`, `0x3EC606`, `0x543449` |

Readers of the order list: `0x29FF20`, `0x3EC0F0`, `0x51F4C0`, `0x520BD0`, `0x52D5C0`, `0x52D840`, `0x52ECB0`,
`0x52F060`, `0x542E70`.

### Adding cells or a row

1. Work on a copy of the image, not the game's own bytes (so the original can be put back, e.g. for online play).
2. Put the new stage ids into the three empty cells (cells 30-32). For more than three, add a row: 11 more id bytes
   and a higher row count (word `+8`). Both were done in this mod (a 4th row); the screen-side work for an extra row
   is not covered in this file.
3. Every id in the list needs a record in the stage table (section 5) and art under its art code (section 7).

Pitfall: the row arrays at `+0x40` / `+0x58` are NOT built at boot. `0x32D360` builds them from the image when a
screen needs them, so a change to the image must be in place before that call (or the call must run again).

## 3. How a stage is chosen

- Stage Select and every mode end in `0x2C8BD0(info, id)` (set stage id) or `0x2C8C50` (by name).
- Random pick: `0x32BAC0(stage table, mode)` is the one random stage function. It is weighted.
  - Mode 0: records with `+0x18` bit 7 whose DLC is owned (`0x2B83A0([0x34CE450] + 0x1718, record +0x48) != 1`),
    weight = byte `+0x24`.
  - Mode 1: records with `+0x19` bit 0, weight = byte `+0x25`.
  - Callers: Stage Select's Random at Confirm (`0x52E534`), Treasure Battle (`0x439247`, `0x439B88`), the CPU plan's
    fallback (`0x3E393E`), `0x382522`, `0x41FD94`.
- CPU stage plan: `0x3E38D0(self, int *in, int *out, count)` (Arcade set-up `0x3E27C0`; also `0x3E5D20`). Per entry:
  `cpu_stage_tbl[i]` (list object at `[0x34CE850]`, reader `0x322770`, used only here) when it is not 0xFF; the guest
  characters' home stages for `in[i]` = 0x2B / 0x2C / 0x32; else a shuffled record with `+0x18` bit 5 (`0x32BE50`).
- Mode set-up dispatcher: `0x3E1650` (jump table on the player info's `+0xC`).

All of the above is static only (read from the disassembly). Consequence for a copied record: it inherits the flags
and weights, so a new slot joins the random pick and the CPU plan unless bits 7 / 5 are cleared in the copy.

## 4. How a stage is loaded, kept and unloaded

### Level files

- `Maps/stgNN[variant]_{geom,light,lightstatic,effect,mob,reload,sound,debug,demo,edit}.umap`; stage assets under
  `Stage/stgNN/`.
- A replacement stage mod = a pak with `Maps/stgNN_*.umap` under a vanilla level name (+ its own asset folder).
- A replacement pak that leaves out some of the level files gets the vanilla ones for the rest. Seen with a mod on
  stg21 that ships geom / light / effect / reload / sound and a nearly empty edit: `stg21_demo` / `debug` / `mob`
  come from the game. Intros and win poses then stand where the vanilla stage puts them (there: out of bounds).
  Which of the missing levels holds that placement was not pinned down.
- `stgNN_reload` holds what is reset between rounds (breakable walls, break pieces). Fn `0x421914` builds the
  `<stage>_reload` level name ("_reload" string at `0x27DFDC0`). Level streaming manager class:
  `CLevelStreamingManager` (exec name at `0x27DFDA0`).
- `0x3E9310` = a LEVEL (map) change by index (15 names at `0x27DC930`), not a scene change.

### Objects and functions

| Address | What | Notes |
|---|---|---|
| `0x34D5B88` | loader object | ctor `0x3EF920` |
| `0x3F0E60` | battle loading (from `0x3EFDF0`) | picks the loading screen: `[loader+0x7B]` && player info 0 -> `0x3DCE50`, else `0x3EF380` -> `0x4D3680` = `SW_UI_Makuai` (the VS screen; controller global `0x34D67C8`, movie set-up `0x4D4250`). Game modes 5 / 8 skip every interlude screen (`0x3F0EF6`) |
| `0x3F38D0`, `0x3F4C40`, `0x3F89A0` | battle manager functions with the strings "CBattleManagerConsole::stage_load" / "gimmick_reload" / "character_load" | |
| `0x34D5B90` | battle flow object (not the loader) | entry `0x3F4870(flow, ctx)` once per fight, reset `0x3FC910` |
| flow `+0x9F` | "a stage is loaded" | set by the result states (`0x3F9D80` at `0x3FA009`, `0x3FB4B0` at `0x3FB83B`) unless the stage id is 7 |
| flow `+8` | the loaded stage's id | |
| flow `+0xA1` | gimmick reload wanted | |
| `0x3F7BE0` | per-fight stage decision (at `0x3F7D44`) | see below |
| `0x3F8600` | stage reload | reads the stage from the fight settings (`0x2C8690`); also used for an in-place stage change (VS Rematch with new characters); battle reset `0x25FA30` |
| `[0x34D5C58]` | stage manager | requests `+0x28..+0x30`, loaded `+0x40..+0x48` |
| `0x421830` | stage manager worker | states: 0 load through the game mode (`0x25F8C0`) -> 2 -> 3 loaded; 1 unload (`0x2638F0`) -> 4; 6 = "_reload" -> 7 |
| `0x422270(stage manager, ctx)` | unload every stage and wait | |
| `0x421E90` | load a stage by level name | |
| `0x422060` | the "<level>_reload" gimmick reload | called from `0x3F8600` |
| `0x3FC610` | scene loop / end of the flow | the only place that collects garbage (when `+0x9F` is 0) |
| `0x156FA10(world, 1)` | `UWorld::ForceGarbageCollection` | world = game mode `[0x34CE030]` vtable `+0x118` |

### Kept or reloaded: the rule

Per fight, `0x3F7BE0` compares the flow's remembered stage with the fight settings' stage id (`0x758C70`):

- `+0x9F` set and `+8` == the new id -> the stage is KEPT. Only the `<level>_reload` level is read again. No other
  file is looked up.
- Otherwise every stage is unloaded (`0x422270`) and the new one is loaded by level name (`0x421E90`), with NO
  garbage collection in between.

Unreal reuses a level package that is still in memory (unloaded but not collected): asking for the same level NAME
again returns the old level without one file lookup. Only the flow's end collects: unload, 2 frames,
`0x156FA10(world, 1)`, 2 frames.

`0x156FA10` is a REQUEST only. It sets a purge timer (`world+0x840`) and a "full purge" byte (`world+0x844`). The
world's tick collects later and clears `+0x844`; measured about 33 frames after the request during a fight-to-fight
load. Code that needs the purge before a load must wait for the byte to clear.

A real new stage / opponent load takes about 7.5 s (Ghost Battle's "Next Opponent": result state `0x3FB1E0` -> the
flow exits -> scene loop `0x3FC610` -> `0x3FBAC0` + set-up `0x3FBB90`).

Practice's Simple Select keeps the stage and reloads only `_reload` (confirmed in game): choosing the same stage
there loads the fight on the stage id the last fight was set up as; the loaded geometry stays and `stgNN_reload` is
read again. Simple Select's movie is `SW_UI_CharacterSelect_Simple` - a string test for `SW_UI_CharacterSelect`
matches it too.

### Pak lookup quirks

- The same level file can sit in two of the game's pak chunks with DIFFERENT content (`stg14_reload`: pakchunk1 has
  51 walls, pakchunk2 has 21; `stg12_geom`: pakchunk1 vs pakchunk1_P). The game's answering order decides: `_P`
  paks first, each group in reverse name order. Offline tools must read the copy the game would use.
- The "encrypted" byte of an entry's data header is 1 in the game's own paks although the data is plain. Never
  trust it. See 05-files-paks-tables-saves-sound.md for paks in general.

### Pitfalls

- Two different stages under the same level names, played back to back, show the first one again (kept stage), or
  a mix (seen: one stage's geometry under the other's lighting level). See section 5 for the fix.
- A pak that answers for a level only part of the time must still answer when `stgNN_reload` is read again between
  rounds and in Practice's Simple Select. If it does not, the base stage's walls appear in the mod's geometry.

## 5. Additional stage slots that reuse or replace a stage

Two ways to bring a stage mod into the game. Both are confirmed in game.

**Replace**: the mod's pak carries the level files of a vanilla stage; the vanilla stage id, record, art and
id-keyed behaviour (section 8) stay.

**Extra slot**: a new stage id whose record is a copy of a base stage's record, so the same level names are loaded,
while a pak with those level names is made visible only for that slot.

Recipe for an extra slot:

1. Copy the stage table image, append a copy of the base stage's record with a free id (this mod uses 12-22 and
   25-27), raise the count (word `+8`), and point the live object at the copy.
2. Put the id into an empty cell of the order list, or into an added row (section 2).
3. Give the copy its own art code and provide the art under that code (section 7).
4. Mount the stage mod's pak with a high order (this mod: 1000, +100 for `_P`), but hide its files from
   `FPakFile::Find` while the slot is not active. Then the vanilla stage with the same level names still loads its
   own files.
5. Make the slot's pak active from the moment `0x32BD20(table, slot id)` is called (stage set-up, before any file
   lookup) until the next stage is set up.
6. Handle "same level names, another stage" (below).
7. For online play, put the game's own table and order list images back.

Same level names, another stage: a slot and its base stage, or two slots of one base, played back to back in one
battle flow need both of these:

- (a) when the ids are equal, spoil the flow's remembered id (`+8` = 0xFFFF) so that the stage is not kept;
- (b) after the unload, request a garbage collection and wait for it to finish (`world+0x844` cleared) before the
  load starts. Without (b) the levels asked for before the collection are the old stage's.

The same two steps are needed for a second LOOK of one stage (section 11). Working code is in the mod's public
source.

What a slot loses: everything the game's code keys on the stage ID (section 8). A vanilla stage's levels running
under a new id have no floor break (Devil's Pit) and no level-set transition (Mishima Building). A Replace keeps
them; its levels must then contain what the drama expects.

## 6. Walls, floors, balconies and round start positions

None of this is in the stage table. It is read from the level files `stgNN_geom` and `stgNN_reload` (confirmed
against wall distances measured in fights).

### Walls

- A wall = the `StaticMeshComponent` of a `BP_WallBreak_C` actor. Its location, yaw and scale on the 256 cm cube
  `SM_CommonBox` give a 2D box (half sizes = 128 x scale).
- The game ignores a wall's height. Floors are told apart by the owner's `FloorNo`.
- `WallAttribute` 5 = balcony.
- An explicit collision profile other than `TKWallCollision` switches a wall off. Walls in `_reload` often carry no
  profile at all (they are on).
- Breakable wall = one of:
  - the owner's `DisableCollisionWhenBroken` flag. Vanilla: stg02, stg04, stg12, stg12a, stg23.
  - a filled `DestructibleActors` list WITH `BrokenWallVanishingStartSecond` / `EndSecond` written (the pieces
    vanish). Vanilla: stg18, stg26, stg27 and the balcony breaks of stg10, stg30, stg31, stg32. Confirmed in game
    on a stage mod built from stg18.
  - `DestructibleActors` alone is only looks, not a break (Dragon's Nest's wall).

### Floors

- Every floor has a `BP_FloorBreak_C` at the floor's height with `FloorNo` (+ `bFloorBreakable`).
- Per fighter, the floor step is the stage sequence id at fighter `+0xAE4` (`+0xAE0` is raised with it); floor
  height at fighter `+0x1B0`; move property 0x3800 does the per-fighter floor step.

### Stage sequence id

One number says which part of a multi-part stage (after a floor / wall / balcony break, or a level-set switch) the
fight is in. Natives (blueprint-callable; thunk -> implementation):

| Native | Thunk -> fn | Notes |
|---|---|---|
| `GetStageSequenceID` | `0x6758C0` -> `0x253E50` | = `[0x759120(0) + 0xAE4]` |
| `IncrementStageSequenceId` | `0x676200` -> `0x253FF0` | |
| `SetStageSequenceId` | `0x67E320` -> `0x255610(.., id)` | |
| `OnWallBreak` | `0x67A650` -> `0x254F80` | |
| `OnFloorBreak` | `0x679F30` | |
| `IsFloorBreakable` | `0x677590` | |
| `IsSilenceStageBreakMode` | `0x677F10` -> `0x254A40` | |
| `OnRoundActionStart` | `0x67A3E0` | |

Also present: `GetRelatedStageSequenceId` / `SetRelatedStageSequenceId`, `GetStageSequenceIDsNative`.

### Round start position

- Round start = a `TekkenPlayerStart*` actor without `PosType`, one per `StageSequenceId`. The others
  (`SPT_DRAMA_*`) are cameras / intros.
- The fighters stand 0.7 m apart around it, P1 -> P2 along its facing + 90 degrees (level coordinates).
- The game reads the actor's own capsule component `CollisionCapsule`. If that component is renamed (seen in
  hex-edited paks) the start is the origin with facing 0.

### Coordinates

- Level coordinates (cm) -> fighter root coordinates (mm): `px = -y * 10`, `pz = x * 10`.
- Where a fighter's root actually stops lies 19.5 cm inside the wall faces.
- Root height while standing = floor height x 10 + 613 .. 931.

### Comparing two layouts

Comparing box by box is wrong: stage mods re-cut the wall pieces. Compare the ENCLOSED area per floor and break
state on a grid, with the walls grown by 10 cm (to close seams), as seen from the round start marker.

## 7. Stage Select art and stage sound

### Art, per art code

Textures: `/Game/UI_common/Texture2D/ReplaceImages/SS_ST_<kind>/SS_ST_<kind>_<code>`.

| Kind | Use | Format (single mip, inline) |
|---|---|---|
| `SS_ST_S` | grid thumbnail | DXT5, 140 x 76 |
| `SS_ST_L` | big still (preview panel) | DXT1, 1280 x 720 |
| `SS_ST_RND` | picture while Random cycles | DXT1, 1280 x 720 |
| `SS_ST_MAP` | layout map (floor diagram) | about 152-188 KB |
| `SS_ST_NAME` | the stage title picture | BGRA, 872 x 104 |

- Movie: asset `/Game/Movies/Ui/StageSelect_<code>` -> loose file `Movies\Ui\StageSelect_<code>.usm`. It plays OVER
  the still. Every vanilla Stage Select stage has one (only code 80 has none).
- The art code is read in at least these places: `0x52D840`, `0x310EA0` via `0x27F450`, `0x51F4C0`, `0x544420`, the
  movie worker `0x52E770`. So giving a stage its own art = give its record its own art CODE and provide correctly
  named assets. A hook is the wrong tool.
- Asset naming in UE 4.14: `SS_ST_L_21` is stored as the FName ("SS_ST_L", number 22); a code with a leading zero
  (`SS_ST_L_02`) is a plain string. To copy an asset under a new code, change the main export's name: the number,
  or the string entry plus every offset after it. This can be done at run time and the copies mounted as a
  generated pak (this mod mounts it at order 2000+).
- The VS screen's stage picture and the in-game Jukebox's stage list have their own assets (not covered here).

### Sound

- Record `+0x40` names the stage's Wwise bank. Variants share their base's bank (stg26 -> `stg02`, stg08a ->
  `stg08`), so a copied record keeps the base stage's sound.
- Ambience lives in the `_sound` sub-level (read on stg08 / stg08a): four `BP_TekkenEnvironmentSound` actors (L, Ls,
  R, Rs) with the events `stg08_stg_amb_*_48k` / `stg08a_stg_amb_*_48k`.
- Floor effects live in the `_effect` sub-level: `BP_StageEffectVolume` (stg08: `PS_EF_STG08_downsmoke00_metal`).

## 8. Behaviour tied to a stage id

The stage id getter `0x6FCF60()` has 31 call sites. These compare the id with a fixed number, so the behaviour
belongs to the ID, not to the level files (static survey):

| Where | Ids compared | What (when known) |
|---|---|---|
| `0x6E9A40` (round-end decision), `0x772E08 / 0x772E56`, `0x7858B3 / 0x7858DF`, `0x6E49F7` (phase function) | 7, 8 | Devil's Pit floor break, Mishima Building transition (section 10) |
| fn `0x2D21CD` | 5, 33, 40, 49, 9 | not decoded (Dragon's Nest, Infinite Azure and its VR copy are in the set) |
| fn `0x44261F` | 5, 4, 54 | not decoded (Dragon's Nest, Twilight Conflict 1 / 2) |
| fn `0x723B85` | 2, 53 | not decoded (Jungle Outpost 1 / 2) |
| fn `0x3FC14C` | 51 | not decoded (Howard Estate) |
| `0x71729E`, `0x717665` | 56 | not decoded (Last Day on Earth) |
| fn `0x721ECF` | 1 | not decoded (Forgotten Realm) |
| fn `0x75D9C0` | 3 | not decoded (Arctic Snowfall) |

Eleven more call sites use the id without a visible constant (table lookups). A stage's levels running under
another id lose whatever these checks do. `0x6FCF60()` was first mistaken for a "gimmick type" getter: 7 and 8 are
simply the stage ids of Devil's Pit and Mishima Building. Match point: `0x6FCF70()` = rounds to win.

## 9. Level-set switching (example: Mishima Building, stg08)

Mishima Building is a stage with switched level sets: two complete level sets are loaded together and the game
changes which one is VISIBLE during the fight. It is a visibility change, not a load.

### The parts

- Stage table: `stg08` (id 8, on Stage Select) and `stg08a` (id 47, "Mishima Building rooftop", flags 0x42, bank
  stg08, not selectable).
- Levels: `Maps/stg08_{demo,edit,effect,geom,light,mob,reload,sound,debug}` (the small "inside" set: geom 13.5 MB,
  light 1.2 MB) and `Maps/stg08a_{demo,edit,effect,geom,light,lightstatic,mob,reload,sound,debug}` (the big
  "rooftop" set: geom 110 MB, light 50 MB, demo 22 MB, edit 15 MB).
- One extra level that no other stage has: `Maps/stg08_switch` (+ `stg08_switch_debug`). The only other `*_switch`
  level in the game is `practice_switch`.
- `stg08_switch.umap` (12.5 KB) holds 17 always-loaded streaming levels (`stg08_switch_debug`, the 8 `stg08_*` and
  the 8 `stg08a_*` sub-levels) and three actors:
  - `BP_LevelTransition_C` with two name arrays: `InsideLevelNames` = the 8 `stg08_*` levels, `RooftopLevelNames` =
    the 8 `stg08a_*` levels;
  - `BP_Stage08_DramaManager` (hidden) with the actor tag `BuildingRoundAction`. The same text is a native string
    in the exe (`0x28BBAD8`): the game's code finds this actor by that tag;
  - `BP_LevelSettings` (screen-space reflection on).
- Not found: how the game comes to load `stg08_switch` for stage id 8 (no "_switch" text in the exe; the sub-level
  name list of a stage is not a format string in the exe).

### `Stage/Common/LevelTransition/BP_LevelTransition`

65 KB; a patched copy is in pakchunk1_P.

- Variables: `InsideLevelNames`, `RooftopLevelNames`, `Rooftop` (bool), `bTransferring`, `ReflectionCaptured`,
  `DelayedTickCounter`.
- Custom events: `SwitchLevels_Event(HideLevelNames, ShowLavelNames)` (spelling as in the game),
  `HideLevels_Event(HideLevelNames)`.
- Functions: `RequestTransition`, `SwitchLevels`, `IsTransferring`, `DestroyWalls`, `PickupActors`,
  `PlayAmbientSounds / StopAmbientSounds`, `PlayBGMAmbientSound / StopBGMAmbientSound`, `ResyncStageWeather`,
  `FindListeners`.
- It works through `GetStreamingLevel`, `IsLevelVisible` and `bShouldBeVisible`, and uses `BP_ElevatorWall_C` and
  `BP_EventDispatcher_C`.
- `BP_PracticeSwitch` (same folder, 68 KB) is the Practice version (stage change without leaving Practice).

Natives it calls (static only):

| Native | Thunk -> fn | Notes |
|---|---|---|
| `GetSecretlySwitchingStageFlag` | `0x6755B0` -> `0x25F4D0` | the byte at game mode object `+0x4B0` |
| `SetSecretlySwitchingStageFlag` | `0x67DFF0` -> `0x261430` | writes that byte |
| `OnTransitionRequested` | `0x67A520` -> `0x249A70` | calls every listener in the array at `obj + 0x380 .. +0x388`, entries of 0x40, delegate at `+0x38` |
| `OnTransitionCompleted` | `0x67A490` -> `0x249A00` | array at `+0x398` |

The events carry a `bToRooftop` flag (wide strings `0x2895078`, `0x28984B8`).

Requesting a transition from native code: `0x261120(gameMode)`. If the actor at `gameMode + 0x478` (the level's
`BP_LevelTransition`) is alive, it calls its `RequestTransition` (name getter stub `0x573340`; FName global
`0x34D7640`). Callers: `0x307CB1`, `0x3F75C3`, `0x3F8818` (inside the stage reload `0x3F8600`), `0x3FAAFC`,
`0x3FAFF2`. The battle manager waits on `0x25F630` / `0x25F560` around it (transfer in progress).

### Battle events a stage script can listen to (`BPI_EventListener`)

This interface is the game's complete list of battle events for stage scripts. The dispatcher is
`/Game/System/BP_EventDispatcher`.

`OnPreInitBattle`, `OnInitBattle`, `OnRoundSettled` (RoundResultFlag, WinningPlayerID, bGameDecided, bDrawMatch),
`OnBattleEnd`, `OnKO` (IsSpecialKO, IsPerfectWin), `OnDoubleKO`, `OnAiuchi`, `OnTimeUp`, `OnHit` (Damage,
DamageCauser, HitPosition, HitDirection), `OnCriticalHit`, `OnThrowDamage`, `OnDown`, `OnTouchDown`,
`OnArmorSucceeded`, `OnRageStateChanged`, `OnRageAttackBegin / End`, `onRageArtsBegin / End`, `OnExArtsBegin / End`,
`OnMotEvent`, `OnFootStepSound`, `OnStageBreakEvent` (BreakType, LastStageSequenceId, NowStageSequenceId),
`OnUnloadLevel`, `OnReplayJumpEvent`, `OnReplayReloadedStage`, `OnSetRenderingMode`, `OnResetPlayerPhysics`,
`OnResetCharacterClothSim`, `OnEnableClothBlend / OnDisableClothBlend`, `OnTransitionRequested`,
`OnTransitionCompleted`.

### The stage's own blueprints (`Stage/stg08/`)

- `BP_StageProc08` / `BP_StageProc08a` (native parent `TekkenStageProc`, interface `BPI_StageProc`): events
  `WhenDramaStart`, `WhenDramaEnd`, `WhenFloorBroken`, `WhenWallBroken`. Both hide / show actor lists
  (`BP_HiddenActorList`). The rooftop one also has a `BP_FloorBreak` reference, a radial force, a sphere and a mesh
  component and a tick (`K2_SetActorLocation`).
- `BP_Stage08_DramaManager` (`TekkenDramaActor`, interface `BPI_DramaMatinee`: `DramaStart`, `DramaEnd`,
  `OnDramaStart`, `OnDramaEnd`) and `BP_Stage08_DramaActor` (`MatineeList`, `DramaName`, `NowPlaying`, `Play`,
  `Stop`, `SetPosition`, and `EnableMugen / ChangeMugenFlag` on `BP_MugenFar`; "mugen" = the endless background
  scroller of the infinite stages). "Drama" = a stage's scripted cinematic.
- `Blueprints/BP_ElevatorWall_stg08` (child of `Stage/Common/Elevator/BP_ElevatorWall`; `BP_WallSpawner` sits next
  to it; curve `FC_ElevatorWallRelativeLocationZ`): wall meshes `T7_SM_ENV_s8Wall_partA..F`, frames `s8FrameA..D`,
  dust, lens flares `P_Lensflare_Stg008_Green / _reD / Cyan / SPOT / White`.
- Sub-levels: `stg08_sound` / `stg08a_sound` (ambience, section 7); `stg08_effect` / `stg08a_effect` (the rooftop
  adds the wind `PS_EF_STG8a_WindOPT2`); `stg08_mob` = Story Mode dressing (`BP_StoryRagdollPlacementInfo` with
  soldier ragdolls, "Chapter01_Battle1", `BP_MRXMissileWatcher`). Other stage sounds: `stg08_ClimbArm_*`,
  `stg08_AirFighter01`, `stg08_ArmLight`.

## 10. The round action ("drama") system

A "drama" is a scripted stage cinematic played between rounds or at fight start: the Devil's Pit floor break, the
Mishima Building transition, and the cutscenes of the vanilla game's boss fights. Static only unless marked.

### Drama id

- The dword at `0x34DF618`. Getter `0x6FCF40()`, setter `0x702920(id)`. Default 10 = none (set by the fight block
  reset at `0x701B15`).
- `0x6FCEA0()` turns the id into a name = the tag of the level actor that plays it (strings at
  `0x28BBA50..0x28BBAEC`). Name users: `0x6DE1D6`, `0x6E59FC`, `0x772E2E`.

| Id | Actor tag | What |
|---|---|---|
| 0 | `HeihachiStart` | boss intro |
| 1 | `JinStart` | |
| 2 | `KazumiStart` | boss intro |
| 3 | `KazumiLose` | the Arcade boss changing into Devil Kazumi |
| 4 | `BS7Start` | BS7 = Devil Kazumi |
| 5 | `BS7Lose` | |
| 6 | `VolcanoRoundAction` | Devil's Pit floor break |
| 7 | `MRXStart` | MRX = Akuma |
| 8 | `MRXLose` | |
| 9 | `BuildingRoundAction` | Mishima Building level-set transition |
| other | "null" | none |

Other setters of the drama id: `0x6DE6CC`, `0x6DE6E6`, `0x6E4532` (inside the phase function), `0x772E1E`,
`0x772E4F`.

### The round-end decision `0x6E9A40(p1, p2)`

Checked in this order:

1. `0x6E61A0(p1, p2)` true -> nothing.
2. Fight block field `[0x34DF548]` (getter `0x6FBEE0()`) == 4, one side is a CPU (`+0x1570 == 1`) playing char 0x1A
   (Kazumi), and the other side is a human with at least one round won (`[0x759150(player)] > 0`) -> drama 3
   (`KazumiLose`).
3. Stage id == 7 (Devil's Pit), BOTH sides non-CPU (`+0x1570 == 0`), stage sequence (`p1 + 0xAE4`) == 0, and
   either side's round wins >= rounds to win - 1 -> drama 6 (`VolcanoRoundAction`) = the floor break. Because of
   the CPU condition, Arcade and Treasure Battle never break the floor.
4. Stage id == 8 (Mishima Building), stage sequence == 0, either side's round wins >= rounds to win - 1 -> drama 9
   (`BuildingRoundAction`), and both fighters' `+0xAE4` += 1. No CPU condition: it also happens in Arcade,
   Treasure Battle and Ghost Battle.
5. If a drama was set: phase (`[0x248780() + 0x18]`) = 10, `[.. + 0x10]` = 0, then phase function `0x6E4490(6)`.
   Otherwise `0x6E4490(4)`.

Phase 10 is the drama (cutscene) phase: skip check `0x6E9920` and tick `0x6DF5C0` both read the drama id.

So Mishima Building switches its level set once, at the end of the round that brings a fighter to match point
(2 rounds to win: after the first round anyone wins; 3: when someone has 2). The switch is keyed on stage id 8 and
on the stage sequence being 0. The fight starts in the inside set and ends on the rooftop (confirmed in game).

### Boss intros at fight start

Set by the game mode (code at `0x2608C0..0x2609A8`) from a stage counter `[x + 0x978]`:

| Counter | Condition | Drama | Phase function |
|---|---|---|---|
| 3 | - | 0 `HeihachiStart` | `0x6E4490(2)` |
| 4 | either fighter is char 0x1B (Devil Kazumi) | 4 `BS7Start` | `0x6E4490(6)` |
| 4 | else, `gameMode + 0x4BF` set | 7 `MRXStart` | `0x6E4490(0xF)` |
| 4 | else | 2 `KazumiStart` | `0x6E4490(2)` |

Each is followed by `0x6E76D0(.., .., flag)`. Reading, not verified: `+0x978` is the Arcade stage number (3 = the
Heihachi fight, 4 = the last fight) and `gameMode + 0x4BF` is the "Akuma appears" condition.

The vanilla boss pattern is: an intro drama at fight start, a "Lose" drama when the boss loses a round, and a
second character (0x1A -> 0x1B) for the next phase.

### Using it from a mod

- A fight whose stage id is 8 gets the transition for free; a Replace of stg07 / stg08 inherits the drama (its
  level must contain the tagged actor the drama expects); a copy under another id does not (section 5).
- A mod can force or hold back a drama by owning the decision: hook `0x6E9A40`, or call the setter and the phase
  change the same way the game does.
- Holding the transition back (confirmed in game): for the one call of `0x6E9A40`, write p1's `+0xAE4` = 1 and put
  it back to 0 afterwards. The stage 8 test (`0x6E9B24..`) fails, no drama is set, the phase function gets 4. The
  fight stays in the inside set for every round; the result screen and the next fight are normal; the next
  ordinary Mishima Building fight transitions as always.

### Pitfalls

- The two other "stage 8 at match point" tests (`0x772E56`; `0x7858DF` in fn `0x785890` <- `0x7726B3`) work on the
  ring copies of the game state (`block + 0x1E130 / +0x1E220 / +0x1E3BC`) = replay / state restore. They are not
  the offline round end; patching them does not change a normal fight.
- Do not confuse this with move property 0x81E4 "Break Floor" (see 11-movesets-armour-projectiles-models.md): that
  is a move breaking a floor mid-round. The stage 7 / 8 changes here are decided between rounds.
- The result states do not set "a stage is loaded" (`+0x9F`, section 4) after a fight on stage id 7, so Devil's Pit
  is not kept for the next fight (static only).

## 11. Changing a stage's lighting

Example: the inside set of Mishima Building, `Maps/stg08_light.umap` (1.19 MB; the newest copy is in pakchunk1_P).
A changed copy of this ONE file changes the stage's whole look (confirmed in game: a red hall with naturally lit
fighters).

### What the vanilla level contains

- 1 DirectionalLight (MOVABLE, intensity 3.0, cool: R 140 G 184 B 208).
- 8 PointLights A-D / A_-D_ around the hall (intensity 75-150, radius 4500-6000, teal / blue, no shadows),
  PointLightRing / Ring2, 1 static SpotLight.
- SkyLight 4.0 (cubemap `T7_T_ENV_s8cubemapmidium`), ExponentialHeightFog, `BP_Sky_Sphere`, ONE
  SphereReflectionCapture (1 MB baked), `BP_LightControl`, `BP_StageParameter`.
- Two UNBOUND PostProcessVolumes. The normal one: FilmWhitePoint (0.82, 0.87, 1.0), FilmShadowTint (0.61, 0.74,
  1.0), IndirectLightingColor (0.75, 0.79, 1.0) x1.2, blendable `MI_PP_ColorGrading_Stg008`. The second,
  `PostProcessVolume_sty` (bEnabled 0; ColorGamma 0.875, ColorGain 1.0 / 1.1 / 1.15, blendable
  `MI_PP_ColorGrading_Stg008sty`), is the stage's STORY MODE look, switched by two
  `/Game/Demo/StoryMode/Blueprints/BP_StoryBattleEffect` actors (`BattleNo`, `PostProcessVolumes`,
  `PostProcessVolumeEnable`).
- No light has a `LightChannel`: all of them light the stage and the fighters.

### Edits the game accepted

- `LightChannel` (ByteProperty, enum `ELightChannel`: `LC_STAGE`, `LC_CHARA_BOTH`) ADDED to lights that had none,
  point lights included. Used to split the lighting: the original key light becomes a character-only light, a
  cloned copy of it (a second movable DirectionalLight) lights the stage only, the point lights are stage-only.
  Result: the hall changes colour while the fighters keep natural colours.
- LightColor / Intensity changes of the stationary point lights (their baked shadow data left as it is), of the
  sky light, FogInscatteringColor, and IndirectLightingColor / FilmShadowTint / FilmWhitePoint in the volume.
- `BP_StageParameter.CharacterPostEffect` (struct `CharacterPostEffectParameter`: FresnelColor, FresnelExponent,
  FresnelIntensity; the same struct as its `Rage` and `RageAttack` entries) given values = a coloured rim on both
  fighters' edges at all times, following the camera (confirmed at exponent 4, intensity 3).

### Pitfalls

- Saturated red light carries little brightness. Same intensities with red colours were too dark; the accepted look
  has the key light x1.7 and the point lights / indirect lighting x1.8.
- A level is read again for a fight on ANOTHER stage, but the same stage id back to back is kept (section 4). A
  changed level file in a pak that answers only for one fight shows there and is gone in the next fight - unless
  the fight before or after is on the same stage id: then the game keeps the loaded stage and looks up no file. A
  second look of one stage needs the same treatment as two stages sharing level names (section 5: spoil the
  flow's remembered id + wait for the collection). Confirmed in game in both directions.
- Shipping a changed game level file means shipping game data. An alternative: ship a change list (copy ranges of
  the player's own file + the new bytes; here 5.2 KB for a 1.19 MB level), build the level on the player's machine
  and check it by SHA-1 before and after.
