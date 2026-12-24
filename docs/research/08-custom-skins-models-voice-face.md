# Custom character skins: model files, face rig, physics, outfit loading, saving, names and portraits, voice, facial animation, materials

What this covers: everything needed to put a new character model ("skin") on an existing Tekken 7 character as a
customization outfit - the asset chain of a costume, the skeleton and face rig rules, physics assets, how the game loads
an outfit for the preview and for a fight, how saving works, where names and portraits come from, how a skin gets its
own voice and subtitles, facial animation, eye / hair / cloth / metal materials, and reusing animations made for another
skeleton. Where an example skin has to be named it is called by a code (BRU ...); base characters keep their names.

Contents:
- [1. The files that make up a costume](#1-the-files-that-make-up-a-costume)
- [2. Skeleton and reference pose](#2-skeleton-and-reference-pose)
- [3. The face rig](#3-the-face-rig)
- [4. Mesh format notes](#4-mesh-format-notes)
- [5. Materials: skin, cloth, metal, eyes, hair](#5-materials-skin-cloth-metal-eyes-hair)
- [6. Physics: hair, cloth, long strands](#6-physics-hair-cloth-long-strands)
- [7. Conversion pipeline: from a rigged model to a pak](#7-conversion-pipeline-from-a-rigged-model-to-a-pak)
- [8. How the game loads an outfit](#8-how-the-game-loads-an-outfit)
- [9. Hats](#9-hats)
- [10. The game's data protection: staying clear of it](#10-the-games-data-protection-staying-clear-of-it)
- [11. Saving a customized outfit](#11-saving-a-customized-outfit)
- [12. Names and portraits](#12-names-and-portraits)
- [13. Voice: from a voice id to the sound, and a skin's own bank](#13-voice-from-a-voice-id-to-the-sound-and-a-skins-own-bank)
- [14. Subtitles](#14-subtitles)
- [15. Intro and win poses](#15-intro-and-win-poses)
- [16. Facial animation](#16-facial-animation)
- [17. Eyeballs and lids](#17-eyeballs-and-lids)
- [18. Reusing animations converted from an older game](#18-reusing-animations-converted-from-an-older-game)
- [19. Related file formats: moveset, move list, story texts](#19-related-file-formats-moveset-move-list-story-texts)
- [20. How the game ends: exit paths and a result-screen hang](#20-how-the-game-ends-exit-paths-and-a-result-screen-hang)

## 1. The files that make up a costume

A stock costume is a set of 5 items. Example `CS_JUL_DefaultCos1P`: FACE `CCI_jul_fac`, GLASSES, HAIR `CCI_jul_har_1p`,
LOWER, UPPER. The chain:

| Asset | What | Notes |
|---|---|---|
| `CS_<CHR>_<key>` | item set (the costume) | lists the items |
| `CCI_<chr>_<slot>_<name>` | customize item | optional `ItemColors` rows = the colours the Customize screen may tint. `CCI_jul_fac` has NO colour rows: a clean template for an item that must not be tinted |
| `CI_<chr>_<slot>_<name>` | character item | `MeshType`, `Character`, `ItemPosition`, `SourceSkeletalMesh`, `CommonGroup`; hats also `DependencyMesh` (section 9) |
| `SK_CH_<chr>_<slot>_<name>` | skeletal mesh | its `PhysicsAsset` property names the physics asset |
| `PA_CH_...` | Unreal PhysicsAsset | hair / cloth / bust physics (section 6). The face mesh has none |

- A common (shared) full-body item, e.g. `CI_jul_bdf_bikini`, carries `InstanceName` ("SK_CH_ask_bdf_bikini") and
  `CommonGroup` `wcf_bdf`.
- A working skin = 3 items: FACE, HAIR, FULL_BODY, plus their set. A Full Body item takes off upper + lower.

Per-character UI images live in `UI_common/Texture2D/ReplaceImages/<set>/<set>_<CHR>` (Julia's sizes; DXT5 unless
noted):

| Set | Size | Use |
|---|---|---|
| `HUD_CH_ICON_L` / `_R` | 192x200 | lifebar portrait, one file per side; `_L` also in Simple Select and the unlock windows |
| `HUD_CH_NAME_L` / `_R` | 380x52 | lifebar name |
| `VS_CH_L` / `_R_<CHR>_7FR_DEF` | 764x784 | VS / loading screen render, one pair per stock costume (DEF, BNS, BNS_2-4, JBS, JUN) |
| `CS_CH_L` / `_R` | 1800x1320 | character select render |
| `CS_CH_NAME` | 920x112 | character select name |
| `CS_CH_PANEL` | 96x148 | character select grid panel |
| `CS_CH_SLOT_<CHR>_<n>` | 240x314 (BGRA) | costume slot picture |
| `CUS_CH_<CHR>_7FR_DEF` | 120x120 | customization thumbnail of a stock costume |
| `TOU_CH_ICON` | 40x40 | tournament bracket icon |
| `CMN_CH_REC` | 136x88 | character lists (customization, records) |

Not every character is alike. Josie (code `MUT`): VS pictures are named `_MUT_TK7_DEF` (costume sets TK7_DEF / FUJ /
JBS / JUN / YAM, 7FR_BNS_2, v510; no 7FR_DEF) and are PF_BC7, as is her `CMN_CH_REC`; her customization thumbnail is
`CUS_CH_MUT_TK7_DEF`.

The game's portraits keep colour under fully transparent pixels; black there gives dark edges when scaled.

## 2. Skeleton and reference pose

- `SKT_CH_base_Skeleton` lists EVERY costume's bones (4189; names compare without case: `hair_OPT016`, `HEAD`),
  costume-specific ones included (`L_ForeArm_Mid__offset_lei_roushi_OPT001-006`, `transform10_mrx_yamabusi`,
  `Spine2__offset_L/R/LB/RB/LF/RF_OPT00n`). Each mesh carries its own subset.
- The package stores bone poses only (no inverse bind matrices), so bones can be re-laid by rewriting their pose rows.
- Julia's reference pose (bikini body mesh, component space, cm, Z up, faces +Y, left = +X; a T-pose):

| Bone | Value |
|---|---|
| BODY_SCALE | 0.98 |
| BASE / Hip | height 112.7 |
| Spine1 | scale 0.91 |
| Spine2 | 124.3 |
| Neck | 148.4 |
| Head | 158.2 |
| L_Shoulder | x 8.9 |
| L_Arm | 17.0 |
| L_ForeArm | 45.5 |
| L_Hand | 70.0 (scale 0.88) |
| L_UpLeg | (9.8, 97.0) |
| L_Leg | 53.9 |
| L_Foot | 12.7 |
| L_Toe | (y 15, z 3) |

- Body bones are scaled, unevenly on helpers: `L_ForeArm` 0.89 x3; `HLP_L_ForeArm_Mid__offset` 0.89 / 0.98 / 0.98;
  `Spine2__offset` 0.89 / 1.21 / 1.0; `Spine2` 0.89; helper bones below `Head` 1.12. A turned child of such a bone would
  shear, so the game puts a `transformN_<costume>` helper (parent's axes, inverse scale) between the parent and its
  physics chain.
- A model rigged for an older game can fit closely: one such model (XPS format, metres, Y up, faces +Z,
  T-pose, 186 bones, 27 meshes, 12186 vertices, 4 weights) had its joints within 0-3 cm of Julia's, and its helper
  bones exactly where the game's are (`Bicep_Slide` / `Tricep_Slide`, `Thigh_Slide`, `Calf_Slide`, `HLP_ForeArm_Mid`,
  `HLP_Knee` ...).
- No bone in a fighter mesh stays on the floor (live, component space: `BASE` and `Hip` both at the origin).
- Bone names the shared skeleton does NOT know also work (confirmed in game): own-named chains of 8 and 4 bones below
  `L/R_ForeArm` load, draw and simulate like known ones. Known names stay the first choice. Free known names for long
  strands: `Spine2__offset_OPT001-008 / 009-016 / 017-024`, `Hip_OPT001-006`, `Hip_OPT009-019`, `Spine1_OPT001-027`
  (3 x 9).

## 3. The face rig

Facial animation is bone-driven: the face mesh has ONE export, no morph targets. The animation is the game's own motion
data (section 16); there are no Unreal animation assets for it in the paks.

`SK_CH_jul_fac`: 213 bones, 2704 vertices, 8 sections, 44 skinned bones = Neck, Head, Neck__offset + 41 face joints
under Head:

| Joints | Part |
|---|---|
| `L/R_Mayu1-3_Joint` | brows |
| `L/R_Eye_Joint` | eyeballs |
| `L/R_UwaMabuta_Joint` + `UpEyelid1/2` | upper lid |
| `L/R_SitaMabuta_Joint` + `LowEyelid1/2` | lower lid |
| `L/R_Eyecorner` | eye corners |
| `L/R_Hoho_Joint` | cheek |
| `L/R_Hana_Joint`, `L/R_Kobana_Joint` | nose / nostril |
| `L/R_Chobo_Joint` | beside the mouth |
| `L/R/M_LipU_Joint`, `L/R/M_LipD_Joint` | upper / lower lip |
| `L/R_LipE_Joint` | mouth corners |
| `Jaw_Joint` | jaw |
| `Bero1/2_Joint` | tongue |

**Face joints are placed by the game, not by the mesh (confirmed in game).** At run time the face joints sit where the
BASE CHARACTER'S OWN FACE MESH (`SK_CH_<chr>_fac`) has them, whatever the worn mesh's reference pose says. Rule: a
skin's face mesh takes the base face mesh's local pose rows for every joint under Head, and its vertices are bound to
those joints as they stand (on one skin the skin's own features were 1 cm from them on average - that works).

- Inner mouth: material `/Game/Character/Common/shader/MaterialInstance/face/MI_CH_mouth`, 154 vertices on the lip /
  jaw / tongue joints, tongue included. It can be taken over from the base face (kept weights, shifted by the lip
  joints' feature offset).
- Eyes: see section 17. The stock eye sections can be taken over too.

Pitfalls:
- A face bound with its joints elsewhere is dragged by the difference (long nose, pulled lips, low brows).
- Never take face joints from a body mesh: body meshes (e.g. the bikini mesh `wcf_bdf`) carry a different, GENERIC
  face layout, up to 2 cm from the face mesh's. Outside the head the two skeletons agree (0.04 cm).

## 4. Mesh format notes

- Meshes with vertex colours (`bHasVertexColors`: the face, the stock upper / lower): after the vertex buffer comes a
  colour buffer {strip flags (2), u32 stride 4, u32 n, n x 4 bytes}.
- `SK_CH_jul_fac` vertices are 44 bytes = 8 bone influences + 8 weights + 2 UV sets. `SK_CH_jul_bdf_bikini`: 234
  bones, 9758 vertices, no colours. `SK_CH_jul_har_1p`: 247 bones. `SK_CH_jul_bdu_1p` (4.8 MB) carries cloth data and
  was not parsed.
- The two stock eye sections (`MI_CH_jul_Eyes`, and the highlight shell `MI_CH_jul_Eye_ADD`) are 292 vertices each,
  every vertex fully on `L_Eye_Joint` or `R_Eye_Joint`, 2 UV sets (the second empty on the meshes looked at).
- A mesh LOD has a `required` bone list besides the sections' bone maps: added bones must be in it.
- The bikini body mesh's skin sections: hand 1122, foot 806, neck 118, arm 758, body 481, leg 719 vertices.
- Texture formats in use: colour DXT1 (DXT5 with alpha), skin / cloth normal maps DXT5, hair + teeth normals BC5.
- No V flip is needed for UVs coming from XPS.

Pitfalls:
- Eyes taken over with only ONE UV set draw white, without an iris. Write both sets.
- An Unreal name ending in `_<digits>` is stored as name + number; a simple package-rename tool cannot rename a material
  template with such a name.
- Skin meshes that share border vertices need welded normals (visible seams otherwise).

## 5. Materials: skin, cloth, metal, eyes, hair

### Roughness lives in the normal map's alpha

In the game's character materials the NORMAL MAP'S ALPHA IS ROUGHNESS (0..255 mapped onto RoughnessMin..RoughnessMax).
Stock cloth normals have alpha mean 205-242, skin normals 255. Without a normal map (alpha 255) roughness =
RoughnessMax.

### Cloth: `M_CH_Base`

- Parameters: `DiffuseMap`, `MaskMap`, `Normal`, `specluar` (sic; = the colour map or the flat grey `T_CH_glay`);
  Metallic 0-0.9, RoughnessMin 0-0.6, RoughnessMax 1 on Julia's own clothes.
- Stock cloth colour maps are fairly dark (95th percentile about 190 of 255).
- Example, Lars's leather jacket (`lar_bdu_outfit`): `M_CH_Base`, Metallic 0.8, Roughness 0.4-0.7, Color01 0.102 over
  a grey map (0.30 linear) = about 0.031 linear.

### Metal on clothes (from the game's material files; own look not confirmed in game)

- The cloth materials (`M_CH_Base`, `_mask`, `_machieru`, `_Customize`) take Metallic as ONE number per material; no
  texture drives it. The game's own gold / metal details are separate materials on separate triangles:

| Costume | Material values |
|---|---|
| Leo's musket gloves | `M_CH_Base_mask`, Metallic 1, roughness 0-0.5 |
| Eliza's vampire dress | Metallic 1, roughness 0.2-0.5, Color01 0.87 / 0.71 / 0.41 |
| Lee's nobleman | Metallic 0.9, roughness 0.1-1, Color01 0.77 / 0.59 / 0.28 |

- A metal reflects in its own colour: a dark colour map = hardly any reflection.

### Skin

- Every female character's skin = `MI_CH_<chr>_skin_<part>` (parent `MI_CH_<chr>_skin_face` -> `M_CH_skin_wet_SSP`:
  Diffuse / Normal / Specular + wet maps + SkinColor, hue / multiply scalars, detail normal) on the shared maps
  `Common/shader/Texture/skin/female/T_CH_female_<part>_{D,N,S}` + `_wet_{D,N,S}` (+ `_R`, `T_CH_f_<part>_sub`).
  Parts: head / neck / body / arm / hand / leg / foot, 512-2048 px. Only the face maps are per character
  (`Texture/skin/<chr>/T_CH_<chr>_face_{D,N,S}`).
- Body D is 2048x1024, mean colour (176, 130, 102); wet D is nearly white; the wet normals are BC5. The Specular map
  (`T_CH_female_body_S`, DXT1 linear): R varies, G about 160, B 255 - laid out for the stock skin UVs.
- **Skin tone = scalars of the face skin material** `MI_CH_<chr>_skin_face`, inherited by the body-part materials:
  `Multiply`, `Desaturation`, `Hue`, `After Multiply` / `After Desaturation` / `After Hue` (the wet look),
  `RoughnessMin/Max`, `SS Value`; vectors `SkinColor` (1, 0.86, 0.85), `SSS_Color_01/02` (equal for Nina and Julia).

| Character | Multiply | Desaturation | Hue | After Multiply | RoughnessMax | Other |
|---|---|---|---|---|---|---|
| Nina (`nin`) | 1.2 | 0.05 | -0.01 | 0.6 | 0.6 | |
| Julia (`jul`) | 0.9 | 0.1 | -0.005 | 0.7 | 0.65 | SS Value 1 |

  A skin material cloned from another character's body skin material takes that character's tone.
- Other face materials: `MI_CH_mouth`, brows / lashes `M_CH_trans`, eye shadow `M_CH_simple_trans`, teeth
  `M_CH_simple_skin`.

Baking the shared skin set onto a skin's own UV layout (worked: 100 % of texels matched, median distance 0.2-1.3 cm):
per texel of the skin's UV layout -> nearest point of the base skin surface (normals must agree) -> the base maps
there; normals carried as relief in the skin's own tangent frame; one tone gain for all parts.

Face maps cannot be taken texel by texel from the base face: features are up to 1 cm apart even after a joint-to-joint
warp, so the base's lip gloss / relief lands beside the skin's lips (a glossy streak above the lip). Working recipe:
1. Keep the skin's own normal map (x 1.5) and its own colour map, toned to the body.
2. Use the base specular + roughness only as a broad pattern (40 px blur at 1024, base lips left out).
3. Put the base's lip values on the SKIN'S lips: the reddest bright texels round the mouth. The dark red mouth lining
   shares that box and must be excluded by brightness.

### Eyes

| Material | Used by | Parameters |
|---|---|---|
| `M_CH_Eye_IN` | most of the cast | `Diffuse` = one picture of the whole eyeball, `Normal` (DXT5, alpha = gloss), `Specular` / `Specular_Mask` `T_CH_eye_S` (red = iris), `HeightMap`; `Color01` tints the iris, `Color02` the white |
| `M_CH_Eye_IN_02` | DLC cast (Anna, Julia, Zafina, Marduk, Lei, Ganryu, ...) | Diffuse / separate grey `Iris` picture / Height_Spec_Rough / Normal; `Color02` = iris, `Color01` = white |

- Pictures are shared between characters: Julia, Anna, Zafina, Lei and Marduk use `T_CH_nin_eye_D`.
- All eyeball meshes looked at (Julia, Jin, Nina) have the same UV layout; iris radius 0.22.

### Hair

Hair is drawn twice with the same triangles: `M_CH_AnisoHair_Pass1` (solid, cut at `AlphaThreshold`) and
`M_CH_AnisoHair_Pass2` (see-through: the soft strand ends). Parameters: ColorTexture with alpha, shared BC5 normal
`T_CH_hair_N`, AlphaThreshold, Color01. Julia: `MI_CH_jul_har_1p` + `..._U`, both threshold 0.5.

Pitfalls:
- Everything looks "oiled": a dark specular / gloss-style map was written into the normal map's alpha. Dark alpha =
  mirror-smooth. Write roughness there (bright = rough).
- A cloth material's `Color01` above 1 turns the cloth pure white (a tint of 2-8 used to brighten a very dark map did
  this in game). Keep the tint <= 1 and store the map brighter instead.

## 6. Physics: hair, cloth, long strands

Hair / cloth / bust physics is a plain Unreal PhysicsAsset named by the mesh's `PhysicsAsset` property
(`PA_CH_jul_har_1p_2`, `PA_CH_jul_bdf_bikini`, `PA_CH_jul_bdu_1p`): SkeletalBodySetups + PhysicsConstraintTemplates on
the mesh's own extra bones (`Hair_OPT001..`, `Spine2_offset_OPT00n`, `OPT0_bustL` ...), with Neck / Head / L_Arm etc.
as the still (kinematic) bodies.

### Asset layout

- Sub-objects are exports with outer = the asset; the asset's preload list names them all, each names the asset.
- After the tagged properties the asset carries `int32 0, int32 count, count x (bodyA, bodyB, int32 0)`: the pairs that
  do NOT collide (244 of 378 in Julia's hair asset), indices into `SkeletalBodySetups`.
- A body setup ends with `int32 0`, a GUID, `int32 1, 0, 0` (no cooked collision data: plain shapes only).
- Constraint: `ConstraintBone1` = child, `ConstraintBone2` = parent. `Pos1 / PriAxis1 / SecAxis1` are in the child
  bone's frame (absent = origin, X, Y); `Pos2 / PriAxis2 / SecAxis2` are in the parent's = the child's local offset and
  its local X / Y axes.
- Joint frames (`Pos2`) are in WORLD cm along the parent bone's axes, not in its scaled units. Collider sizes ARE in
  the bone's (scaled) units.
- `Head` axes: X = the character's forward (+Y of the mesh), Y = the character's right, Z = up.
- `Swing1LimitDegrees` = the turn about the joint's Z (in its X-Y plane), `Swing2LimitDegrees` = about its Y (X-Z
  plane) (measured in game).
- A joint needs a body on both bones: a parent without one gets a still body.
- Box colliders (`BoxElems`: Center, Orientation, X / Y / Z = full sizes) can be added to a body that has none. A
  still body may carry several capsules in any direction (`SphylElems`, Center + Orientation in the bone's axes). Put
  them on an evenly scaled bone (`Spine2`, not `Spine2__offset`).
- Physics of different meshes (components) do not touch each other.

### Hair (a skin's hair built this way is confirmed in game)

- The physics bones live in the HAIR MESH's own bone list only (`SK_CH_jul_har_1p`: `Hair_OPT001-023` under helper
  bones `transformN_jul_har_1p` below `Head`). Body / face meshes do not carry them.
- Julia's braids = two 7-bone chains (`Hair_OPT010-016` left, `017-023` right); every chain bone's X axis points at
  the next joint. Root bone (`010`) = kinematic body (a 1 cm box, driven by the head); `011-015` simulated capsules
  along X; the last bone (`016`) has no body. Bangs = single bones `001-009` jointed to `Head`.
- `PA_CH_jul_har_1p_2`: 28 bodies, 27 constraints. Kinematic colliders: `Spine2` (2 capsules, radius ~15; reaches ~8 cm
  behind the back), `Neck`, `Head` (2 boxes + capsule), `L/R_Shoulder`, `L/R_Arm`. Simulated bodies: LinearDamping 5,
  AngularDamping 30-50, MassScale falling down the chain (100, 80, ... 20); gravity on (one body has it off).
- Constraints: twist locked, swing limited 20-40 degrees per joint with a soft-limit stiffness.
- A chain's root needs no head-driven anchor bone: a simulated root jointed straight to `Head` works (that is how the
  base asset hangs its bangs).
- Recipe for a skin's braid: build the hair on the base's hair mesh, map its chain bones onto `Hair_OPT010-016`, clone
  the base asset with the chain re-shaped (pose rows + `Pos2` / axes), re-use a spare body + joint for the chain's last
  bone, move the chest collider if the hair rests on it.

### Cloth on a body mesh (confirmed in game: bones added to a body mesh + cloned bodies / joints simulate correctly)

- `PA_CH_jul_bdf_bikini`: 12 bodies (still: `Hip__offset`, `L/R_UpLeg`, `Spine2__offset`), 8 joints. Simulated cloth
  bodies are boxes, LinearDamping 3-5, AngularDamping 10-15; joints 20-50 degrees, some with hard limits
  (`bSoftConstraint` 0).
- The bikini mesh's cloth section hangs on `Spine2_offset_OPT001-008` and `Hip_offset_L/R_OPT001` (its strings).
- The bust bones `SWG_OPT1_bustL__swing` / `SWG_OPT3_bustR__swing` are on the stock SKIN sections too.

### Long strands and chains (ropes, scarves, tails)

- Gravity pulls every joint to the inner edge of its swing cone, so a strand's resting shape can be calculated: per
  joint the angle is gravity's direction clipped to the cone, and the next cone turns with it. Joints at rest sit at
  their limit, up to about 1.2 times.
- To keep a strand outside another object (example: Master Raven's sheathed sword `SK_CH_frv_exp_1p` on `ATH_katasaya`
  below `Spine2__offset`, reference pose (-13, -16, 158) to (17, -22, 107) cm, radius about 3, up to 20 cm behind the
  spine), use the inner limit of the UPPER joints, not a collision shape. Check every direction of pull: Master
  Raven's stance alone leans back 13 and sideways 20 degrees.
- The engine's solver does not hold a long strand away from the hanging direction by limits alone (5 bones, 8-14
  degree limits -> 10-20 degrees past them, shaking). What works (confirmed in game: the strand keeps its shape and
  moves naturally): `ProfileInstance.AngularDrive` (`SwingDrive`: Stiffness, Damping, bEnablePositionDrive,
  bEnableVelocityDrive; `OrientationTarget`; `AngularDriveMode` TwistAndSwing, because SLERP needs a free twist axis) =
  a spring to a pose. No stock file seen uses it; stiffness / damping are taken as written (no hidden scale).
  `bEnableGravity` 0 in a body's `DefaultInstance` is used by the game's own files.
- Free-hanging rope: smaller limits alone do not calm it (it swings inside them); very small ones make it stick out
  stiffly in a lunge. Moderate limits (18) + high angular damping (40) halve the swing.
- Smooth long chain (confirmed in game): AngularDamping 3, cone `Damping` = 0.1 x Stiffness, and a damping-only joint
  drive (`AngularDrive.SwingDrive` Stiffness 0, Damping 8, TwistAndSwing) = friction between neighbouring links.
- The physics has no floor. A trailing piece is kept out of the floor by a cone that leans up by its whole limit + no
  weight + a spring to its rest bend.

Pitfalls:
- Hem flaps on thighs / shorts: body weights transferred from the base costume's cloth section. Drop `_offset_.*OPT`
  bones from transferred weights (keep the bust bones).
- Ringing / shaking against a collider: the swing limits are SOFT (spring) limits, `ConeLimit.Stiffness` 1000-50000
  with no `Damping` property = the engine default 5 (engine defaults: stiffness 50, damping 5). Add damping =
  stiffness / 10 (confirmed in game).
- Stutter on a long chain: cloned joints keep a soft spring limit (Stiffness 10000) with no Damping, and high body
  AngularDamping (20) damps turning in the WORLD: links lag, hit the limit, get yanked and bounce. Fix as in "Smooth
  long chain" above.
- A strand that starts inside a collision shape is pushed out on either side; a shape a strand can get behind pushes
  joints to 2-3 times their limit and traps the strand there.
- Cloned bodies collide with nothing: a cloned simulated body takes over its template's `CollisionReponse` (sic). Jin's
  dougi cloth has `BodyCollision_Disabled`; drop the property (what collides is then the asset's pair list).

## 7. Conversion pipeline: from a rigged model to a pak

A pipeline that produced working skins from XPS / XNALara models (`.mesh.ascii`). Result for one skin: 77 files,
6.9 MB, 26 material instances.

1. Read the model. Convert axes: (x, z, y) x 100 (metres, Y up -> cm, Z up).
2. Fit to the base character's skeleton: a smooth warp (radial basis functions on 50 joints) puts the model's joints
   on the base's (mean move 1.0 cm, max 3.2).
3. Weights: body vertices take the weights of the 3 nearest vertices of the base character's own body mesh (this
   brings the helper + bust bones; no bending problems seen in game). Fingers / head / hair / loose cloth keep their own
   weights, renamed. Drop the base costume's cloth bones (section 6 pitfall).
4. Face: move the face joints to the base face mesh's layout (section 3); take over eyes and inner mouth if wanted.
5. Preview offline (a software render coloured by texture or by bone checks fit, UVs and weights without the game).
6. Build meshes: tangents from the UVs, triangle facing per the game's rule, all UV sets, the LOD's required-bone
   list, vertex colours where the template has them.
7. Materials: instances of the game's own skin / hair / cloth / face materials; textures DXT1 / DXT5 with mips;
   roughness into the normal map's alpha (section 5).
8. Physics: clone and re-shape a stock PhysicsAsset (section 6).
9. Items + set: `CI_`, `CCI_` (no colour rows for parts that must not be tinted), `CS_<CHR>_<key>`; pack into a pak
   (see 05-files-paks-tables-saves-sound.md).
10. Make the item known to the game: as a customize item record (section 10 for the safe way) or as a preset set
    (section 8).

## 8. How the game loads an outfit

### Slot numbers

At run time an item record's slot (`+0x11`) is the FILE's value minus one:

| Slot | Code | Slot | Code |
|---|---|---|---|
| 0 | hed (hat) | 9 | bdf (full body) |
| 1 | har (hair) | 10 | bdl (lower) |
| 2 | hef | 11 | opu |
| 3 | oph | 12 | opl |
| 4 | gla (glasses) | 13 | exp |
| 5 | fac (face) | 14 | effects |
| 6 | fah | 16 | auras |
| 7 | fam | 17 | suntan |
| 8 | bdu (upper) | 18 | mirror |

(In the file, Full Body is slot 10; at run time 9.)

### Functions

| Address | What | Notes |
|---|---|---|
| `0x406BF0` | fn(out FString, item name, chr code FString, slot) | the one path builder for every `CCI_` asset path |
| `0x40ABC0` | fn: is the customized outfit valid | caller of the path builder |
| `0x40D4D0` | fn: default outfit | |
| `0x40B5D0` | fn(helper, task, side): the fight's costume dispatch | callers `0x3F6A66`, `0x3F6B1A`; goes on after the dispatch (`0x40B76A`..), so it cannot be skipped |
| `0x40F510` | fn(helper, task, set, outfit, char, side, byte): load a customized outfit for a fight | only caller `0x40B730` |
| `0x40D900` | fn(helper, task, char, slot): load a stock costume / preset | only caller `0x40B75D` |
| `0x2C8620` | fn(cfg, side) -> character | cfg `+0xC + side * 4` |
| `0x2C85F0` | fn(cfg, side) -> costume record | cfg `+0xB8 + side * 0x460`; type at `+0x1B4`, outfit handed to the fight load at `+0x1B0` |
| `0x4AD5E0` / `0x292A30` | encode / decode an outfit row's item id | |
| `0x292AC0` | reads the single ids from outfit `+0x13C` | |
| `0x4135F0` | fn: customization opens, fills the preview object | then `0x40FE90(helper, task, set, char, customization index, 0, 1)` |
| `0x2F9300` | fn(mgr `[0x34CE668]`, task, char, index) -> a slot's SAVED record | 0x20 per item row, id at +0. Two callers: `0x40C14B` (outfit for a fight), `0x40FF7F` (customization's first model load) |
| `0x417C10` | fn(preview, record): load one item's CCI (synchronous) | |
| `0x40CC10` | fn(set, 0, cci, slot, name): put an item in the set | |
| `0x418680` | fn(preview, record, use default, cci): equip | calls the exclusion rules `0x415190` (a full body takes off upper + lower ...), which call take-off again |
| `0x417F50` | fn(preview, slot, 1, 0, 0): take off | |
| `0x414A30` | fn(preview, slot): show a slot | does nothing for hair when the worn hat's name has "off" without "cap"; else applies the mesh |
| `0x419DF0` | fn(preview, slot, show): back to the slot's default | the model for reloading a slot |

Outfit structure handed to a fight: 11 rows of 0x1C from `+8` (first dword = the encoded item id), then single ids
from `+0x13C`.

### Fight dispatch (static only)

`0x40B5D0` copies the side's costume record to a local (`0x25EEA0`) and switches on type (`+0x1B4`):
- 0..3 and 7..57 -> `0x40D900(helper, task, char, slot)` (stock costumes and presets);
- 6 (customized) -> validity `0x40ABC0`; valid -> `0x40F510`; not valid -> `0x40D900(.., char, 0)`.

Where a mod can redirect: at `0x40B5D0` (change the copied record's type / outfit for one side), at `0x40F510` /
`0x40D900` (swap the set or slot), or at the path builder `0x406BF0` (swap one item's asset path).

### Presets: loading a set by name

A preset slot (7 + n) loads the set named by entry n of the character's row in the preset table `[0x34CE898]`. A mod
can load any model this way: a set `CS_<CHR>_<key>` in a mounted pak + its name in a row entry + that slot.

- `0x3261B0(table, &vector, char)` walks the row's 50 name pointers (`+8`, 8 bytes each), skips empty names AND names
  found in the list `0x325CA0` returns (left-out presets), and copies the rest into a vector of std::string (0x20
  each).
- `0x40D900` reads element `slot - 7` of that FILTERED vector with no bounds check (`0x40DA6B..0x40DA84`), then takes
  the name from its 4th letter (`0x251210(.., 3, len - 3)`) and builds `CS_<CHR>` + it.

### The mirror costume rule (static only)

In the fight set-up, `0x40CB30..0x40CBCF` (inside a larger function): if both sides' characters are equal AND both
costume types are equal, not 6 and below 7, the side in `edi` (usually P2) gets the pair's other stock costume (0 <->
1, 2 <-> 3), written to its `+0x1B4` and to its player info (`0x3CDA60` -> `0x3CD690`). Presets and customized costumes
are never mirrored.

### The preview object `[0x34D5C18]` (Customize screen; confirmed in game)

| Field | What |
|---|---|
| `+0xC8` | character |
| `+0x168` | item set |
| `+0x1A0 + slot * 8` | worn record pointers |
| `+0x240 + slot * 8` | second table: what a hover is put back from |
| `+0x2E9` | 1 while a slot picture / edit is valid (section 11) |

Pitfalls:
- Crash on the loading screen with a preset: the slot is the place in the FILTERED list, so the row's first EMPTY entry
  is not slot 7 + its index when an earlier entry is left out (Jin: entry 10 -> slot 17 = past the end). Safe: borrow
  entry 0 for the call (always element 0 = slot 7) and put it back after.
- The preset table is not one of the protected tables (section 10); the customize item list is.

## 9. Hats

- Hats carry their own hair. Every one of Julia's 28 hat items (`CharacterItem/JUL/HEAD/CI_jul_hed_*`) names a hair
  mesh in `DependencyMesh`: her DEFAULT hair, trimmed for that kind of hat (`SK_CH_jul_har_1p_A` .. `_F`; `nature` and
  `onimask` use the untrimmed one). So any hat replaces whatever hair is worn, in the plain game too.
- Trim groups: A = baby_hat, bandana, head_dress; B = 10gallon; D = hachimaki, hachimaki_s; E = kingcrown, yamasa_f,
  yamasa_m; F = the tiaras; C = all the others.
- A skin's hats (confirmed in game): a copy of the hat's CI with only `DependencyMesh` changed, and of its CCI
  (colours) with only the CI changed. The hats are modelled round the same skull, so a skin's hair only has to be
  pulled in above the rim.
- The hair a hat brings is simulated with ITS OWN PhysicsAsset: each hat hair mesh must name one (the game's `_A`..`_F`
  all do).

## 10. The game's data protection: staying clear of it

The game protects some of its data tables and its customization saves. When a check fails the game shows a message box
and closes its window; saving is refused from then on. Nothing here is patched or bypassed; the points below are what
it reacts to and how a mod avoids setting it off.

What it reacts to:
- **A protected table changed after loading.** Reference checksums of 17 tables are taken once, at the end of the
  list loading at start, from whatever the lists hold then. Covered: the customize item list `[0x34CE870]` (records of
  0x40), the gauge (lifebar) list `[0x34CE868]`, character panels, titles, title backgrounds, the Treasure Battle
  tables, the unlock list and a few more. NOT covered: the stage tables. A record added to the item list later fails
  the check.
- **A saved outfit with something the profile does not own.** Every item in a customized outfit must be free (item
  record `+0x28`) or unlocked in the profile (unlock id = item record `+0x24`, dword). The same holds for the slot's
  character panel (dword at `+0x260` of a customized slot = id in `character_panel_list` `[0x34CE808]`, records of
  0x30: `+0` id, `+8` name key and `+0x18` text as offsets, `+0x10` char, `+0x20` unlock id, `+0x24` free flag, `+0x25`
  package, `+0x28` price). Checked when a customized outfit is loaded and at every customization save - over ALL saved
  slots of ALL characters. Confirmed in game: ONE saved slot of ANY character with a not-unlocked item or panel makes
  every customization save close the game; with the unlocks present again, saving works and the outfits survive a
  restart.

How to stay clear:
1. Never change a covered table after the game has loaded it, and never touch the checks.
2. New records (a skin's item, extra lifebars ...) go into the list's data WHILE the game loads the list, before the
   reference is taken, and stay for the whole session (also online). This is the same effect as a list file patched on
   disk (as TKDataPatcher does). The item list's finish function is `0x324CE0` (object made at `0x338E20`; it turns
   offsets `+8 / +0x18 / +0x38` into pointers, stores slot - 1, builds index tables); the gauge list's is `0x3230B0`.
   Confirmed in game: a record added there passes, including a purchase + save afterwards.
3. To hide records the player does not own, leave them out of the page's answers instead of swapping the table.
4. Never let an outfit be SAVED with an item or panel the profile has not unlocked (make the item free, or keep it out
   of saved slots).

The unlocks are in global1.sav, the customizations in customize1/2.sav (see 05-files-paks-tables-saves-sound.md).

## 11. Saving a customized outfit

Confirmed in game: save, reopen, restart, delete.

### Two copies

The Customize screen edits a WORKING COPY in the customize manager `[0x34CE668]`; the data that goes to the file is
the character's customize block (slot records at block `+0x2C`; block layout in 05-files-paks-tables-saves-sound.md).

| Manager field | What |
|---|---|
| `+0x20 + slot * 0x280` | working copy of a slot: 20 rows of 0x20 (`+0` item id, `+4` link = the list record's `+0x14`, `+8` colour mask, `+0xC` five colours); row 19 = the character panel |
| `+0x1920` | address of the saved outfits of the character being edited |
| `+0x1D088` | the slot whose picture was last taken (valid while `[0x34D5C18]+0x2E9` = 1) |
| `+0x4CC4830` | ten picture buffers |
| `+0x4CC4840` | the character being edited |
| `+0x4CC4844` | the slot being edited |

| Address | What |
|---|---|
| `0x2FA590` | fn(mgr, char): open a character - all ten saved outfits -> working copy |
| `0x2FA0B0` | fn(mgr): all ten back to the saved data (before a save). Callers `0x406965` (leave with unsaved changes), `0x41F268` (save with a new picture) |
| `0x2F9FE0` | fn(mgr, task): the save - the game's validity checks (section 10), picture `0x2FA2A0` (also sets the "slot saved" bit in the block's word `+2`), file write |
| `0x2F89D0` | fn(mgr, task, from, to): copy a slot to another, then jumps to `0x2F9FE0` |
| `0x2F8DA0` | fn(mgr, task, char, slot): delete - bit off, `0x2F9570` (slot = the default outfit), write, `0x2FA590` |
| `0x2F94E0` | fn(mgr, char): all ten to the default (a saved picture was damaged) |
| `0x2F9F10` | fn(mgr, task, half): writes one half at loading |
| `0x2F96F0` | fn(mgr, char, slot): "was the slot changed?" - working copy against `[+0x1920]` (ids, links, colours whose mask bit is set) |

Fresh (default) slots, live read:

| Character | Block index | Items |
|---|---|---|
| Julia | 42 (in customize2) | hair 490006, glasses 490027, face 490005, upper 490002, lower 490001, unique 490371, panel 4900; all links and masks 0 |
| Xiaoyu | 5 | hair 50014, face 50010, upper 50008, lower 50365, unique 50197, panel 500; all masks 0 |

A Full Body item sits in row 9 with rows 8 and 10 empty.

### Facts a skin mod needs

- **The outfit a fight gets has no slot number.** A select screen builds it from the saved record (`0x40BE90`,
  `0x40C14B`), then it is only copied on: the costume kept per character in the profile, the player info, the fight
  settings, a Rematch. To tell which saved slot it is, compare it row by row with the saved slots: an outfit built from
  a record is byte-identical from `+8`, 0x154 bytes (confirmed in Practice, VS and other offline modes).
- A slot's picture in the save is a JPEG of the preview, so a slot saved while a skin was shown displays the skin there
  even without the mod.
- Keeping the save untouched: a skin can be applied at load time only (section 8) while the saved record keeps stock
  items of the base character; then nothing unknown is ever written, and the save stays valid without the mod. If the
  skin is a real item in a saved slot, section 10 applies.

## 12. Names and portraits

Confirmed in game (the VS screen on both sides); the rest static.

### Texture requests into a Scaleform movie

| Address | What |
|---|---|
| `0x454D80` | fn(movie wrapper, "/Game/.../X.X") -> a request whose first field becomes the texture; kept in the wrapper's list (`+0x58`) |
| `0x454D70` | the same with a std::string |
| `0x454CA0` | a batch |
| `0x454E50` | the load wait that completes requests. A request made BEFORE a screen's own loading function is completed by that function's wait |
| `0x458370` | fn(wrapper, request, "Rep_...") puts it into the movie; `0x458380` takes the texture itself |

### Where each screen picks its pictures

| Screen | Code |
|---|---|
| VS / loading | `0x31F600(list, std::string *out, side, swapped)`, one caller (`0x3F1607`, in the loading task) -> `0x31F0E0` makes ".../VS_CH_L\|R/VS_CH_L\|R_<code>_<costume>", "<code>_7FR_DEF" when the costume has no picture; stored in the screen object `+0x1B8` (0xC8 per side); requested at `0x4D5781` |
| Lifebar | `0x4C4A30(hud)` requests face (return address `0x4C4DED`) and name picture (`0x4C4E7A`) for both sides; `0x4C5A70` again when a side changes (`0x4C6104` / `0x4C618F`). Letter in the path = screen side; player = that ^ `[hud +0x43]`; hud = global `0x34D6660`, movie `+0x20` |
| Character Select | object = rcx of `0x47E090(obj, side)`, wrapper `+0x40`. `0x482FE0(obj, task)` loads every character's pictures into a map at `+0x198`, entry by `0x47CD40(map, &entry, &char)`: request lists at entry `+0x30` panel, `+0x48` name, `+0x60` big L, `+0x78` big R; index = variant (1 = "_2": Violet, the bears' second look). Shown by `0x486410(obj, side, variant, force)` (big picture), `0x4867C0` (name, same arguments), `0x47E740(obj, char, variant)` (grid panel) |
| Tournament bracket | `0x4E8790(screen, task)` loads `TOU_CH_ICON_<code>` of every character (map `+0x968`); every slot has its own picture name at screen `+0x888 + idx * 8`, so one slot can show a picture of its own (`0x458370`, wrapper `+0x978`) |
| Simple Select | `HUD_CH_ICON_L` requested at `0x48D388` |
| Unlock windows | `HUD_CH_ICON_L` requested at `0x54396C` |

Character Select side block (0x440 per side): `+0x508` char, `+0x4FE` decided, `+0x4CC` decided costume, `+0x51C` busy
counter.

The game's own variant switch is the model for a skin's name / portrait swap: **Lee -> Violet**. The decide function
`0x485560(obj, side, flag)` calls the three show functions with variant 1 when the decided costume is 2 or 3 (char 30;
chars 33 / 34 without the name); the cancel (`0x484492`) calls them with variant 0, forced.

Recipe for a skin's own name and portraits: request the skin's textures early (before the screen's loading function),
then at the screen's request / show point substitute the path or the request for the side that wears the skin (who
wears what: `0x2C85F0(cfg, side)` type `+0x1B4`, 6 = customized, plus the outfit comparison of section 11).

Pitfall: `0x486410` refuses while the side's busy counter is > 0, even when forced.

## 13. Voice: from a voice id to the sound, and a skin's own bank

### Voice id -> event -> bank

- Asset `Sound/Character/<code>/BP_<code>CharacterSoundManager` = a list {int voice id, AkAudioEvent}; one per
  character, loaded with it (map at object `+0x380`, searched by `0x258D60(manager list, id)`). Joined with the exe's
  voice table (see 07-characters-customization-and-unlocks.md) it gives: id, event, face id, automatic group, move
  cues.
- Character info record (`0x3443B40 + k * 0x80`): `+0` = the character id (records are not in id order), `+0x78` = the
  voice table.
- Voice banks in a fight: `0x3F2EE0` / `0x4123E0` load "AkBankVoice" + the character's code.

| Address | What |
|---|---|
| `0x7933C0` | fn(fighter, group): automatic shout / pain line, random within the group. In some modes it calls `0x735FA0` directly for a KO line (`0x7934E1`) |
| `0x793510` | fn(fighter, value, face flag): a move's voice cue. With face flag 0 (Rage Art cues, property 0x84C5) it calls `0x735FA0(id)` directly |
| `0x793620` | fn(fighter, id, face): plays the id + its face clip |
| `0x735FA0` | fn(id): makes event type 0x1C with the id at `+0x18` and NO fighter |
| `0x76FC70` | event dispatcher |
| `0x2DBE70` | fn(_, id): sound interface (vtable `0x27AEE18`) `+0x10`; ids up to 0x65D; 0x65F = "no voice" |
| `0x4414F0` | -> the event's post by name (`0x25C8380`) |
| `0x2DC340` | fn(_, fighter, name): sound interface `+0x40`, for event type 0x21 = intro / win lines. The fighter IS known here |
| `0x2DBF10` | fn(_, char, variant): the announcer's name call -> `syvo_name_<code>` (in AkBankBattle: a Play action + a Stop action on a common sound). Called by Character Select's decide function `0x485560`; variant 1 = Violet |

Route of a shout / pain / KO line: `0x7933C0` or `0x793510` -> `0x793620` -> `0x735FA0` -> `0x76FC70` -> `0x2DBE70` ->
`0x4414F0` -> post. The fighter is lost at `0x735FA0`.

### When the automatic shout plays (`0x789AB0`, static only)

- Attack shout: 50 % (`0x789C80` & 1), only if the move has no cue of its own (flag 8) and the move does damage.
  Fighter `+0x324` (the move's damage) >= 0x16 (22) -> group 1 (medium), else group 0 (weak).
- Pain: 50 %; the attacker's damage >= 0x14 (20) -> group 3 (heavy), else 2 (light).
- All records of a pool are equally likely.

### Voice cue value (move property)

Category = value >> 24 (2 / 3 / 4), cue = value & 0xFFF. Cues sit in property 0x84C5 (Julia) or 0x84C4 (Xiaoyu, Master
Raven, Josie). Property 0x84C6 on a throw / Rage Art = the opponent's voice (by its use; candidate, not tested).

### Bank format

`AkBankVoice*.bnk`, Wwise bank version 118, plain. Per event one Play action and one Sound, media inside (Wwise IMA
ADPCM; mono shouts at 44.1 / 48 kHz, stereo 48 kHz intro / win lines). The last u32 of a Play action = the bank's id
(FNV-1 of its name, also BKHD `+4`). Stock banks can be rebuilt byte for byte from their parts. Intro / win files open
with silence that fits the pose.

- Two-part events (Josie): `mu_s02` = two Play actions, `mu_s02_01`'s sound at once + `mu_s02_02`'s with a delay
  property (0x0F) of 4500 ms; `mu_w00` the same with 3500 ms (`_01` / `_02` also exist as events of their own).
- Voice buses (Init.bnk): shouts FCFF046E (0 dB), intros / wins 041B410C (+2 dB, ducks others), announcer E76DFE88
  (-2.5), all under A028712F (+1) and the master E2B7BC37 (-15 dB). No compressor seen on that path, so a Sound's Volume
  property (dB, on top of the file) can go up by several dB; the game's own lines use up to +9. Use it when a file's
  peaks leave level missing.

### Giving a skin its own voice (confirmed in game)

No new Unreal assets are needed, only a bank.
1. Build a second bank whose events are the base character's event names with a prefix (`<prefix>_<event>`), holding
   the skin's lines. Load it alongside the base's bank.
2. Hook `0x735FA0`: for a side that wears the skin, add a mark (e.g. 0x10000) to the voice id. Learn the fighter
   before it: at `0x793620` for normal cues, at `0x793510` for Rage Art cues (they skip `0x793620`), at `0x7933C0` for
   the direct KO call.
3. Hook `0x2DBE70`: strip the mark and make the post call use the skin's event name.
4. Intro / win lines (event type 0x21) arrive at `0x2DC340` with the fighter: swap the name there.

Result: two fighters of the same base character keep two voices; a line the skin's bank does not have plays the
base's. Several lines for one slot: own events `<event>`, `<event>_2` .., one picked at the post call.

Pitfalls:
- Rage Art lines stay the base's when only `0x793620` is hooked.
- A two-part event's second Play action copied unchanged still plays the base's second part.
- Some stock shouts start late (Julia: up to 0.2 s of silence); such a slot only fits a line with the same lead-in.
  Other shouts start at once.

### Per-character voice notes (static)

| Character | Records | Pools and cues |
|---|---|---|
| Julia | - | weak atck_s01, s02, s04; medium atck_s03, m01-m05. Cues: org_03 = taunt (2+3+4, `Jl_sFUN00_`), atck_l02 = Rage Drive (f+2+3, `Jl_RD`), atck_m05 = f,f+4 (`Jl_66RK`). Nothing plays org_01 / 02 / 06 apart from the `SE_KIAI_n` test moves |
| Xiaoyu | 20 | no org lines. Taunts 1+3+4 `Fu_sFUN00_` frame 26 and 2+3+4 `Fu_sFUN10_` frame 10 = atk02. Rage Art: `Fu_RageArts01` 40 atk03, 120 atk04; `Fu_RageArts_n2` 65 atk05, 129 atk08 |
| Master Raven | 24 | weak atk_s01-s06, medium atk_m01, m02, l01; light pain dmg_s01-s05, heavy dmg_m01, l01. Rage Art: `Nj_RageArts01` 25 org05, 105 org01; `Nj_RageArts_n` 35 atk_s04, 100 atk_s06, 250 org02, 370 org06. org02 also in `Nj_lplprk` (1,1,4), `Nj_4rprklrk`, `Nj_commet_n`, `Nj_ThrlATE_n` / `rATE_n`; org03 / org04 only in the SE_KIAI test moves. No cue in a taunt |
| Josie | 25 (bank: 37 lines) | weak atk_s01-s04, medium atk_m01-m04 (atk_m05, l01, l02 only named); light dmg_s01-s03, heavy dmg_m01-m04. Moves are `Mu_` and `Ba_`; side / back throws use shared names (`Wba_Lnage_n`, `usiro_n`). Rage Art: `Ba_RageArts01` 45 org02; `Ba_RageArts_n` 25 org04, 93 atk_m03, 154 org05 (3.36 s stereo), 160 org03. org01 only in the SE_KIAI test moves; org04 also in `sDm_Aa_kaiten` L/R/B/F. Taunt (1+2+3) has no cue |

(Numbers before a cue name = move frame.)

Intro / win files, what they hold (spectrograms): Xiaoyu fu_s00 and fu_w00 hold no voice, only movement sounds; the
others mix both. Master Raven: voice at fr_s00 3.13-4.25 s, fr_s02 0.18-2.27, fr_s03 0.40-0.62 + 1.23-2.80, fr_w01
2.25-3.50 + 3.93-5.30; fr_s01, w00, w02 movement sounds only. A skin's replacement files must bring their own movement
sounds where the stock file has them.

## 14. Subtitles

### Subtitle files (intro / win lines)

`Binary/subtitles/<CODE>/<language>/<CODE>_sub.bin` (12 languages). Records: {u32 size, u32 start, u32 end, char
language[4] at `+0xC`, char name[..] at `+0x10`, char move name at `+0x24`, UTF-8 text at `+0x38`}. Start / end are
frames at 60 per second (they match the speech in the line's audio).

| Character | Lines (frames, text) |
|---|---|
| Julia | jl_s00 126-238 "Okay, here goes!"; jl_s01 41-172 "Here I come!"; jl_s02 170-396 "Stream is live! You ready?"; jl_w00 181-270 "Thank you, spirits."; jl_w01 53-348 "Stream's over! Whoops... See ya!"; jl_w02 269-418 "Don't forget to subscribe!". Her taunt has none |
| Josie (`MUT_sub.bin`) | s00 256-309 "I got this."; s01 130-214 "I gotta focus."; s02 2-134 "Oh, gosh..." + 188-315 "I'm getting nervous..."; w00 100-224 "I, I can't believe I won!"; w01 152-250 "I'm still ready to fight!"; w02 2-125 "Yeah!" + 129-225 "I did it!"; s03 "Quit following me!" |

| Address | What |
|---|---|
| `0x449CD0` | fn(manager `[0x34D5CE0]`, fighter, move name): checks the player's subtitle option, finds the move in the character's table, calls `0x448C60` per record |
| `0x448C60` | fn(manager + 8, text, start, end): start / end in frames (x 1/60 into the text object `0x44A4B0`) |

Changing a subtitle for one fighter (confirmed in game on intro + win pose): hook both; in `0x449CD0` note the
fighter, in `0x448C60` give other text / times. A skin with its own intro / win lines needs this, or the base's words
appear under them.

### Subtitles by number (Rage Arts)

Move property 0x829F, value = number << 16 | frames -> `0x2E48C0(_, fighter, &number, &frames)` -> `0x4493F0` -> text
key "str_battle_<number>" (texts in `Binary/list/story.bin`, section 19).

| Character | Numbers |
|---|---|
| Julia | 153 (start-up, 80 frames), 155, 154, 156 (after the hit, 90 frames each) |
| Master Raven | 93 "Can you handle this?" (60), 94 "Take that" (30), 95 "Die!" (90), 96 "Mission Complete" (90) |
| Josie | 90 "Get ready to fly!" (at frame 35 for 80), 91 "Take this!" (90), 92 "You're finished!" (90) |
| Xiaoyu | no 0x829F = no Rage Art subtitles |

## 15. Intro and win poses

### Which pose plays

The fighter is put on move alias 0x8000 (Julia: move 2239; Master Raven's is named `Fr_Direct`, Josie's `Ba_Direct`).
Its cancel list picks with requirements, in this order:

| Requirement | Meaning |
|---|---|
| 588 | "pose index is N": asks the subtitle interface's vtable `+0x370` = `0x136F130`, which always returns -1 - never true in this build |
| (win pose only) | button 1 / 2 / 3 held |
| 545 | chance: (fighter `+0x3B0` + a counter) % 3 == N |
| 546 | chance of 4 (Xiaoyu's intros) |
| 564 | the battle phase (8 = win pose, 34 = Customization) |
| 569 0 | the first round |
| 560 | Customization's own sequence (fighter `+0xCF4`) |
| 563 | `[0x34DF53C]`, set at the start of a battle from the battle type (jump table `0x260C14`, setter `0x701F40`): 2 = VS, 0 = Treasure Battle / Practice, 5 = battle type 8 |
| 223 44 | the opponent IS character 44 (Noctis; case `0x6F67EF` compares `+0xDC`) |

**Forcing a pose without touching the moveset:** answer requirement 588 for one fighter. Case code `0x6F88A5`: rsi =
fighter, edi = N, bl = answer, end `0x6F56E7`. 588 exists for all intros and win poses of Julia, Xiaoyu (five intros,
three wins), Master Raven and Josie.

Per character:
- Xiaoyu: fu_s00-s03 by 546; fu_s04 only with 563 == 5 (subtitle name `ep_xia_ita_001`); win poses as Julia, plus
  against character 44 only fu_w00 / w02. fu_w01 runs property 0x823F = 1 (case `0x71C28B` -> `0x75F6B0(opponent, 1)`:
  fighter `+8` = shown): the loser is in the picture too (partner move `fu_w01_y`).
- Master Raven: fr_s00-s02 by 545 (chance of 3); fr_s03 only with 563 == 5 (subtitle `ep_frv_dra_001`); fr_w00-w02 as
  Julia, no opponent rule, no 0x823F.
- Josie: mu_s00-s02 by 545 (chance of 3), mu_s02 also with 563 == 5; mu_s03 only by 588 (so never in the plain game;
  subtitle `ep_mut_pan_001`); wins mu_w00-w02 as Julia (hold 1 / 2 / 3, or 545); mu_w04 has no move.

### Timing facts

- While the intro scenes play, the battle phase (`0x34CD4E0 + 0x14`) reads 0, not 1 (phase 1 came 3.2 s after a scene
  face clip started). A scene face clip can stop before the intro's last shot: hold per-intro effects for the whole
  move (fighter `+0x350`), not for the clip.
- A moveset put on a fighter as battle phase 0 begins plays ITS intro (confirmed in game): the game puts the fighter
  on alias 0x8000 only later in phase 0, so the new moveset's intro list (and its random choice) is used. Phase 0
  begins from -99 (first fight), 21 (Practice -> Versus), 8 (rematch) or 4 (quit mid-fight). A swap at phase 1 is too
  late for P1's intro.

### Intro camera for a taller skin (confirmed in game)

Lifting only the final view `0x34DE4F0` changes nothing in a normal intro. EVERY view the setter `0x6E2030` writes
during the scene has to go up (eye and look-at together), except `0x34DE6F0` (the smoothed battle camera follows its
own last value) and views that are copies of one already lifted (same eye + look-at). Example: a skin whose head is
7 cm above the base's needed 100 mm (7 cm still framed too low), applied from its scene face clip until the move
changes. The scene camera's own data was not found in the paks (`DramaData/CurveData/<code>/<pose>` holds only a
depth-of-field curve, `DramaDOFCurve`). More on scenes: 09-custom-scenes-intros-win-poses.md.

## 16. Facial animation

### Players and tables

- Face player = fighter `+0x20`: `+8` fighter, `+0x10` the character's face clip table (motbin `+0x2A0`), `+0x18` a
  second table (motbin `+0x2A8`), `+0x20` clip index (bit 14 = second table), `+0x24` float tick, `+0x2C` on. Hand
  animation: the same kind of player at fighter `+0x28` / `+0x30`.
- Table = "MOTA": `+0xC` count, `+0x14` u32 offsets. On disk in `<chr>mot.bin`, big-endian.
- Voice record n plays clip n + 1 of the first table.
- Property 0x84C2 (value = clip) starts a scene clip. A value with bit 14 = the second table. Rage Art voice cues come
  without a face, so nothing else moves the face there.

| Character | First table | Scene clips |
|---|---|---|
| Julia | 41 clips, 0x64 format, 90 channels; voice clips 1-0x1C | in the first table (0x21-0x28): 0x21 Rage Art start-up (183 ticks), 0x22 Rage Art after the hit (470), 0x24 jl_s01 (240). Second table: 0 clips |
| Xiaoyu | 33 clips; clip 0 = 1751 ticks of expressions (idle face, blinks in it) | second table 0x4000-0x4009 (fu_s03 = 0x4005). It is empty in `xiamot.bin` on disk and has 10 clips in the running game, little-endian |
| Master Raven | 25 clips; clip 0 = 1733 ticks of expressions; KO01 / 02 = 0x11 / 0x12 (71 / 141 ticks), org01-06 = 0x13-0x18 (21) | all in the second table: Rage Art start-up 0x4000 from move frame 35, after-hit 0x4001 from 432, fr_s00-fr_w02 = 0x4002-0x4008 (fr_s03 = 0x4005). A Rage Art voice cue at move frame N = scene tick N - 35 |

### Sampling: `0x767E30`

`0x767E30(anim object, float4 out[90])` = the face of the current tick (`0x749170(table, index)` gets the clip,
`0x73EA30(clip, out, tick, 0)` samples it; returns the channel count; anim object vtable `+0x30` = its fighter).
16 bytes per channel; 45 joints, even channel = translation (0.1 cm, w 1), odd = quaternion.

| Joint index | Part |
|---|---|
| 0-2 / 3-5 | L / R brow |
| 6 / 7 | eye corners |
| 8-21 | eyes and lids (8 / 11 upper lid L / R, 14 / 15 eyeball, 16 / 19 lower lid) |
| 22 | L cheek |
| 23 / 24 | L nose |
| 25 | L Chobo |
| 26-29 | the same, R |
| 30 / 31 / 32 | upper lip L / R / M |
| 33 | jaw |
| 34 / 35 / 36 | lower lip L / R / M (on the jaw) |
| 37 / 38 | mouth corners (on the jaw) |
| 39 -> 40 | tongue |
| 41-44 | not face |

Axes are relative to `Head`: forward, left, up, in 0.1 cm x the head's scale; rotation (90, 0, 90) = the reference
pose.

### Own words on a stock clip (confirmed in game)

A scene clip's lips belong to that scene's stock line. For other words: after `0x767E30`, replace the cheek + mouth
joints (22, 26, 30-40) by a blend of mouth shapes sampled from the character's own clips, weighted by a key timeline;
eyes and brows stay. Shapes on Julia (clip, tick): shut 0x21 0, pressed "m" 0x24 74, "ah" 0x21 56, "eh" 0x22 154,
shout 0x22 124, laugh 0x22 326, smile 0x22 267.

Reading words off a sound for the timeline: share of energy below 450 Hz > 80 % = m / n; above 4 kHz = k / t / s;
450-1200 Hz = open vowels.

## 17. Eyeballs and lids

From files + offline render; the lid-pivot method below is a candidate (not confirmed in game).

- At rest Julia's upper lids are turned about 6-7 degrees down, Xiaoyu's 0 (= as modelled). Peak of a blink: Julia 53,
  Xiaoyu 80 degrees; meanwhile the lid's joint moves outward / forward / down by (0.07, 0.19, 0.03) cm on Julia,
  (0.40, 0.95, 0.14) on Xiaoyu, so that the lid clears the eyeball.
- Eyeball radius: Julia 1.67 cm, Xiaoyu 1.82 (shine shell + 0.02 / + 0.04). A skin's lids only fit a ball of its own
  size and place.
- Lids of the XPS model family follow the lid joint with about half the weight.
- A lid that turns about a point behind its eyeball dips into it (one skin: the base's lid joints are 0.7 cm behind
  the skin's eyes). Candidate way out without touching the animation: place the lid joint lower in the mesh's own
  reference pose by h. Vertices with part weight w then move by an extra w (1 - w) (R - 1) (0, 0, h) while the lid
  turns: forward and down; the resting pose is solved back so that nothing shows there. Tried offline with h = 3 cm; in
  the game the simpler face (without it) was preferred for that skin.

## 18. Reusing animations converted from an older game

Offline result (Blender + numpy); not confirmed in game. Source: intro / win pose / idle animations converted from an
older game, for a skin on Josie (BRU).

- **Body = no conversion.** The source data stores move animations as raw floats in exactly Tekken 7's 23-channel
  layout and convention: movement, root position, unused, then local Euler rotations (Rz Ry Rx, replacing the rest
  rotation) of BASE, Spine1, Hip, unused, Neck, Head, R shoulder / arm / elbow / hand, L ..., R hip / knee / foot,
  L .... Played as they are on the community Tekken 7 Blender mannequin (kiloutre's) they land within the two rigs' rest
  differences (segment directions mean 2 deg, max 6 = feet and palms, the same as at rest).
- Only the positions are scaled: base character's hip height over the source character's (here 111.5 cm / 115.0 =
  0.9696). Beware of a skeleton scale carried by exported FBX / live values (1.02 here).
- **Fingers:** the source has 15 bones a hand (thumb, four fingers, joints 3 -> 1 from the knuckle, the little finger
  on its own palm bone), Tekken 7 has 19. Retarget in Blender relative to each hand (palm bones FingerBase / Middle /
  Ring stay at rest); export with the community hand exporters.
- **Face:** different rigs. Source: 40 bones in the head's frame (x left, y up, z forward), several cheek bones, no lid
  tips, eye corners or Chobo, lips on the head. Tekken 7: 43 bones, channel order as in section 16 (checked to 5 mm on
  Josie); head frame x forward, y left, z up; head-level bones rest at Euler (90, 0, 90); lower lip, mouth corners and
  tongue hang on the jaw. Convert each mapped bone's CHANGE from the source's neutral face (idle frame 1), in the
  head's frame, positions x the faces' size ratio (0.98), and put it on the base's neutral (its first face clip's first
  frame). Cheek and Chobo take the source cheek bones nearest by position. Channels 86-89 and the channel kinds are
  copied from the base's own face clip (kind 3 for 86-89; the community exporter's header writes 0xB for 86).
- Compressed (0x64) clips store rotations as axis-angle triplets, not Euler: decode before comparing with 0xC8 values.
- An idle "as seen in the game" (recorded live) = the stored idle plus the game's aim on chest, neck and head; hips,
  arms and legs are the stored values. If Tekken 7 adds its own aim on top, the stored idle may be the right source
  (candidate).

Pitfall: check a converted face clip's last frame - one clip's last frame jumped 10 mm (upper lip and cheeks; all
other steps under 3.5 mm) and had to be cut.

## 19. Related file formats: moveset, move list, story texts

- **Moveset on disk**: `TekkenGame/Content/Binary/mothead/bin/<code>mot.bin` = the character's moveset as the game
  loads it: header, table pairs {u64 offset, u64 count} from `+0x150` in the known order (reactions, requirement,
  hitCondition ..), everything relative to file offset 0x2E8, references between tables as row numbers. Julia's file
  equals the moveset extracted from memory by the community extractor (moves, properties, voice clips). No extraction
  from the running game is needed to read a moveset. Face clip tables at `+0x2A0` / `+0x2A8` (section 16).
- **Cancels**: a command 0x800B opens a group (its move field = first row of the groupCancel table, ended by 0x800C);
  most moves' inputs from standing are only there.
- **Move list**: `mothead/movelist/<code>.mvl` ("MVLT"): u32 [2] = number of records, [5] = their offset, 372 bytes
  each, starting with 16 u32 offsets (from 0x20) of UTF-8 texts: 0 name jp, 1 name en, 4 command. Command icons are
  U+E000 + n: 0-7 = d/b, d, d/f, b, f, u/b, u, u/f; 0x15 = 1, 0x16 = 2, 0x18 = 3, 0x1C = 4, 0x17 = 1+2, 0x20 = 3+4,
  0x19 = 1+3, 0x1E = 2+4.
- **Rage Art subtitle texts**: `Binary/list/story.bin`, a table of u64 offsets: key `str_battle_NNN` (three digits),
  then jp, en, pt, es ..; an offset may point to a text used by another key.

## 20. How the game ends: exit paths and a result-screen hang

Useful when a mod logs scene requests and the process exit.

| Seen | Meaning |
|---|---|
| scene request 12 from `0x3ECEE5`, exit through `0x241A26` | the window was told to close. WM_CLOSE and Alt+F4 are the only things that set the flag (`+0x2B2` of the window object, set at `0x86ECF7` in the message handler `0x86E460`) which the main loop `0x3ECDF0` reads every frame. A plain `taskkill` without /F gives exactly this |
| scene request 12 from `0x3E2241` | quit chosen in the main menu |
| exit through `0x881929` | a crash on another thread than the game thread (the guarded thread start's handler) |

- `0x5463D0(task, frames)` = every wait of a game task; a hook there sees the waiting place as its return address.
- A damaged mod pak is a likely source of the worker-thread exit (`0x881929`): packages are read on a loading thread.
  Check every pak in `~mods` against its stored SHA-1 / zlib data. One real case: a multi-MB hole of zeros over the end
  of one texture and the entry header of the next.

**Hang when the window is closed on an offline result screen** (fixed; confirmed in game). Seen on Treasure-type result
menus and the normal VS result window: scene request 12 arrives, the process never exits (black screen or loading
icon).
- The main loop `0x3ECDF0` destroys the scene (destructor `0x3EF9A0` aborts the fight flow `[0x34D5B90]` with
  `0x3FB100`: `+0x9A` = 1), then waits in `0x3FC380` while the flow runs (`+0x91`, until `+0x96`), then in `0x4D8C30`.
- The flow's result steps stop waiting for the player's answer on `+0x9A` (`0x53D230` Treasure, `0x30F6F0` VS), but
  `0x3FB1E0` (Treasure, at `0x3FB2F9`) and `0x3FA310` (VS, at `0x3FA482`) then look at `+0x97` ("leave the fight")
  only, where the other steps look at both. The missing answer is 0 = "play again" (Treasure: stage reload `0x3F8600`
  -> `0x422060`). The exact place it gets stuck was not seen.
- Fix: set flow `+0x97` = 1 at the close request itself (scene request 12) while a result window is up. All result
  screens then exit in about 1 s. Setting it later (at the start of the wait) changes nothing.
- Not the cause: the result windows' abort bytes (`[0x34D6C00]+0x33`, `[0x34D68E0]+0x35`, set by `0x3E84B0`) - the
  window is already gone 3 ms after the request.
