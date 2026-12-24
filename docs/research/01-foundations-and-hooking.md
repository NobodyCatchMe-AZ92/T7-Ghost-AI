# Foundations: the build, the process, hooking, crashes, tools

What this covers: which build of Tekken 7 these notes describe, how a DLL mod gets into the process, which thread runs
what, how to hook without breaking the game, the general rules the game imposes on a mod, a consolidated "what not to
do" table, the research methods that worked, and the questions still open.

Contents:
- [The build](#the-build)
- [Rules the game imposes](#rules-the-game-imposes)
- [Loading a DLL mod and start-up timing](#loading-a-dll-mod-and-start-up-timing)
- [Threads](#threads)
- [Hooking safely](#hooking-safely)
- [How the game ends](#how-the-game-ends)
- [What not to do: crashes, hangs and their causes](#what-not-to-do-crashes-hangs-and-their-causes)
- [Research methods that worked](#research-methods-that-worked)
- [Open questions](#open-questions)

## The build

| Item | Value |
|---|---|
| Executable | `TekkenGame-Win64-Shipping.exe`, final Steam build |
| PE time stamp | `0x63EB1C19` (2023-02-14) |
| Engine | Unreal Engine 4.14-era shipping build, native C++ |
| Anti-cheat | no kernel anti-cheat |
| `.data` section | RVA `0x3437000`, size `0x6C1928` |

Existing public references that match this exe: TekkenOverlay's `memory-addresses-cache.yaml` is keyed to it (about 75
resolved byte signatures - known-good hook candidates). TekkenBot's struct offsets for game version 5.10 mostly still
hold.

## Rules the game imposes

- **Stay inert online.** The game has ranked play, so a gameplay mod should do nothing online. Two checks:

  | Address | What | Notes |
  |---|---|---|
  | `0x34D67A8` | game mode; 1 = online | Require the value 1 to hold for 1.5 s: offline menus flick through mode 1 for about 0.1 s when a mode opens |
  | `0x34CEEF8` | Steam lobby id | != 0 means in a lobby |

- **Disk only, never from a pak:** the list tables `Content\Binary\list\*.bin` (stage list, text tables ...; "list
  table" = one of the game's binary table files loaded at start) and the CRI movies `Content\Movies\**\*.usm`.
  Everything loaded through UE's file system (uasset, umap, textures, sound banks) can be overridden from a pak.
- **List tables are converted in place, once.** After boot the game turns the offsets inside a table image into
  pointers. A replacement image must be in the same state as the live one (see 05-files-paks-tables-saves-sound.md).
- **UE fatal errors are silent.** They raise exception code 1 from `0x83C210` and end the process without a crash
  dialog. The usual cause in mod work: an asset path with a bad name (for example a garbage art code) reaching
  LoadPackageAsync `0x8B9A90`.
- **Game memory moves.** The game frees and reallocates blocks between modes. Read game memory only through a guarded
  copy (SEH around the read), never through a raw pointer kept from an earlier mode.

## Loading a DLL mod and start-up timing

- A proxy DLL works: the exe imports `dinput8.dll` statically, so a DLL of that name next to the exe is loaded at
  process start and forwards the real exports. Five proxy names were confirmed in game; `dinput8.dll` is the one used
  here.
- Timing measured for a proxy DLL: its own start came about 16 s after the launch; the pak lookup was hooked and
  extra paks mounted about 3 s later, right after the first presented frames.
- Consequence: whatever the game reads before that (engine init, start-up sound banks, boot screens, fonts) cannot be
  replaced from a pak that a DLL mounts later. Those files need a pak in `~Mods`. Everything loaded later (menus,
  fights) can come from a late-mounted pak.

Pitfalls:
- Boot hang: a scan of the whole address space while the game was booting slowly was once blamed for a freeze. Never
  scan memory during boot. (The hang is not fully explained, see the table below.)

## Threads

| Address | What | Notes |
|---|---|---|
| `0x2620A6 -> 0x2633DE -> 0x260CF4 -> 0x6DDEC4 / 0x6DE209` | per-frame fight update chain | runs on the game thread |
| `0xF83550` | Scaleform render | |
| `0xBFDD50` | Scaleform scene exec | the call with return address `0xC52CF8` is the point where a mod can draw its own layer UNDER the game's UI |
| `0x5463D0(obj, n)` | wait n frames | used inside the game's coroutine-style state functions (Stage Select worker, chest screens) |

- UI work (Scaleform Invoke, table swaps, Character / Stage Select grid edits) must run on the game thread. Do it from
  a frame callback that a game-thread hook calls.
- A mod's own scanning and file work belongs on worker threads.

## Hooking safely

1. Before patching, compare the function's first bytes with the prologue you expect. Refuse the hook on a mismatch.
2. If the first byte is `E9` (a jump), another mod - or another module of your own - already hooks the function.
   Either chain onto the existing hook, or accept the leading `E9` knowingly. See 16-coexisting-with-other-mods.md.
3. Do not put an inline hook on tiny leaf functions with many callers. `0x3CDA60` (player info find, 266 callers)
   crashed fight loading when hooked; patch the one call site you need through a code cave instead.
4. Do not hook a set-up function when a later refresh function gives the same moment. Example: Stage Select's set-up
   `0x52D840` crashes when hooked; its refresh `0x52F060` is safe.
5. Strings handed to the game must come from the game's allocator `0x9C9D70`. The game frees them itself, and a
   string from the mod's heap crashes there.
6. Commands to a UI movie: if the game queues its command, queue yours too (`0x450F90`); a command run immediately is
   overwritten by the queued one.
7. A mode flag that the mod remembers itself outlives the mode. Code keyed on it also acts in later, unrelated fights
   (seen: a wrong pause-menu label in VS Battle, hidden result rewards). Also check the fight's battle type (see
   03-modes-and-fight-setup.md).

## How the game ends

- Every normal quit is `TerminateProcess(self, 3)` from the game's main thread (`0x241A26`, called from `0x25BB6E7`).
  `DLL_PROCESS_DETACH` therefore never reaches a DLL.
- UE's fatal-error path ends the same way. A crash on a mod's own thread ends the process with no exit call at all.
- To notice a normal end: hook `kernelbase!TerminateProcess` and `kernel32!ExitProcess` and act on a call for the own
  process.

## What not to do: crashes, hangs and their causes

Details for each row are in the file named in the last column.

| Symptom | Cause | Rule | See |
|---|---|---|---|
| Stage Select crashes (access violation in `0x3CD768` reading a small address) or exits silently | A copied stage-table image holds OFFSETS where the game expects POINTERS, or the reverse | A table copy keeps the string area and is converted when the live one is | 05 |
| Silent exit when Stage Select opens | UE fatal error in LoadPackageAsync `0x8B9A90`: a garbage art code builds a bad package name `SS_ST_*_<garbage>` | Art codes must be valid text and their assets must exist | 06 |
| Crash inside Stage Select's set-up | MinHook on `0x52D840` itself; panels added before the first cursor refresh; a stage record without a grid cell | Hook the refresh `0x52F060`; add clips after the first refresh | 06 |
| The stage table reports 65580 records | The count was written as 8 bytes, over the neighbouring field | The count is a WORD | 05 |
| Fight load hangs, opponent never appears | A costume slot the Treasure Blueprint does not expect | Set the costume before the Blueprint's first type query, and only to slots it handles | 07 |
| Result screen freezes | Chest movie started with 0 chests, or more than 3 | 1-3 chests, or do not start it | 04 |
| Crash at "CONGRATULATIONS" | Factory data with a std::string from the mod's heap (the factory frees it) | Strings for the game come from its allocator `0x9C9D70` | 04 |
| Crash while a fight loads | MinHook on the tiny leaf `0x3CDA60` (266 callers) | Patch the one call site through a code cave | - |
| A movie comes back or overrides the mod | A screen object removed at once; a movie hidden with `0x459550` (which pauses it) | Finish screens the game's way; hide a movie by scaling `_root` to 0 | 04 |
| A UI command is overwritten | The mod's ran immediately, the game's was queued | Queue yours too (`0x450F90`) | 04 |
| A clip stays invisible or snaps back | Script wrote a clip that a timeline tween owns | Move the parent clip instead | 04 |
| Floor break never happens in Ghost Battle fights | The round-end decision needs two non-CPU fighters | Patch the two checks per call | 06 |
| Boot hang (rare, slow boots) | NOT fully explained: the main thread waits inside its PeekMessageW loop (`0x799710 / 0x7B00B0`); once blamed on a memory scan by the mod | Never scan memory during boot; on the next hang take a dump BEFORE closing | - |
| "Hook failed" on a function that is already hooked | The prologue check sees a jump | Chain onto the existing hook, or accept a leading `E9` knowingly | 16 |
| Stale stage after a pick (wrong stage mod active) | Trusting the stage id globals during the load | Take the stage from the level-name call `0x32BD20` | 06 |
| A pick of a hidden character id fights as someone else | A mapping of hidden id 41 to character 8 (open question) | Apply moveset and model after the load | 07 |
## Research methods that worked

Static (the exe read from disk; function starts taken from the exe's `.pdata`):
- Disassemble at an RVA; list a function from its real start; list all callers of a function.
- Find every reference to a data address or string; every rip-relative reference to one address grouped by function;
  every instruction using a given displacement `[reg + disp]` ("who touches fighter `+0x6C0`"); every instruction
  with a given immediate.
- Class names from vtables through RTTI. Many game classes have no RTTI.
- Blueprint-callable natives by name: find the exec thunk, then the real calls inside it.
- The two big switch tables for moveset requirements and move properties: look up the code for one id (see
  11-movesets-armour-projectiles-models.md).
- Pak work: index all paks into one table, search it, unpack single files; read a package's imports, exports and
  names straight from the paks.
- Readers for the list tables, for `.tkmvst` moveset files (moves, cancels, requirements, properties, hit conditions,
  reactions, projectiles, aliases), for Wwise banks (event -> media) and for the reference skeleton of a cooked
  SkeletalMesh.

Live (read only, ReadProcessMemory from a separate process):
- Sample fields over time; dump the list objects of the running game.
- Diff two snapshots of `.data` (`0x3437000`, size `0x6C1928`) taken in two game states.

Inside the process (development builds only):
- A hardware data breakpoint (write-watch) to find who writes a field.
- Call-stack capture (`RtlCaptureStackBackTrace`) inside a hook; logging every distinct caller of a getter.
- A trace of every UI movie call.
- "Marker tests": make the effect visible (for example twist a bone 90 degrees), then see which code path shows it.

Other:
- Read a movie's clip tree from its `SW_UI_<movie>.bin` list file or from the extracted SWF.
- Verify generated assets offline with a package reader before the game sees them.
- Public reference projects, used for facts: TekkenBot, TekkenOverlay, TKMovesets2.

Pitfalls:
- A shell here-document or an inline script argument collapses backslashes: regex and byte escapes break, and `\b`
  in a C++ string becomes a backspace character (a file name came out wrong that way). Write such text from a script
  file and search the result for control characters.

## Open questions

- What a pick of a hidden character id carries into the fight (the id 41 -> character 8 step).
- The real asset-load trigger for an in-place opponent or stage change in VS (going through the scene loop works).
- Where the Character Select grid is filled from the sequence lists (static location not found).
- The stage record's parameter block (`+18..+27`) field by field; where wall layout and stage size live.
- Stage Select panels in a fourth row with their own thumbnails (there are only 33 image slots).
- The real cause of the boot hang.
- Unlocks and customization: the meaning of the unlock list's source / kind values; whether Player Customize shows or
  hides locked gauges / panels; where the chosen gauge / panel / title is stored in the profile; how one slot's item
  list is built (Full Body); the item flag bits.
- Mishima Building: that it starts inside and ends on the rooftop is static only; what the "secretly switching stage"
  flag changes; how stage id 8 leads to the `stg08_switch` level; where a stage's sub-level name list comes from.
- Movesets and models (all static only so far): does full armour really stop the attacker's throw animation and Rage
  Art cinematic; what hit points 0x32 / 0x33 / 0x36 / 0x37 resolve to on a Tekken 7 fighter; does the game take bone
  lengths and scales from a mesh's reference pose, and where does the gameplay skeleton (hit / hurt points) get its
  size; can extra mesh bones be driven through the bone matrix buffer; what requirement ids 175, 74 / 75, 265-273 of
  older games correspond to; how Alisa's rocket punch and Jack-7's laser are written (dump their live movesets).
  Later answers, where found, are in files 11 to 15.
