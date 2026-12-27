# T7 Single Player Expansion
(formerly **T7 Ghost AI** - the repository keeps its name.)

A mod that overhauls Tekken 7's single player: **improved, challenging AI** trained on real player data, and brand
new single player modes - **Ghost Battle, Ghost Tournament, Survival, Team Battle** and more. It also comes with a
**Custom Stage Framework**, an **add-on system**, [Jukebox Infinity](https://tekkenmods.com/mod/7664) built in,
secrets to unlock and special Game Modifier options.

**Version 2.0 - Single Player Expansion** is the biggest update the mod has had: new game modes, custom stage
slots, content to unlock, add-ons, new modifiers and smarter Ghosts. If you played v1.4b, this is a new mod.
The current release is **v2.0d**, which fixes the problems found in v2.0c.

## GHOST AI
The Ghost AI works like the Ghosts in Tekken 8: an AI profile is built for each character from recorded data of
real players' matches - over 100 player profiles across 45 characters. This makes the AI behave like real players
in movement, combo routes, favourite moves and overall strategy - with sharp execution on top: it punishes what it
blocks, punishes your whiffs, confirms its hits and breaks throws.

- **Customize the AI in real time**: press **F1** for the Mod Menu and tune the Ghosts while you fight. Pick a
  preset from Basic to Very Challenging, or change every aspect of the AI yourself.
- **Realistic playstyles**: damaging combos, wall combos, strong punishment and real movement habits, all taken
  from real matches.
- **Learns on the fly**: while you play, the Ghost notices your habits - how often you attack, how you get up,
  which of your moves it can punish or sidestep - and remembers them, separately for every character you play.
- **Spatial and time awareness**: the Ghosts know the walls of every stage - custom stages included - and change
  their strategy with their position on the stage and with the time left in the round.


## NEW OFFLINE GAME MODES
The main menu's Offline list is rebuilt. Every mode below is new, and all of them use the Ghost AI.

- **Ghost Battle**: replaces Treasure Battle. Rank up your characters, earn customization items, and choose what
  happens after every match: instant rematch, a new stage, the next opponent, or a specific opponent and stage.
- **Ghost Tournament**: a tournament bracket against Ghost opponents. Watch the bracket fill in, fight your way to
  the final, and win the tournament to unlock rewards.
- **Survival**: Ghost after Ghost with one health bar. How many can you beat in a row?
- **Team Battle**: pick a team of up to 8 characters on a new team select screen. The winner stays on and keeps
  their health. **Team Battle VS Ghost** against a CPU team, or **VS Team Battle** against a friend offline.
- **VS Ghost Opponent**: choose a specific CPU character to fight, played like a VS Battle.
- **Ghost VS Ghost**: choose two characters and a stage, then watch their Ghosts fight.

## CUSTOM STAGE FRAMEWORK
Stage mods no longer have to replace each other: the Custom Stage Framework gives a stage mod **its own slot on the
Stage Select screen**, extending Tekken 7 from 29 stages to as many as 43. Make a folder named after the stage, put
the stage's `.pak` and a thumbnail picture inside, and it shows up in Stage Select with its own name and picture.
The Ghosts learn the walls of custom stages, and each stage can have its own music in Jukebox Infinity.

## ADD-ONS
The mod can be extended by anyone: drop an add-on into one folder and switch it on or off in the F1 menu - no file
replacing needed. Add-ons can be costume, HUD, lifebar and sound mods, extra Ghost data, Ghost Tournament players,
AI presets, warmup animations, text changes, and **plugins** - small programs with their own F1 options. Two sample
plugins come pre-installed with their source: **Hitspheres** (draws the characters' hurt areas and attacks in
offline fights) and **Fight Info** (live fight data). [docs/ADDONS.md](docs/ADDONS.md) is the full guide for
players and makers; the plugin interface is [addons/t7ghost_addon.h](addons/t7ghost_addon.h), the samples and one
example of every add-on kind are in [addons/](addons/).

## MORE FEATURES
- **Game Modifiers**: warmup animations and cinematic camera angles at the start of each round, No Rage / No Screw
  / No Power Crush / No Wall Bound, backdash and sidestep distance, health, and more (offline only).
- **HUD & Screen Modifiers**: camera distance, lifebar HUD position and size, hide HUD elements, character names
  over usernames, characters drawn in front of the HUD. They only change your own screen, so they work online too.
- **Jukebox Infinity** built in: customize the game's music with your own mp3, wav and wem files, custom stages
  included. It can be switched off without breaking the rest of the mod.
- **Secrets**: there are rewards to earn in the new modes, and a few things hidden in the mod.

## FOR MODDERS: RESEARCH NOTES
Everything this project learned about Tekken 7 along the way is published here, to help other modders build their
own projects: **[docs/research/](docs/research/README.md)** - 16 topic files on hooking the game, fight state and
input, game modes and fight setup, the Scaleform UI and its screens, paks / tables / saves / sound, stages,
characters and customization, custom skins, custom intro and win-pose scenes, new roster entries, movesets, a
fully custom fighter, and running next to other mods. Corrections are welcome: open an issue.

## HELP THE MOD IMPROVE - COLLECT GHOST DATA AND SEND IT TO ME!
I need help collecting DATA for the AI character profiles. What I could collect by myself is still very
limited - around 110 matches - so a lot of characters and play styles are missing from the mod.

Your data is anonymized - players are identified only by a code, never by a username or Steam ID. By
default the mod merges all collected data for a character, no matter the player, into one big
character profile.

Data for the following missing characters is ESPECIALLY valuable: Kunimitsu, Fahkumram, Lidia,
Master Raven, Panda, Bob.

There are two ways you can help me collect data:

#### Data Collection Method 1: Replay Data Recorder
Built into the mod since v1.4a: press F1 > Data Volunteering (optional) and tick "Replay Data Recorder",
then watch your saved replays. With your first replay highlighted in the Battle Log, click "Start Replay
Data Gathering" (or press *Ctrl+F8*) and it plays one replay after another by itself - the game can even
stay in the background (so you can walk away and grab a coffee while it runs; *Ctrl+F8* or the Stop
button stops it). Turn off the in-replay tips ("Recommended Combo" / "Recommended Punishment") first -
they pause the replays. The data goes into a folder next to your game exe called "t7GhostReplayData"
("Open Replay Data folder" in F1), which you then send to me.

#### Data Collection Method 2: LIVE Match Data Recorder
Tick "LIVE Match Data Recorder" in the same F1 section and play or spectate online matches like you
normally would. The data goes into a folder next to your game exe called "t7GhostLIVEplayData" ("Open
LIVE Data folder" in F1), which you then send to me. Only online matches are ever recorded - fights
against the CPU and other offline fights never are. README_Data_Recorders.txt in the download explains
everything, including the e-mail address to send the data to.

I did look into having people send me their Tekken 7 replay save files instead, but loading another
account's replay saves corrupts the save data, and reading those files directly wouldn't help anyway:
the AI needs not just the stored inputs but how the game engine reacted to them, which can only be
observed by playing the replay back in-game.


## DOWNLOADING AND INSTALLING
Available for download (see Releases):

**T7-Single-Player-Expansion-v2.0d.zip** - the mod: the Ghost AI with every Ghost (45 characters), the new game
modes, the Custom Stage Framework, the add-on system with its samples, Jukebox Infinity and the Data Recorders.

1. Open the zip.
2. Copy the files inside its `Win64` folder into your own Tekken 7 install at `TEKKEN 7\TekkenGame\Binaries\Win64`
   (next to the game exe).
3. Launch the game and press **F1** for the Mod Menu.
4. Set the CPU difficulty to ULTRA HARD in the Game Options, then pick any mode of the Offline menu, Arcade Battle
   or Practice to fight the Ghost AI.

Its README.txt explains everything; CHANGELOG.md lists what changed. Updating from T7 Ghost AI (v1.4b or older):
install the same way, replacing the old files; keep your own `t7ghost\t7ghost.ini` if you want to keep your settings.
If you still have a `version.dll` from before v1.1a in the Win64 folder, delete it.

**T7-Single-Player-Expansion-dataset-v2.0a.zip** - the open Ghost dataset (see below; v2.0d uses the same data).

### Please send all volunteered Ghost Data to the email address: DreamOfCasinoSoul@proton.me

OR upload to mediafire and send the link in this mod page's comments.

**NEVER send the folder "t7GhostDataRecorder_private"** (called "t7GhostHarvest_private" before v1.4a). It holds the secret key that turns player names
into the anonymous codes in your data - with that key, someone could check guessed names against the
codes. The data folders themselves contain only gameplay (moves, positions, health, inputs) with
players as codes: nothing about you, your PC or your Steam account.

Volunteered data becomes part of the public **Ghost dataset** (see below), so anyone can keep improving
the Ghosts: the codes are removed first and every player becomes a number (P01, P02, ...).

PLEASE HELP MAKE THIS MOD BETTER! IT DEPENDS ON BEING FED LOTS OF DATA - WHICH I CAN'T DO ALONE! We can
improve the Tekken 7 offline experience into something truly fun, starting with this mod!

Thank you!


## How it works (short)

1. **Recording.** A `dinput8.dll` proxy loaded by the game reads the game's per-frame fight state while
   replays play back (or while you play online, with the LIVE Match Data Recorder) and writes it to text files:
   moves, frame data, stun, positions, health, inputs. It only reads memory.
2. **Profiles.** The Python pipeline in `analysis/` cuts each player's play into decisions - what they
   did in which situation, at which distance and frame advantage, with how much life and rage - and
   learns every move's frame data (speed, damage, reach, block and hit advantage) from the recordings.
3. **Playing.** In Practice (opponent set to CPU on Ultra Hard), Arcade Battle and Treasure / Ghost
   Battle, the mod takes over the CPU's controller. Each frame it sees the fight through a short reaction delay and picks the
   recorded players' own choice for the situation - and on top: buffered punishes from learned frame
   data, whiff punishes (dashing in when needed), juggles with the players' own combos, hit-confirms,
   throw breaks, and what it has learned about you.
4. **Combo routes and punishes.** Hand-made demonstrations recorded in Practice (Ctrl+F12 in the dev
   build): `analysis/combos.py` and `analysis/punishes.py` group repeated attempts into routes and
   punishes (kept when done 3+ times), which the Ghost replays frame by frame after a launch, or on the
   first free frame after blocking a punishable move (Combos / Punishment Proficiency settings).
5. **Walls.** Every stage was mapped by walking along all of its walls in Practice. The Ghost knows at
   every moment which floor each fighter is on, which walls have been broken this round, and how far
   each fighter's back is from a wall - and plays accordingly.

See [docs/TECHNICAL.md](docs/TECHNICAL.md) for the memory layout, file formats, wall maps and pipeline.

## The Ghost dataset (open data)

Every Ghost is built from one public, anonymised dataset: every recorded match (saved replays and online
matches), the Practice demonstrations behind the combo routes, punishes and taunts, and the wall-survey laps.
Players are numbers only (P01, P02, ...) - no names, name codes, accounts or regions. It is attached to the
GitHub releases as `T7-Single-Player-Expansion-dataset-<version>.zip` (`T7-Ghost-AI-dataset-<version>.zip` before v2.0a); [dataset/manifest.tsv](dataset/manifest.tsv) lists
every recording with its checksum ([dataset/SHA256SUMS](dataset/SHA256SUMS) for the zip).

From the dataset alone, the shipped profiles, frame data and wall maps can be rebuilt byte for byte, and new
recordings can be added with `tools/add_recordings.py`. If this project is ever left unmaintained, everything
needed to carry it on is here: [docs/MAINTAINING.md](docs/MAINTAINING.md) (how to add Ghosts and release),
[docs/DATASET.md](docs/DATASET.md) (the data) and [docs/TECHNICAL.md](docs/TECHNICAL.md) (how it all works).

## What's new
The full list of changes in every version is in [CHANGELOG.md](CHANGELOG.md).

### What's new in v2.0d
- Fixed the **special skins** missing for a whole session on some PCs (the game could load its item list before the mod
  was ready for it).
- **Skip unlock popups** now works when the game runs in a language other than English (the money bag and customization
  item windows were only skipped in English).

### What's new in v2.0c
- Fixed for normal game installs (game files not unpacked by TKDataPatcher): **Custom Slots** for stage mods ("no free
  slot (14 in use)"), one of the **special unlockables**, the special skins' own moves and the game's names for text
  add-ons.
- **Linux (Proton) and some Windows PCs**: the end-of-match menu never opened, so Ghost Tournament, Survival and Team
  Battle VS Ghost fell back into plain Ghost Battle. Those modes now always open it, even with F1 "End-of-match menu" off.
- Fixed a crash loading a fight (e.g. Practice) after a match that used one of the special unlockables, and one of their
  intros in the first match after starting the game, which could stand still and never end.
- The update check's button now says "Go to the download page" and opens this repository's page.

### What's new in v2.0b
- Fixed a crash when leaving Ghost Battle after a reward chest had opened, and chests that opened without the window
  that says what was unlocked.
- **VS Ghost Opponent** uses your own Controller Setup (buttons set to 1+2+3+4, Rage Art and so on did nothing there).
- **Custom Stage Framework**: oversized thumbnails fit their cell, a missing preview movie no longer freezes Stage
  Select, and stage mods in compressed `.pak` files show their own pictures.
- The mod starts only inside Tekken 7 itself (the cause of a false alarm from Kaspersky).
- New WINNER! artwork for Josie in Ghost Tournament.

### What's new in v2.0a - Single Player Expansion
- **Renamed** from "T7 Ghost AI" to "T7 Single Player Expansion" ("Ghost AI" stays the name of the AI itself).
- **New offline game modes**: Ghost Tournament (single / double elimination, 3-7 Ghost Players, bracket and WINNER!
  screens, rewards), Survival, Team Battle VS Ghost and VS Team Battle (teams of 1-8 on a new team select screen),
  VS Ghost Opponent and Ghost VS Ghost.
- **Custom Stage Framework**: stage mods in their own Stage Select slots (29 -> up to 43 stages); the Ghosts know the
  walls of custom stages; music per custom stage.
- **Add-ons**: one folder for extras, each with a checkbox in F1 - Ghost data, Ghost Tournament players, AI presets,
  warmups, text, costume / HUD / lifebar / sound paks and plugins. Sample plugins Hitspheres and Fight Info.
- **Rewards and secrets** in the new modes.
- **HUD & Screen Modifiers**: Force Character Names over Usernames, Hide Ranks / Title Plates / Account Icons / Win
  Counter, Draw characters in front of the HUD (all online friendly).
- **Unranked Battles**, **Skip unlock popups**, protected and backed-up save files, an update check, and one switch
  that turns the whole mod off or on (Single Player Expansion Enabled).
- **Research notes for modders** in [docs/research/](docs/research/README.md).
- The Ghost data is the same as v1.4b's, plus taunts for Nina and Anna (21 characters have taunts now).

### What's new in v1.4b
- **Four new Ghosts: Nina, Anna, Geese and Leroy** (45 characters, 84 recorded players), each with recorded combo
  routes, punishes and a wall combo.
- **More Ghost data** from two volunteers' online matches (Dragunov, Bryan, Kazuya, Paul, Law, Hwoarang, Alisa, Lili,
  Jack-7 and more; new players for Kazumi, Lee, Xiaoyu and Nina). 645 combo routes, 251 punishes, 45 wall combos,
  3771 moves of frame data.
- **Re-recorded combos** for Julia (df+2, 1) and Zafina (df+2, ws1, 2).
- Fixed: whiff punishes from a buffered input only did their first hit; a Ghost's own airborne move (Zafina's
  Scarecrow 3+4) cut its combo; small healing moves (Eliza, Yoshimitsu, Lei) healed to full with the mod installed.

### What's new in v1.4a
- **Wall combos**: every Ghost finishes wall splats with a recorded wall combo; combos that reach the wall carry you
  into it with jabs; a screw near the wall goes straight into the wall combo (dashing in first when too far away).
- **Warmup sounds**: the fighters' own voice lines and sound effects during the warmup animations
  (`dist/warmup/sounds.txt`).
- **Jukebox Infinity v1.1 built in** (F1 > Jukebox Infinity, on by default): customize the music with a Jukebox mode
  on the main menu, custom mp3 / wav / wem files from the `Jukebox Songs` folder. Same folders and settings as the
  standalone Jukebox Infinity; its source is in `jukebox/`.
- **Good Morning** (F1 > Game Modifiers): the announcer greets you at the Bandai Namco splash screen.
- **Data Recorders built in** (F1 > Data Volunteering): the Replay and LIVE Match Data Recorders, with automatic replay
  gathering (also in the background) and buttons that open the recordings' folders.
- **Ghost AI Presets**: Basic (was Fair), Medium Challenge, Challenging (new default), Very Challenging (the old
  Challenging), Unfair. **Skip treasure chest opening** in Ghost Battle. **Menu key** changeable in the panel.
- **Law gets a Ghost** with recorded punishes and 18 combo routes; more Ghost data for Zafina (581 combo routes,
  2719 moves of frame data).
- Devil's Pit breaks at match point in Ghost Battle; Jungle Outpost (day) and Twilight Conflict (evening) are in Ghost
  Battle; fixed a custom-costume crash in Choose a specific Opponent and Stage and Ghosts moving after a K.O.

### What's new in v1.3a
- **Warmup Animations** (F1 > Game Modifiers, on by default, offline): at the start of certain rounds the fighters
  play a warmup animation (Round 1, match point up / down, final round), like in Tekken 3 and Tekken 8 - hands and
  fingers included, blending into their stance by "Fight!". Every character has at least one (`dist/warmup`).
- **Warmup Cinematic Angles** (F1 > Game Modifiers, on by default, online friendly): new round start cameras to go
  with the warmups, like Tekken 8's - a forward dolly for Round 1, camera shots for the other rounds - and the
  lifebars and P1 / P2 markers fade in. Editable keyframes in `warmup/camera_shots.txt`.
- **Timer awareness** (F1 > Ghost AI Settings): in a round's last 9 seconds a Ghost behind on life presses you, a
  Ghost ahead holds its lead. **Wall awareness**: with its back to a wall but you far away, a Ghost comes out.
- **Ghost Battle** uses your Game Options time limit; its **end-of-match menu** works with a keyboard and no
  controller, follows your button settings and plays the game's menu sounds; the Simple Select CPU list no longer
  gets stuck.
- New F1 section **HUD & Screen Modifiers**: Camera Distance / height, Lifebar HUD X / Y / Size, and new **Round
  Messages X / Y / Size** and **Hide P1/P2 Marker HUD** (all online friendly). **Testing Hotkeys** (off by default):
  warmup test keys and the pose tools (record / preview / export intros and win poses as warmups).
- The DLL also works as `winmm.dll`, `version.dll`, `dsound.dll` or `xinput1_3.dll` (the Data Harvesters too).

### What's new in v1.2a
- **Eddy and Zafina get Ghosts** (40 characters, 77 recorded players), with recorded punishes and combo
  routes (normal hit, counter hit, low parry) like every other Ghost - 563 combo routes in all. More Ghost
  data for Kazumi, Negan, Shaheen, Gigas, Noctis, Devil Jin, Katarina, Asuka, Miguel, Heihachi and others.
- **Choose a specific Opponent and Stage**: a new option in Ghost Battle's end-of-match menu opens the
  game's own Simple Select screen - pick the Ghost to fight next (only characters with a Ghost are listed)
  and its costume, your own character and costume, and the stage. The menu is now 5 rows (Rematch
  < Same stage | New stage >, Next Opponent, Choose a specific Opponent and Stage, Character Select, Main Menu).
- **Game Modifiers take effect immediately**, even mid-match (Health from the next round), and there are new ones:
  - **No Wall Bound** - wall bound moves give a normal wall splat instead (no wall bound combos).
  - **Backdash Distance** and **Sidestep Distance** (incl. sidewalks) - 1-200% for both players.
  - **Camera Distance (online friendly)** - 1-200% distance of the normal battle camera; Rage Arts,
    zoom-ins and other cinematic shots keep their framing. The camera rises a little as it zooms out, or
    set the height yourself with *Adjust camera height independently* + **Camera Height Offset**.
  - **Lifebar HUD X / Y / Size (online friendly)** - move the lifebar HUD (health bars, names, rage,
    portraits, timer, round markers, ranks, title plates) and make it smaller or bigger around the screen
    centre.
  - The camera and lifebar HUD options only change your own screen, so they work in every mode, online
    too. Every other modifier is offline only.
- Fixed: the main menu sometimes still said "Treasure Battle" instead of "Ghost Battle".

### What's new in v1.1b
- **Marduk and Armor King get Ghosts** (38 characters, 70 recorded players), with recorded punishes and
  combo routes (normal hit, counter hit, low parry) like every other Ghost - 510 combo routes in all.
- **More Ghost data**: King (2.6 -> 38 min), Lee (6 -> 22 min), Kazuya, Negan, Alisa and Akuma gain
  recorded players.
- Armor King's uf+4 launch punish is only used from close enough to connect; farther away he punishes
  with f+2,1.
- The F1 **PLEASE HELP!** list of missing characters is up to date.

### What's new in v1.1a
- **Recorded punishes for every Ghost** (36 characters, was 14), with fallbacks when a punisher won't
  reach; moves -22 or worse on block are always punished from Punishment Proficiency 20%.
- **Combo routes for every Ghost** (36 characters, was 13 - 475 recorded routes); combos start reliably
  after launchers that hand over into a follow-up move, King's combos end with his grab, and Kazuya,
  Steve and Noctis also combo after their crumple stuns.
- **Your own customizations on Ghosts**: Ghost Battle's *Costumes* option can dress the Ghosts in the
  costumes you saved in Customization - *1P-4P, Preset, and Player Customizations*, *1P-4P and Player
  Customizations*, *Player's Own Customizations Only* or *Random* - with *Customization slot to force on
  Ghosts* (Any or 1-10). Also new: *1P-4P and Preset Costumes*.
- **Game Modifiers** (offline only, from the next match, all off by default): **No Power Crush** (no armor,
  no smoke effect), **No Screw** (screw moves give a normal juggle hit) and a **Health** slider (25-500%).
- **Special fights, one checkbox per kind**: Boss fights, Turbo Battle, Heist Battle, Double Damage
  Battle and Aerial Juggle Battle - now also after the end-of-match menu.
- **Taunts** for Heihachi and Lucky Chloe (19 characters).
- **The mod file is now `dinput8.dll`** (was `version.dll`) - when updating, delete the old
  `version.dll`. If the mod can't start, a message box now says why; README.txt has a Troubleshooting
  section.
- A new **PLEASE HELP!** category in the F1 panel explains how you can help the Ghosts improve.

### What's new in v1.0a
- **Ghost AI Presets**: pick *Fair*, *Medium Challenge*, *Challenging* (default) or *Unfair* in the F1
  panel and play - no sliders needed. *Custom Settings* keeps your own configuration.
- **Game Modifiers** (offline only, from the next match, all off by default): **No Rage**.
- **Taunts**: after KO'ing you, a Ghost sometimes taunts you - more often when it won with most of its
  health left.
- **Ghost Battle costumes**: *Allow Customized Costumes*, *1P Costumes Only*, or *1P, 2P, 3P, 4P
  Costumes Only*.
- Strings with a delayed follow-up (e.g. Julia's df+3, 1+2) no longer catch the Ghost after it blocks
  the first hit.
- Recorded combos and punishes always play to their end; a tidier F1 panel with dropdown categories.

### What's new in v0.8.5
- **Punishment Proficiency** (F1 slider, replaces the Punish checkbox). 0% = the Ghost punishes with the
  real player's own punishers and timing. 1-100% = the chance that a punish is *perfect*: the best punish
  for that opening (-10, -12, -13, -14, -15 and slower on block, lows too), on the first possible frame,
  never delayed or too slow. Recorded for 14 characters (Jin, Kazuya, Asuka, Devil Jin, Feng, Dragunov,
  Leo, Claudio, Katarina, Josie, Kazumi, Lee, Miguel, Julia); each one knows how far its punishers reach
  and falls back to the next best when one won't reach.
- Better punishing in general: moves that slide or land into a follow-up animation are recognised as
  still recovering, and strings are punished after their last hit, not between hits.
- Launch punishes go straight into the recorded combo routes.

### What's new in v0.8
- **Combos** is now a three-way setting: *Player's own combo habits*, *Finish combos when appropriate*
  (default: full combo routes, ended early when a hit misses or a wall is close) and *Always finish
  combos*. Combo routes are recorded for 13 characters (Paul, King, Yoshimitsu, Hwoarang, Jin, Asuka,
  Leo, Claudio, Katarina, Josie, Lee, Miguel, Julia) for their usual launchers, counter-hit launchers and
  low parries; other launchers use the player's own combos.

### What's new in v0.7.2
- **All the Ghosts in one public build**: more Ghost training data added - 63 recorded players over
  **36 characters**, with **Noctis** as a new character.
- **Native end-of-match menu.** Ghost Battle's menu now lives in the game's own result window, in the
  game's own style: *Rematch*, *Rematch on a new stage*, *Next opponent* (choose with left/right),
  *Return to Character Select* and *Return to Main Menu*. Character Select takes you straight there.
  The previous overlay menu is still available (untick *Native look* in F1).
- The main menu calls the mode **GHOST BATTLE**.
- **Hide treasure chests**: no chest icons on the match HUD (your rewards still show after the match).
- New defaults: special fights off, chests hidden; options renamed and described more clearly.

### What's new in v0.6.3
- **Ghost AI in Arcade Battle and Treasure Battle**, not just Practice - on either side of the screen.
  Characters without a Ghost profile keep the game's own CPU. Both can be switched off in the F1 menu.
- **Ghost Battle Mode** - Treasure Battle reworked into a Ghost gauntlet:
  - the round count follows your Game Options (Treasure Battle normally forces first to 2);
  - a random stage every fight (instead of the same stage for five fights);
  - opponents are only characters with a Ghost profile - taken from the game's own ranked ghosts (any
    rank), so they keep their names and **custom outfits**; or tick *Force default costumes*;
  - *Special fights* (Turbo and the like) can be switched off;
  - *Random player per ghost*: each Ghost imitates one recorded player instead of the merged profile.
- **End-of-match menu** in Ghost Battle Mode, driven by your controller: *Rematch*, *Rematch on a new
  stage*, a choice of **three next opponents**, *Return to Character Select* and *Return to Main Menu*.
- Treasure Battle's own rewards and progress are left untouched.

### What's new in v0.6
- **Wall awareness.** Every stage in the game is mapped - all floors, balconies, breakable walls and
  breakable floors. With its back to a wall the Ghost sidesteps away (guarding in between); backed into
  a corner it defends harder and looks for a throw to escape; and when *your* back is to the wall it
  presses you with heavy, wall-splatting moves. You can switch it off in the F1 menu.
- **Live wall indicator** in the F1 menu showing what the Ghost currently thinks about the walls.
- **Online matches as training data.** The new Live Harvester records matches you play or spectate.
- **More data:** the profiles now come from about 110 matches (saved replays plus online matches),
  and all players of a character are merged into one big profile by default.

## Repository layout

| Path | What |
|---|---|
| `src/main.cpp` | the mod: loader thread, input hook, recorder, settings, hotkeys, Game Modifiers (incl. camera); it includes every other `src/*.hpp` |
| `src/proxy_multi.cpp`, `src/proxy.def`, `src/loader.hpp` | the `dinput8.dll` proxy (also `winmm` / `version` / `dsound` / `xinput1_3`) and its one-copy-per-process guard |
| `src/brain.hpp`, `src/adapt.hpp` | the AI: profile playback, punishing, guarding, live adaptation, wall behaviour |
| `src/walls.hpp` | wall maps: floors, wall breaks and live wall distances |
| `src/overlay.hpp` | in-game settings panel (Dear ImGui on the game's D3D11 swap chain) |
| `src/ghostbattle.hpp`, `src/gbmenu.hpp` | Ghost Battle Mode (Treasure Battle hooks, costumes, special fights) and its end-of-match menu (incl. the Simple Select opponent / stage choice) |
| `src/hud.hpp` | Lifebar HUD position and size |
| `src/warmup.hpp`, `src/warmup_hud.hpp` | Warmup Animations and Camera Angles, lifebar / P1-P2 marker fade-in, Hide P1/P2 Marker HUD, pose preview / export (F5-F12) |
| `tools/warmup/`, `dist/warmup/` | warmup converters (Blender) and the pose export guide; the warmup animations, `tuning.txt`, `camera_shots.txt` |
| `src/gbtext.hpp` | the GHOST BATTLE name on the main menu |
| `src/menutrace.hpp` | dev-build recon tools for the game's Scaleform menus |
| `src/harvest.hpp` | the Data Recorders (Replay / LIVE Match), read-only |
| `src/brain.hpp` (wall combos), `analysis/wall_enders.py` | wall enders: from Practice demonstrations to `walls_<char>.txt` |
| `src/warmup_sound.hpp` | warmup sounds and Good Morning (the game's own voice lines / sound effects) |
| `src/jukebox_embed.hpp`, `jukebox/` | Jukebox Infinity built in: its own source (synced by `tools/sync_jukebox.py`) and dr_libs |
| `src/t7.hpp`, `src/names.hpp` | Tekken 7 memory layout; player-name pseudonymisation |
| `src/offline_menu.hpp`, `src/modes.hpp` | v2.0: the Offline menu's new entries; the modes' shared state and the mod's own progress file |
| `src/mode_tournament.hpp`, `src/tourney_*.hpp`, `src/ghost_players.hpp` | Ghost Tournament: options, bracket, Ghost Players, screens, pause menu |
| `src/team_select.hpp`, `src/team_hud.hpp`, `src/team_vs.hpp` | Team Battle: the team select screen, the team HUD, VS Team Battle |
| `src/vs_ghost.hpp` | VS Ghost Opponent and Ghost VS Ghost |
| `src/stages_*.hpp`, `src/stagelayout.hpp`, `src/stagetitle.hpp`, `src/stage_walls.hpp` | Custom Stage Framework: stage slots, Stage Select art, layout check, wall maps for custom stages |
| `src/addons*.hpp`, `addons/` | the add-on system and plugin host; the plugin interface (`t7ghost_addon.h`), the sample plugins and the example add-ons |
| `src/lifebars.hpp`, `src/unlocks.hpp`, `src/chests.hpp`, `src/notices.hpp` | lifebar items, rewards and their windows |
| `src/skins*.hpp`, `src/moku_*.hpp`, `src/tkm_load.hpp` | special skins and the new roster entry (spoilers) |
| `src/mode_secret*.hpp`, `src/secret_*.hpp`, `src/secret_*.inc`, `src/machine_media.hpp` | hidden content (spoilers) |
| `src/hud_hide.hpp`, `src/cohud.hpp`, `src/underlay.hpp`, `src/gamemsg.hpp` | HUD & Screen Modifiers, characters in front of the HUD, the drawing layer under the game's UI, round messages |
| `src/savesafe.hpp`, `src/update_check.hpp`, `src/coexist.hpp`, `src/t7plus.hpp` | save guard and backups, the update check, running next to other hooking mods |
| `analysis/` | Python: load recordings (replay and live) or the dataset, build profiles, frame data and wall maps; combo routes and punishes from Practice demonstrations |
| `tools/` | dataset intake (`add_recordings.py`), ini writer, wall-survey checker, replay auto-pilot, memory peek/sampler helpers; `tools/release/` learned-frame-data cleaner, privacy scan and the release packager |
| `docs/` | `research/` (the research notes for modders), `ADDONS.md` (the add-on guide), `TECHNICAL.md` (how the Ghost AI works), `DATASET.md` (the open data), `MAINTAINING.md` (carrying the project on) |
| `dataset/` | the dataset's manifest and checksums (the recordings themselves are a release download) |
| `dist/t7ghost.ini`, `dist/walls.txt`, `dist/learned_framedata.txt` | default settings, the stage wall maps and the learned punish windows shipped with releases |
| `dist/README.txt`, `dist/README_Data_Recorders.txt`, `dist/THIRD_PARTY_LICENSES.txt` | the readmes and licences inside the download |
| `dist/!ADD-ONs/`, `dist/Custom Stage Framework/`, `dist/teambattle/`, `dist/tournament/` | v2.0: the notes for the add-on and stage folders, the Team Battle select's pictures, the Ghost Players list and WINNER! layout. The mod's other content (models, lifebar paks, pictures, video) is binary game content and comes with the release download only |
| `dist/combos/` | the recorded combo routes (`routes_<char>.txt`), punishes (`punishes_<char>.txt`), taunts (`taunts_<char>.txt`) and wall enders (`walls_<char>.txt`) |
| `CHANGELOG.md` | what changed in each version |
| `third_party/`, `jukebox/third_party/` | MinHook (BSD-2), Dear ImGui (MIT), dr_libs (public domain / MIT-0) |

## Building

Windows, Visual Studio 2022 (x64 tools). From the repo root:

```
build.bat           -> build\dinput8.dll (dev build) and build\public\dinput8.dll (release build),
                       build\addon_plugins\ (the sample plugins and example add-ons)
build_harvest.bat   -> build\harvest_replay\dinput8.dll and build\harvest_live\dinput8.dll
```

Profiles and maps (Python 3.12, standard library only), from the unzipped dataset:

```
py -I analysis/build_profiles.py <dataset> <profiles out dir>
py -I analysis/framedata.py      <dataset> <framedata.txt>
py -I analysis/build_walls.py    <dataset>/walls/walls_survey.txt.gz <walls.txt>
py -I analysis/combos.py         <combo recordings>     (candidates; routes_<char>.txt are hand-picked)
py -I analysis/punishes.py       <combo recordings>     (punishes_<char>.txt)
py -I analysis/taunts.py         <combo recordings>     (taunts_<char>.txt: the winner's inputs after a KO)
py -I tools/add_recordings.py    <dataset> <new recordings folder> --registry <your private registry.json>
```

## Privacy

No player names are ever stored. Name-like strings are hashed in-process with a random key that never
leaves the recording PC; the public dataset and the profiles use pseudonyms only (P01, P02, ...) - the
name codes are removed before anything is published. Keep your own `salt.bin` (`t7GhostDataRecorder_private`, formerly `t7GhostHarvest_private`)
and `registry.json` private.

## License

MIT - see [LICENSE](LICENSE). This covers the mod's own code and the Ghost dataset. Third-party code keeps its own
license (`third_party/`), and third-party content keeps its makers' terms (the lifebar example in `addons/examples`
is The13arracuda's, included with permission).

## Credits

By t7ghostauthor.
Uses [MinHook](https://github.com/TsudaKageyu/minhook) and [Dear ImGui](https://github.com/ocornut/imgui)
(licenses in `third_party/`). Memory-layout starting points from the TekkenBot project's notes.
Unlockable lifebars / HUDs by The13arracuda and Sonny4546, special skins based on XPS models by Pedro-Croft,
Tekken-XPS, dezmasman and victorselkovtsk - the full credits are in `dist/README.txt` (NOTES).
Not affiliated with or endorsed by Bandai Namco. Tekken is a trademark of Bandai Namco Entertainment Inc.
