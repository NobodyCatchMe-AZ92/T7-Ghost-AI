# A custom non-playable fighter, part 4: crashes and traps, research methods, converted-data notes, open questions

What this covers: the "what not to do" list collected while a large converted fighter (called the machine here) was
made to work in Tekken 7 on top of a host character; the research methods that found the facts in parts 1-3; which
kinds of values had to be carried over from the source data and how they map to Tekken 7; and the questions still
open. Mechanisms are explained in 12-custom-fighter-fight-flow-and-fields.md, 13-custom-fighter-hits-bones-models.md
and 14-custom-fighter-camera-effects-sound-hud.md; this file only names them.

Contents:
- [1. Crashes, hangs and traps](#1-crashes-hangs-and-traps)
  - [1.1 Crashes and hangs](#11-crashes-and-hangs)
  - [1.2 Fight flow, phases and placement](#12-fight-flow-phases-and-placement)
  - [1.3 Moves, properties and requirements](#13-moves-properties-and-requirements)
  - [1.4 Bone buffer, rig and model](#14-bone-buffer-rig-and-model)
  - [1.5 Hits and projectiles](#15-hits-and-projectiles)
  - [1.6 Scene cameras and win pose](#16-scene-cameras-and-win-pose)
  - [1.7 HUD, lifebar and records](#17-hud-lifebar-and-records)
  - [1.8 Effects and sound](#18-effects-and-sound)
  - [1.9 Hooking and tooling slips](#19-hooking-and-tooling-slips)
- [2. Research methods](#2-research-methods)
- [3. Carrying values over from source data](#3-carrying-values-over-from-source-data)
- [4. Open questions](#4-open-questions)

## 1. Crashes, hangs and traps

Each entry: what happens - why - what to do instead.

### 1.1 Crashes and hangs

| Address | What | Notes |
|---|---|---|
| `0x881929` | caller of `TerminateProcess(self, 3)` on a crash | UE's worker-thread exception guard: the game closes with no dialog, exit code 3, when a task-graph worker faults |
| `0x241A26` | caller of the normal quit | main thread; the caller address tells a crash exit from a quit |
| `0x548780` | fn, "component-space transform of bone i" (UE FCSPose::CalculateComponentSpaceTransform) | recursive; parent index from `[ctx + 0x10] + 0x90` via `0x1370230`; done-flag byte array at `+0x18`; 0x30-byte transforms at `+0x00` |
| `0x249BF8E` | inside the function that names "a.ParallelAnimEvaluation" | reaches `0x548780` through the task graph (`0x7ACBF6` / `0x7AD358` / `0x7B107C`) |
| `0x1E7DC54` | fault address of the open loading crash | engine allocator bookkeeping, see below |
| `0x2583486` | game-thread poll loop while a movie file is opened | status read through `0x1C2A8` until 3 (2 = give up); `Sleep` `0x88CC40` between polls |
| `0x3D1D56` | `mov [0], ebx` | deliberate crash in the rank update, see 1.7 |

- **A crash looks like a normal quit from outside.** The crash-handler path ends the process silently with exit
  code 3 from `0x881929`. Hook the exit and log the caller address; look for a minidump (section 2).
- **Unreal's HideBoneByName during a fight load = a use-after-free on a worker thread.** Symptom: access violation
  (read of freed heap) on a task-graph worker 0.43 / 0.73 s after the first hide call, fault at `0x548812` or at
  `0x137023A` (called from `0x5487C8`), no mod frames on the stack; a race (5 earlier loads with the same call
  survived). Cause: hiding a bone rebuilds the required bones (bone container + pose arrays) with no regard to a
  parallel animation evaluation in flight. Safe alternative: make no engine call at all; hide a piece through the
  game's bone buffer (13-custom-fighter-hits-bones-models.md). Confirmed in game.
- **Property 0x820B (spawn a projectile row) with a row number >= the table's count crashes on purpose** (a write
  to address 0). The count is that of the moveset in fighter `+0x1528`, which is the OPPONENT's file while the
  fighter plays a reaction. Check the count of both files before every spawn. Static only.
- **A match-deciding K.O. with a changed opponent record kind crashes on purpose.** See 1.7.
- **A bone-matrix buffer pointer remembered from the pose-builder hook is the PREVIOUS fight's block** until the
  builder has run for the new fight, and that block is freed. A capture that copied 0xDC0 bytes (22 x 0xA0) from
  it at the intro's first frame crashed once a normal fight had been played first. Copy through a guarded read, or
  only after the builder has run in the new fight.
- **Two heavy probes at once crashed the game** 5-10 s into a round: a per-builder-call dump of the motion object
  (0x6000) / pose input (0x1800) / buffer, started just as a whole-process memory scan found its arrays. Exact
  fault not analysed. Run one heavy probe at a time.
- **Crash in the engine allocator while loading the first fight of a run (cause open).** One dump: access
  violation, write to address 0 at `0x1E7DC54`, on a worker thread: a loop filling a multi-level page lookup table
  (`shr 0xC` = 4 KB pages; `mov rcx, [r9+r10]` gives a null level, then `mov [rcx+rax*8], rdi`); callers
  `0x1E80DE6` / `0x1E7E724` / `0x1E80C01` ... `0xF4AEC8` ... `0x9329E5`; no mod frame. A crash there means earlier
  heap corruption or a race elsewhere: the culprit is usually not on the stack and one dump cannot name a feature.
- **Every fight behind the VS loading screen hangs forever when `TekkenGame\Content\Movies\Ui\Makuai_Start.usm` is
  missing.** The game thread polls at `0x2583486` while opening the file. No crash, no Windows event; the stage is
  never looked up (stage id still 0), so it looks like a stage or costume problem and is neither. Treasure Battle
  still loads (another loading screen). Fix: put the file back. Confirmed in game.
- **A black screen for seconds at launch** was a third-party ReShade frame-generation add-on (waiting 5 s per
  present), not the game or a mod. Rule out overlays first.

### 1.2 Fight flow, phases and placement

- **Never call the phase function `0x6E4490` with a phase it has no case for** (36): it lands in a round call and
  the match never ends. Confirmed in game.
- **Phase 0 can skip the intro and go straight to the round call.** With the player on the right (CPU = P1) the
  game came out of the end-of-match flow through battle phase 0 (8 -> 0) instead of 39. The phase-0 handler
  `0x6DF200` (called from the phase dispatcher at `0x6E25DC`) asks `0x6E4490(3)` instead of `(1)` at `0x6DF3F9`
  when the skip check `0x6E7950(fighter, other)` (Start / button bits at fighter `+0xE10`, CPU flags `+0x151C` /
  `+0x1570`) or `[fighter + 0x4A4]` / `[fighter + 0xC40]` bit 0x1 say so; otherwise `0x6E4490(1)` at `0x6DF413`.
  A mod that holds the intro by dropping only the phase-1 request misses this route and round 1 runs under its own
  screen. Also drop a phase-3 request made from phase 0 / 8 / 39 and make phase 1 later. Confirmed in game.
- **In Treasure Battle only P2's intro plays, and the game hides the other fighter during it** (byte `+0x8` and
  float `+0x120C` = 0, the same way it hides the loser in phase 8). With the player on the right the PLAYER's
  intro plays, also in ordinary fights, and a CPU on P1 is hidden. Swapping `+0x8` / `+0x120C` for the intro shows
  the P1 fighter cleanly. Confirmed in game.
- **A stance move is not a round-start marker**: flags cleared on it are cleared again at round end and in the win
  pose. Use the battle phase.
- **Fighters put more than about 5.2 m apart at round start do not stay there.** With the roots 6150 mm and
  10150 mm apart the game moved a fighter within the round call after the placement function `0x756300` in all
  three rounds (once one side by about 5.3 m onto the other, once both inwards by 1.1 / 2.1 m, once one by 1.1 m
  in and 0.65 m sideways); 5150 and 4650 held. Not a wall and not a general distance limit (ordinary play reaches
  8 m). Cause unknown (section 4).
- **Do not patch the placement constants `0x278FF30` / `0x27808B4`**: they are shared with other code. Hook
  `0x756300` and rewrite the fields it wrote. Static only.
- **The skip test `0x6EC7D0` has a side effect**: it sets byte `[battle + 0x2A2]`. A hook that overrides its
  answer must put that byte back.

### 1.3 Moves, properties and requirements

- **Extra-property entries with frame word 0x8001 never run on a move started by hand** (by writing the timer and
  `+0xDA0`): 0x8000-class entries belong to the game's own move start. Use frame 1 for a property that must run on
  such a move. Lists built the other way silently never execute.
- **A move's frame number is not a clock.** When a move's speed is changed (property 0x81D6) its frame counter
  runs at another rate than game frames (one slowed move: game frame 139 = move frame 65) and faster stretches
  skip numbers. Test "frame >= n", never "== n"; time anything that must keep real-time speed in GAME frames since
  the move started. Confirmed in game.
- **`timer % count` as a table index shows the first frame on a move's last frame**: a one-frame out-and-back
  spike (668 / 679 mm) on the last frame of every walk and turn. Clamp instead of wrapping.
- **A turn committed "one frame late" flips the body for one frame** when the turn move is left early through a
  cancel (a 230-240 deg turn animation: heading -150 -> 33.5 -> -161.7 over three frames). Leaving early is the
  common case (145 times against 28 to the end in one log): commit in the frame of the change.
- **Tick a custom moveset's own move events for its fighter only**: the opponent also plays moves from that file
  (the reactions it is put into carry events too).
- **Requirement numbers do not map 1:1 from older moveset formats.** An older "chance" requirement mapped to T7's
  543 is inverted, and an older counter-hit test mapped to 47 fires on block. A converted fighter with its own AI
  rows plays a different mix until both are redone. Confirmed in game after the fix.
- **The same property number can mean different things in the two games**: 0x81E4 is a sound in the source data
  and "Break Floor" in T7. Only the shake / dust / quake ids 0x8001-0x8004, 0x800B, 0x800F were checked as
  identical.
- **Do not read a property's case off the wrong executor table.** Table `0x71FA20` (index = id - 0x802E) covers
  only ids up to 0x8069. Reading it for higher ids gave "0x8312 / 0x836E = subtitle"; those are the default case
  `0x71857F`. The real subtitle ids are 0x8243 / 0x829F in table `0x71FCA8` (index = id - 0x8001). Follow the
  dispatch from `0x718A82` (the arg3 = 0 path) to the case address (known cases: 0x820B -> `0x71BC39`, 0x81D6 ->
  `0x71B331`), then confirm with a live log of the ids a move really runs.
- **"Property X was skipped but its effect still happened" does not mean X does two things.** The win-pose voice
  came from 0x84CB, not 0x84C2; the subtitle is a third property (0x8243), not part of voice event 0x21. A queue
  trace plus a log of every property the move runs settles each in one test.

### 1.4 Bone buffer, rig and model

- **A builder hook that writes into every build corrupts the game's move-change smoothing.** Symptom: a one-frame
  flicker at every change of move on slots whose children carry mesh (Spine1, Neck, shoulders) that no later
  rewrite of the buffer can hide. Act on the main build only (mechanism in 13-custom-fighter-hits-bones-models.md).
  The symptom is intermittent, so four wrong causes were "confirmed" first: bones shrunk to hide a piece, bones
  left on a joint's origin, a missing give-back of the hand slots, the pass in which hand pieces were written.
  Shrinking a bone (x 0.001), also metres away from its joint, is harmless.
- **A record taken at the frame's end is not what an earlier stage saw**: motion `+0x70` and the pose area are
  reused as scratch by later stages. Record at the stage in question.
- **The opponent's bone buffer can hold junk for a frame** (values like -1.4e33). One such frame in a running
  minimum broke every placement of a fight. Accept a frame only if all 22 body bones are finite, within 100 m and
  span more than 30 cm vertically; accept a learned value only when 3 sane frames in a row agree within 5 cm. The
  first records before the game's first build are all zero.
- **Rig trap: mapping game space to Unreal bone space with a pure rotation mirrors every part inside its bone.**
  Check a rig by skinning the mesh offline with Unreal's recorded poses before a game test.
- **Do not re-import a converted FBX animation to take poses from it.** On re-import the bone axes differ and the
  arm rotations are lost (same frame, FBX against decoded channels: arms 55-154 deg apart, legs 11-36 deg). Pose
  from the decoded animation channels; keep the FBX pose only as the bind reference.
- **Do not re-fit vertices through helper joints that only rotate.** Helper joints that keep their rest POSITION
  in the decoded pose pin the skin weighted to them to that spot when vertices are carried from the decoded pose
  into the bind pose (a large part of the upper arms went missing).
- **A decal layer must never be exported as an opaque material.** The tell: stripes only where the decal's texture
  has ink, unchanged by anti-aliasing, shadows or bone timing. A strict mesh-overlap scan did not find it; looking
  for a material whose texture has alpha and lies on another surface did.
- **The exe has no int3 padding run long enough for a 14-byte `jmp [rip]`** (functions sit 16 bytes apart; a
  search for 48 bytes found nothing). For a rel32 redirect allocate the stub page within reach: the first free
  64 KB slot below the image, else above it. Confirmed in game.

### 1.5 Hits and projectiles

- **Do not change a character's hurt-size table**: it is shared by both sides. Static only.
- **Do not read a projectile slot's position or speed in the frame of the spawn**: until the first update they are
  the owner's body point and 0. A tracker that tested them there dropped every shot after 1 frame.
- **A recorded path that is relative to the fighter's CURRENT frame hides a straight flight** (the fighter's own
  turning shows up as drift). Check recorded paths in world coordinates before modelling them.
- **Pushing a hit segment "away from the attacker's waist" is not "forward"** on a body whose feet splay 0.8-1.7 m
  out: the extra reach went sideways and the target was not reached. Push along the facing from fighter `+0x1B8`.
- **Narrow a hit-point remap to the moves that need it.** Remapping point ids 0x36 / 0x37 in every move that used
  them also changed attacks that pair 0x36 with a hand / thigh, and they reached less far.
- **An offline prediction of an aimed animation can be right in one axis and wrong in another.** A barrel axis
  carried through the animation in Blender predicted yaw well (5 / 9.5 / 25.6 against 8 / 15 / 21-23 deg live) but
  pitch at the start badly (43 predicted, 61 live). Log the live values before tuning a hit.

### 1.6 Scene cameras and win pose

- **Do not anchor a scene camera on fighter `+0x1610` or the facing fields**, and do not trust a test that happened
  to end near the stage origin (14-custom-fighter-camera-effects-sound-hud.md).
- **Do not fetch the win-pose camera object through the view manager outside the game's own call.** Read that way
  at the handover it gave "none" while the object the exit hook had been handed still held the ended animation;
  the ended one then passed for a new one. Keep the object the hook saw.
- **"A new camera animation has started" cannot be told by "another object, or its time went back".** The old
  animation can be emptied in place (same object, length 0). Also count a changed length as new, and never count
  the OLD animation's end after the handover.
- **An ended camera animation stays "ended".** Holding exit (2) of phase 8 only while another scene plays moves the
  cut to the moment the hold is released (2 frames after it), before the restarted pose has begun its own camera
  animation.
- **A YOU WIN banner replayed by hand late in phase 8 is taken and dropped one frame later.** Do not call
  `0x4B8C20` again; rewind the part's frame counter and let the game call it.

### 1.7 HUD, lifebar and records

| Address | What | Notes |
|---|---|---|
| `0x4C5A70` | fn, sets the lifebar name area | callers: end-of-match flow `0x3F76DA` (function from `0x3F7440`) and pause menu handler `0x3FA310` (at `0x3FAB8E`) |
| `[0x34D6660]` | HUD object | face / name picture per side at `+0xC0` / `+0xC8`; filled by `0x4C2CA0` |
| `0x4C2CA0` | lifebar set-up | the HUD's endless per-frame task, not a call that returns |
| `0x4C4A30` | loads a fight's lifebar pictures | runs AFTER `0x4C5A70` for that fight |
| `0x3D0F50` | "username or picture?" for a record | asked at `0x4C2FBA` on `0x3D66E0(side)` |
| `0x3D4610` -> `0x3D1BC0` | rank update at a match-deciding K.O. | called from the phase dispatcher at `0x6E2615`; args (?, opponent record, player record) |
| `0x439340` | the game's own boss match set-up | gives the CPU record kind 3 via `0x2C8BA0(info + 0x70, 3)` |

- **The lifebar name area is set by the menu flow, not by the fight's HUD set-up.** `0x4C5A70` gets the HUD object
  and, as rdx, the calling task's context (used at its end for `0x454E50([hud + 0x20], rdx)`): do not call it
  yourself. The call comes after the next fight is set up (it shows the new opponent's username) but BEFORE that
  fight's pictures are loaded, and the HUD object keeps the result through the fight. A mod that changes what the
  call sees must key on "that fight is set up", never on the pictures' call having run.
- **Code after the original call in a hook on `0x4C2CA0` never runs.** The function waits a frame through
  `0x5463D0` and jumps back from `0x4C38D2` to `0x4C2EF6`. The username-or-picture question is asked again
  whenever `[hud + 0x44] != [hud + 0x45]` (a refresh).
- **A record kind changed by a mod must never stay changed into a match end.** When the player's rank (read
  through `0x2AFAE0([rec])`) is 10 or more, `0x3D1BC0` switches on the opponent's record kind `[rec]` and accepts
  only 1-4; anything else reaches `0x3D1D56` = a deliberate write to address 0. Safe alternative: leave the record
  alone and answer `0x3D0F50` itself, filtered by caller range `0x4C0000-0x4C7000` and record pointer; that
  changes only what the lifebar shows. Confirmed in game (name on both sides, K.O.s fine).
- **The GFx DisplayInfo "visible" byte (`+0x30`) read 0 while the clip was on screen**, for the movie's `_root`
  and for `_root.YouWin_mc` in an ordinary fight with the banner showing. Position, scale and alpha read fine
  (x 960, y 540, scale 100, alpha 100; `_root` x 240, y 135, scale 75 at that HUD size). Do not use the byte as
  proof that a clip is hidden (qualifies 04-ui-scaleform-and-screens.md).

### 1.8 Effects and sound

- **Item effect rows fail silently in three ways**: a row on a main-part item (FULL_BODY ...) does nothing; a
  TekkenPlayer_Socket row on a character without a face mesh spawns near the world origin; a row's OffsetRotation
  is a world-space turn. In all three the request, the Blueprint event and even the spawned component look right
  in a log. Check the spawned component's world transform.
- **Ground effects fired at a fighter's floor spot are made for the fight camera**: a low, close scene camera ends
  up inside them.
- **Cutting a moveset's voice cues is not enough to silence a fighter**: the automatic voice system still speaks
  (14-custom-fighter-camera-effects-sound-hud.md). A log on the sound function `0x78A4C0` does not see those
  voices; they never pass through it.
- **Sound category 10 is not "ankle sounds"**: it posts the per-character event 0x1E with the cue ignored. Static
  only.

### 1.9 Hooking and tooling slips

- **A lone backslash in a C++ wide string path** (`L"probe\b..."` = a backspace character) silently writes no
  file. Use `\\` or `/`.
- **A/B variants per stretch are unreliable for an intermittent symptom.** "It is gone with X off" was luck twice.
  Scan a whole fight against a clean recording first to learn when the symptom really occurs.
- **The published Blender-side re-creation of T7's posing (TKMovesets tools) is not the game.** Decide from a
  capture of the game's own pose.
- **A capture's own tags can lie**: one recording tagged every candidate array alike. Identify arrays by content.

## 2. Research methods

No private tool is needed to repeat these; each line says what was compared against what.

**Fighter state and fields**

- Snapshot diff: dump the fighter (0x2000 bytes) and the object at its `+0x1400` (0x1000) for both sides in two
  states (fight / scene frames 10 and 60); keep what changed and stayed changed on one side only. Found the
  loser-hide fields.
- Read-only recorder from outside the process (ReadProcessMemory only): both fighter blocks (2 x 0x3670), both
  motion objects and both bone buffers (2 x 60 x 0xA0) while fights are played normally; a track of position / yaw
  / distance / move / timer on change plus block snapshots every 0.25 s in a phase's first 4 s, every 2 s after.
- Finding a position field by a known derived value: the game's distance `+0x74C` compared with the distance
  between every float triple of the two recorded blocks gave the base position `+0xE0`.
- Axis cross-check for an angle field: log the field next to a direction computed from two body records (waist
  minus mid-ankles); a small median difference proves the field's axes.
- Placement trace: for 240 frames after each `0x756300` call, one line for every frame in which either root's base
  (`+0xE0` / `+0xE8`) or position (`+0xF4` / `+0xFC`) moved more than 2 mm.

**Cameras and HUD**

- Which view is on screen: log every destination the view setter `0x6E2030` writes (once per slot) during the
  scene, then override them all.
- Fitting a camera space: log the rendered view next to both fighters' `+0x1610` / `+0x1618` and yaw every 15
  frames of a match; the battle look-at between the fighters gives the space and units.
- Finding a HUD clip: trace the movie calls only for the seconds in question.
- Tracing queued movie commands: hooks on `0x453D70` (queued gotoAndPlay), `0x458DA0` (queued visible) and the
  label form through `0x453C70`, logging every command on one movie with its callers, plus the caller chain of a
  posted voice. Always record the same trace in an ORDINARY fight as the reference.
- Logging the event queue `0x782640` with return addresses found a voice source after two wrong fixes.

**Bones and poses**

- Per-frame pose capture: all 22 body slots of one side from the builder hook plus battle phase / move / move
  frame into one file. Offline it answers "what did the game output" for any move and gives baselines (step size
  relative to Hip at changes of move, median / p90, game's own values: Spine2 2.2 / 39, Head 22 / 269, R_Arm 30 /
  2019 mm).
- Finding Unreal's live bone poses without engine symbols: scan the process's private memory (16 MB chunks) for
  arrays of 209 x 48-byte transforms whose translations match the mesh's reference pose (key bone `L_Index1`), or
  for a bone-distance signature; keep only arrays that changed after half a second; dump them every 6th frame next
  to the game's own matrices. Found 12 live arrays (bone-space and component-space). Costs one hitch of a few
  seconds; one run found none.
- Marker test for "does the engine take what I write": turn one buffer slot by a known angle on a bone the mesh
  has no vertices on, capture Unreal's array and measure that bone. Answers rotation, timing and write order in
  one fight.
- Which half does the renderer read: a switch "write both / world only / local only" on the rewritten slots; the
  same idea for timing with a switch for WHERE the write happens (builder / frame start / fighter update).
- Write-mode lab with a self-check log (all passes / same value / late pass only, plus "did anything rewrite the
  slot before the next build") separates "our timing" from "not our timing" in one test.
- Hardware read / write watch windows on a bone slot: arm a data breakpoint on one slot's local / world part for
  2.5-3 s windows (cycling through slots and motion fields), armed from a worker thread, and log every instruction
  address that touched it. Named the per-bone output loop, the hand stage, the spine routine and the ring copy.
- Bracketing a pose bug by stage: record the game's own slots per frame at each hook point and compare with a
  known clean recording by move + frame; copy the builder's INPUT pose (its 3rd argument) to prove bit-identical
  inputs in a bad and a clean frame.
- Out-and-back spike scan of a pose capture: per bone, a one-frame step out and back far above the capture's usual
  step finds table-index and commit bugs; compare the same frames in the source animation.
- Filtering live captures against the animation: keep frames where chosen joints match the animation within 3 deg;
  what is left separates animation-driven motion from game-driven motion such as a look-at.
- Simulate before a game test: skin the mesh offline with captured matrices through the same maths as the DLL and
  render it (Blender, headless; with y negated the render has the screen's handedness). Caught a mirrored rig,
  detached parts and a forgotten origin offset before any game test.

**Hits and projectiles**

- Segment-to-cylinder clearance probe: in a move's active frames log the best clearance of each `+0xE50` hit
  segment against the victim's 14 `+0xF10` hurt cylinders; <= 0 = the game's test passes. Run it inside the
  `0x6DA680` hook so it sees the data the test uses.
- Live hurt-cylinder reader (read only): both fighters' 14 cylinders next to the world position of their bone
  slots, with the scale fields and `+0x49C`.
- A slot's reuse as a lifetime clock: the log of which projectile slot each spawn got shows how long the previous
  projectile lived, even when the tracker is wrong.

**Unreal objects and effects (read only, from outside the process)**

| Address / offset | What |
|---|---|
| `0x34CDF70` | GNames: array of 16384-entry chunks; an entry's name text at `+0x10` |
| `0x3693550` | GObjects |
| UObject `+0x10` / `+0x18` / `+0x20` | class / FName / outer |
| UProperty `+0x50` | offset of the property in its object |
| UField `+0x28` | next |
| UStruct `+0x38` / `+0x30` | children / super |
| `BP_ItemEffectManager_C` `+0x3B0` | `Emitters` |

- This is enough to find an object by class / name and read any Blueprint variable by property name.
- Watching spawned effects: poll `Emitters` for new components, read each world transform and compare it with the
  socket / bone it should sit on. A monitor reads bones a few frames late, so fast moves show larger errors than
  real.
- An effect browser in a dev build (number box, Play / Prev / Next, auto run) playing common effect ids through
  `0x73F840` at a chosen place, or item effects through `0x73FB00`.
- Scanning every stock item asset (14392 `CI_*`) for a property combination answered "which items may carry
  effects" faster than reading the Blueprint.
- Finding an engine native: search the name string -> its StaticRegisterNatives table entry -> the exec thunk ->
  the real function inside it.

**Crashes and hangs**

- UE minidumps: `%LOCALAPPDATA%\TekkenGame\Saved\Logs\UE4CC-*\UE4Minidump.dmp` (one `UE4CC-Windows-<id>_0000`
  folder per crash). A small stream reader is enough: exception stream + module list + a stack scan for return
  addresses into the exe / the mod's DLL, then disassemble around the fault.
- Without symbols: identical stacks across dumps + no mod frames + a string named by a caller identify the engine
  routine; the mod's own log timestamps give the trigger.
- Reading a hung game: thread contexts + a dbghelp stack walk of the live process, read only. The strings on the
  game thread's stack named the file it was waiting for.

**Working habits**

- No Unreal editor is needed for a fighter model: scripts that write a cooked SkeletalMesh, Texture2D, material
  instances and a v3 pak are enough, checked by a byte-exact round trip of stock assets
  (08-custom-skins-models-voice-face.md).
- Change a data generator only after it reproduces the installed file byte for byte, then count the diff of the
  new output.
- Sliders first, constants after: values only the eye can judge go in as dev sliders, then get built in.
- Timed screenshots / window grabs as a data source: the game windowed at 1280 x 720, about 100 grabs/s started
  from a log line (every 1-2 grabs unique at 60 fps) settle "what is that flash" and give widths, heights and
  motion that no data file holds.
- Verify a ported AI by statistics over a logged fight (one line per move change: previous -> move, wait, health,
  distance, side, flags), not by eye.

## 3. Carrying values over from source data

The machine's moveset, model and scenes were converted from older data. Its own numbers are not reproduced here;
this section lists the KINDS of values that had to be carried over, where they go and how they were checked.

**What survives a moveset conversion and what does not**

- Animations are the data T7 plays: a raw 0xC8 animation in the converted moveset is identical to the extracted
  one (diff 0); compressed 0x64 ones need the triplet -> Euler frame conversion first. In the 37-channel
  animations channels 3-22 are the body; higher channels drive extra joints (extra limbs as rotations, sliding
  parts as position + rotation pairs).
- Move properties are blank after conversion (every row id 0). Everything the source moves did through properties
  has to be re-supplied: build a frame-keyed event table from the source's per-move events and play it from the
  mod (for the custom fighter's side only, 1.3).
- Hit conditions, reaction lists, hit levels and cancels survive (hit level 0x707 = unblockable). Hits that the
  source dealt through projectiles are NOT in the file: such moves have no hit list and no projectile property.
- Throw-camera rows point at banks that are empty after conversion. Converted scene moves had move flags `+0x98` =
  0x02000101 and no extra properties.
- Requirements need a rewrite, not a renumbering (1.3). State that source moves kept in flags (set by a property
  at a frame, tested by a requirement in cancels) must be kept by the mod and answered where the requirement is
  evaluated.

**Older-format property ids met in the source events** (blank in the converted file; T7 meaning must be checked
per id, 1.3)

| Id | What it did in the source data |
|---|---|
| 0x8001-0x8004, 0x800B, 0x800F | camera shake / dust / quake; identical in T7 |
| 0x805C | store a phase counter |
| 0x805F / 0x8062 / 0x8065 | three state flags |
| 0x80BA | move speed; 6144 = x1.5 |
| 0x80B7 | give the opponent reaction N |
| 0x8050 | damage at a reaction's start |
| 0x812E | base damage of a projectile |
| 0x8143 | model part switch |
| 0x80D5 / 0x80D6 / 0x80D7 | beam on (two values) / beam off |

**Units and mapping**

| Kind | In the source data | In Tekken 7 | Checked by |
|---|---|---|---|
| Frame timing | events keyed to MOVE frames; speed events change the rate | same move frames; speed through 0x81D6; real-time parts timed in game frames (1.3) | pose capture with move frame + game frame |
| Lengths, bone positions, ranges | millimetres | 1:1, T7 fighter space is in mm; limb lengths in T7 equal the source's | skinning each part through the DLL's chain against the source rig (max error 0.000 mm at sample frames) |
| Root height | the body's own | the game puts the HOST's root at its own height (1.03 m in this case against 1.815 m, factor 1.762); the rest is raised by the mod | captured pose fitted to the source animation (rms 27-50 mm) |
| Hurt cylinders | 14 radii, half-height = radius | per-character table, same units (do not edit a shared one, 1.5) | live cylinder reader |
| Hit points | point ids per move | same ids, but ids for limbs the host lacks (0x36 / 0x37) must be remapped to the slots that carry them, per move | clearance probe |
| Damage | stored per hit condition | same field; recordings of the source game dealt stored x 1.2 (one session x 1.0), which a port applies itself | logged damage against recorded damage |
| Projectile paths | recorded world points per frame | a table in the fighter's frame at fire start, speeds in mm per frame | world-space plot of the recording (1.5) |
| Chance / health tests | per mille (health: of the fighter's own bar) | requirement rewrite | decision statistics against the source's table |
| Scene cameras | fighter's own frame: origin the fighter, y up, z forward; rotation order Z x Y x X; looks down -Z; no mirroring; rotations in radians, with roll | placed from the fighter's drawn position each frame (see 14-custom-fighter-camera-effects-sound-hud.md) | replay of the source camera on the fitted pose |
| Camera FOV | a code: 0.95 / 1.0808 / 1.287 | measured vertical FOV 0.6920 / 0.8059 / 1.0023 rad | measurement |
| Part rig tracks | per-bone local rotation R = Rz Ry Rx, degrees | per-frame tables played on spare bones | rest bone heads fit to 1.6e-7 m (x-y-z order is 0.55 m off) |

**Notes that generalise**

- A hit that re-arms through a twin move: move A (with the hit) cancels on hit into move B (same animation, no
  hit), which cancels straight back. The move frame carries on across the switch; T7 keeps the frame too, so the
  loop works unchanged.
- A part track's frame 0 need not be the model's rest pose (one track passed the rest pose only at frame 30).
  Compare the track with the rest pose before choosing the idle frame.
- A generated pose table rebuilt at the bind frame gives 0.000 against the rig when both come from the same
  source; a nonzero value is expected, not an error, when the table comes from decoded channels and the bind from
  the FBX pose.
- Wrist motion in the source animations was pure twist about the forearm axis (|cos| 1.00). Hands that look wrong
  after a port are then a bind-pose problem: a constant twist about that axis and a slide along it fixed them.
- A recorded effect beam can follow its own effect object, not the model's limb (up to about 58 deg apart in one
  move): use the recorded path, not the bone.
- A model with many moving parts can run out of driven bones: every finger bone of the host was used as a carrier.

## 4. Open questions

**Fight flow and scenes**

- What starts the scene camera of a normal T7 intro / win pose, and what sets the scene-done bit (`+0xC40` bit
  0x1) natively there; `+0xC48` stays -1 and `0x6DF5C0` is the phase-10 path. What writes `+0xC48` / `+0xC4C`;
  what `+0xC50` is.
- Which property or code starts the win-pose camera animation that exit (2) of phase 8 watches: not 0x84C2 alone
  (it ran with 0x84C2 skipped); whether holding 0x84CB also keeps it back was not logged.
- Why the game once left phase 8 at 1500 ms with a win pose whose camera animation is 190 frames long and ran
  complete twice: not explained by the three known exits.
- Why a banner shown late in phase 8 stands at its "_Fin" frame at once (1.6): worked around, not understood.
- Which view slot the screen shows in phase 8 (about 30 are written).
- Where battle phase 36 is set, and what phase 38 is.
- What fighter `+0x13B0` (0x10000 / 0x4000) means; it swaps between winner and loser in phase 8.
- Which input triggers the phase-0 intro skip (1.2).
- What moves a fighter after `0x756300` when the roots are more than about 5.2 m apart (1.2); the placement
  function and its caller do nothing more.
- Not read: `0x74EE20(2)` at the win part's frame 5; the HUD manager's `+0x48`; the request property 0x84C2
  (= 0x4000 + N on every intro / win pose) makes on the fighter's `+0x20` object; the properties 0x8435 / 0x842E /
  0x842F / 0x8069 / 0x82A3 / 0x82A4 of a win pose's first frame; 0x8196.
- Battle block `+0x14` against `+0x18`: the phase is read at `0x34CD4E0 + 0x14`, while the round-end decision and
  the drama code write `[0x248780() + 0x18]` and `0x248780()` returns `0x34CD4E0`. How the two fields relate is
  not established.

**Moves, properties, requirements**

- Where T7 runs property entries that sit in a requirement list. The evaluator returns true for them; one
  observation says they take effect (0x80A6 writing `+0x380`), another that T7's cancels cannot run a side-effect
  row's properties. Not settled.
- Fighter `+0x264` bit 4 and bit 0x400: bit 4 is read as "lying on the floor" from T7's requirement names but was
  never exercised; bit 0x400 is described both as "in a hit reaction" and as part of the airborne test 607.
- T7's requirement 196 (a float / geometry test), and the T7 home of the older loop counter.
- Forcing a move on oneself: 0x81D5 only forces the opponent.
- Fighter `+0x788`: an active-segment count byte or the cancel-window bit 0x1000000 (see
  02-fight-state-input-and-rounds.md) - not reconciled.
- Whether a turn's leftover of about 48 deg on entering an attack is the attack's start re-aim: not checked.

**Bones, model, materials**

- Who rewrites the hands' locals (slots 9 / 13) between the builder passes and the next build, and where the leg
  re-solve happens.
- Does the game rewrite finger slots? One log said every hand slot a mod wrote was left as given (6339 frames),
  while the hardware watch saw the hand stage rewrite every finger slot's local rotation rows each frame. Possibly
  world against local, or identical values.
- Why pieces written only in the late pass left one hand's slots with the game's values.
- The bone list of `TkAnimNode_ModifyBoneArray` / `TekkenBoneID`, and whether the face slots (60+, path
  `0x771D1B`) reach Unreal on a body with no face animation; more spare bones if they do.
- A part carried on hand bones was drawn off its spot in 3 of 600 Unreal-side dumps although the game's buffer was
  right (a frame mismatch between the hand record and the body).
- Why two builds of one frame differ by 260-713 mm at Spine2, and why the live pitch of an aimed part differed
  from the offline prediction while the yaw agreed (1.5).
- `0x783900`: the event dispatcher or the per-frame copy of the frame state into the 8-record state ring
  (0x1E710 a record)? The watch saw a copy EVERY frame; another reading has the ring copied every 8th frame by
  code at `0x7621A0..`. Two copies or a correction - not checked.
- A material-parameter write at run time (for real fades) has no route yet. Parking a bone hundreds of metres away
  is a harmless substitute.
- The brightness formula of `M_CH_simple_Emissive` (how Intensity, Color01 and the Fresnel rim combine): not
  readable from the cooked file.

**Hits and projectiles**

- Projectile row fields other than `+0x00`, `+0x1C`, `+0x20`, `+0x24`, `+0x28`, `+0x38`, `+0x60`, `+0x68` are
  unconfirmed (`+0x84` = 0x2648 on arcing rows: gravity?). Which field sets a projectile's hit radius was not
  measured.
- Which hurt spheres "9 / 13" are raised by fighter `+0x49C` & 0x400000: sphere indices (L shoulder / R thigh) or
  bone ids 9 / 13 (the hands).
- The 8 body-push points (fighter `+0x10D0`) and the ranges throws use against a custom body: not studied; a
  custom body is pushed like its host.
- Point ids 0x31 and 0x32 / 0x33 and the rest of `0x73A730`'s derived ids: not examined.

**Effects and sound**

- Which code plays a move's voice-clip list (move `+0x78`), and whether T7 plays it at all: the sound-function log
  never saw it and a scan for readers of move `+0x78` found none.
- What the per-character events 0x1E / 0x1F sound like (sound categories 10 / 9 and the engine's foot-contact
  block): skipping them for one side changed nothing audible.
- The common effect manager's id -> slot mapping (which id plays HitFX, BombFX, ChargeFX ...); only the ids named
  by effect properties are known.
- Loading and playing effect systems the fight does not load (other items' muzzle flashes, other fighters' beams)
  without an item row.

**Crashes and loading**

- The loading crash in the allocator (`0x1E7DC54`, 1.1): needs more dumps, then a bisect of loading-time features.
- What `0x1C2A8` in the movie-open poll loop is (an RVA or an offset), and what makes the status 2 = give up.
