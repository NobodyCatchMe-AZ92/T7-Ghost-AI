# Characters, costumes, customization items, unlock flags, life gauges, voices

What this covers: the character ids and the per-character tables, the Character Select grid, how a costume is
described in a fight, the customization item table, the unlock bits and the tables behind treasure boxes, the life
gauge list and how gauges / HUD files can be added or swapped while the game runs, player panels and titles, and the
per-character voice table. Facts are "static only" (read from the disassembly) unless a line says "confirmed in game".

Contents:
- [1. Character ids and per-character records](#1-character-ids-and-per-character-records)
- [2. Character Select: grid, cells, costume window](#2-character-select-grid-cells-costume-window)
- [3. Costumes in a fight](#3-costumes-in-a-fight)
- [4. The customization item table](#4-the-customization-item-table)
- [5. Unlock state: bits and the unlock list](#5-unlock-state-bits-and-the-unlock-list)
- [6. Treasure boxes and Treasure Battle tables](#6-treasure-boxes-and-treasure-battle-tables)
- [7. Life gauges](#7-life-gauges)
- [8. HUD paks, swapping a HUD at run time, round messages](#8-hud-paks-swapping-a-hud-at-run-time-round-messages)
- [9. Player panels and titles](#9-player-panels-and-titles)
- [10. Character voices and the announcer](#10-character-voices-and-the-announcer)

"List object" = one of the game's binary table files (`Binary/list/*.bin`) loaded at start; its pointer sits in a
global. See 05-files-paks-tables-saves-sound.md for the file format and for adding records in memory.

## 1. Character ids and per-character records

### 1.1 `character_list.bin` (57 records of 0x50)

| Offset | Field |
|---|---|
| `+00` | character id (byte) |
| `+08` | code (3 letters; used in every asset path, voice folder, mothead file) |
| `+10` / `+18` | variant codes (LEE_1 / LEE_2, KUM_1 / 2, PAN_1 / 2; else the code and empty) |
| `+20` | internal Japanese name |
| `+28` | u16 DLC entitlement id (FFFF = none) |
| `+2A` | class byte: 3 = normal, 2 = Heihachi / Kazumi / Akuma, 0 = hidden |
| `+2B` | sort index (alphabetical by English name; hidden = 100+) |
| `+30` / `+38` / `+40` | name key / Rage Art name key / Rage Drive name key |
| `+48` | content-pack bit |

- The exe has the same codes in a table at `0x3438470` (char id -> code).
- `customize_chara_list.bin` (list `[0x34CE858]`, 56 records of 0x18: id, flag, code, Japanese name). The
  "customize flag" column below is byte `+1` of the character's record.
- Text for item / panel / title / gauge names: `customize.bin` (2339 records of 0x68 = key + 12 languages):
  `shopanel_*`, `lifegauge_*`, `pl_panel_*`, `pltitle_msg_*`, item names.

| id | code | name (text) | name key | sort | +2A | DLC id | pack bits | customize flag |
|---|---|---|---|---|---|---|---|---|
| 0 | PAU | PAUL | char_00 | 30 | 3 |  | 0x1 | 1 |
| 1 | LAW | LAW | char_01 | 21 | 3 |  | 0x1 | 0 |
| 2 | KIN | KING | char_02 | 18 | 3 |  | 0x1 | 1 |
| 3 | YOS | YOSHIMITSU | char_03 | 34 | 3 |  | 0x1 | 0 |
| 4 | HWO | HWOARANG | char_04 | 11 | 3 |  | 0x1 | 1 |
| 5 | XIA | XIAOYU | char_05 | 33 | 3 |  | 0x1 | 1 |
| 6 | JIN | JIN | char_06 | 13 | 3 |  | 0x1 | 0 |
| 7 | BRY | BRYAN | char_07 | 3 | 3 |  | 0x1 | 1 |
| 8 | HEI | HEIHACHI | char_08 | 10 | 2 |  | 0x1 | 1 |
| 9 | KAZ | KAZUYA | char_09 | 17 | 3 |  | 0x1 | 0 |
| 10 | STE | STEVE | char_10 | 32 | 3 |  | 0x1 | 1 |
| 11 | JAC | JACK-7 | char_11 | 12 | 3 |  | 0x1 | 0 |
| 12 | ASK | ASUKA | char_12 | 1 | 3 |  | 0x1 | 1 |
| 13 | DVJ | DEVIL JIN | char_13 | 5 | 3 |  | 0x1 | 1 |
| 14 | FEN | FENG | char_14 | 8 | 3 |  | 0x1 | 1 |
| 15 | LIL | LILI | char_15 | 24 | 3 |  | 0x1 | 1 |
| 16 | DRA | DRAGUNOV | char_16 | 6 | 3 |  | 0x1 | 1 |
| 17 | LEO | LEO | char_17 | 23 | 3 |  | 0x1 | 1 |
| 18 | LAR | LARS | char_18 | 20 | 3 |  | 0x1 | 0 |
| 19 | ASA | ALISA | char_19 | 0 | 3 |  | 0x1 | 1 |
| 20 | ITA | CLAUDIO | char_20 | 4 | 3 |  | 0x1 | 0 |
| 21 | LTN | KATARINA | char_21 | 15 | 3 |  | 0x1 | 0 |
| 22 | DNC | LUCKY CHLOE | char_22 | 25 | 3 |  | 0x1 | 0 |
| 23 | ARB | SHAHEEN | char_23 | 31 | 3 |  | 0x1 | 0 |
| 24 | MUT | JOSIE | char_24 | 14 | 3 |  | 0x1 | 0 |
| 25 | CRZ | GIGAS | char_25 | 9 | 3 |  | 0x1 | 0 |
| 26 | KZM | KAZUMI | char_26 | 16 | 2 |  | 0x1 | 0 |
| 27 | BS7 | KAZUMI | char_26 | 100 | 0 |  | 0x1 | 0 |
| 28 | NIN | NINA | char_27 | 28 | 3 |  | 0x1 | 0 |
| 29 | FRV | MASTER RAVEN | char_30 | 26 | 3 |  | 0x1 | 0 |
| 30 | LEE (LEE_1 / LEE_2) | LEE | char_31 | 22 | 3 |  | 0x1 | 1 |
| 31 | BOB | BOB | char_28 | 2 | 3 |  | 0x1 | 0 |
| 32 | MRX | AKUMA | char_29 | 35 | 2 |  | 0x1 | 0 |
| 33 | KUM (KUM_1 / KUM_2) | KUMA | char_36 | 19 | 3 |  | 0x2 | 1 |
| 34 | PAN (PAN_1 / PAN_2) | PANDA | char_37 | 29 | 3 |  | 0x2 | 1 |
| 35 | EDD | EDDY | char_33 | 7 | 3 |  | 0x8 | 0 |
| 36 | ELZ | ELIZA | char_35 | 36 | 3 | 0x1F4 | 0x4 | 0 |
| 37 | MIG | MIGUEL | char_34 | 27 | 3 |  | 0x1 | 0 |
| 38 | ZAK | KUMA | char_36 | 101 | 0 |  | 0x1 | 0 |
| 39 | YKZ | PANDA | char_37 | 102 | 0 |  | 0x1 | 0 |
| 40 | JA4 | TEKKEN FORCE | char_38 | 103 | 0 |  | 0x1 | 0 |
| 41 | YHE | HEIHACHI | char_08 | 104 | 0 |  | 0x1 | 0 |
| 42 | DEK | ? | char_40 | 105 | 0 |  | 0x1 | - |
| 43 | MRY | GEESE | DLC2_002_char_41 | 37 | 3 | 0x1F5 | 0x800 | 0 |
| 44 | MRZ | NOCTIS | DLC_003_char_42 | 38 | 3 | 0x1F6 | 0x1000 | 0 |
| 45 | ANN | ANNA | DLC5_chr_name_000 | 39 | 3 | 0x1FB | 0x2000 | 0 |
| 46 | LEI | LEI | DLC5_chr_name_001 | 40 | 3 | 0x1FC | 0x2000 | 0 |
| 47 | MAR | MARDUK | S2_002_chr_name_001 | 41 | 3 | 0x1FF | 0x4000 | 0 |
| 48 | AKI | ARMOR KING | S2_002_chr_name_000 | 42 | 3 | 0x1FD | 0x4000 | 0 |
| 49 | JUL | JULIA | S2_003_chr_name_000 | 43 | 3 | 0x1FE | 0x8000 | 0 |
| 50 | NSA | NEGAN | S2_003_chr_name_001 | 44 | 3 | 0x200 | 0x8000 | 0 |
| 51 | ZAF | ZAFINA | S3_001_chr_name_000 | 45 | 3 | 0x201 | 0x10000 | 0 |
| 52 | GAN | GANRYU | S3_002_chr_name_000 | 46 | 3 | 0x202 | 0x20000 | 0 |
| 53 | NSB | LEROY | S3_002_chr_name_001 | 47 | 3 | 0x203 | 0x20000 | 0 |
| 54 | NSC | FAHKUMRAM | S3_004_chr_name_000 | 48 | 3 | 0x204 | 0x40000 | 0 |
| 55 | KNM | KUNIMITSU | S4_001_chr_name_000 | 49 | 3 | 0x205 | 0x80000 | 0 |
| 56 | NSD | LIDIA | S4_002_chr_name_000 | 50 | 3 | 0x206 | 0x100000 | 0 |

- Hidden ids: 27 BS7 (Devil Kazumi, the Arcade boss), 38 ZAK ("zako" = Tekken Force soldier), 39 YKZ (young Kazuya),
  40 JA4 (Jack-4), 41 YHE (young Heihachi), 42 DEK (the practice dummy, "deku"). Their name keys are placeholders
  (they reuse another character's key). The paks hold story assets for them (`BP_StoryCharacter_YKZ / _YHE`, a YKZ
  voice bank, JA4 / DEK / ZAK meshes + ragdolls, HUD icon / name for YHE). Every per-character table already has
  entries for them, so they are candidates for "new character" slots.
- Codes that are not the English name: ITA Claudio, LTN Katarina, DNC Lucky Chloe, ARB Shaheen, MUT Josie, CRZ Gigas,
  FRV Master Raven, MRX Akuma, MRY Geese, MRZ Noctis, NSA Negan, NSB Leroy, NSC Fahkumram, NSD Lidia, KNM Kunimitsu,
  ZAF Zafina, GAN Ganryu, AKI Armor King, MAR Marduk, JUL Julia, DVJ Devil Jin, KZM Kazumi.

### 1.2 Moveset pointers and "is character X"

Details of the moveset format are in 11-movesets-armour-projectiles-models.md. The per-character facts:

| Address / field | What | Notes |
|---|---|---|
| player `+0x1520..+0x1540` | the fighter's 5 moveset pointers | static camera MOTAs at `+0x14A0` |
| `0x74ABE0(player, moveset)` | ApplyNewMoveset | runs after every loading screen (the hook point TKMovesets2 uses) |
| `0x759120` | GetPlayerFromID | |
| `0x36B220` | NetInterCS::MatchedAsClient | |
| `0x7490D0` | MOTA check | |
| fighter `+0xD8` | the character number that requirement 217 ("is character id X") compares | helper `0x6F46A0`; callers `0x6F6757` / `0x6F676E` read `[fighter + 0xD8]`, `0x6F6790` / `0x6F67B1` the other fighter's |
| fighter `+0xDA0` | next move address | play a move by hand: move timer 99999 + this field (TKMovesets) |

- Confirmed in game: a `.tkmvst` file (TKM2 header, LZ4 block, 19 tables to relocate) loaded onto another fighter in
  Practice gives the new character's stance and moves on the base fighter's model. Missing MOTAs are copied from the
  game's moveset.
- Pitfall: requirement 217 checks inside a transplanted moveset must name the number that is actually in the
  fighter's `+0xD8`. If they name another id they all fail; an intro that waits on one hangs (seen with Dragunov's).

## 2. Character Select: grid, cells, costume window

### 2.1 Grid data

| Address / field | What |
|---|---|
| `[0x34CE810]` | grid manager |
| `0x320060(mgr, col, row, flag)` | cell -> char id = `[[mgr+0x40] + row * 0x18]` -> int32[col]; 0xFF = empty |
| `[0x34D65B8]` | grid width W = 19 columns |
| `mgr+0x58` | a parallel grid, scanned by the availability check |
| `0x31FF80(mgr, char, flag)` | availability check: refuses only ids 43..56 when not owned; char 0xFE = random '?' |
| `0x4805C0(obj, ctx)` | the screen's set-up (rcx = screen object, rdx = context); called through a table, no E8 call sites |
| `0x482FE0` / `0x47E250` | panel set-up / redraw |
| `0x481A40` | per-side loop; both-picked gate at `0x481E42` (cmp P1 flag; cmp `[obj+0x93E]`) |
| `0x34D67B0` | offline battle type (0 Arcade, 1 Treasure, 2 VS, 3 Practice); already set on Character Select |

- The layout is data built at run time from `character_sequence_cs_*.bin` (the order per season; records of 0x13 =
  one row of 19 cells). The newest file `character_sequence_cs_s4_dlc2.bin` has 4 rows: row 0 is all empty (19 spare
  cells), row 1 = the DLC row `FF FF 37 34 33 31 2F 2D 2B 24 2C 2E 30 32 35 36 38 FF FF`, rows 2 and 3 = the base
  roster with `FE` (random) at column 9 of both. Random = column 9, row 2 (cell 47); cell 66 = the other special cell.
- Movie `SW_UI_CharacterSelect`: 76 panel clips `Panel_00..75` (4 x 19), about 52 used. Faces = image slots
  `Rep_CS_CH_PANEL_00..75` <- textures `CS_CH_PANEL_<code>` (exist for selectable codes only).

Per-side fields (screen object; the per-side blocks are 0x440 apart, so add `side * 0x440`):

| Field | What |
|---|---|
| `+0x4B0` / `+0x4B4` | cursor column / row |
| `+0x4B8` | cell = row * W + column (last drawn: `+0x4BC`) |
| `+0x4CC` | the side's decided costume = an index into the side's costume list (see 2.3) |
| `+0x4FC` | 1 for an active cursor; also 1 for the Practice dummy's cursor (not a "human" flag) |
| `+0x4FE` | confirmed |
| `+0x500` | 1 while the cursor is on the Random cell (set at `0x485294` when the hovered cell's character is 0xFE) |
| `+0x503` | costume window open |
| `+0x528` | list of the player's customized costume ids |

Not per side: `obj+0x16A` = the screen allows costumes; `obj+0xA68 + 8 * row` = each row's [first, last] filled
column. Last-used costume tables: `0x34D6100` / `0x34D6360` (player * 0x4B + char), written by `0x486780` and
`0x482C00(obj, side, &t1, &t2)`.

### 2.2 Adding or changing a cell (confirmed in game)

1. Hook the start of the set-up `0x4805C0`.
2. Write the character id into the grid cell before the original runs (for example a spare cell of row 1, column 17).
3. Let the original run: it computes each row's [first, last] filled column once, so the cell gets a real panel.

- A hidden id (41) planted this way gave a real panel, a pick, the VS screen and a fight - but the fight ran as
  character 8. Where 41 becomes 8 is not a static table (open).
- A second cell holding an existing character's id shows that character's face. To tell the two cells apart, use the
  confirmed side's cell index `+0x4B8`, not its character id.
- Practice picks the dummy after the player confirmed, so a pick made while the other side is confirmed is the
  dummy's.

Pitfalls:
- A cell planted after the screen opened gets no panel (the row bounds were already computed).
- `+0x500` is read all over the input handler (panel clip names, A = random pick, cursor moves). Never set it for a
  cell that is not the Random cell.

### 2.3 Costume window and button guide

- Input handler `0x484350(obj, side)`: pressed bits come from `0x3ED5F0` (return address `0x484878`). Bit 14
  (`0x4000`) = the costume window button (pad X and its keyboard key; the menu input manager gives both the same bit).
- At `0x484902` the press is taken only when the side's window is not open (`+0x503` = 0), the cursor is not on the
  Random cell (`+0x500` = 0; a silent skip, no sound) and the screen allows costumes (`obj+0x16A` != 0). Then the
  availability check `0x31FF80` (false -> error sound 0xCD at `0x48534A`), window open = `+0x503` word 1, sound 0xF0,
  costume default from `0x482CB0`. Costume window function: `0x485B40`.
- Costume list index (the value in `+0x4CC`): [0, stock count) = stock slot i, then the presets (slot 7 + n), then
  the player's customized costumes (slot 6 + the custom id from `+0x528`).
- `0x482CB0(obj, side, type, value)` turns a costume record into that index: type 0-3 -> itself; 7 -> stock count +
  value; 6 -> the custom id's place in `+0x528`, after stock + presets; else 0. Callers: `0x484AF1` (X), `0x484D9B`
  (direct pick), `0x48541C` (A), `0x485D19`, `0x4871AF`.

Button guide: `0x45C470(guide, id, r8, 0, 0)`, jump table `0x463610`. r8 != 0 adds one more entry
(`S5_002_opt_menu_000`).

| Guide id | Entries |
|---|---|
| 0x19 | versus_msg_003, chasel_msg_022 / 016 / 015; no costume entry (the game's guide when `obj+0x16A` = 0) |
| 0x1B | the same plus chasel_msg_019 with the X glyph (`0x4C98B0`) = the Customized Slots entry |
| 0x1A | 0x1B without versus_msg_003 |
| 0x1C | the guide while the costume window is open |

The guide is set at the set-up (`0x480C43`), in the per-side loop (`0x482035`), when the window opens (`0x484C2E`)
and when it closes (`0x485490`: 0x1A / 0x1B by `obj+0x159`). Nothing changes the guide on the Random cell: the game
leaves the costume entry showing there and only ignores the press.

## 3. Costumes in a fight

### 3.1 The costume block

One block per side in the fight settings: `cfg + 0xB8 + side * 0x460` (init `0x292C20`).

| Offset | Field |
|---|---|
| `+4` | slot (also at `+0x1B4`) |
| `+0xC` | 11 item rows of 0x1C: item hash (`0x4AD5E0(id)`), a dword, 0x14 bytes of colours |
| `+0x138..` | more item data |
| `+0x1B4` | a 0x1AC-byte outfit copy (first dword = slot) |
| `+0x360` | wide string |

Setters: slot `0x292CD0`; outfit copy `0x292E30(block, src)` (0x1AC bytes).

### 3.2 Slots

| Slot | Meaning |
|---|---|
| 0-3 | stock costumes (1P-4P) |
| 4 | Treasure Battle's ready-made customization (ignores the outfit data) |
| 6 | the player's own customized costume (+ outfit data) |
| 7..57 | presets: slot - 7 = index into the character's preset list `0x3261B0(preset table, char)` |

- Presets are item-set assets loaded by name (for example `leo_nehrusuits`, `lee_nobleman_silver`).
- Preset table `[0x34CE898]` (`customize_preset_table_cs_s3`): 51 records of 0x198 = u16 `0xFF00 | char`, then 25
  name pointer pairs. The number of presets differs per character - read the count, do not assume 8.

### 3.3 Loading

- Per-side routine around `0x40B600` -> `0x40D900(this, _, char, slot)` for stock / preset; slot 6 -> items from the
  block (`0x40AEB0` / `0x40ABC0`). Practice Quick Select conversion `0x40BE90` (customize record -> outfit rows).
- Item sets stream asynchronously (not through StaticLoadObject `0x93DE20`).
- The fight-settings slot decides the outfit. The player-info slot (`0x3CD690`, info `+0xC0A8`, custom id `+0xC298`)
  feeds the VS / rematch copies (`0x3CFCF0(info + 0x70) + 0xD8` = the 0x1AC outfit).
- The Treasure Battle opponent's costume is decided by a Blueprint: native `GetDesiredCostumeType` (exec thunk
  `0x672560` -> `0x28DA90` -> getter `0x292C10`), then `AsyncLoadItemSetFromCustomizeData`.

Pitfall: a slot the Blueprint does not expect (for example a preset on the CPU side, set too late) means it never
requests the opponent's outfit, and the load hangs.

## 4. The customization item table

`customize_item_data.bin`, list `[0x34CE870]`, 23692 records of 0x40.

### 4.1 Record

The field meanings combine the disassembly with the CSV columns of the community tool TKDataPatcher (GitHub
`DennisStanistan/TKDataPatcher`), which adds items by patching this file on disk from CSV files in
`Content\ModData\customize_item_data\`.

| Offset | Field | Notes |
|---|---|---|
| `+00` | u32 item id | char id x 10000 + n; common items = 2550000 + n. Must be unique |
| `+04` | -1 | |
| `+08` | name `<chr>_<slot>_<name>` | = the `CCI_` / `CI_` asset name |
| `+10` | u8 char | FF = common |
| `+11` | u8 slot | see 4.2 |
| `+12` | int16 -1 | |
| `+14` | u32 link | the `cmn_*` item this one instances; a common record links to itself |
| `+18` | name key / icon name | the two sources differ: the disassembly pass read an icon name here (`PAU_CUS_013`, `CMN_CUS_027`; textures in `ReplaceImages/CUS_ITEM`), TKDataPatcher calls the column the name key (`customize.bin` text) |
| `+20` | flags / group | -249 base items; -233 / -217 ... |
| `+24` | u16 unlock id | 1..14000 |
| `+28` | player costume | 1 = 1P, 2 = 2P, 0 = generic (Julia's default face / hair: 5); tested per bit by `0x323710` |
| `+29` | number of colour slots | 0 = not tintable |
| `+2B` | rarity stars 1-5 | |
| `+2C` | category / package | -255 base, -253 shop + price, -243 .. -232 Treasure Battle tiers, -212 / -211 / -207 DLC, -1 never unlocked |
| `+30` | u32 price | |
| `+34` | -1 | |

Items sync online when both players have the same item under the same id; otherwise the opponent sees the default
outfit.

### 4.2 Slots

| Slot | Code | Slot | Code |
|---|---|---|---|
| 1 | hed (head) | 10 | bdf (full body, 341 records) |
| 2 | har (hair) | 11 | bdl (lower) |
| 3 | hef (full head) | 12 | opu |
| 4 | oph | 13 | opl |
| 5 | gla (glasses) | 14 | exp (extra) |
| 6 | fac (face) | 15 | hit effects |
| 7 | fah (facial hair) | 17 | auras |
| 8 | fam (make-up) | 18 | suntan |
| 9 | bdu (upper) | 19 | mirror |

The exe's own slot names (`0x27DF6B8..`): HEAD, HAIR, LOWER, FULL_BODY, GLASSES, FACE, HAIR_ACC, UPPER_ACC,
LOWER_ACC, FACE_HAIR, MAKE_UP, FULL_HEAD, EXTRA, UNASSIGNED.

### 4.3 Order, index tables and lookups

Records are grouped by character in the file (Paul 0-477, ... Julia 19633-20115 = 483 records ...), the common items
(char 255) last, from record 23186. The list object keeps index tables built when the list is loaded:

| Address / field | What |
|---|---|
| `[obj + 0x40 + char * 4]` | the character's first record |
| `[obj + 0x124 + char * 4]` | the character's record count |
| `[obj + 0x208]` | the first common record |
| `0x329170(obj, 0)` | the list image = `[[[obj+0x28][0]] + 0x48]` |
| `0x3234D0(list, id)` | common-item lookup: from record `[obj+0x208]` on, compares record `+0x14` |
| `0x323710(list, char, bit, slot)` | walks the character's range only: record `+0` != 0, char `+0x10` <= 0x39, `(record[+0x28] >> bit) & 1`, slot `+0x11` |
| `0x323DB0(list, char, slot, TArray<record *> *out)` | the character's records with that slot (first entry = the slot's "nothing" record), filtered by `0x324B20` (rarity / category rule) |
| `0x323570(list, char, slot)` | how many (without the "nothing" one) |

The by-id lookup of a character item was not found.

Example (Julia, char 49): face `jul_fac` 490005 (slot 6, her only face), hair 490006-490483 (slot 2), Full Body
490121-490130 (slot 10), flags `+0x20` 0xffffff07 / 17 / 27.

### 4.4 Adding an item at run time (confirmed in game for a Full Body item)

1. Insert the new record inside the character's range in a copy of the list image; move every later record down.
2. Add 1 to the character's count, to the start of every later character, and to `+0x208`.
3. Provide the assets by name: `CCI_<name>` in `Customize/<CHR>/<SLOT>/` -> `CI_<name>` -> mesh (for example
   `CCI_jul_bdf_MIC`, `CCI_jul_fac_MIC`, `CCI_jul_har_MIC` for a skin on Julia).

A new Full Body item needs only the record + its CCI / CI / meshes; the exclusions (which other slots it blocks) come
with the slot, there is no extra table. Building the skin itself: see 08-custom-skins-models-voice-face.md.

Pitfall: an item appended at the end of the list is never listed for the character.

### 4.5 How the customization page uses the list

- The page gets a slot's items with `0x323DB0` and keeps its array at `+0xD0` (`0x40A330`). The thumbnail store
  `[0x34D60E8]` is filled from the same call (`0x46FCC0`, `0x4705C0`). `0x46D820` compares the store's sizes with the
  counts when a character is opened and reloads when they differ. An empty category is left out (`0x404B10`).
- To hide an item without touching the list: leave it out of both answers (`0x323DB0` and `0x323570`).
- 55 functions read the list, in two clusters: `0x404550..0x41B3E0` and `0x46D820..0x474880`. The loader class is
  `CCustomizeItemLoader` (`LoadCharacterCostume`, source file `Sequence\scene\CustomizeItemLoader.cpp`; asset name
  prefixes `CI_` and `CCI_`). The customize scene `CCustomizeChara` runs in the hidden stages `stgChr_cust` (id 23)
  and `stgChr_view` (id 24).
- Asset volume: `Character/Item` holds 91,468 of the game's 155,844 pak files.

## 5. Unlock state: bits and the unlock list

### 5.1 Unlock bits

Profile object `[0x34CE450]`; the unlock bit block = `profile + 0x1718`. It holds two bitmaps of 0x8CB bytes each:
the "unlocked" bits at `bits + 8` and the "seen" bits at `bits + 0x8D3`. Bit index = the unlock id (ids run up to
about 18000).

| Address | What | Notes |
|---|---|---|
| `0x2B83A0(bits, id)` | state getter (221 callers) | 1 = locked (id not valid per `0x2B8310`, or unlocked bit clear); 2 = unlocked, not seen yet ("NEW"); 0 = unlocked and seen |
| `0x2B8590(bits, id, value, notify)` | setter (155 callers) | |
| `0x2B84A0` | clear (8 callers) | |
| `0x2B8440` / `0x2B8470` | seen bit: clear / set | |
| `0x2B8410` | reset | memset 0x1196 bytes from `+8` |
| `0x2B1750` | ownership check for bought items | profile `+0x1708` |
| `0x501730` | "is anything NEW?" for Player Customize | walks the panel, title, title background and gauge lists and tests state == 2 |

`0x501730` uses: panel `0x325860 / 0x325BD0`, title `0x3222F0 / 0x326E60 / 0x326CE0`, title background
`0x3267A0 / 0x326B50`, gauge `0x3229B0 / 0x323040`; count `0x32A5E0`.

A mod's own unlockables do not need bits in the save: a hook on `0x2B83A0` can answer for ids above the game's range
from the mod's own storage, and the save stays untouched. In the gauge list, unlock id `0xFFFF` means "no unlock id"
and counts as owned (see 7.4).

### 5.2 `unlock_list_struct.bin` (list `[0x34CEA70]`, 1712 records of 0x10)

Record: `+0` u16 unlock id, `+2` u8 source, `+3` u8 class, `+4` u8 kind, `+8` u32 value, `+C` u32 amount.

| Group | Records |
|---|---|
| source 0 / kind 9 | 1031 records: the plain item unlocks |
| source 8 / class 1 | the fight-money bags, ids 2901-2975, amounts 1000 .. 1,000,000 |
| source 11 / kind 6 | per character (value = char id 0..56, amount 50 or 100; ids 299-393 and 2300-2323) |
| source 7 / kinds 2 and 3 | ids 600-708 |
| source 6 | mixed |

Ids go up to 17000 with gaps. The meaning of each source / kind value is not decoded.

This is the list that the result screen's treasure chest code searches (`0x338A20`): what a chest shows is looked up
here by unlock id.

## 6. Treasure boxes and Treasure Battle tables

| File | Layout | Meaning |
|---|---|---|
| `TreasureBoxWoodenData / RedData / SilverData / GoldenData / RainbowData.bin` (lists `0x34CEA30..50`) | records of 0xC: `+0` byte (0 = fight money, 15 entries per box; 1 = item), `+4` u32 unlock id, `+8` byte weight (84..244) | a box's possible contents |
| `TreasureBattleBoxRate.bin` | 8 records of 6: `+0` kind 0..7, `+1..+5` five percentages that add up to 100 | kind 0 = 45 / 30 / 15 / 5 / 5; kinds 1, 2, 7 = 0 / 0 / 0 / 0 / 100; kinds 4-6 = 0 / 0 / 0 / 70 / 30; kind 3 = all 0. Reading (not verified): columns = the five box types Wooden .. Rainbow, kind = the match kind (0 normal, 1-7 special match) |
| `TreasureBattleSpecialmatchPickoutRate.bin` | 7 records of 2: kind 1..7 -> percent | 20 / 10 / 0 / 20 / 25 / 10 / 15 (sum 100) = which special match is picked |
| `TreasureBattleSpecialmatchRate.bin` | 5 bytes: 0, 1, 2, 3, 5 | how often a special match comes up (exact use not decoded) |
| `TreasureBattleSpecialmatchFirstTimeRate.bin` | 5 bytes: 0, 2, 3, 4, 5 | same, first time |
| `TreasureBattleCPURank.bin` | 7 records of 5: `+0` signed rank offset +3 .. -3, then four percentage columns that each add up to 100 | how far the next CPU's rank is from the player's, for four situations (which column when: not decoded). Columns: 10/15/25/15/20/10/5, 10/15/25/50/0/0/0, 0/0/30/60/10/0/0, 0/0/0/90/10/0/0. `TreasureBattleCPURankMap.bin` goes with it |
| `TreasureBattleCharacterData.bin` (list `[0x34CEA10]`) | 400 records of 0x20: `+00` char id, `+08` player name ('superX70p', 'TX. Paul'), `+10` index within the character, `+12` u16, `+14` u16, `+18` costume set asset | the named CPU opponents of Treasure Battle |
| `TreasureBattleItemCharacterData.bin` (list `[0x34CE9F0]`) | 35 records of 0x28: char id, name ('PAUL RR'), three u16 at `+14 / +16 / +18` (11000-range, probably the unlock ids of the set's items), `+20` set asset `CS_<CHR>_TreasureB_<NAME>_the_Rainbow` | the special opponents wearing the rainbow sets |

Costume set assets: `/Game/Mode/TreasureBattle/Sets/<CHR>/CS_<CHR>_TreasureB_<n>_<name>`; 437 `CS_*` assets exist
under `Mode/TreasureBattle/Sets/`. A `CS_` asset is a complete outfit preset, so any opponent that needs a fixed look
can point at one.

## 7. Life gauges

### 7.1 `customize_gauge_tex_list.bin` (list `[0x34CE868]`, 95 records of 0x30)

| Offset | Field | Notes |
|---|---|---|
| `+00` | u16 gauge id | = the texture number NNN |
| `+02` | u16 sort key | the Player Customize page sorts by it; game values: 0 = the default gauge, 1..94 the others, all different |
| `+04` | u32 price | 300000, 200000 ... |
| `+08` | byte flag | 1 on DLC / season gauges |
| `+0A` | u16 unlock id | 0..0x4D for the base ones; 0x1E1 / 0x1E2, 0x1F8, 0x7D3, 0x7D5-0x7DA, 0x7E9-0x7ED, 0x7FC / 0x7FD; `0xFFFF` = none |
| `+10` | name key | `lifegauge_NNN`, `DLC_001_lifegauge_000`, `S3_001_gauge_002`, `S4_001_health_000` ... (text in `customize.bin`) |
| `+18` | `HUD_GAU_LIFE_NNN` | menu thumbnail, folder `CUS_GAU_LIFE` (DXT5 300 x 48) |
| `+20` | `HUD_GAU_LIFE_BACK_NORMAL_L_NNN` | big preview, back (DXT5 796 x 124) |
| `+28` | `HUD_GAU_LIFE_FRAME_NORMAL_L_NNN` | big preview, frame (DXT5 796 x 124) |

- The list object is 0xC0 bytes with a name buffer at `obj + 0x40`.
- Assets per gauge = 13 textures under `/Game/UI_common/Texture2D/ReplaceImages/`: `CUS_GAU_LIFE/HUD_GAU_LIFE_NNN`
  (thumbnail, about 15.6 KB) and `HUD_GAU_LIFE_{BACK,FRAME}_{NORMAL,DAMAGE,RAGE}_{L,R}/<same name>_NNN` (about 100 KB
  each). The game's BACK_000 is fully transparent; FRAME_000 has an opaque dark inside.
- Accessors: `0x3229B0(list, index)` -> gauge id; `0x3229F0(list, id)` -> index (linear search on the id word; not
  found -> 0); `0x323040(list, id)` -> unlock id; `0x322FE0` -> owned flag; `0x322AF0` -> the `+02` word; `0x322AB0`
  -> a dword; `0x322B30` -> a flag; `0x322F30` -> the name string.
- The game computes a checksum over the records' raw bytes (`0x296A80` -> CRC `0x556120`, count * 0x30). Its use was
  not followed further; be aware that added records change it.

### 7.2 How a gauge reaches the fight HUD

- `0x4C47A0(hud, side, kind 0..5)` is called six times per side from `0x4C497D .. 0x4C49F4`.
- The gauge id is the dword at `player data + 0x20 + 0xDC`, where player data = `0x3CDA60([0x34D55A0], 1) + 0x70`
  (through `0x3D66B0`; valid check `0x3D0F50`; else 0). It is the local player's choice, used for both sides.
- Index = `0x3229F0(list, id)`. The six accessors `0x322E30 / 0x322EB0 / 0x322DB0 / 0x322BF0 / 0x322C70 /
  0x322B70(list, side, index)` format the texture name from the record's id (`"HUD_GAU_LIFE_BACK_DAMAGE_L_%03d"`,
  `_R_` for side 1; formatter `0x278B50`) into the list's name buffer.
- Path = `"%s/%s_%c/%s.%s"` with the folder from the table at `0x343D8D8[kind]`; the texture is loaded by
  `0x454D80(hud + 0x20, path)` (the same loader as the Stage Select art).
- To force a gauge id for the fight HUD only: hook `0x3229F0` and change the answer for the one call whose return
  address is `0x4C4811` (function prologue `48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20`). Nothing is written to the
  save. Confirmed in game.

### 7.3 The Player Customize gauge page

| Address / field | What |
|---|---|
| `0x4FFB90` | the screen's set-up task; loads the movie `SW_UI_PlayerCustomize`, then calls the page build once |
| `0x5020E0(screen, ...)` | the page build |
| `0x503774..0x5038C1` | the per-record loop (screen object in r14) |
| `0x504450(table, entry)` | appends an entry (return address `0x503899`); count = table - 8, raised just before the call |
| `screen + 0x8C8` / `+0x8C0` / `+0x8E0` | gauge entry array / count / rows = (count + 1) / 2 (a 2-column grid) |
| `screen + 0x7F0`, `+0x838`, `+0x880` | sister arrays: panels (entries of 0x50), titles (0x48), title backgrounds; same entry head |
| `0x4FFF50` | sort comparator (`entry+8 <`, std::sort) |
| `0x5067C0(screen, id or -1, index)` | the big preview; -1 = the cursor's entry, index = `[+0x708] + [+0x710] * 2` |
| `0x4FF310(screen)` | "NEW" badge refresh: a fixed table of 35 unlock ids (the last three 0x7F0 - 0x7F2); for each one in state 2 it looks the id up in the four arrays |
| `0x504AD0` | reads the equipped gauge from the save (`0x2B1530` = `[profile] + 0x1714`, its only caller) |
| `0x506C60` | reads the player data (`0x3D66B0() + 0x20 + 0xDC`) into `screen + 0x7D0` / `+0x7E4` |
| `0x4FF5F0` | leave / save task (dialog `ctm_menu_203`) |

Entry made per record: `+0` gauge id, `+8` sort word, `+0xC` dword, `+0x10` owned flag, `+0x14` unlock id, `+0x18`
flag, `+0x20` name string; the preview textures at `entry + 0x48` / `+0x50`.

- The page is built from the list, record by record. Locked gauges are listed too; the only records left out are
  those with unlock id 0x1E1 / 0x1E2 while unlock id 0x1FA is locked. A record added to the list shows up on the page
  with no other change.
- The entries are sorted by the `+02` word. Equal keys come out in a random order. `+02` is read only by the page
  build (`0x50386F`).
- The big preview puts the entry's textures into `Rep_HUD_GAU_LIFE_BACK_NORMAL_L` / `Rep_HUD_GAU_LIFE_FRAME_NORMAL_L`.
  The movie draws its own bar fill over the frame: `Preview_mc.HUD_mc.GAU_Life_Frame_L_mc.GAU_Life_green_L_mc` (+
  `GAU_Life_mask_green_L_mc`), placed for the game's frames.
- On confirm, the leave task copies the screen's four choices to the save and to the player data (`0xA02CF0(rec)`),
  then requests a save with `0x24EDE0([0x34CD910], 0xA)`:

| Screen field | Save setter | Player data |
|---|---|---|
| `+0x7CC` | `0x2B1B90(id)` | `[pd + 0xD8]` |
| `+0x7D0` (the gauge id) | `0x2B1B10(id)` | `[pd + 0xDC]` (the only write in the customize code: `0x4FF7E0`) |
| `+0x7C4` | `0x2B1C10` | `[pd + 0xE4]` |
| `+0x7C8` | `0x2B1C90` | `[pd + 0xE0]` |

Open: how the lock / price display of an entry is drawn.

### 7.4 Adding a gauge at run time (confirmed in game)

1. Add records at the end of the list before the list's finish function `0x3230B0` runs (it turns offsets into
   pointers: header `+0`, record `+10` / `+18` / `+20` / `+28`). Keep the order of the game's records.
2. Give each new record a new gauge id N, a unique sort key (`+02`; renumber the game's keys to place the new entries
   where wanted, for example right after the default), and unlock id `0xFFFF` (counts as owned, shows no price, never
   "NEW") or an id the mod answers through `0x2B83A0`.
3. Name: the `+10` key goes through the system text table `[0x34CE9E0]` (system.bin, story.bin, customize.bin ...
   loaded by `0x334320`) and its lookup `0x333D90`. A hook on the lookup can answer a mod's own key.
4. Textures: provide the thumbnail and the frame / back textures named for N in a mounted pak. Copies of the game's
   `_000` texture assets with the asset name changed to the new number and new pixel data work.
5. If the frame picture carries its own bar fill, hide the movie's fill clip (SetVisible `0x458AD0`) while that
   entry is previewed.
6. To hide an entry on the page: skip the append `0x504450` for it and lower the count again.

Keeping the save clean: a mod can keep one of the game's own gauge ids in the save (`0x2B1B10`) and in the player
data when the page is left, and show its own entry as equipped on the page. The save then never holds an id the game
does not know.

Pitfalls:
- A new profile (`0x2B1570`) notes for each list position whether it is free: 301 places of 3 bytes per list (profile
  `+0x8EC`, steps of `+0x386`; gauges from `+0x1381`). So the order of the game's records must stay, and a list may
  not pass 301 records.
- Two records with the same sort key appear in a random order.

## 8. HUD paks, swapping a HUD at run time, round messages

### 8.1 What a lifebar / HUD pak replaces

All paths under `UI_common/`. Community paks fall into three kinds:

| Kind | Files |
|---|---|
| Simple bars | 4-6 textures `Texture2D/ReplaceImages/HUD_GAU_LIFE/GAU_Life_{green,red,redgrow,eff_damage,orange_anti,yellow_anti}` + a copy `flash/SW_UI_PlayerCustomize/GAU_Life_green`. These are the bar fill textures, shared by every gauge of the game |
| Full HUDs, textures only (about 156-161 files) | the bar fill; the default gauge's frames `HUD_GAU_LIFE_FRAME_{NORMAL,RAGE,DAMAGE}_{L,R}_000` (not the `BACK` ones); timer digits `HUD_GAU_TIMER/Num01_*`; round dots and thunder (`flash/SW_UI_HUD_GAUGE/RNDCounter_*`, `Thunder_L/R`); win-counter digits and words (`flash/SW_UI_HUD/Num03_*`, `TXT_WIN(S)`); about 57 name pictures per side (`HUD_CH_NAME_L / _R`) |
| HUDs with movies | replacement `SW_UI_HUD` and / or `SW_UI_HUD_Gauge` movies, sometimes `SW_UI_PlayerCustomize`, round-message textures in `flash/SW_UI_GameMessage` (about 117), `CUS_GAU_LIFE/HUD_GAU_LIFE_000` |

- Round dot textures seen in such paks: DXT5 56 x 56, 112 x 112 (1080p sets) or 448 x 448 (1440p sets). The game's
  dots are 40 movie pixels apart.
- Replaced `SW_UI_HUD_Gauge` movies that were compared had the same clip names and frame labels as the game's current
  one, so code that addresses clips by path keeps working with them.
- Replaced `SW_UI_HUD` movies that were compared were edits of the game's OLD movie (base pak, 47,871 bytes; the
  current one is 55,812). Missing in them: the Season 4 online display (`DT_RTT / DT_Delay / DT_Rollbk` L / R,
  `SlowIcon_L/R_mc`, `Slowdown0-5`, `Wireless0-2`). To keep that display, the edits have to be redone on the current
  movie.
- A pak can be recognised as a lifebar pak by files under `UI_common/Texture2D/ReplaceImages/HUD_GAU_LIFE*` or
  `UI_common/flash/SW_UI_HUD_Gauge/`.

Pitfall: frames follow the equipped gauge. `0x4C47A0` loads `..._NNN` for the player's equipped id, and these paks
replace `_000` only. With another gauge equipped a full HUD pak shows the wrong frame. Fix: give the fight HUD id 0
while such a pak is active (the `0x3229F0` hook in 7.2).

### 8.2 What is reloaded when (confirmed in game)

| Files | Looked up |
|---|---|
| `SW_UI_HUD`, `SW_UI_HUD_Gauge` (movies and their textures) | again at every fight load |
| `SW_UI_GameMessage` (movie + about 120 textures, for example `Moji_Fight_Set`) | once, about 10 s after the game starts; never again for a fight |

- A pak that starts or stops answering file lookups between two fights switches the HUD cleanly from one fight to the
  next, in both directions, with no leftovers.
- The gauge itself only changes when the fight HUD is loaded anew. A rematch that keeps the HUD keeps the gauge of
  the fight before.
- The round messages only follow a pak that is active when the game starts - or the movie must be reloaded (8.3).
- Round dots can be moved: the 5 clips `_root.GAU_Life_Frame_Area_<L|R>_mc.RNDcounter_<L|R>_<1-5>_mc` of
  `SW_UI_HUD_Gauge` take an X change through SetDisplayInfo once when the movie is set up, and keep it (the timeline
  no longer moves them).

### 8.3 Reloading the round messages while the game runs

The round messages' HUD object: global `[0x34D6630]`, made once by `0x4B87F0` from the factory `0x3EA870`; movie
at `+0x20`.

| Address / field | What |
|---|---|
| `0x4B88A0` | the object's task, started with `0x3FCBE0(obj, 3, task fn, 0, obj, 0x8000)` |
| `0x4D9190(movie manager [0x34D67D8], task, path 0x2829290, 1, 0, 0)` | loads `SW_UI_GameMessage`; waits (yields) until the manager has made the movie |
| `0x4DA630(manager, movie)` | frees the movie = clears the manager entry's "in use" byte `+0x3A` |
| `0x4B8850` | destructor: `0x459550(mv, 0)`, `0x452AC0(mv)`, `0x4DA630(manager, mv)` |
| `0x459550` | movie on / off; only writes two bytes of the wrapper (`+0xC4` / `+0xC5`) |
| `0x5463D0(task, 1)` | wait 1 frame; in the task's loop it returns to `0x4B8AB0` |
| `0x4B8C20(obj, kind, arg)` | shows a banner; refused when `[obj+0x2E]` is 0 or `[0x34D5C48]` != 0 |
| `0x4B8AF0(obj, kind)` | hides a banner (called from `0x2DA800` and `0x3FDD20`) |
| `0x454650` | watches the banner |
| `obj+0x28` | current banner (-1 = none) |
| `obj+0x2C`, `+0x2D`, `+0x2F` | movie wanted on = `[+0x2C] && [+0x2D]`, compared against the current state `+0x2F` |

- Movie manager entries: name string `+0`, wrapper `+0x28`, `+0x3A` in use, `+0x3B` pending. A movie of the same path
  that is still listed and not released is shared; one released but not yet dropped is waited for.
- After loading, the task hides 11 clips (Round, ReadyFight, TimeUp, KO, WKO, Great, Perfect, Draw, YouWin, YouLose,
  Continue, each `_mc`) and loops.
- Tasks are fibers (`0x5461F0` jumps to SwitchToFiber), so code called from inside a task may itself wait.

Reload recipe:

1. Hook the one-frame wait `0x5463D0` and act only on the call that returns to `0x4B8AB0` (the task's own loop).
2. Wait for a quiet moment: no banner (`+0x28` = -1), movie hidden.
3. Free the movie as the destructor does (`0x459550(mv, 0)`, `0x452AC0(mv)`, `0x4DA630(manager, mv)`).
4. Wait until the manager has dropped the entry (1 frame in tests).
5. Run `UWorld::ForceGarbageCollection` twice, waiting for each to finish (`world+0x844`).
6. Load again with `0x4D9190`, hide the 11 clips, set the movie's visibility from `+0x2C` / `+0x2D` into `+0x2F`.
7. Skip `0x4B8C20` / `0x4B8AF0` while the reload is running.

Result: about 250 ms per reload; the movie and its pictures are read again from the paks. Switching back and forth
repeatedly gave no crash, hang or stuck banner.

### 8.4 Storing many HUD paks compactly

- HUD paks are mostly empty texture space: 25 paks of 796 MB (791.5 MB of it DXT5) compress with zlib to about 27 MB.
  About half of the bytes are identical files shared between HUDs or between a HUD's 1080p and 1440p version.
- Uasset content does not depend on its path (identical bytes under two paths). So one stored copy can be served
  under any game path: a mod that answers the pak file lookup (FindFileInPakFiles, see
  05-files-paks-tables-saves-sound.md) for a game file can hand out the entry of a stored file under another name.
  Confirmed in game.
- A per-path shared pak cannot do this job: the same game path has different contents in different HUDs.
- Pak entries compressed with zlib in 64 KB blocks work when served this way, with unchanged load times (confirmed in
  game). In pak version 3 the block offsets are absolute file offsets. Whether the game mounts a whole pak repacked
  this way (method 1, block size lowered to the file size for small files) by itself was not tested.

Pitfall (for mods that draw their own graphics under the game's UI): on some stages (Blossom Shrine) a scene
execution (`0xC52CF8` on the stack) runs after the first immediate-list execution and paints over anything drawn
there. Drawing at the start of the Scaleform render (`0xF83550`) instead avoids it.

## 9. Player panels and titles

| List | Global | Layout |
|---|---|---|
| `customize_panel_tex_list.bin` | `[0x34CE888]` | 99 records of 0x40: id, flag, unlock id at `+0A`, name key, texture names `PL_CUS_PANEL_L / R`, `PL_CUS_CMT_L / R`, `CUS_PL_PANEL` |
| `customize_shogo_list` (titles; "shogo" = title) | `[0x34CE8A8]` | not decoded here |
| `customize_shogo_bg_list` (title backgrounds) | `[0x34CE8A0]` | 0x20-byte records, u16 key; lookup `0x326B50` |

- Readers of the panel list: `0x482E80`, `0x4D56E8`, `0x5020E0`, `0x5024A7`, `0x3F0F3B` (the last one = battle
  loading: the VS screen's panels).
- On the Player Customize screen the panels, titles and title backgrounds are built into arrays the same way as the
  gauges (7.3), and their choices are saved by the same leave task.

## 10. Character voices and the announcer

### 10.1 Files and event names

- Character voices: `Sound/Voice/<code>/` = one bank `AkBankVoice<CODE>` + events:

| Event | Use |
|---|---|
| `<p>_atck_*` | attack shouts |
| `<p>_dmg_*`, `<p>_ko_*` | damage, KO |
| `<p>_org_*` | special lines |
| `<px>_s00..s04` | intros |
| `<px>_w00..w02` | wins |
| `itm_<code>_NN` | item moves |
| `syvo_name_<p>` | the announcer saying the character's name (a separate asset) |

  The prefix is not always the code (Leo: `uni` / `un`).
- Announcer: bank `AkBankBattle`, events in `Sound/Battle`: `Play_Round1..9`, `Play_FinalRound`, `Play_Fight`,
  `Play_GetReady`, `Play_KO`, `Play_DoubleKO`, `Play_Perfect`, `Play_Great`, `Play_YouWin`, `Play_YouLose`,
  `Play_Win(s)`, `Play_Lose(s)`, `Play_TimeUp`, `Play_Draw`, `Play_Continu`, `Play_GameOver`, `Play_Chicken`,
  `Play_NewChallenger`, `Play_WelcomeToTheKing`, `Play_TheKingOfIron`, `RES_BANK_SYVO_CNT00..10` (the count),
  `RES_BANK_SYVO_CHICKEN / OOPS`, `syvo_great`, and 20 spare slots `Battle/yobi/se_yobi_01..20` ("yobi" = spare).
- Banks on disk: `WwiseAudio/Windows` (`AkBankstgNN.bnk`, `AkBankVoice*.bnk`, 642 .wem). A new announcer or voice
  pack = a replacement bank in a pak, or the mod's own audio played next to the game's.
- Example bank `AkBankVoiceJUL` (2.9 MB, events in `Sound/Voice/jul/`): 36 events, one audio file each (no random
  variants): 11 atck, 8 dmg, 9 org, `jl_s00..s03`, `jl_w00..w02`, `SE/se_jul_ragearts_whoosh`. A second bank
  `AkBankVoiceTKBowlJUL` serves Tekken Bowl. The bank's .txt (in the pak) lists every event and its source file.

### 10.2 The per-character voice table

| Address / field | What |
|---|---|
| `0x759040(char)` | -> the per-character info record (through a std::map filled lazily by `0x753600`) |
| `0x3443B40` + char * 0x80 | the static records in `.data` (char 0 `0x3443B40`, 1 `0x3443BC0` ... Julia (49) `0x3445040`) |
| record `+0x78` | -> voice descriptor {pointer, count} -> `count` records of 12 bytes: {u32 voice id, u32 face id, u16 group mask} |
| `0x789F50` | builds the run-time copy |
| `0x3524E20 + char * 0xA38` | run-time block: table pointer `+0`, record count `+0x92C`, per group a count + a 32-entry index list from `+8` (0x104 per group); all 0 until the game needs it |
| `0x28C9580` | group mask table (mask bit = 1 << group) |
| `0x7933C0` | the automatic attack shout (picks from groups 0 / 1) |
| `0x793510(fighter, value, face flag)` | plays a moveset voice cue |
| `0x789D10(char, group, index)` | -> the voice record |
| `0x793620` | plays the record; passes the face id to the face object (fighter `+0x20`) |

- Every voice record has its own facial animation: the face id (0x4000 + n on Julia) goes to the face object with
  every voice.
- Groups:

| Group | Use |
|---|---|
| 0 | weak attack shout (damage < 22) |
| 1 | medium attack shout (damage >= 22) |
| 2 / 3 | small / large damage |
| 4 | KO |
| 5 | moveset cues, sound value category 2 (attack + "org" lines) |
| 6 | moveset cues, category 3 (damage) |
| 7 | moveset cues, category 4 (KO) |

- Cue lookup in `0x793510`: cue = value & 0xFFF (0x3E7 = none); index = cue % (records in the group). Cues larger
  than the group wrap around.
- The exe's voice name table (`0x3439C78`, 1247 wide-string pointers `"/Game/Sound/Voice/<event>.<event>"`, ids
  0-0x4DE) is a legacy table: it holds names from older games and only 16 `_s_jul_*` names. Julia's voice ids
  (0xCD-0xDC, 0x5AF-0x5BA) do not index it directly. A voice id becomes the event through the character's sound
  manager asset (see 08-custom-skins-models-voice-face.md), not through this table.

### 10.3 Worked example: Julia

Her 28 records (table `0x28C6760`):

| Records | Events | Mask |
|---|---|---|
| 0-1 | atck_s01, s02 | 0x21 |
| 2-5 | atck_s03, m01, m02, m03 | 0x22 |
| 6-7 | atck_l01, l02 | 0x20 |
| 8-10 | dmg_s01-s03 | 0x44 |
| 11-13 | dmg_l01-l03 | 0x48 |
| 14-15 | dmg_ko01, ko02 | 0x90 |
| 16 | atck_s04 | 0x21 |
| 17-18 | atck_m04, m05 | 0x22 |
| 19-27 | org_01..09 | 0x20 |

Records 16-27 have voice ids 0x5AF-0x5BA (the Season 2 additions). Resulting cues:

- category 2: 0-7 = atck_s01, s02, s03, m01, m02, m03, l01, l02; 8-10 = atck_s04, m04, m05; 11-19 = org_01..09 (20
  lines);
- category 3: 0-5 = dmg_s01-s03, l01-l03;
- category 4: 0-1 = ko01, ko02.

(The order of the names was confirmed from her sound manager asset.)

In her moveset (2323 moves) the voice cues are carried by the sound properties `0x84C4` / `0x84C5` / `0x84C6` with
category 2 / 3 / 4 values and by the moves' voice-clip lists (category 2 cues 0-6 and 0xA on 39 of her own attacks).
Voice by move name uses property `0x84CB`: `jl_s00..s02`, `jl_w00..w02` (+ six `vra_*` moves with no such event).
Examples: Rage Art `Jl_RageArts_n` has `0x84C5` at frames 20 (cue 0), 65 (org_08), 210 (org_07), 319 (org_04), 365
(org_09); `Jl_RageArts01` at 17 (org_05), 125 (atck_m03); org_03 on `Jl_sFUN00_` frame 25; org_04 also on the four
`sDm_Aa_kaiten*` moves. org_01 / 02 / 06 appear only on the `SE_KIAI_n` test moves (their real trigger was not
found).
