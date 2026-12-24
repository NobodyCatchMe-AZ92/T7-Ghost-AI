# Files: paks, Binary/list tables, text, saves, movies, sound

What this covers: how Tekken 7 finds its files (pak mounting, load order, one hook point for "which file answers"),
the binary table files under `Content\Binary\list` and their in-memory form, the text tables and name pictures, the
save files and the rule that keeps a mod from destroying a save, the loose `.usm` movies, and the Wwise sound chain.
Record layouts of single tables (stages, characters, customization) are in 06-stages.md and
07-characters-customization-and-unlocks.md.

Contents:
- [1. Pak files and mounting](#1-pak-files-and-mounting)
- [2. Binary/list table objects](#2-binarylist-table-objects)
- [3. Text and localisation](#3-text-and-localisation)
- [4. Other loose data under Content\Binary](#4-other-loose-data-under-contentbinary)
- [5. Save data](#5-save-data)
- [6. Movies (.usm)](#6-movies-usm)
- [7. Sound (Wwise)](#7-sound-wwise)
- [Appendix: list registry](#appendix-list-registry)

## 1. Pak files and mounting

### Where the paks are and who answers first

- Folder: `TEKKEN 7\TekkenGame\Content\Paks\` holds the game's `pakchunkN-WindowsNoEditor.pak` files and their `_P`
  patch chunks. `Paks\~Mods\` is the community's folder for pak mods. A typical modded install mounts about 128 paks.
- The engine is UE 4.14, pak version 3.
- Order: every `*_P.pak` gets order 103 (a rule inside Mount), a plain pak gets 3. A higher order is asked first.
  Within the same order the paks are asked in reverse name order, so `~Mods` paks answer before the game's own `_P`
  chunks.
- A patch pak (`_P`) holds newer copies of some files of its base pak; the newest copy wins.
- Lookups are per FILE, first hit wins.
- The game's own five paks (pakchunk0, 0_P, 1, 1_P, 2) hold 155,844 files, all uncompressed. Biggest folders:
  `Character/Item` 91,468 files, `UI_common/Texture2D` 21,319, `UI_common/flash` 4,716, `Sound/Voice` 2,090.

### Functions

`FPakPlatformFile` has vtable `0x2E84558` (41 entries, no RTTI). Its pak list is at `this+0x10` (data) / `+0x18`
(count); entries are 16 bytes: {order, FPakFile *}.

| Address | What | Notes |
|---|---|---|
| `0x1D7E9A0` | fn FindFileInPakFiles`(this, const wchar_t *name, FPakFile **out)` | asks each pak in order; every file open / exists / size call goes through it |
| `0x1D7E600` | fn FPakFile::Find`(pak, name)` | mount-point prefix test at pak `+0xC8` |
| `0x1D82B80` | fn Mount`(this, filename, order, mount path or null)` | creates a new FPakFile (size 0x150) via `0x1D770C0`; valid flag at `+0x149` |
| `0x1D80940` | fn start-up pak scan | |

### Mounting and overriding at run time

- A mod can call Mount while the game runs. Uncompressed, unencrypted version 3 paks are accepted, also when mounted
  late (after the game's first frames). Confirmed in game for a costume pack (`Character/Item` + thumbnails, 638 MB),
  lifebar textures (`UI_common` HUD_GAU_LIFE + a flash asset) and a voice bank
  (`WwiseAudio/Windows/AkBankVoiceBRY.bnk`): each takes effect at the next load.
- Choose the order to decide who wins. Orders above 103 answer before `~Mods` paks (orders 200+, 1000+ and 1500+ are
  confirmed in game).
- UE 4.14 has no unmount: a mounted pak stays for the session, and its file stays open (locked) until the game
  closes. To switch a mounted pak off, hook `FPakFile::Find` and answer "not here" for that pak.
- `FindFileInPakFiles` / `FPakFile::Find` is the ONE hook point for "which file answers".
- Level packages are NOT cached between fights. A fight load looks up each sub-level as `Maps/stgNN_<sub>.uasset`,
  then `.umap`, on the loader thread, every time. So a mod can switch a stage file per fight.

### Pak version 3 on disk

- Each entry: 53-byte header (offset, sizes, compression 0, SHA-1, ...) followed by the data.
- Index: mount point `../../../`, then the entries with `TekkenGame/Content/...` paths.
- Footer: magic `0x5A6F12E1`, version 3, index offset / size, index SHA-1.
- In the game's own paks every entry has the "encrypted" flag byte set to 1 although the data is plain (the package
  magic is visible at entry offset + 53). A reader must ignore that flag.
- A small pak writer is in the mod's public source.

### Pitfalls

- Another mod may already hook `FPakFile::Find` (a music mod that lets its paks answer only for the BGM bank /
  media, for example). A second hook must chain through the first; see 16-coexisting-with-other-mods.md.
- A package of another shape under the name of a package that is ALREADY LOADED crashes the loader. Replace a
  loaded package only with the game's own package carrying other pixels (same name, size, format, layout).
- A mounted pak cannot be deleted or rewritten until the game closes (the file is locked).

## 2. Binary/list table objects

`TekkenGame\Content\Binary\list\*.bin` holds 209 table files. They are loose files, read from DISK at boot (not
from paks). In memory each one is a "list object": loaded once at boot, on the heap, at the same address until exit.

### File format

| Offset | Type | What |
|---|---|---|
| `+0x00` | u64 | offset of the string area |
| `+0x08` | u16 | record count (the rest of that qword is other data) |
| `+0x10` | records | fixed size per file |
| after the records | strings | zero-terminated UTF-8 |

Text fields inside a record are offsets from the file start.

### Finding a list object

- All list objects are created in `0x33A900`: alloc `0x9C9D70`, constructor, vtable, store to a global. The globals
  are in `0x34CE000..0x34D0000`; see the appendix for the registry.
- Each list class has a name getter in its vtable (`lea rax, "Binary/list/x.bin"; ret`). Examples: `0x32B8E0`
  stage_list_console, `0x32D350` Stage Select order, `0x322760` cpu_stage_tbl. Searching for the file name string
  and its `lea` finds the class.
- Each list's data `+0` points to its own name.
- Parsers: generic `0x31E3E0`; the stage table has its own, `0x32C050`.

### The loaded image

- The loaded FILE IMAGE of a list object: `0x329170(list, 0)` = `[[[obj+0x28][0]]] + 0x48`.
- The game converts the image's offsets to pointers ONCE, some time after boot (not at load). Before that moment a
  text field holds an offset; after it, a pointer. A field value below 0x100000 is still an offset.

### Giving the game a changed copy

1. Wait until the list object exists (its global is non-null) and read its image pointer.
2. Build the replacement image in the SAME state as the live image at that moment (offsets or pointers).
3. Keep the string area in the copy.
4. If the copy is made before the conversion, convert the copy when the game converts the live image (watch a text
   field: below 0x100000 = not converted yet).
5. Keep the original image so it can be put back.

### Pitfalls

- A replacement image in the wrong state (offsets where the game expects pointers, or the reverse) crashes; this
  caused a series of Stage Select crashes.
- The count at `+0x08` is a u16. Writing a u64 count corrupts the other data in that qword.

### Files of interest

| File | Content |
|---|---|
| `stage_list_console.bin` | the stage table (see 06-stages.md) |
| `stage_list_table_cs_*.bin` | Stage Select order per season; the newest is used |
| `cpu_stage_tbl.bin` | one record: stages 00 and 07 |
| `cpu_chara_tbl.bin` | one record: chars 0x08 and 0x1A |
| `character_list.bin`, `character_panel_list.bin` | character table, Character Select panels |
| `character_sequence_cs_*.bin` | Character Select order per season |
| `customize*.bin` | item data, gauges, panels, titles ("shogo"), presets, colour rules |
| `customize_shogo_bg_list.bin` | title backgrounds; 0x20-byte entries, u16 key; lookup fn `0x326B50` |
| `item_icon_struct.bin`, `unlock_list_struct.bin` | item icons, unlock list |
| `TreasureBattle*.bin`, `TreasureBox*Data.bin` | Treasure Battle ranks, box rates and contents |
| `juke_box_struct.bin`, `scene_bgm_struct.bin` | jukebox and scene music |
| `SW_UI_<movie>.bin` | one per UI movie: its clip / text-field paths |
| `option_item_data.bin`, `gallery_*.bin`, `tips_list.bin` | options, gallery, tips |

## 3. Text and localisation

### Text tables

The text tables are list files too.

`system.bin` is the main table: 6038 records of 0x88 bytes.

| Offset | What | Offset | What |
|---|---|---|---|
| `+0x00` | key | `+0x38` | German |
| `+0x08` | Japanese | `+0x40` | Spanish |
| `+0x10` | English | `+0x48` | Russian |
| `+0x18` | Portuguese (BR) | `+0x50` | Arabic |
| `+0x20` | Spanish (LatAm) | `+0x58` | Traditional Chinese |
| `+0x28` | French | `+0x60` | Korean |
| `+0x30` | Italian | `+0x68` | a byte (+ FF fill) |

`+0x70 / +0x78 / +0x80` hold up to three related keys (for example a dialog's yes / no keys).

- `txt_day1.bin`, `txt_update_001..019.bin`: text added by patches / DLC (keys `DLC_00n_...`, `DLC2_...`, `S2_...`,
  `S3_...`, `S4_...`, `S5_...`). Files 001-009 use 0x88 records, 010-019 use 0x90 (one more field).
- `t_steam*.bin`: platform texts (0x88).
- All text tables together: 8,802 records / 8,417 keys.
- Variables inside a text are written `^v0^`.

### Functions

| Address | What | Notes |
|---|---|---|
| `0x333D90` | fn text lookup`(mgr, const char *key)` | 774 callers |
| `0x4570E0` | fn set a movie variable from a key`(movie, variable, key, ...)` | how text reaches a UI movie |
| `0x458020` | fn set a movie variable from raw text | |

A hook on `0x333D90` may return a UTF-8 string of its own. Confirmed in game for stage and character names.

### Key families

| Keys | Used for |
|---|---|
| `sel_stg*` | stage names + Stage Select labels |
| `chasel_msg_*` | Character Select |
| `stesel_msg_*` | Stage Select messages |
| `prc_*` | practice / pause prompts |
| `pause_menu_*`, `opt_menu_*`, `menu_main_*` | pause, options, main menu |
| `ctm_menu_*` | Customization |
| `tom_msg_*`, `online_other_*` | online tournament, other online texts |
| `com_yes_jp` / `com_no_jp` | yes / no |
| `char_00..39` + 15 DLC keys (`DLC5_chr_name_*`, `S2_00n_chr_name_*`, `S3_*`, `S4_*`) | character names; some characters have two keys |

A name key that several character records share (Kazumi 26 / her boss form 27, Kuma, Panda, Heihachi) belongs to
the FIRST record.

### Most names on screen are pictures, not text

Confirmed in game: the game writes a character's name as text only in Simple Select's list, and a stage's name
nowhere. Changing the text key alone does not change what the player sees. The pictures are in
`UI_common/Texture2D/ReplaceImages` (1 mip, pakchunk0 + its patch pak), all in the same metal lettering:

| Texture | Size | Where | Layout | Format |
|---|---|---|---|---|
| `CS_CH_NAME_<code>` | 920x112 | Character Select | face rows 30..79, centred on x 460, widest 906 | PF_DXT5 (PF_BC7 for KNM, NSC, NSD) |
| `HUD_CH_NAME_L_<code>` / `_R_<code>` | 380x52 | lifebars | face rows 16..35, L starts at x 7, R ends at x 372, widest 359 | PF_DXT5 (PF_BC7 for KNM, NSD) |
| `SS_ST_NAME_<art code>` | 872x104 | Stage Select title | | PF_B8G8R8A8 (PF_BC7 for codes 26..32) |
| `HUD_CH_NAME_<code>` | 104x48 | 18 files, named only by the story / episode load tables | | |

- The lifebar names have a chrome look with a hard black depth (4 px right / 3.5 px down) and a soft glow.
- Codes are the character table's (PAU, JUL ...). Lee has `LEE_1` (Lee) and `LEE_2` (Violet = text key `char_32`,
  no character record).
- The digits are not among the game's letters (a new name with a digit needs a drawn glyph).
- To replace a picture from a pak: use the game's OWN package with other pixels (same name, size, format, layout).
- A name the game is showing changes when its screen is opened again, at the latest after a restart.

## 4. Other loose data under Content\Binary

About 538 MB in all.

| Folder / file | Content |
|---|---|
| `mothead\bin`, `mothead\movelist`, `mothead\nua`, `mothead\mask` | per-character movesets, move lists, animation data |
| `dictionary\` (`dict.bin`, `ban0-2.bin`, `tss.bin`) | word filters |
| `subtitles\<CODE>\` | subtitles per character code (+ OP ...) |
| `BNBinLst`, `TKFOOTER` | markers |

Movesets: see 11-movesets-armour-projectiles-models.md.

## 5. Save data

### The files

Folder: `%LOCALAPPDATA%\TekkenGame\Saved\SaveGames\TEKKEN7\<account id>\` (Steam Auto-Cloud; `steam_autocloud.vdf`).
The folder name is the Steam account id's low 32 bits (the game formats it as "/%d").

| File | Size | Content |
|---|---|---|
| `global1.sav` | 254,144 = 0x20 header + 0x3E0A0 | the profile object's bytes `[0x34CE450] + 0x48 .. + 0x3E0E8` |
| `customize1.sav`, `customize2.sav` | 40,188,912 = 0x20 + 0x2653BD0 | the customize manager's two halves |
| `replay_sys.sav` | 0x20 + 0x200038 | replay system data |
| `replay_game_no1..6.sav` | 0x20 + 0x2CE3E0 | replays |

- The game asks for the names "global" / "customize" / "customize2"; a missing digit means "1".
- All files are encrypted, with fresh randomness per save: two saves of one account share no 8-byte block. They are
  not readable offline. A mod reads and changes save data IN MEMORY, through the game's objects below, and lets the
  game write the file. Do not write save files yourself.

### In memory

Profile / options object `[0x34CE450]`:

| Field | What |
|---|---|
| `+0x20` | the profile file name (std::string) |
| `+0x1718` | unlock bits |
| `+0x2930` | a mirror of the save record (money, rank, stats) |
| `+0x2BA8 + char * 0x28C` | own costume choice per character |
| `+0xA1E0..` | game options |
| `+0xA2F0` | the pending-notice table |
| `+0x3E0F0` | language |

Customize manager `[0x34CE668]` (size 0x4CC4850): the decrypted customization data stays here.

- A character's customization record: `0x2F9300(mgr, -, char, slot 0-9)` = mgr + 0x1D08C + `0x2F8E80(char)` *
  0xFB954 + slot * 0x280 + 0x2C. Indices >= 0x27 are in the second half at `+0x2670C5C`.
- Block word `+2` = mask of saved slots.
- The customize file names are behind `[0x3438738]` / `[0x3438740]`.

### The read and write routines

There is one reader and one writer for every save file. Both take `(handle, ctx, buffer, size, const char *name,
flag)`, wait inside the caller's coroutine and return the request status (0 = done, 1-3 = error). The names are
plain C strings. Both functions start with the same bytes:
`48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 30 0F B6 44 24 68`.

| Address | What | Notes |
|---|---|---|
| `0x3D8500` | fn save file read | callers: profile `0x2AFFCA` (in fn `0x2AFF70`), customize `0x2F985B` / `0x2F98AB`, replays `0x309747` / `0x3097C4` |
| `0x3D8650` | fn save file write | callers: profile `0x2B016A` (in fn `0x2B0110`, size 0x3E0A0), customize `0x2F9FA7` / `0x2FA08F`, replays `0x3098FF`.. |
| `0x2B0000` | fn profile save request | what a mod calls after changing profile data through the game's own functions |
| `0x297BC0` | fn the save request's gate | nine validity bytes; TRUE for a never-loaded profile |
| `0x3D8A60` | fn request destructor | copies a READ's data to the target and sets the target's done byte |
| `0x543455` | call site in the notice dispatcher | saves the profile after ANY notice window series |

Request object (0xC0 bytes): `+0x10` target, `+0xA0 / +0xA8` buffer / size, `+0xB0` 0 = read, else write. The
destructor copies a read's data to the target (`+0x20`) and sets the target's done byte (`+0x38`). Because the
destructor runs for both kinds, a hook on it sees reads AND writes.

### The rule: never cause a save before the profile has loaded

- The save files are read when the title screen is left ("press any button"), not at boot.
- The profile save request `0x2B0000` has NO "was the profile loaded" check: its gate `0x297BC0` is true for a
  never-loaded profile.
- So a save request before the title screen is left writes the DEFAULT profile over the player's `global1.sav`.
  The player's progress is gone.
- The game itself saves after any notice window series (`0x543455`). A mod that shows a game notice at the title
  screen causes a save without ever calling the save request.

Safe practice:

1. Do not call the save request, show a game notice, or run any self-test that touches profile data until the
   profile read (name "global", size 0x3E0A0) has finished.
2. Guard it in code: hook the reader `0x3D8500` and the writer `0x3D8650`. Remember each name that was read in this
   session. For a write of a name that was NOT read in this session, return 0 without writing (the callers
   `0x2B00E0` and `0x2F9FB1` treat 0 as "saved"). Confirmed in game.
3. Optionally copy each save file to a backup folder after its read has finished (on a worker thread; let a write
   of that file wait for the copy). A finished profile write leaves exactly 254,144 bytes on disk, which is a
   cheap check before copying.
4. Change money / unlocks only through the game's own functions plus its save request; see
   07-characters-customization-and-unlocks.md.

Working code for the guard is in the mod's public source.

## 6. Movies (.usm)

- Movies are CRI Sofdec `.usm` files, loose under `TekkenGame\Content\Movies\` (never in paks).
- Each has a small ManaTexture / ManaMovie uasset in the paks (`/Game/Movies/...`) whose `MovieFilePath` names the
  loose file.
- Stage previews: `Movies\Ui\StageSelect_<code>.usm`.

| Address | What |
|---|---|
| `0x33DF90` | fn open a movie by name`(player, name, mode)`; calls `0x33D7B0` |
| `0x2583160` | fn movie path builder |

- The movie thread opens `..\..\..\TekkenGame\Content\Movies\Ui\<file>.usm` with CreateFileW. A mod can serve a
  movie from another place (or a missing one) by redirecting that CreateFileW call.

Pitfall: a movie the game expects but cannot open can hang a load. A missing `Movies\Ui\Makuai_Start.usm` hangs the
load of a VS / practice fight. Check that a mod's install does not remove or rename loose movies.

## 7. Sound (Wwise)

### The chain from a UE event to Wwise

| Address | What | Notes |
|---|---|---|
| `0x25A7620` | fn UE event object post | event `[+0x18]` is an FName; name via `0x871CD0` |
| `0x25A7EE0` | fn post by FString | |
| `0x25C8380` | fn AK PostEvent by name`(name, ...)` | the best single hook point; rip `0x25C841B` inside it is seen for every fight event |
| `0x25C6990` | fn name -> event id | |
| `0x25C8140` | fn AK PostEvent by id`(id, game object, flags, callback, cookie, externals, playing id)` | |
| `0x4424F0` | fn the game's SetVolume (master volume) | |

- In a fight every event is posted by NAME.
- Both fighters' voices (`_s_<code>_*`) and the hit SFX (`RES_BANK_*`) play on ONE game object, the battle
  emitter. Footsteps play on another.
- An event id is the FNV-1 hash of the event name.

### Voice

- Voice call: `0x2DC340(_, fighter, "event")`. It loads the asset `/Game/Sound/Voice/<code>/<event>.<event>`
  (`0x4415C0`).
- `<code>` = `0x758650(fighter)` (character data `+0x68`). It is upper case, while pak folders may be lower case.
- A voice bank is a file such as `WwiseAudio/Windows/AkBankVoiceBRY.bnk`; a replacement bank in a pak takes effect
  at the next load (section 1).
- SFX have no asset path: they are posted by name on the emitter.
- Custom voices for a skin: see 08-custom-skins-models-voice-face.md.

### UI sounds

- Call `0x441270(0x440D10(), id)`; `0x440D10` returns the sound player singleton.

| Id | Sound |
|---|---|
| `0x111` | cursor move |
| `0x110` | Decide |
| `0xCD` | the refusal buzz (through `[0x34CE030]` -> `0x25F4B0` -> `0x20B5D50` -> vtable+8) |

- Named UI events also exist: `SE_Cancel` ...

### Music and announcer

- Stage music = bank `AkBank<stgNN>`, named in the stage record (`+0x40`); see 06-stages.md.
- Announcer events (`Sound/Battle/`): `Play_Round1..9`, `Play_Fight`, `Play_RevengeMatch`,
  `Play_SpecialRevengeMatch` (+ `SE_Revenge_SpecialRevenge_decide`).
- In a PostEvent-by-name hook, one event can be posted in place of another, or dropped so the mod can play a file
  of its own. Confirmed in game: `Play_Round1` -> `Play_RevengeMatch` plays as the round call. The Special line is
  longer and gets cut by "Fight!".
- Boss-screen thunder (the vanilla boss intro screens): `Sound/Battle/SE_Makuai_<BS7 | DKZ | HEI | HEI_SP | JIN |
  KZM | MRX | MRX_SP>` (AkAudioEvent, RequiredBank AkBankBattle).

### Tracing an event inside a bank

Path: event id (FNV-1 of the name) -> action -> sound -> media. This Wwise version stores an event's action count
as a u32.

Example, `SE_Makuai_HEI`: event `0x9CEA5D7B` -> action `0x10855E79` (play) -> sound `0x0AAE03D2` -> media
216518118, stored inside the bank (DATA +9852960, 458,992 bytes). KZM media is 755190853, MRX 388157177. These
sounds are 8.5-8.7 s, 48 kHz stereo, Wwise IMA ADPCM; vgmstream decodes them.

### Silence and stopping sounds

- The RTPC `BGM_Volume` at 0 silences the MUSIC only. Sound effects and a stage's ambience (which starts with the
  level, before the intro) stay. Confirmed in game.
- The master volume silences everything inside Wwise.
- A sound a mod plays itself outside Wwise (PlaySound, for example) ignores both, and the game's volume options.
- The exe exports the Wwise API by name (297 exports), so GetProcAddress on the exe finds it:

| Address | Export |
|---|---|
| `0x25CCAE0` | `AK::SoundEngine::StopAll(AkGameObjectID)` = `?StopAll@SoundEngine@AK@@YAX_K@Z` |
| `0x25CCC30` | `StopPlayingID` |
| `0x25C6360` / `0x25C6450` / `0x25C6490` | three `ExecuteActionOnEvent` overloads |
| (by name) | PostEvent, SeekOnEvent, SetState, GetIDFromString ... |

- StopAll on the battle emitter cuts both fighters' voices and move sounds at once. It leaves the music, the stage
  ambience and UI sounds alone. Confirmed in game.
- To keep new sounds out afterwards, drop posts on that emitter in the PostEvent hook (a win pose then goes on
  playing silently behind a covering screen). Confirmed in game.

### Pitfalls

- Another mod may already hook `0x25C8380` with a plain jmp. MinHook chains onto a leading E9; confirmed in game.
  See 16-coexisting-with-other-mods.md.
- The voice code is upper case, pak folder names may be lower case: do not compare them case-sensitively.

## Appendix: list registry

Every list object is created in `0x33A900` and stored to a global. The registry was read from the disassembly and
checked against the running game (read only). There are 83 lists in all; the table has the ones identified by name.
`[global]` is the list object; its file image is found as in section 2.

Not loaded at the main menu: `assist_guide_list` (`0x34CE7D0`), `movie_subtitle_list` (`0x34CE8F8`), the staff roll
lists (`0x34CE978..990`).

| Global | List | Notes |
|---|---|---|
| `0x34CE7D0` | assist_guide_list | not loaded at the main menu |
| `0x34CE7F8` | character_list | |
| `0x34CE808` | character_panel_list | |
| `0x34CE810` | character_sequence | Character Select grid |
| `0x34CE820` | commandimage_struct | |
| `0x34CE848` | cpu_chara_tbl | one record: chars 0x08 and 0x1A |
| `0x34CE850` | cpu_stage_tbl | one record: stages 00 and 07 |
| `0x34CE858` | customize_chara_list | |
| `0x34CE860` | customize_color_rules | |
| `0x34CE868` | customize_gauge_tex_list | |
| `0x34CE870` | customize_item_data | |
| `0x34CE878` | customize_motion_list | |
| `0x34CE880` | customize_palette_color | |
| `0x34CE888` | customize_panel_tex_list | |
| `0x34CE890` | customize_preset_exclusive | |
| `0x34CE898` | customize_preset_table_cs_s3 | |
| `0x34CE8A0` | customize_shogo_bg_list | title backgrounds; 0x20-byte entries, u16 key; lookup fn `0x326B50` |
| `0x34CE8A8` | customize_shogo_list | titles |
| `0x34CE8D8` | item_icon_struct | |
| `0x34CE8E0` | juke_box_struct | |
| `0x34CE8F8` | movie_subtitle_list | not loaded at the main menu |
| `0x34CE958` | safe_area_struct | HUD scale |
| `0x34CE960` | scene_bgm_struct | |
| `0x34CE978..990` | staff roll lists | not loaded at the main menu |
| `0x34CE998` | stage_list_console | the stage table |
| `0x34CE9A0` | stage order (stage_list_table_cs_s4_dlc2) | Stage Select order |
| `0x34CE9D0` | storymode_character_data | |
| `0x34CE9E0` | system text table | |
| `0x34CE9F0` | TreasureBattleItemCharacterData | |
| `0x34CEA10` | TreasureBattleCharacterData | the ranked ghost list of Treasure Battle |
| `0x34CEA18..28` | TreasureBattle BoxRate / CPURank / CPURankMap | |
| `0x34CEA30..50` | TreasureBox Wooden / Red / Silver / Golden / Rainbow | |
| `0x34CEA58` | unique_exclusion | |
| `0x34CEA60` / `0x34CEA68` | unlock_dialog lists | |
| `0x34CEA70` | unlock_list_struct | |
