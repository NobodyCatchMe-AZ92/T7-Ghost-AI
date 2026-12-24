# Tekken 7 modding research notes

What the T7 Single Player Expansion project learned about Tekken 7 (Steam) while building its game modes, menus, stage slots,
skins and fighters. Published so other modders do not have to find it all again. Everything here was worked out on
legally owned copies of the game, offline.

## Conventions used in every file

- **Build:** the final Steam build of `TekkenGame-Win64-Shipping.exe`, PE time stamp `0x63EB1C19` (2023-02-14).
  Unreal Engine 4 (4.14 era) shipping build, native C++. Every address is for this build only.
- **Addresses** are exe-relative (RVA): add the module base. `0x4D27A0` = exe+0x4D27A0.
- **`[0x34CE998]`** = the pointer stored at exe+0x34CE998. **fn** = the start of a function. **`+0x1570`** = a field
  at that offset of the object being discussed.
- **How sure a fact is:**
  - *confirmed in game* - used by working code or seen in the running game;
  - *static only* - read from the disassembly or the files, not exercised;
  - *candidate* - a plausible reading that still needs proof.
  A fact with no marking is used by shipped code.
- **The machine:** a large, non-playable fighter converted from older data that the mod adds. Files 12-15 document
  what it took to make such a fighter work; it is only ever called "the machine" here.
- **CHS, MIC, BRU, MIH, RAV, MOK:** code names of the mod's special skins / its new roster entry. The facts about
  them apply to any skin or roster entry you build.

## Ground rules this research kept (and asks you to keep)

- **Online play is never affected.** Gameplay changes are offline only; only things that change nothing but your own
  screen may run online.
- **The game's own data protection is never patched, tricked or bypassed.** The notes say what it reacts to so that a
  mod can stay clear of it.
- **Saves:** never cause the game to save before the player's profile has loaded (see file 05).
- **No game files are redistributed** here: formats, layouts and addresses only.

## The files

| File | Look here for |
|---|---|
| [01-foundations-and-hooking.md](01-foundations-and-hooking.md) | the build, how a DLL mod loads, threads, safe hooking, a "what not to do" list, research methods, open questions |
| [02-fight-state-input-and-rounds.md](02-fight-state-input-and-rounds.md) | player objects, health, positions, the rollback ring, input, round flow, camera, movement |
| [03-modes-and-fight-setup.md](03-modes-and-fight-setup.md) | game modes, scenes, how a fight is set up, a CPU-driven side in VS Battle |
| [04-ui-scaleform-and-screens.md](04-ui-scaleform-and-screens.md) | Scaleform movies, native dialogs and menus, Character Select, Stage Select, result screens, HUD, render order |
| [05-files-paks-tables-saves-sound.md](05-files-paks-tables-saves-sound.md) | pak mounting and lookup, the `Binary/list` tables (with a full registry), text, save data, movies, sound |
| [06-stages.md](06-stages.md) | stage table, Stage Select grid, extra stage slots, walls and floor breaks, level-set switching, lighting |
| [07-characters-customization-and-unlocks.md](07-characters-customization-and-unlocks.md) | character records, costumes and items, unlock flags, reward windows, life gauges, voice table |
| [08-custom-skins-models-voice-face.md](08-custom-skins-models-voice-face.md) | building a skin: model files, rig, physics, outfit loading, names and portraits, voice bank, facial animation, materials |
| [09-custom-scenes-intros-win-poses.md](09-custom-scenes-intros-win-poses.md) | playing your own intro / win-pose scene: animation, camera, voice, subtitles; ki charge; skins online |
| [10-special-skins-and-new-characters.md](10-special-skins-and-new-characters.md) | a skin as its own roster entry, new cells in the select screens, lifebar names, rank displays |
| [11-movesets-armour-projectiles-models.md](11-movesets-armour-projectiles-models.md) | moveset layout, requirement and property ids, armour, projectiles, fighter models, converted movesets |
| [12-custom-fighter-fight-flow-and-fields.md](12-custom-fighter-fight-flow-and-fields.md) | match / round phases, scenes, the fighter object's fields, moveset rows, AI rows |
| [13-custom-fighter-hits-bones-models.md](13-custom-fighter-hits-bones-models.md) | hit and hurt areas, damage, reactions, projectiles, the bone-matrix buffer, driving a non-standard model |
| [14-custom-fighter-camera-effects-sound-hud.md](14-custom-fighter-camera-effects-sound-hud.md) | fight camera, head tracking, shakes, effects, sound and voice, subtitles, lifebar parts |
| [15-custom-fighter-traps-tools-open-questions.md](15-custom-fighter-traps-tools-open-questions.md) | crashes and traps, research methods, carrying values over from source data, open questions |
| [16-coexisting-with-other-mods.md](16-coexisting-with-other-mods.md) | two hooking mods in one process: load order, chained hooks, shared functions (case study: T7 Plus) |

Related guides in the repository: `docs/ADDONS.md` (using and making add-ons, the plugin interface),
`docs/TECHNICAL.md` (how the Ghost AI works, its file formats), `docs/DATASET.md` (the Ghost dataset),
`docs/MAINTAINING.md` (building, adding Ghost data, releasing).

## Tools that did the work

Ghidra / a disassembler for the exe; x64dbg and read-only memory probes from the mod's own DLL (log, never guess);
FModel, UAssetGUI and UE4 pak tools for the game's files; JPEXS FFDec for the Scaleform movies; Wwise tooling for
sound banks; Blender for models and animation; TKMovesets2 for movesets. Method notes are in files 01 and 15.

## Corrections

These notes are a snapshot. If you find an error or can close one of the open questions, please open an issue on the
mod's repository - corrections are welcome.
