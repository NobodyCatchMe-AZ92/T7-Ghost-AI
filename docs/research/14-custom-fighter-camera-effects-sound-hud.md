# A custom non-playable fighter, part 3: camera, look-at / head tracking, shakes, effects, sound, voice, subtitles, HUD

What this covers: what was learned about the presentation side of a fight while making a large converted fighter
(called "the machine" here) work in Tekken 7: the camera views and how to replace them, scripted camera shots, head
look-at, camera shakes, how the game spawns visual effects, how move sounds and voices are posted and silenced,
subtitles, and the fight HUD (banners, lifebar pictures, the name area). Most of it applies to any mod.

Contents:

- [1. The fight camera](#1-the-fight-camera)
- [2. Scripted camera shots (intro / win pose)](#2-scripted-camera-shots-intro--win-pose)
- [3. Look-at / head tracking](#3-look-at--head-tracking)
- [4. Camera shakes](#4-camera-shakes)
- [5. Visual effects](#5-visual-effects)
- [6. Sound and voice](#6-sound-and-voice)
- [7. Subtitles](#7-subtitles)
- [8. HUD](#8-hud)

Battle phases used below: 1 = intro, 4 = a round is on, 8 = win pose (entered from phase 5), 21 = Practice (Practice is phase
21, not 4: anything gated on "phase 4" stays off in Practice). See 12-custom-fighter-fight-flow-and-fields.md.

## 1. The fight camera

### Views

The game keeps many camera "view slots"; one function, the view setter `0x6E2030` (fn), writes them. A hook on the
setter can replace what it writes. (The setter and the normal two-fighter framing are described with the other fight
facts of this set; this file only adds what the custom fighter work found.)

| Address | What | Notes |
|---|---|---|
| `0x6E2030` | view setter (fn) | hook point for replacing a view |
| `0x34DE4F0` | the final view in rounds and in the intro (phase 1) | confirmed in game |
| `0x34DCF70`, `0x34DD0D0`, `0x34DE6F0`, `0x34DE900` | four of about 30 view slots the setter writes during a win pose | see below |

View slot fields:

| Field | What |
|---|---|
| `+0x00` | eye position |
| `+0x10` | look-at point |
| `+0x20` | up vector |
| `+0x30` | field of view, HORIZONTAL degrees over the full screen width (battle: 65) |

- The win pose (phase 8) is NOT drawn from `0x34DE4F0`: replacing only that view changed nothing on screen. The
  replacement had to go into EVERY view the setter writes during the scene (about 30 slots). Which one the screen shows
  was not narrowed down.
- A hook that scales the final view (for example a camera distance option) acts on the setter's output only; a scene
  camera a mod supplies itself (section 2) goes another way and is not changed by it.

### FOV

- The view's fov is horizontal. A vertical FOV v converts as `2 x atan(tan(v / 2) x 16 / 9)`.
- Confirmed in game for 16:9 in the rounds (see the projection below). Not checked: other aspect ratios, and the
  intro / win pose views.

### World -> screen from the final view

Confirmed in game (an overlay drawing the hurt cylinders as circles sat on the joints while walking, sidestepping and
through camera swings, with no frame of delay; 1280x720, fov 65):

1. Read view `0x34DE4F0` at player 1's input decode (= the start of a fight frame; the view and the hurt cylinders at
   fighter `+0xF10` are then both the LAST frame's).
2. forward f = look-at - eye; right = normalize(f x up) (right-handed, no mirroring); up' = right x f.
3. focal = W / 2 / tan(fov / 2); use the same focal for y.
4. A sphere of radius r at depth d draws as a circle of radius r x focal / d.

### Related facts found on the way

- The attack test `0x6DA680` runs on every active attack frame: over 10801 frames there was no frame where an
  attacker's byte `+0x788` was set but a hook on the test had seen no segment. A hook on it is a complete source for
  "which attack lines exist now" (the `+0x788` byte read at the next frame start still holds the count).
- The side camera hides depth: a beam that passed 1.5-2.8 m to the side of the defender looked on screen as if it
  crossed them. For anything aimed, log forward / side / up in the attacker's frame before trusting the picture.

## 2. Scripted camera shots (intro / win pose)

### The game's camera animation format

| Item | Layout |
|---|---|
| Camera animation | type 0xC8, 4 channels of types 11 / 7 / 15 / 21 |
| Header (24 bytes) | `c8 00 04 00`, frame count, the four channel types |
| Frame (48 bytes = 12 floats) | position, rotation (radians), field-of-view code, unused |
| FOV codes in the game's own cameras | 0.234 .. 1.081 |
| Camera bank ("MOTA") | "MOTA", u32 1, u32 0x14, u32 count, u32 0x100, u32 offset[count] (from the MOTA start), then the animations |

A bank written in this layout was loaded by the game. Cameras stored in the source data of an older game had exactly
the same per-frame layout.

### What a fighter without a scene camera gets

- Win pose: a flat side-on view at 4.1 m, eye height = look-at height 1.09 m, for 250 frames. It looks at a fixed
  point (seen: 0, 1093, 0 while the fighter's root was at 518, 635), not at the fighter.
- Intro: a generic orbit.

### Playing a camera of the mod's own

The game's own way of starting an intro / win-pose scene camera was not found. What works (confirmed in game):

1. While the scene move plays, replace the view in the setter hook: camera frame = move frame - 1.
2. Write eye, look-at = eye + 1 m forward, up and fov. In phase 1 the view `0x34DE4F0` is enough; in phase 8 write
   every view the setter touches (section 1).
3. Convert the camera from the fighter's own frame (origin the fighter, y up, z forward, rotation order Z x Y x X,
   looking down -Z, no mirroring): turn it by the anchor's yaw and move it to the anchor's position. No extra
   180-degree turn.
4. Anchor on the fighter's DRAWN root bone (root slot 0's position + facing, see
   13-custom-fighter-hits-bones-models.md), read on the scene's frames 1-5 and then locked. Fall back to the fight
   position fields only if the bone cannot be read.

Scene cameras converted from the older game assumed a root at the scene origin (root within 0.2 m of it, root yaw 0,
in all three scenes checked).

### The win-pose camera object

As the phase-8 exit sees it (see 12-custom-fighter-fight-flow-and-fields.md): an object reached as `[obj + 0x168]` with
float length `+0x160` and time `+0x154`. Leo's two win poses are 150 and 190 long. When the pose's move is swapped
away, the 190-long one is EMPTIED in place at frame 176 (same object, length 0); the 150-long one runs to its end and
stays "ended".

### Pitfalls

- Anchoring a scene camera on the fighter's `+0x1610 / +0x1618` position fields and yaw is wrong: scenes are drawn at
  the stage origin and `+0x1610` is not the root. Measured error: 1.95-1.96 m and up to 38 degrees; the shot framed an
  elbow instead of the head.
- That wrong anchor can look right in a test: when the previous fight ended near the origin, or when the fields are
  read on frame 1 (they still read near the origin then; on frames 1-5 they pick up the fight start values).
- Common effects 0xE / 0xF (properties 0x800B / 0x800F, section 5) fired during a scene look like a white flash: a
  curtain of fine vertical white-green streaks over the whole body for about 0.18 s. A scene camera 0.3 m above the
  floor and 3 m away sits inside the effect. Do not fire them while a scene move plays (shake and sounds can stay).

## 3. Look-at / head tracking

### The game's head look-at

| Address | What | Notes |
|---|---|---|
| `0x76CFE0` | head-tracking stage (fn) | static + live capture; see below |
| `0x737110(fighter, its bone buffer)` | the head look-at | called by the stage when fighter `+0x1548` (the fighter looked at) is set |
| `0x731BF0(target fighter, out, point id, its bone buffer)` | returns the target point | point ids below |
| `0x768A20`, `0x766210`, `0x7670A0` | called by the stage before the look-at; NOT the look-at | `0x7670A0` tests character id 0x1F; `0x768A20` (the per-bone move-change fade) has a branch for character 0x43 |
| `0x76D6B0` | move-change correction, also inside the stage | |

Target points of `0x731BF0` (static only):

| Point id | Result |
|---|---|
| 4 | `[0x757EF0(f) + 0x3F0]` when that object's bytes `+0x420` / `+0x422` are set; else the world position of bone slot 4 (Neck) |
| 2 | bone slot 2; used when the same bytes are set, or for the looking characters 0x37 / 0x2C |

- The game's turn rate limit is about 0.034 rad (1.95 degrees) a frame.
- The stage `0x76CFE0` is more than head tracking. It also holds the move-change correction and the per-bone fade, and
  it works on the fighter's bone buffer AFTER the pose builder. A pose written in a builder hook can still change
  here (seen: a spine 0-3 degrees off right after the builder, 110-177 degrees off after this stage).

### Giving the look-at another target

Confirmed in game, two hooks:

1. Hook `0x737110`: set a thread-local mark "this is the player's look-at call" for its duration.
2. Hook `0x731BF0`: only inside that call, and only for the OTHER fighter, answer points 4 / 2 with a world position
   of the mod's own (bone-buffer space, mm).

The game's own turn limits and speed stay. This is needed for an opponent whose skeleton carries something else in
slot 4: without it the player looks at that part (on the machine: down beside it).

### Head tracking of a mod's own on a non-standard head

Values that looked right in game, run once a game frame:

| Item | Value |
|---|---|
| Input | the head joint and the head's forward vector; target = the other fighter's Head slot world position |
| Angles | yaw = atan2(x, z) about world up; pitch = asin(y) |
| Limits | 60 degrees sideways, 30 degrees up / down |
| Speed | 2.0 degrees a frame with ease-in: step = min(rate, 25 % of the error) |
| Give up | a target more than 110 degrees round is not looked for |
| When | stance / walk / turn moves only; otherwise the turn fades out within 12 frames |
| Apply | about the head joint: world up first, then the side axis |

## 4. Camera shakes

Shakes are move properties (static + confirmed in game through the property executor):

| Property | Call |
|---|---|
| 0x8001 / 0x8002 / 0x8003 / 0x8004 | `0x6FF060(camera manager, preset)` with preset 3 / 4 / 5 / 6 |
| 0x8007 / 0x8008 / 0x8009 | presets 4 / 5 / 6 again |

Camera manager = `0x6E3320()` -> `+0x238`. The converted moveset's "camera shake presets 3 / 4 / 5 / 6" from the older
game mapped onto these one to one.

## 5. Visual effects

### How the game spawns an effect

Move properties do not spawn effects. They QUEUE a request (`0x771020` -> the general event queue `0x782640`), and the
Blueprint effect managers play it on Unreal's side. The first dword of a request is its type:

| Type | What | Queued by |
|---|---|---|
| 1 | common effect id at a world point | `0x73F840` |
| 0x12 | item effect (side, ability id, effect id) | `0x73FB00` |
| 0x1A | shared sound cue | section 6 |
| 0x1C | voice | section 6 |
| 0x1E / 0x1F | the two per-character sound events | section 6 |
| 0x21 | voice by move name | section 6 |

The queue has 77 callers. It is the thread-safe way to show an effect from the game thread: no engine call of the
mod's own is needed (raw Unreal calls from the game thread crash, see 15-custom-fighter-traps-tools-open-questions.md).
Logging every request with a few return addresses is the quickest way to find where a sound or effect comes from.

### Common effects

`0x73F840(int id, float pos[4], float rot[4])` = "play common effect id at this point". The dust property's handler is
the model: pos = (fighter `+0x160`, floor `+0x1B0`, `+0x168`, 1.0), rot = fighter `+0x1390`. Called from the game
thread for any world point (impact points, a muzzle, the other fighter's body) it worked (confirmed in game).

Unknown ids are safe: the ids are keys of hash maps in the managers (`FindEffectsNative` `0x257AD0`; a miss returns
nothing).

Ids by the property that plays them (the exe table `0x71FA20` gives the id; names from the public TKMovesets property
list):

| Effect id | Name | Property |
|---|---|---|
| 6 | Heavy hit sparks | 0x803D / 0x803E |
| 7 | Block VFX | 0x8044 / 0x8060 |
| 0xA | Throw VFX | 0x8041 / 0x805D |
| 0xB | Smoke VFX | 0x8042 / 0x805E |
| 0xE | Ground ripple | 0x800B: effect 0xE at the fighter's floor spot + `0x722A40` (a stage floor routine given both fighters' floor heights) |
| 0xF | (quake) | 0x800F: at the same spot; the property's value is not read, so there are no strengths |
| 0x12 | Small Spark | 0x8063 |
| 0x13 | Fire explosion VFX | 0x804C |

In game 0x13 + 0xB together read well as an explosion impact; 0x12 does not work as a muzzle flash.

The common effect manager (`ATekkenCommonEffectManager`, `BP_CommonEffectManager`) holds named slots, registered at
`0x5988A7` (static only): HitFX `+0x380` ... SmokeFX `+0x3C0`, BlastFX `+0x3D8`, SparkFX `+0x3F0`, BombFX `+0x3F8`,
ChargeFX `+0x448`, BurnFX `+0x478`, LightningFX `+0x480` ... The code that maps an effect id to a slot was not found
(it is not `0x255030`, `0x24A480`, `0x264500`, `0x2622xx`).

### Which particle systems are loaded in a fight

| Loaded | Systems |
|---|---|
| Always (BP_CommonEffectManager) | PS_EF_cmnbomb00, cmncharge00, cmnsmoke00, cmnfloorspark00, cmndown00, cmndownimpactsp00, cmnhit00 / hit_line00, cmnguard, cmncritical, cmnpowerclash00, cmnspecial00shot, cmnhoming00shot / line, cmnwallhit00 / hard00, cmnyarare_burn, cmnyarare_lightning, cmnbreath, the rage effects |
| Per character | little (Jack-7's `BP_jacEffectManager`: only PS_EF_CHR_JAC_cartridge + PS_EF_CHR_JAC_nomal_light) |
| In the paks but NOT loaded in such a fight | the item muzzle flashes (PS_EF_ITM_muzzuleflash_gun / rifle / beamgun / beamrifle / shotgun), PS_EF_ITM_JAC_Rocket (+ _smoke), PS_EF_CHR_BRY_missile, the beam + beamcharge systems of three other fighters, bazooka muzzle / smoke |

To use a system that is not loaded, it must be loaded (referenced from a mod pak and kept alive) and played by a route
that is not a raw Unreal call from the game thread. The item-effect route does both.

### Item effects: the request and its path

- Request: property 0x8049 (in the shared item moves) -> `0x73FB00(side, value >> 8 & 0xFF, value & 0xFF)` = (side,
  AbilityID, ItemEffectID).
- AbilityID = the enum `TKAbilityItemId` (registered at `0x5E0B0E`; static only):

| AbilityID | Value | Notes |
|---|---|---|
| ITEM_NONE | 0 | |
| ITEM_SHOTGUN | 30 | property values 0x1E01 / 0x1E02 = its flash / cartridge rows |
| ITEM_WING_EFFECT | 51 | the one other caller of `0x73FB00`, at `0x7421FC`: (0x33, 1) |
| ITEM_RAGE_EFFECT | 53 | 0x3501 / 0x3502 |
| ITEM_KNM_MASK | 88 | |

- Path to Unreal (static + live read): request type 0x12 -> dispatcher (`0x76FF54`) -> interface global `0x34418F0`
  (vtable `0x27AE530`) slot `+0xA8` = `0x2D9180` -> weak pointer at obj `+0x18` -> `0x574530(manager, ability, effect,
  side)` = ProcessEvent of a Blueprint event on `BP_ItemEffectManager` (Effect/TK75/Common, in a _P pak; native class
  `ATekkenItemEffectManager` with AddItemEffectFromCCI / GetItemEffect / RemoveItemEffectAtLocation): `SpawnBone` /
  `SpawnData` / `SpawnWorld` (itemID, effectID, playerNumber) (SpawnData's FName global `0x34D7700`) -> `GetItemEffect`
  (native thunk `0x6738F0` -> virtual `+0x368` (byte ability, int effect)) on the player's registered item effects.
- The player is matched by `TekkenPlayer.PlayerNumber` (`+0x3E0`; P2 = 1).

### Item effects: the data and its registration

A character item asset (`CI_*`) has `AbilityID` and an `ItemEffects` array of rows (ParticleSystem, ItemEffectID,
EffectLocation = Item_Self / TekkenPlayer_Socket, PlayerSocketPosition, OffsetLocation, OffsetRotation). The ItemEffect
struct in memory:

| Field | What |
|---|---|
| `+0x00` | ParticleSystem |
| `+0x08` | ItemEffectID |
| `+0x0C` | socket (TKCharacterSkeletonSocketPos) |
| `+0x10` | OffsetLocation |
| `+0x1C` | OffsetRotation |

- Example: the shotgun = `CI_<chr>_opu_shotgun_IA` (bIsAbilityItem 1, AbilityID ITEM_SHOTGUN, AbilityItemSocket
  R_Hand_Socket; rows 1 / 2 = PS_EF_ITM_muzzuleflash_shotgun / PS_EF_ITM_cart_shotgun on the item itself). Ability
  items (bIsAbilityItem 1) are the ones handed to the hand in item moves.
- Effects are registered only for ACCESSORY items. `WazaManagerComponent.RegisterItemEffect(CCI)` is called at load by
  `ItemManagerComponent` (Character/Item, _P pak) only from `EquipAccessoryItem` (and from
  `EquipItemPostCharacterLoad`, the customize screen's path). `EquipItemWhileLoadingCharacter` switches on the item
  position:

| Item position | Path | Effects registered |
|---|---|---|
| HEAD / HAIR / UPPER / LOWER / FULL_BODY / FACE / FACE_HAIR / FULL_HEAD (0-4, 6, 10, 12) | main part | no |
| GLASSES / HAIR_ACC / UPPER_ACC / LOWER_ACC (5, 7-9) | EquipAccessoryItem | yes, for any item that is not bEmptyItem, before its mesh checks |

- An accessory needs an AbilityID but not bIsAbilityItem (the stock rage-effect head items `CI_*_oph_bubbles_bear /
  ceramic_piglet / cubism` are like that, on TekkenPlayer_Socket / Head_Socket). All stock effect items are accessories
  (scan of all 14392 stock CI_*).
- Live: the fighter's WazaManagerComponent `EffectData` (`+0xE8`, struct ItemEffectInfoArray) gets one entry per
  ability id (a zero row + the item's rows). Its Blueprint variable `ItemEffectNum` (`+0x128`) counts them (0 for a
  fighter without effect items) and is the gate BP_ItemEffectManager checks through the player's `GetEffectItemNum`.

### Recipe: play any particle system from a custom character

Confirmed in game:

1. Give the custom character an ACCESSORY item with an AbilityID nobody requests on that side. ITEM_KNM_MASK (88,
   another character's own id) worked.
2. Add `ItemEffects` rows of your own; each particle system a row names must be in the item's preload list.
3. Play a row with `0x73FB00(side, 88, row id)` from the game thread.

### Attaching an effect to a bone (where a row appears)

`WazaManagerComponent::GetEffectTransform` (vtable `+0x378` = `0x29DED0`; no arguments, it uses the "current" row set
by the iterator `GetItemEffect` `0x29E440`: `+0xF8` entry, `+0xFC` row, `+0x100` cursor):

| EffectLocation | Placed |
|---|---|
| 0 (Item_Self) | relative to the item's own mesh |
| 1 (TekkenPlayer_Socket) | at the named socket on the fighter's component from vfunc `+0x6E8(6)` = the FACE mesh (owner `+0x408`, used when its SkeletalMesh `+0x6C8` is set) |

- A row's rotation is applied in WORLD axes. In the TekkenPlayer_Socket branch (`0x29DED0 .. 0x29E1B0`; the product at
  `0x29E10F-0x29E16E`) the result = the socket's LOCATION (`0x170D7B0`) with rotation = OffsetRotation x socket
  rotation (rotator -> quat `0x80B760`, socket quat from `0x170E890`; UE's VectorQuaternionMultiply(Offset, Socket))
  and NO offset. The Blueprint then adds OffsetLocation with K2_AddLocalOffset, i.e. in the frame already turned.
- So no OffsetRotation can aim an effect along a limb that moves. With OffsetRotation 0 the effect's axes = the
  socket's, and OffsetLocation is a plain socket-frame point. Stock rows never show this (rage items: zero offsets; the
  shotgun's Item_Self rows: zero rotation).
- Recipe for aiming along a custom part (confirmed in game; over 400 flashes the median was 4 cm from the muzzle and 1
  degree from the barrel): put sockets named like the standard ones (`R_ForeArm_Socket` / `L_ForeArm_Socket`) on the
  face item's own mesh, attached to the bone that carries the part, located at the muzzle with +Y along the barrel. Use
  rows with OffsetRotation 0 and OffsetLocation 0 (or a push along +Y).

### Editing a cooked particle system

The stock shotgun flash `PS_EF_ITM_muzzuleflash_shotgun`: 3 mesh flash emitters (flash_yz0 / flash_yz1 / flash_xz) + a
smoke emitter (burst of 8, start velocity (-2..2, 10..30, -2..2), location (0, 2, 0)); its forward is +Y (on the
shotgun item the flash sits at (0, 83, 11)). Stock sizes: flash planes 20-40 cm (`SM_EF__plane_offset` x StartSize
0.2-0.4), alpha 0.5, lifetime 0.05 s (3 frames); smoke sprites 8-25 cm, alpha scale 0.2 -> 0, growing to about 1 m. On
a 62 cm barrel in a fast move that is nearly invisible.

To change one (confirmed in game): copy it to a NEW asset path in the mod's pak and point the rows there (the stock
package stays untouched). Change each distribution's baked Table Values (what the cooked game reads) as well as its
Min / MaxValue. Worked: StartSize x2, StartAlpha 0.5 -> 1.0, Lifetime 0.05 -> 0.1 s, smoke AlphaScaleOverLife x2.5,
and a burst Count 8 -> 0 to switch an emitter off.

Live fields for checking a playing effect:

| Where | Field |
|---|---|
| `BP_ItemEffectManager_C` `+0x3B0` | Emitters |
| ParticleSystemComponent `+0x850` | EmitterInstances (TArray) |
| emitter instance `+0x118` | ActiveParticles |
| emitter instance `+0x128` | EmitterTime |
| pooled component never drawn | LastRenderTime = -1000 |

Seen for one flash: flash_yz0 1, flash_yz1 1, flash_xz 3 particles for about 0.05 s; smoke 8, decaying over about 0.6 s.

### Pitfalls

- Rows on a FULL_BODY (or any main-part) item are never registered; the request then plays nothing.
- A character without a face item has no socket: identity transform, and the effect spawns at the row's raw offset
  near the world origin (seen: about a metre under the stage).
- Reading the rotation product as Socket x Offset is wrong (see above); an OffsetRotation tuned in one pose is off in
  every other pose.
- Spawned item effects are not attached. Each play makes a ParticleSystemComponent under `WorldInfo_0` that stays where
  it was spawned; a long-lived emitter (smoke, 0.4-0.6 s) hangs in the air behind a fast limb.
- A projectile spawned from a converted moveset can fly and hit while its own effect stays invisible (seen with the
  shuriken row, effect id 0x1F). Unverified reading: the effect is not loaded for that character, or needs the item
  set-up property 0x8357 that Gigas's item moves run first. Workable as it is: the hit is the game's, the picture is a
  mesh of the mod's own following the projectile slot (see 11-movesets-armour-projectiles-models.md).
- Effect groups of an older game (flames, tracers, smoke, explosions) do not convert with the meshes; plan to rebuild
  them from Tekken 7's effects.
- A mesh effect on a bone cannot be faded at run time without setting material parameters (which needs Unreal calls).
  A stepped fade works: with an emissive material whose opacity is the texture's alpha (`M_CH_simple_Emissive`), make
  fainter copies by their UVs alone and show one at a time. 16 copies on one bone, 25 m apart in the bone's frame
  (shown by raising the bone by k x gap, unused copies parked up to 375 m above / under the arena and left out of the
  mesh bounds) looked right, with no side effect on shadows, culling or the camera.

## 6. Sound and voice

### The move sound function

`0x78A4C0(fighter, kind, value, flag)`; `0x78A4B0` = the same with flag 1. value = category << 24 | cue. Jump table
`0x78A694` over category - 1 (15 cases):

| Category | Handler | Plays |
|---|---|---|
| 1 / 6 / 7 / 11 | `0x735EB0(cue)` | shared sounds |
| 2 - 4 | `0x793510` | the fighter's voice table |
| 8 | `0x78A240` | |
| 9 | `0x736090` = event 0x1F | the character's own sound set (footsteps); cue number IGNORED |
| 10 | `0x7361B0` = event 0x1E | the character's own sound set; cue number IGNORED |
| 12 | `0x792E70` | |
| 14 / 15 | other handlers | |

- Events 0x1F / 0x1E are posted with (side = fighter `+0x14D8`, character id `+0xDC`).
- Callers: the property executor (`0x7197xx`; sound property 0x84C4 = case `0x719777` -> `0x78A4B0(fighter, 1,
  value)`) and `0x714C1A` / `0x714C3C` (fixed cues 0x1000018 / 0x7000010).
- Playing a sound from a mod: the property's own call, `0x78A4B0(fighter, 1, value)`, is the model (game thread).
- Categories in the game's own movesets: 9 (0x9000000, 722 uses: footsteps by floor), 7 (cue 0xF 20 uses, 0x10 189
  uses = punch strong / light), 10 (0 / 1), 1 (0x19, 0x2B, 0x2D among them), 6 (0x22 / 0x23), 12, 3, 2.
- For a converted moveset: the older game used the same scheme, so shared cues (categories 1, 6, 7) can be played as
  they are. Categories 2 / 3 / 4 (voice table) and 9 / 10 (per-character events) play the HOST character's sounds
  (the character whose slot is borrowed).

### Sounds the engine posts without a moveset cue

- Foot / move sounds: the per-frame per-fighter block at `0x78C341` posts them from the animation's foot contacts
  (`0x789AB0` / `0x7898D0` -> fighter `+0x754` bits 0x13 / 0x14 / 0x15, `+0x474` bits 2 / 4): cue 0x1E via `0x735EB0`,
  event 0x1E at `0x78C433` / `0x78C471`, event 0x1F at `0x78C4D0`. Skipping both events for one side made no audible
  difference in an A/B test.
- The automatic voice system: `0x789AB0` (per frame, from the per-fighter block at `0x78C3E7`) calls `0x7933C0` (the
  attack shout: move `+0xA0` first active > 0 and fighter `+0x754` bit 0x10000; voice ids 0x174-0x177 at frame 1 of an
  attack, 0x173 also seen) and `0x789530` (effort / grunt voices 0x2B7-0x2C0). No moveset data is involved: any attack
  move gets the voice of the slot's character.

### Voice

| Address | What |
|---|---|
| `0x793620(fighter, voice id, face id)` | every voice goes through it: requires side < 2, skips character ids 0x4B / 0x2A, posts the voice (`0x735FA0` -> queue type 0x1C), then drives the face through fighter `+0x20` |
| `0x789677`, `0x789760`, `0x78977C`, `0x7934F0`, `0x7935F3` | its callers = all the voice routes (the last = the voice-table cue path `0x793510`) |
| `0x7402E0(fighter, move name)` | queues event 0x21 = voice by move name; run by property 0x84CB on a pose's first frame |
| `0x783900` case 0x21 -> `0x76FC70` | dispatcher of event 0x21 |
| `[0x3441950]` vtable `+0x40` = `0x2DC340` | sound interface: builds "/Game/Sound/Voice/%s/%s.%s" (`0x4415C0`) -> Wwise post |

- Making one fighter voiceless (confirmed in game): a hook on `0x793620` that returns at once for that fighter. The
  other side's voice is untouched, also in a mirror match against the host character.
- Three separate sources put the host's voice on a converted moveset: (1) category 2 / 3 clips in the moves'
  voice-clip lists (move `+0x78`), (2) category 9 / 10 sound cues, (3) the automatic voice system. Cutting (1) and (2)
  does not silence it; only the `0x793620` hook does.
- The win-pose voice (e.g. `un_w02`) is the event 0x21 route: the move's NAME selects the voice asset. Holding
  property 0x84CB in a property hook keeps the voice back with no sound filter (confirmed in game). It is ONLY the
  voice: a move name with no such asset (a converted file's "move_333") plays nothing. The voice is not a clip at move
  `+0x78` and not property 0x84C2. Replacing the move in the same tick is too late (the voice has been posted).
- Open point: another trace in this set (13-custom-fighter-hits-bones-models.md) reads `0x783900` as a state-ring
  copy; the two readings of that address are not reconciled.

### Announcer, music, filters

- The announcer's `Play_YouWin` is posted about 0.5 s into phase 8. Held in a sound post hook and posted later it
  plays normally.
- The result screen's chest and UI sounds use the same emitter as the battle sounds: a "quiet battle" filter on that
  emitter also drops them. Limit such a filter in time.
- The stage's own music track is still playing (silenced) under the black hold / load after a fight: un-silencing the
  Wwise music at the fight's end makes it audible there. A mod that plays a replacement song should keep it running
  until the next game music track opens and let that take over.

## 7. Subtitles

Interface `[0x34418F8]` (getter `0x7332F0`, vtable `0x27AF8F0`); static, confirmed in game by holding the property:

| Vtable slot | Function | What |
|---|---|---|
| `+0x210` | `0x2E4E40(fighter, move name)` -> CSubtitleManager `0x449CD0` | show the line for a move name |
| `+0x218` | `0x2E48C0` (by number) -> `0x4493F0` | show a line by number |
| `+0x220` | | clear |

- The manager holds one table per side, matched by the fighter's character id `+0xDC`, then by the line's name = the
  MOVE's name. Leo's lines: un_s01, un_s02, un_w00, un_w01, un_s04 (his default win pose un_w02 has none).
- Files: `Binary/subtitles/..`, reached through `0x2E4917` / `0x2E4E7D` (see 05-files-paks-tables-saves-sound.md).
- Subtitles are run by the move properties 0x8243 / 0x829F, not by the voice event.
- A character whose table is empty shows nothing.

## 8. HUD

### Objects and movies

| Address | What |
|---|---|
| `0x34D6630` | HUD object of the round banners; `[hud + 0x20]` = its movie wrapper |
| `[0x3441968]` | HUD manager: 17 slots of 16 bytes at `+0x10` (active, arg, auto flag, timer 60); its tick `0x2DA520` only clears "active". Vtable as used by the phase-8 handler: `+0x10` show, `+0x20` hide, `+0x48`, `+0x50` (result object on / off) |
| `0x34D6648` | SW_UI_HUD object (set by its constructor at `0x4BF280`; `[obj + 0]` = the movie wrapper) |

| Movie | Holds |
|---|---|
| `SW_UI_GameMessage` | the banner clips, among them `YouWin_mc` (124 frames, labels YouWin 1 / YouWin_Fin 124; frame 1 stop() + inner clip gotoAndStop('YouWin'), frame 2 inner play(), frame 124 stop(); nothing in the file sets visible) |
| `SW_UI_Result` | only Result_mc / FightMoney (not the YOU WIN banner) |
| `SW_UI_HUD_Gauge` | the lifebars; independent top-level clips RNK_M_*, SHO_* (= Rep_SHO_PANEL + DT_SHO), UserName_Area_*, TXT_base1/2_*, Rep_HUD_CH_NAME |
| `SW_UI_HUD` | root has HUD_Bottom_mc (DT_Situation, SetCounter, PingIcon_L/R, SlowIcon_L/R, WINS_Counter_L/R_root_mc -> WINS_Counter_*_mc (labels On / Off) -> TXT_WINS_* (WIN / WINS / Off) + three digit clips Num03 / Num04) and HUD_Top_mc (Rep_AccountIcon_L/R_mc, RecordTimer_mc). Paths in the object: `+0xF0`.. L, `+0x138`.. R (root, TXT, 3 digits, PingIcon) |

### Scaleform helpers used by the HUD

| Address | What |
|---|---|
| `0x453E70(movie, path, label)` | gotoAndStop |
| `0x453950` | gotoAndPlay |
| `0x453D70` | queued gotoAndPlay (command type 2) |
| `0x458DA0` | queued visible = false (command type 5) |
| `0x458AD0(movie wrapper, path, bool)` | SetVisible at run time (GetDisplayInfo vtable `+0xD8`, flag 0x40, visible byte `+0x46`, SetDisplayInfo `+0xE0`; "_root" is special-cased) |
| `0x459550` | movie on / off |
| `0x454650` | "is the clip's current frame == its label's frame" |
| `0x454D80([hud + 0x20], path)` | texture loader for replace-images |

### Round banners

`0x265660(kind, arg)` -> `0x4B8C20(hud, kind, arg)`, a switch over the kind:

| Kind | Banner | Kind | Banner |
|---|---|---|---|
| 0 | Round | 5 | Perfect |
| 1 | ReadyFight | 6 | Great |
| 2 | KO | 7 | YouWin |
| 3 | WKO | 8 | YouLose |
| 4 | TimeUp | 9 | Draw |

- Show `0x4B8C20`: kind 7 = a queued gotoAndPlay(2) on "YouWin_mc". When it shows a banner it stores the kind at
  `[hud + 0x28]`. It returns WITHOUT showing when qword `[0x34D5C48]` != 0, or byte `[hud + 0x2E]` == 0, or
  `0x3F88A0()` is true (= the object `[0x34D5B90]` has bytes `+0x95` and `+0x97` set).
- Hide `0x4B8AF0` = a queued visible = false.
- The HUD's tick (`0x4B89C0..`): movie on / off = `[hud + 0x2C] && [hud + 0x2D]`; a banner is over when the clip's
  current frame == its "_Fin" label's frame; it hides the current banner while the gate `0x3F88A0` is on.
- The game's own YOU WIN call chain: phase-8 handler `0x6E0A96` -> `0x6E68A9` -> HUD manager `0x2DA97E` -> `0x4B8DA4`.
  The banner stays "playing" about 124 frames and is hidden at the part's exit (`0x6E0B62` / `0x6E0B76` / `0x6E0B8A`).
- A hook on `0x265660` can hold a banner back (confirmed in game).

Pitfall: replaying YOU WIN late with the same arguments does not show. The HUD takes it (`[hud + 0x28]` = 7) and drops
it ONE frame later, every time: its tick finds the clip at its "_Fin" frame. What works is letting the game make the
call itself by rewinding the phase part's frame counter (see 12-custom-fighter-fight-flow-and-fields.md).

### Lifebar face and name pictures

- HUD gauge init `0x4C2CA0` calls `0x4C4A30(hud)` once. It loops both sides and loads the face ->
  `[hud + side * 0x38 + 0xC0]` and the name picture -> `+0xC8`, through `0x454D80` (static only).
- Usual paths: "%s/HUD_CH_ICON_%c/HUD_CH_ICON_%c_%s" and "%s/HUD_CH_NAME_%c/HUD_CH_NAME_%c_%s", base
  `/Game/UI_common/Texture2D/ReplaceImages` (an "us/" folder only for character 0x20; "_%d" variants for characters
  0x1E / 0x21 / 0x22).
- Faces = `HUD_CH_ICON_L|R_<code>`, DXT5, 192 x 200.
- The HUD_CH_NAME texture is built and loaded for both kinds of side (also for a side that shows a username).

The game's own per-side picture override (static + live read; not used in a build): when the fight settings' mode
`[cfg + 0]` is 5 or 8, OR mode 11 (Treasure Battle) with fight type `[cfg + 0xBA8]` 1 or 2 and the side = the CPU's
(`[player info 0 + 0x68]`), the picture names come from the fight settings:

| Field | What |
|---|---|
| `cfg + 0x9A4 + side * 0x80` | face name (0x7F chars); path "%s/HUD_CH_ICON_%c/%s.%s" |
| `cfg + 0xAA4 + side * 0x80` | name picture name (0x7F chars); path "%s/HUD_CH_NAME_%c/%s.%s" |

An empty name = no picture. `0x439340` writes them for the Devil Kazumi special match ("HUD_CH_ICON_L/R_BS7",
"HUD_CH_NAME_L/R_KZM"). In an ordinary Treasure Battle fight read live: mode 11, type 0, both strings empty.

### The name area of the lifebar

The name area is a fixed set of clips, set by gotoAndStop `0x453E70(movie [hud + 0x20], path, label)` with the path
strings of the clip table `0x282D610` (0x68 bytes per SCREEN side; index = player ^ `[hud + 0x43]`). Static only.

| Offset | Clip |
|---|---|
| `+0x00` | Rep_HUD_CH_NAME.Rep_HUD_CH_NAME_L\|R_mc (the name picture) |
| `+0x08` | TXT_base1 |
| `+0x10` | UserName_Area.USERNAME |
| `+0x18` | $playername (text) |
| `+0x20` | DT_BATTLE_RECORED |
| `+0x28` | $wins |
| `+0x30` | RNK_M |
| `+0x38` | SHO |
| `+0x40` | $title |
| `+0x48` | UserName_Area |
| `+0x50` | TXT_base2 |
| `+0x58` | DT_TEKKEN_POWER |
| `+0x60` | $tekkenpower |

Name picture or username text = `0x4C5A70` (callers `0x3F76DA`, `0x3FAB8E`):

1. It first sets 0x08 / 0x50 / 0x10 / 0x20 / 0x30 / 0x38 / 0x48 / 0x58 to "Off".
2. It asks `0x3D0F50(rec)`: true = the side has a username (rec[0] is 1 or 3 and the mode is not 5 / 6 / 8).
   rec = `0x3D66E0(side)` = the side's player info + 0x70 (its side is at rec - 8).
3. Username side: 0x00 "Off", 0x30 "Normal", 0x08 "Off", 0x50 "On", 0x10 "On", the name text, 0x38 "On" with a title
   (else "Off").
4. Picture side: only 0x00 "On".

A Ghost Battle opponent is a ranked ghost record, so it gets username text, not the name picture.

Other pieces:

| Address | What |
|---|---|
| `0x4C2F70` | the lifebar task's per-frame call of `0x4C6D80(hud)` (its only caller) |
| `0x4C2F83` | the lifebar task's refresh: when `[hud + 0x44] != [hud + 0x45]` it switches a username side's 0x10 / 0x20 / 0x08 / 0x50 between "On" / "Off" by `[hud + 0x44]` (username <-> battle record / Tekken Power display), then copies 0x44 to 0x45; a picture side is skipped |
| `0x4C0FF0` | sets the account icon (HUD_Top_mc.Rep_AccountIcon_L\|R_mc; a method of the SW_UI_HUD object): "On" only online with a username. Called from the menu flow `0x3F7500` / `0x3FA9DA` / `0x3FAEAC` / `0x3FB448` and from `0x4BF571` |
| `0x282BE68 / 0x282BE88 / 0x282BEF8` (L), `0x282BEB0 / 0x282BED0 / 0x282BF18` (R) | the account icon path literals |
| `0x4C10F8`, `0x4C3A8A`, `0x4C47EC`, `0x4C4B97` | other lifebar callers of `0x3D0F50`: account icon; RNK_M.RankBG_mc (in the HUD init `0x4C3900`); rank / title texture loads |
| `0x282DD78 / 0x282DD88` | path literals RNK_M_L / R_mc; the lifebar task calls SetVisible on them with `[hud + 0x57]` whenever `[hud + 0x58]` changes (not when the global tested at `0x4C35D4` is 1) |
| `0x4C33A0` | the rank's own state machine (loop, per side at hud `+0x130` / `+0x138`): gotoAndPlay "Normal_Anim" when `[hud + 0x42]` turns; after 30 frames gotoAndStop "Normal" or the "Normal_Promotion_Anim" / "Normal_Demotion_Anim" (+ HUD_STATUS_NOTICE child "Up" / "Down") |

### Hiding or replacing HUD elements

- At run time: SetVisible `0x458AD0(movie wrapper, path, bool)` on a clip path, or gotoAndStop `0x453E70` with the
  clip's own "On" / "Off" labels. The game re-applies its own states (the refresh and the rank state machine above),
  so a mod must set its state after them or hook them.
- Showing a character name picture on a username side: the name picture, the rank, the title plate and the username
  area are independent top-level clips of SW_UI_HUD_Gauge, and the name texture is loaded for every side, so they can
  be shown together (set clip 0x00 "On" and the username clips "Off").
- By pak (seen in community "hide HUD" paks): title plates = SHO_* placements zeroed in SW_UI_HUD_Gauge; account
  icons = HUD_Top_mc's placements removed from SW_UI_HUD (one such pak used an older copy of the movie that lacks the
  later SlowIcon parts); win counter = blank digit / WIN textures.

### Pitfalls

- `YouWin_mc` is in `SW_UI_GameMessage`, not `SW_UI_Result`. Hiding or keeping the result movie has no effect on the
  banner.
- The clip table index is the SCREEN side (player ^ `[hud + 0x43]`), not the player number.
- A mod-side filter or hide that covers all of phase 8 also removes things that share the channel (the battle sound
  emitter carries the result screen's UI sounds; the banner is hidden by the game only at the part's exit).
