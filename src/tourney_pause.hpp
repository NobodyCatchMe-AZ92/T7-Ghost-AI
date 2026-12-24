// v2.0 W2 (2026-11-23, author): the in-match pause menu of a Ghost Tournament fight has no "Character Select", and its
// "Return to Main Menu" reads "Quit Ghost Tournament" (quitting a match = leaving the tournament, mode_tournament.hpp -
// no retrying a match about to be lost). Recon (the project log 2026-11-23 "pause menu"):
//  - the pause object's builder exe+0x4F5AA0(pause) (called by the pause opener 0x4F6D50) picks its item list by the
//    pause TYPE [pause+0x458] through the table exe+0x4F696C (0..8). A Treasure / Ghost Battle fight is type 4 (7 items:
//    Resume, Move List, Sound Options, Controller Setup, Button Mapping, Character Select, Return to Main Menu); type 6
//    is the game's own 6-item list without Character Select. The row -> item id tables (0x4F3F20) are per type, the
//    actions are per item id, so type 6's Return to Main Menu is the same action. Type 4 -> 6 before each build.
//  - the labels / description / prompt are plain texts sent with Invoke ...SetHtmlText (hud.hpp's Invoke hook): three
//    of them are replaced (tournament fights only).
#pragma once

namespace tpause {

constexpr uintptr_t kBuild = 0x4F5AA0;
using BuildFn = void(__fastcall *)(uintptr_t);
BuildFn g_build_orig = nullptr;

// a Ghost Tournament FIGHT (2026-12-23, author: VS Battle's pause menu read "Quit Ghost Tournament" after a tournament): the mode stays
// remembered after the run until the next Ghost Battle set-up, so the fight's own type decides too (the tournament's fights are Ghost Battle's)
bool in_tournament() { return modes::g_active == modes::kTournament && t7::read_global(t7::kBattleType) == t7::kBattleTreasure; }

// ---- the skip popup of a spectated Ghost vs Ghost match (author 2026-11-23: Start shows only "Skip this Ghost vs Ghost
// match?" Yes / No, not the pause menu). The pause menu opens as usual (the game pauses) but its movie is scaled to
// nothing; its last item (Return to Main Menu) is chosen for the player (Up wraps to it, then Confirm - through
// gbmenu's input pulse), so the game's own Yes / No window appears, retitled. Yes: the game leaves the fight, the
// tournament decides the match in the background (mode_tournament.hpp "left early"). No: the hidden pause menu is
// closed with Cancel and the match goes on.
// hidden movies while the skip popup is up: the pause menu's own movie, the information bar ("Resume game.") and the
// button guide (author's test 2026-11-23: both still showed). Only restored while the movie is still LOADED (the game's
// movie manager list): a spectated fight's pause movie is gone afterwards - touching it crashed the next pause.
struct HiddenMovie { uintptr_t w; const char *path; double sx, sy; };
std::vector<HiddenMovie> g_hidden;
bool movie_live(uintptr_t w)
{
	bool live = false;
	tourney::for_each_loaded_movie([&](uintptr_t x, const std::wstring &) { live |= x == w; });
	return live;
}
int g_skip_phase = 0;  // 1 opened (cursor next), 2 Confirm until the popup shows, 3 the popup is up, 4 No: Resume next,
                       // 5 waiting for the pause menu to close
bool g_skip_prompt = false; // the popup's question was retitled (it is on screen)
// the pause list accepted a Confirm: it plays "Decide" on the chosen row (seen in the Invoke hook, edit()). Confirms are
// repeated every 0.1 s until then - the list ignores them while its opening animation runs (author's tests 2026-11-23:
// a fixed wait = 1-1.5 s, and the Resume after No came too early)
std::atomic<bool> g_list_decided{ false };
ULONGLONG g_skip_t = 0;
void restore_pause_movie()
{
	for (const HiddenMovie &h : g_hidden)
	{
		hud::DisplayInfo di;
		if (movie_live(h.w) && hud::clip_info(h.w, h.path, di, 0))
			hud::di_d(di, 0x18) = h.sx, hud::di_d(di, 0x20) = h.sy, hud::clip_info(h.w, h.path, di, 0x18);
	}
	g_hidden.clear();
}
void hide_clip(uintptr_t w, const char *path)
{
	if (!w)
		return;
	for (const HiddenMovie &h : g_hidden)
		if (h.w == w && std::strcmp(h.path, path) == 0)
			return;
	hud::DisplayInfo di;
	if (!hud::clip_info(w, path, di, 0))
		return; // not there yet (the description / guide appear a little after the build): tried again every frame
	g_hidden.push_back({ w, path, hud::di_d(di, 0x18), hud::di_d(di, 0x20) });
	hud::di_d(di, 0x18) = 0, hud::di_d(di, 0x20) = 0;
	hud::clip_info(w, path, di, 0x18);
}
// the pause menu's list, its description line ("Resume game.") and its button guide are hidden; its Yes / No window
// (WindowArea_mc) is in the SAME movie and stays (author's test 2026-11-23: hiding the whole movie hid the popup too)
uintptr_t g_pause_w = 0; // the pause movie of the skip popup (its clips hidden as they appear)
uintptr_t g_pause_obj = 0;
void hide_pause_movie(uintptr_t pause)
{
	uint64_t w = 0;
	if (!t7::rd(pause + 0x20, w) || !w)
		return;
	g_pause_w = uintptr_t(w), g_pause_obj = pause;
	for (const char *p : { "_root.ListArea_mc", "_root.InfoArea_mc", "_root.HelpArea_mc" })
		hide_clip(uintptr_t(w), p);
}
// game thread, every input-manager read (tourney::frame_tick)
void skip_tick()
{
	if (!g_skip_phase)
		return;
	const ULONGLONG now = GetTickCount64();
	if (g_skip_phase <= 3) // the list, and the description / guide clips - in whichever loaded movie has them (the
	{                      // description / guide are NOT in the pause movie: not found there, author's test 2026-11-23)
		if (g_pause_w && movie_live(g_pause_w))
			hide_clip(g_pause_w, "_root.ListArea_mc");
		tourney::for_each_loaded_movie([](uintptr_t w, const std::wstring &) {
			hide_clip(w, "_root.InfoArea_mc");
			hide_clip(w, "_root.HelpArea_mc");
		});
	}
	// the cursor straight onto the last item: row [pause+0x474] (the confirm maps it to an item id, 0x4F3F20), count
	// [pause+0x46C] (author's tests 2026-11-23: a pulsed Up never reached the pause menu's cursor - Confirm hit Resume)
	auto row = [](int r) {
		int32_t n = 0;
		if (g_pause_obj && t7::rd(g_pause_obj + 0x46C, n) && n > 0 && n <= 13)
			*reinterpret_cast<volatile int32_t *>(g_pause_obj + 0x474) = r < 0 ? n - 1 : r;
	};
	if (g_skip_phase == 1)
		row(-1), g_skip_phase = 2, g_skip_t = 0, g_skip_prompt = false, g_list_decided = false; // the last item
	else if (g_skip_phase == 2)
	{
		if (g_skip_prompt)
			g_skip_phase = 3, g_skip_t = now, logf("tourney: skip popup - shown");
		else if (!g_list_decided && now - g_skip_t > 100) // until the list takes it (then the window opens by itself)
			row(-1), gbm::pulse(0x1000), g_skip_t = now;
	}
	else if (g_skip_phase == 4)
	{
		// No: Resume (row 0) confirmed the same way - the pause menu closes (a Cancel pulse was ignored); its hidden parts
		// come back once it is gone
		if (g_list_decided)
			g_skip_phase = 5, g_skip_t = now, logf("tourney: skip popup - No, the match goes on");
		else if (now - g_skip_t > 100)
			row(0), gbm::pulse(0x1000), g_skip_t = now;
	}
	else if (g_skip_phase == 5 && now - g_skip_t > 500)
		restore_pause_movie(), g_skip_phase = 0;
	else if (g_skip_phase == 3 && now - g_skip_t > 60000)
		g_skip_phase = 0;
}
void on_decide(int idx) // the game's Yes / No window: 0 = Yes, 1 = No
{
	if (g_skip_phase != 3)
		return;
	if (idx == 0)
		g_skip_phase = 0, restore_pause_movie(), logf("tourney: skip popup - Yes, the match is decided in the background");
	else
		g_skip_phase = 4, g_skip_t = GetTickCount64(), g_list_decided = false;
}

void __fastcall build_hook(uintptr_t pause)
{
	if (!(in_tournament() && tourney::g_t.gvg))
		restore_pause_movie(); // a normal pause menu is never left hidden
	int32_t type = -1;
	if (in_tournament() && t7::rd(pause + 0x458, type) && type == 4)
	{
		*reinterpret_cast<volatile int32_t *>(pause + 0x458) = 6;
		logf("tourney pause: Ghost Tournament fight - pause menu without Character Select (type 4 -> 6)");
	}
	// v2.0 W3 Team Battle (author 2026-11-25: "pause menu without Character Select, as the Tournament"): Team Battle VS
	// Ghost (a Treasure fight, type 4) and VS Team Battle (VS's own list: Simple Select, Stage Select, Character Select
	// too - none may break a run) get the game's type-6 list (Resume, Move List, Sound Options, Controller Setup, Button
	// Mapping, Return to Main Menu)
	else if (t7::rd(pause + 0x458, type) && type != 6 &&
		((modes::g_active == modes::kTeam && t7::read_global(t7::kBattleType) == t7::kBattleTreasure && type == 4) ||
			(modes::g_vs_team && t7::read_global(t7::kBattleType) == t7::kBattleVs)))
	{
		*reinterpret_cast<volatile int32_t *>(pause + 0x458) = 6;
		logf("team pause: Team Battle fight - the pause menu without its select items (type %d -> 6)", type);
	}
	g_build_orig(pause);
	if (in_tournament() && tourney::g_t.gvg) // a spectated match: only the skip popup (above)
	{
		hide_pause_movie(pause);
		g_skip_phase = 1, g_skip_t = GetTickCount64();
		logf("tourney: spectated match paused - the skip popup");
	}
}

// The result screen's reward routine exe+0x556060(result, data) (spawns the chest / item coroutine 0x5555A0) is the
// earliest point that is surely the result screen (author's test 2026-11-23: a fade-movie trigger never fired; the
// flash is the result screen's first frames showing the win pose): in a tournament fight it starts the black at once
// (author: "cuts to black at the end of a win pose - desirable").
using RewardsFn = bool(__fastcall *)(uintptr_t, uintptr_t);
RewardsFn g_rewards_orig = nullptr;
bool __fastcall rewards_hook(uintptr_t result, uintptr_t data)
{
	if (in_tournament() && tourney::g_t.launched)
		tourney::curtain_now(), logf("tourney: result screen - curtain");
	restore_pause_movie();
	return g_rewards_orig(result, data);
}

// Invoke text edits (game thread, before the call): arg 0 is the text (GFx value type 6 = string, data at +0x20)
std::string g_info;
void edit(uintptr_t w, uintptr_t method, uintptr_t args, uintptr_t argc)
{
	if (!method)
		return;
	const char *m = reinterpret_cast<const char *>(method);
	// our bracket: the camera icon (the online "broadcast" mark the screen keeps on the first Round 1 match) stays off
	// (author 2026-11-23: it never moved and meant nothing)
	if (tourney::g_t.open && argc >= 1 && std::strstr(m, "TreeArea_mc.Tree_mc.Node") && std::strstr(m, ".Cam_mc.gotoAndStop"))
	{
		int32_t type = 0;
		uint64_t data = 0;
		char t[16] = {};
		if (t7::rd(args + 0x18, type) && type == 6 && t7::rd(args + 0x20, data) && data && t7::safe_copy(t, uintptr_t(data), sizeof t - 1) &&
			std::strcmp(t, "Off") != 0)
			*reinterpret_cast<uint64_t *>(args + 0x20) = uint64_t(uintptr_t("Off"));
		return;
	}
	// v2.0 W5 5.10: a Text add-on's Ghost name that its ranked ghost record had no room for (ghostbattle.hpp
	// addon_name) - the text that is exactly what the record holds becomes the whole name (Ghost Battle, Survival,
	// Team Battle fights only)
	if (!gb::g_addon_cut.empty() && gb::g_addon_cut.size() >= 3 && argc >= 1 && !in_tournament() && std::strstr(m, "SetHtmlText") &&
		t7::read_global(t7::kBattleType) == t7::kBattleTreasure)
	{
		int32_t type = 0;
		uint64_t data = 0;
		char t[96] = {};
		if (t7::rd(args + 0x18, type) && type == 6 && t7::rd(args + 0x20, data) && data && t7::safe_copy(t, uintptr_t(data), sizeof t - 1) &&
			gb::g_addon_cut == t)
			*reinterpret_cast<uint64_t *>(args + 0x20) = uint64_t(uintptr_t(gb::g_addon_full.c_str()));
		return;
	}
	if (!in_tournament())
		return;
	if (argc < 1)
		return;
	if (g_skip_phase && std::strstr(m, "Level1_mc.Area1_mc.Panel") && std::strstr(m, ".gotoAndPlay"))
	{
		int32_t type = 0;
		uint64_t data = 0;
		char t[16] = {};
		if (t7::rd(args + 0x18, type) && type == 6 && t7::rd(args + 0x20, data) && data && t7::safe_copy(t, uintptr_t(data), sizeof t - 1) &&
			std::strcmp(t, "Decide") == 0)
			g_list_decided = true;
	}
	// the opponent's name in a tournament fight: the ranked Ghost record's name buffer is rewritten in place
	// (ghostbattle.hpp rename_record) and CUT when no record of that character has room for it (author's test
	// 2026-11-23: "TeamYAMASA | Take" showed cut) - a text that is the cut start of it becomes the full name
	if (tourney::g_t.launched && tourney::g_t.match >= 0 && std::strstr(m, "SetHtmlText"))
	{
		int32_t type = 0;
		uint64_t data = 0;
		char t[96] = {};
		const tcore::Match &x = tourney::g_t.bracket.m[tourney::g_t.match];
		const int opp = tourney::g_t.gvg ? x.s[1].entrant : x.s[0].entrant == 0 ? x.s[1].entrant : x.s[0].entrant;
		static std::string full;
		if (opp > 0 && opp < int(tourney::g_t.names.size()) && t7::rd(args + 0x18, type) && type == 6 && t7::rd(args + 0x20, data) &&
			data && t7::safe_copy(t, uintptr_t(data), sizeof t - 1))
		{
			const std::string &n = tourney::g_t.names[opp];
			const size_t tl = std::strlen(t);
			if (tl >= 3 && tl < n.size() && n.compare(0, tl, t) == 0) // a record with room for 5 cut "TeamYAMASA | Take" to "TeamY"
			{
				full = n;
				*reinterpret_cast<uint64_t *>(args + 0x20) = uint64_t(uintptr_t(full.c_str()));
			}
		}
	}
	// a spectated Ghost vs Ghost match: the game labels P1 with the player's own name - it becomes the P1 Ghost Player's
	// (author's test 2026-11-23: Yoshimitsu showed the Steam name)
	if (tourney::g_t.gvg && tourney::g_t.match >= 0 && std::strstr(m, "SetHtmlText"))
	{
		int32_t type = 0;
		uint64_t data = 0;
		char t[96] = {};
		static std::string name;
		const std::string &mine = tourney::g_t.names.empty() ? name : tourney::g_t.names[0];
		if (!mine.empty() && t7::rd(args + 0x18, type) && type == 6 && t7::rd(args + 0x20, data) && data &&
			t7::safe_copy(t, uintptr_t(data), sizeof t - 1) && mine == t)
		{
			name = tourney::g_t.names[tourney::g_t.bracket.m[tourney::g_t.match].s[0].entrant];
			*reinterpret_cast<uint64_t *>(args + 0x20) = uint64_t(uintptr_t(name.c_str()));
		}
	}
	const size_t ml = std::strlen(m);
	auto ends = [&](const char *s) { const size_t n = std::strlen(s); return ml >= n && std::strcmp(m + ml - n, s) == 0; };
	if (!ends("SetHtmlText"))
		return;
	int32_t type = 0;
	uint64_t data = 0;
	if (!t7::rd(args + 0x18, type) || type != 6 || !t7::rd(args + 0x20, data) || !data)
		return;
	char t[160] = {};
	t7::safe_copy(t, uintptr_t(data), sizeof t - 1);
	const char *repl = nullptr;
	// W5 5.10 B: the game's three texts are recognised in the game's LANGUAGE too (its own text for the same keys,
	// tresult::text_of) - they were compared with the English only, which a game set to another language does not
	// send (by reading the code; not seen in such a game); and the replacements go by name (tourney_text.hpp)
	static std::string s_label, s_ask;
	auto is = [&](std::initializer_list<const char *> keys, std::initializer_list<const char *> english, bool prefix) {
		for (const char *e : english)
			if (prefix ? std::strncmp(t, e, std::strlen(e)) == 0 : std::strcmp(t, e) == 0)
				return true;
		for (const char *k : keys)
			if (const std::string g = tresult::text_of(k); g.size() >= 4 && (prefix ? std::strncmp(t, g.c_str(), g.size()) == 0 : g == t))
				return true;
		return false;
	};
	if (std::strstr(m, ".OptionName_mc.DT_OptionName_mc.") && is({ "pause_menu_006", "tre_btl_023", "versus_msg_010" }, { "Return to Main Menu" }, false))
		s_label = ttext::get("pause_quit"), repl = s_label.c_str();
	// the description: type 4's text, and type 6's own (author's test 2026-11-23: "Exit game and return to Main Menu.")
	else if (std::strstr(m, ".DT_Info_L0_mc.") && is({ "versus_msg_013", "pause_menu_017", "chasel_msg_033" },
		{ "Quit the game and return to the Main Menu.", "Exit game and return to Main Menu" }, true))
	{
		const char *img = std::strstr(t, "<img");
		g_info = ttext::get("pause_quit_help") + (img ? img : "");
		repl = g_info.c_str();
	}
	else if (std::strstr(m, ".DT_Message_mc.") && is({ "prc_570", "prc_624" }, { "Exit game and return to the Main Menu?" }, false))
		s_ask = ttext::get(tourney::g_t.gvg ? "pause_skip_ask" : "pause_quit_ask"), repl = s_ask.c_str(), g_skip_prompt = true;
	if (repl)
		*reinterpret_cast<uint64_t *>(args + 0x20) = uint64_t(uintptr_t(repl));
}

void install()
{
	void *f = reinterpret_cast<void *>(t7::exe_base() + kBuild);
	static const uint8_t pro[] = { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x48, 0x89, 0x7C, 0x24, 0x18 };
	const bool ok = coex::cmp(f, pro, sizeof pro) == 0 &&
		MH_CreateHook(f, reinterpret_cast<void *>(&build_hook), reinterpret_cast<void **>(&g_build_orig)) == MH_OK && MH_EnableHook(f) == MH_OK;
	hud::g_invoke_edit = &edit;
	gbm::g_decide_cb = &on_decide;
	static void (*prev)() = gbm::g_frame_cb; // tourney::frame_tick, then the skip popup's steps
	gbm::g_frame_cb = [] { if (prev) prev(); skip_tick(); };
	void *rf = reinterpret_cast<void *>(t7::exe_base() + 0x556060);
	static const uint8_t rpro[] = { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x30 };
	const bool rok = coex::cmp(rf, rpro, sizeof rpro) == 0 &&
		MH_CreateHook(rf, reinterpret_cast<void *>(&rewards_hook), reinterpret_cast<void **>(&g_rewards_orig)) == MH_OK && MH_EnableHook(rf) == MH_OK;
	logf("tourney pause: result-screen curtain %s", rok ? "hooked" : "OFF");

	logf("tourney pause: %s", ok ? "hooked" : "OFF (unexpected code) - the tournament's pause menu keeps Character Select");
}

} // namespace tpause
