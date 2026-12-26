"""Write t7ghost.ini in the release layout (the author's sample): version header, then each
option followed by its explanation, two blank lines between options.

  py -I tools/write_ini.py OUT.ini [--from EXISTING.ini]

--from keeps the values (and [profiles] lines) of an existing ini, old or new layout; without it the
defaults below are written (release template).
"""
import configparser
import sys

VERSION = "2.0b"  # keep in step with T7_VERSION_STR in src/main.cpp (letter = new ghost data, number = new features)
DOWNLOAD = "https://github.com/NobodyCatchMe-AZ92/T7-Ghost-AI"

# (key, default, explanation)
AI = [
    ("mod_enabled", "1", '1 = the replay-trained AI replaces the CPU offline: Practice "CPU" dummy at Ultra Hard, Arcade and Treasure Battle (never online)'),
    ("arcade", "1", "1 = also in Arcade Battle (characters without a profile keep the game's CPU)"),
    ("treasure_battle", "1", "1 = also in Treasure Battle (characters without a profile keep the game's CPU)"),
    ("ai_preset", "3", "Ghost AI Preset: 0 = Custom Settings (the values below), 1 = Basic, 2 = Medium Challenge, 3 = Challenging, 4 = Very Challenging, 5 = Unfair. A preset overrides the values below (they are kept for Custom Settings)."),
    ("ai_preset_list", "2", "(internal: the preset numbering above - leave it at 2)"),
    ("ai_preset_addon", "", "The name of a Ghost AI preset from an add-on (F1 > Add-Ons > Ghost AI Presets), when one is chosen; empty = none. While it is set, ai_preset stays 3: what the mod falls back to when that add-on is removed."),
    ("reaction_frames", "14", "frames before the AI reacts to what you do (60 = 1 second). 13-15 = strong human"),
    ("input_read_chance", "0", '0-100: chance per move that the AI "reads" your move instantly (cheat). 0 = fair'),
    ("punish_proficiency", "50", "0-100: Punishment Proficiency. 0 = the player's own punishers and timing; 1-100 = chance that a punish "
                                "is perfect (the best punish for that opening, on the first possible frame)"),
    ("combo_style", "1", "0 = the player's own combo habits, 1 = finish combos when appropriate (recorded routes, "
                         "ended early when a hit misses or a wall is close), 2 = always finish combos"),
    ("guard_skill", "100", "0-100: how often perceived attacks are guarded correctly (scaled by the player's guard habit)"),
    ("decision_skill", "60", "0-100: How much the Ghosts favour attacks that are statistically proven to land more often than ones that whiffed or got counter-hit."),
    ("adapt", "70", "0-100: how strongly the AI adapts to YOUR habits learned during play (kept per character you use)"),
    ("throw_break_chance", "0", "throw breaks: 0 = each player's own break rate from the replays (most ~5-15%), 1 = never, 2-100 = % chance (100 = always)"),
    ("wall_awareness", "1", "1 = on, 0 = off. Tick to let the location of nearby walls influence the Ghost's behaviors. Ghosts will sidestep away from walls, defend near corners, pressure you against walls."),
    ("timer_awareness", "1", "1 = on, 0 = off. Tick to let the round timer influence the Ghost's behaviors: in the last 9 seconds of a round, a Ghost behind on life pressures you (quick strikes, lows, throws, moves that are plus on block); a Ghost ahead on life holds its lead (backdashes, guards, attacks far less). Wall awareness comes first."),
    ("taunts", "1", "1 = on, 0 = off. The Ghosts taunt now and then, as their players did (some characters only)."),
]
PROFILES_NOTE = ("; per character id: c21=merged (default: all recorded players as one),\n"
                 "; c21=hybrid (best player's style, other players fill gaps + share punishes/combos), or c21=Katarina-P01 (that player only)")
UI = [
    ("menu_key", "F1", "key that opens/closes the in-game settings panel: F1-F24, Insert, Home, End, Delete, PageUp, PageDown, Pause, a letter, a digit, Numpad0-9...; "
                       "Ctrl+ / Shift+ / Alt+ in front for a combination (e.g. Ctrl+F1). Also changeable in the menu itself (Menu key: Change, at the bottom);"),
    ("warmup_test_keys", "0", "1 = on, 0 = off (default). Debug Settings: F5 / F6 / F7 / F8 play P1's Round 1 / Down / Up / Final Round warmup (Shift = P2). Offline battles only."),
    ("warmup_sound_keys", "0", "1 = on, 0 = off (default). Debug Settings: Insert / Shift+Insert place the sound picked in F1 at P1's / P2's current warmup frame (warmup\\sounds.txt), Delete / Shift+Delete remove the last one placed. Offline battles only."),
    ("pose_tools", "0", "1 = on, 0 = off (default). Debug Settings: records intros / win poses (pose_moves.txt); F9 / F10 / F11 preview them, F12 exports pose_export.txt as warmups. Offline battles only."),
]
MODS = [
    ("no_rage", "0", "1 = on, 0 = off. No Rage: nobody gets rage (no rage damage boost, Rage Arts or Rage Drives). Offline battles only, takes effect immediately."),
    ("no_power_crush", "0", "1 = on, 0 = off. No Power Crush: power crush moves lose their armor. Offline battles only, takes effect immediately."),
    ("no_screw", "0", "1 = on, 0 = off. No Screw: screw moves give a normal juggle hit instead of extending the combo. Offline battles only, takes effect immediately."),
    ("no_wall_bound", "0", "1 = on, 0 = off. No Wall Bound: wall bound moves give a normal wall splat instead of bouncing the opponent off the wall. Offline battles only, takes effect immediately."),
    ("good_morning", "1", "1 = on, 0 = off. Good Morning: the announcer greets you at the Bandai Namco splash screen when the game starts."),
    ("backdash", "100", "Backdash Distance: how far both players' default backdash (b,b) travels, in percent of normal (1-200). Offline battles only, takes effect immediately."),
    ("sidestep", "100", "Sidestep Distance: how far both players' sidesteps and sidewalks (tap / hold up or down) travel, in percent of normal (1-200). Offline battles only, takes effect immediately."),
    ("camera", "100", "Camera Distance: how far the normal battle camera is from the fighters, in percent of normal (1-200; lower = closer). Rage Arts, heavy-hit zoom-ins and other cinematic shots keep their own framing. Every game mode, online too (only your screen changes); takes effect immediately."),
    ("camera_height_free", "0", "1 = the camera height is set with camera_height below; 0 (default) = it follows Camera Distance (0 cm at 100%, +5 cm at 120%, linear). Every game mode, online too."),
    ("camera_height", "0", "Camera Height Offset: moves the normal battle camera straight up (+) or down (-), in cm (-100..100), without tilting it. Every game mode, online too; takes effect immediately."),
    ("hud_x", "0", "Lifebar HUD X: moves the lifebar HUD (health bars, names, portraits, rage, timer, round markers, ranks, title plates) left (-) / right (+), -500..500 (a step = 2 HUD pixels). Every game mode, online too."),
    ("hud_y", "0", "Lifebar HUD Y: moves the lifebar HUD up (-) / down (+), -500..500 (a step = 2 HUD pixels). Every game mode, online too."),
    ("hud_scale", "100", "Lifebar HUD Size: in percent of the size Options > HUD Settings gives it (50-150), around the screen centre. Every game mode, online too."),
    ("message_x", "0", "Round Messages X: moves the round messages (Round 1 / 2 / 3, Final Round, Ready?, Fight!, K.O., Perfect, Great ...) left (-) / right (+), -500..500 (a step = 2 HUD pixels). Every game mode, online too."),
    ("message_y", "0", "Round Messages Y: moves the round messages up (-) / down (+), -500..500. Every game mode, online too."),
    ("message_scale", "100", "Round Messages Size: the round messages' size in percent (50-150), around the screen centre. Every game mode, online too."),
    ("health", "100", "Health: both players' health bars in percent of normal (25-500; 200 = twice the damage to KO). Offline battles only, from the next round."),
    ("warmup", "1", "1 = on, 0 = off. Warmup Animations: during \"Round N ... Fight!\" the fighters play a warmup animation for the situation (Round 1, match point up / down, final round) from Win64\\t7ghost\\warmup. Offline battles only."),
    ("warmup_camera", "1", "1 = on, 0 = off. Warmup Cinematic Angles: Round 1 opens with a forward dolly instead of the overhead swoop, later rounds pick one of several camera shots (warmup\\camera_shots.txt) or the game's own; the lifebars and P1 / P2 markers fade in (warmup\\tuning.txt). Every game mode, online too (only your screen changes)."),
    ("warmup_cam_curve", "6", "Warmup Cinematic Angles' Round 1 dolly pacing: 3, 4, 5 or 6 (default; 5 plus the Camera Distance scaling)."),
    ("hide_markers", "0", "1 = hide, 0 = the game's normal markers. Hide P1/P2 Marker HUD: the P1 / P2 / YOU / CPU markers over the fighters at the start of each round. Every game mode, online too (only your screen changes)."),
    ("character_names", "0", "1 = on, 0 = off (default). Force Character Names over Usernames: each lifebar shows the character's own name (the game's name picture) instead of the username (rank, title plate and account icon follow their own Hide options). Every game mode, online too (only your screen changes); switches at once, also mid-fight."),
    ("hide_ranks", "0", "1 = on, 0 = off (default). Hide Ranks: no player ranks on the lifebar HUD. Every game mode, online too (only your screen changes); switches at once, also mid-fight."),
    ("hide_titles", "0", "1 = on, 0 = off (default). Hide Title Plates: no player title plates on the lifebar HUD. Every game mode, online too (only your screen changes); switches at once, also mid-fight."),
    ("hide_account_icons", "0", "1 = on, 0 = off (default). Hide Account Icons: no account icons (e.g. Steam) on the lifebar HUD. Every game mode, online too (only your screen changes); switches at once, also mid-fight."),
    ("characters_over_hud", "0", "1 = on, 0 = off (default). Draw Characters in front of the HUD (F1 > HUD & Screen Modifiers): the fighters are drawn in front of the lifebar HUD (lifebars, rage, gauges, names), as in Tekken 8; the round messages, the pause menu and the result screens stay in front of them. Every game mode, online too (only your screen changes); switches at once."),
    ("hide_win_counter", "0", "1 = on, 0 = off (default). Hide Win Counter: no \"Wins\" win-streak counters at the bottom left / right of the screen. Every game mode, online too (only your screen changes); switches at once, also mid-fight."),
]
GB = [
    ("enabled", "1", "1 = on, 0 = off. Converts Treasure Battle into Ghost Battle - round counts affected by your Game Options, Random Stages every new match, and more."),
    ("random_stage", "1", "1 = on, 0 = off. A new random stage every match (the game normally keeps one stage for five fights)."),
    ("ghost_opponents", "1", "1 = on, 0 = off. Only queue characters that have Ghost data. Characters without Ghost data will never appear with this option ticked."),
    ("special_boss", "0", "1 = on, 0 = off. Special fights: boss encounters (Devil Kazumi and the special opponents, e.g. Akuma, Jin). Off = a regular fight instead."),
    ("special_turbo", "0", "1 = on, 0 = off. Special fights: Turbo Battle (a ranked ghost fight at a faster game speed)."),
    ("special_heist", "0", "1 = on, 0 = off. Special fights: Heist Battle (a special encounter with its own opponent)."),
    ("special_double_damage", "0", "1 = on, 0 = off. Special fights: Double Damage Battle (every hit does double damage)."),
    ("special_aerial_juggle", "0", "1 = on, 0 = off. Special fights: Aerial Juggle Battle (only juggles do damage)."),
    ("costumes", "0", "0 = Default Treasure Battle CPU Costumes (the ranked ghosts' customized outfits), 1 = 1P Costumes Only, 2 = 1P, 2P, 3P, 4P Costumes Only (a random one per opponent; 3P and 4P only for the characters that have them), 3 = 1P-4P and Preset Costumes, 4 = 1P-4P, Preset, and Player Customizations, 5 = 1P-4P and Player Customizations, 6 = Player's Own Customizations Only (a 1P-4P costume for characters you have none for), 7 = Random (all of the above)."),
    ("custom_slot", "0", "Customization slot to force on Ghosts (Costumes 4-7): 0 = Any (a random pick from the slots you saved for that character), 1-10 = that slot (characters without one in it wear a 1P-4P costume)."),
    ("end_menu", "1", "1 = on, 0 = off. Tick to enable Ghost Battle's custom end of match menu options (choose the next opponent, rematch with same stage, rematch on new stage, etc)"),
    ("native_menu", "1", "1 = on, 0 = off. Show the end-of-match menu inside the game's own result window. 0 = the overlay menu instead."),
    ("rename", "1", "1 = on, 0 = off. The main menu calls the mode GHOST BATTLE instead of TREASURE BATTLE."),
    ("hide_chests", "1", "1 = on, 0 = off. No treasure chest icons on the match HUD (the results screen still shows your rewards)."),
    ("skip_chest_opening", "1", "1 = on, 0 = off. Skips the treasure chest opening animation on the results screen. The windows showing what you unlocked still appear."),
    ("skip_unlock_popups", "0", "1 = on, 0 = off. Skips the windows that show what you unlocked (customization items, money bags). You still get everything - only the windows are not shown."),
    ("unranked", "0", "1 = on, 0 = off. Unranked battles: disables the ranking system in Ghost Battle mode matches."),
    ("random_player", "0", "1 = on, 0 = off. Tick to make it so every opponent you encounter is only based on ONE ghost profile. Ticking this option makes the opponents you encounter less intelligent overall, but more unique in playstyle (e.g. you may encounter two Paul opponents who play very differently). Recommended is unticked/disabled."),
]
JUKEBOX = [
    ("enabled", "1", "1 = on, 0 = off. Enable Jukebox Infinity: customize the music with a Jukebox mode on the main menu; custom mp3, wav and wem files go into the Jukebox Songs folder next to the game exe (settings: T7Jukebox.ini there). Applies from the next game start."),
]
EXPANSION = [
    ("enabled", "1", "1 = on (default), 0 = off. Single Player Expansion Enabled (F1, the last row): 0 = from the next game start nothing of the mod runs (Ghost AI, game modes, custom stages, Jukebox, add-ons ...) except the F1 panel, to switch it back on."),
]
TOURNAMENT = [
    ("type", "0", "Ghost Tournament (options window): 0 = Single elimination (one loss and you are out), 1 = Double elimination (a second chance in the losers' bracket)."),
    ("simultaneous", "1", "1 = on, 0 = off. Simultaneous Battles: the Ghost Player matches of the same round are played at the same time as yours (0 = they are fought one by one, Ghost vs Ghost, for you to watch)."),
    ("ghosts", "7", "How many Ghost Players enter the tournament with you: 3-7."),
]
SAVES = [
    ("backups", "1", "1 = on, 0 = off. Enable Save Backups: each time the game reads your save files, the mod copies them into t7ghost\\save_backups (only when they changed; your profile: the last 10, your customizations: the last 2 of each). While you play, your profile is also copied the first time the game saves it after 20 minutes have passed since its last copy (save_backups\\<account>\\during_play: the last 5). The copies already made stay when this is off. The game is never allowed to write a save file before it read it."),
]
UPDATES = [
    ("check", "1", "1 = on, 0 = off. Check for updates: once per game start the mod asks GitHub whether a newer release of T7 Single Player Expansion exists (one anonymous HTTPS request; nothing about you or your game is sent) and shows the answer at the top of the F1 panel. 0 = no request is made and the line is hidden."),
]
T7PLUS = [
    ("full_main_menu", "1", "1 = on (default), 0 = off. Only used when T7 Plus runs next to this mod (F1 > Debug Settings shows the row then): its Clean Main Menu removes the main menu's Offline entry, the home of this mod's modes. 1 = the mod answers T7 Plus that Clean Main Menu is off (T7 Plus's settings file is not changed); 0 = T7 Plus's own setting counts. From the next game start."),
]
RECORDERS = [
    ("mode", "0", "Data Recorders (F1 > Data Volunteering): 0 = off (default), 1 = LIVE Match Data Recorder, 2 = Replay Data Recorder. See README_Data_Recorders.txt."),
]
SCAN_NOTE = "; dev tool region: data = exe .data section, state = newest fight-state block"


# Sections the mod writes by itself while it runs: their keys are FILE NAMES (stage mods, add-ons), which may hold
# characters configparser would trip over, so --from copies their lines as text.
#   [custom_stages]  how each stage mod is used (Custom Stage Framework)
#   [addons]         which add-ons are ticked           [addons_off]  add-ons the mod switched off after a crash
#   [addons_warmups] the two checkboxes of each add-on warmup animation (0 = off, 1 = in the pool, 2 = this one only)
KEEP_SECTIONS = ("custom_stages", "addons", "addons_off", "addons_warmups")


def keep_sections(path):
    with open(path, "rb") as f:
        raw = f.read()
    text = raw.decode("utf-16") if raw[:2] in (b"\xff\xfe", b"\xfe\xff") else raw.decode("utf-8-sig", errors="replace")
    found = {}
    cur = None
    for line in text.splitlines():
        s = line.strip()
        if s.startswith("[") and s.endswith("]"):
            name = s[1:-1].strip().lower()
            cur = found.setdefault(name, []) if name in KEEP_SECTIONS else None
        elif cur is not None and s:
            cur.append(line.rstrip())
    out = []
    for name in KEEP_SECTIONS:
        if found.get(name):
            out += ["", f"[{name}]"] + found[name] + [""]
    return out


def main():
    out = sys.argv[1]
    vals, profiles, region = {k: d for k, d, _ in AI}, [], "data"
    ui_vals = {k: d for k, d, _ in UI}
    gb_vals = {k: d for k, d, _ in GB}
    mod_vals = {k: d for k, d, _ in MODS}
    jb_vals = {k: d for k, d, _ in JUKEBOX}
    rec_vals = {k: d for k, d, _ in RECORDERS}
    exp_vals = {k: d for k, d, _ in EXPANSION}
    tour_vals = {k: d for k, d, _ in TOURNAMENT}
    sav_vals = {k: d for k, d, _ in SAVES}
    upd_vals = {k: d for k, d, _ in UPDATES}
    t7p_vals = {k: d for k, d, _ in T7PLUS}
    kept = []  # sections the MOD writes itself, carried over as they are (v2.0)
    if "--from" in sys.argv:
        kept = keep_sections(sys.argv[sys.argv.index("--from") + 1])
        cp = configparser.ConfigParser(inline_comment_prefixes=(";",), strict=False)
        cp.optionxform = str
        cp.read(sys.argv[sys.argv.index("--from") + 1], encoding="utf-8-sig")  # tolerate a BOM
        if cp.has_section("ai"):
            ai = cp["ai"]
            if "enabled" in ai and "mod_enabled" not in ai:  # pre-0.5 name
                vals["mod_enabled"] = ai["enabled"]
            for k in vals:
                if k in ai:
                    vals[k] = ai[k]
        if cp.has_section("ui"):
            for k, _, _ in UI:
                if k in cp["ui"]:
                    ui_vals[k] = cp["ui"][k]
        if cp.has_section("ghost_battle"):
            for k, _, _ in GB:
                if k in cp["ghost_battle"]:
                    gb_vals[k] = cp["ghost_battle"][k]
            gbs = cp["ghost_battle"]
            for old, new in (("special_ghost", "special_heist"), ("special_type4", "special_double_damage"),
                             ("special_type6", "special_aerial_juggle")):  # first names of 2026-10-25
                if old in gbs and new not in gbs:
                    gb_vals[new] = gbs[old]
            if "special_fights" in gbs:  # pre-1.1a: one key for every special fight
                for k in ("special_boss", "special_turbo", "special_heist", "special_double_damage", "special_aerial_juggle"):
                    if k not in gbs and not any(o in gbs for o in ("special_ghost", "special_type4", "special_type6")):
                        gb_vals[k] = "1" if gbs["special_fights"].strip() == "1" else "0"
            if "default_costumes" in gbs and "costumes" not in gbs:  # pre-0.9: on = 1P costumes only
                gb_vals["costumes"] = "1" if gbs["default_costumes"].strip() == "1" else "0"
        if cp.has_section("modifiers"):
            for k, _, _ in MODS:
                if k in cp["modifiers"]:
                    mod_vals[k] = cp["modifiers"][k]
            if "warmup_hide_markers" in cp["modifiers"] and "hide_markers" not in cp["modifiers"]:  # old name (until 2026-11-16)
                mod_vals["hide_markers"] = cp["modifiers"]["warmup_hide_markers"]
        for sec, table, got in (("jukebox", JUKEBOX, jb_vals), ("harvesters", RECORDERS, rec_vals), ("expansion", EXPANSION, exp_vals),
                               ("ghost_tournament", TOURNAMENT, tour_vals), ("saves", SAVES, sav_vals), ("updates", UPDATES, upd_vals),
                               ("t7plus", T7PLUS, t7p_vals)):
            if cp.has_section(sec):
                for k, _, _ in table:
                    if k in cp[sec]:
                        got[k] = cp[sec][k]
        if cp.has_section("profiles"):
            profiles = [f"{k}={v}" for k, v in cp["profiles"].items()]
        if cp.has_section("scan"):
            region = cp["scan"].get("region", region)
    lines = [f";T7 SINGLE PLAYER EXPANSION - VERSION {VERSION}",
             f";CHECK FOR UPDATES: the GitHub page {DOWNLOAD} or tekkenmods.com",
             "", "[expansion]"]
    for k, _, note in EXPANSION:
        lines += [f"{k}={exp_vals[k]}", f"; {note}", "", ""]
    lines += ["", "[ai]"]
    for k, _, note in AI:
        lines += [f"{k}={vals[k]}", f"; {note}", "", ""]
    lines += ["", "[ui]"]
    for k, _, note in UI:
        lines += [f"{k}={ui_vals[k]}", f"; {note}", "", ""]
    lines += ["", "[ghost_battle]"]
    for k, _, note in GB:
        lines += [f"{k}={gb_vals[k]}", f"; {note}", "", ""]
    lines += ["", "[modifiers]"]
    for k, _, note in MODS:
        lines += [f"{k}={mod_vals[k]}", f"; {note}", "", ""]
    lines += ["", "[ghost_tournament]"]
    for k, _, note in TOURNAMENT:
        lines += [f"{k}={tour_vals[k]}", f"; {note}", "", ""]
    lines += ["", "[jukebox]"]
    for k, _, note in JUKEBOX:
        lines += [f"{k}={jb_vals[k]}", f"; {note}", "", ""]
    lines += ["", "[harvesters]"]
    for k, _, note in RECORDERS:
        lines += [f"{k}={rec_vals[k]}", f"; {note}", "", ""]
    for sec, table, got in (("saves", SAVES, sav_vals), ("updates", UPDATES, upd_vals), ("t7plus", T7PLUS, t7p_vals)):
        lines += ["", f"[{sec}]"]
        for k, _, note in table:
            lines += [f"{k}={got[k]}", f"; {note}", "", ""]
    lines += ["", "[profiles]", PROFILES_NOTE] + profiles + ["", "", "", "[scan]", SCAN_NOTE, f"region={region}", ""]
    lines += kept
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
