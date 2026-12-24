# A skin as its own roster entry, and a new character on an existing fighter: names, select screens, rank, voice, portraits

What this covers: how a mod can make a costume behave like a character of its own (own name, portraits, voice,
subtitles, intro / win pose) while the game's data keeps holding the base character, and how to add a "new character"
that fights with an existing fighter's moveset and character id: its cell on Character Select, its entry in Simple
Select, lifebar name, rank and statistics, voice, glowing materials and the per-round resets a mod must redo.
Skins are named by code only (CHS, MIC, BRU, MIH, RAV); the new character is code MOK. Everything here was confirmed in
game offline unless marked otherwise. Online play was NOT tested with any of it.

## Contents

- [1. The special-skin system](#1-the-special-skin-system)
- [2. Saved slots, fights and the save file](#2-saved-slots-fights-and-the-save-file)
- [3. Rules that keep a skin safe](#3-rules-that-keep-a-skin-safe)
- [4. Building a skin: order, look-ups, fault finding](#4-building-a-skin-order-look-ups-fault-finding)
- [5. Base character notes (Xiaoyu, Eddy, skin maps)](#5-base-character-notes-xiaoyu-eddy-skin-maps)
- [6. A new cell on Character Select](#6-a-new-cell-on-character-select)
- [7. Simple Select: list, name, rows, costume](#7-simple-select-list-name-rows-costume)
- [8. Lifebar name and small portraits](#8-lifebar-name-and-small-portraits)
- [9. Rank and statistics for a character with no rank](#9-rank-and-statistics-for-a-character-with-no-rank)
- [10. Voice, subtitles, announcer](#10-voice-subtitles-announcer)
- [11. Which intro plays, and the intro skip](#11-which-intro-plays-and-the-intro-skip)
- [12. Glowing (self-lit) materials](#12-glowing-self-lit-materials)
- [13. Round changes and the per-fighter reset](#13-round-changes-and-the-per-fighter-reset)

## 1. The special-skin system

**Principle.** A special skin is a Full Body customization item of the base character that only the mod knows. The
game's own data always holds the base character: the saved outfit, the fight settings, the network packets. The skin is
put in at the last step, into COPIES of the outfit record handed to the loaders, and it uses only new asset names (one
pak, mounted at run time, replacing nothing). So removing the mod, locking the skin or going online always leaves a
valid base character.

**The parts and where each hooks in** (31 functions plus the item list's finish function). Details of the item list,
saving and unlock data: see 07-characters-customization-and-unlocks.md. Model, voice bank, subtitles and face: see
08-custom-skins-models-voice-face.md. Intro / win poses: see 09-custom-scenes-intros-win-poses.md.

| Part | Function(s) | What a mod does there |
|---|---|---|
| Item in the list | `0x324CE0` (finish function of the item list) | add one record to the data BEFORE the game finishes the list, then never touch it |
| Item's name | the game's text lookup | answer an own name key |
| Hidden while locked | `0x323DB0` (list of a slot), `0x323570` (count) | leave the item out of both answers |
| Preview | `0x417C10` item load, `0x418680` equip, `0x417F50` take off | hair, face and hat follow the body: same worn record, another file name; reload them after the OUTERMOST equip / take off |
| First load of a saved slot | `0x40FE90`, `0x2F9300`, path builder `0x406BF0` | hand over a copy of the saved record with the skin's body |
| Saving | `0x2FA0B0`, `0x2F89D0`, `0x2F9FE0`, `0x2F8DA0`, `0x2F94E0`, `0x2F96F0`, `0x2FA590` | skin body only in the working copy; what is saved = the base's default upper + lower |
| Fight | `0x40F510` (+ `0x406BF0` inside it) | compare the outfit with the saved slots, hand over a copy with the skin's body |
| Name, portraits | `0x454D80`, `0x31F600`, `0x482FE0`, `0x4E8790` | request the skin's picture instead of the base's |
| Voice | `0x7933C0`, `0x793510`, `0x735FA0`, `0x2DBE70`, `0x2DC340`, `0x485560` | mark the voice id for the skin's side, post the skin's own event |
| Subtitles | `0x449CD0`, `0x448C60`, `0x2E48C0` | own words and times |
| Mouth in the Rage Art | `0x767E30` | own timeline for cheeks + mouth |
| Intro / win pose | `0x6F88A5` (a case inside the move-condition evaluator; needs an own stub) | answer condition 588 |

**Order of installation.** Check that every hook can be placed BEFORE the item goes into the list, and place the two
that hide the item first. A missing pak or a function already changed by another mod then means "no item", never a
half-working skin. With several skins: copy the item list once and add all items in that one call, each behind its own
character's last Full Body item; a skin whose pak is missing is left out, the others still go in.

**The item record.** It is a base item: group -249, package -255, price 0, no colour slots, unlock id 0. A base item is
listed first of the Full Body items. An item's slot number is the file's MINUS ONE once the list is finished.

**Optional parts.** A skin works with only a model: no voice = the base's voice and subtitles, no mouth timeline = the
base's Rage Art face, no pose = the game's choice. So a skin can be tested from the model on.

**Telling skins apart in the voice queue.** The voice queue keeps 32 bits per id; a mark of `0x10000 x (skin index + 1)`
added to a queued voice id survives the queue and tells the post hook whose line it is.

## 2. Saved slots, fights and the save file

- The save file keeps the BASE outfit (the base's default 1P upper + lower, plus the slot's other items). The mod keeps
  its own note outside the save: slot number + a checksum (FNV-1a over the slot's 0x280 saved bytes).
- A note counts only while the slot's saved bit is set AND the checksum still fits. A slot changed without the mod, or
  another save file, simply shows the base character.
- A fight's outfit record carries no slot number. Compare it with the character's ten saved slots (0x154 bytes each).
  Two equal slots, only one of them the skin: the slot picked last on the select screens counts.
- Ghosts and the CPU need no code of their own: they wear the skin only when a setting puts one of the player's saved
  slots on them.
- Locked again = notes stay, slots show the base. Unlocked = the skin is back without saving again.
- Last line of defence: right before any write, look through every customization file and the profile; the skin's item
  id must never be in one.
- Before the first save with a skin, make a checked copy of `global1.sav`, `customize1.sav` and `customize2.sav` once.
- The customization page has ONE working copy for all characters: track whose it is and which of its slots show a skin.
- Online and replays: keep the base character (untested online). If the own side is ever allowed, the pose choice must
  stay the game's, because both PCs must play the same one.

## 3. Rules that keep a skin safe

Each of these cost at least one failed test.

1. **Never change a checksummed list after it is loaded, and never touch the game's data protection.** Swapping the
   item list in and out worked until the first purchase, which closed the game. Add the record before the list is
   finished and leave it.
2. **One saved slot of ANY character holding an item or panel the profile has not unlocked makes every customization
   save close the game.** Look there first when saving closes the game; it is usually not the skin.
3. **Mount the pak as soon as the save is read**, from the mod's own thread, not from a per-frame fight function: those
   do not run in the menus, and the first fight asks for the body before the files exist = invisible character. Every
   loader hook should ask "are the files there?" again and stay with the base if not.
4. **Every hat brings the base character's hair.** A skin needs its own copy of every hat, and each hat hair must name
   the HAIR's physics asset.
5. **Never ask "is this the skin?" by character id alone.** Both sides can be the base character with only one wearing
   the skin: voices, lifebar and subtitles must know the FIGHTER or the side (lifebar: the L / R letter in the picture
   path xor `[hud + 0x43]`).
6. **Request pictures before the screen's own loader runs**; its load wait then completes the mod's requests too. A
   screen that has finished waiting will not wait again.
7. **Some things skip their usual route.** The Rage Art's voices skip `0x793620`, and its subtitles come by number.
   Test the Rage Art on hit, miss and block.
8. **Borrowed textures follow the player's other mods.** If the skin points at a vanilla texture, a texture mod in
   `~mods` changes the skin too. Eyes and anything that identifies the skin must be own files.
9. **Own random choices use an own generator**, never the game's (the game's must stay in step for replays / online).

## 4. Building a skin: order, look-ups, fault finding

**The order that worked** (test each step before the next): model + face + materials -> skin detail -> colours ->
physics -> item in the list -> hair / face / hats in the preview -> saving -> fights -> unlock -> name + portraits ->
voice (a stand-in bank first, so the chain is proven before the real lines exist) -> poses, subtitles, mouth -> own
eyes, soft hair. Test per step: both sides, base against skin, rematch, the first fight right after the start, a
restart, locked.

**What to look up for each new base character**

| Needed | Where |
|---|---|
| Character code, default 1P outfit ids, hair / face ids, a Full Body item to use as template | the game's item list file; confirm the default outfit in a fresh slot of the customize block (see 07) |
| Hats and the hair they bring | `CharacterItem/<CHR>/HEAD/CI_<chr>_hed_*`, field `DependencyMesh` |
| Face joints, hair bones, physics assets, skin tone scalars, which eye material | see 08 |
| Voice slots and cue moments | the character's voice bank and subtitle file (see 08) |
| Intro / win poses: which exist, their lengths, how the moveset chooses | alias 0x8000 and its conditions (section 11; only read in full for Julia) |
| Rage Art: cue ids, subtitle numbers, face clips | move properties 0x84C5, 0x829F, 0x84C2 (see 08) |
| A skin tone from another character | her `MI_CH_<chr>_skin_body` used as the skin material |
| Second looks of the base (like Lee -> Violet) that also change pictures or the name call | see 07 |

**Finding a fault**

- "Invisible" = files not mounted in time. "The base's hair / voice in one place" = a route that skips the hook.
  "Wrong side" = rule 5.
- A crash on one particular vanilla item can be a damaged costume pak of another mod in `~mods`, not the skin. Check
  the other paks before debugging.
- Give the mod a switch that turns all skins off, for A/B tests.
- A deformed face or clipping: reproduce it offline in a model viewer first; enlarge the screenshot before touching
  physics.
- A pak built twice differs only in the textures' LightingGuid and the physics asset's ids. Compare builds by file
  name, not by size.

## 5. Base character notes (Xiaoyu, Eddy, skin maps)

**Xiaoyu** (base of MIH; read from the files)

- Skeleton: the same bone names and order as Julia's without `Spine2_OPT001-008end`. Scale 0.95 (Julia 0.98), but her
  `Head` is scaled UP to 1.089 (Julia's 0.892). A head that is only shifted onto the neck joint therefore sits wrong:
  fit it with scale + shift so the skin's features land nearest to the base FACE mesh's joints.
- Her face mesh writes the bone `HEAD` (body and hair: `Head`); the game compares bone names without case. File names
  differ in case too (`CI_xia_har_1P` with the mesh `SK_CH_xia_har_1p`).
- Her face mesh has 11 sections (own lip, tear and eye corner parts), 4 influences; the inner mouth and both eye parts
  have the same names and sizes as Julia's.
- Hair mesh chains under `Head`: `Hair_L_OPT001-015end`, `Hair_R_OPT001-015end`, `Hair_F_OPT001-011end`, with helper
  bones `transform3 / 6 / 9 / 12 / 15`. The helpers sit at the head joint WITHOUT the head's scale (handy to hang
  strands on).
- Hair physics asset `PA_CH_xia_har_1P`: 28 bodies, 23 joints; 5 still roots (`Hair_L_OPT001`, `Hair_R_OPT001`,
  `Hair_F_OPT001 / 004 / 008`). Joints: swing 5-40 degrees, stiffness 10000, twist locked; bodies: damping 5 / 20. A
  body may be jointed to any other body, whatever the bones' parents are. Short hair built on it works in game.
- Cut-out cloth (frayed hems, buckles, beads) = material `M_CH_Base_mask`: the colour map's alpha cuts (DXT5). A small
  template without baked-in shaders: `MI_xia_bdu_1p_old_mask` (3.8 KB; others carry 1.4 MB each).
- Skin tone scalars: Xiaoyu Multiply 1.2, Desaturation 0.05, Hue 0, RoughnessMax 0.65. Asuka (`MI_CH_ask_skin_face`):
  Multiply 1.3, Desaturation 0.05, Hue 0, RoughnessMax 0.6, SkinColor (1, 1, 1).

**Eddy** (base of CHS; read from the paks)

- Code `EDD` / `edd`, text key `char_33`. Full Body items: `edd_bdf_swim_fu`, `edd_bdf_swim_fu_santa`,
  `edd_bdf_higeuncle`, all under the common `cmn` folder (pakchunk1 `_P`).
- His only bare body is `SK_CH_edd_bdf_swim_fu` (207 bones), with six physics bones on the chest (`OPT0_bustL`,
  `OPT1_bustL`, `OPT1_bustL_end`, `OPT2_bustR`, `OPT3_bustR`, `OPT1_bustR_end`). No `PA_CH_edd_bdf_swim_fu` exists in
  the pak index.
- Skeleton, reference pose, cm: hip 120.7, Spine2 134.1, neck 161.9, head 173.2; shoulder joints (`L_Arm`) 52.3 apart,
  collar (`L_Shoulder`) at x 10.3; upper arm 31.7, forearm 19.2, thigh 46.2, shin 44.1, hips 21.0 apart, toe joint
  (10.5, 16.1, 3.2).
- His face features sit 4.1 cm higher above the head joint than the converted female source model's. A female skin on
  him needs its head length adjusted or the head is lifted by that much.
- Shoulder helper bones: `HLP_L_Shldr_B__offset` (parent `L_Shoulder`, at the arm joint), `HLP_L_Shldr_F__offset`
  (parent `HLP_L_CollarBone__offset`), `HLP_L_Arm_Top / _Mid__offset` (parent `L_Arm`), `Spine2side__offset` (the side
  of the chest).

**Skin maps** (measured)

- Skin `_S` maps are DXT1: red = specular strength, green about 161, blue 255. Mean red: Katarina's face
  `T_CH_ltn_face_S` 98, `T_CH_female_leg_S` 127, `T_CH_female_body_S` 164. The body's level on a face looks oily.
- Skin normal maps `_N` are DXT5 with alpha 255 (= rough).

**Pitfalls (models)**

- A source model's hair bones can be shuffled: names and places do not fit the weights. It shows only when the hair
  moves. For every bone, compare the middle of the hair it carries with the bone's own place; then read the strands
  from shared weights.
- A template mesh with vertex colours (`bHasVertexColors`; Xiaoyu's hair) keeps a colour list of the template's length.
  Leave out both the list and the flag when replacing its geometry.

## 6. A new cell on Character Select

The new character (code MOK) fights with an existing fighter's moveset and character id (Jin, id 6, in this project).
Its cell on the grid therefore holds an id that is already on the grid. Most of the work is telling the two cells apart.

**The grid.** The select manager is `[0x34CE810]`. Its rows are at `+0x40`: 19 int cells per row, the character id in
the low byte; `0xFE` / `0xFF` = no character. A mod plants its cell by writing an id into an empty cell.

| Address | What | Notes |
|---|---|---|
| `0x4805C0` | Character Select set-up | plant or empty the cell here; reading an unlock flag here makes an unlock show the next time the screen opens, no restart |
| `0x320060(mgr, col, row, flag)` | character id of a cell | |
| `0x32A5E0(mgr)` | row count | |
| `0x482D70(&col, &row, char, flag)` | find the cell of a character id | scans row 0.., col 0..18; FIRST match wins; other callers `0x484D04`, `0x485D73`, `0x485E3F` |
| `0x47FC90(obj, ?, side)` | per-side cursor start ("SwfCharSelect::entry") | stores the cell at `+0x4B0 / +0x4B4`; also sets `$playername_l / r`, `$wins_l / r` |
| `0x4867C0(obj, side, variant, force)` | name picture | shows entry `+0x48`[variant] of the character's picture map |
| `0x486410(obj, side, variant, force)` | big portrait | side 0 shows the cursor character's map entry list `+0x60`, side 1 `+0x78` |
| `0x4869F0` | rank picture | sets a texture only |
| `0x47E090` | shows `Rep_CS_CH_*_Anm` + `NAME_*_Anm` | plays `Select` / `CPU_Start` / `Normal` |
| `0x485560(obj, side, flag)` | decide | posts the announcer event `syvo_name_<code>` inside |
| `0x458370(movie, texture, name)` | set a movie picture | a grid cell's panel = `Rep_CS_CH_PANEL_<cell>`, cell = row * width + col |
| `0x31FF80(char, ..)` | "is this character available" | used by Simple Select and by availability checks |

Side block fields (side 1 = side 0 + `0x440`): `+0x508` cursor character, `+0x50C` character whose name is shown,
`+0x510` character whose big portrait is shown, `+0x51C` busy counter, `+0x4FC` a player's cursor, `+0x502` panel flag.

**Recipe: name and portrait for a second cell of one id**

1. Hook `0x4867C0` (name). It is called every frame by the side function (`0x47E0F8`), by the decide (`0x4858F1`) and
   by the cancel (`0x4844C1`); hooking the function covers all three. Unforced, it skips while `+0x51C` > 0 or the
   shown character `+0x50C` equals the cursor's `+0x508`.
2. Hook `0x486410` (big portrait). Unforced, it skips unless the shown character `+0x510` differs.
3. In both hooks, swap the picture map entry's slot for the duration of the call when the cursor is on the new cell.
4. When a cursor enters or leaves the new cell, set `+0x50C = -1` and `+0x510 = -1`. Otherwise the game sees "same
   character" and keeps the other cell's pictures.
5. Set the cell's own grid panel with `0x458370` on `Rep_CS_CH_PANEL_<cell>`. Because the panel is per cell, one cell
   can differ from another of the same id.
6. Rename the announcer event inside `0x485560` while the decided side is on the new cell.

**Portrait textures.** Use the base character's own pictures as templates (all DXT5, same sizes): `HUD_CH_ICON_L/R`,
`CS_CH_L/R`, `CS_CH_PANEL`, `TOU_CH_ICON`, `VS_CH_L/R_<code>_TK7_DEF` (kind `VS_CH_L/R`).

**The starting cursor.** The game keeps only a character id (last used) and finds its cell with `0x482D70`; the first
match wins. A second cell with the same id in an EARLIER row takes the cursor from the original. A mod must remember
which cell was used and correct the result.

**The player panel `PlayerInfo_L / R_mc`.** The screen's loop (`0x481A40..`, r14 = side block + `0x4FE`) shows each
side's panel EVERY frame at `0x481A9E` (`0x458AD0(movie, path, true)`) when `+0x4FC` and `+0x502` are set, unless
`[0x34CE228]` != 0 or `0x482E40()` is true. It hides them at the screen's set-up (`0x48095A`) and for Practice's dummy
cursor (`0x4845A6`). A mod mode that runs a CPU cursor through the Practice dummy flow (`+0x4FC` = 1) gets a panel with
no account ("NOT_LOGGED_IN"); keep it hidden by turning that one show into a hide in a hook on `0x458AD0`.

**CPU cursors.** `+0x4FC` = 0 is not the only CPU case. Practice's dummy has `+0x4FC` = 1 once the other side has
confirmed, and is a CPU pick too.

**Pitfalls**

- Same-character costume rule: when both sides have the same character id, the game gives one of them the 2P costume.
  It does so twice: in the fight set-up (`0x40CB3A..`, character reads `0x2C8620` at returns `0x40CB3F` / `0x40CB4B`)
  and in Simple Select's confirm (section 7). A character that wears the same id with another look must be left out of
  both, else the plain one gets 2P, and a later Simple Select keeps it.
- Any "no repeats" check a mod makes (for example a team mode) must compare id AND which cell, not the id alone.
- A tournament bracket box's character icon = `0x4E90D0(screen, idx, ch)`. The bracket only knows character ids. A
  different picture on a box: an own texture request (`TOU_CH_ICON_<code>`) set with `0x458370(movie [screen+0x978],
  texture, name [screen+0x888 + idx*8])`, and the mod must record which matches were fought as the new character.

## 7. Simple Select: list, name, rows, costume

Simple Select is the small character panel used for rematches and quick changes. It is the only place where a
character's name is drawn as text (see 04-ui-scaleform-and-screens.md); `char_06` reads "JIN" (uppercase).

**The list**

- Builder `0x47A9E0(obj, ..)` (one caller, `0x4784E7`) calls `0x3200D0([0x34CE810], std::vector<int> *out)`. That walks
  Character Select's grid and returns the ids sorted by each character's order byte (record `+0x2B`, read by
  `0x31E850`). A cell planted into the grid therefore shows up as a second entry of its id, next to the first.
- `0x3200D0` has 7 callers (`0x39A6D2 0x41759A 0x43B1A5 0x46C979 0x47AA78 0x48305E 0x51C66F`); Simple Select's call
  returns to `0x47AA7D`. Filtering the list in a hook that checks this return address hides a locked character here.
- Each id passing `0x31FF80(char, obj+0x651)` gets a map node (map at obj `+0x678`): node `+0x20` = list position,
  `+0x28` = character id, `+0x30` = picture requests.

**The name text**

- `0x31E480(mgr, char)` returns the record's text KEY (`char_06` ...). The key is set by `0x4570E0` and resolved through
  `0x333D90`.
- Call sites: `0x47C07D` (panel name; returns to `0x47C082`, node in the caller's `[rsp+0x30]`) and `0x47C3B0` (returns
  to `0x47C3B5`, node in `[rsp+0x50]`).
- A hook can tell two entries of one id apart by the node and answer a text key of its own, served by a hook on the
  text lookup.

**Panels and rows**

| Field / function | What |
|---|---|
| panel = `obj + 0x688 + panel * 0x378` | panel 0 = player (`+0x688`), panel 1 = CPU or player 2 (`+0xA00`) |
| `obj +0x641` | set = two players (VS): panel 1 is player 2's and its input reads player = panel |
| `obj +0x642`, `obj +0x5C8` | enabled flag; timer that must be <= 0 before a step |
| panel `+0x200` / `+0x208` | row cursor / row count |
| panel `+0x20C` | row id, from `0x478F30(obj, panel)`: 0 character, 1 Customized Slots, 2 side, 3 controller, 4 confirm |
| row tables | two players `0x28193B0` = 0 1 3 4; one player `0x28193C0` = 0 1 2 3 4; CPU `0x28193D8` |
| panel `+0x218` | side (0 = left) |
| panel `+0x220` | position in the character list |
| panel `+0x23C` / `+0x240` | costume slot / slot shown |
| panel `+0x24C`, `+0x250` | preset count, stock costume count (see slot -> costume below) |
| panel `+0x256` | must be != 1 for left / right to work |
| panel `+0x25C` / `+0x260` | character / character shown |
| `0x2C42D0` | up / down stepper |
| `0x47C430` | row highlight (labels "Select" / "Normal") |
| `0x47C010` | refresh; redoes list + slot only when `+0x25C` != `+0x260` |
| `0x47C570(obj, panel)` | costume value text `$OptionValue_L1` / `_R1`, from the panel's name list (`+0x0`, one `char *` per slot), when `+0x23C` != `+0x240` |
| `0x477090(obj)` | confirm (called once, right before `+0x5D8 = 1`) |
| `0x47B070` | cancel (`+0x670`) |
| `0x477050` | cursor sound (sound 0x111) |

**Left / right** = `0x479C10(obj, task, panel)` (one caller `0x47869A`, every frame per panel). With `+0x642` set, panel
`+0x256` != 1, row `+0x20C` = 0 and timer `obj+0x5C8` <= 0 it steps `+0x220`. TRIGGER bits (`0x3ED5F0(input, &bits,
player)`) wrap at the ends; REPEAT bits (`0x3ED510`, same arguments) stop there. Input object `[0x34D5B78]`; player =
`obj+0x641` ? panel : 2; left = bit 2 (checked first), right = bit 3. It plays the cursor sound only on a real step and
calls the refresh `0x47C010` at its end (`0x47A193`).

**Slot -> costume at confirm** (`0x47A2C3`): slot < `+0x250` = stock costume; the next `+0x24C` slots = presets (7 + n);
else a custom slot (type 6 + id `+0xC298`). The confirm reads both players' infos (`+0x10` character, `0x3CD630`
costume), applies the same-character pair swap and writes with `0x3CD690(info, costume)` at `0x4771C5`.

**Pitfalls**

- Skipping a list entry only in the refresh makes the cursor wrap round while a direction is held. Instead set `+0x220`
  BEFORE calling `0x479C10`, so the game's own step lands on the wanted entry (or, when held at the last shown entry,
  on the real end, where it stops silently). That keeps the game's rules and sound.
- Two entries of one id: the refresh sees "same character" and does not rebuild the costume list. Set `+0x260 = -1`.
- Rebuild the mod's view of the list at every list build, so a newly unlocked entry shows the next time the panel
  opens.

## 8. Lifebar name and small portraits

- Lifebar name: the game requests the picture `HUD_CH_NAME_L|R_<code>` at `0x4C4E7A` / `0x4C618F`. Replace the base's
  code with the own code in that request. Fight side = the L / R letter xor `[hud + 0x43]`.
- Lifebar face: the `HUD_CH_ICON_L / R_<code>` request, replaced the same way.
- VS screen portrait: `VS_CH_L/R_<code>_TK7_DEF`.
- Request the pictures before the screen's own loader runs (rule 6 in section 3).

## 9. Rank and statistics for a character with no rank

A character that fights with another character's id shares that character's save record: rank, promotion state,
per-mode play and win counters. To keep it "rankless" a mod must stop the writes and hide every display. The same hooks
give an "unranked battles" option for normal characters.

**The record.** A side's player record = `0x3D66E0(0x3D65E0(), side)`. Record `+0xC034` = character, `+0xC09C` =
promotion state.

**Stopping the writes.** The match end is `0x3D4950(ctx, winner, loser, draw)`:

| Step | Function | Does |
|---|---|---|
| not a draw, WINNER (if the player: kind `0x3D0E00(rec) == 1`) | `0x3D46F0` | calls the two below |
| | `0x3D3620(ctx, rec, other)` | winner's counters |
| | `0x3D1ED0(ctx, rec, other)` | winner's rank |
| LOSER (if the player) | `0x3D4610` | calls the two below |
| | `0x3D34A0(ctx, other, rec)` | loser's counters |
| | `0x3D1BC0(ctx, other, rec)` | loser's rank |

Skipping all four for a side's real record = no rank change and no statistics. Skipping only the two rank functions =
unranked but still counted.

**Promotion / demotion displays**

| Display | Mechanism | How to switch off |
|---|---|---|
| Intro banner PROMOTION / DEMOTION MATCH | `SW_UI_AppearStage` (object global `0x34D5CE8`); `0x2DAC10` writes its mode (`+0x10`) from `0x545310(side)` (record `+0xC09C`: 1 / 3 / 4 / 5 -> promotion, 2 -> demotion); exec `0x44AF00` invokes `_root.ShowPromotionPanel` / `ShowDemotionPanel` | answer 0 from `0x545310` for that side |
| Lifebar PROMOTION / DEMOTION CHANCE | HUD set-up `0x4C3900` (`0x4C3BFA..0x4C3C83`) calls `0x545310` only when `0x3034C0()` (the online session) says so. Offline it reads record `+0xC09C` itself (1-4 promotion, 2 demotion) and calls `0x4C2B00(hud, side, promotion)` (one caller): text `dan_up_btl` / `dan_dwn_btl` into `$Rank_L / R`, `RNK_M_*_mc.HUD_STATUS_NOTICE_Anim_*_mc` visible, gotoAndPlay "Up" / "Down" | skip the `0x4C2B00` call |
| Rank's after-match animation | `0x4C4379` stores `0x545310`'s answer at hud `+0x13C` per side; `0x4C33A0` plays 1 = `Normal_Promotion_Anim`, 2 = Demotion | follows from `0x545310` -> 0 |

**Rank displays to hide** (all Scaleform clips, hidden with the game's SetVisible `0x458AD0`)

| Screen | Clip |
|---|---|
| Lifebar | `RNK_M_L / R_mc` (screen side = battle side xor `[hud + 0x43]`) |
| Character Select | `CharacterSelect_mc.PlayerInfo_L / R_mc.RNK_M_L / R_mc`; win counter `...PlayerInfo_L / R_mc.DT_WINS_L / R_mc` (text like "13 W", filled by Invoke SetHtmlText) |
| VS screen | `Makuai_mc.PlayerInfo_L / R_mc.RNK_M_*` (hide again after the game's gotoAndStop) |
| Result screen | `_root.RankGauge_mc` (DisplayInfo `+0x30` visible, flag 0x40) |

**VS screen rage panel.** `Makuai_mc.Rage_L / R_mc` (L = battle side 0). Rows `Rageart_*_mc` (RAGE ART) and
`Rageattack_*_mc` (RAGE DRIVE, label "Rageattack"), each with icons `Rep_GAIJI_RAGEART / RAGEDRIVE_*_01..08_mc`
(gotoAndStop icon number or "Off") and text `DT_*_01..03_mc`. After filling them the game SetVisible's `Rage_L / R_mc`
itself. To hide the panel for one side (when the shown inputs would be wrong), turn the game's SetVisible(true) of that
side's panel into false and hide it again after any gotoAndStop inside it.

**Pitfalls**

- The winner and the loser use DIFFERENT functions. Hooking one pair left every win counting.
- The same four functions also run on STACK COPIES of a record in `0x3D3FD0` (the promotion preview, during loading).
  Those touch no save data. Compare the record pointer with the two real side records before skipping.
- The DisplayInfo read of a clip's visibility (`+0x30`) is not reliable on Character Select. Putting a READ value back
  left every other character's rank hidden. Show the clip again plainly (the game shows "no rank" through
  `RankBG_mc`'s "Off" label, not by hiding).
- A NEW movie must not get the old movie's "restore": reset the mod's per-side hide state when a new lifebar movie is
  created, or the base character's rank stays hidden in the next fight.
- Clear a "hidden by the mod" bit only once the show call has succeeded.

## 10. Voice, subtitles, announcer

Background on voice banks and events: see 08-custom-skins-models-voice-face.md.

**An own voice.** Build a sound bank of the character's own (here `AkBankVoiceJIN_MOK`): one carrier slot with several
lines (`jin_mok_jz_s00`, `_2` .. `_5`) plus the announcer event `jin_mok_syvo_name_jin`. Load it once when the files
are mounted. To play a line, call the intro / win route `0x2DC340(self, fighter, "jz_s00")` while a thread-local flag
makes the post call name the own event. The post returns the PLAYING ID; keep it to stop the line later.

**Replacing the moveset's named lines.** Every named line of a fighter passes `0x2DC340`. For the new character: an
intro / win pose name (`xx_s00` / `xx_w00`) schedules one of the own lines, anything else is dropped. When to start the
line: the pose's subtitle record gives the speech start. Subtitle file `Binary/subtitles/<CODE>/us/<CODE>_sub.bin`,
record:

| Offset | Field |
|---|---|
| `+0x0` | u32 size |
| `+0x4` | u32 start (frames at 60) |
| `+0x8` | u32 end (frames at 60) |
| `+0xC` | language |
| `+0x10` | name |
| `+0x24` | move |
| `+0x38` | text |

This covers 245 of 380 poses; for the rest use the loudest part of the original line (measured offline). Drop a
pending line when the battle phase moves on before its time.

**Silent in the fight.** Every fight voice (attack shouts, efforts, move cues, pain / KO, the Rage Art's) enters the
queue `0x735FA0(voice id)` from inside `0x793620` / `0x7933C0` / `0x793510`, which name the fighter first. Dropping the
id in the queue hook for that fighter covers all of them, the Rage Art's too (its cue skips `0x793620`). Returning
early from `0x793620` also keeps the game's lip movement off the fighter. Subtitles: skip `0x449CD0` and `0x2E48C0`
for that fighter.

**Announcer.** Character Select's decide `0x485560(obj, side, flag)` posts `syvo_name_<code>` inside; rename the event
while the decided side is on the new cell.

**Stopping a line.** `AK::SoundEngine::StopPlayingID(id, 0 ms, curve 4)` is exported BY NAME from the exe:
`?StopPlayingID@SoundEngine@AK@@YAXKJW4AkCurveInterpolation@@@Z`.

## 11. Which intro plays, and the intro skip

**The choice.** As an intro phase begins, the game puts each fighter on move alias 0x8000 (`<X>_Direct`). Its cancels
choose the intro through conditions:

| Condition | Test | Code |
|---|---|---|
| 546 | `(fighter +0x3B0 + counter) & 3 == N` | case `0x6F6C37` |
| 545 | the same value `% 3` | case `0x6F6C00` |
| 569 | round `== N` (global block `+0x200`) | case `0x6F6F48` |
| 588 | used by this project to force a chosen intro / win pose | case `0x6F88A5` |

No match falls to `<X>_sKAM00_` (alias 0x8001 = the idle): no intro, and the game waits for one that never comes.

**The intro skip.** The Start-button skip of an intro = `0x6E7950(fighter 1, fighter 2)` returning true (callers in the
phase 0 / 1 handlers, `0x6DF344` / `0x6DF548`). Use it to know when to stop an own intro line.

**Pitfall: a moveset swapped one frame too late hangs the intro.** A mod that puts another moveset on a fighter from a
per-frame tick does it AFTER the phase switch. The intro was already chosen from the previous moveset and is then
replaced with the new moveset's idle: a hung intro. A REMATCH (from the Rematch menu = battle phase 38) and a Simple
Select reload (phase 4 -> 0, fighters alive throughout) both switch with fighters loaded; only the switch after a
loading screen leaves a gap. So make the change in a hook at the START of the phase switch `0x6E4490` (section 13), for
EVERY switch into phase 0 / 1 from another phase.

## 12. Glowing (self-lit) materials

- The game's unlit translucent material for glowing character parts is `M_CH_simple_Emissive`. Parameters: `Intensity`,
  `Color01`, texture `Diffuse` (its alpha = opacity), plus a fixed Fresnel rim.
- Vanilla example: Kazuya's devil eye, `MI_CH_kaz_evileeye_emissive`: Intensity 0.2, Color01 (1, 0.064, 0), a texture
  that is a dim orange-red (152, 36, 0) everywhere, whose alpha is the shape.
- **The colour is Color01 x Intensity only.** The texture's colours never show; the texture gives only the shape
  (alpha). Tested by eye: a painted gold-to-red texture under a near-white Color01 at 1.1 = plain white; the same at
  0.15 = a dim flat teal-grey; Color01 (1, 0.5, 0.15) x 1.3 = orange-gold; (1, 0.06, 0.02) x 1.3 = red. Above about 1
  the colour washes towards white.
- A gradient (bright centre, darker edge, soft glow) therefore takes LAYERS: copies of the part, each its own mesh
  section and material instance, drawn in section order (translucent sections of one mesh keep their order). A set
  that worked: a faint halo copy 2.6 x wide (alpha 0.45 -> 0), the main shape 1.6 x, a core copy 1.0 x placed 0.2 cm
  further out.
- Real bloom cannot be requested per material; the halo layer stands in for it.

## 13. Round changes and the per-fighter reset

**The phase switch** is `0x6E4490(new phase)`.

| When | Call |
|---|---|
| Match start | `0x6E4490(1)` and `0x6E4490(3)` |
| Between two rounds | the round-end routine `0x6E9A40` tail-jumps to it with **4** (Arcade; a branch with 6 exists) |
| Match end | `0x6E4490(8 / 7)` from `0x6DE6F7` |

A per-frame tick never sees phase 4 between rounds: the battle phase reads 5 at the call and 3 a frame later. Hook the
function itself to catch round changes.

**The per-fighter round reset** is `0x746AD0(fighter, flag)`, called inside the phase switch for each fighter with
flag 1. It resets the move state and many fighter fields, and runs the item part `0x7470D0`: for items 0..0x59 it calls
the item-event object's slots `+0x130` / `+0x140` (OnReturnAbilityItem / OnItemAnimationStop), then `+0x120`
(OnItemReset). Event object = `0x731900()`, vtable `0x27ADF50`; `0x2D4CA0(obj, player)` sends OnItemReset via
`0x571340`.

Other callers of `0x746AD0`: `0x721FD3` / `0x721FE2` and `0x723D63` / `0x723D72` (both fighters, flag 0, fighter
`+0x8C4` cleared first), `0x74C8DD` (one fighter, flag 0).

**What a mod must redo.** A held weapon piece (for example Yoshimitsu's sword) takes its pose from this reset. A piece
shown, or a skeleton changed, AFTER the reset keeps the sword sheathed until the next round's reset.

1. Make model / piece / moveset changes at the START of the phase switch, before the original `0x6E4490` runs. The
   game's own reset then covers them.
2. If the change can only be made later (for example a Practice reload, where the mod's change comes about 20 frames
   after the game's load-time reset): wait until the new pieces have all existed for 3 frames, then call
   `0x746AD0(fighter, 0)` once on that fighter. No visible snap; the weapon is in hand after every load.

**Pitfalls**

- Replaying the item events by hand, or restarting the piece's anim instance (`AB_CH_base_Skeleton_C`), does NOT bring
  a sheathed weapon out. Only the reset does.
- A change made from a per-frame tick is one frame late for the intro choice as well (section 11).
