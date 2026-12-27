// Ghost Battle end-of-match menu (2026-10-19). Included by main.cpp after ghostbattle.hpp, before overlay.hpp.
//
// After every Treasure match the game shows its own two-option menu (win: Next match / Return to Main Menu,
// loss: Start Over / Return to Main Menu; the cursor wraps). t7::result_up() ([exe+0x34D6C00]) is true exactly while it is up
// (recon 2026-10-18; the pause menu does not set it), [exe+0x379B16C] = 3 after the KO and while paused, 2 in
// a fight. Over it we draw our own menu; while ours is open the game's pads read neutral (hook on xinput1_3
// XInputGetState, which the game imports). The choice goes to gb::g_choice, then we press the native option
// through the same hook: A = Next match / Start Over, Down + A = Return to Main Menu. Character Select: Down + A
// as well, and the scene Treasure then asks for becomes Character Select (scene_hook below).
namespace gbm
{
constexpr uintptr_t kUiState = 0x379B16C;
enum State { kIdle, kOpen, kPress, kSimple }; // kSimple: the real Simple Select is open over the result window

// Character Select straight from the result menu (2026-10-19). The pause menu's "Return to Character Select?"
// (loc key prc_625, handler near 0x4F56A3) ends with the scene request 0x20FFB80([exe+0x34D5B58], 4) =
// [mgr+0x80] = next scene. Requesting it ourselves at the result screen left a black screen (test 2026-10-19):
// Treasure must end its own way first (the result handler 0x53CFD0 turns the answer into an action at +0x31,
// Treasure's flow cleans up and saves the streak, then asks for its next scene). So we confirm the native
// "End Treasure Battle" and change the scene it asks for into Character Select (4).
constexpr uintptr_t kSceneRequest = 0x20FFB80;
constexpr int kSceneCharSelect = 4;
std::atomic<ULONGLONG> g_cs_armed{ 0 }; // when the redirect was armed (0 = off); it expires after 20 s
using SceneFn = void(__fastcall *)(uintptr_t, int);
SceneFn g_scene_orig = nullptr;
void (*g_scene_cb)(int code) = nullptr; // v2.0 Ghost Tournament: the black curtain on the way back to the bracket
void (*g_scene_ra_cb)(int code, uintptr_t ra) = nullptr; // v2.0 W4: with the caller (exe offset) - Stage Select's own way out
int (*g_scene_fix)(int code, uintptr_t ra) = nullptr; // v2.0 (2026-12-25, vs_ghost.hpp): the scene the game is really given
void __fastcall scene_hook(uintptr_t mgr, int code)
{
	if (g_scene_fix)
		code = g_scene_fix(code, uintptr_t(_ReturnAddress()) - t7::exe_base());
	if (g_scene_cb)
		g_scene_cb(code);
	if (g_scene_ra_cb)
		g_scene_ra_cb(code, uintptr_t(_ReturnAddress()) - t7::exe_base());
	const ULONGLONG armed = g_cs_armed;
	if (armed && GetTickCount64() - armed < 20000 && code != kSceneCharSelect)
	{
		g_cs_armed = 0;
		logf("gbm: Character Select: scene %d -> %d", code, kSceneCharSelect);
		code = kSceneCharSelect;
	}
	else
		logf("gb: scene request %d from exe+0x%llX", code, (unsigned long long)(uintptr_t(_ReturnAddress()) - t7::exe_base()));
	if (code == 12)
		quitfix::on_quit(); // leaving the game (quitfix.hpp)
	secret::on_scene(code); // v2.0 W6: leaving Ghost Battle / an unfinished match resets the streak
	g_scene_orig(mgr, code);
}
std::atomic<int> g_state{ kIdle };

using XInputGetState_t = DWORD(WINAPI *)(DWORD, XINPUT_STATE *);
XInputGetState_t g_xi_orig = nullptr;

// scripted pad presses: {buttons, ms}, played from g_t0 on the pad the player used (g_pad)
struct Step { WORD buttons; DWORD ms; };
std::vector<Step> g_script;
std::atomic<ULONGLONG> g_t0{ 0 };
std::atomic<int> g_pad{ 0 };
DWORD g_packet = 0;

WORD script_buttons(ULONGLONG now, bool &done)
{
	ULONGLONG t = g_t0;
	for (const Step &s : g_script)
	{
		if (now < t + s.ms)
			return done = false, s.buttons;
		t += s.ms;
	}
	return done = true, 0;
}

void native_tick();
std::atomic<bool> g_in_hooked{ false }; // the dialog's menu input is hooked (see in_trig_hook)
// native_tick at most once a frame (8 ms), from whichever game-thread caller comes first. Keyboard only (author
// 2026-11-16): with no pad connected the game polls XInput only now and then, so the XInput poll alone ran it
// rarely (Simple Select never opened, the native rows lagged). Also called from the result dialog's per-frame
// update (dlg_update_hook) and from the fighters' frames (main.cpp decode hook).
void native_tick_guarded()
{
	static LARGE_INTEGER freq{}, last{};
	if (!freq.QuadPart)
		QueryPerformanceFrequency(&freq);
	LARGE_INTEGER now;
	QueryPerformanceCounter(&now);
	if (last.QuadPart && (now.QuadPart - last.QuadPart) * 1000 < freq.QuadPart * 8)
		return;
	last = now;
	native_tick();
}

void (*g_frame_cb)() = nullptr; // v2.0: called every frame on the game thread (Ghost Tournament spectating)
std::atomic<int> g_frame_via{ 0 };
inline void g_frame_from_xi() { g_frame_via = 1; }
inline void g_frame_from_im() { g_frame_via = 2; }
// v2.0 Ghost Tournament spectating: a Confirm for whichever player asks within 60 ms of this time (Character Select of a
// spectated match is confirmed for the player; which player index it reads with is not known - all are answered)
std::atomic<ULONGLONG> g_confirm_pulse{ 0 };
// any menu buttons for ~60 ms (Up 1, Down 2, Left 4, Right 8, Confirm 0x1000, Cancel 0x2000): the spectated match's
// skip popup is reached through the hidden pause menu (mode_tournament.hpp)
std::atomic<ULONGLONG> g_pulse_t{ 0 };
std::atomic<uint32_t> g_pulse_bits{ 0 };
inline void pulse(uint32_t bits) { g_pulse_bits = bits, g_pulse_t = GetTickCount64(); }
void (*g_decide_cb)(int idx) = nullptr; // a game dialog's Decide (row index)
DWORD WINAPI xi_hook(DWORD i, XINPUT_STATE *s)
{
	const DWORD r = g_xi_orig(i, s);
	if (i == 0)
		native_tick_guarded();
	if (i == 0 && g_frame_cb)
		g_frame_from_xi(), g_frame_cb();
	const int st = g_state;
	// Simple Select reads the pads itself. With the dialog's menu input hooked (in_rep_hook / in_trig_hook) the pads
	// pass through too: our menu reads them from the game's merged input and the window gets nothing (author
	// 2026-11-16: a pad connected mid-match could not move or confirm the menu while this still blanked it)
	if (r != ERROR_SUCCESS || !s || st == kIdle || st == kSimple || g_in_hooked)
		return r;
	bool done;
	const WORD btn = st == kPress && int(i) == g_pad ? script_buttons(GetTickCount64(), done) : 0;
	s->Gamepad = {};
	s->Gamepad.wButtons = btn;
	s->dwPacketNumber = ++g_packet;
	return r;
}

struct Item { std::string label; int action; int ch = -1; std::wstring name; std::string choice, desc; };
enum Action { kRematch, kRematchStage, kNext, kSpecific, kCharSelect, kMainMenu, kSurvivalNext, kSecretYes, kSecretNo, kContinue };
std::vector<Item> g_items;
std::string g_message; // the window's message line (DT_Message_mc; empty in Ghost Battle - Survival's streak)
std::atomic<int> g_sel{ 0 };
// native look: one row per item in the game's vertical button list (the VS end-of-match menu shows 5 there,
// test 2026-10-19, so the movie has more than the 3 slots the Treasure window uses). A row can hold several
// items flipped with left/right (kept for a fallback layout); labels are HTML, so "<" is written "&lt;".
struct Row { std::string title; std::vector<int> items; };
std::vector<Row> g_rows;
constexpr int kMaxRows = 10; // the dialog's most button slots. Test 2026-10-19: these arrays had 3 entries while
                              // the window got 5 (and 7) rows - the writes ran past them and overwrote the menu
                              // key (F1 dead) and probably caused the crash with 7 rows
std::atomic<int> g_row{ 0 }, g_sub[kMaxRows] = {};
std::string row_label(int r)
{
	const Row &row = g_rows[r];
	const std::string &c = g_items[row.items[g_sub[r]]].choice;
	return row.items.size() > 1 ? row.title + ":   &lt;  " + c + "  &gt;" : row.title;
}
void sync_sel() { g_sel = g_rows[g_row].items[g_sub[g_row]]; }
int g_chosen = -1;
bool g_armed = false, g_handled = false; // armed: every button released since the menu opened
WORD g_prev_btn = 0;
bool g_prev_up = false, g_prev_down = false, g_prev_left = false, g_prev_right = false, g_prev_ok = false;

// ---- native look ([ghost_battle] native_menu, 2026-10-19). The result menu is the game's generic dialog
// (movie SW_UI_Dialog_Steam, class with button entries at +0x00, wrapper at +0x88, layout at +0x98). The movie
// has 3 big (Button_L0-2) or 10 small (Button_S0-9) button slots: _root.SetButtonType("Button_L"|"Button_S", n),
// labels in text variables $button_small_text1..n (1-based; setter 0x458020(wrapper, var, lang, text, 0, 0,
// 0x400), lang from 0x2AFDD0([[exe+0x34CE450]+0x3E0F0], 0)), cursor = gotoAndPlay "Select"/"Normal" on each
// button (0x454190(wrapper, path, label); the game's own cursor function is 0x49F010(dialog, index)), confirm =
// "Decide". We switch the open window to the small layout with our items and drive its cursor; the menu logic
// above stays as it is. Scaleform is only touched on the game thread (XInput polling, the cursor hook).
constexpr uintptr_t kDlgDecide = 0x49F120; // (dialog, index): plays "Decide" on that button only (visual)
constexpr uintptr_t kInvokeQueued = 0x450F90; // the game's own way: Invoke queued after its other UI commands
constexpr uintptr_t kDlgCursor = 0x49F010, kGoto = 0x454190, kGotoPlay = 0x453C70, kInvoke = 0x450EB0, kSetTextVar = 0x458020, kLangCode = 0x2AFDD0;
constexpr uintptr_t kOptionsObj = 0x34CE450, kLangIndex = 0x3E0F0;
struct GVal // Scaleform value as the game builds it (0x30 bytes): type 5 = number (double), 6 = string
{
	uint64_t pre[2] = { ~0ull, ~0ull };
	uintptr_t obj = 0;
	uint32_t type = 0, pad = 0;
	uint64_t data = 0, aux = 0;
};
static_assert(sizeof(GVal) == 0x30);
using CursorFn = void(__fastcall *)(uintptr_t, int);
CursorFn g_cursor_orig = nullptr;
std::atomic<uintptr_t> g_dialog{ 0 };   // the Treasure dialog seen last (set on the game thread)
std::atomic<int> g_cursor_seq{ 0 };     // +1 per call of the game's cursor function (it ends the window's own build)
std::atomic<bool> g_decide{ false };    // play "Decide" on the chosen button
std::atomic<bool> g_built{ false };     // our layout is in the window (test 2026-10-19: building right when the
int g_built_seq = -1, g_shown = -1;     // menu flag rose was overwritten by the game's own build a moment later)
ULONGLONG g_open_t = 0;

// the game plays "Decide" on its own cursor, which stays on the top button while ours moves (test
// 2026-10-19: the confirm animation always showed on "Rematch"): on our window it plays on our row.
// Also logs where it was called from (recon: the pause menu's Character Select prompt is this dialog too).
CursorFn g_decide_orig = nullptr;
void __fastcall decide_hook(uintptr_t dlg, int idx)
{
	void *frames[14] = {};
	const USHORT n = RtlCaptureStackBackTrace(1, 14, frames, nullptr);
	std::string chain;
	const uintptr_t base = t7::exe_base();
	for (USHORT i = 0; i < n; ++i)
	{
		const uintptr_t a = uintptr_t(frames[i]);
		char b[24];
		snprintf(b, sizeof b, a >= base && a < base + 0x4000000 ? " %llX" : " ~", (unsigned long long)(a - base));
		chain += b;
	}
	const bool ours = g_built && dlg == g_dialog;
	logf("gbm: dialog Decide idx %d%s, called from%s", idx, ours ? " (our window)" : "", chain.c_str());
	if (g_decide_cb && !ours)
		g_decide_cb(idx);
	g_decide_orig(dlg, ours ? int(g_row) : idx);
}

// v2.0 W3 VS Team Battle (team_vs.hpp): a result window of another mode taken over the same way - g_ext_rows(dlg)
// > 0 = our row count for this window's build (the game's SetButtonType gets it), g_ext_built(dlg) after the build,
// g_ext_cursor(dlg, idx) after each cursor move
int (*g_ext_rows)(uintptr_t dlg) = nullptr;
void (*g_ext_built)(uintptr_t dlg) = nullptr;
void (*g_ext_cursor)(uintptr_t dlg, int idx) = nullptr;
void (*g_ext_tick)(uintptr_t dlg) = nullptr; // after each update of any dialog
// v2.0 task 2 VS Ghost Opponent (vs_ghost.hpp): g_ext_seen(dlg) after the build of any window that is not ours (the
// game's own rows kept), g_ext_in(dlg, &bits, pressed) = the menu buttons a window reads (it may take bits away)
void (*g_ext_seen)(uintptr_t dlg) = nullptr;
void (*g_ext_in)(uintptr_t dlg, uint32_t *out, bool trig) = nullptr;
void __fastcall cursor_hook(uintptr_t dlg, int idx)
{
	g_cursor_orig(dlg, idx);
	if (g_ext_cursor)
		g_ext_cursor(dlg, idx);
	if (t7::read_global(t7::kBattleType) == t7::kBattleTreasure)
		g_dialog = dlg, ++g_cursor_seq;
}

// Menu input (2026-11-16, author: with a keyboard and no pad the game's own 2-button window ran under ours - its
// cursor moved (each move rebuilt our rows), it confirmed its own option ("End Treasure Battle" -> main menu), and
// left / right did nothing; blocking pads / scripted A presses through XInput never touch the keyboard). The dialog
// update (exe+0x49D120) reads abstract menu buttons - keyboard, pads and the player's bindings merged - through two
// getters: exe+0x49D480(dlg, &mask) = held with auto-repeat (cursor moves; input manager +0xA0 per player, via
// 0x3ED510) and exe+0x49D540(dlg, &mask) = pressed (+0x9C via 0x3ED5F0; confirm = bit 12, test 0x2C3ED0 with the
// options object set). Bits 0-3 = up, down, left, right (the cursor mover 0x2C42D0 takes bits 0 / 1; 0x3ED510 drops
// bit 1 with bit 0 held and bit 3 with bit 2). While our menu is open on the Treasure result window both return 0 to
// the dialog and the pressed bits go to our menu (tick); to confirm we set the dialog's index (+0xB4 / +0xE4, as its
// own cursor does) and hand it the confirm bit.
constexpr uint32_t kInUp = 1, kInDown = 2, kInLeft = 4, kInRight = 8, kInConfirm = 0x1000;
using InGetFn = uint32_t *(__fastcall *)(uintptr_t, uint32_t *);
InGetFn g_in_rep_orig = nullptr, g_in_trig_orig = nullptr;
std::atomic<uint32_t> g_in_trig{ 0 }; // pressed bits for our menu (game thread -> tick)
std::atomic<int> g_press_idx{ -1 };    // the native option to confirm: 0 = next match / start over, 1 = end
// a second game dialog driven by the mod (v2.0 Ghost Tournament options, mode_tournament.hpp): its menu input goes to
// g_foreign_trig instead of the window, its per-frame update calls g_foreign_tick, and g_foreign_confirm (row index)
// hands it one confirm to finish it the game's way
std::atomic<uint32_t> g_menu_inject{ 0 }; // menu buttons pressed once for the player (mode_tournament.hpp: start a match)
void (*g_tourney_result)(bool won, int mine, int theirs, int my_char) = nullptr; // a Ghost Tournament match ended (mode_tournament.hpp)
std::atomic<uintptr_t> g_foreign_dlg{ 0 };
std::atomic<uint32_t> g_foreign_trig{ 0 };
std::atomic<int> g_foreign_confirm{ -1 };
void (*g_foreign_tick)() = nullptr;
bool in_ours()
{
	const int st = g_state;
	return (st == kOpen || st == kPress) && t7::read_global(t7::kBattleType) == t7::kBattleTreasure && t7::result_up();
}
uint32_t *__fastcall in_rep_hook(uintptr_t dlg, uint32_t *out)
{
	uint32_t *r = g_in_rep_orig(dlg, out);
	if (in_ours() || (dlg && dlg == g_foreign_dlg))
		*out = 0; // the game's cursor never moves under our menu
	else if (g_ext_in)
		g_ext_in(dlg, out, false);
	return r;
}
uint32_t *__fastcall in_trig_hook(uintptr_t dlg, uint32_t *out)
{
	uint32_t *r = g_in_trig_orig(dlg, out);
	if (dlg && dlg == g_foreign_dlg)
	{
		if (const int idx = g_foreign_confirm.exchange(-1); idx >= 0)
		{
			*reinterpret_cast<int32_t *>(dlg + 0xB4) = idx, *reinterpret_cast<int32_t *>(dlg + 0xE4) = idx;
			*out = kInConfirm;
			return r;
		}
		g_foreign_trig.fetch_or(*out);
		*out = 0;
		return r;
	}
	if (!in_ours())
	{
		if (g_ext_in)
			g_ext_in(dlg, out, true);
		return r;
	}
	if (g_state == kOpen)
	{
		if (const uint32_t m = *out)
		{
			g_in_trig.fetch_or(m);
			static int logged = 0;
			if (logged < 12)
				++logged, logf("gbm: menu input 0x%X", m);
		}
		*out = 0;
		return r;
	}
	bool done; // kPress: our confirm, on the option we chose
	const WORD b = script_buttons(GetTickCount64(), done);
	uint32_t m = 0;
	if (b & XINPUT_GAMEPAD_A)
	{
		const int idx = g_press_idx;
		if (idx >= 0)
			*reinterpret_cast<int32_t *>(dlg + 0xB4) = idx, *reinterpret_cast<int32_t *>(dlg + 0xE4) = idx;
		m = kInConfirm;
	}
	*out = m;
	return r;
}
// the result dialog's per-frame update (also while it waits on its timer +0xC8, e.g. under Simple Select)
using DlgUpdateFn = void(__fastcall *)(uintptr_t, uintptr_t, uintptr_t, uintptr_t);
DlgUpdateFn g_dlg_update_orig = nullptr;
std::atomic<ULONGLONG> g_dlg_tick{ 0 }; // last time any game dialog updated (the Replay harvester's "replay over")
void __fastcall dlg_update_hook(uintptr_t dlg, uintptr_t a2, uintptr_t a3, uintptr_t a4)
{
	g_dlg_tick = GetTickCount64();
	if (t7::read_global(t7::kBattleType) == t7::kBattleTreasure && t7::result_up())
		native_tick_guarded();
	g_dlg_update_orig(dlg, a2, a3, a4);
	if (g_ext_tick)
		g_ext_tick(dlg);
	if (dlg && dlg == g_foreign_dlg && g_foreign_tick) // after the window's own update: its build (0x49D600) is done
		g_foreign_tick();
}

uintptr_t dlg_wrapper()
{
	uintptr_t w = 0;
	const uintptr_t d = g_dialog;
	return d && t7::rd(d + 0x88, w) ? w : 0;
}

const char *lang_code()
{
	uintptr_t o = 0;
	int32_t i = 0;
	if (!t7::rd(t7::exe_base() + kOptionsObj, o) || !o || !t7::rd(o + kLangIndex, i))
		return "us";
	const char *c = gb::fn<const char *(__fastcall *)(int, bool)>(kLangCode)(i, false);
	return c ? c : "us";
}

std::string big_path(int i) { return "_root.WindowArea_mc.Window_mc.WindowContents_mc.Buttons_L_mc.Button_L" + std::to_string(i); }
void play_at(uintptr_t w, const std::string &path, const char *label)
{
	gb::fn<void(__fastcall *)(uintptr_t, const char *, const char *)>(kGoto)(w, path.c_str(), label);
}
std::string g_label_shown[kMaxRows];

void set_label(uintptr_t w, int r)
{
	char var[40];
	snprintf(var, sizeof var, "$button_big_text%d", r + 1);
	g_label_shown[r] = row_label(r);
	gb::fn<void(__fastcall *)(uintptr_t, const char *, const char *, const char *, bool, bool, int)>(kSetTextVar)(
		w, var, lang_code(), g_label_shown[r].c_str(), false, false, 0x400);
}

// the description line under the window (the game sets it per cursor item with SetHtmlText(text, ...))
void set_info(uintptr_t w, const std::string &text)
{
	GVal a[2];
	a[0].type = 6, a[0].data = uint64_t(uintptr_t(text.c_str()));
	a[1].type = 5; // second argument as the game passes it: the number 0
	const bool ok = uint8_t(gb::fn<uintptr_t(__fastcall *)(uintptr_t, const char *, GVal *, int)>(kInvoke)(
		w, "_root.InfoArea_mc.Info_Text_mc.Info_Text_L_mc.Info_Text_L0_mc.DT_Info_L0_mc.SetHtmlText", a, 2)) != 0;
	static bool logged = false;
	if (!logged)
		logged = true, logf("gbm: native description line %s", ok ? "ok" : "FAILED");
}

bool native_build(uintptr_t w)
{
	// test 2026-10-19: "Button_S" is the horizontal yes/no row (3 fit on screen); "Button_L" is the vertical
	// list the result menu uses, 3 slots
	GVal a[2];
	a[0].type = 6, a[0].data = uint64_t(uintptr_t("Button_L"));
	const double n = double(g_rows.size());
	a[1].type = 5, std::memcpy(&a[1].data, &n, 8);
	// queued like the game's own SetButtonType: an immediate Invoke inside the game's window build was undone by
	// its queued "2 buttons" a moment later (the box stayed 2 buttons tall, test 2026-10-19)
	logf("gbm: native build: SetButtonType(Button_L, %zu)", g_rows.size());
	gb::fn<void(__fastcall *)(uintptr_t, const char *, GVal *, int)>(kInvokeQueued)(w, "_root.SetButtonType", a, 2);
	const bool ok = true;
	logf("gbm: native build: labels");
	for (int r = 0; r < int(g_rows.size()); ++r)
		set_label(w, r);
	// Survival's streak line / W6's challenge question at the top of the window (the field the game leaves empty here);
	// set even when empty, so a rebuild (W6: No -> the usual rows) clears the question
	{
		GVal m[2];
		m[0].type = 6, m[0].data = uint64_t(uintptr_t(g_message.c_str()));
		m[1].type = 5;
		gb::fn<uintptr_t(__fastcall *)(uintptr_t, const char *, GVal *, int)>(kInvoke)(
			w, "_root.WindowArea_mc.Window_mc.WindowContents_mc.DT_Message_mc.SetHtmlText", m, 2);
	}
	logf("gbm: native build: Start");
	// as the game's own build (0x49D600) goes on: play the window's "Start" (the movie lays the buttons out
	// then - layout + labels alone changed nothing on screen), then "Off" on unused slots
	gb::fn<void(__fastcall *)(uintptr_t, const char *, const char *)>(kGotoPlay)(w, "_root.WindowArea_mc", "Start");
	for (int i = int(g_rows.size()); i < 5; ++i) // only slots known to exist
		play_at(w, big_path(i), "Off");
	logf("gbm: native window: %zu rows (lang %s), SetButtonType %s", g_rows.size(), lang_code(), ok ? "ok" : "FAILED");
	return ok;
}

// The real Simple Select (SW_UI_CharacterSelect_Simple, 2026-11-09 recon) over the result window. Practice opens it
// through its CCharacterSelect owner (global exe+0x34D5B90, class vtable exe+0x27DE610 "CCharacterSelect::exec"; the
// same object lives the whole session, also on Ghost Battle's result screen, and runs its task list there):
// exe+0x3F25B0(owner + 0x50) makes the 0xD78-byte controller, +0x640 = 1 as Practice, then the owner waits for
// +0x5D8 != 0 (finished) and destroys it with exe+0x556440(owner + 0x50, obj). The panels: P1 at +0x688, CPU at
// +0xA00 (0x378 apart): +0x25C character id, +0x23C customized slot (Default 1-4, the presets, then the player's
// customizations), +0x218 side; +0x670 = 1 when backed out with B. Game thread only.
constexpr uintptr_t kSsCreate = 0x3F25B0, kSsDestroy = 0x556440, kCharSelectOwner = 0x34D5B90, kOwnerVtable = 0x27DE610;
struct SsResult { int p1_char = -1, p1_slot = 0, p1_side = 0, cpu_char = -1, cpu_slot = 0, cpu_side = 0, p1_listed = -1, cpu_listed = -1; bool cancelled = true; };
uintptr_t g_ss_obj = 0, g_ss_owner = 0;
int g_ss_cpu_last[2] = { -1, -1 }; // per panel: the list position char_refresh_hook last settled on (game thread; -1 = none yet)
bool ss_open()
{
	const uintptr_t base = t7::exe_base();
	uint64_t own = 0, vt = 0;
	if (g_ss_obj || !t7::rd(base + kCharSelectOwner, own) || !own || !t7::rd(uintptr_t(own), vt) || vt != base + kOwnerVtable)
	{
		logf("simple select: cannot open (open %p, owner %p)", (void *)g_ss_obj, (void *)own);
		return false;
	}
	g_ss_owner = uintptr_t(own);
	g_ss_cpu_last[0] = g_ss_cpu_last[1] = -1;
	gb::ss_clean_costumes();
	g_ss_obj = gb::fn<uintptr_t(__fastcall *)(uintptr_t)>(kSsCreate)(g_ss_owner + 0x50);
	if (g_ss_obj)
		*reinterpret_cast<volatile uint8_t *>(g_ss_obj + 0x640) = 1;
	logf("simple select: opened %p", (void *)g_ss_obj);
	return g_ss_obj != 0;
}
void ss_close()
{
	if (g_ss_obj)
		gb::fn<void(__fastcall *)(uintptr_t, uintptr_t)>(kSsDestroy)(g_ss_owner + 0x50, g_ss_obj);
	g_ss_obj = 0;
}
bool ss_poll(SsResult &r) // true once it is finished (then it is closed)
{
	uint8_t done = 0, cancel = 0;
	if (!g_ss_obj || !t7::rd(g_ss_obj + 0x5D8, done) || !done)
		return false;
	const uintptr_t p1 = g_ss_obj + 0x688, cpu = g_ss_obj + 0xA00;
	t7::rd(p1 + 0x25C, r.p1_char), t7::rd(p1 + 0x23C, r.p1_slot), t7::rd(p1 + 0x218, r.p1_side);
	t7::rd(cpu + 0x25C, r.cpu_char), t7::rd(cpu + 0x23C, r.cpu_slot), t7::rd(cpu + 0x218, r.cpu_side);
	t7::rd(p1 + 0x248, r.p1_listed), t7::rd(cpu + 0x248, r.cpu_listed); // how many costumes each list holds
	t7::rd(g_ss_obj + 0x670, cancel);
	r.cancelled = cancel != 0;
	logf("simple select: %s - P1 char %d slot %d of %d side %d, CPU char %d slot %d of %d side %d", r.cancelled ? "backed out" : "confirmed",
		r.p1_char, r.p1_slot, r.p1_listed, r.p1_side, r.cpu_char, r.cpu_slot, r.cpu_listed, r.cpu_side);
	ss_close();
	return true;
}

void (*g_files_tick)() = nullptr; // v2.0c: gamefile.hpp gfile::tick (set in main.cpp; both builds)
void (*g_game_tick)() = nullptr; // game thread, every frame of the menu tick (set by headers included later; both builds)
#ifndef T7_PUBLIC
void (*g_dev_game_tick)() = nullptr; // game-thread hook for dev recon code
// dev test (Ctrl+End): open it anywhere (e.g. in a fight) and log the result
std::atomic<bool> g_ss_req{ false };
bool g_ss_test = false;
void ss_test_tick()
{
	if (g_ss_req.exchange(false) && !g_ss_obj)
		g_ss_test = ss_open();
	SsResult r;
	if (g_ss_test && ss_poll(r))
		g_ss_test = false;
}
#endif

// The Stage row (2026-11-09): Simple Select's value rows are text variables - $OptionName_L0-2 / R0-2 (labels) and
// $OptionValue_L0-2 / R0-2 (values); rows 3-4 are commands only ($Command_L3 "Controller Setup", $Command_L4,
// $Command_R3), so a value row for the stage can only be one of rows 0-2. The CPU's row 2 (Side) is free: the game
// mirrors it from the player's side anyway (author's alternative). exe+0x47C5F0(obj, panel) refreshes a panel's side
// text when +0x8A0 changed (shown copy +0x8A4; $OptionValue_L2/R2 from keys chasel_msg_012/013) and mirrors the
// other panel. Hooked: on our Simple Select, CPU panel, cursor on row 2 (+0x200), it undoes the flip and steps the
// stage instead; the row's texts are rewritten every frame while it is open (simple_tick).
struct StageEntry { int id; const char *name; };
constexpr StageEntry kStageMenu[] = { { -1, "Random" }, { 0, "Mishima Dojo" }, { 1, "Forgotten Realm" }, { 2, "Jungle Outpost (evening)" }, { 53, "Jungle Outpost (day)" },
	{ 3, "Arctic Snowfall" }, { 4, "Twilight Conflict (day)" }, { 54, "Twilight Conflict (evening)" }, { 5, "Dragon's Nest" }, { 6, "Souq" }, { 7, "Devil's Pit" },
	{ 8, "Mishima Building" }, { 9, "Abandoned Temple" }, { 30, "Duomo di Sirio" }, { 31, "Arena" }, { 32, "G Corp Helipad (day)" },
	{ 33, "G Corp Helipad (night)" }, { 35, "Brimstone and Fire" }, { 36, "Precipice of Fate" }, { 37, "Violet Systems" },
	{ 39, "Kinder Gym" }, { 40, "Infinite Azure" }, { 41, "Geometric Plane" }, { 51, "Howard Estate" }, { 52, "Hammerhead" },
	{ 55, "Infinite Azure (night)" }, { 56, "Last Day on Earth" }, { 57, "Cave of Enlightenment" }, { 58, "Vermillion Gates" },
	{ 59, "Island Paradise" } };
int g_ss_stage = 0; // index into stage_menu() (game thread)
// W4 4.7 (author 2026-12-05): the row = the game's stages, then the Custom Slots in slot order (after Island Paradise);
// a Custom Slot's id is its own stage id (gb::set_stage / csf::fight_stage make the fight). None online.
struct StagePick { int id; std::string name; };
std::vector<StagePick> stage_menu()
{
	// v2.0 W5 5.10 (author 2026-12-05: the mod's own Ghost Battle menus follow Text add-ons, "for names only"): a
	// stage a Text add-on renames is listed under that name
	std::vector<StagePick> v;
	for (const StageEntry &e : kStageMenu)
	{
		const std::string n = e.id >= 0 ? addons::menu_stage_name(e.id) : std::string();
		v.push_back({ e.id, n.empty() ? std::string(e.name) : n });
	}
	for (const csf::FightSlot &f : csf::fight_slots())
	{
		const std::string n = addons::menu_stage_mod_name(f.name);
		v.push_back({ f.id, n.empty() ? f.name : n });
	}
	return v;
}
// The direction of the last Left / Right the game's own menu input reported while Simple Select is open
// (menu_rep_hook / menu_trig_hook below: keyboard and pads through the player's own bindings). Fix of 2026-12-05
// (author: on the keyboard, Left stepped the Stage row forward like Right): the Side row only FLIPS, so the
// direction has to come from the input - and it was read from the XInput pads and the Left ARROW key alone, so
// any other key or device bound to Left counted as Right.
std::atomic<int> g_ss_dir{ 0 };
std::atomic<ULONGLONG> g_ss_dir_t{ 0 };
void ss_note_dir(const uint32_t *out)
{
	if (!out || g_state != kSimple)
		return;
	const uint32_t d = *out & (kInLeft | kInRight);
	if (d == kInLeft || d == kInRight)
		g_ss_dir = d == kInLeft ? -1 : 1, g_ss_dir_t = GetTickCount64();
}
using SideRefreshFn = void(__fastcall *)(uintptr_t, int);
SideRefreshFn g_side_refresh_orig = nullptr;
void __fastcall side_refresh_hook(uintptr_t obj, int panel)
{
	int32_t cursor = -1, side = 0, shown = 0;
	if (obj && obj == g_ss_obj && panel == 1 && t7::rd(obj + 0xA00 + 0x200, cursor) && cursor == 2 &&
		t7::rd(obj + 0xA00 + 0x218, side) && t7::rd(obj + 0xA00 + 0x21C, shown) && side != shown)
	{
		*reinterpret_cast<volatile int32_t *>(obj + 0xA00 + 0x218) = shown; // no side change: the stage instead
		bool left = false;
		const ULONGLONG dir_t = g_ss_dir_t;
		const bool from_game = dir_t && GetTickCount64() - dir_t < 250; // the press that made this flip
		if (from_game)
			left = g_ss_dir < 0;
		else // the menu input hooks are not on: the pads and the arrow key, as before
		{
			for (DWORD i = 0; i < 4; ++i)
			{
				XINPUT_STATE xs{};
				if (g_xi_orig && g_xi_orig(i, &xs) == ERROR_SUCCESS)
					left |= (xs.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_LEFT) || xs.Gamepad.sThumbLX < -16000;
			}
			left |= (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0;
		}
		const std::vector<StagePick> menu = stage_menu();
		const int n = int(menu.size());
		g_ss_stage = (std::min(g_ss_stage, n - 1) + (left ? n - 1 : 1)) % n;
		logf("simple select: stage %s (%s, read from %s)", menu[size_t(g_ss_stage)].name.c_str(), left ? "left" : "right",
			from_game ? "the game's menu input" : "the pads / arrow key");
		return;
	}
	g_side_refresh_orig(obj, panel);
}
// Ghost characters only in the CPU's Character row (author's design). exe+0x47C010(obj, panel) refreshes a panel's
// character when its list position (+0x220) differs from the shown one (+0x224): the list is a map at obj+0x678
// (size obj+0x680), exe+0x476580(map, &iterator, &position) finds the entry, its +0x28 = character id; then the name
// text, +0x25C and the costume slot. The row's left / right only moves the position, so before the refresh the
// position keeps stepping the same way (wrapping) to the next character with a Ghost profile. P1 is not limited.
int ss_char_at(uintptr_t obj, int pos)
{
	uintptr_t it[2] = {}, head = 0, node = 0;
	int32_t key = pos, ch = -1;
	gb::fn<void(__fastcall *)(uintptr_t, uintptr_t *, int32_t *)>(0x476580)(obj + 0x678, it, &key);
	node = it[0];
	t7::rd(obj + 0x678, head);
	return node && node != head && t7::rd(node + 0x28, ch) ? ch : -1;
}
using CharRefreshFn = void(__fastcall *)(uintptr_t, int);
CharRefreshFn g_char_refresh_orig = nullptr;
// v2.0 W7 Mokujin M3 (2026-12-22, author: never in the CPU's list, never a Ghost Battle opponent): the list position the CPU's row
// skips in every Simple Select (his entry; -1 = none) and a call before each refresh (moku_names.hpp)
int (*g_ss_hidden_pos)(uintptr_t obj) = nullptr;
void (*g_ss_refresh_cb)(uintptr_t obj, int panel) = nullptr;
uintptr_t g_ss_cpu_obj[2] = {}; // the object g_ss_cpu_last[panel] belongs to
// v2.0 task 2 / 3 (2026-12-24, vs_ghost.hpp): VS Ghost Opponent / Ghost VS Ghost run VS's two-player Simple Select, where a Ghost's
// panel may be either (or both): g_ss_hide_panels(obj) = bit k set = panel k's list skips the hidden entry (-1 = the usual: panel 1);
// g_ss_slot_of(obj, panel, slot) = the controller slot whose buttons that panel really gets (the mode routes the player's to it)
int (*g_ss_hide_panels)(uintptr_t obj) = nullptr;
int (*g_ss_slot_of)(uintptr_t obj, int panel, int slot) = nullptr;
int ss_hide_mask(uintptr_t obj) { const int m = g_ss_hide_panels && obj ? g_ss_hide_panels(obj) : -1; return m >= 0 ? m : 2; }
bool ss_hides(uintptr_t obj, int panel) { return (panel == 0 || panel == 1) && ((ss_hide_mask(obj) >> panel) & 1); }
uintptr_t ss_panel(uintptr_t obj, int panel) { return obj + 0x688 + uintptr_t(panel & 1) * 0x378; }
struct { uintptr_t obj = 0; int panel = 1, pre = -1, pos = -1; } g_ss_keep; // ss_input_hook: the position it set before the game's step, the one before that
bool ss_cpu_shows(uintptr_t obj, int q, int hidden, bool ghosts)
{
	const ghost::Brain *b = g_brain;
	return q != hidden && (!ghosts || (b && b->profiles.count(ss_char_at(obj, q))));
}
// The CPU row's left / right (2026-12-22, author: holding right ran round and round past the last Ghost (Leroy) / past Lidia - the game
// itself wraps at the list's ends only on a PRESS and stops there while the button is HELD). The panel's input 0x479C10(obj, task, panel)
// steps +0x220 (exe 0x479E2D left / 0x479E76 right; trigger bits from 0x3ED5F0 wrap, repeat bits from 0x3ED510 stop at the end; input
// object [0x34D5B78], player = obj +0x641 ? panel : 2; left = bit 2, right = bit 3, left first) and refreshes (0x47C010) at its end.
// With entries the CPU row does not show, the position is set before the call so that the game's own step lands on the next shown entry
// (a press may wrap), or - held, none left that way - on the list's real end, where the game stops silently; the refresh inside the call
// and the code after it put the old position back whenever the game did not step (g_ss_keep).
constexpr uintptr_t kSsInput = 0x479C10, kInputObj = 0x34D5B78, kInTrig = 0x3ED5F0, kInRep = 0x3ED510;
using SsInputFn = uintptr_t(__fastcall *)(uintptr_t, uintptr_t, int);
SsInputFn g_ss_input_orig = nullptr;
uintptr_t __fastcall ss_input_hook(uintptr_t obj, uintptr_t task, int panel)
{
	const ghost::Brain *b = g_brain;
	const bool ghosts = b && !b->profiles.empty() && obj && obj == g_ss_obj;
	const int hidden = g_ss_hidden_pos && obj ? g_ss_hidden_pos(obj) : -1;
	const uintptr_t p = ss_panel(obj, panel), base = t7::exe_base();
	int32_t pos = -1, row = -1;
	uint64_t count = 0, in = 0;
	uint8_t on = 0, decided = 1, two = 0;
	float wait = 1.f;
	if (!obj || !ss_hides(obj, panel) || (!ghosts && hidden < 0) || !t7::rd(obj + 0x642, on) || !on || !t7::rd(p + 0x256, decided) || decided == 1 ||
		!t7::rd(p + 0x20C, row) || row != 0 || !t7::rd(obj + 0x5C8, wait) || wait > 0.f || !t7::rd(p + 0x220, pos) || !t7::rd(obj + 0x680, count) ||
		count < 2 || count >= 256 || pos < 0 || pos >= int(count) || !t7::rd(base + kInputObj, in) || !in)
		return g_ss_input_orig(obj, task, panel);
	t7::rd(obj + 0x641, two);
	int player = two ? panel : 2;
	if (g_ss_slot_of)
		player = g_ss_slot_of(obj, panel, player);
	uint32_t trig = 0, rep = 0;
	gb::fn<void(__fastcall *)(uintptr_t, uint32_t *, int)>(kInTrig)(uintptr_t(in), &trig, player);
	gb::fn<void(__fastcall *)(uintptr_t, uint32_t *, int)>(kInRep)(uintptr_t(in), &rep, player);
	const bool left = ((trig | rep) >> 2) & 1, right = !left && (((trig | rep) >> 3) & 1);
	if (!left && !right)
		return g_ss_input_orig(obj, task, panel);
	const bool press = ((trig >> (left ? 2 : 3)) & 1) != 0;
	const int n = int(count), step = left ? -1 : 1;
	int to = -1;
	for (int k = 1, q = pos; k < n; ++k)
	{
		q += step;
		if (q < 0 || q >= n)
		{
			if (!press)
				break; // held: the game stops at the end
			q = (q + n) % n;
		}
		if (ss_cpu_shows(obj, q, hidden, ghosts))
		{
			to = q;
			break;
		}
	}
	const int pre = to >= 0 ? (right ? (to == 0 ? n - 1 : to - 1) : (to == n - 1 ? 0 : to + 1)) : (right ? n - 1 : 0);
	g_ss_keep.obj = obj, g_ss_keep.panel = panel, g_ss_keep.pre = pre, g_ss_keep.pos = pos;
	*reinterpret_cast<volatile int32_t *>(p + 0x220) = pre;
	const uintptr_t r = g_ss_input_orig(obj, task, panel);
	int32_t now = -1;
	if (t7::rd(p + 0x220, now) && now == pre)
		*reinterpret_cast<volatile int32_t *>(p + 0x220) = pos; // the game did not step (held at the end, or no input taken)
	else if (to >= 0 && now == to)
		g_ss_cpu_last[panel & 1] = to;
	g_ss_keep = {};
	return r;
}
void __fastcall char_refresh_hook(uintptr_t obj, int panel)
{
	if (g_ss_refresh_cb && obj)
		g_ss_refresh_cb(obj, panel);
	if (obj && g_ss_keep.obj == obj && g_ss_keep.panel == panel)
		if (int32_t cur = -1; t7::rd(ss_panel(obj, panel) + 0x220, cur) && cur == g_ss_keep.pre)
			*reinterpret_cast<volatile int32_t *>(ss_panel(obj, panel) + 0x220) = g_ss_keep.pos; // inside ss_input_hook's call: the game did not step
	const ghost::Brain *b = g_brain;
	const bool ghosts = b && !b->profiles.empty() && obj && obj == g_ss_obj; // Ghost Battle's own: Ghost characters only
	const int hidden = g_ss_hidden_pos && obj ? g_ss_hidden_pos(obj) : -1;
	int32_t pos = 0, shown = 0;
	uint64_t count = 0;
	const uintptr_t p = ss_panel(obj, panel);
	const bool hides = obj && ss_hides(obj, panel);
	if (hides && obj != g_ss_cpu_obj[panel & 1])
		g_ss_cpu_obj[panel & 1] = obj, g_ss_cpu_last[panel & 1] = -1;
	if ((ghosts || hidden >= 0) && hides && t7::rd(p + 0x220, pos) && t7::rd(p + 0x224, shown) &&
		pos != shown && t7::rd(obj + 0x680, count) && count > 0 && count < 256)
	{
		const int n = int(count);
		// direction (author 2026-11-16: after a skip, e.g. left from Lee over Law to Lars, right from Lars stuck -
		// the old guess from +0x224 said "left", since +0x224 does not follow our skip): the left / right handler
		// (exe+0x479E2D / 0x479E76) steps +0x220 by one from where WE put it, so compare with our own last position
		int step;
		const int last = g_ss_cpu_last[panel & 1];
		if (last >= 0 && last < n && pos != last)
		{
			const int d = (pos - last + n) % n;
			step = d <= n / 2 ? 1 : -1;
		}
		else
		{
			step = pos - shown;
			step = (step == 1 || step < -1) ? 1 : -1; // +1, or a wrap from the end to the start = right
		}
		int k = 0;
		const int asked = pos;
		const auto ok = [&](int q) { return ss_cpu_shows(obj, q, hidden, ghosts); };
		while (k++ < n && !ok(pos))
			pos = (pos + step + n) % n;
		*reinterpret_cast<volatile int32_t *>(p + 0x220) = pos;
		if (pos == shown) // the refresh would see nothing to do: -1 = "refresh", as the game sets it (exe+0x47A8A4)
			*reinterpret_cast<volatile int32_t *>(p + 0x224) = -1;
		g_ss_cpu_last[panel & 1] = pos;
		if (pos != asked)
			logf("simple select: CPU list position %d (char %d%s) -> %d (char %d%s; from %d, step %+d, shown %d)", asked,
				ss_char_at(obj, asked), asked == hidden ? ", Mokujin's entry" : "", pos, ss_char_at(obj, pos), ghosts ? ", a Ghost" : "", last, step, shown);
	}
	g_char_refresh_orig(obj, panel);
}

void ss_stage_texts() // game thread: the CPU's row 2 shows the stage
{
	uintptr_t w = 0;
	if (!g_ss_obj || !t7::rd(g_ss_obj + 0x40, w) || !w)
		return;
	auto set = [&](const char *var, const char *text) {
		gb::fn<void(__fastcall *)(uintptr_t, const char *, const char *, const char *, bool, bool, int)>(kSetTextVar)(
			w, var, lang_code(), text, false, false, 0x400);
	};
	set("$OptionName_R2", "Stage");
	{
		const std::vector<StagePick> menu = stage_menu();
		if (g_ss_stage < 0 || g_ss_stage >= int(menu.size()))
			g_ss_stage = 0; // a Custom Slot that is gone: Random
		set("$OptionValue_R2", menu[size_t(g_ss_stage)].name.c_str());
	}
}

// "Choose a specific Opponent and Stage" (author's design, v1.2a): Simple Select opens over the result window; the
// pads go to it (xi_hook passes them through) and the window's input waits (its timer +0xC8 > 0 skips its input,
// see exe+0x49D1E3). Confirm: the CPU panel's character and costume become the next fight (a regular fight), then
// the window's own "next match" is pressed; Back: the end-of-match menu again. The P1 panel needs nothing from us:
// Simple Select writes it into the next fight's settings itself (test 2026-11-09: Kazuya -> Leo in a custom slot).
std::atomic<bool> g_ss_want{ false };
void press(std::vector<Step> script, int st);
void simple_tick() // game thread, while g_state == kSimple
{
	const uintptr_t d = g_dialog;
	if (!t7::result_up())
	{
		ss_close();
		g_state = kIdle;
		logf("simple select: the result window closed - closed it too");
		return;
	}
	const uintptr_t w = dlg_wrapper();
	if (g_ss_want.exchange(false))
	{
		if (!ss_open())
		{
			g_state = kOpen, g_armed = false;
			return;
		}
		g_ss_stage = 0; // Random
		// Simple Select draws behind the result window (author's test): hide the window meanwhile - "Off" on its
		// window area, as the game does when it closes it
		if (w)
			play_at(w, "_root.WindowArea_mc", "Off");
	}
	if (d)
		*reinterpret_cast<volatile double *>(d + 0xC8) = 0.5; // the window ignores the pads meanwhile
	ss_stage_texts();
	if (g_ss_obj)
		gb::ss_restore_tick(g_ss_obj);
	SsResult r;
	if (!ss_poll(r))
		return;
	if (d)
		*reinterpret_cast<volatile double *>(d + 0xC8) = 0.0;
	if (r.cancelled || r.cpu_char < 0)
	{
		// back to the end-of-match menu: the window comes back with our rows (as when it first opened)
		ghost::Brain *nb = g_brain;
		if (w && nb && nb->cfg.gb_native_menu)
			g_built = native_build(w), g_built_seq = g_cursor_seq, g_shown = -1;
		else if (w) // overlay mode: just the game's own window back under the overlay
			gb::fn<void(__fastcall *)(uintptr_t, const char *, const char *)>(kGotoPlay)(w, "_root.WindowArea_mc", "Start");
		g_state = kOpen, g_armed = false;
		return;
	}
	gb::Choice c;
	c.ch = r.cpu_char, c.exact = true;
	if (ghost::Brain *b = g_brain)
	{
		auto by_char = gb::ghosts_by_char(b);
		if (const auto it = by_char.find(c.ch); it != by_char.end() && !it->second.empty())
			c.name = gb::ghost_name(it->second[gb::g_rng() % it->second.size()]);
	}
	gb::ss_costume(c.ch, r.cpu_slot, c.costume, c.own, r.cpu_listed);
	{
		const std::vector<StagePick> menu = stage_menu();
		c.stage = menu[size_t(g_ss_stage >= 0 && g_ss_stage < int(menu.size()) ? g_ss_stage : 0)].id; // -1 = Random (the usual random stage)
	}
	c.my_ch = r.p1_char;
	if (r.p1_char >= 0)
		gb::ss_costume(r.p1_char, r.p1_slot, c.my_costume, c.my_own, r.p1_listed);
	{
		std::lock_guard lk(gb::g_choice_mx);
		gb::g_choice = c;
	}
	logf("simple select: next fight vs char %d (%s), costume slot %d, custom slot %d, stage %d", c.ch, c.name.empty() ? "no ranked ghost" : "a ranked ghost",
		c.costume, c.own, c.stage);
	press({ { 0, 150 }, { XINPUT_GAMEPAD_A, 120 }, { 0, 300 } }, kPress);
}

// The game's menu sounds (author 2026-11-16: our cursor was silent, and "Choose a specific Opponent and Stage" had no
// confirm sound - the other options confirm through the game's window, which plays its own). The dialog update plays
// them as exe+0x441270(exe+0x440D10(), id): 0x111 = cursor move (after its cursor function, 0x49D2A9), 0x110 =
// confirm (after Decide, 0x49D2F9). Requested from tick() (render thread), played here on the game thread.
std::atomic<bool> g_snd_move{ false }, g_snd_ok{ false };
void ui_sound(int id)
{
	const uintptr_t m = gb::fn<uintptr_t(__fastcall *)()>(0x440D10)();
	if (m)
		gb::fn<uint64_t(__fastcall *)(uintptr_t, int)>(0x441270)(m, id);
}

// game thread, once a frame (native_tick_guarded)
void native_tick()
{
	if (g_snd_move.exchange(false))
		ui_sound(0x111);
	if (g_snd_ok.exchange(false))
		ui_sound(0x110);
	hud::tick();
	warmup_hud::tick();
	secret::frame(); // v2.0 W6: the streak's bookkeeping (mode_secret.hpp)
	boss::frame();   // v2.0 W6 Build 1: the secret boss herself (secret_boss.hpp)
	if (g_files_tick)
		g_files_tick(); // v2.0c: the game's file manager for our reads (gamefile.hpp)
	if (g_game_tick)
		g_game_tick(); // v2.0 W7 Mokujin (both builds since 2026-12-22): moku_test.hpp / moku_model.hpp
#ifndef T7_PUBLIC
	ss_test_tick();
	if (g_dev_game_tick)
		g_dev_game_tick(); // RECON (v2.0 spikes): set by recon headers included later
#endif
	if (g_state == kSimple)
		return simple_tick();
	ghost::Brain *b = g_brain;
	const int st = g_state;
	if (!b || !b->cfg.gb_native_menu || (st != kOpen && st != kPress))
	{
		if (g_built)
			g_dialog = 0; // that window is closing; the next one is found again
		g_built = false, g_shown = -1, g_built_seq = -1;
		return;
	}
	const uintptr_t w = dlg_wrapper();
	if (!w)
		return;
	// (re)build once the game's own build is done: 300 ms after the menu opened, and again whenever the game
	// runs its cursor function (the last step of its build)
	const int seq = g_cursor_seq;
	if (GetTickCount64() - g_open_t >= 300 && seq != g_built_seq)
	{
		g_built = native_build(w), g_built_seq = seq, g_shown = -1;
		if (!g_built)
			return;
	}
	if (!g_built)
		return;
	const int row = g_row;
	if (row != g_shown)
	{
		for (int r = 0; r < int(g_rows.size()); ++r)
			play_at(w, big_path(r), r == row ? "Select" : "Normal");
		g_shown = row;
		set_info(w, g_items[g_sel].desc);
	}
	for (int r = 0; r < int(g_rows.size()); ++r) // left/right changed a row's choice
		if (row_label(r) != g_label_shown[r])
			set_label(w, r);
	g_decide = false; // the game's own Decide is moved onto our row (decide_hook)
}

std::string char_name(ghost::Brain *b, int ch)
{
	const auto it = b->profile_names.find(ch);
	if (it == b->profile_names.end() || it->second.empty())
		return "character " + std::to_string(ch);
	const std::string n = it->second.front().substr(0, it->second.front().rfind("-P"));
	std::string out; // profile names drop the space: DevilJin -> Devil Jin, LuckyChloe -> Lucky Chloe
	for (size_t i = 0; i < n.size(); ++i)
		out += (i && std::isupper(uint8_t(n[i])) && std::islower(uint8_t(n[i - 1])) ? " " : "") + std::string(1, n[i]);
	return out;
}

// ... for the end-of-match menu's rows: the name a Text add-on gives the character, else the mod's own (5.10)
std::string menu_char_name(ghost::Brain *b, int ch)
{
	const std::string n = addons::menu_char_name(ch);
	return n.empty() ? char_name(b, ch) : n;
}

std::mutex g_open_mx;
bool try_open(ghost::Brain *b); // open() once per result window, from whichever thread sees it first

void make_rows(); // the rows from g_items

// v2.0 Survival (design doc section 6): win -> "N wins", Next Battle / Return to Main Menu; loss -> "Total Wins: N"
// (+ best / new record), Return to Main Menu only. The streak and the carried health are taken here, once per result.
bool survival_items(ghost::Brain *b)
{
	if (modes::g_active != modes::kSurvival)
		return false;
	const uintptr_t me = gb::player_info(1);
	int32_t side = 0;
	if (me)
		t7::rd(me + 0x68, side);
	side = side ? 1 : 0;
	const int mine = t7::read_global(0x34CD4E0 + (side ? 0x110 : 0x20)), theirs = t7::read_global(0x34CD4E0 + (side ? 0x20 : 0x110));
	const bool won = mine > theirs;
	if (won)
	{
		++modes::g_survival_wins;
		const int pm = g_fight_permille[side];
		g_carry_side = side;
		g_carry_permille = pm >= 0 ? pm : 1000;
		logf("survival: health at the end of the fight %d.%d%%", g_carry_permille / 10, g_carry_permille % 10);
		char m[64];
		snprintf(m, sizeof m, "%d %s", modes::g_survival_wins, modes::g_survival_wins == 1 ? "win" : "wins");
		g_message = m;
		auto by_char = gb::ghosts_by_char(b);
		by_char.erase(gb::g_cur_ch);
		Item next{ "Next Battle", kSurvivalNext, -1, {}, "Next Battle" };
		if (!by_char.empty())
		{
			auto it = by_char.begin();
			std::advance(it, gb::g_rng() % by_char.size());
			next.ch = it->first, next.name = gb::ghost_name(it->second[gb::g_rng() % it->second.size()]);
		}
		next.desc = "Fight the next Ghost. Your health carries over, plus 10%.";
		g_items.push_back(next);
	}
	else
	{
		const int total = modes::g_survival_wins, best = modes::survival_best();
		char m[96];
		if (total > best)
		{
			modes::set_int("survival_best", total);
			snprintf(m, sizeof m, "Total Wins: %d   New record!", total);
		}
		else
			snprintf(m, sizeof m, "Total Wins: %d   Best: %d", total, best);
		g_message = m;
		g_carry_permille = -1;
		logf("survival: run over - %d wins (best %d)", total, std::max(total, best));
	}
	Item quit{ "Return to Main Menu", kMainMenu, -1, {}, "Main Menu" };
	quit.desc = won ? "End the Survival run and return to the Main Menu." : "Return to the Main Menu.";
	g_items.push_back(quit);
	logf("survival: fight %s (%d-%d) - %s", won ? "won" : "lost", mine, theirs, g_message.c_str());
	return true;
}

// v2.0 W3 Team Battle (design doc section 5; author 2026-11-25): the loser's fighter is out, both on a draw; the winner
// stays with their health (+10% next fight). More to come: "Next Battle" / "Return to Main Menu"; a team out: "Player 1
// wins!" / "CPU wins!" / "Draw" (Return to Character Select comes with the team select, W3 step 5).
bool team_items()
{
	if (modes::g_active != modes::kTeam)
		return false;
	modes::Team &t = modes::g_team;
	const uintptr_t me = gb::player_info(1);
	int32_t side = 0;
	if (me)
		t7::rd(me + 0x68, side);
	side = side ? 1 : 0;
	const int mine = t7::read_global(0x34CD4E0 + (side ? 0x110 : 0x20)), theirs = t7::read_global(0x34CD4E0 + (side ? 0x20 : 0x110));
	const int pm[2] = { g_fight_permille[side].load(), g_fight_permille[side ^ 1].load() }; // [0] the player's fighter, [1] the CPU's
	const char *how = mine > theirs ? "won" : mine < theirs ? "lost" : "draw";
	if (mine >= theirs)
		++t.at[1]; // the CPU's fighter is out
	if (mine <= theirs)
		++t.at[0]; // the player's fighter is out
	++t.fights;
	g_carry_permille = -1;
	if (mine != theirs && !t.over())
	{
		const int w = mine > theirs ? 0 : 1; // the winner stays: their health carries over
		g_carry_side = w == 0 ? side : side ^ 1;
		g_carry_permille = pm[w] >= 0 ? pm[w] : 1000;
	}
	logf("team: fight %d %s (%d-%d, health you %d / cpu %d permille) - left: you %d, cpu %d%s", t.fights, how, mine, theirs, pm[0], pm[1],
		int(t.ch[0].size()) - std::min(t.at[0], int(t.ch[0].size())), int(t.ch[1].size()) - std::min(t.at[1], int(t.ch[1].size())),
		g_carry_permille >= 0 ? (g_carry_side == side ? " - your fighter stays" : " - the CPU's fighter stays") : "");
	if (t.over())
	{
		const bool you_out = t.at[0] >= int(t.ch[0].size()), cpu_out = t.at[1] >= int(t.ch[1].size());
		g_message = you_out && cpu_out ? "Draw" : cpu_out ? "Player 1 wins!" : "CPU wins!";
		logf("team: run over - %s", g_message.c_str());
	}
	else
	{
		Item next{ "Next Battle", kSurvivalNext, -1, {}, "Next Battle" };
		next.desc = "Fight the next battle. The winner's health carries over, plus 10%.";
		g_items.push_back(next);
	}
	Item quit{ "Return to Main Menu", kMainMenu, -1, {}, "Main Menu" };
	quit.desc = t.over() ? "Return to the Main Menu." : "End the Team Battle and return to the Main Menu.";
	g_items.push_back(quit);
	return true;
}

void confirm(ghost::Brain *b);
// v2.0 Ghost Tournament match (W2 step 5): the result goes to the bracket and the window is left straight away through
// its own "Return to Main Menu" (the tournament reopens the bracket on the main menu)
// the result window of a tournament fight closes itself at once: its movie is not shown (author's test 2026-11-23: it
// flashed up after the win pose); _root scaled to 0, put back when the bracket is shown (restore_tourney_result)
uintptr_t g_tr_w = 0;
double g_tr_sx = 100, g_tr_sy = 100;
void restore_tourney_result()
{
	if (!g_tr_w)
		return;
	hud::DisplayInfo di;
	if (hud::clip_info(g_tr_w, "_root", di, 0))
		hud::di_d(di, 0x18) = g_tr_sx, hud::di_d(di, 0x20) = g_tr_sy, hud::clip_info(g_tr_w, "_root", di, 0x18);
	g_tr_w = 0;
}
bool tournament_items()
{
	if (modes::g_active != modes::kTournament)
		return false;
	if (const uintptr_t w = dlg_wrapper(); w && !g_tr_w)
	{
		hud::DisplayInfo di;
		if (hud::clip_info(w, "_root", di, 0))
		{
			g_tr_sx = hud::di_d(di, 0x18), g_tr_sy = hud::di_d(di, 0x20), g_tr_w = w;
			hud::di_d(di, 0x18) = 0, hud::di_d(di, 0x20) = 0;
			hud::clip_info(w, "_root", di, 0x18);
		}
	}
	const uintptr_t me = gb::player_info(1);
	int32_t side = 0;
	if (me)
		t7::rd(me + 0x68, side);
	side = side ? 1 : 0;
	const int mine = t7::read_global(0x34CD4E0 + (side ? 0x110 : 0x20)), theirs = t7::read_global(0x34CD4E0 + (side ? 0x20 : 0x110));
	logf("tourney: match over %d-%d", mine, theirs);
	gb::renamed_restore(); // the ranked ghost gets its own name back
	int32_t my_char = -1;
	t7::rd(t7::exe_base() + (side ? t7::kLiveP2 : t7::kLiveP1) + 0xDC, my_char);
	if (g_tourney_result)
		g_tourney_result(mine > theirs, mine, theirs, my_char);
	g_items.push_back({ "Return to Main Menu", kMainMenu, -1, {}, "Main Menu" });
	return true;
}

// v2.0 W6 step 3 (mode_secret.hpp; author 2026-12-06): the challenge question (Yes / No, the cursor on Yes), and after
// the boss fight only Continue / Return to Main Menu (never a rematch). Also used with F1's end-of-match menu switched off
// (the question still comes up - author): then No and the after-boss window offer Continue / Return to Main Menu.
bool secret_items(ghost::Brain *b)
{
	if (modes::g_active != modes::kGhostBattle)
		return false;
	const int w = secret::window();
	if (w == secret::kQuestion)
	{
		g_message = "You have been challenged by a Mysterious Opponent. Do you accept?";
		g_items.push_back({ "Yes", kSecretYes, -1, {}, "Yes", "Accept the challenge." });
		g_items.push_back({ "No", kSecretNo, -1, {}, "No", "Decline the challenge." });
		return true;
	}
	if (w == secret::kAfterBoss) // W6 step 5 (author 2026-12-06): no menu - the result screen, then straight on to a random
	{                             // Ghost: its one hidden row is pressed by the screen (mode_secret_result.hpp)
		g_items.push_back({ "Continue", kContinue, -1, {}, "Continue", "Fight a random Ghost on a random stage." });
		secret::result_start(secret::g_boss_won);
		return true;
	}
	if (!b->cfg.gb_end_menu)
	{
		g_items.push_back({ "Continue", kContinue, -1, {}, "Continue", "Fight a random Ghost on a random stage." });
		g_items.push_back({ "Return to Main Menu", kMainMenu, -1, {}, "Main Menu", "Quit Ghost Battle and return to the Main Menu." });
		return true;
	}
	return false;
}

void open(ghost::Brain *b)
{
	g_items.clear();
	g_message.clear();
	gb::addon_name_restore(); // v2.0 W5 5.10: the match is over - the ranked ghost gets its own name back (Rematch finds it by it)
	if (modes::g_active == modes::kGhostBattle)
		secret::settle(); // W6: the match's result first - the rows depend on it
	if (tournament_items())
	{
		make_rows();
		g_row = 0;
		for (auto &x : g_sub)
			x = 0;
		g_sel = 0, g_chosen = -1, g_armed = false;
		g_in_trig = 0, g_press_idx = -1;
		g_open_t = GetTickCount64();
		g_state = kOpen;
		confirm(b); // straight back to the main menu
		return;
	}
	if (survival_items(b) || team_items() || secret_items(b))
	{
		make_rows();
		g_row = 0;
		for (auto &x : g_sub)
			x = 0;
		g_sel = 0, g_chosen = -1, g_armed = false;
		g_in_trig = 0, g_press_idx = -1;
		g_open_t = GetTickCount64();
		g_state = kOpen;
		logf("gbm: end-of-match menu open (%s, %zu rows)", modes::kNames[modes::g_active], g_rows.size());
		return;
	}
	const std::string cur = gb::g_cur_ch >= 0 ? menu_char_name(b, gb::g_cur_ch) : "";
	g_items.push_back({ cur.empty() ? "Rematch" : "Rematch  -  " + cur, kRematch, -1, {}, "Same stage" });
	g_items.push_back({ "Rematch on a new stage", kRematchStage, -1, {}, "New stage" });
	// three different next opponents (ranked ghosts with a Ghost profile, never the current one)
	auto by_char = gb::ghosts_by_char(b);
	by_char.erase(gb::g_cur_ch);
	std::vector<int> chars;
	for (const auto &[ch, v] : by_char)
		chars.push_back(ch);
	std::shuffle(chars.begin(), chars.end(), gb::g_rng);
	for (size_t i = 0; i < chars.size() && i < 3; ++i)
	{
		const auto &v = by_char[chars[i]];
		g_items.push_back({ "Next Opponent:  " + menu_char_name(b, chars[i]), kNext, chars[i], gb::ghost_name(v[gb::g_rng() % v.size()]), menu_char_name(b, chars[i]) });
	}
	g_items.push_back({ "Choose a specific Opponent and Stage", kSpecific, -1, {}, "Specific" });
	g_items.push_back({ "Return to Character Select", kCharSelect, -1, {}, "Character Select" });
	g_items.push_back({ "Return to Main Menu", kMainMenu, -1, {}, "Main Menu" });
	for (Item &it : g_items) // the native window's description line (as the VS menu's)
		it.desc = it.action == kRematch ? "Fight the same opponent again on the same stage."
			: it.action == kRematchStage ? "Fight the same opponent again on a new stage."
			: it.action == kNext ? "Fight " + it.choice + " next."
			: it.action == kSpecific ? "Choose the next opponent, costumes and stage yourself."
			: it.action == kCharSelect ? "Return to the Character Select screen."
			: "Quit Ghost Battle and return to the Main Menu.";
	make_rows();
	g_row = 0;
	for (auto &x : g_sub)
		x = 0;
	g_sel = 0, g_chosen = -1, g_armed = false;
	g_in_trig = 0, g_press_idx = -1;
	g_open_t = GetTickCount64();
	g_state = kOpen;
	logf("gbm: end-of-match menu open (%zu next opponents, %zu rows)", std::min<size_t>(chars.size(), 3), g_rows.size());
}

void make_rows()
{
	// 5 rows (author's choice, 2026-11-09; 6 separate rows worked too - the window has Button_L5): Rematch < Same
	// stage | New stage >, Next Opponent < x >, Choose a specific Opponent and Stage, Character Select, Main Menu
	g_rows.clear();
	for (int i = 0; i < int(g_items.size()); ++i)
	{
		const Item &it = g_items[i];
		if (it.action == kRematchStage)
			g_rows.back().items.push_back(i), g_rows.back().title = "Rematch";
		else if (it.action == kNext && !g_rows.empty() && g_items[g_rows.back().items[0]].action == kNext)
			g_rows.back().items.push_back(i);
		else
			g_rows.push_back({ it.action == kNext ? "Next Opponent" : it.label, { i } });
	}
	if (int(g_rows.size()) > kMaxRows)
		g_rows.resize(kMaxRows);
}

bool try_open(ghost::Brain *b)
{
	std::lock_guard lk(g_open_mx);
	if (g_state != kIdle || g_handled || !b->cfg.ghost_battle)
		return false;
	// F1's "End-of-match menu" is Ghost Battle's own choice: Ghost Tournament, Survival and Team Battle go on through this
	// window, so it always opens for them (up to v2.0b, switched off, they fell back into plain Ghost Battle)
	if (!b->cfg.gb_end_menu && modes::g_active == modes::kGhostBattle) // W6: the challenge question and the after-boss window
	{                                                                    // come up even then (author)
		secret::settle();
		if (secret::window() == secret::kNormal)
			return false;
	}
	open(b);
	return true;
}

// The game's own window build (0x49D600(dialog), run from the dialog's update when its countdown +0xB8 ends).
// Our 5 rows went in 300 ms later, so the vanilla 2-button window showed first (fading in, ~9 frames; video
// 2026-10-19). Now they go in right after the game's build, in the same frame.
using BuildFn = void(__fastcall *)(uintptr_t);
BuildFn g_build_orig = nullptr;
// The window box is sized when its "Start" animation first plays, inside the game's build, from the count
// in the game's own SetButtonType (queued via 0x450F90). Changing the layout afterwards in the same frame
// left a 2-button box under our 5 rows (playing "Start" again on the same frame does nothing; tests
// 2026-10-19). So while the game builds our window, its SetButtonType count becomes our row count.
using InvokeQueuedFn = void(__fastcall *)(uintptr_t, const char *, GVal *, int);
InvokeQueuedFn g_invq_orig = nullptr;
std::atomic<int> g_build_rows{ 0 }; // > 0 while the game builds the window we take over
void __fastcall invq_hook(uintptr_t w, const char *method, GVal *args, int argc)
{
	const int rows = g_build_rows;
	if (rows > 0 && argc == 2 && args && method && std::strcmp(method, "_root.SetButtonType") == 0)
	{
		GVal a[2] = { args[0], args[1] }; // the game's own arguments, with our count (the call copies them)
		const double n = rows;
		std::memcpy(&a[1].data, &n, 8);
		g_invq_orig(w, method, a, argc);
		return;
	}
	g_invq_orig(w, method, args, argc);
	hud::msg_seen(w); // round messages (hud.hpp)
}

void __fastcall build_hook(uintptr_t dlg)
{
	ghost::Brain *b = g_brain;
	const bool ours = b && b->cfg.gb_native_menu && t7::read_global(t7::kBattleType) == t7::kBattleTreasure &&
		t7::result_up(); // only the Treasure result window (the pause menu's prompts don't raise it)
	if (ours)
	{
		g_dialog = dlg;
		try_open(b);
		g_build_rows = g_state == kOpen ? int(g_rows.size()) : 0;
	}
	const int ext = !ours && g_ext_rows ? g_ext_rows(dlg) : 0;
	if (ext > 0)
		g_build_rows = ext;
	g_build_orig(dlg);
	g_build_rows = 0;
	if (ext > 0 && g_ext_built)
		g_ext_built(dlg);
	if (!ours && ext <= 0 && g_ext_seen)
		g_ext_seen(dlg);
	if (!ours)
		return;
	uintptr_t w = 0;
	if (g_state == kOpen && !g_built && t7::rd(dlg + 0x88, w) && w)
	{
		g_built = native_build(w), g_built_seq = g_cursor_seq, g_shown = -1;
		logf("gbm: native rows applied with the game's own window build");
	}
}

void press(std::vector<Step> script, int st)
{
	g_script = std::move(script);
	g_t0 = GetTickCount64();
	g_state = st;
}

void confirm(ghost::Brain *b)
{
	const Item &it = g_items[g_sel];
	if (it.action == kSecretNo) // W6: declined - the usual rows in the same window (rebuilt 300 ms later by native_tick)
	{
		secret::answer(false);
		g_snd_ok = true;
		open(b);
		g_built = false, g_built_seq = -1, g_shown = -1;
		return;
	}
	if (it.action == kSpecific)
	{
		logf("gbm: chose \"%s\" - opening Simple Select", it.label.c_str());
		g_snd_ok = true; // the window does not confirm here, so no sound of its own
		g_ss_want = true;
		g_state = kSimple;
		return;
	}
	g_chosen = g_sel;
	gb::Choice c;
	if (it.action == kRematch || it.action == kRematchStage)
		c.ch = gb::g_cur_ch, c.name = gb::g_cur_name, c.stage = it.action == kRematch ? gb::g_last_stage : -1, c.rematch = true;
	else if (it.action == kNext || it.action == kSurvivalNext)
		c.ch = it.ch, c.name = it.name;
	else if (it.action == kSecretYes) // W6 step 3: the boss fight - stand-in Jack-7 (11) on Mishima Building (8)
		secret::answer(true), c.ch = 11, c.stage = 8, c.exact = true, c.boss = true;
	{
		std::lock_guard lk(gb::g_choice_mx);
		gb::g_choice = c;
	}
	logf("gbm: chose \"%s\"", it.label.c_str());
	g_decide = true;
	constexpr WORD A = XINPUT_GAMEPAD_A, DOWN = XINPUT_GAMEPAD_DPAD_DOWN;
	if (it.action == kCharSelect)
		g_cs_armed = GetTickCount64(); // "End Treasure Battle", then the scene it asks for becomes Character Select
	const bool second = it.action == kMainMenu || it.action == kCharSelect;
	if (g_in_hooked)
	{
		// the dialog's own input: index + confirm bit in in_trig_hook (keyboard or pad, no pad needed)
		g_press_idx = second ? 1 : 0;
		press({ { 0, 150 }, { A, 120 }, { 0, 300 } }, kPress);
		return;
	}
	if (second)
	{
		// the native second option. Pressing Down moved the game's cursor onto its 2nd button ("Rematch on a new
		// stage" lit up) and its cursor function made us rebuild the window (it vanished and faded back in; test
		// 2026-10-19). So set the index the cursor move would set (dialog +0xB4 / +0xE4, see 0x49D373) and press A.
		const uintptr_t d = g_built ? g_dialog.load() : 0; // only the window we drive right now (never a stale one)
		const int32_t one = 1;
		int32_t cur = -1;
		if (d && t7::rd(d + 0xE4, cur) && (cur == 0 || cur == 1))
		{
			*reinterpret_cast<int32_t *>(d + 0xB4) = one;
			*reinterpret_cast<int32_t *>(d + 0xE4) = one;
			press({ { 0, 150 }, { A, 120 }, { 0, 300 } }, kPress);
		}
		else
			press({ { 0, 150 }, { DOWN, 120 }, { 0, 250 }, { A, 120 }, { 0, 300 } }, kPress);
	}
	else
		press({ { 0, 150 }, { A, 120 }, { 0, 300 } }, kPress);
}

// per frame (render thread); true = draw the menu
bool tick()
{
	ghost::Brain *b = g_brain;
	if (!g_xi_orig || !b)
		return false;
	const bool treasure = t7::read_global(t7::kBattleType) == t7::kBattleTreasure;
	const bool menu = t7::result_up();
	const int ui = t7::read_global(kUiState);
	const ULONGLONG now = GetTickCount64();
	bool done = false;
	switch (g_state.load())
	{
	case kIdle:
		if (!menu)
			g_handled = false;
		else if (treasure && ui == 3)
			try_open(b);
		break;
	case kOpen:
		if (!menu || !treasure) // closed some other way (keyboard on the native menu, left the mode)
		{
			logf("gbm: native menu closed by itself");
			g_state = kIdle;
			break;
		}
		if (secret::result_visible()) // W6 step 5: the boss result screen owns the input; the window waits under it
		{
			g_in_trig.exchange(0);
			g_armed = false;
			break;
		}
		{
			bool up, down, left, right, ok;
			if (g_in_hooked)
			{
				// the game's own menu input (keyboard, pads, the player's bindings), as single presses: the
				// previous-state checks below see each one as new
				const uint32_t t = g_in_trig.exchange(0);
				up = t & kInUp, down = t & kInDown, left = t & kInLeft, right = t & kInRight, ok = t & kInConfirm;
				g_prev_up = g_prev_down = g_prev_left = g_prev_right = g_prev_ok = false;
				if (!g_armed) // presses from before the menu opened are dropped
					g_armed = true, up = down = left = right = ok = false;
			}
			else // fallback: pads directly + arrow keys / Enter
			{
				WORD btn = 0;
				SHORT ly = 0, lx = 0;
				for (DWORD i = 0; i < 4; ++i)
				{
					XINPUT_STATE xs{};
					if (g_xi_orig(i, &xs) == ERROR_SUCCESS &&
						(xs.Gamepad.wButtons || std::abs(xs.Gamepad.sThumbLY) > 16000 || std::abs(xs.Gamepad.sThumbLX) > 16000))
						btn |= xs.Gamepad.wButtons, ly = xs.Gamepad.sThumbLY, lx = xs.Gamepad.sThumbLX, g_pad = int(i);
				}
				const auto key = [](int vk) { return game_focused() && (GetAsyncKeyState(vk) & 0x8000) != 0; };
				up = (btn & XINPUT_GAMEPAD_DPAD_UP) || ly > 16000 || key(VK_UP);
				down = (btn & XINPUT_GAMEPAD_DPAD_DOWN) || ly < -16000 || key(VK_DOWN);
				left = (btn & XINPUT_GAMEPAD_DPAD_LEFT) || lx < -16000 || key(VK_LEFT);
				right = (btn & XINPUT_GAMEPAD_DPAD_RIGHT) || lx > 16000 || key(VK_RIGHT);
				ok = (btn & XINPUT_GAMEPAD_A) || key(VK_RETURN);
			}
			if (!g_armed)
				g_armed = !up && !down && !left && !right && !ok;
			else if (b->cfg.gb_native_menu) // 3 rows, left/right = the row's choice
			{
				const int n = int(g_rows.size());
				if (up && !g_prev_up && n > 1)
					g_row = (g_row + n - 1) % n, g_snd_move = true;
				if (down && !g_prev_down && n > 1)
					g_row = (g_row + 1) % n, g_snd_move = true;
				const int r = g_row, m = int(g_rows[r].items.size());
				if (left && !g_prev_left && m > 1)
					g_sub[r] = (g_sub[r] + m - 1) % m, g_snd_move = true;
				if (right && !g_prev_right && m > 1)
					g_sub[r] = (g_sub[r] + 1) % m, g_snd_move = true;
				sync_sel();
				if (ok && !g_prev_ok)
					confirm(b);
			}
			else
			{
				const int n = int(g_items.size());
				if (up && !g_prev_up && n > 1)
					g_sel = (g_sel + n - 1) % n, g_snd_move = true;
				if (down && !g_prev_down && n > 1)
					g_sel = (g_sel + 1) % n, g_snd_move = true;
				if (ok && !g_prev_ok)
					confirm(b);
			}
			g_prev_up = up, g_prev_down = down, g_prev_left = left, g_prev_right = right, g_prev_ok = ok;
		}
		break;
	case kSimple: // the game thread runs it (simple_tick) and closes it if the result window goes away
		break;
	case kPress:
		script_buttons(now, done);
		if (done)
		{
			g_handled = true;
			g_state = kIdle;
			logf("gbm: native menu confirmed");
		}
		break;
	}
	// the overlay unless the game's own window shows the menu. Native look: no overlay while the window is
	// being switched (it flashed for ~0.5 s, test 2026-10-19);
	// it only comes up if the native window was not ours within 1.5 s
	if (b->cfg.gb_native_menu && !g_built && GetTickCount64() - g_open_t < 1500)
		return false;
	return (g_state == kOpen || g_state == kPress) && !(b->cfg.gb_native_menu && g_built) && !secret::result_visible();
}

void draw()
{
	const ImVec2 ds = ImGui::GetIO().DisplaySize;
	const float s = std::clamp(ds.y / 800.0f, 1.0f, 3.0f);
	ImGui::GetStyle().FontScaleMain = s * 1.3f;
	const ImU32 red = IM_COL32(200, 30, 30, 255), red0 = IM_COL32(200, 30, 30, 0), gold = IM_COL32(240, 190, 70, 255);
	ImGui::SetNextWindowPos(ImVec2(ds.x * 0.5f, ds.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	ImGui::SetNextWindowBgAlpha(0.92f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(30 * s, 22 * s));
	ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.03f, 0.03f, 0.05f, 1.0f));
	ImGui::Begin("##gbmenu", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs |
		ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoSavedSettings);
	ImDrawList *dl = ImGui::GetWindowDrawList();
	const ImVec2 wp = ImGui::GetWindowPos();
	const float ww = std::max(ImGui::GetWindowWidth(), 480 * s);
	dl->AddRectFilled(wp, ImVec2(wp.x + ww, wp.y + 5 * s), red);
	ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(gold), "GHOST BATTLE");
	ImGui::TextDisabled("choose your next fight");
	if (!g_message.empty()) // Survival's streak / W6's challenge question
		ImGui::TextWrapped("%s", g_message.c_str());
	ImGui::Dummy(ImVec2(420 * s, 10 * s));
	const float line = ImGui::GetTextLineHeight() + 14 * s;
	for (int i = 0; i < int(g_items.size()); ++i)
	{
		const ImVec2 p = ImGui::GetCursorScreenPos();
		const bool sel = i == g_sel;
		if (sel)
		{
			dl->AddRectFilledMultiColor(ImVec2(p.x - 12 * s, p.y), ImVec2(p.x + 420 * s, p.y + line), red, red0, red0, red);
			dl->AddRectFilled(ImVec2(p.x - 12 * s, p.y), ImVec2(p.x - 8 * s, p.y + line), gold);
		}
		if (i == 2 || i == int(g_items.size()) - 2) // groups: rematches | next opponents | leave
			dl->AddLine(ImVec2(p.x, p.y - 2 * s), ImVec2(p.x + 420 * s, p.y - 2 * s), IM_COL32(255, 255, 255, 40));
		ImGui::SetCursorScreenPos(ImVec2(p.x + 6 * s, p.y + 7 * s));
		if (sel)
			ImGui::Text("%s", g_items[i].label.c_str());
		else
			ImGui::TextColored(ImVec4(0.72f, 0.72f, 0.75f, 1), "%s", g_items[i].label.c_str());
		ImGui::SetCursorScreenPos(ImVec2(p.x, p.y + line + 2 * s));
	}
	ImGui::Dummy(ImVec2(0, 8 * s));
	ImGui::TextDisabled(g_state == kPress ? "..." : "up / down: choose      A / Enter: confirm");
	ImGui::End();
	ImGui::PopStyleColor();
	ImGui::PopStyleVar(3);
}

void install_native()
{
	static const uint8_t pro[] = { 0x40, 0x53, 0x55, 0x57, 0x48, 0x81, 0xEC, 0xB0 };
	auto *f = reinterpret_cast<void *>(t7::exe_base() + kDlgCursor);
	if (coex::cmp(f, pro, sizeof pro) != 0 || MH_CreateHook(f, reinterpret_cast<void *>(&cursor_hook), reinterpret_cast<void **>(&g_cursor_orig)) != MH_OK ||
		MH_EnableHook(f) != MH_OK)
		return logf("gbm: dialog cursor hook failed, native look off");
	static const uint8_t dpro[] = { 0x48, 0x89, 0x5C, 0x24, 0x18, 0x57, 0x48, 0x81 };
	auto *d = reinterpret_cast<void *>(t7::exe_base() + kDlgDecide);
	if (coex::cmp(d, dpro, sizeof dpro) != 0 || MH_CreateHook(d, reinterpret_cast<void *>(&decide_hook), reinterpret_cast<void **>(&g_decide_orig)) != MH_OK ||
		MH_EnableHook(d) != MH_OK)
		logf("gbm: dialog Decide hook failed");
	static const uint8_t qpro[] = { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C };
	auto *qf = reinterpret_cast<void *>(t7::exe_base() + kInvokeQueued);
	if (coex::cmp(qf, qpro, sizeof qpro) != 0 || MH_CreateHook(qf, reinterpret_cast<void *>(&invq_hook), reinterpret_cast<void **>(&g_invq_orig)) != MH_OK ||
		MH_EnableHook(qf) != MH_OK)
		logf("gbm: queued invoke hook failed (window box may stay 2 buttons tall)");
	static const uint8_t bpro[] = { 0x4C, 0x8B, 0xDC, 0x55, 0x53, 0x56, 0x41, 0x55 };
	auto *bf = reinterpret_cast<void *>(t7::exe_base() + 0x49D600);
	if (coex::cmp(bf, bpro, sizeof bpro) != 0 || MH_CreateHook(bf, reinterpret_cast<void *>(&build_hook), reinterpret_cast<void **>(&g_build_orig)) != MH_OK ||
		MH_EnableHook(bf) != MH_OK)
		logf("gbm: window build hook failed (rows go in 300 ms later)");
	static const uint8_t spro[] = { 0x89, 0x91, 0x80, 0x00, 0x00, 0x00, 0xC3 };
	auto *sc = reinterpret_cast<void *>(t7::exe_base() + kSceneRequest);
	if (coex::cmp(sc, spro, sizeof spro) != 0 || MH_CreateHook(sc, reinterpret_cast<void *>(&scene_hook), reinterpret_cast<void **>(&g_scene_orig)) != MH_OK ||
		MH_EnableHook(sc) != MH_OK)
		logf("gbm: scene request hook failed (Character Select falls back to the main menu)");
	static const uint8_t rpro[] = { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18 };
	auto *rf = reinterpret_cast<void *>(t7::exe_base() + 0x47C5F0);
	if (coex::cmp(rf, rpro, sizeof rpro) != 0 || MH_CreateHook(rf, reinterpret_cast<void *>(&side_refresh_hook),
		reinterpret_cast<void **>(&g_side_refresh_orig)) != MH_OK || MH_EnableHook(rf) != MH_OK)
		logf("gbm: Simple Select side hook failed (no Stage row)");
	static const uint8_t cpro[] = { 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x48, 0x89, 0x7C, 0x24, 0x20 };
	auto *cf = reinterpret_cast<void *>(t7::exe_base() + 0x47C010);
	if (coex::cmp(cf, cpro, sizeof cpro) != 0 || MH_CreateHook(cf, reinterpret_cast<void *>(&char_refresh_hook),
		reinterpret_cast<void **>(&g_char_refresh_orig)) != MH_OK || MH_EnableHook(cf) != MH_OK)
		logf("gbm: Simple Select character hook failed (the CPU list has every character)");
	static const uint8_t inpro[] = { 0x48, 0x8B, 0xC4, 0x48, 0x89, 0x50, 0x10, 0x55, 0x53, 0x41, 0x54, 0x48 };
	auto *sf = reinterpret_cast<void *>(t7::exe_base() + kSsInput);
	if (coex::cmp(sf, inpro, sizeof inpro) != 0 || MH_CreateHook(sf, reinterpret_cast<void *>(&ss_input_hook), reinterpret_cast<void **>(&g_ss_input_orig)) != MH_OK ||
		MH_EnableHook(sf) != MH_OK)
		logf("gbm: Simple Select input hook failed (the CPU row may wrap while a direction is held)");
	// the dialog's menu input (keyboard + pads) and its per-frame update (2026-11-16, keyboard-only fix)
	static const uint8_t ipro[] = { 0x40, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x83, 0xB9, 0xE0, 0x00, 0x00, 0x00, 0x00 }; // push rsi; sub rsp,20h; cmp dword [rcx+0E0h],0
	auto *ir = reinterpret_cast<void *>(t7::exe_base() + 0x49D480);
	auto *it = reinterpret_cast<void *>(t7::exe_base() + 0x49D540);
	if (coex::cmp(ir, ipro, sizeof ipro) == 0 && coex::cmp(it, ipro, sizeof ipro) == 0 &&
		MH_CreateHook(ir, reinterpret_cast<void *>(&in_rep_hook), reinterpret_cast<void **>(&g_in_rep_orig)) == MH_OK &&
		MH_CreateHook(it, reinterpret_cast<void *>(&in_trig_hook), reinterpret_cast<void **>(&g_in_trig_orig)) == MH_OK &&
		MH_EnableHook(ir) == MH_OK && MH_EnableHook(it) == MH_OK)
		g_in_hooked = true, logf("gbm: dialog menu input hooked (keyboard + pads)");
	else
		logf("gbm: dialog menu input hook failed (menu reads pads + arrow keys; keyboard may reach the game's own window)");
	static const uint8_t upro[] = { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x60, 0x80, 0xB9, 0xEF, 0x00, 0x00, 0x00, 0x00 }; // push rbx; sub rsp,60h; cmp byte [rcx+0EFh],0
	auto *uf = reinterpret_cast<void *>(t7::exe_base() + 0x49D120);
	if (coex::cmp(uf, upro, sizeof upro) != 0 || MH_CreateHook(uf, reinterpret_cast<void *>(&dlg_update_hook),
		reinterpret_cast<void **>(&g_dlg_update_orig)) != MH_OK || MH_EnableHook(uf) != MH_OK)
		logf("gbm: dialog update hook failed (without a pad the menu updates only on XInput polls)");
	logf("gbm: dialog cursor hooked (native look)");
}

// The Replay harvester's presses (v1.4, author 2026-11-21: harvest replays with the game in the background). Every menu
// reads its input from the input manager [exe+0x34D5B78]: exe+0x3ED510(mgr, out, player) = held / auto-repeat bits,
// exe+0x3ED5F0 = newly pressed bits (171 callers; the result dialog's in_rep / in_trig read the same two). Up 1, Down 2,
// Left 4, Right 8, Confirm 0x1000. The hooks add harvest::inject_bits() - nothing unless a replay run is pressing.
using MenuInFn = uint32_t *(__fastcall *)(uintptr_t, uint32_t *, int);
MenuInFn g_menu_rep_orig = nullptr, g_menu_trig_orig = nullptr;
// v2.0 W3 Team Battle select (team_select.hpp): sees / changes a read by its return address (exe-relative); trig = the
// newly-pressed read (0x3ED5F0), else the held / repeat read (0x3ED510)
void (*g_sel_filter)(uintptr_t ra, uint32_t *out, bool trig) = nullptr;
// v2.0 Ghost Tournament (author 2026-11-29: X on the bracket / WINNER! screen opened the hidden main menu's Latest News):
// the bits the game may still see while our screens are up (mode_tournament: directions + Confirm - the quit dialog
// and the item notice need them); every other button reads "not pressed". ~0 = no limit. Before our own injections.
uint32_t (*g_in_keep)() = nullptr;
// v2.0 task 2 VS Ghost Opponent (vs_ghost.hpp): sees / changes a read with its controller slot (`player`), first of all
void (*g_slot_filter)(uintptr_t ra, uintptr_t mgr, int player, uint32_t *out, bool trig) = nullptr;
void in_keep(uintptr_t ra, uint32_t *out, bool trig)
{
	const uint32_t keep = g_in_keep ? g_in_keep() : ~0u;
	if (!out || keep == ~0u || !(*out & ~keep))
		return;
#ifndef T7_PUBLIC
	static std::set<std::pair<uintptr_t, uint32_t>> seen; // dev: which read saw which blocked bit (first time each)
	if (seen.size() < 64 && seen.insert({ ra, *out & ~keep }).second)
		logf("gbm: tourney blocked bits 0x%X (%s read, from exe+0x%llX)", *out & ~keep, trig ? "pressed" : "held",
			(unsigned long long)ra);
#endif
	*out &= keep;
}
uint32_t *__fastcall menu_rep_hook(uintptr_t mgr, uint32_t *out, int player)
{
	uint32_t *r = g_menu_rep_orig(mgr, out, player);
	if (g_slot_filter)
		g_slot_filter(uintptr_t(_ReturnAddress()) - t7::exe_base(), mgr, player, out, false);
	ss_note_dir(out); // 1.x fix 2026-12-05: the Stage row's direction (Simple Select)
	in_keep(uintptr_t(_ReturnAddress()) - t7::exe_base(), out, false);
	if (g_sel_filter)
		g_sel_filter(uintptr_t(_ReturnAddress()) - t7::exe_base(), out, false);
	// a direction pulse moves cursors that read the held / repeat bits (the pause menu - author's test 2026-11-23: an Up
	// on the newly-pressed read alone never moved it, the Confirm then landed on Resume)
	// ONE read only (author's test 2026-11-23: held for 60 ms it auto-repeated through the whole list)
	static ULONGLONG used = 0;
	if (out && g_pulse_t && GetTickCount64() - g_pulse_t < 60 && used != g_pulse_t && (g_pulse_bits & 0xF))
		*out |= g_pulse_bits & 0xF, used = g_pulse_t;
	if (harvest::g_inject && out)
		*out |= harvest::inject_bits(false);
	return r;
}
uint32_t *__fastcall menu_trig_hook(uintptr_t mgr, uint32_t *out, int player)
{
	if (g_frame_cb) // menus that read the pads through the input manager (Character Select: no XInput poll reached our
		g_frame_from_im(), g_frame_cb(); // XInput hook there - author's test 2026-11-23)
	uint32_t *r = g_menu_trig_orig(mgr, out, player);
	if (g_slot_filter)
		g_slot_filter(uintptr_t(_ReturnAddress()) - t7::exe_base(), mgr, player, out, true);
	ss_note_dir(out);
	in_keep(uintptr_t(_ReturnAddress()) - t7::exe_base(), out, true);
	if (g_sel_filter)
		g_sel_filter(uintptr_t(_ReturnAddress()) - t7::exe_base(), out, true);
	if (harvest::g_inject && out)
		*out |= harvest::inject_bits(true);
	if (out && player == 0)
		if (const uint32_t m = g_menu_inject.exchange(0))
			*out |= m;
	if (out && g_pulse_t && GetTickCount64() - g_pulse_t < 60)
		*out |= g_pulse_bits & ~0xFu; // directions go through the held / repeat read only (menu_rep_hook)
	if (out && g_confirm_pulse && GetTickCount64() - g_confirm_pulse < 60)
	{
		*out |= 0x1000;
		static ULONGLONG logged = 0;
		if (logged != g_confirm_pulse)
			logged = g_confirm_pulse, logf("gbm: confirm pulse taken (player %d, from exe+0x%llX)", player,
				(unsigned long long)(uintptr_t(_ReturnAddress()) - t7::exe_base()));
	}
	// v2.0 Survival: the hidden "Fight Money Obtained" notice is confirmed for the player (norewards_ui.hpp)
	if (out && norew::g_bag_confirm_at && GetTickCount64() >= norew::g_bag_confirm_at)
	{
		if (GetTickCount64() > norew::g_bag_confirm_at + 3000)
			norew::g_bag_confirm_at = 0;
		else
			*out |= 0x1000;
	}
	return r;
}
void install_menu_inject()
{
	static const uint8_t pro[] = { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48 };
	auto *rp = reinterpret_cast<void *>(t7::exe_base() + 0x3ED510), *tg = reinterpret_cast<void *>(t7::exe_base() + 0x3ED5F0);
	const bool ok = coex::cmp(rp, pro, sizeof pro) == 0 && coex::cmp(tg, pro, sizeof pro) == 0 &&
		MH_CreateHook(rp, reinterpret_cast<void *>(&menu_rep_hook), reinterpret_cast<void **>(&g_menu_rep_orig)) == MH_OK &&
		MH_CreateHook(tg, reinterpret_cast<void *>(&menu_trig_hook), reinterpret_cast<void **>(&g_menu_trig_orig)) == MH_OK &&
		MH_EnableHook(rp) == MH_OK && MH_EnableHook(tg) == MH_OK;
	if (ok && g_dlg_update_orig)
	{
		harvest::g_dialog_up = [] { return GetTickCount64() - g_dlg_tick.load() < 200; };
		harvest::g_focusless = true;
	}
	logf("harvesters: background replay navigation %s", harvest::g_focusless ? "on (menu input + dialog hooks)" : "OFF - the Replay run needs the game in front");
}

bool install()
{
	HMODULE xi = GetModuleHandleW(L"xinput1_3.dll");
	void *f = xi ? reinterpret_cast<void *>(GetProcAddress(xi, "XInputGetState")) : nullptr;
	if (!f || MH_CreateHook(f, reinterpret_cast<void *>(&xi_hook), reinterpret_cast<void **>(&g_xi_orig)) != MH_OK || MH_EnableHook(f) != MH_OK)
	{
		g_xi_orig = nullptr;
		logf("gbm: XInput hook failed (xinput1_3 %s), no end-of-match menu", xi ? "loaded" : "not loaded");
		return false;
	}
	logf("gbm: XInput hooked (end-of-match menu)");
	install_native();
	install_menu_inject();
	return true;
}
} // namespace gbm
