T7 SINGLE PLAYER EXPANSION - v2.0d PUBLIC BUILD  (by t7ghostauthor)
====================================================================
(formerly "T7 Ghost AI")

An overhaul of Tekken 7's single player. The offline CPU is replaced by "Ghosts": AI opponents that
learned from real players' matches. They copy how those players actually played - movement, habits,
strings, punishes and combos - with sharp execution, they know the walls of every stage, and they
adapt to YOUR habits while you play. Around them, the mod adds new offline game modes, a Custom Stage
Framework, an add-on system, the Jukebox Infinity music mod, rewards to unlock and many game, HUD and
screen modifiers.

This build ships Ghosts for 45 characters (118 recorded player profiles):
  Akuma, Alisa, Anna, Armor King, Asuka, Bryan, Claudio, Devil Jin, Dragunov, Eddy, Eliza, Feng,
  Ganryu, Geese, Gigas, Heihachi, Hwoarang, Jack-7, Jin, Josie, Julia, Katarina, Kazumi, Kazuya, King,
  Kuma, Lars, Law, Lee, Lei, Leo, Leroy, Lili, Lucky Chloe, Marduk, Miguel, Negan, Nina, Noctis, Paul,
  Shaheen, Steve, Xiaoyu, Yoshimitsu, Zafina.
Characters without a Ghost play as the game's normal CPU.

Requires: Tekken 7 on Steam, latest (final) version, Windows. Offline only - the AI, the new game
modes, the rewards and the gameplay modifiers are never active online. Only options that change
nothing but your own screen or sound (camera, HUD options, Jukebox) work online too; F1 marks them
"Online Friendly".

NEW IN v2.0d - FIXES
  - Fixed the special skins missing for a whole session on some PCs (the game loaded its item list
    before the mod was ready for it).
  - "Skip unlock popups" now works when the game runs in a language other than English (the money
    bag and customization item windows were only skipped in English).
  Updating from v2.0a / v2.0b / v2.0c: copy the new files over the old ones. Keep your own
  t7ghost\t7ghost.ini if you want to keep your settings; your unlocks and progress are kept either way.

NEW IN v2.0c - FIXES
  - Fixed for normal game installs (game files not unpacked by TKDataPatcher): Custom Slots for stage
    mods ("no free slot (14 in use)"), one of the special unlockables, the special skins' own moves
    and the game's names for text add-ons.
  - Linux (Proton) and some Windows PCs: the end-of-match menu never opened, so Ghost
    Tournament, Survival and Team Battle VS Ghost fell back into plain Ghost Battle. Those modes now
    always open it, even with F1 "End-of-match menu" switched off.
  - Fixed a crash loading a fight (e.g. Practice) after a match that used one of the special
    unlockables, and one of their intros in the first match after starting the game, which could
    stand still and never end.
  - The update check's button now says "Go to the download page" and opens the mod's GitHub page.
  Updating from v2.0a / v2.0b: copy the new files over the old ones. Keep your own t7ghost\t7ghost.ini
  if you want to keep your settings; your unlocks and progress are kept either way.

NEW IN v2.0b - FIXES
  - Fixed a crash when leaving Ghost Battle after a reward chest had opened, and chests that opened
    without the window that says what was unlocked.
  - VS GHOST OPPONENT now uses your own Controller Setup (buttons set to 1+2+3+4, Rage Art and so on
    did nothing there).
  - CUSTOM STAGE FRAMEWORK: oversized thumbnails fit their cell, a missing preview movie no longer
    freezes Stage Select, and stage mods in compressed .pak files show their own pictures.
  - The mod starts only inside Tekken 7 itself (the cause of a false alarm from Kaspersky).
  - New WINNER! artwork for Josie in Ghost Tournament.
  Updating from v2.0a: copy the new files over the old ones. Keep your own t7ghost\t7ghost.ini if you
  want to keep your settings; your unlocks and progress are kept either way.

NEW IN v2.0a - SINGLE PLAYER EXPANSION
  The biggest update the mod has had, and a new name: "T7 Ghost AI" is now "T7 Single Player
  Expansion". "Ghost AI" stays the name of the AI itself.
  - NEW OFFLINE GAME MODES on the main menu's Offline list, all played by the Ghosts:
    GHOST TOURNAMENT, SURVIVAL, TEAM BATTLE VS GHOST, VS TEAM BATTLE, VS GHOST OPPONENT and
    GHOST VS GHOST, next to GHOST BATTLE. See THE OFFLINE GAME MODES below.
  - CUSTOM STAGE FRAMEWORK: stage mods get their own slot on the Stage Select screen instead of
    replacing a stage - up to 43 stages in all. The Ghosts know the walls of custom stages too.
  - ADD-ONS: drop extras into one folder and switch them on or off in F1 - costume, HUD, lifebar and
    sound mods, more Ghost data, Ghost Tournament players, Ghost AI presets, warmup animations, text
    changes and plugins. Two sample plugins are pre-installed: HITSPHERES (draws where the fighters can
    be hit and their attacks, offline) and FIGHT INFO (live fight data). The guide: ADDONS.md.
  - REWARDS AND SECRETS: the new modes have rewards to earn, and a few things are hidden in the mod.
    They are not spoiled here.
  - NEW HUD & SCREEN MODIFIERS (online friendly): Force Character Names over Usernames, Hide Ranks,
    Hide Title Plates, Hide Account Icons, Hide Win Counter, Draw characters in front of the HUD.
  - UNRANKED BATTLES (F1 > Ghost Battle Mode Settings): play the Ghost modes without rank points.
  - YOUR SAVE FILES ARE PROTECTED AND BACKED UP: see YOUR SAVE FILES below.
  - UPDATE CHECK: the top of the F1 panel says when a newer version is out (can be switched off).
  - SINGLE PLAYER EXPANSION ENABLED (the last row of F1): one switch that turns the whole mod off or
    on from the next game start.
  CHANGELOG.md lists every change, and the changes of every older version.

INSTALL
  1. Steam > Tekken 7 > right-click > Manage > Browse local files.
  2. Open  TekkenGame\Binaries\Win64  (the folder with TekkenGame-Win64-Shipping.exe).
  3. If a dinput8.dll is already there (another mod), move it somewhere safe first.
  4. Open the zip. Copy everything INSIDE its Win64 folder into that folder:
       dinput8.dll                the mod
       t7ghost                    settings, Ghost data, the modes' files, the !ADD-ONs folder
       Custom Stage Framework     where stage mods go
       Jukebox Songs, t7jukebox   the built-in Jukebox Infinity
  5. Start the game. A small note in the top-left corner confirms the mod is loaded. Press F1 for the
     settings panel.
  6. To fight the Ghost AI: set the CPU difficulty to ULTRA HARD in the Game Options, then pick any
     mode of the Offline list, Arcade Battle or Practice.

UPDATING FROM T7 GHOST AI (v1.4b OR OLDER)
  Install as above, replacing the old files. Things to know:
  - Your settings: to keep them, do not replace your own  t7ghost\t7ghost.ini  (new options then use
    their defaults until you change them; a very old ini without a Ghost AI Preset starts on "Custom
    Settings" with your own values - pick a preset in F1 to use one). You can also keep your own
    opponent_*.txt and learned_framedata.txt in the t7ghost folder (what the AI learned from you).
  - Before v1.1a the mod file was called version.dll: DELETE an old version.dll from the Win64
    folder. While it is still there the new dinput8.dll stays switched off and a message box reminds
    you.
  - The standalone Data Harvesters (before v1.4a) are not needed any more: both recorders are built
    in (F1 > Data Volunteering).
  - A standalone Jukebox Infinity keeps working: the built-in one runs, with your songs and playlists,
    and F1 tells you which file you can delete.

WHERE THE GHOSTS PLAY
  - Every mode of the main menu's Offline list below, ARCADE BATTLE and PRACTICE (set the opponent
    (2P) to "CPU" and the CPU level to "ULTRA HARD"), whenever the opponent's character has a Ghost.
  - TREASURE BATTLE  ->  GHOST BATTLE MODE (see below).
  The AI as a whole, Arcade Battle and Treasure Battle can each be switched off in the F1 panel.

THE OFFLINE GAME MODES  (main menu > Offline)
  The Offline list now reads: Arcade Battle, Ghost Battle, Ghost Tournament, VS Ghost Opponent, Team
  Battle VS Ghost, Survival, VS Battle, VS Team Battle, Ghost VS Ghost, Practice.
  - GHOST BATTLE: Treasure Battle reworked - see GHOST BATTLE MODE below.
  - GHOST TOURNAMENT: a tournament bracket against Ghost Players, each with a name, a picture and
    things to say. Its options window sets the type (single or double elimination), how many Ghost
    Players enter (3-7) and Simultaneous Battles (the other matches of a round are played while you
    play yours; off = they are fought one by one for you to watch). Watch the bracket fill in, fight
    your way to the final, and win for the WINNER! screen - and to unlock rewards.
  - SURVIVAL: fight Ghost after Ghost with one health bar. How many can you beat in a row? The menu
    shows your best streak.
  - TEAM BATTLE VS GHOST: pick a team of 1-8 characters on the new team select screen (costumes
    included), then the CPU's team. One-round fights; the winner stays on with the health they have
    left plus a little. The last team standing wins.
  - VS TEAM BATTLE: the same for two players on one PC.
  - VS GHOST OPPONENT: choose your side, your character, the CPU's character and costume, and the
    stage, and play it like a VS Battle. A character without a Ghost is played by the game's CPU at
    your Arcade difficulty. After the match, the result window's Rematch row switches with left /
    right between the same stage and a new one.
  - GHOST VS GHOST: choose two characters and a stage, then watch their Ghosts fight.
  Ghost Tournament, Survival and Team Battle VS Ghost count for your rank like Ghost Battle does,
  unless Unranked Battles is ticked; the VS-based modes never do.

GHOST BATTLE MODE  (Treasure Battle reworked - the main menu calls it GHOST BATTLE)
  - Matches use the round count and the time limit from your Game Options (Treasure Battle normally
    forces first to 2 and 60 seconds).
  - A random stage every fight.
  - Opponents are only characters with a Ghost - taken from the game's own ranked ghosts (any rank),
    so they keep their names and custom outfits.
  - END-OF-MATCH MENU after every win or loss, in the game's own result window (controller or keyboard,
    with your own button settings: up/down, left/right, confirm; the game's menu sounds):
        Rematch < Same stage | New stage >     same opponent; left/right picks the stage
        Next Opponent: < x >                   left/right to choose one of three different characters
        Choose a specific Opponent and Stage   the game's Simple Select screen: the Ghost and its
                                               costume, your character and costume, and the stage
        Return to Character Select             straight back to Character Select
        Return to Main Menu
  - No treasure chest icons on the match HUD (your rewards still show after the match).
  - Options in the F1 panel (Ghost Battle Mode): Random stage, Only enable Ghost AI Characters,
    Costumes (+ Customization slot to force on Ghosts), End-of-match menu (its native look:
    F1 > Debug Settings > Native look end-of-match menu; untick it for the overlay version), Call it
    GHOST BATTLE, Hide treasure chests, Skip treasure chest opening, Skip unlock popups (you still
    get everything, only the windows are not shown), Random player per ghost (each Ghost imitates one
    recorded player instead of all of them merged), and Special fights per kind (Boss, Turbo, Heist,
    Double Damage, Aerial Juggle; all off by default).
  - UNRANKED BATTLES (F1 > Ghost Battle Mode Settings, off by default): Ghost Battle, Survival, Ghost
    Tournament and Team Battle matches no longer add or take rank points, and there are no promotion or
    demotion matches (no PROMOTION / DEMOTION MATCH banner, no PROMOTION / DEMOTION CHANCE on the
    lifebar, no rank gauge on the result screen). Your rank and any pending promotion stay as they
    were; the match statistics still count.
  Treasure Battle's own rewards and progress are left untouched.

CUSTOM STAGE FRAMEWORK  (F1 > Custom Stage Framework)
  Stage mods no longer have to replace each other: each one can be a stage of its own on the Stage
  Select screen, taking Tekken 7 from 29 stages to as many as 43.
  - Put each stage mod in its own folder inside  Win64\Custom Stage Framework  - the folder's name is
    the stage's name. Inside: the stage mod's .pak file(s) as downloaded, and optionally
    thumbnail.png / .jpg (its Stage Select picture) and title.png (its title picture; without one the
    title is written in the game's own lettering). The note in that folder explains it again.
  - F1 > Custom Stage Framework lists every stage found and lets you choose how each is used: in
    place of the stage it was made for, or in a Custom Slot of its own. Press Rescan after adding or
    removing one.
  - Don't keep the same stage mod in ~mods as well - F1 warns when a ~mods pak replaces the same stage.
  - The Ghosts know the walls of custom stages, and each custom stage can have its own music in the
    Jukebox.
  - Online: stages in Custom Slots are never used online. A stage used in place of the stage it was
    made for stays on your screen online only when its layout (walls, floors) is the same as that
    stage's; otherwise F1 marks it DISABLED ONLINE.

ADD-ONS  (F1 > Add-Ons)
  Extras for the mod, installed by dropping them into  Win64\t7ghost\!ADD-ONs  - one folder, one .zip
  or a single .pak / .dll / .asi file per add-on. Each gets a checkbox in F1 > Add-Ons (press Rescan
  there, or restart the game). No game file is replaced.
  - What add-ons can be: costume, HUD, lifebar, sound and other .pak mods; more Ghost data; Ghost
    Tournament players; Ghost AI presets (F1 > Ghost AI Settings can save your own settings as one);
    warmup animations; text changes; and plugins - small programs with their own F1 options. Only
    install plugins you trust.
  - Pre-installed: "Hitspheres (Sample Plugin)" (F1 > Add-Ons > Plugins > Hitspheres: tick Show P1 /
    Show P2 to see where the fighters can be hit and their attacks; offline only) and "Fight Info
    (Sample Plugin)". Untick either, or delete its folder, if you do not want it.
  - !ADD-ONs\!!EXAMPLE_ADD-ONS holds one example of every kind for people who make add-ons; the mod
    never reads that folder.
  - Stage mods and music do not go here (Custom Stage Framework / Jukebox Songs).
  ADDONS.md in this download is the full guide, for players and for makers.

REWARDS AND SECRETS
  The new modes have rewards to earn - winning Ghost Tournaments is a good place to start - and a few
  things are hidden in the mod. What they are and how to get them is for you to find out.
  The mod keeps its own progress in  Win64\t7ghost\progress.txt  (plain text; edit at your own risk).

JUKEBOX INFINITY  (F1 > Jukebox Infinity, on by default)
  Jukebox Infinity is built into this mod: a Jukebox entry on the main menu lets you pick the music
  for every stage and the menus - the game's own songs, or your own mp3, wav and wem files from the
  "Jukebox Songs" folder next to the game exe (sub-folders organise them). Its settings live in
  T7Jukebox.ini and the t7jukebox folder next to the exe - the same as the standalone Jukebox
  Infinity, so an existing setup carries over. Ticking / unticking it applies from the next game
  start. If the standalone Jukebox Infinity (its winmm.dll or another name) is installed too, the
  built-in one runs and F1 tells you which file you can delete.

WARMUP ANIMATIONS AND CINEMATIC ANGLES  (F1 > Game Modifiers, on by default)
  - WARMUP ANIMATIONS (offline battles only): during "Round N ... Fight!" the fighters play a warmup animation for the
    situation - Round 1, one win from the match (up), one loss from losing it (down), final round -
    instead of standing in their stance, then ease into their stance by "Fight!". 51 characters have
    at least one (every character). They live in Win64\t7ghost\warmup; warmup\tuning.txt trims and blends them per
    character (Ctrl+F9 reloads it).
  - WARMUP CINEMATIC ANGLES: Round 1 opens with a slow forward dolly onto the fighters instead of the
    overhead swoop; later rounds play one of several camera shots (match point, final round, three
    variations or the game's own swoop as an adjustable shot, never the same variation twice in a row -
    warmup\camera_shots.txt). The lifebars and the P1 / P2 markers fade in. Follows Camera Distance.
    Online friendly: every game mode, online too (only your screen changes).
  - HIDE P1/P2 MARKER HUD (F1 > HUD & Screen Modifiers): no P1 / P2 / YOU / CPU markers over the
    fighters at the start of a round. Works online too (only your screen changes).
  - FORCE CHARACTER NAMES OVER USERNAMES (F1 > HUD & Screen Modifiers, off by default): each lifebar
    shows the character's name in the game's own lettering instead of your / the opponent's username.
    Works offline and online (only your screen changes); ticking / unticking switches at once.
  - HIDE RANKS / HIDE TITLE PLATES / HIDE ACCOUNT ICONS / HIDE WIN COUNTER (F1 > HUD & Screen
    Modifiers, all off by default): hide the players' ranks, title plates or account icons on the
    lifebars, or the "Wins" win-streak counters at the bottom of the screen. Each works on its own and
    with Force Character Names; offline and online (only your screen changes); switches at once.
  - DRAW CHARACTERS IN FRONT OF THE HUD (F1 > HUD & Screen Modifiers, off by default): the fighters
    appear in front of the lifebar HUD (lifebars, rage, gauges, names, account icons, wins), as in
    Tekken 8. The round messages (Round 1, Fight!, K.O. ...), the pause menu, the result screens and the
    Practice panels stay in front of them. Thin see-through parts (glows, sparks) can stay behind the
    lifebars. Every mode, online too (only your screen changes); switches at once.
  - Some warmups are the characters' own intro and win poses from the game. Making more: tick
    F1 > Debug Settings > Pose tools (off by default) - the mod then records intros and win poses,
    F9 / F10 / F11 preview them offline, F12 exports the ones listed in t7ghost\pose_export.txt
    (details: tools/warmup/POSE_EXPORT.md on the GitHub page). Debug Settings > Warmup animation test
    keys: F5-F8 play a fighter's warmups on demand (Shift = P2).

IN-GAME SETTINGS PANEL  (press F1)
  F1 opens and closes the panel at any time, also mid-fight. Use the mouse:
  - AI enabled, Arcade Battle, Treasure Battle
  - Ghost AI Preset     Basic / Medium Challenge / Challenging / Very Challenging / Unfair, or Custom
                        Settings (below)
  - Reaction time       how fast it reacts to you (14 frames = strong human; lower = faster)
  - Input read (cheat)  chance per move that it knows your move the instant you press it
  - Guard skill, Decision skill, Adapt to you, Throw breaks
  - Punishment Proficiency   chance of a perfect punish (0% = the players' own punishing)
  - Combos              own habits / finish when appropriate / always finish
  - Wall awareness      sidesteps away from walls, defends corners, presses you into walls; with
                        its back to a wall but you 3.25 m or more away it comes out to approach
                        (shows what it currently thinks about the walls, and the distance)
  - Timer awareness     the last 9 seconds of a round: behind on life, it pressures you (quick
                        strikes, lows, throws, plus-on-block moves); ahead, it holds the lead
                        (backdashes, guards). Wall awareness comes first.
  - Ghost Battle Mode   the options above (Costumes: Treasure Battle's CPU outfits / 1P only / 1P-4P /
                        Presets / your own customizations / Random; customization slot to force)
  - Ghost Imitation Settings  per character: merged (default, all recorded players as one), hybrid,
                        or one recorded player only
  - Game Modifiers      No Rage, No Power Crush, No Screw, No Wall Bound, Good Morning, Warmup Animations, Health
                        25-500%, Backdash Distance, Sidestep Distance (offline only; immediately,
                        Health per round); Warmup Cinematic Angles (online friendly)
  - HUD & Screen Modifiers  Camera Distance, Camera Height Offset, Lifebar HUD X / Y / Size, Round
                        Messages X / Y / Size (Round 1, Fight!, K.O. ...), Hide P1/P2 Marker HUD,
                        Force Character Names over Usernames, Hide Ranks / Title Plates /
                        Account Icons / Win Counter, Draw characters in front of the HUD
                        (every mode, online too - only your own screen changes)
  - Jukebox Infinity    Enable Jukebox Infinity (from the next game start); says so when the standalone
                        Jukebox Infinity is installed as well
  - Custom Stage Framework  every stage mod found, and how each is used (in place of its stage or in a
                        Custom Slot); Rescan
  - Debug Settings      Check for updates, Native look end-of-match menu (Ghost Battle), Enable Save
                        Backups (all on); warmup test keys, warmup sound timing keys + sound picker,
                        pose tools (all off). While T7 Plus runs next to this mod, also "Full main
                        menu with T7 Plus" (on): it keeps the main menu's Offline entry, the home of
                        this mod's modes, which T7 Plus' Clean Main Menu would remove.
  - Data Volunteering (optional)  Replay / LIVE Match Data Recorder (one at a time, off), Open
                        Replay / LIVE Data folder buttons
                        and the Start Replay Data Gathering button - see README_Data_Recorders.txt
  - PLEASE HELP!        how you can help: send play data recorded with the Data Recorders
  - Add-Ons             every add-on found, by type, each with a checkbox; plugins' own options; Rescan,
                        Open the !ADD-ONs folder
  - Reset to defaults / Forget my habits
  - Menu key: Change    another key for the panel (Ctrl / Shift / Alt combinations too)
  - Single Player Expansion Enabled   the last row. Unticked: from the next game start nothing of the
                        mod runs - Ghost AI, game modes, custom stages, Jukebox, add-ons - except
                        this panel, to switch it back on.
  Changes take effect immediately and are saved to Win64\t7ghost\t7ghost.ini. The panel shows
  whether the AI is active and which Ghost it is playing as, and at the top whether a newer version
  of the mod is out. While the panel is open, the mouse and keyboard go to the panel.

THE INI FILE  (Win64\t7ghost\t7ghost.ini - each option is explained right under it)
  Everything in the panel can also be set here. [ui] menu_key changes the panel key (e.g. Insert,
  Ctrl+F1). After editing the file while the game runs, press Ctrl+F9 in the game to reload it.

WHAT THE AI REMEMBERS
  While you play, the AI learns. It writes into the t7ghost folder:
  - learned_framedata.txt   how many frames it really had after blocking moves (this build already
                            includes 2063 such readings)
  - opponent_<number>.txt   your habits per character you play (how often you attack, lows, getups,
                            what it could punish, sidesteps). "Forget my habits" in the panel (or
                            deleting these files) makes it forget you.
  t7ghost.log is a short log of what loaded. Nothing is sent anywhere.

YOUR SAVE FILES
  The mod never writes your Tekken 7 save files itself, and it stops the game from writing one before
  the game has read it (a write that early would replace your progress with an empty profile).
  Each time you start the game, it also copies your save files into  Win64\t7ghost\save_backups
  (your profile: the last 10 copies; your customizations: the last 2), only when they changed. While you
  play, your profile is also copied the first time the game saves it after 20 minutes have passed since
  its last copy (the during_play folder: the last 5).
  save_backups\README.txt explains how to put a copy back. To stop the copies, untick
  F1 > Debug Settings > Enable Save Backups (or [saves] backups=0 in t7ghost.ini).
  Special skins: the game's save never contains one. A customization saved with a special skin is stored as
  the base character's default outfit plus the slot's other items, and t7ghost\progress.txt notes which slot
  wears the skin. Without the mod, the slot simply shows the base character. The first time you have a
  special skin, your save files are also copied once (save_backups\before_special_skins_<date>).
  Special skins are for offline play: online and in replays you see the base character.
  In Customization, while a special skin's Full Body item is on the preview, the intro and win pose
  previews play that skin's own poses, voice and cameras.

THE PLAYERS
  The Ghosts are built from saved replays and online matches of real players. Players are pseudonyms
  (P01, P02, ...); no names, IDs or other personal information are included.

TROUBLESHOOTING  (no note in the top-left corner, or F1 does nothing)
  First look for  Win64\t7ghost\t7ghost.log  after starting the game once.
  - NO t7ghost.log: the mod was not loaded.
      * dinput8.dll must sit right next to TekkenGame-Win64-Shipping.exe, in
        TEKKEN 7\TekkenGame\Binaries\Win64 - not in the main TEKKEN 7 folder, not in a subfolder.
      * Your antivirus may have removed or blocked dinput8.dll (mods that hook the game are often
        flagged). Check that the file is still there after starting the game; allow it if needed.
      * With hidden file extensions, make sure the file is really named dinput8.dll (not
        dinput8.dll.dll).
      * Steam Deck / Linux (Proton): set the game's launch options to
            WINEDLLOVERRIDES="dinput8=n,b" %command%
      * Another mod also needs the name dinput8.dll: the mod works under the names winmm.dll,
        version.dll, dsound.dll and xinput1_3.dll too - rename it to one that is free and start the
        game again. Also try another name if the game does not load dinput8.dll on your PC.
  - The log says "unsupported game build": the mod only works with the latest Steam version of
    TEKKEN 7. Update the game, or verify its files in Steam (Properties > Installed Files). A message
    box says so when the game starts.
  - The log says "could not hook Present" or "overlay: could not start": another overlay or graphics
    tool is in the way (ReShade, RivaTuner / MSI Afterburner, Special K, ...). Turn it off and restart
    the game. A message box says so when the game starts.
  - The log says "overlay: ready" but F1 does nothing: on many laptops F1 needs the Fn key (Fn+F1),
    or another program may use F1. You can pick another key: [ui] menu_key in t7ghost.ini
    (e.g. Insert or Ctrl+F1).
  - The new modes are missing from the Offline list and F1 is greyed out: "Single Player Expansion
    Enabled" (the last row of F1) is unticked. Tick it and restart the game.
  Still stuck? Report it on the GitHub page with your t7ghost.log - it only lists what the mod loaded.

UNINSTALL
  Delete dinput8.dll and the t7ghost folder from the Win64 folder (put back any dinput8.dll you moved).
  The Jukebox Songs and t7jukebox folders and T7Jukebox.ini can go too (keep them if you use the
  standalone Jukebox Infinity), and the Custom Stage Framework folder (it holds your stage mods).
  To only switch the mod off for a while, untick "Single Player Expansion Enabled" in F1 instead.

NOTES
  - Not affiliated with or endorsed by Bandai Namco. Tekken is a trademark of Bandai Namco
    Entertainment Inc.
  - Uses MinHook (BSD 2-clause) and Dear ImGui (MIT) - see THIRD_PARTY_LICENSES.txt.
  - Unlockable lifebars / HUDs by The13arracuda; the Tekken 6 lifebar by Sonny4546 (the bar) together
    with The13arracuda (the round dots, timer, win digits and name pictures). The example add-on
    "Lifebar - Tekken 6 BR Reborn HUD" is The13arracuda's too. Included with their permission.
  - XPS models were used during the development of this mod. Thank you to:
      * Pedro-Croft, "Michelle Chang TTT2 New Textures XPS Download"
        https://www.deviantart.com/pedro-croft/art/Michelle-Chang-TTT2-New-Textures-XPS-Download-594322125
      * Tekken-XPS, "Miharu Hirano Tekken Tag 2 DL"
        https://www.deviantart.com/tekken-xps/art/Miharu-Hirano-Tekken-Tag-2-DL-824319329
      * Pedro-Croft, "Tekken 6 Raven (1P) XPS Download"
        https://www.deviantart.com/pedro-croft/art/Tekken-6-Raven-1P-XPS-Download-692768024
      * dezmasman, "TTT2 Bryan and Bruce"
        https://www.deviantart.com/dezmasman/art/TTT2-Bryan-and-Bruce-624829787
      * victorselkovtsk, "Christie Monteiro TT2"
        https://www.deviantart.com/victorselkovtsk/art/XNALARA-XPS-Christie-Monteiro-TT2-703448688
      * Tekken-XPS, "Mokujin Tekken Tag 2 Model DL" (DeviantArt). Thank you!
  - The warmup converters (tools/warmup, not needed to play) use kiloutre's
    BlenderTekkenAnimationImporter and a Tekken 7 mannequin .blend in Blender; neither is included.
  - Updates: https://github.com/NobodyCatchMe-AZ92/T7-Ghost-AI or tekkenmods.com
  - Update check: T7 Single Player Expansion checks GitHub once per game start for a newer release (one anonymous HTTPS
    request; nothing about you or your game is sent). Untick F1 > Debug Settings > Check for updates to turn
    this off.
