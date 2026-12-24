// v2.0 W7 special skins: WHAT each skin is (2026-12-17). How they work is skins.hpp, which has no name, id or number of a
// single skin any more. A new skin = its data here, one entry in kSkins, its pak in t7ghost\skins\. Where to find every value for a
// new base character: the research notes (docs/research) 15.20.
// Rules the code relies on (checked below): one skin per base character, no item id / reward / note key twice.
// Parts that do not exist yet stay empty: voice = nullptr (the base character's voice and subtitles), mouth = nullptr (the
// base's Rage Art face), ui_code = nullptr (the base's name and portraits), pose_intro / pose_win = -1 (the game's choice).
#pragma once // (std::span: <span> is included at the top of main.cpp)
namespace skins {

struct VoicePick { const wchar_t *event; int lines; }; // one at random: <event>, <event>_2 .. (= the skin module's picks)
struct SubLine { const char *move, *text; uint32_t from, to; }; // frames
struct Voice // an own Wwise bank in the pak (tools/w7sk/voicebank.py) with an event "<prefix><event>" for every event of the base's it replaces
{
	const wchar_t *bank, *prefix;
	std::span<const wchar_t *const> events;  // what the base character's voice events start with
	const wchar_t *call;                     // the announcer's name call
	std::span<const VoicePick> picks;
	std::span<const SubLine> subs;           // intro and win pose lines, by move name
	std::span<const char *const> sub_poses;  // moves that start so and have no line above: no words at all
	const SubLine *sub_rage;                 // the Rage Art's start-up line, shown for number rage_first
	int rage_first, rage_last;               // the base's Rage Art subtitle numbers (property 0x829F); the others of them: no text. 0, -1 = none
};
struct MouthFrame { int clip; float tick; };                      // a mouth shape = one tick of a clip of the base's
struct MouthKey { short tick; uint8_t shape, percent; };          // shape = index into the shapes (0 = shut); percent = how far from shut to it
constexpr int kMouthShapesMax = 12;
struct MouthScene { int clip; std::span<const MouthKey> keys; };  // clip = the value of the scene's property 0x84C2; | 0x4000 = the character's second face table
struct Mouth { std::span<const MouthFrame> shapes; std::span<const MouthScene> scenes; }; // Rage Art, intro .. (the research notes 15.18)
struct Lengths // a body of other bone lengths than the base's: a bone's distance from its parent x f, only in what is drawn (skins.hpp "bone lengths")
{
	const char *mesh_of, *mesh; // every mesh of the skin: what its name starts with, what it ends with
	float f[22];                // by body slot (the research notes 18.4) = LENGTHS in the skin's tools/w7sk/skin_*.py, the two must agree
	float scale = 1.0f;         // the whole figure x this from the floor, lengths on top (= SCALE in the skin's tools; Bruce 2026-12-19)
};
// a scene of the skin's own (Bruce 2026-12-19, his Win Pose 4 from Tekken 6): while the base's scene with this face clip plays (offline battles only),
// the fighter plays the skin's files instead - body + fingers, face, camera (t7ghost\skins\<dir>\<name>.bin, _HandL / _HandR, _Face, _Cam; made by
// tools/w7sk/t6anim.py). skins.hpp "own scenes".
struct OwnScene
{
	int clip;                    // the base's scene face clip (property 0x84C2) that marks the scene
	const wchar_t *dir, *name;
	float cam_scale;             // camera positions x this (the skin's drawn size over the source's)
	float drawn_k;               // the drawn root's height over the file's root height on a floor at 0 (the base's motion scale; for the floor height)
	int base_cam = -1;           // the base scene's camera (0x8435's entry in camera bank 2): not started for an intro of the skin's own (skins.hpp hold_prop)
};

// an idle stance of the skin's own (Bruce 2026-12-19/20): the base's stance move in the fighter's own moveset plays these files instead, offline
// (t7ghost\skins\<dir>\<name>.bin + _HandL / _HandR; skins.hpp "own idle")
struct OwnIdle
{
	const wchar_t *dir, *name, *other; // name = the default; other = the alternative version (F1 dev switch)
	struct Also { int move, frames; } also[2] = {}; // other moves of the base that play its stance animation: the idle too (length kept; checked by it)
	int custom = 0;           // the base's Customization preview move (it loops into itself): the idle while the skin's item is on the preview (skins.hpp cusidle)
};

// a Rage Art of another character for the skin (Bruce 2026-12-20: Fahkumram's), offline: rows `from` of <code>mot.bin in the player's own game folder
// (TekkenGame\Content\Binary\mothead\bin, loose and unencrypted; its Rage Art animations are in that file) are put over the base's rows `to` (skins.hpp "own rage art")
struct OwnRage
{
	const wchar_t *code;      // the other character's file code (nsc = Fahkumram)
	int from[8], to[8];       // its eight Rage Art rows -> the base's eight (the same order: 00, 01, 02, _nRv, _nRv2, _nRv3, _n, _y)
	uint32_t cam[2];          // the base's camera values for 0x8439 / 0x843A: used when his own camera list cannot be put in (skins.hpp rage::camera)
	int start_lift_mm = 0;    // the start-up camera (0x8439 / 0x843A) up (+) or down (-) by this, eye and look-at together (rage::view_lift)
};

// a move of the base that plays another animation of its own moveset (Bruce 2026-12-20: Paul's ki charge), offline: the row `row` (named `name`) gets the
// animation and length of the row `anim_of` (named `anim_name`) and, when given, these frames for its spark effects (property 0x802e, in order); every
// other property stays the base's (voice, the ki charge state). skins.hpp "own move animation"
struct OwnAnim
{
	int row;
	const char *name;
	int anim_of;
	const char *anim_name;
	struct Fx { uint32_t frame, value; } fx[8];
	int nfx;
};

struct Skin
{
	int ch;                            // the base character
	const char *name, *base;           // for the log and F1
	const wchar_t *pak;
	int reward;                        // the machine's reward that unlocks it (1-based index into unlocks.hpp kMachine; 2026-12-20 order)
	const char *note_key;              // progress.txt: the outfits saved with it, "slot:checksum,.."; never change one that was released
	// the Full Body item
	uint32_t item, item_template;      // base character x 10000 + 9001; a Full Body item of the base's with a name key of its own
	const char *item_name, *item_key, *item_text;
	uint32_t def_upper, def_lower;     // the base's default 1P outfit = what is saved
	// files that come with the body: what the base's own names start with, the skin's names
	const char *hair_of, *hair, *face;
	const char *face_bare = nullptr;   // the skin has glasses of its own: its face without them, for when a glasses item is worn
	const char *hat_of, *hat_end;      // "<hat_of><hat>" -> "<hat_of><hat><hat_end>"
	std::span<const char *const> hats;
	const char *gla_of = nullptr;      // glasses made for the skin's face (Bruce, 2026-12-19): "<gla_of><item>" -> "<gla_of><item><hat_end>" for those listed
	std::span<const char *const> glasses = {};
	// pictures: <KIND>_<ui_base> -> <KIND>_<ui_code>
	const char *ui_base, *ui_code;
	bool ui_names_only = false;        // only the name pictures are the skin's (lifebar L / R, Character Select); portraits stay the base's until the skin has its own (Bruce 2026-12-19)
	const Voice *voice;
	const Mouth *mouth;
	int pose_intro, pose_win;          // condition 588's answer (the research notes 15.17)
	int pose_win_not = -1, pose_win_alone = -1; // pose_win shows the loser too: against this character, and the machine, pose_win_alone plays
	int pose_intro2 = -1;              // a second intro: one of the two at random
	bool mouth_rest = false;           // his mouth shut (the mouth's shape 0) while the face plays no line: the base's expression clip 0 or none
	int lift_clip = 0, lift_mm = 0;    // a taller skin: while this scene face clip plays in the intro, close shots go up by lift_mm (skins.hpp intro_view)
	const Lengths *lengths = nullptr;  // nullptr = the base's
	const OwnScene *win_scene = nullptr; // the win pose (pose_win's) played from the skin's own files, offline
	const OwnScene *intro_scene = nullptr; // the intro (pose_intro's) the same way
	const OwnIdle *idle = nullptr;     // the stance's animation, offline
	const OwnRage *rage = nullptr;     // a Rage Art of another character, offline
	const OwnAnim *own_anim = nullptr; // a move playing another animation of the base's moveset, offline
	int warmup_round1 = -1;            // >= 0: the only warmup it plays = this situation of the base's (0 Round1, 1 Up, 2 Down, 3 Final), in round 1 only, no add-ons
};

namespace michelle { // over Julia (49), finished 2026-12-17
// Julia's hats bring her default hair with them (DependencyMesh): the skin's pak has a copy of each with Michelle's hair
// fitted under it (tools/w7sk/hats.py). Any other hat (another mod's) stays what it is.
constexpr const char *kHats[] = { "10gallon", "baby_hat", "bandana", "bret", "cap", "casquette", "felthat", "hachimaki", "hachimaki_s",
	"hall_hat", "head_dress", "hunting", "kingcrown", "knitcap", "korea_cap", "nature", "nature_silver", "officerscap", "onimask",
	"panda_hat", "roger_hat", "santa_hat", "silkhat", "tiara", "tiara_bunny", "tiara_kitten", "witch_hat", "yamasa_f", "yamasa_m" };
constexpr const wchar_t *kEvents[] = { L"_s_jul_", L"jl_" };
constexpr VoicePick kPicks[] = { { L"_s_jul_atck_s03", 4 }, { L"_s_jul_dmg_s03", 2 } };
constexpr SubLine kSubs[] = { { "jl_s01", "Don't forget about me!", 27, 150 }, { "jl_w00", "You have my thanks.", 170, 264 } };
constexpr const char *kSubPoses[] = { "jl_s", "jl_w" };
constexpr SubLine kSubRage = { nullptr, "Come and get it!", 0, 80 }; // 153 = the start-up; 155 / 154 / 156 = after the hit, where she only shouts and giggles
constexpr Voice kVoice = { L"AkBankVoiceJUL_SK1", L"jul_sk1_", kEvents, L"syvo_name_jul", kPicks, kSubs, kSubPoses, &kSubRage, 153, 156 };
// times = clip ticks, read off her lines' loudness; tools/w7sk/lipsync.py shows both and draws the result
enum : uint8_t { mShut, mPress, mAh, mEh, mShout, mLaugh, mSmile };
constexpr MouthFrame kShapes[] = { { 0x21, 0 }, { 0x24, 74 }, { 0x21, 56 }, { 0x22, 154 }, { 0x22, 124 }, { 0x22, 326 }, { 0x22, 267 } };
constexpr MouthKey kStart[] = { // "Come and get it!" from 10, a shout from 118 (only when the Rage Art does not connect)
	{ 10, mShut, 0 }, { 11, mEh, 30 }, { 14, mAh, 50 }, { 17, mAh, 90 }, { 20, mAh, 55 }, { 22, mPress, 85 }, { 27, mPress, 70 }, { 29, mEh, 22 }, { 33, mEh, 20 },
	{ 36, mEh, 40 }, { 39, mEh, 90 }, { 41, mEh, 85 }, { 44, mEh, 50 }, { 47, mEh, 42 }, { 50, mEh, 28 }, { 57, mEh, 28 }, { 61, mEh, 22 }, { 66, mShut, 0 },
	{ 118, mShut, 0 }, { 120, mAh, 25 }, { 122, mAh, 80 }, { 125, mAh, 62 }, { 131, mAh, 65 }, { 134, mAh, 30 }, { 139, mShut, 0 } };
constexpr MouthKey kHit[] = { // a short shout from 20, the long one from 65, a shout from 210, the giggle from 365
	{ 20, mShut, 0 }, { 22, mAh, 50 }, { 23, mAh, 65 }, { 25, mAh, 30 }, { 29, mShut, 0 },
	{ 65, mShut, 0 }, { 68, mEh, 22 }, { 80, mEh, 28 }, { 89, mEh, 48 }, { 93, mEh, 10 }, { 96, mShut, 0 }, { 99, mShut, 0 }, { 102, mShout, 65 }, { 109, mShout, 75 },
	{ 115, mShout, 100 }, { 118, mShout, 80 }, { 122, mShout, 55 }, { 126, mShout, 32 }, { 129, mEh, 12 }, { 133, mShut, 0 },
	{ 210, mShut, 0 }, { 212, mAh, 35 }, { 214, mAh, 85 }, { 218, mAh, 62 }, { 222, mAh, 68 }, { 225, mAh, 30 }, { 230, mShut, 0 },
	{ 340, mShut, 0 }, { 355, mSmile, 85 }, { 371, mSmile, 100 }, { 374, mLaugh, 70 }, { 376, mLaugh, 72 }, { 378, mSmile, 90 }, { 380, mSmile, 90 }, { 382, mLaugh, 65 },
	{ 385, mLaugh, 50 }, { 390, mLaugh, 30 }, { 394, mSmile, 100 }, { 435, mSmile, 85 }, { 452, mShut, 0 } };
constexpr MouthScene kScenes[] = { { 0x21, kStart }, { 0x22, kHit } }; // the Rage Art's start-up, after the hit
constexpr Mouth kMouth = { kShapes, kScenes };
} // namespace michelle

// miharu: over Xiaoyu (5), started 2026-12-17. Her taunts and Rage Art have shouts only, as Xiaoyu's. Her cap is part of her hair: every hat brings
// hair without it (tools/w7sk/hats.py, crown.py).
namespace miharu {
constexpr const char *kHats[] = {
	"10gallon", "baby_hat", "bandana", "bret", "cap", "casquette", "felthat", "hachimaki", "hachimaki_s", "hall_hat", "head_dress",
	"hunting", "kingcrown", "knitcap", "korea_cap", "magica", "officerscap", "onimask", "panda", "panda_a", "panda_b", "panda_hat",
	"roger_hat", "santa_hat", "silkhat", "tiara", "tiara_bunny", "tiara_kitten", "witch_hat", "yamasa_f", "yamasa_m" };
constexpr const wchar_t *kEvents[] = { L"_s_lin_", L"fu_" };
constexpr SubLine kSubs[] = { { "fu_s03", "Huh? Me?! Really?", 54, 160 }, { "fu_w01", "No way, no way, no way! There's no way I can do this!", 70, 232 } };
constexpr const char *kSubPoses[] = { "fu_s", "fu_w" };
constexpr Voice kVoice = { L"AkBankVoiceXIA_SK1", L"xia_sk1_", kEvents, L"syvo_name_xia", {}, kSubs, kSubPoses, nullptr, 0, -1 }; // her Rage Art has no subtitles
enum : uint8_t { mShut, mAh, mEh, mEe, mRound };
constexpr MouthFrame kShapes[] = { { 0x05, 0 }, { 0x4001, 60 }, { 0x4005, 124 }, { 0x4003, 60 }, { 0x4005, 116 } };
constexpr MouthKey kIntro[] = { // fu_s03: "Huh?" 56-67, "Me?!" 94-110 (the m = shut), "Really?" 114-148; Xiaoyu's own mouth stays shut until 85
	{ 52, mShut, 0 }, { 55, mAh, 35 }, { 58, mAh, 85 }, { 63, mAh, 70 }, { 66, mAh, 35 }, { 71, mShut, 0 },
	{ 103, mShut, 0 }, { 106, mEe, 75 }, { 109, mEe, 90 }, { 112, mRound, 55 }, { 115, mRound, 95 }, { 118, mEh, 85 }, { 121, mEh, 90 }, { 124, mEh, 35 },
	{ 128, mEe, 90 }, { 132, mEe, 55 }, { 138, mEe, 85 }, { 145, mEe, 70 }, { 150, mEe, 25 }, { 155, mShut, 0 } };
constexpr MouthScene kScenes[] = { { 0x4005, kIntro } };
constexpr Mouth kMouth = { kShapes, kScenes };
} // namespace miharu

// raven: over Master Raven (29), started 2026-12-17. A man on a woman's skeleton: legs and hips are the same to the millimetre, the upper body
// has his own lengths (the author's choice). Cropped hair: the same under every hat; her own head piece (1p ..) does not show on him.
namespace raven {
constexpr const char *kHats[] = {
	"10gallon", "1p_cus", "1p_c1", "2p", "gold", "baby_hat", "bandana", "bret", "cap", "casquette", "felthat", "hachimaki", "hachimaki_s", "hall_hat",
	"head_dress", "hunting", "kingcrown", "knitcap", "korea_cap", "officerscap", "onimask", "panda_hat", "roger_hat", "santa_hat", "silkhat",
	"tiara", "tiara_bunny", "tiara_kitten", "witch_hat", "yamasa_f", "yamasa_m" };
constexpr Lengths kLengths = { "SK_CH_frv_", "_raven", { 1, 1, 1.0753f /* Spine2 */, 1, 1.2411f /* Neck */, 1,
	1.0754f, 1.5640f, 1.1134f, 0.9488f /* right shoulder, arm, forearm, hand */, 1.0754f, 1.5640f, 1.1134f, 0.9488f /* left */, 1, 1, 1, 1, 1, 1, 1, 1 } };
// his voice (2026-12-18): Raven's TTT2 lines. Her Rage Art speaks four lines (subtitles 93-96); his are shouts or silence there, so none of her texts
constexpr const wchar_t *kEvents[] = { L"frv_", L"fr_" };
constexpr VoicePick kPicks[] = { { L"frv_dmg_s05", 2 }, { L"frv_dmg_l01", 2 } };
constexpr SubLine kSubs[] = { { "fr_s02", "Target acquired.", 58, 140 } };
constexpr const char *kSubPoses[] = { "fr_s00", "fr_s03", "fr_w01" }; // silent for him: no words of hers either
constexpr Voice kVoice = { L"AkBankVoiceFRV_SK1", L"frv_sk1_", kEvents, L"syvo_name_frv", kPicks, kSubs, kSubPoses, nullptr, 93, 96 };
// mouth (2026-12-18). Shapes from her own face clips (first table; tools/w7sk/lipsync.py draws them on him). Her scene clips are in the second table
// (0x4000 = Rage Art start-up from move frame 35, 0x4004 = fr_s02); her voice slots' own clips are record + 1 (records counted in id order):
// 0x13 org01, 0x14 org02, 0x17 org05, 0x18 org06 = 21 ticks each, with an open mouth. Her words are gone for him, so all of these get his.
enum : uint8_t { mShut, mAh, mRound, mEh, mShout };
constexpr MouthFrame kShapes[] = { { 0x00, 600 }, { 0x18, 8 }, { 0x13, 8 }, { 0x09, 10 }, { 0x07, 12 } };
constexpr MouthKey kIntro[] = { // fr_s02 "Target acquired.": T 61, "ar" 64-72, g 73-77, "et" 78-83, (t) "ac" 93-96, "quired" 97-112, d to 127
	{ 59, mShut, 0 }, { 61, mEh, 35 }, { 63, mEh, 45 }, { 65, mAh, 90 }, { 68, mAh, 80 }, { 72, mAh, 65 }, { 75, mEh, 20 }, { 78, mEh, 55 }, { 81, mEh, 70 },
	{ 84, mEh, 25 }, { 87, mShut, 0 }, { 92, mShut, 0 }, { 94, mAh, 55 }, { 96, mAh, 85 }, { 99, mRound, 70 }, { 103, mRound, 55 }, { 107, mAh, 45 },
	{ 112, mAh, 30 }, { 117, mEh, 20 }, { 122, mEh, 12 }, { 127, mShut, 0 } };
constexpr MouthKey kStart[] = { // Rage Art start-up: her "Can you handle this?" is silent for him; his shout (org01) from move frame 105 = tick 70
	{ 0, mShut, 0 }, { 79, mShut, 0 }, { 83, mAh, 25 }, { 87, mShout, 70 }, { 90, mShout, 100 }, { 95, mShout, 85 }, { 99, mAh, 50 }, { 103, mAh, 25 },
	{ 108, mShut, 0 } };
constexpr MouthKey kOrg1[] = { // his org01 shout on her 21-tick slot clip (the loud part comes at 18)
	{ 0, mShut, 0 }, { 8, mShut, 0 }, { 13, mAh, 30 }, { 17, mShout, 75 }, { 20, mShout, 100 } };
constexpr MouthKey kOrg2[] = { // his org02 shout (also 1,1,4 and others), loud from 16
	{ 0, mShut, 0 }, { 6, mAh, 20 }, { 12, mAh, 40 }, { 16, mShout, 80 }, { 19, mShout, 100 } };
constexpr MouthKey kSilent[] = { { 0, mShut, 0 } }; // org05 / org06: silent for him
constexpr MouthScene kScenes[] = { { 0x4004, kIntro }, { 0x4000, kStart }, { 0x13, kOrg1 }, { 0x14, kOrg2 }, { 0x17, kSilent }, { 0x18, kSilent } };
constexpr Mouth kMouth = { kShapes, kScenes };
} // namespace raven

// bruce: over Josie (24), started 2026-12-19. His skeleton is hers x 1.0556 from the floor up, with a longer neck and much wider shoulders: his own
// size (the author's choice), the whole figure grown from the floor. His own portraits and TTT2 voice since 2026-12-19.
namespace bruce {
constexpr Lengths kLengths = { "SK_CH_mut_", "_bruce", { 1, 1, 1, 1, 1.0592f /* Neck */, 1,
	1, 2.2223f, 1.0633f, 1.0391f /* right shoulder, arm, forearm, hand */, 1, 2.2223f, 1.0633f, 1.0391f /* left */, 1, 1, 1, 1, 1, 1, 1, 1 }, 1.0556f };
// Josie's hats bring no hair on him (his mohawk and topknot go under a hat, the author's answer 3); her own head piece (1p, 2p and their colours:
// ribbon, earrings, her hair) is an empty one with HIS hair. Her glasses: copies moved onto his face (tools/w7sk/skin_bruce.py GLASSES)
constexpr const char *kHats[] = { "10gallon", "1p", "1p_c1", "1p_c2", "1p_cus", "2p", "baby_hat", "bandana", "bret", "cap", "casquette", "felthat",
	"hachimaki", "hachimaki_s", "hall_hat", "head_dress", "hunting", "kingcrown", "knitcap", "korea_cap", "officerscap", "onimask", "panda_hat", "riders",
	"riders_c1", "riders_c2", "roger_hat", "santa_hat", "silkhat", "tiara", "tiara_bunny", "tiara_kitten", "tiara_sampa", "witch_hat", "yamasa_f", "yamasa_m" };
constexpr const char *kGlasses[] = { "3d", "blind", "blow", "celeb", "celeb_big_huge", "cell_boston", "cell_oval", "cell_sq", "cell_sq_sungl", "club",
	"count", "eyes", "metal_oval", "nose", "polycarbonate", "retro", "rimless", "round", "round_sunglass", "shinframe", "shootingglass", "snorkel",
	"sports_blow", "sports_rimless", "star", "teardrop", "teeneyes", "venetian", "vortex", "wellington", "wellington_sungl" };
// his voice (2026-12-19): his TTT2 lines (the author's voice_map PROPOSED.txt), her three Rage Art phrases (subtitles 90-92) silent for him, so none of
// her texts; offline he plays mu_s00 / mu_w01 with his own Intro B / Win Pose 4 lines (from the BRUCE ANIMATIONS audio); none of her
// pose texts shows under him
constexpr const wchar_t *kEvents[] = { L"mut_", L"mu_" };
constexpr VoicePick kPicks[] = { { L"mut_atk_s04", 3 }, { L"mut_dmg_s03", 2 }, { L"mut_dmg_m04", 3 } };
constexpr const char *kSubPoses[] = { "mu_s", "mu_w" };
constexpr SubLine kSubs[] = { { "mu_s00", "I'm your worst nightmare.", 100, 260 } }; // Intro B: his words (the author, 2026-12-19) at move frames 106-256; his win pose has grunts only
constexpr Voice kVoice = { L"AkBankVoiceMUT_SK1", L"mut_sk1_", kEvents, L"syvo_name_mut", kPicks, kSubs, kSubPoses, nullptr, 90, 92 };
// mouth (2026-12-19): shapes from her own clips (first table, drawn on him with tools/w7sk/lipsync.py); her voice slots' clips are record + 1 (records in id
// order): 0x16 org02, 0x17 org03, 0x18 org04 (silent for him), 0x19 org05 (31 ticks: his long shout, placed at her line's start 0.36 s); her pose clips are
// in the second table (0x4003 = mu_s00, 0x4008 = mu_w01, from the pose's first frame). Keys from his lines' loudness (build/tmp/jv/mkkeys.py), until his
// recorded face animation takes over in the intro and win pose (the author's choice)
enum : uint8_t { mShut, mAh, mEh, mShout, mRound };
constexpr MouthFrame kShapes[] = { { 0x00, 0 }, { 0x16, 96 }, { 0x16, 42 }, { 0x13, 30 }, { 0x16, 60 } };
constexpr MouthKey kIntro[] = { // Intro B (ba_s01): words at move frames 75-86 and 106-256
	{ 0, mShut, 0 }, { 72, mAh, 49 }, { 75, mAh, 51 }, { 78, mAh, 52 }, { 81, mShut, 0 }, { 84, mAh, 50 }, { 87, mShut, 0 }, { 105, mAh, 92 }, { 108, mAh, 70 },
	{ 111, mAh, 68 }, { 114, mAh, 67 }, { 117, mAh, 57 }, { 120, mRound, 31 }, { 123, mRound, 48 }, { 126, mRound, 82 }, { 129, mRound, 88 }, { 132, mRound, 63 }, { 135, mRound, 46 },
	{ 138, mRound, 38 }, { 141, mRound, 36 }, { 144, mRound, 30 }, { 147, mRound, 40 }, { 150, mRound, 39 }, { 153, mAh, 74 }, { 156, mAh, 67 }, { 159, mAh, 60 }, { 162, mAh, 60 },
	{ 165, mEh, 73 }, { 168, mEh, 64 }, { 171, mEh, 54 }, { 174, mShut, 0 }, { 177, mEh, 26 }, { 180, mRound, 19 }, { 183, mRound, 26 }, { 186, mRound, 46 }, { 189, mRound, 82 },
	{ 192, mRound, 90 }, { 195, mShout, 97 }, { 198, mShout, 84 }, { 201, mAh, 77 }, { 204, mRound, 33 }, { 207, mRound, 24 }, { 210, mRound, 21 }, { 213, mRound, 38 }, { 216, mRound, 50 },
	{ 219, mAh, 81 }, { 222, mAh, 74 }, { 225, mAh, 67 }, { 228, mAh, 62 }, { 231, mAh, 55 }, { 234, mAh, 60 }, { 237, mAh, 52 }, { 240, mAh, 44 }, { 243, mAh, 43 },
	{ 246, mShut, 0 } };
constexpr MouthKey kWin[] = { // Win Pose 4 (ba_w05): words at 19-73, 94-112, 120-181
	{ 0, mShut, 0 }, { 24, mAh, 46 }, { 27, mAh, 76 }, { 30, mAh, 93 }, { 33, mAh, 96 }, { 36, mShout, 87 }, { 39, mAh, 47 }, { 42, mShut, 0 }, { 54, mAh, 75 },
	{ 57, mRound, 90 }, { 60, mAh, 77 }, { 63, mAh, 60 }, { 66, mAh, 43 }, { 69, mShut, 0 }, { 96, mEh, 27 }, { 99, mAh, 87 }, { 102, mRound, 39 }, { 105, mRound, 13 },
	{ 108, mShut, 0 }, { 120, mAh, 75 }, { 123, mAh, 74 }, { 126, mAh, 63 }, { 129, mRound, 21 }, { 132, mRound, 24 }, { 135, mShut, 0 }, { 141, mAh, 39 }, { 144, mAh, 40 },
	{ 147, mAh, 44 }, { 150, mAh, 40 }, { 153, mShut, 0 }, { 159, mRound, 61 }, { 162, mShout, 78 }, { 165, mAh, 62 }, { 168, mAh, 91 }, { 171, mAh, 60 }, { 174, mAh, 46 },
	{ 177, mShut, 0 } };
constexpr MouthKey kOrg5[] = { // his long shout on her org05 clip
	{ 22, mShut, 0 }, { 25, mEh, 18 }, { 28, mEh, 15 }, { 31, mShut, 0 }, { 34, mAh, 57 }, { 37, mEh, 89 }, { 40, mAh, 94 }, { 44, mShut, 0 } };
constexpr MouthKey kSilent[] = { { 0, mShut, 0 } };
constexpr MouthScene kScenes[] = { { 0x4003, kIntro }, { 0x4008, kWin }, { 0x16, kSilent }, { 0x17, kSilent }, { 0x18, kSilent }, { 0x19, kOrg5 } };
constexpr Mouth kMouth = { kShapes, kScenes };
// his own Win Pose 4 (author 2026-12-19) over Josie's mu_w01 (face clip 0x4008). Camera scale: drawn at 0.9696 (t6anim) x 1.0556 (his SCALE) of the
// stored size, Tekken 6 drew him at 1.02 -> 1.0034
// drawn_k 0.970: his drawn root / the file's on stg00 / 05 / 08 / 20 (813 / 838.3 .. 909 / 937.5)
constexpr OwnScene kWinScene = { 0x4008, L"BRU", L"win_4", 1.0034f, 0.970f };
// his own Intro B (author 2026-12-19) over Josie's mu_s00 (face clip 0x4003); he stands 27 cm aside all through (the camera's anchor allows for it)
// his own idle, replacing Josie's hopping stance: the stored one (author 2026-12-20 after comparing both in game: "I prefer stored a lot. Please make stored
// the default"; Tekken 7 adds its own head turn); "idle_ingame" = recorded live in Tekken 6 with that game's head turn baked in (the F1 dev alternative)
// also: Josie's back walk 1433 sWALK_00BMv (after the step 1432; plays her stance hop musj_kamae, 102 frames, while the game slides her back; author
// 2026-12-20: stopping a run with back showed her idle for a moment - dev log: run 46 / 47 -> 1432 -> 1433 -> stance)
constexpr OwnIdle kIdle = { L"BRU", L"idle", L"idle_ingame", { { 1433, 102 } }, 552 }; // 552 = Mut_CST (muyt_item), Josie's Customization pose
// Fahkumram's Rage Art (author 2026-12-20: "When offline, he instead uses Fahkumram's rage art ... Josie's rage art if used in online game modes"; vs the machine too)
constexpr OwnRage kRage = { L"nsc", { 1996, 1997, 1998, 1999, 2000, 2001, 2002, 2003 }, { 2101, 2102, 2103, 2104, 2105, 2106, 2107, 2108 }, { 0x4060, 0x4061 },
	-220 }; // author 2026-12-20: Fahkumram's start-up shot sits "around 1 head's length too elevated above Bruce's head" (he is much taller)
// Paul's ki charge (author 2026-12-20: "I want him to use Paul's animation, where he charges himself up into an action/horse stance"). 1+2+3+4 =
// Josie's Ba_SUPER_0 (her own musj_charge, leaning down pumping her fists) and Paul's Pl_SUPER_0 (K_charge01 = a shared animation, 0x80B8: Josie's
// moveset has it too, on Co_Change_Kam, row 42). Both rows end at frame 55 and match field for field; Paul's sparks come at 1 / 14 / 27 / 40.
constexpr OwnAnim kKiCharge = { 2087, "Ba_SUPER_0", 42, "Co_Change_Kam", { { 1, 0x13 }, { 14, 0xF }, { 27, 3 }, { 40, 0xB } }, 4 };
constexpr OwnScene kIntroScene = { 0x4003, L"BRU", L"intro_B", 1.0034f, 0.970f, 102 /* mu_s00's camera (0x8435 = 0x4066) */ };
} // namespace bruce

// christie: over Eddy (35), started 2026-12-18, first build 2026-12-20. A woman on a man's skeleton: her own size (the author's choice), the whole
// figure Eddy's x 0.9561 from the floor, her shoulders 15.4 cm narrower, a longer forearm, and the head joint lower in the neck (Head 0.620: Eddy's
// face joints sit 4.1 cm higher above it than her features; tools/w7sk/skin_christie.py). Josie's eyes (author 2026-12-20), Katarina's skin tone.
// Eddy's hats with HER hair inside them (author's answer 3: her hair stays visible; tools/w7sk/hats.py, the hats carried down with her head:
// HAT_FOLLOW_HEAD); his glasses moved onto her face (tools/w7sk/skin_christie.py GLASSES, 2026-12-20). Her name, portraits, voice, Intro A and Win Pose 5 (offline).
namespace christie {
constexpr Lengths kLengths = { "SK_CH_edd_", "_christie", { 1, 1, 1.0205f /* Spine2 */, 1, 1.0208f /* Neck */, 0.620f /* Head */,
	1.0206f, 0.5566f, 0.9525f, 1.2049f /* right shoulder, arm, forearm, hand */, 1.0206f, 0.5566f, 0.9525f, 1.2049f /* left */, 1, 1, 1, 1, 1, 1, 1, 1 }, 0.9561f };
constexpr const char *kHats[] = { "10gallon", "baby_hat", "bandana", "bret", "cap", "casquette", "felthat", "hachimaki", "hachimaki_s", "hall_hat",
	"hunting", "kingcrown", "knitcap", "korea_cap", "officerscap", "onimask", "panda_hat", "roger_hat", "santa_hat", "silkhat", "witch_hat", "yamasa_f", "yamasa_m" };
constexpr const char *kGlasses[] = { "3d", "blind", "blow", "celeb", "celeb_big_huge", "cell_boston", "cell_oval", "cell_sq", "cell_sq_sungl", "club",
	"count", "eyes", "higeuncle", "metal_oval", "nose", "polycarbonate", "retro", "rimless", "round", "round_sunglass", "shinframe", "shootingglass", "snorkel",
	"sports_blow", "sports_rimless", "star", "teardrop", "teeneyes", "venetian", "vortex", "wellington", "wellington_sungl" };
// her voice (2026-12-20): her TTT2 lines (the author's voice_map PROPOSED.txt), Eddy's Rage Art start-up phrase as her grunt, his finish phrase silent (subtitles 115 / 116), so none
// of his texts; offline she plays cp_s00 / cp_w00 with her own Intro A / Win Pose 5 lines (from the CHRISTIE ANIMATIONS audio); none of his pose texts
// shows under her (her words: not given yet)
constexpr const wchar_t *kEvents[] = { L"_s_edd_", L"edd_", L"cp_" };
constexpr VoicePick kPicks[] = { { L"_s_edd_atck_s_03", 2 }, { L"_s_edd_atck_m_04", 2 }, { L"_s_edd_dmg_s_02", 2 }, { L"_s_edd_dmg_s_03", 2 },
	{ L"_s_edd_dmg_l_04", 3 }, { L"_s_edd_dmg_l_05", 3 } };
constexpr const char *kSubPoses[] = { "cp_s", "cp_w" };
// her two new lines (the author's, 2026-12-20); they start with the pose (@file: move frame = the file's time x 60, as Bruce's): words at 0.24-1.29 s
// and 2.68-3.75 s
constexpr SubLine kSubs[] = { { "cp_s00", "Let's have some fun!", 12, 110 }, { "cp_w02", "I won't go easy on you.", 155, 260 } };
// (her win line on cp_w02, 2026-12-20: Eddy's subtitle file has lines for cp_s00 / s01 / s03 / w02 only - on cp_w00 the game adds no subtitle, so there is none to replace)
constexpr Voice kVoice = { L"AkBankVoiceEDD_SK1", L"edd_sk1_", kEvents, L"syvo_name_edd", kPicks, kSubs, kSubPoses, nullptr, 115, 116 };
// her mouth in Eddy's Rage Art (author 2026-12-20: "change her mouth movements to match, instead of ... Eddy's speaking movements"): his scene face clips
// 0x4000 (start-up) and 0x4001 (after the hit) carry his words; while she is worn the mouth follows her own sounds instead - the grunt at frame 35 (his
// phrase's cue, her _s_chr_atck_m_03), the shouts at 57 / 90 / 122 / 152 / 185 / 348 (their lengths measured with lipsync.py loud), shut at 210 (his
// finish phrase: silent for her). Shapes from his first face table: 0x00 tick 0 shut, 0x01 tick 6 open, 0x08 tick 60 wide
enum : uint8_t { mShut, mAh, mShout };
constexpr MouthFrame kShapes[] = { { 0x00, 0 }, { 0x01, 6 }, { 0x08, 60 } };
constexpr MouthKey kStart[] = {
	{ 0, mShut, 0 }, { 35, mShut, 0 }, { 38, mShout, 85 }, { 43, mAh, 63 }, { 50, mAh, 34 }, { 53, mShut, 0 } };
constexpr MouthKey kHit[] = {
	{ 0, mShut, 0 }, { 57, mShut, 0 }, { 60, mShout, 70 }, { 63, mAh, 52 }, { 64, mAh, 28 }, { 67, mShut, 0 }, { 90, mShut, 0 }, { 93, mShout, 70 }, { 96, mAh, 52 }, { 98, mAh, 28 }, { 101, mShut, 0 }, { 122, mShut, 0 }, { 125, mShout, 70 }, { 128, mAh, 52 }, { 129, mAh, 28 }, { 132, mShut, 0 }, { 152, mShut, 0 }, { 155, mShout, 85 }, { 160, mAh, 63 }, { 166, mAh, 34 }, { 169, mShut, 0 }, { 185, mShut, 0 }, { 188, mShout, 80 }, { 192, mAh, 60 }, { 197, mAh, 32 }, { 200, mShut, 0 }, { 348, mShut, 0 }, { 351, mShout, 95 }, { 362, mAh, 71 }, { 379, mAh, 38 }, { 382, mShut, 0 } };
constexpr MouthScene kScenes[] = { { 0x4000, kStart }, { 0x4001, kHit } };
constexpr Mouth kMouth = { kShapes, kScenes };
// her own Intro A / Win Pose 5 (author 2026-12-20) from Tekken 6 over Eddy's cp_s00 (face clip 0x4002, camera 0x8435 = 0x4066 = entry 102) and cp_w00
// (0x4006). Camera scale: drawn at 1.0039 (t6anim: Eddy's hip 115.45 cm / her Tekken 6 115.0) x 0.9561 (her SCALE), Tekken 6 drew her at 1.0 -> 0.960.
// drawn_k = Eddy's motion scale, as Josie's 0.970 = her hip / 115.0: 1.004 (only the floor height on Season 3+ stages uses it; to check in the log)
constexpr OwnScene kIntroScene = { 0x4002, L"CHS", L"intro_A", 0.960f, 1.004f, 102 };
constexpr OwnScene kWinScene = { 0x4008, L"CHS", L"win_5", 0.960f, 1.004f, 108 /* cp_w02's camera (0x8435 = 0x406C): not started, it cuts once */ }; // cp_w02's face clip
} // namespace christie

constexpr Skin kSkins[] = {
	{ .ch = 49, .name = "Michelle", .base = "Julia", .pak = L"skins\\MIC.pak", .reward = 2, .note_key = "special_skin_1_outfits",
		.item = 499001, .item_template = 490124 /* jul_bdf_bikini; Julia's ids end at 490483 */, .item_name = "jul_bdf_michelle", .item_key = "t7g_sk_michelle",
		.item_text = "Michelle Chang", .def_upper = 490002, .def_lower = 490001,
		.hair_of = "jul_har_", .hair = "jul_har_michelle", .face = "jul_fac_michelle", .hat_of = "jul_hed_", .hat_end = "_michelle", .hats = michelle::kHats,
		.ui_base = "JUL", .ui_code = "JUL_SK1", .voice = &michelle::kVoice, .mouth = &michelle::kMouth, .pose_intro = 1 /* jl_s01 */, .pose_win = 0 /* jl_w00 */ },
	{ .ch = 5, .name = "Miharu", .base = "Xiaoyu", .pak = L"skins\\MIH.pak", .reward = 3, .note_key = "special_skin_2_outfits",
		.item = 59001, .item_template = 50357 /* xia_bdf_tk4; Xiaoyu's ids end at 50510 */, .item_name = "xia_bdf_miharu", .item_key = "t7g_sk_miharu",
		.item_text = "Miharu Hirano", .def_upper = 50008 /* xia_bdu_1p_cus */, .def_lower = 50365 /* xia_bdl_1p_cus */,
		.hair_of = "xia_har_", .hair = "xia_har_miharu", .face = "xia_fac_miharu", .hat_of = "xia_hed_", .hat_end = "_miharu", .hats = miharu::kHats,
		.ui_base = "XIA", .ui_code = "XIA_SK1", .voice = &miharu::kVoice, .mouth = &miharu::kMouth, .pose_intro = 3 /* fu_s03 */, .pose_win = 1 /* fu_w01 */,
		.pose_win_not = 44 /* Noctis: the game never plays fu_w01 against that one either */, .pose_win_alone = 0 /* fu_w00 */ },
	{ .ch = 29, .name = "Raven", .base = "Master Raven", .pak = L"skins\\RAV.pak", .reward = 4, .note_key = "special_skin_3_outfits",
		.item = 299001, .item_template = 290014 /* frv_bdf_bikini; her ids end at 290496 */, .item_name = "frv_bdf_raven", .item_key = "t7g_sk_raven",
		.item_text = "Raven", .def_upper = 290038 /* frv_bdu_1p_cus */, .def_lower = 290021 /* frv_bdl_1p_cus */,
		.hair_of = "frv_har_", .hair = "frv_har_raven", .face = "frv_fac_raven", .face_bare = "frv_fac_raven_bare", .hat_of = "frv_hed_", .hat_end = "_raven", .hats = raven::kHats,
		.ui_base = "FRV", .ui_code = "FRV_SK1", .voice = &raven::kVoice, .mouth = &raven::kMouth,
		.pose_intro = 1 /* fr_s01, no words */, .pose_win = 2 /* fr_w02, hold 3 or 4 */, .pose_intro2 = 2 /* fr_s02 */,
		.mouth_rest = true /* author 2026-12-18: idle mouth "slightly open" */,
		.lift_clip = 0x4004 /* fr_s02's last shot framed his mouth (author) */, .lift_mm = 100 /* author's pick with the dev slider, 2026-12-18 (his head sits 7 cm above hers) */, .lengths = &raven::kLengths },
	{ .ch = 24, .name = "Bruce", .base = "Josie", .pak = L"skins\\BRU.pak", .reward = 5, .note_key = "special_skin_4_outfits",
		.item = 249001, .item_template = 240050 /* mut_bdf_bikini; her ids end at 240518 */, .item_name = "mut_bdf_bruce", .item_key = "t7g_sk_bruce",
		.item_text = "Bruce Irvin", .def_upper = 240009 /* mut_bdu_1p_cus */, .def_lower = 240003 /* mut_bdl_1p_cus */,
		.hair_of = "mut_har_", .hair = "mut_har_bruce", .face = "mut_fac_bruce", .hat_of = "mut_hed_", .hat_end = "_bruce", .hats = bruce::kHats, .gla_of = "mut_gla_", .glasses = bruce::kGlasses,
		.ui_base = "MUT", .ui_code = "MUT_SK1", .voice = &bruce::kVoice, .mouth = &bruce::kMouth,
		.pose_intro = 0 /* mu_s00: his Intro B line */, .pose_win = 1 /* mu_w01: his Win Pose 4 line, also with a button held (author) */, .lengths = &bruce::kLengths,
		.win_scene = &bruce::kWinScene /* his own Win Pose 4 (offline) */, .intro_scene = &bruce::kIntroScene /* his own Intro B (offline) */,
		.idle = &bruce::kIdle /* his own idle stance (offline) */,
		.rage = &bruce::kRage /* Fahkumram's Rage Art (offline) */, .own_anim = &bruce::kKiCharge /* Paul's ki charge (offline) */,
		.warmup_round1 = 1 /* author 2026-12-20: not Josie's usual warmups - only her Up (2-0) one, as his round 1 warmup */ },
	{ .ch = 35, .name = "Christie", .base = "Eddy", .pak = L"skins\\CHS.pak", .reward = 1, .note_key = "special_skin_5_outfits",
		.item = 359001, .item_template = 350213 /* edd_bdf_swim_fu; his ids end at 350472 */, .item_name = "edd_bdf_christie", .item_key = "t7g_sk_christie",
		.item_text = "Christie Monteiro", .def_upper = 350008 /* edd_bdu_1p_cus */, .def_lower = 350001 /* edd_bdl_1p_cus */,
		.hair_of = "edd_har_", .hair = "edd_har_christie", .face = "edd_fac_christie", .hat_of = "edd_hed_", .hat_end = "_christie", .hats = christie::kHats,
		.gla_of = "edd_gla_", .glasses = christie::kGlasses,
		.ui_base = "EDD", .ui_code = "EDD_SK1" /* her name and portraits (2026-12-20) */, .voice = &christie::kVoice,
		.mouth = &christie::kMouth, .pose_intro = 0 /* cp_s00: her Intro A line */, .pose_win = 2 /* cp_w02: her Win Pose 5 line (cp_w00 has no subtitle entry) */, .lengths = &christie::kLengths,
		.win_scene = &christie::kWinScene /* her own Win Pose 5 (offline) */, .intro_scene = &christie::kIntroScene /* her own Intro A (offline) */ },
};
constexpr int kN = int(std::size(kSkins));

consteval bool table_ok()
{
	const auto same = [](const char *a, const char *b) { return std::string_view(a) == b; };
	for (int i = 0; i < kN; ++i)
	{
		const Skin &a = kSkins[i];
		if (a.reward < 1 || a.reward > 10 || a.item / 10000 != uint32_t(a.ch) || a.item_template / 10000 != uint32_t(a.ch) || (a.mouth && a.mouth->shapes.size() > kMouthShapesMax))
			return false;
		for (int k = 0; k < i; ++k)
			if (const Skin &b = kSkins[k]; a.ch == b.ch || a.reward == b.reward || a.item == b.item || same(a.note_key, b.note_key) || same(a.item_key, b.item_key) ||
				(a.ui_code && b.ui_code && same(a.ui_code, b.ui_code)))
				return false;
	}
	return true;
}
static_assert(table_ok(), "kSkins: a value twice or out of range");

constexpr int skin_of(int ch) // the skin of a base character, -1 = none
{
	for (int k = 0; k < kN; ++k)
		if (kSkins[k].ch == ch)
			return k;
	return -1;
}
constexpr int skin_of_item(uint32_t id)
{
	for (int k = 0; k < kN; ++k)
		if (kSkins[k].item == id)
			return k;
	return -1;
}

} // namespace skins
