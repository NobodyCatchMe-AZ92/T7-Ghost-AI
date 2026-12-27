# Changelog - T7 Single Player Expansion (formerly T7 Ghost AI)

Version numbers: the **number** changes when new features are added (v1.0a -> v1.1a), the **letter**
changes when the Ghosts get new training data or for a release of fixes (v1.1a -> v1.1b).

## v2.0d (2026-12-27) - Fixes
A release of fixes for v2.0c. The Ghost data and your settings, unlocks and progress stay as they are.

### Fixes
- **Special skins missing on some PCs**: the game could finish loading its item list before the mod was ready
  for it, and the special skins were then missing for the whole session. The mod now gets them in early enough.
- **Skip unlock popups in other languages**: the windows that show a money bag or an unlocked customization item
  were only skipped when the game runs in English. They are now skipped in every language (F1 "Skip unlock popups"
  in Ghost Battle, and always in Ghost Tournament and Team Battle VS Ghost).

## v2.0c (2026-12-27) - Fixes
A release of fixes for v2.0b. The Ghost data and your settings, unlocks and progress stay as they are.

### Fixes
- **Normal game installs**: the mod read some of the game's data files (the stage list, the text tables, movesets)
  as loose files, which only exist when the game's data has been unpacked with TKDataPatcher. In a normal install
  they are packed in one archive, so:
  - **Custom Stage Framework**: no stage mod got a Custom Slot - F1 said "no free slot (14 in use)" - and only
    Replace worked. The mod now asks the game itself for these files, so Custom Slots work on every install.
  - **One of the special unlockables** did not work as intended.
  - Some **special skins** did not use their own moves.
  - **Text add-ons** could not find the game's character and stage names.
- **End-of-match menu on Linux (Proton) and some Windows PCs**: the mod could not see that the game's
  result window was open, so its end-of-match menu never appeared and Ghost Tournament, Survival and Team Battle VS
  Ghost fell back into plain Ghost Battle after the first fight. Also, with F1 "End-of-match menu" switched off, those
  modes lost their way the same way; they now always open the menu they need.
- **Crash after one of the special unlockables**: loading a fight (for example Practice) after a match that used one of the
  special unlockables could crash the game.
- **An intro that never ended**: in the first match after starting the game, one of the special unlockables' intros could
  stand still and never end.

### Changes
- **Update check**: the button next to "New update available" now says **Go to the download page** and opens the
  mod's GitHub page (downloads are under Releases there).

## v2.0b (2026-12-26) - Fixes
A release of fixes for v2.0a. The Ghost data and your settings, unlocks and progress stay as they are.

### Fixes
- **Crash after a reward chest**: once a hidden reward's chest had opened in Ghost Battle, leaving for the main menu or
  closing the game could crash it.
- **Missing unlock window**: a reward's chest could open without the window that says what was unlocked (the reward itself
  was always given).
- **VS Ghost Opponent ignored your button setup**: buttons set to combinations (1+2+3+4, Rage Art, ...) did nothing,
  because the game keeps a separate Controller Setup for VS Battle and the mode used that one. It now uses your
  single player setup on either side, and changes made in its pause menu are kept there. VS Battle's own setups are
  not touched.
- **Custom Stage Framework**:
  - A stage mod with a large thumbnail picture covered part of the Stage Select grid; it is now fitted to its cell.
  - Stage Select froze on a custom stage whose preview movie (`.usm`) was missing; it now shows a still picture.
  - Stage mods packed in compressed `.pak` files showed another stage's pictures; they now show their own.
- The mod now starts only inside Tekken 7 itself, never in another program that loads its DLL. This was behind a false
  alarm from Kaspersky (the later v2.0a download already had this fix).

### More
- Ghost Tournament: new WINNER! artwork for Josie.

## v2.0a (2026-12-25) - Single Player Expansion
The mod is renamed from "T7 Ghost AI" to **T7 Single Player Expansion**. "Ghost AI" stays the name of the AI itself;
the `t7ghost` folder and `t7ghost.ini` keep their names. The Ghost data is the same as v1.4b's, plus two taunts
(see More).

### New offline game modes
The main menu's Offline list now reads: Arcade Battle, Ghost Battle, Ghost Tournament, VS Ghost Opponent, Team Battle
VS Ghost, Survival, VS Battle, VS Team Battle, Ghost VS Ghost, Practice.
- **Ghost Tournament**: a tournament bracket against Ghost Players (each with a name, a picture and things to say).
  Options: single or double elimination, 3-7 Ghost Players, Simultaneous Battles (the round's other matches are played
  during yours; off = fought one by one, Ghost against Ghost, for you to watch). A bracket screen between the fights, a
  WINNER! screen at the end, and rewards for winning.
- **Survival**: Ghost after Ghost with one health bar; the menu shows your best streak.
- **Team Battle VS Ghost**: a new team select screen - a team of 1-8 characters with their costumes, then the CPU's
  team. One-round fights, the winner stays on with the health left plus a little, the last team standing wins.
- **VS Team Battle**: Team Battle for two players on one PC.
- **VS Ghost Opponent**: pick your side, your character, the CPU's character and costume and the stage, played like a
  VS Battle. A character without a Ghost is played by the game's CPU at your Arcade difficulty. The result window's
  Rematch row switches between the same stage and a new one.
- **Ghost VS Ghost**: pick two characters and a stage, then watch their Ghosts fight.

### Custom Stage Framework
- Stage mods get **their own slot on the Stage Select screen** (14 Custom Slots: 29 -> up to 43 stages) instead of
  replacing a stage. One folder per stage in `Win64\Custom Stage Framework`: the stage's `.pak`, optionally
  `thumbnail.png` / `.jpg` and `title.png`. F1 > Custom Stage Framework lists the stages and how each is used.
- The Ghosts know the walls of custom stages (wall maps are made from the stage's own files where needed).
- Each custom stage can have its own music in the Jukebox.
- Online: Custom Slots are never used; a stage used in place of its original stays on your screen online only when its
  layout is the same.

### Add-ons
- **One folder for extras** (`Win64\t7ghost\!ADD-ONs`): a folder, a `.zip` or a single `.pak` / `.dll` / `.asi` per
  add-on, each with a checkbox in F1 > Add-Ons. Types: Ghost Data, Ghost Tournament players, Ghost AI Presets (F1 can
  save your own settings as one), Warmups, Text, Costumes / HUD / Sound / other `.pak` mods, Lifebars, and Plugins
  (small programs with their own F1 options).
- **Two sample plugins pre-installed**, with source: **Hitspheres** (draws where the fighters can be hit and their
  attacks; offline only) and **Fight Info** (live fight data). `!ADD-ONs\!!EXAMPLE_ADD-ONS` has one example of every
  kind. The guide for players and makers: `ADDONS.md`.

### Rewards and secrets
- The new modes have rewards to earn, and a few things are hidden in the mod. The mod's own progress is kept in
  `t7ghost\progress.txt`.

### More
- **HUD & Screen Modifiers** (all online friendly, off by default): Force Character Names over Usernames, Hide Ranks,
  Hide Title Plates, Hide Account Icons, Hide Win Counter, Draw characters in front of the HUD.
- **Unranked Battles** (F1 > Ghost Battle Mode Settings): Ghost Battle, Survival, Ghost Tournament and Team Battle
  without rank points, promotion or demotion matches.
- **Skip unlock popups** (F1 > Ghost Battle Mode Settings): no windows for unlocked items; you still get everything.
- **Save files protected and backed up**: the mod stops the game from writing a save before it has read it, and copies
  your save files into `t7ghost\save_backups` at each start and while you play (F1 > Debug Settings > Enable Save
  Backups).
- **Update check** (F1 > Debug Settings > Check for updates, on by default): once per game start the mod asks GitHub
  whether a newer release exists (one anonymous request, nothing about you is sent); F1 shows the answer at the top.
- **Single Player Expansion Enabled** (the last row of F1): unticked, nothing of the mod runs from the next game start
  except the F1 panel.
- **Jukebox Infinity**: music per custom stage; a note in F1 on how to switch the Jukebox off if you prefer another
  music mod.
- **T7 Plus**: while T7 Plus runs next to the mod, F1 > Debug Settings > Full main menu with T7 Plus
  (on by default) keeps the main menu's Offline entry, which T7 Plus' Clean Main Menu would remove.
- **Taunts** for Nina and Anna (21 characters have taunts now).
- The release zip has no top folder any more: it opens straight onto `Win64`, the readmes and `ADDONS.md`.

### Fixes since v1.4b
- The Health modifier only took effect from round 2 of a match; it now applies from round 1.
- Closing the game on a result screen could leave it hanging (a flaw of the game itself).
- Choose a specific Opponent and Stage: on a keyboard, Left on the Stage row stepped forward like Right.
- A crash at Arcade Battle's last opponent with Warmup Cinematic Angles on (the lifebar fade-in).

## v1.4b (2026-11-28)
- **Four new Ghosts: Nina, Anna, Geese and Leroy** (45 characters), each with recorded combo routes (normal hit,
  counter hit, low parry), punishes (standing and after a blocked low) and a wall combo. Nina's df+2 launch punish is
  used within 2 m, her f+3, 3 farther away; Leroy's df+2, 1+2 only up close.
- **More Ghost data** from two volunteers' online matches: Dragunov, Bryan, Kazuya, Paul, Law, Hwoarang, Alisa, Lili,
  Jack-7 and more, and new players for Kazumi, Lee, Xiaoyu and Nina. Opponents from one volunteer's batch count as one
  player per character.
- **Re-recorded combos**: Julia's df+2, 1, Zafina's df+2 and ws1, 2; one more Paul combo. 645 combo routes, 251
  punishes, 45 wall combos, 3771 moves of frame data.
- Fixed: a Ghost punishing a whiffed move with a string recorded from a buffered input only did the first hit (Julia's
  df+2, 1).
- Fixed: a Ghost's own airborne move (Zafina's Scarecrow 3+4) was taken for being launched - her combos after it
  stopped.
- Fixed: moves that heal a little (Eliza's throw, Yoshimitsu's meditation, Lei's drinking taunt) healed to full health
  with the mod installed.

## v1.4a (2026-11-22)
- **Wall combos**: every Ghost (41 characters) now has a recorded wall combo. A Ghost that wall splats you finishes with
  it as soon as it can act. A combo that carries you too close to the wall no longer just ends: the Ghost carries you
  into the wall with jabs and finishes with the wall combo. A screw from the Ghost's combo with your back within 2.5 m
  of the wall goes straight into the wall combo (no splat needed); if the Ghost is too far away after the screw, it
  dashes in first (deeper for characters whose wall combo starts with a short-range move).
- **Warmup sounds**: the fighters' own voice lines and sound effects play during the warmup animations (offline).
  Placed per animation and frame in `warmup\sounds.txt`; F1 > Testing Hotkeys > Warmup sound timing keys (Insert /
  Delete) and a voice line / sound effect picker place new ones.
- **Jukebox Infinity v1.1 is built in** (F1 > Jukebox Infinity, on by default): a Jukebox mode on the main menu to
  customize the music, with custom mp3, wav and wem files from the `Jukebox Songs` folder next to the game exe. Uses
  the same folders and settings as the standalone Jukebox Infinity (your songs and playlists carry over). With the
  standalone installed as well, the built-in one runs and F1 says which file can be deleted. Applies from the next
  game start.
- **Good Morning** (F1 > Game Modifiers, on by default): the announcer greets you at the Bandai Namco splash screen.
- **Data Recorders built in** (F1 > Data Volunteering (optional)): the Replay Data Recorder and the LIVE Match Data
  Recorder (formerly the standalone Data Harvesters - no separate files any more). One at a time, off by default.
  "Start Replay Data Gathering" plays the Battle Log replays one after another by itself, also with the game in the
  background; "Open Replay Data folder" / "Open LIVE Data folder" open the recordings. The LIVE recorder only ever
  records online matches. `README_Data_Recorders.txt` explains how to send the data. (Files renamed:
  `DataRecorder_log.txt`, `t7GhostDataRecorder_private` - an existing key folder is moved over, so your codes stay
  the same.)
- **Ghost AI Presets**: "Fair" is now **Basic**; a new **Challenging** (the default) sits between Medium Challenge and
  the old Challenging, which is now **Very Challenging**. If you used the old Challenging you get the new one.
- **Skip treasure chest opening** (F1 > Ghost Battle Mode Settings, on by default): the chest opening animation after a
  match is skipped; the windows showing what you unlocked still appear.
- **Menu key**: change the key that opens the F1 panel in the panel itself (Menu key: Change, at the bottom) or with
  `[ui] menu_key`, combinations with Ctrl / Shift / Alt included.
- **Law gets a Ghost** (41 characters), with recorded punishes (standing and after a blocked low) and 18 combo routes
  (normal hit, counter hit, low parry). **More Ghost data for Zafina.** 581 combo routes, 2719 moves of frame data.
  The Ghost data now also comes from real players fighting the Ghosts in Ghost Battle; only the player's side is
  used - the Ghost's side never is (dataset pseudonym P00).
- **Devil's Pit** breaks into the lower floor at match point in Ghost Battle too, like in VS; the cutscene can be
  skipped.
- **Jungle Outpost (day)** and **Twilight Conflict (evening)** are in Ghost Battle's stage rotation and in Choose a
  specific Opponent and Stage.
- Fixed: a crash with a custom costume picked in Choose a specific Opponent and Stage (e.g. Jin, King). Simple Select
  remembers the custom costume a side wore.
- Fixed: a Ghost that was K.O.'d no longer moves or taunts after the round (a Ghost that won still taunts).
- Alisa punishes -13 lows with ws1,2 (the 3 is not guaranteed); Xiaoyu's df+2~1 punish comes out as df+2~1.
- `t7ghost.ini`: new `[jukebox] enabled`, `[harvesters] mode`, `[modifiers] good_morning`,
  `[ghost_battle] skip_chest_opening`, `[ai] ai_preset_list` (internal).

## v1.3a (2026-11-16)
- **Ghost Battle uses your Game Options time limit** (30 / 40 / 50 / 60 / 99 seconds or infinite), like VS Battle and
  Arcade - Treasure Battle always ran 60 seconds. The round count from the Game Options was already used.
- **Timer awareness** (F1 > Ghost AI Settings, on by default): in the last 9 seconds of a round a Ghost behind on life
  pressures you to take the lead back - quick strikes, lows, throws and moves that are plus on block, throws up close;
  a Ghost ahead on life holds its lead - backdashes, guards more, attacks far less. Wall awareness comes first.
- **Warmup Animations** (F1 > Game Modifiers): during "Round N ... Fight!" the fighters play a warmup
  animation for the situation (Round 1, match point up / down, final round) - hands and fingers included - and
  blend into their stance by "Fight!". All 51 characters; per-animation trimming and blending in
  `warmup\tuning.txt`. Offline battles only; on by default.
- **Warmup Cinematic Angles** (F1 > Game Modifiers): a forward dolly for "Round 1 ... Fight!" instead of the
  overhead swoop, camera shots for the other rounds (match point, final round, three variations or the game's
  own swoop as an adjustable shot "var4", at random; `warmup\camera_shots.txt`), and the lifebars and P1 / P2
  markers fade in. Follows Camera Distance. Online friendly (every game mode, only your screen changes); on by
  default.
- **Round Messages X / Y / Size** (F1 > HUD & Screen Modifiers): move and resize the round messages (Round 1 / 2 /
  3, Final Round, Ready?, Fight!, K.O., Perfect, Great ...) like the lifebar HUD. Online friendly.
- **Hide P1/P2 Marker HUD** (F1 > HUD & Screen Modifiers): hides the P1 / P2 / YOU / CPU markers at the
  start of each round. Every game mode, online too (only your screen changes).
- F1 panel: new **HUD & Screen Modifiers** section (Camera Distance, camera height, Lifebar HUD X / Y / Size,
  Hide P1/P2 Marker HUD - moved out of Game Modifiers); **Imitation Settings** is now **Ghost Imitation
  Settings**, right under Ghost Battle Mode Settings.
- **Wall awareness**: new state "back to the wall, you're far - approaching safely". With its back to a wall but you 3.25 m
  or more away, a Ghost plays mostly as normal, dashes forward and sidesteps off the wall now and then, and rarely
  backdashes (it used to stay defensive and could never catch a player turtling away). Behind on life in the last 9
  seconds, Timer awareness takes over. The panel also shows the distance between the fighters.
- **Ghost Battle end-of-match menu**:
  - It now works with a keyboard and no controller. The game's own hidden menu no longer reacts underneath it - that
    caused the missing "Choose a specific Opponent and Stage" row, left / right doing nothing, "Next Opponent" giving a
    rematch, being sent to the main menu, and the menu not opening in the next run.
  - It follows your own button settings.
  - A controller plugged in mid-match works too.
  - Moving and confirming play the game's own menu sounds.
- **Choose a specific Opponent and Stage**: the CPU's character list no longer gets stuck after skipping a character
  without a Ghost (e.g. right from Lars back to Lee).
- **The DLL works under five names**: dinput8.dll (default), winmm.dll, version.dll, dsound.dll or xinput1_3.dll - rename
  it if another mod already uses dinput8.dll or your PC doesn't load it. The Data Harvesters too.
- `t7ghost.ini`: the marker option is now `hide_markers` (an older `warmup_hide_markers` is still read). Reset to defaults
  also resets Warmup Animations, Warmup Cinematic Angles (both on) and Hide P1/P2 Marker HUD (off).
- Warmups can be tuned per animation in `warmup\tuning.txt`: `blend`, `cut`, `cutstart`, `pin` and `travel` (how far the
  fighter moves, in percent). The round 1 camera and the other round-start shots are keyframes in
  `warmup\camera_shots.txt` (`round1` with `push`, `p1dom`, `p2dom`, `final`, `var1`-`var4`).
- New F1 section **Testing Hotkeys** (both off by default): **Warmup animation test keys** (F5-F8 play a fighter's warmups
  on demand) and **Pose tools** (records intros / win poses; F9 / F10 / F11 preview them, F12 exports them as warmups,
  also as another character - `tools/warmup/POSE_EXPORT.md`). Warmup converters for Blender in `tools/warmup`.

## v1.2a (2026-11-10)
- **Eddy and Zafina get Ghosts** (40 characters now, 77 recorded players), with recorded punishes and combo
  routes (normal hit, counter hit, low parry) like every other Ghost - 563 combo routes in all. New online
  matches also add a lot for
  Kazumi (27 -> 38 min), Negan (28 min), Shaheen (22 min), Gigas, Noctis, Devil Jin, Katarina, Asuka, Miguel,
  Heihachi and others. 2533 moves of frame data (was 2334). F1 > PLEASE HELP!: 11 characters still missing.
- **Game Modifiers take effect immediately** - No Rage, No Power Crush, No Screw and No Wall Bound switch on or
  off the moment you tick them, even mid-match; **Health** applies from the next round (it used to wait for the
  next match). Offline battles only, as before.
- **No Wall Bound modifier** (F1 > Game Modifiers): wall bound moves give a normal wall splat instead of
  bouncing the opponent off the wall, so they can't start a wall bound combo. Every character. Offline battles
  only; off by default.
- **Backdash Distance modifier** (F1 > Game Modifiers): a slider, 1-200% of how far both players' default
  backdash (b,b) travels. Offline battles only; takes effect immediately, even mid-match. 100% (normal)
  by default.
- **Sidestep Distance modifier** (F1 > Game Modifiers): the same for sidesteps and sidewalks (tap or hold up
  or down), 1-200%, takes effect immediately. Offline battles only; 100% by default.
- **Camera Distance modifier** (F1 > Game Modifiers): how far the normal battle camera is from the fighters,
  1-200% (lower = closer). Rage Arts, heavy-hit zoom-ins, slow motion and other cinematic shots keep their own
  framing - a heavy hit zooms from your distance into the game's usual close-up and back. Takes effect
  immediately and works in every game mode, online too (only your own screen changes); 100% by default.
- **Camera height follows Camera Distance**: the camera rises a little as it zooms out (0 cm at 100%, +5 cm
  at 120%, linear), straight up without tilting. Tick *Adjust camera height independently* to set it yourself
  with the **Camera Height Offset** slider (-100 to +100 cm). Cinematic shots unchanged; every game mode.
- **Lifebar HUD X / Y / Size (online friendly)** (F1 > Game Modifiers): move the lifebar HUD (health bars,
  names, rage, portraits, timer, round markers, ranks, title plates) left / right and up / down (-500 to
  +500 each), and make it smaller or bigger (50-150%) around the screen centre. Works on top of the game's own HUD
  Settings (Standard / Max), takes effect immediately and works in every game mode, online too (only your own
  screen changes).
- **Choose a specific Opponent and Stage** (Ghost Battle end-of-match menu): opens the game's own Simple Select
  screen - pick the Ghost you want to fight next (only characters with a Ghost are listed) and its costume,
  your own character and costume, and the stage (a Stage row on the CPU side). The menu is now 5 rows:
  Rematch < Same stage | New stage >, Next Opponent, Choose a specific Opponent and Stage, Return to Character
  Select and Return to Main Menu.
- Fixed: the main menu sometimes still said "Treasure Battle" instead of "Ghost Battle" (the rename now keeps
  trying until the menu's text is there).

## v1.1b (2026-10-26)
- **Marduk and Armor King get Ghosts** (38 characters now, 70 recorded players), with recorded punishes and
  combo routes like every other Ghost: Armor King 6 punishes and 18 routes, Marduk 6 punishes (his ws3 is his
  only low launch punish) and 17 routes - normal hit, counter hit and low parry. 510 combo routes in all.
- **More Ghost data**: new replays and online matches - King (2.6 -> 38 min), Lee (6 -> 22 min), Kazuya
  (+12 min), Negan (+6 min), Alisa and Akuma (each about doubled). 2334 moves of frame data (was 2144).
- One Claudio recording that played very poorly is left out, so Claudio's Ghost only imitates its main
  recorded player.
- Armor King's uf+4 launch punish is only used from close enough to connect (it whiffed after long
  pushback); farther away he punishes with f+2,1.
- F1 > PLEASE HELP!: the missing characters list is up to date (13 characters still have no Ghost).

## v1.1a (2026-10-25)
- **Special fights, one checkbox per kind** (F1 > Ghost Battle Mode Settings): *Boss fights*, *Turbo
  Battle*, *Heist Battle*, *Double Damage Battle* and *Aerial Juggle Battle* - instead of one switch for all
  of them. All off by default as before; an older t7ghost.ini with special fights on keeps every kind on.
  Special fights now also come after the end-of-match menu: any ticked kind after *Next opponent* - a boss
  or Heist Battle can surprise you before the opponent you picked, and *Rematch* / *Rematch on a new stage*
  then lead to that opponent; Turbo, Double Damage and Aerial Juggle after *Rematch on a new stage*; a plain
  *Rematch* always stays the same fight.
- **Recorded punishes for every Ghost** - 36 characters (was 14): Akuma, Alisa, Bryan, Eliza, Ganryu,
  Gigas, Heihachi, Hwoarang, Jack-7, King, Kuma, Lars, Lei, Lili, Lucky Chloe, Negan, Noctis, Paul,
  Shaheen, Steve, Xiaoyu and Yoshimitsu are new. Where a character has no 15 f punish, or a hard one,
  slower or faster alternatives are recorded instead (e.g. 13 f and 18 f low punishes), and short-range
  punishers fall back to a longer-range one when they won't reach.
- **Heavy punishes are always punished**: a move that is -22 or worse on block is always punished
  perfectly once Punishment Proficiency is 20% or more (the Medium Challenge preset and up).
- **Combo routes for every Ghost** - all 36 characters (was 13), 475 recorded routes: Akuma, Alisa, Bryan,
  Devil Jin, Dragunov, Eliza, Feng, Ganryu, Gigas, Heihachi, Jack-7, Kazumi, Kazuya, Kuma, Lars, Lei, Lili,
  Lucky Chloe, Negan, Noctis, Shaheen, Steve and Xiaoyu are new, and more launchers lead into recorded
  combos for the others (e.g. Josie's ws2,1, Julia's ws1, Negan's ws2, Hwoarang's crouching ub+3). King's
  combos end with his grab. Kazuya, Steve and Noctis also combo after their crumple stuns.
- Combo routes start reliably after launchers that hand over into a follow-up move (e.g. Josie's df+2 used
  to skip her combo most of the time).
- **Taunts** for Heihachi and Lucky Chloe (19 characters).
- **Preset costumes in Ghost Battle**: a new *Costumes* choice, *1P-4P and Preset Costumes* - every
  opponent wears a random one of the character's 1P-4P or Preset costumes. (Presets used to leave the
  loading screen hanging; Treasure Battle never dressed its opponents in them.) *Allow Customized
  Costumes* stays the default (now called *Default Treasure Battle CPU Costumes*).
- **Your own customizations on Ghosts**: Ghosts can wear the costumes you saved in Customization. New
  *Costumes* choices: *1P-4P, Preset, and Player Customizations*, *1P-4P and Player Customizations*,
  *Player's Own Customizations Only* and *Random* (Treasure Battle's CPU outfits, 1P-4P, Preset costumes
  and your customizations). The new *Customization slot to force on Ghosts* picks the slot: *Any* (a random
  one of the slots you saved for that character) or 1-10; characters without a customization in the
  forced slot wear a 1P-4P costume.
- **Health modifier** (F1 > Game Modifiers): a *Health* slider, 25-500% of the normal health bar for both
  players (200% = twice the damage to KO). Offline battles only, from the next match; 100% (off) by default.
- **No Power Crush modifier** (F1 > Game Modifiers): power crush moves lose their armor (hits interrupt them,
  with normal damage) and their smoke effect. Offline battles only, from the next match; off by default.
- **No Screw modifier** (F1 > Game Modifiers): screw moves give a normal juggle hit instead of spinning the
  opponent to extend the combo. Offline battles only, from the next match; off by default.
- **Startup warnings**: if the mod can't start, a Windows message box now says why instead of the mod
  silently doing nothing - an unsupported TEKKEN 7 version (the mod needs the latest Steam version), or
  a settings panel blocked by another overlay or graphics tool.
- README.txt has a *Troubleshooting* section (no note in the top-left corner, F1 does nothing).
- **The mod file is now `dinput8.dll`** (was `version.dll`): on some Windows installations Windows
  loads its own `version.dll` before the game can pick up the mod's, so the mod never started (no log,
  no F1 panel). **Updating: delete the old `version.dll`** - while it is still there the new
  `dinput8.dll` stays switched off and a message box says so. The mod still works renamed to
  `version.dll` (e.g. when another mod needs the name `dinput8.dll`).
- **Data Harvesters v0.6**: also `dinput8.dll` now (installing one replaces the mod, as before); same
  recording as v0.5. Their README says where to send your data: DreamOfCasinoSoul@proton.me.
- F1 panel: the special fight checkboxes moved to the end of Ghost Battle Mode Settings, and a new
  **PLEASE HELP!** category explains how you can help the Ghosts improve by sending play data.

## v1.0a
- **Ghost AI Presets.** A "Ghost AI Preset" dropdown in the F1 panel: *Fair*, *Medium Challenge*,
  *Challenging* (default) and *Unfair* - or *Custom Settings* for your own. While a preset is chosen the
  Ghost AI settings are locked to it; your own values are kept for Custom Settings.
  - *Fair*: the Ghosts play almost purely like the recorded players (human reaction time, no input
    reading, the players' own guarding, punishing, throw breaks and combos). A Ghost may still play
    easier than the real player when there isn't enough recorded data to capture their playstyle.
  - *Unfair*: everything turned up - very fast reactions, reads every move, perfect guards and
    punishes.
- **Game Modifiers** (new F1 category; offline battles only, each takes effect from the next match,
  all off by default): **No Rage** - nobody gets rage, no Rage Arts or Rage Drives.
- **Taunts.** After KO'ing you, a Ghost sometimes taunts you (more often when it won with most of its
  health left). Taunts recorded for 17 characters.
- **Ghost Battle costumes**: the "Force default costumes" checkbox is now a *Costumes* dropdown -
  *Allow Customized Costumes*, *1P Costumes Only*, *1P, 2P, 3P, 4P Costumes Only* (3P/4P for the
  characters that have them).
- **Strings with a delayed follow-up** (e.g. Julia's df+3, 1+2) no longer catch the Ghost after it
  blocks the first hit: it keeps guarding while the next hit is on its way.
- Recorded combos and punishes always play to their end (a hit-confirm check could cut them short).
- The F1 panel is tidier: *Ghost AI Settings*, *Ghost Battle Mode Settings*, *Game Modifiers* and
  *Imitation Settings* are dropdowns that open when you need them.
- t7ghost.ini now points to the GitHub page and tekkenmods.com for updates.

## v0.8.5
- **Punishment Proficiency** (replaces the Punish checkbox): the chance that a punish is perfect - the
  best punish for that opening (-10, -12 to -15 and slower on block, lows too) on the first possible
  frame. Recorded punishes for 14 characters, each knowing how far its punishers reach and falling back
  to the next best one when it won't.
- Better punishing in general: moves that slide or land into a follow-up are seen as still recovering,
  and strings are punished after their last hit.

## v0.8
- **Combos** became a three-way setting: *Player's own combo habits*, *Finish combos when appropriate*
  (full combo routes, ended early when a hit misses or a wall is close) and *Always finish combos*.
  Combo routes recorded for 13 characters (usual launchers, counter-hit launchers, low parries).

## v0.7.2
- Every Ghost in one public build: 63 recorded players, 36 characters; more Ghost training data added
  (Noctis new).
- Native end-of-match menu in the game's own result window: Rematch, Rematch on a new stage, Next
  opponent, Return to Character Select, Return to Main Menu.
- The main menu calls the mode GHOST BATTLE; treasure chests can be hidden on the match HUD.

## v0.6.3
- The Ghost AI in Arcade Battle and Treasure Battle.
- **Ghost Battle Mode** (Treasure Battle reworked): round count from your Game Options, a random stage
  every match, opponents from the game's ranked ghosts with a Ghost profile, special fights / default
  costumes / random player options, end-of-match menu.

## v0.6
- **Wall awareness**: wall maps for every stage; Ghosts sidestep away from walls, defend corners and
  press you into walls.
- Training on live (online) match data; merged profiles by default; configurable F1 menu key.

## v0.5.1
- First public tech demo: replay-trained Practice AI with the F1 settings panel; Data Harvesters for
  replays and live matches.
