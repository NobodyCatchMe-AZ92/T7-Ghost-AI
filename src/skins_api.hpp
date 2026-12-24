// v2.0 W7 integration step 6 (2026-12-15): what the rest of the mod asks the special skins (skins.hpp, included last):
// null = there are no skins (not installed). Game thread unless noted.
#pragma once
namespace skapi
{
constexpr int kSkinKey = 1000; // a character id + this = "wears its skin" (picture keys only)
bool (*g_slot)(int ch, int own) = nullptr;                  // does customization `own` (1-10) of this character show its skin?
bool (*g_side)(int side) = nullptr;                         // does this side's costume in the fight settings show it?
void (*g_select)(uintptr_t obj, int side) = nullptr;        // Character Select, every frame and side (its screen object)
bool (*g_bracket)(uintptr_t screen, int idx, int ch) = nullptr; // the bracket's slot idx gets the small portrait of ch's skin
const char *(*g_reward_face)(int reward, const char *face) = nullptr; // the picture of the machine's reward (0-based)
std::atomic<bool (*)(int ch, const wchar_t *&pak, const char *&code)> g_box_face{ nullptr }; // any thread: the pak of ch's skin, its pictures' code
// voice: the fighter whose voice the game is posting (set around the game's own voice calls, see skins.hpp "voice"), and
// what a sound event is called while that fighter wears a skin (null = the game's own event)
thread_local uintptr_t t_voice_of = 0;
struct VoiceOf
{
	uintptr_t was;
	explicit VoiceOf(uintptr_t f) : was(t_voice_of) { t_voice_of = f; }
	~VoiceOf() { t_voice_of = was; }
};
bool (*g_voice_name)(const wchar_t *name, wchar_t *out, size_t n) = nullptr; // true = post `out` first; not found = the game's
inline bool slot(int ch, int own) { return g_slot && own > 0 && g_slot(ch, own); }
inline bool side(int s) { return g_side && g_side(s); }
// a move property the game is about to run on fighter f: true = skip it (a skin's own intro: the base's scene camera 0x8435 is not started; ghostbattle.hpp propexec_hook)
bool (*g_hold_prop)(uintptr_t f, uint32_t id, uint32_t value) = nullptr;
// the round call's warmup for fighter f (warmup.hpp): sit = the base's usual (-1 = none); returns the skin's own choice and sets own_only (no add-on
// animations of the base), or returns sit unchanged when f wears no skin with warmups of its own
int (*g_warmup)(uintptr_t f, int round, int sit, bool &own_only) = nullptr;
// v2.0 W7 Mokujin M3 (2026-12-22): his name pictures - moku_names.hpp says who he is, skins.hpp shows them (its picture hooks)
bool (*g_moku_side)(int side) = nullptr;                // does this fight side play Mokujin (the fight settings + his pick)?
bool (*g_moku_files)() = nullptr;                       // do his files answer now (offline)?
bool (*g_moku_cell)(uintptr_t obj, int side) = nullptr; // Character Select: is this side's cursor on his cell?
// v2.0 W7 Mokujin voice + portraits (2026-12-23): moku_voice.hpp answers, skins.hpp asks (its voice / subtitle / picture hooks)
bool (*g_moku_voice)(uintptr_t self, uintptr_t f, const char *ev) = nullptr; // a named (intro / win) line of a Mokujin fighter: true = handled (not posted)
bool (*g_moku_fighter)(uintptr_t f) = nullptr;           // does this fighter play Mokujin (no subtitles under him)
int (*g_moku_cell_no)() = nullptr;                       // Character Select: his cell's number (row * width + col), -1 = none
thread_local int t_moku_line = 0;                        // 1-5 while moku_voice.hpp posts his line: the post call names his event
thread_local uint32_t t_posted = 0;
// Mokujin's small portraits (2026-12-23): the Ghost Tournament bracket (skins.hpp, the TOU_CH_ICON it requested) and the Team Battle boxes
// (team_select.hpp: face key kMokuBox = his HUD_CH_ICON_L / R_MOK from skins\MOK.pak)
bool (*g_moku_bracket)(uintptr_t screen, int idx) = nullptr;
constexpr int kMokuBox = 3 * kSkinKey;                      // warmup_sound.hpp: the playing id of the last post that got another name
} // namespace skapi
