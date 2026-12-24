# Coexisting with other mods (case study: T7 Plus)

What this covers: what happens when two code mods hook the same Tekken 7 functions, and how a proxy-DLL mod can run
side by side with a launcher-injected one. The example is T7 Plus (github flawlesslaughter/T7Plus), "Core" Beta
v2.14.3. Every fact about T7 Plus here is **static only**: it comes from reading that mod's files on disk. T7 Plus
was never run for this research. The chaining technique itself was confirmed in game with a stand-in DLL as the first
hooker.

Contents:
- [Load order: launcher injection vs. proxy DLL](#load-order-launcher-injection-vs-proxy-dll)
- [Two MinHook mods on one function](#two-minhook-mods-on-one-function)
- [Chaining inside the other mod's hook](#chaining-inside-the-other-mods-hook)
- [Return-address based hooks](#return-address-based-hooks)
- [Shared functions](#shared-functions)
- [Byte and table patches: the main menu](#byte-and-table-patches-the-main-menu)
- [Answering another mod's settings read](#answering-another-mods-settings-read)
- [The VS result window call sites](#the-vs-result-window-call-sites)
- [Stage list queries from outside the exe](#stage-list-queries-from-outside-the-exe)
- [Practice mode and savestates](#practice-mode-and-savestates)
- [Reference: T7 Plus features and hook targets](#reference-t7-plus-features-and-hook-targets)

## Load order: launcher injection vs. proxy DLL

T7 Plus consists of `T7PlusLauncher.exe`, `t7plus.dll` and `T7PlusUpdater.exe`.

1. The launcher must sit next to `TEKKEN 7.exe`. It builds the paths
   `<own folder>\TekkenGame\Binaries\Win64\TekkenGame-Win64-Shipping.exe` and `<own folder>\t7plus.dll`; no other
   place is tried.
2. It sets `SteamAppId` / `SteamGameId` to 389730 and starts the exe **suspended**.
3. It loads `t7plus.dll` with a remote `LoadLibraryW` thread and waits up to 15 s for it.
4. It loads optional add-on DLLs (export `T7PlusAddon_GetApiVersion`; `t7plus_extrastages.dll` is named), then
   resumes the game. Nothing loads `t7plus.dll` without the launcher.

A proxy DLL (`dinput8.dll`) is a static import of the exe, so it is loaded before `t7plus.dll`. Its `DllMain`
therefore runs first. But T7 Plus places its hooks at once, while a mod that first does start-up work on a worker
thread (about 0.65 s in the measured case) hooks later. Result: T7 Plus is the first hooker on nearly every shared
function.

How T7 Plus hooks: statically linked stock MinHook, hard-coded RVAs for exe time stamp `0x63EB1C19`, most hooks
behind a check of the function's first bytes (on "bytes mismatch" that feature group aborts). About 70 hooks plus
byte patches. On-screen text uses its own layered GDI window (class `T7PlusPunishOverlay`): no D3D / Present hook, no
DirectInput use; `XInputGetState` is called, not hooked. It exports `T7Plus_GetAddonApi(1)` (struct: version 1, size
`0x68`, a log function + 10 functions, undocumented).

## Two MinHook mods on one function

- The first hooker overwrites the function start with a jump (`E9`).
- The second hooker's byte check then fails, because it sees the jump and not the prologue. Without special handling
  the second mod's feature is simply off.
- If the second mod accepts the `E9` and hooks the function start anyway, it becomes the OUTER hook: game -> second
  mod -> first mod -> game. The first mod then sees the second mod's DLL as its caller. That breaks every hook of the
  first mod that picks call sites by return address (next sections).

## Chaining inside the other mod's hook

Stock MinHook layout (checked on 214 own hooks): memory blocks of 4 KB, cut into 64-byte slots. One slot holds the
trampoline (the function's own first instructions, then a jump back) and the relay (`FF 25`, an indirect jump to the
hook function). The `E9` at the function start points at the relay.

Recipe:
1. Read the function start. If it is the expected prologue, hook normally.
2. If it starts with `E9`, follow the jump. The target should be an `FF 25` relay.
3. Trampoline address = relay address & ~63.
4. Check that the trampoline's first bytes are the function's own expected prologue.
5. Hook the trampoline as an ordinary hook target.

The call chain becomes: game -> first mod's function -> its trampoline -> second mod's function -> its trampoline ->
game. Confirmed in game (MinHook inside MinHook) with a stand-in first hooker.

Effects:
- The first mod keeps the game's real return address, so its call-site tests still work.
- The second mod runs only when the first mod "calls on" to the original. Where the first mod never calls on, the
  second mod's hook never runs (see the table below).
- The second mod sees the first mod's DLL as its caller. To test for a game call site it must look one frame further
  up, at the game frame above the first mod's function.

## Return-address based hooks

Both mods pick out single call sites of a shared function by its return address. Known T7 Plus cases:

| Function | Return address (exe+) | What T7 Plus does there |
|---|---|---|
| `0x3ED5F0` newly pressed menu bits | within `0x5329A0..0x5329D0` | sets confirm (`0x1000`) |
| `0x5463D0` wait frames | caller `0x532999` | cuts the wait to 1 frame |
| `0x2A1970` set dialog button text id | `0x5289E5` | adds its row to the offline VS result window |
| `0x2A1970` set dialog button text id | `0x507F09` | online prompt |
| `0x2A1890` dialog chosen row | `0x528A00` | renumbers the chosen row of the VS result window |

It also reads its return address in its scene-request and label hooks. Any mod placed outside such a hook changes
what it sees.

## Shared functions

Functions hooked by T7 Plus that a second mod is likely to want too (all hooked by both mods in this case study).
"Calls on" = T7 Plus calls the game's original, so an inner hook runs.

| Address | What | T7 Plus log name | T7 Plus behaviour |
|---|---|---|---|
| `0x2A1890` | dialog: chosen row | DlgGetSelected | calls on |
| `0x30F6F0` | VS result answer | VsMenuWaitResult | calls on |
| `0x3ED5F0` | newly pressed menu bits | PollUiInput | calls on; adds confirm for some callers |
| `0x3F0E60` | battle loading set-up | SetupMakuai | own fast set-up when its "gameMode" is 0 (Practice); calls on otherwise |
| `0x3FA310` | offline VS result handler | End5OfflineRetry | not determined |
| `0x453950` | gotoAndPlay (label) | SwfPlayLabel | calls on |
| `0x453E70` | gotoAndStop (label) | SwfGotoLabel | calls on |
| `0x49D120` | dialog update | DlgUpdate | calls on |
| `0x4D1C70` | main-menu news update | MainMenuNewsUpdate | with HideNews: NEVER calls the game's function (hides the clip itself) |
| `0x4D27A0` | main-menu description | UpdateMenuDescription | acts only with its clean menu applied |
| `0x5463D0` | wait frames | WaitFrames | always jumps on; 1 frame for one caller |
| `0x20FFB80` | scene request | SetNextScene | calls on |
| `0x2C42D0` | list cursor mover | CursorUpDown | byte-checked; not determined |

T7 Plus also CALLS game functions that a stage or UI mod may hook, so those calls run through the other mod's hooks:

| Address | What |
|---|---|
| `0x32BD20`, `0x32BE50`, `0x32CF00` | stage table (its stage list and Random Stage pool) |
| `0x3CDA60` | player info find |
| `0x458AD0` | SetVisible |
| `0x4570E0`, `0x2C8620` | not named |

## Byte and table patches: the main menu

The game's main menu has 11 items.

| Address | What | Vanilla content |
|---|---|---|
| `0x4D2314` | item count instruction | `C7 83 BC 04 00 00 0B 00 00 00` = `mov [menu+0x4BC], 11` (the immediate is at `0x4D231A`) |
| `0x343D9B0` (.data) | label keys | story_menu_132, menu_main_12 (Online), menu_main_19 (Offline), S3_002_rep_000, menu_main_26, _30, _32, _31, _35, DLC_001_minigame_096, menu_main_37 |
| `0x343DA08` (.data) | action ids | 0, 1, 2, 3, 4, 6, 7, 8, 9, 11, 12 |
| `0x343DA38`, `0x343DA48` (.data) | per-item bytes | - |

T7 Plus's CleanMainMenu:
- It applies ONLY when the 10 bytes at `0x4D2314` are untouched; otherwise it logs "[Menu] ABORT" and changes
  nothing. A mod that patches the same instruction first switches that feature off, and the reverse.
- It writes: count 6; labels menu_main_12 / _23 / _24 / _26 / _32 / _37 (Online, VS Battle, Practice, Customization,
  Options, Exit Game - no Offline sub-menu); ids 1, 5, 6, 4, 7, 12; six `01` bytes in both byte tables; then its
  "applied" flag. Ids 5 (VS Battle) and 6 (Practice) are started by its own hooks on `0x4D2560`, `0x4D20F0` and
  `0x4D27A0`.
- Every one of its menu hooks does nothing without the "applied" flag.
- Its cursor restore clamps the remembered cursors `0x34D67A8` / `0x34D67AC` to 0..5.
  (Static only. Elsewhere in these notes `0x34D67A8` is read as the game-mode global; the two readings are not
  reconciled.)

Other T7 Plus patches: the Practice menu "Action 2" list and popup code; the CPU's AI-flag writes; an offline retry
reset at `0x3FA627`.

## Answering another mod's settings read

When two mods' features collide (for example both rebuild the main menu, or both add a row to the same dialog), one
can be switched off for the session without touching the user's settings file.

Facts for T7 Plus:
- Settings file: `<t7plus.dll's folder>\t7plus.ini`. When it is missing, T7 Plus writes its commented template.
- Every key is read once, at init, with `GetPrivateProfileStringW(section, key, L"", buf, 0x40, file)`.
- An empty answer means the default from code (1 = on). Otherwise the value is `wcstoul(buf, 0, 0) != 0`.
- Keys relevant to collisions: `[BootAndMenu] CleanMainMenu`; `[Rematch] RematchOptions` (the same flag gates the
  offline "Rematch - Random Stage" button and the online lobby options).

Recipe:
1. Hook kernel32's `GetPrivateProfileStringW` export from the proxy DLL's `DllMain`. The proxy DLL is a static import
   and loads first, so the hook is in place before the other mod reads its settings.
2. For a read of the chosen section / key from that file, answer "0". Pass every other read through unchanged.
3. Tell the user which feature of the other mod is off while both run. Make it a setting they can change.

## The VS result window call sites

The offline VS result window is built by a run of `call 0x2A1970` (set button text id; arguments: dialog, text id,
index, flag, a fifth on the stack). The last of them is at `0x5289E0` and returns to `0x5289E5`.

T7 Plus's extra button:
- Its hook on `0x2A1970` acts only for the return address exe+`0x5289E5`. It moves the four rows `S2_003_qsel_000` /
  `versus_msg_017` / `pause_menu_005` / `pause_menu_006` to indexes 2-5 and writes "Rematch - Random Stage" at index 1
  with `0x2A1980`.
- Its hook on `0x2A1890` (chosen row; return address exe+`0x528A00`) renumbers the cursor row while its "button
  added" flag is set: row 1 becomes 0 plus "random stage picked", rows above 1 are reduced by one.
- The flag is cleared only by the next `0x2A1970` call that returns to `0x5289E5`.

Consequences for a mod that builds its own rows in this window:
- Row indexes read from `0x2A1890` are already renumbered when the other mod's button is present.
- Keeping the other mod's button out needs BOTH call sites (`0x5289E5` and `0x528A00`) out of its sight; hiding only
  the first leaves the renumbering active.

## Stage list queries from outside the exe

T7 Plus builds its stage list from its own code, for every stage:

1. It walks the Stage Select order grid with `0x32CF00` over `[0x34CE9A0]` (32 x 11 cells).
2. Per id it asks `0x32B7B0(table, id)` "does the stage exist".
3. Then `0x32BD20(stage table, id)` (level name) and `0x32BE50` (bit 5).

Facts for stage mods:
- `0x32BD20` reads through a null record for an id that has no record: access violation at exe+`0x32BD3A`. Check with
  `0x32B7B0` first.
- A hook on `0x32BD20` that treats every call as "this stage is being set up" is misled by such list-building calls.
  Calls whose return address lies outside the exe must pass straight through.
- Custom stage slots placed in the game's own grid cells have records, so they appear in the other mod's list. Slots
  drawn in an extra row outside the grid do not.

## Practice mode and savestates

- Practice take-over: while T7 Plus records, plays back or punishes, it sets the dummy's fighter `+0x1570` to 0 (and
  `+0x14D8`), and back to 1 after ("the dummy is the CPU again"). It writes the Practice settings `0x3447824` /
  `0x3447828` (Action 1 / 2). A mod that needs "is the dummy a CPU" independent of this can use the Practice settings
  `0x3447820` (dummy is CPU) and `0x3447834` (level).
- Savestates (R3 save / L3 load): a hook on the battle tick `0x749CC0`; save and load use the game's own snapshot
  functions and cover the fight and the stage break state. Its frame counter is the game function `0x6E3330()`.
- After a load the frame counter is the saved one. The game keeps the fight state in a ring of 8 copies (see
  02-fight-state-input-and-rounds.md); a reader that takes the copy with the highest frame number gets a stale copy
  for up to 8 frames. The highest frame number then DROPS: that drop is a usable "time went back" test for any mod
  that tracks the fight frame by frame.

## Reference: T7 Plus features and hook targets

Features by `t7plus.ini` (defaults on):

| Section | Keys |
|---|---|
| `[BootAndMenu]` | FastBootSkip (logos, title, EULA, save notices, first-entry popups; the same switch makes its hooks `0x544B10` / `0x5445C0` answer "nothing to show" for the whole session), CleanMainMenu, SkipPracticeVsScreen, HideNewMarks, HideNews, FastVsLoading, FastOnlineLoading |
| `[Rematch]` | OnlineInstantRematch (only when the opponent answers its hello on its own channel), FastLobbySkip, SkipRttProbeOnRematch, SmartStageReset (offline VS rematch skips the stage reload when nothing broke), RematchKeepHud, RematchOptions, RandomStagePool, VsRandomStageForce |
| `[PracticeSavestate]` | R3 save / L3 load |
| `[PracticePunish]` | recorded punishes for the CPU dummy (`0x741FC0`, `0x743060`, `0x748F00`) |
| other | Practice wall placement / restart / guard toggles on Share + button |

Note for unlock mods: with FastBootSkip on, the game's unlock dialog (`0x544B10` add presenter, `0x5445C0` wait
input) reports nothing for the whole session. A mod that shows its own notices through that dialog may need
another route then.

Hook targets, with the name T7 Plus's log gives them (`?` = no name found). The names are a useful map of the exe:

| Address | Name | Address | Name |
|---|---|---|---|
| `0x4FA02` | ? | `0x4C5A70` | HudSetup |
| `0x2616F0` | PreResetCall | `0x4CFD80` | UpdateNewBadges |
| `0x2A1890` | DlgGetSelected | `0x4D1C70` | MainMenuNewsUpdate |
| `0x2A1970` | DlgSetButtonTextId | `0x4D20F0` | RestoreMenuCursor |
| `0x2AAD80` | FadeInstantClear | `0x4D2560` | ResolveMenuSelection |
| `0x2AB0D0` | FadeInWait | `0x4D27A0` | UpdateMenuDescription |
| `0x2AB150` | FadeIn | `0x4D3410` | MainMenuFirstPopups |
| `0x2AB290` | FadeOutWait | `0x52C180` | SwfSaveLoadAlertDialog::exec |
| `0x30F6F0` | VsMenuWaitResult | `0x52F000` | StageSelectStart |
| `0x3A1AC0` | IsRttMeasureFinished | `0x532910` | SwfTitle::exec |
| `0x3ED5F0` | PollUiInput | `0x5377B0` | ? |
| `0x3EE4B0` | OpeningMovie::isDone | `0x5445C0` | SwfUnlockDialog::waitInput |
| `0x3F0E60` | SetupMakuai | `0x544B10` | SwfUnlockDialog::addPresenter |
| `0x3F9D80` | End7PlayerMatchRevenge | `0x5463D0` | WaitFrames |
| `0x3FA310` | End5OfflineRetry | `0x5463E0` | wait seconds |
| `0x3FB4B0` | End34RankedQuickRevenge | `0x556170` | GameDebugLog |
| `0x422820` | CLogoMode::exec | `0x6DDBD0` | ? |
| `0x432C20` | CStartUpCheck::FetchWinRates | `0x741FC0` | UpdateInputBlock |
| `0x433360` | CStartUpCheck::TelemetryUpload | `0x743060` | FighterInput |
| `0x434B20` | CStartUpCheck::CosmosLogin | `0x748F00` | GetPadInput |
| `0x435D20` | CStartUpCheck::execEULA | `0x749CC0` | battle tick (logged as "HOOKED") |
| `0x435EC0` | CStartUpCheck::NoticeDialog | `0x755E10` | rec stop |
| `0x436090` | CStartUpCheck::exec | `0x75ECC0` | ? |
| `0x437D70` | PracticeReady | `0x12A9D20` | ActorDestroy |
| `0x44A020` | OpeningMovie::play | `0x13F9AC0` | ApplyDamage |
| `0x44F730` | UiMovieState | `0x13F9BB0` | ApplyRadiusDamage |
| `0x44F7E0` | UiMovieActive | `0x19F7300` | ExecFireImpulse |
| `0x44FAF0` | UiMoviePlay | `0x20FFB80` | SetNextScene |
| `0x44FE10` | UiMoviePrepare | `0x2C42D0` | CursorUpDown |
| `0x453950` | SwfPlayLabel | `0x333F70` | LocLookup |
| `0x453E70` | SwfGotoLabel | `0x535AA0` | RowLeftRight |
| `0x459550` | swf show | `0x536690` | RowBuilder |
| `0x45C1C0` | ? | `0x537F90` | RowConfirm |
| `0x46C740` | ServerSelect::wait | `0x539D30` | RowRefresh |
| `0x49D120` | DlgUpdate | | |
