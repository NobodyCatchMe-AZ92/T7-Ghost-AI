# Custom intro and win-pose scenes, ki charge, skins online

What this covers: how Tekken 7 plays a fighter's intro and win-pose scene (which moves, properties, cameras, voice and
subtitle data are involved), and how a DLL mod can play a scene of its own on a custom skin instead: body, face,
fingers, camera, voice, subtitles and a clean end. Also: an own idle stance, the Customization preview, another
character's ki charge and Rage Art on a skin, where a moveset's animations are stored, what a skin means online, and
the facts found on the way about weapons, missiles, effects and the game skeleton when a moveset runs on another
character's pawn.

The skins used as examples are named by code (BRU on Josie, CHS on Eddy, MIC on Julia, RAV on Master Raven, MIH on
Xiaoyu). Their animations, cameras and voice lines are "converted source animations": data converted from
an older game.

## Contents

- [1. How the game plays an intro or win pose](#1-how-the-game-plays-an-intro-or-win-pose)
- [2. Recipe: a scene of the mod's own](#2-recipe-a-scene-of-the-mods-own)
- [3. Scene camera details](#3-scene-camera-details)
- [4. Voice, subtitles and mouth](#4-voice-subtitles-and-mouth)
- [5. An idle stance of the skin's own](#5-an-idle-stance-of-the-skins-own)
- [6. The Customization preview](#6-the-customization-preview)
- [7. The ki charge](#7-the-ki-charge)
- [8. Where a moveset's animations are](#8-where-a-movesets-animations-are)
- [9. Another character's Rage Art on a skin](#9-another-characters-rage-art-on-a-skin)
- [10. A skin online](#10-a-skin-online)
- [11. A moveset on another character's pawn: weapons, missiles, effects, skeleton](#11-a-moveset-on-another-characters-pawn-weapons-missiles-effects-skeleton)

## 1. How the game plays an intro or win pose

A scene is an ordinary move of the fighter's moveset. Its move row (0xB0 bytes) names the body animation, and its
first-frame properties start everything else.

**Who starts it.** The fighter goes through the alias 0x8000 move (alias table = moveset `+0x98`, u16 each). That
move's cancels pick the pose:

| Cancel conditions | Picks |
|---|---|
| requirement 588 = N and 569 = 0 | intro N of the base character |
| requirement 588 = N and 564 = 8 | win pose N |
| 564 = 34 and 560 = entry (Customization preview only, placed BEFORE the 588 ones) | see section 6 |

**When.** Battle phase 0 = P1's intro, phase 1 = P2's intro, phase 8 = the win pose.

**Move row fields used here** (rows are 0xB0 bytes; a cancel's fields are listed too):

| Field | What |
|---|---|
| move `+0x10` | body animation pointer (type 0x64 or 0xC8 animation) |
| move `+0x68` | animation length in frames |
| move `+0x78..+0x90` | voice / property lists |
| cancel `+0x24` | u16 target move |
| cancel `+0x26` | option word, computed at load (section 9) |

**Fighter fields used here:**

| Field | What |
|---|---|
| `+0x20` | face player; the playing face clip is at `+0x20` -> `+0x20` |
| `+0xD8` | character number |
| `+0xE0` / `+0xE8`, `+0x1B8` | base position x / z, facing = the scene's origin |
| `+0x1D4` | move frame counter |
| `+0x218` | current move pointer |
| `+0xDA0` | next move pointer |
| `+0xC40` bit 1 | scene-done bit (the intro part moves on when it is set) |
| `+0xCF4` | Customization preview pose entry |
| `+0x1460` / `+0x1480` | left / right hand players |
| `+0x14A0` | the moveset's own camera list (MOTA block 4) |
| `+0x14A8` | shared camera bank 2 |
| `+0x14D4` | 0 = P1 side |
| `+0x1520` | the fighter's moveset (move list `+0x210`, count `+0x218`) |

**Properties a scene move runs:**

| Property | Meaning | Notes |
|---|---|---|
| 0x8435 | start scene camera | value = 0x4000 + entry of camera bank 2; runs before 0x84C2 |
| 0x84C2 | start face clip | Josie: 0x4003 for intro mu_s00; win pose started = this clip is on the face player |
| 0x84CB | voice by move name | may come after frame 1: Josie's mu_s00 posts it at frame 2, mu_w01 at the move start (0x8001) |
| 0x829F | subtitle | value >> 16 = subtitle number (section 4) |

**Scene cameras** are entries of camera bank 2 (fighter `+0x14A8`): 0xC8 animations of 4 channels (position,
rotation, fov code, ..; the layout is an older stored one). Josie's bank has 115 entries; mu_s00 = 0x4066 = entry
102 (312 frames), mu_w01 = 0x406B = entry 107 (254 frames). Eddy's cp_w02 = 0x406C = entry 108.

**Functions:**

| Address | What |
|---|---|
| `0x73EA30` | frame decoder; takes only little-endian 0x64 / 0xC8 animations |
| `0x767E30` | the face output the decoder result goes into |
| `0x75DCC0(fighter +0x14A0, value)` | camera start; value without 0x4000 = own list, with 0x4000 = shared bank; past the end = entry 0 |
| `0x7490D0(mota)` | converts a big-endian MOTA block to little-endian in place |

**How a part ends.** An intro ends on the scene-done bit `+0xC40` bit 1; then the game starts the next intro or the
round call. The win part (phase 8) ends when the game's "camera animation ended" test answers yes.

## 2. Recipe: a scene of the mod's own

Confirmed in game for win poses and intros. The idea: let the base character's pose start (so voice, subtitle and
face clip properties run), then swap the playing move for a copy that carries the skin's animation.

1. **Detect the start.** Win pose: battle phase 8 and the base's face clip (0x84C2) is on the face player. Intro:
   the intro's scene face clip appears on the face player in battle phase 0 (P1) or 1 (P2).
2. **Copy the move** (0xB0 bytes). In the copy set `+0x10` = the skin's 0xC8 body animation and `+0x68` = its
   length. Clear the voice / property lists `+0x78..+0x90` (they have already run) - but keep any entry that fires
   after frame 1, such as an intro's 0x84CB voice (see Pitfalls).
3. **Queue it:** fighter `+0xDA0` = the copy, `+0x1D4` = 99999. On the next frame the game plays it (`+0x218` = the
   copy, `+0x1D4` = 1).
4. **Face:** each frame, sample a 90-channel 0xC8 face file of the mod's own (using the base character's channel
   list) with the game's decoder `0x73EA30` directly into the `0x767E30` output. Frame = move counter - 1.
5. **Fingers:** put the mod's own MOTA into both hand players (`+0x1460` / `+0x1480`). Frame = move counter.
6. **Camera:** replace every view the camera setter writes with the mod's own scene camera (math: see
   14-custom-fighter-camera-effects-sound-hud.md). Skip the base move's 0x8435 in a property hook, so the base
   camera never starts (section 3).
7. **End.** Win pose: make the phase-8 "camera animation ended" test answer no until the move counter reaches the
   skin's length, then yes - the part lasts exactly as long as the skin's animation. Intro: keep the scene-done bit
   `+0xC40` bit 1 clear until the last 3 frames of the skin's animation, then set it. The intro ends on its last
   frame; the base's camera and move length no longer matter. No jump was seen at the hand-over, even with an intro
   that ends 27 cm aside of the start spot.
8. **Give borrowed things back inside the scene** (hand players), or not at all (see Pitfalls).

The opponent needs nothing: it plays its own part as usual.

**Scene origin.** The origin of a scene = the fighter's base position `+0xE0` / `+0xE8` and facing `+0x1B8`,
readable from the scene's first frame. It is the round-start spot for an intro and the stage start point for a win
pose. (Check: the drawn root less the file's root x / z at that frame x the motion scale gives the same value.)

**Motion scale.** A converted animation must be scaled to the base character: scale = the base's hip height / the
source skeleton's hip height. The converted source skeletons rest the hips at 1150.0 mm; Eddy's hips are at
115.45 cm, Josie's measured drawn / file ratio is 0.970 (111.5 / 115.0). A skeleton scale of the skin's own (BRU:
1.02) comes on top.

### Pitfalls

- **The move counter reads 99999 until the game takes the move.** Code that compares `+0x1D4` with the animation
  length ends the part on the first frame. Check first that `+0x218` is the copy.
- **The drawn root on the swap frame still shows the base's pose.** A camera anchored there twists for one frame.
  Use the fighter's base position / facing as the origin instead.
- **A swap on frame 1 that drops the whole property list loses an intro's voice** when 0x84CB is posted at frame 2
  (Josie's mu_s00). Keep that entry in the copy's list.
- **Chained modes go from the win part straight into the next fight.** In Arcade (and other chains) there is no
  per-frame input call for the fighter between the win part and the next fight; code that waits to see phase 8 end
  first runs at the NEXT fight's phase 3. Giving back the previous match's hand MOTA pointers there crashed the next
  warmup's finger blend (freed memory).
- **Season 3+ stages put the floor high in world height.** The drawn root's y was 7813 on Island Paradise and 30863
  on Cave of Enlightenment (813 elsewhere, same frame); the game's own views follow it (eye y 8769 / 31814). Their
  start points are also off the origin and turned (base `+0xE0` = -16000 / 16000; facing -60 / -15 degrees). x, z
  and facing come right through the drawn root; the height does not. A scene camera of the mod's own must add
  floor = drawn root y - the file's root height (movement + root channel y) x the motion scale. Without it the
  camera is under the stage there.

## 3. Scene camera details

- **A mod camera cannot hide the base scene camera's shot changes.** With every view the setter writes replaced
  (including the smoothed battle camera `0x34DE6F0`), each cut of the base camera still reached the screen for one
  frame as a twist (Josie's intro cuts at frames 110 / 250, seen in the views at `0x34DCA50` / `0x34DCA90`). Holding
  the camera object's time (`[[0x34DC4F0] + 0x238] + 0x168`, field `+0x154`) changed nothing; that player holds no
  pointer to the camera data.
- **Fix: skip property 0x8435 for the skin's scene** in a property hook. The game's plain fallback camera has no
  cuts, and the mod's camera replaces it. Confirmed in game for intros and win poses. Win poses cut too: Eddy's
  cp_w02 cuts, his cp_w00 does not.
- **Moving a game shot for a shorter skin** (confirmed in game, another character's Rage Art start-up shot): shift
  every view the setter writes (eye and look-at) by a fixed height, but never the smoothed battle camera
  `0x34DE6F0`. Weight the shift by the view's distance from that battle camera (eye + look-at, over 2 m, capped at
  1): full on the close-up, nothing once the shot is back at the fight view. Hold it after the start-up rows until
  the shot is back, so a whiff gives no jump. Example: -220 mm (one head). The same straight move works as a lift
  for an intro shot.

## 4. Voice, subtitles and mouth

- **A skin's pose subtitle needs a base pose WITH a subtitle entry.** A hook can only swap the text of a line the
  game adds from the base's `<CODE>_sub.bin`. Eddy's entries (all languages; frames from-to): cp_s03 20-180, cp_s01
  94-180, cp_w02 100-200, cp_s00 160-240. None for cp_s02, cp_w00, cp_w01. Pick the skin's pose slots among the
  ones that have a line.
- **Subtitle timing:** a pose line starts with the pose move; subtitle frames = the line's time in seconds x 60.
- **Voice level:** the voice bank levels a line against the base line of ITS slot. Moving a line to another slot
  changes its loudness unless the dB offset is corrected.
- **Rage Art subtitle numbers** = property 0x829F's value >> 16: Josie 0x5A-0x5C (90-92), Master Raven 0x5D-0x60
  (93-96), Eddy 0x73 / 0x74 (115 / 116, at `Cp_RageArts01` frame 35 and `Cp_RageArts_n` frame 210, the same frames
  as his only spoken slots `edd_org01` / `edd_org02`).
- **Eddy's Rage Art face clips are in his SECOND face table:** 0x84C2 = 0x4000 (`Cp_RageArts01`, start-up) and
  0x4001 (`Cp_RageArts_n`, after the hit). A skin's mouth there can use shapes from his first table (the loose
  file's). His voice cues there: start-up group 2 no. 8 (`edd_org01`) at frame 35; finish no. 1 / 0 / 2 / 5 / 4 at
  57 / 90 / 122 / 152 / 185, no. 9 (`edd_org02`) at 210, no. 7 (`atck_l_01`) at 348. Group 2 = his slots in id
  order: atck_s 0-2, atck_m 3-6, atck_l 7, org 8-9.
- **Mouth for a new line:** a converted scene's face matches its own audio from frame 0 (jaw opening against
  loudness, r 0.85). A new line in the same timing can therefore drive a new mouth from frame 0; only the mouth
  joints 22, 26, 30-38 need to change.

## 5. An idle stance of the skin's own

Confirmed in game.

1. Find the base's stance: alias 0x8001. Josie: move 1425 `Ba_sKAM00_`, animation `muss_kamae`, 50 frames, ending
   into itself (the loop).
2. In the fighter's own moveset (`+0x1520`; move list `+0x210`, count `+0x218`, rows 0xB0) point that row's
   animation `+0x10` (moveset byte order) at the skin's idle and set `+0x68` to its length (example: 500).
3. Done: the game loops it and keeps every cancel. The change shows from the next loop.

Each fighter has its own moveset copy in writable memory, and a new match loads a new one, so nothing has to be
undone.

**Other moves play the stance animation too.** Josie's back walk = move 1432 `Le_sWALKB` (a 22-frame step), then
1433 `sWALK_00BMv`, which plays a stance hop (`musj_kamae`, 102 frames) while the game slides her back. A run
stopped with back ends the same way (46 / 47 -> 1432 -> 1433 -> stance). Give that row the idle too (keep its
length), or the base's stance flashes. Logging the moves a fighter plays finds such rows at once.

Tekken 7 adds its own head turn towards the opponent on top of the stance, so use an idle without a baked-in head
turn.

## 6. The Customization preview

Read live in that screen; confirmed in game.

- Game mode is 4 for every phase. Both fighter slots hold the shown character with its normal moveset.
- **Idle:** the fighter plays one looping move. Josie = move 552 `Mut_CST`, animation `muyt_item(DVD)`, transition
  552 = itself. Each base has its own; find it by sampling fighter `+0x218` while the screen is open.
- The preview object `[0x34D5C18]` carries the worn item records at `+0x1A0 + slot * 8`. The HIGHLIGHTED item is
  worn there too, so "item on the preview" = highlighted or selected.
- **Own idle there:** while the skin's Full Body record is worn, point that row's animation (`+0x10`) and length
  (`+0x68`) at the skin's idle, put the fingers on the hand players, and restart the move on each switch (counter
  99999 + next move) so the game blends. Put it back when the item comes off.

**Intro / win pose buttons in the preview.** The preview starts a pose through the alias 0x8000 move as a fight
does, but by its own cancels, which come BEFORE the fight's 588 ones:

| Requirement | Meaning |
|---|---|
| 564 = 34 | the Customization phase |
| 560 = entry (fighter `+0xCF4`) | 0 / 1 = Intro 1 / 2, 2 / 3 = Win Pose 1 / 2 |
| 806 = 0 with 560 = 0 / 1 | a short two-entry list in front: an intro / a win pose (Master Raven has only the intro) |

Each base's four entries (from `<code>mot.bin`):

| Base | Intro 1 | Intro 2 | Win Pose 1 | Win Pose 2 |
|---|---|---|---|---|
| Julia | s00 | s01 | w00 | w01 |
| Xiaoyu | s00 | s01 | w02 | w02 |
| Master Raven | s00 | s02 | w00 | w02 |
| Josie | s00 | s02 | w01 | w02 |
| Eddy | s01 | s02 | w01 | w02 |

- **Own pose there:** point those cancels' target move (`+0x24`, u16) at the base move that the skin's scene
  replaces in a fight (the intros / win poses of the 588 cancels, read from the same list in memory).
- The battle phase global reads 34 for intro and win pose alike, so recognise a scene by the fighter playing the
  base move it replaces, not by phase.
- The move's own properties run as in a fight (0x84C2, 0x84CB, 0x8435), and camera setter and face hooks see them.
  Scene code written for fights works once its "is the skin worn" test also answers in the preview.

## 7. The ki charge

Static, then confirmed in game.

- 1+2+3+4 is reached by group cancels (button 0x4000000F) into a per-character row:

| Character | Row | Animation |
|---|---|---|
| Josie | `Ba_SUPER_0` (row 2087) | her own `musj_charge`, 0x4220 |
| Paul | `Pl_SUPER_0` (row 2133) | `K_charge01`, common 0x80B8 |

- `Mo_SUPER_0` (`yomk_it_kiai`, common 0x82BD, in every moveset) is NOT what the input plays.
- Both rows cancel to the stance at frame 55. They differ only in animation, spark frames (property 0x802e: Josie
  1 / 10 / 20 / 30 / 40, Paul 1 / 14 / 27 / 40), voice timing and ids.
- **Giving a skin Paul's ki charge:** `K_charge01` is in every moveset (on `Co_Change_Kam`, Josie's row 42). Point
  the ki charge row's animation (`+0x10`) and length (`+0x68`) at row 42's.

## 8. Where a moveset's animations are

Static only, checked for all 56 movesets. Nothing here needs the paks: the pak files are all encrypted (entry flag
1 on all entries of the five paks, pak version 3; the index itself is not) and were never read.

**A character's motion data = three loose files.** The loader `0x2C90C0` formats:

| File | Content |
|---|---|
| `Binary/mothead/bin/<code>mot.bin` | the moveset itself, plus embedded MOTA blocks |
| `Binary/mothead/mask/<code>rotsm.arc` | u32 count 6, then 6 x (offset, size) of MOTA blocks |
| `Binary/mothead/mask/common.arc` | one MOTA of 1711 shared animations |

`mot.bin` layout: `+0` u16 must be 0; `+2` = relocated flag; `+0x150` = the 19 tables (offset, count) relative to
`+0x2E8`; `+0x280..+0x2D8` = six PAIRS of MOTA pointers (even = embedded in mot.bin, odd = arc blocks 0..5);
`+0x2E0` = the arc header.

**MOTA block:** big-endian on disk (`+0x11` = 0), header size u32 at `+8`, count at `+0xC`, then offsets from the
block start. In the loaded moveset the six blocks sit at moveset `+0x280..`, `+0x10` apart:

| Block | Content | Goes to |
|---|---|---|
| 0 | the character's own body animations (Fahkumram 335: 309 type 0x64 + 26 type 0xC8; Josie 118) | moves |
| 1 | hands (19 bones) | hand players, fighter `+0x1460` / `+0x1480` |
| 2 | face (90 bones) | face player, fighter `[+0x20]` |
| 3 | - | fighter `[+0x28]` / `[+0x30]` |
| 4 | cameras (Fahkumram 13, 0xC8 with 5 or 4 channels; Josie none) | fighter `+0x14A0` |

**A move's animation field in the file:** bit 0x4000 -> arc block 0 (own animations); bit 0x8000 -> `common.arc`
(the names with "(DVD)": Fahkumram 1754 of 2089 moves, Josie 2077 of 2195); neither -> the embedded list. The
length field is 0 in the file and set at load. Every index fits (common ones <= 1701 of 1711).

**Functions:**

| Address | What |
|---|---|
| `0x2C90C0` | loader of the files (also reads the skeleton files, section 11) |
| `0x714F40(mot, arc, common)` | finisher: relocates in place, resolves each move's animation, then per-table work; no global state. Callers `0x2C8D93` / `0x2C8E1F` per player in `0x2C8CE8`, and `0x74ABA0` |
| `0x713DE0` | moveset loader (moves handled at `0x715070`; lists of -1 become null) |
| `0x7490D0(mota)` | big-endian -> little-endian in place, once: magic check, header, `0x73F2B0` per animation, sets `+0x11` |
| `0x7491D0` | MOTA entry lookup (converts first) |
| `0x73E9C0` | animation length |
| `0x74AC40` | ApplyNewMoveset: puts the blocks on the fighter (wrapper `0x74ABE0`) |
| `0x3438470` | table: character id -> file code ("PAU" ...) |

Ids with no moveset file / not playable: 27 BS7 (Devil Kazumi), 38 ZAK, 39 YKZ, 40 JA4, 41 YHE, 42 DEK.

**Cancel option word `+0x26`.** It is 0 in the file and computed at load. A cancel left at 0 never fires (a
start-up then plays to its end). Rule (cancel loop `0x715250`):

| Bit | Set when |
|---|---|
| 1 | no command |
| 2 | a requirement in [0x32C, 0x8000) (`0x6FD3B0`) |
| 4 | the same from 0x349 (`0x6FD3E0`) |
| 8 | has 0x84CE (`0x6FD7E0`) |
| 0x10 | none of 0x22E, 0x22F, 0x27A, 0x32B, 0x27C (`0x6FD6A0`); tested only for a command or a list with 0x83 / 0x84 / 0x85 |
| 0x40 | extradata & 0x3C00 != 0x2800 |
| 0x80 | extradata & 0x3F == 0x16 |
| 0x100 | an alias, except 0x801E-0x8027 (0x8024 does count) |

Recomputed from Josie's file this gives all 10267 of her cancels their loaded values. Apart from that word and the
pointers, the moveset in memory equals the file.

## 9. Another character's Rage Art on a skin

Confirmed in game (a skin on Josie playing Fahkumram's Rage Art: start-up, freeze, hit, the victim's part, clean
end; plain Josie unchanged). Everything comes from the loose moveset file.

**Moves and animations.** Fahkumram's Rage Art is rows 1996-2003 `Nc_RageArts00 / 01 / 02 / _nRv / _nRv2 / _nRv3 /
_n / _y` (the same eight as Josie's 2101-2108 `Ba_RageArts*`). Animations: block 0 entries 0x136-0x13B (one shared
start-up `ncyt_ra_pre`), 0x13C `ncyt_ra_finish_fix_f`, 0x13D `.._y` (the victim). Josie's own Rage Art animations
are "(DVD)" ones.

1. Read the donor's `mot.bin`; convert the needed MOTA blocks with the game's `0x7490D0`.
2. Copy the Rage Art rows over the base's rows of the same name. Move numbers in reactions and cancels index the
   ATTACKER's moveset, so map the shared moves by name.
3. Compute each copied cancel's option word `+0x26` (section 8), or the cancels never fire.
4. Supply the cameras, sounds and hand poses below.

**Cameras.**

| Property | What |
|---|---|
| 0x8439 (P1 side, fighter `+0x14D4` == 0) / 0x843A (P2) | start-up camera -> `0x75DCC0(fighter +0x14A0, value)`. Fahkumram: 0 / 1 = block 4 entries 0 / 1 (193 frames) |
| 0x843D (value v) | finish camera: NOT a camera property. `0x722330` = weighted random pick from the moveset's throw-camera table; result at fighter `+0x36C` |

Throw-camera table: moveset `+0x270`, rows 0x10 (side, list); lists at `+0x260`, rows of 12 bytes (weight u32, kind
u16, P1 camera u16, P2 camera u16). Fahkumram's entry 0x19 = kind 0x15, cameras 2 / 3; Josie's = 0x4062 / 0x4063,
used only by her Rage Art's finish. Josie's block 4 is empty. So while the donor's Rage Art is in: put the donor's
converted block 4 at `+0x14A0` and the donor's entries into that throw-camera list.

**Sounds.** Voice cues 0x84C4 / 0x84C5 = group << 24 | number.

| Group | What |
|---|---|
| 2 | the attacker's own voice (Josie's 16 slots: atk_s01-04, atk_m01-05, atk_l01-02, org01-05) |
| 3, 9 | the victim's voice |
| banks 1, 6, 7, 0xF | shared by all characters: the donor's own ids (0x7000034 / 35, 0xF000207 / 209 / 20A) play with Josie loaded |

Fahkumram's grunts 0 / 5 / 6 land in Josie's atk slots (so a skin's voice map voices them). His spoken lines (0x10 /
0x11) each come with a subtitle 0x829F at the same frame.

**Hands.**

| Property | What |
|---|---|
| 0x8429 / 0x842A | `0x740A70`: hand player `+0x1460` / `+0x1480` plays entry 0 of its own list (a pose sheet: frame = value >> 8, blend = value & 0xFF) |
| 0x842C | both hands back to the default poses (a table by character id, via `0x7590A0`) |
| 0x842E / 0x842F | a hand animation by number (numbered as cameras) |

For a shorter skin in the donor's close-up shot, see section 3.

## 10. A skin online

Static only; not yet confirmed in an online match.

- **The player's own side online** = battle settings `+4` (the object at `[0x34CE030] + 0x460`, see
  03-modes-and-fight-setup.md). The packet builder `0x36ACB0` sends it as `nPlayerSide`, with that side's character
  as `nFighterID`. This is more trustworthy than `[[0x34D55A0] + 0] + 8 + 0x78`, which was wrong in 15 % of a batch
  of recorded matches. Other candidate: player info id 1 `+0x68`.
- **What the other player gets:** the outfit the game holds. If the mod puts the skin only into a copy handed to
  the costume loader `0x40F510`, the game's own record stays the base character's outfit, and that is what is sent.
- **What must stay the same on both PCs:** the moves - and with them the choice of intro and win pose, because
  their lengths differ (Julia: intros 240 / 260 / 385 ticks, win poses 268 / 400 / 410). A scene of the skin's own
  must not change which pose is picked or how long the part lasts for the simulation.
- A skin pak that holds only new asset names (none that exist in the game's paks) changes nothing for anyone else
  while mounted.
- **Closing the window during a fight** can log a fault at `0x2B83CE` (read of address 0x1769): `0x2AFF50` asks the
  profile for unlock 0x24E after the game has dropped it. Only the game's own code is in the chain, after WM_CLOSE;
  harmless, like the one at `0x7CD8AD`.

## 11. A moveset on another character's pawn: weapons, missiles, effects, skeleton

Facts found while playing copied movesets (Kunimitsu, Noctis, Yoshimitsu, Devil Jin, Leroy, Akuma ...) on Jin's
pawn. A fight's pawn class is fixed at load. Hurt sizes come per CHARACTER id (`0x759040(id)` `+0x58` / `+0x60`), so
a fighter that keeps a base id keeps that character's hurt areas whatever moveset it plays.

### Effects (particle systems)

- Every character has `Effect/TK75/Character/<code>/BP_<code>EffectManager` (parent
  `Effect/Character/cmn/BP_CharacterEffectManager`, native `ATekkenCharacterEffectManager`). Its default object
  lists the character's particle systems. No manager path is in the exe; the classes come from game data.
- The fighter actor holds its manager at `+0x3F0` (natives Get / SetEffectManager `0x268B80` / `0x268BE0`). A
  second object (`BP_CommonEffectManager_C`) holds `CharacterEffectManagers` (TArray `+0x528`, count `+0x530` = 2),
  swapped by SwapCharacterEffectManagers `0x2581B0`. Natives ConstructEffectsMaps (-> `0x257630`) and
  FindEffectsNative (-> `0x257AD0`).
- `TekkenCharacterEffectManager.Effects` at `+0x380`: CharacterEffect {EffectID `+0`, ParticleSystem `+8`,
  Blueprint `+0x10`, BlueprintLifeSpan `+0x18`}. `BP_CharacterEffectManager_C`: EmitterPlayerNumber `+0x4A0`,
  bonePlayerNumber `+0x4A4`, TekkenBoneID `+0x4A8`, Emitters `+0x4F0`, CharacterManager `+0x500`.
- Swapping the manager (fighter `+0x3F0` and the `+0x528` list) works live (Noctis's warp effects showed).
- **Pitfall:** a manager spawned by hand has EMPTY native effect maps (`+0x3A0..` / `+0x440..`) until
  `ConstructEffectsMaps` (no parameters) runs on it; its SpawnBone then adds no emitter.
- **Devil Jin's laser is an effect, not a missile.** His Effects list: 0 `PS_EF_CHR_DVJ_nomal`, 100 `.._beam`, 2
  beamcharge, 1 chargeball, 4 chargehit. Each laser = SpawnBone(100, bone 5) + SpawnBone(2, bone 5); each impact =
  SpawnWorld(0, point). `BP_Character_DVJ` is an empty subclass; a copy on Jin's pawn gets the very same calls.

### Missiles (flying fireballs)

- Spawned by the character's OWN pawn blueprint `Character/CharacterBlueprints/BP_Character_<CODE>` (subclass of
  `BP_TekkenPlayer_Modular`): the game raises `OnMissileRequest` (interfaces BPI_UsesMissiles / BPI_MissileEvents),
  the blueprint picks a class and calls SpawnMissileRequest (native thunk `0x67F150` -> `0x29C630`) on its
  `BP_MissileManagerComponent`. Only Akuma (MRX), Eliza (ELZ), Noctis (MRZ) and Geese (MRY) have one.
- The game raises missile events through virtual functions of its interface object (vtable `0x27AE530`):

| Slot | Function | Arguments |
|---|---|---|
| `+0xC8` request | `0x2D86C0` | this, handle, player, effect id, game pos*, game dir* |
| `+0xD0` update | `0x2D8760` | this, handle, player, pos*, dir* |
| `+0xD8` end | `0x2D85B0` | this, handle, player, kind (1 hit, 2 guard, 3 hit wall, 4 hit floor, 5 expired, 6 clash, 7 cancel) |

  These go through event wrappers (`0x5717F0` / `0x571860` / `0x5718E0` ...) to ProcessEvent (vtable `+0x1B8`).
  Game vector -> Unreal: `0x2E53A0(out, in)` = (z, -x, y) * scale.
- The component holds `MissileInfo[] {MissileClass, EffectID, SpawnedHandles}` (classes
  `/Game/Character/Missiles/BP_ParticleMissile*`, native `ATekkenCharacterMissile`):

| Character | Effect id -> missile |
|---|---|
| Akuma | 0 Hadou, 1 FireHadou, 2 ExHadou, 3 SKHHadou, 4 FireHadouL, 5 ZKHadou, 6 FireHadouL_storymode |
| Eliza | 0 ELZ, 1 ELZsuper, 2 L_ELZ, 3 EX_ELZ |
| Noctis | 1 MRZ_01, 2 MRZ_02 |
| Geese | 1 MRY, 2 Dubble, 3 Airbullet, 4 EX01, 5 EX02, 6 SuperBullet, 7 Dubble_start |

- Missile actors answer HitMissile(bHitWall, bHitFloor) / GuardedMissile / ExpiredMissile / ClashedMissile /
  CanceledMissile.
- **On another pawn** the events still arrive; the mod must spawn the missile actors itself: StaticLoadObject
  `0x93DE20`, UGameplayStatics::BeginDeferredActorSpawnFromClass `0x14B0030(ctx, class, FTransform*, collision 1,
  owner)`, FinishSpawningActor `0x14B8310(actor, FTransform*)`. Noctis's daggers, Kunimitsu's kunai and Devil Jin's
  laser raise no missile event.
- **Projectiles in a moveset:** every character has projectiles 0 (empty) and 1-6 (the customization item moves
  `Co_IRaygun`, `Co_ISyuriken` ...); extra property `0x820B` = spawn projectile N. Leroy adds 7 + 8 (his dog): move
  `Nb_Dog00` spawns 7 at frame 99. Giving that entry an unreachable frame removes the dog and its hit.

### Named game -> blueprint events

The FName globals `0x34D7000..0x34D7758` (8 bytes each) are the events the game raises on a blueprint through
UObject::ProcessEvent (vtable `+0x1B8`). Most go to one `BP_EventDispatcher_C`, not to the pawn. They include: OnKO,
OnLoss, OnMotEvent (wrapper `0x571950`, byte kind + int), OnMotHeadEnd, the missile events, the item events
(OnItemThrow, OnItemThrowSetPosition / Hit / Guard / Cancel, OnItemSpawnAndAttach, OnItemSpawnToWorld,
OnItemRangedShoot / SetPosition / Hit / Guard / Cancel, OnItemMeleeHit / Guard, OnCheckAbilityItemEquipped,
OnHandOffAbilityItem(ByBone), OnReturnAbilityItem(ByBone)), Noctis's setMrzWeaponVisibility and OnMrzChange*Alpha,
Leroy's OnNsbDogAnimationStart / Cancel (+ SetAllyLocationAndRotation / SetAllyAnimFrame; his dog =
`BP_CharacterAlly_nsb_dog`, also driven by the missile events), Kazumi's OnTigerAnimationStart / Cancel /
PositionOffset, and OnMrXBackItemVisible. Per-pawn ones seen: setMrzWeaponVisibility (every pawn),
SetAsyncLoadMeshVariations.

"Reset position" and every round start send `OnMrXBackItemVisible(true)` (interface `BPI_MrXSpecialEvents_C`), plus
`OnReturnAbilityItem`, `OnReturnAbilityItemByBone` and `OnItemAnimationStop` (player_id int `+0`, TKAbilityItemId
byte `+4`) for items 0..27 (interface `BPI_CharacterItemEvents_C`).

### Weapon hit points and the game skeleton

- **Weapon hit points are character code.** Hit point ids from 0x24 up (0x3D-0x41, 0x44, 0x4D-0x50, 0x56-0x59,
  0x5E-0x77, 0x92-0x96 ...) do not name a bone. The resolver `0x73A730` reads them from a points table at fighter
  `+0x1580` (id 0x5E -> `+0x1E0`, 0x5F -> `+0x1F0`, 0x75 -> `+0x350` ...). The fighter update (`0x7279A6`) fills the
  table from bones plus fixed offsets, partly in branches on the character number at fighter `+0xD8` (Kunimitsu
  0x37 at `0x72863C`). About 80 compares on `+0xD8` and 80 on `+0xDC` exist in the game code.
- Kunimitsu's moveset uses ids 0x74-0x77, Noctis's 0x5E-0x69, Jin's none. On a copy, those points stay 0: the
  weapon hits never reach. Writing the copied character number to `+0xD8` changes nothing.
- **The points come from the character's own game skeleton.** Kunimitsu's branch builds her 4 kunai points from
  joints 0x5E / 0x61 / 0x5F / 0x5F through `0x770C60(motion, n)` = `[motion + 0x30 + n * 8]` (null -> point 0).
- **The game skeleton is a loose file:** `Content/Binary/mothead/nua/<code>.vbn` (+ `<code>.nhb`). Magic " NBV";
  `+0x08` bone count, `+0x0C` body count 138, `+0x10` ATH count (Jin 5, Kunimitsu 19), `+0x14` HLP 34, `+0x18` SWG;
  0x4C-byte records from `+0x1C` (name, kind int 0 body / 1 ATH / 2 HLP / 3 SWG, parent); after the records, a rest
  pose per bone (9 floats). The first records are the same for all characters; then the character's ATH bones
  (weapons, masks, wings), then HLP (so HLP numbers shift), then SWG. Jin has 177 bones.
- **Same-named weapon bones differ between characters** (`ATH_R_weapon002` hangs off `Hip` for Kunimitsu and off
  `R_Hand` for Noctis; rest offsets differ). One skeleton cannot serve several donors: one per copied character.

**How the skeleton is built.** Loader `0x2C90C0` keeps the file buffers on its object (`+0x40` mot, `+0x48` arc,
`+0x50` vbn, `+0x58` nhb, `+0x60`, `+0x68`). The motion holder (P1 `0x35037E0`, P2 `0x3509090`; its motion part =
holder `+0x820`) holds `+0xC20` vbn, `+0xC28` nhb (" BHN"), `+0xC30` swing (" BWS").

| Address | What |
|---|---|
| `0x785960(holder, vbn, nhb, swing)` | the game's own "set skeleton": resets, release, stores the files, full setup |
| `0x7688B0` (holder vtable `+0x50`) | small resets `+0x4528..+0x45D8`, `+0x810` = 2 |
| `0x76D160` (holder vtable `+0x10`) | `+0xC38` = 0, motion release `0x7844F0`, clears the joint table `+0x30..+0x3B8`, `+0x3D4` = 0, `+0x3C0..+0x3C8` = -1 |
| `0x7683C0(holder)` | FULL setup: skeleton + the 22-body-slot pose arrays `+0xC40` / `+0x1A00` + copy to `+0x2FC0` (`0x766210`) + `+0xC38` = 1 |
| `0x771240(holder)` -> `0x771630(motion, vbn)` | skeleton part only: new objects at motion `+0x3D8` / `+0x3E0` / `+0x3E8`, new bone buffer (count x 0xA0) at motion `+0x28` |
| `0x77E980(motion)` | builds the joint table motion `+0x30` (104 entries): each ATH bone NAME is matched against fixed names |
| `0x7609C0` | constructor; the only other place that clears the joint table |

**Recipe: weapon reach for a copied moveset** (confirmed in game: kunai and dagger hit, the model unchanged, other
movesets fine, switching back safe):

1. Take the fighter's OWN `.vbn` and APPEND the donor's missing ATH records and rest poses after all its bones.
   Raise the count at `+0x08`; leave the group counts; re-link parents among ATH bones by name.
2. Run the release steps (`0x76D160`'s work, without freeing what is still in use), then the full setup `0x7683C0`.
3. Run `0x77E980(motion)` once more with the in-memory header's `+0x0C` / `+0x10` pointed at the appended bones;
   put them back right after. The builder only writes entries whose name matches.

Animations bind appended bones by name / hash, not by slot, so a copied animation moves them by itself (Leroy's
cane unfolds with his `ATH_R_folding001..007` chain once the bones are appended).

**Pitfalls:**

- `0x771630` stops the game on purpose (write to address 0) if motion `+0x28` is not null.
- Running only the skeleton part (`0x771240`) leaves the old joint-table pointers: a per-frame pass (`0x775950`)
  reads 10 joint slots as pointers from motion `+0x118..+0x140` and `+0x378..+0x3A8` and crashed at `0x774C70`
  when a smaller skeleton was put back. It also leaves the pose arrays stale: the fighter floats about 1.2 m high.
  Use the full sequence above.
- Putting a whole donor skeleton on the fighter gives weapon points at far-off places and a wrong model; append
  instead.
- The named-bone indices `+0x3C0` / `+0x3C4` / `+0x3C8` are filled only when -1.

### Weapon models are EXTRA-slot costume items

- Examples: Noctis `CCI_mrz_exp_1p_bastardsword / _king / _midsword / _shield / _shortsword / _spear`
  (`setMrzWeaponVisibility(item, on)`; EMrzWeaponItemType 0 BASTARDSWORD, 1 KING, 2 MIDSWORD, 3 SHIELD, 4
  SHORTSWORD, 5 SPEAR); Kunimitsu `CCI_knm_exp_1p` (blades AND mask in one mesh); Yoshimitsu `CCI_yos_exp_1p`;
  Negan (code NSA) `CCI_nsa_exp_1p`; Master Raven `CCI_frv_exp_1p`; Devil Jin `CCI_dvj_exp_1p`; Asuka
  `CCI_asa_exp_1P`; Leroy's cane `CCI_nsb_exp_1p`. (NSC = Fahkumram, NSB = Leroy.)
- Every character uses `SKT_CH_base_Skeleton`. A live piece = a SkeletalMeshComponent (attached to
  CollisionCylinder) with its own `AB_CH_base_Skeleton_C` anim instance (component `+0x848` class, `+0x850`
  instance), taking its bones from the fighter's game bone buffer.
- Item manager = `ItemManagerComponent_C` (outer = the pawn): EquipInfo list `+0xE8`, count `+0xF0`, 0x38 a record
  {CCI `+0x00`, bIsBlueprintClass `+0x08`, slot `+0x09`, parent `+0x0A`, the piece `+0x10`, height `+0x18`}.
  ItemSlotPosition: 0 HEAD, 1 HAIR, 2 UPPER, 3 LOWER, 4 FULL_BODY, 5 GLASSES, 6 FACE, 7 HAIR_ACC, 8 UPPER_ACC, 9
  LOWER_ACC, 10 FACE_HAIR, 11 MAKE_UP, 12 FULL_HEAD, 13 EXTRA, 14 UNASSIGNED.
- Native RegisterCharacterItem (`0x29B460`) only adds a record; the blueprint makes the piece:
  `EquipExtraItem(CCI)` (one parameter), `InitSkelMeshItem`, `EquipAccessoryItem`.
- Reflection offsets in this build: UProperty offset field `+0x50`; UStruct Children `+0x38`, size `+0x40`; UField
  Next `+0x28`; UEnum names TArray `+0x40`, 16 bytes an entry.
- DLC characters' item files are encrypted on disk and were not read; the game loads them itself.
- Confirmed in game: Kunimitsu's blades and thrown kunai show on Jin through `EquipExtraItem(CCI_knm_exp_1p)` (her
  mask did not). With the copy's pieces at slot 13, Noctis's setMrzWeaponVisibility calls alone show each weapon at
  the right moments.

**Pitfalls:**

- `EquipExtraItem` REMOVES the EXTRA-slot pieces already there (Jin's hair pieces; each Noctis weapon replaced the
  one before). Park the existing EXTRA records at slot 14 during the call.
- An EXTRA piece left at slot 14 loses the item manager's handling (all blades shown, no kunai throw).
- An item piece's anim node reads its bones by SLOT. A skeleton change that drops the weapon bones under a live
  piece crashes at `0x249DC7A`. Hiding the piece and stopping its tick is not enough: "reset position" updates
  every item piece on the pawn. Never give the skeleton fewer bones than any piece on it was made for (use one
  padded bone count for every donor).
- A piece takes its bones when it is made: pieces made before the skeleton had the weapon bones float or sit
  wrong.
- A Kunimitsu piece made mid-fight keeps her hand dagger and back sheath hidden until the next "reset position" /
  round start, although the bones are posed; sending `OnMrXBackItemVisible(true)` alone does not show them.
