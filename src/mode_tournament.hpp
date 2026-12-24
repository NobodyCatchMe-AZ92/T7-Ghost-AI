// v2.0 W2 Ghost Tournament - the mode (route B: our controller drives the game's own Online Tournament screens).
// Step 4a (2026-11-22, first author test = plan milestone (a) "bracket appears and fills"): Offline > Ghost Tournament
// opens the game's bracket screen over the main menu (whose movies are hidden meanwhile), filled with the player and 7
// random Ghost Players (t7ghost\tournament\ghost_players.txt). Test keys while it is up (pad / keyboard):
//   A / Enter   = (step 5) start your match when it is up
//   B / Esc     = leave the tournament, back to the menu
// Matches are not fought yet (steps 3 / 5). Game thread only (main-menu frames via offline_menu.hpp's g_menu_tick).
// Author's first test (2026-11-22): the slot maps and fills are right (single + double); fixed after it - the tick did not
// run inside the Offline sub-menu (the bracket only appeared after B), only the menu list movie was hidden (the profile
// card, news, info / help bars and the list text stayed on top), and the online background video stayed after closing.
// Now: every movie the game Invokes on is listed (wrapper -> asset name, hud.hpp's g_invoke_watch); while the bracket is
// up every listed movie that is not a tournament one (or the background) is shrunk to scale 0 (and any that draws later,
// when it next Invokes), and all get their scale back on close; the screen is closed the game's way (finish flag, then
// removal); the main menu's background scene is saved and played again on close
// (built-in Jukebox: embed_bg_current / embed_bg_scene).
#pragma once
namespace unlk { int tourney_chests(); void tourney_grant(); bool show_granted(); void menu_frame(); } // unlocks.hpp (W7 Step B)

namespace tourney {

// the WINNER! screen, drawn by the overlay (render thread) - set by the tournament (game thread)
// The sequence (author 2026-11-23): Congratulations -> fade to black (0.8 s, ~3.5 s into it) -> the artwork fades in
// (2 s), only the (A) Continue guide -> A: winner_text.png + name + stats fade in (1 s) and the announcer's syvo_great ->
// A: (the chests - W7) -> the WINNER! screen fades to black (3 s) -> the menu (0.5 s). Phase start times, 0 = not yet.
std::mutex g_winner_mx;
std::wstring g_winner_path, g_winner_text_path;
std::atomic<bool> g_winner_show{ false };
std::atomic<ULONGLONG> g_w_black{ 0 }, g_w_art{ 0 }, g_w_text{ 0 }, g_w_out{ 0 };
std::atomic<ULONGLONG> g_w_after{ 0 };
// the menu's background scene is switched back while the screen is fully black (author 2026-11-23: switched in close(),
// after the reveal, the blue online scene showed while the game cross-faded to the menu's own); the black is held
// kSettle s for that cross-fade, then the menu's movies come back and g_w_reveal starts the reveal
std::atomic<ULONGLONG> g_w_switch{ 0 }, g_w_reveal{ 0 };
// the curtain (author 2026-11-23: A on the bracket showed the main menu for a moment while it was pressed through to
// Ghost Battle): black over everything from A until the game's own transition to Character Select has taken over
std::atomic<ULONGLONG> g_curtain_up{ 0 }, g_curtain_down{ 0 };
// the bracket's button guide (author 2026-11-23, bottom right, drawn by overlay.hpp): A = 1 Start Your Match,
// 2 Spectate Ghost Match, 0 none; B = Quit Tournament while g_guide_on
std::atomic<bool> g_guide_on{ false };
std::atomic<int> g_guide_a{ 0 };
// drawn by the game itself (author 2026-11-23: our own drawing looked off): its SwfButtonHelp object [exe+0x34D5D38]
// (show 0x45C310(obj, bool), $Text of its plain movie [obj+0x20] set with 0x458250 - <#decide> / <#cancel> are the
// game's own button icons; the Jukebox's guides work the same way). Main menu's own guide back on close (id 5 = a
// sub-menu, 0x45C470(obj, id, 0, 0, 0)).
int g_guide_shown = -1;
void guide_apply(int a)
{
	uint64_t o = 0, w = 0;
	if (!t7::rd(t7::exe_base() + 0x34D5D38, o) || !o)
		return;
	*reinterpret_cast<volatile uint16_t *>(uintptr_t(o) + 0x4C) = 0; // the plain variant (+0x20)
	if (!t7::rd(uintptr_t(o) + 0x20, w) || !w)
		return;
	// W5 5.10 B: the tournament's own texts go by name (tourney_text.hpp) - a Text add-on may change / translate them
	static std::string guide_text;
	guide_text = ttext::get(a == 1 ? "guide_my_match" : a == 2 ? "guide_spectate" : "guide_quit");
	const char *text = guide_text.c_str();
	gb::fn<void(__fastcall *)(uintptr_t, bool)>(0x45C310)(uintptr_t(o), true);
	gb::fn<void(__fastcall *)(uintptr_t, const char *, const char *, bool, bool, int, bool, bool)>(0x458250)(
		uintptr_t(w), "$Text", text, true, false, 0x400, true, false);
	g_guide_shown = a;
}
// the end sequence (Congratulations, WINNER!): no guide at all (author's test 2026-11-23: the main menu's own guide
// showed on Congratulations once the bracket's was gone) - back with guide_restore when the tournament closes
void guide_hide()
{
	uint64_t o = 0;
	if (t7::rd(t7::exe_base() + 0x34D5D38, o) && o)
		gb::fn<void(__fastcall *)(uintptr_t, bool)>(0x45C310)(uintptr_t(o), false);
	g_guide_shown = 99; // restored on close
}
void guide_restore()
{
	if (g_guide_shown < 0)
		return;
	const bool was_hidden = g_guide_shown == 99;
	g_guide_shown = -1;
	uint64_t o = 0;
	if (!t7::rd(t7::exe_base() + 0x34D5D38, o) || !o)
		return;
	// hidden by guide_hide: shown again first (author's test 2026-11-29: after a Ghost's win the results screen went
	// straight to the menu and its guide stayed invisible; the WINNER! exit - which also shrinks and restores
	// SW_UI_ButtonHelp - had it back, the old Ghost-win exit never hid it)
	if (was_hidden)
		gb::fn<void(__fastcall *)(uintptr_t, bool)>(0x45C310)(uintptr_t(o), true);
	gb::fn<void(__fastcall *)(uintptr_t, int, int, int, int)>(0x45C470)(uintptr_t(o), 5, 0, 0, 0);
}
// after Ghost Battle is confirmed (its own fade to black runs under ours; author's test 2026-11-23: lifted after 1.2 s
// over 0.4 s, bright bits of the loading Character Select showed through)
constexpr ULONGLONG kCurtainHold = 2000;
constexpr float kCurtainIn = 0.25f, kCurtainOut = 0.6f;
// instantly black (the way back from Character Select / a fight: the game's scene request for the main menu, or the
// fight's result window - author's test 2026-11-23: the menu and the result window flashed up)
void curtain_now();
float curtain()
{
	const ULONGLONG up = g_curtain_up, down = g_curtain_down, now = GetTickCount64();
	if (!up || now < up) // (a start in the future: not yet - VS Team Battle's delayed curtain, team_select.hpp)
		return 0.0f;
	if (now - up > 30000) // guard
		return g_curtain_up = 0, 0.0f;
	const float in = std::clamp(float(now - up) / 1000.0f / kCurtainIn, 0.0f, 1.0f);
	if (!down || now < down)
		return in;
	const float out = std::clamp(float(now - down) / 1000.0f / kCurtainOut, 0.0f, 1.0f);
	if (out >= 1.0f)
		g_curtain_up = 0;
	return in * (1.0f - out);
}
void curtain_now() { g_curtain_up = GetTickCount64() - 1000, g_curtain_down = 0; }
// silence behind the black (overlay.hpp): fully black, or until this tick (a spectated match: 2 s more into its loading
// screen - author's test 2026-11-24: the end of Character Select's "...Mishima" was heard)
std::atomic<ULONGLONG> g_mute_until{ 0 };
bool silent() { return curtain() >= 0.98f || GetTickCount64() < g_mute_until; }
constexpr float kSettle = 1.5f; // the chests have opened: the WINNER! screen stays 1 s more (author), then fades
std::string g_winner_name, g_winner_stats, g_winner_tourneys; // drawn on it (layout.txt places them)
std::atomic<bool> g_results_guide{ false }; // the results screen's "A Continue" (overlay.hpp)
std::atomic<bool> g_results_menu{ false };  // ... "A Return to Main Menu" instead (a Ghost won - author 2026-11-29)
std::atomic<bool> g_results_y{ false };     // ... and "Y Bracket" / "Y Results" (the parked bracket is ready)
std::atomic<bool> g_results_on_bracket{ false }; // the bracket is the one shown (Y flips back to the results)
ULONGLONG g_results_black = 0;
void results_tick();
void start_winner_art(ULONGLONG now);
std::vector<tresult::Row> result_rows();
constexpr float kBlackIn = 0.8f, kArtIn = 2.0f, kTextIn = 1.0f, kOut = 3.0f, kReveal = 0.5f;
float ramp(ULONGLONG t0, float secs) { return t0 ? std::clamp(float(GetTickCount64() - t0) / 1000.0f / secs, 0.0f, 1.0f) : 0.0f; }

// the player's Steam name (author: in the bracket and on the WINNER! screen), from the game's own steam_api64.dll
// (SDK 1.32: SteamFriends() + the flat SteamAPI_ISteamFriends_GetPersonaName); never logged
std::string steam_name()
{
	const HMODULE m = GetModuleHandleW(L"steam_api64.dll");
	if (!m)
		return {};
	auto friends = reinterpret_cast<void *(*)()>(GetProcAddress(m, "SteamFriends"));
	auto persona = reinterpret_cast<const char *(*)(void *)>(GetProcAddress(m, "SteamAPI_ISteamFriends_GetPersonaName"));
	void *f = friends ? friends() : nullptr;
	const char *n = f && persona ? persona(f) : nullptr;
	return n ? std::string(n) : std::string();
}

struct State
{
	bool open = false, shown = false;
	tcore::Type type = tcore::kSingle;
	tcore::Bracket bracket;
	std::vector<std::string> names; // per entrant (0 = the player)
	std::vector<int> chars;         // per entrant: character id (-1 = the player)
	std::vector<gplayers::Player> lines; // per entrant: the Ghost Player's chat lines (empty for the player)
	struct Msg { std::string name, text; bool system; };
	bool chat_clear = false;        // clear the chat box once it is open (a new tournament)
	std::vector<Msg> chat_queue;    // posted once the chat box is open
	std::mt19937 rng{ std::random_device{}() };
	WORD prev_pad = 0;
	bool prev_keys[3] = {};
	struct Hidden { uintptr_t w; double sx, sy; std::wstring name; };
	std::vector<Hidden> hidden;     // movie wrappers we shrank to nothing (their _root scale before)
	enum Phase { kOpen, kClosing, kToMatch, kToEnd } phase = kOpen;
	// ---- the end (W2 step 6)
	enum End { kNoEnd, kCongrats, kResults, kWinner } end = kNoEnd; // kResults: the results screen (author 2026-11-25)
	ULONGLONG end_t = 0, over_t = 0, play_t = 0;
	bool winner_art = false;        // the player's character has WINNER! artwork
	bool congrats_played = false;
	// ---- the run (W2 step 5)
	bool active = false;            // a tournament is going on (also while the bracket is closed for a match)
	int match = -1;                 // the player's match being fought (bracket index)
	bool launching = false;         // pressing the menu through to Ghost Battle for that match
	ULONGLONG launch_t = 0;
	int launch_presses = 0;
	bool launched = false;          // Ghost Battle was started for the match (until its result, or back out of it)
	ULONGLONG match_close_at = 0;   // A on the match: the bracket closes at this time (once the curtain is black)
	bool gvg = false;               // the launched match is Ghost vs Ghost (spectated; F-GVG)
	int lit_node = -1;              // the bracket node lit as the next match (author 2026-11-24)
	std::set<std::string> announced; // rounds whose banner played (once per round; reset per tournament)
	bool start_banner = false;       // the start banner is due (a new tournament's first bracket)
	bool gvg_lifted = false;        // its loading-screen curtain lift was done (once per match)
	int gvg_next = -1;              // the Ghost vs Ghost match announced next (the player starts it with A)
	ULONGLONG gvg_t = 0;            // when it was announced
	ULONGLONG cs_inject_t = 0;      // Character Select of a spectated match: the last confirm handed to it
	ULONGLONG launched_t = 0;
	bool have_result = false;       // the match ended: report it when the bracket is back
	bool won = false;
	int mine = 0, theirs = 0;
	int my_char = -1;               // the character the player fought the last match with (the WINNER! artwork)
	std::map<int, int> my_chars;    // match -> the character the player fought it with (its portrait on the bracket)
	std::set<int> my_skins;         // the matches fought in that character's special skin
	std::set<int> my_moku;          // the matches fought as Mokujin (2026-12-23: his small portrait in the bracket)
	ULONGLONG sim_t = 0;            // the last simulated Ghost Player match
	int told_match = -1;            // the player's next match was announced
	int told_gvg = -1;              // the spectated match whose "Press A" line was said
	bool told_out = false, told_champion = false;
	// a Ghost won (author 2026-11-29): 4 s after the champion line the curtain falls (ghost_black), the results screen
	// comes up under it; A there: the curtain again (ghost_exit_t) and the menu back under it
	bool ghost_black = false;
	ULONGLONG ghost_exit_t = 0;
	// the parked bracket (author 2026-11-29: Y on the results screen shows the bracket, Y again the results, no
	// animation): a new bracket screen made with the results screen, filled from the finished tournament and kept at
	// _root scale 0 (its fly-in plays unseen); Y swaps the two movies' scales. Closed the game's way before the end goes on.
	bool park = false, park_filled = false, on_bracket = false;
	ULONGLONG park_t = 0, park_close_t = 0;
	ULONGLONG close_t = 0;
	int bg_scene = -1;              // the main menu's background scene before the bracket switched it
	bool bg_restored = false;       // already switched back (the WINNER! screen does it under its black)
};
State g_t;

// ---- the movie list: every wrapper the game Invokes on, with its asset name (wrapper +0x20 -> wide asset path) and
// when it was last seen; only recently seen wrappers are touched (a dead wrapper is never used)
struct Movie { std::wstring name; ULONGLONG seen = 0; uintptr_t vt = 0, movie = 0; };
std::unordered_map<uintptr_t, Movie> g_movies;
std::wstring movie_name(uintptr_t w)
{
	uintptr_t p = 0;
	wchar_t buf[200] = {};
	if (!t7::rd(w + 0x20, p) || !p || !t7::safe_copy(buf, p, sizeof buf - sizeof(wchar_t)))
		return {};
	const wchar_t *dot = std::wcsrchr(buf, L'.');
	return dot ? dot + 1 : buf;
}
// the tournament's own movies and the background video (SW_UI_Movie) stay
bool keep_visible(const std::wstring &n)
{
	return n.rfind(L"SW_UI_OnlineTournament", 0) == 0 || n == L"SW_UI_Movie" || n == L"SW_UI_ChatWindow" || n == L"SW_UI_Online_PlayerList" ||
		n == L"SW_UI_Title" || // the bracket draws through it (author 2026-11-23: hidden, the bracket was invisible)
		n == L"SW_UI_ButtonHelp" || // the game's button guide: the bracket's own guide is written into it
		n == L"SW_UI_Dialog_Steam" || // the game's dialog movie (empty unless a dialog is up): the quit confirmation over the
		                              // bracket uses it (author's test 2026-11-23: hidden with the menu, the window was invisible)
		n.empty();
}
// hidden by scaling _root to nothing (author's test 2026-11-23: the DisplayInfo visible flag on _root is ignored; the
// _root scale is what the HUD sliders change, so it works) and put back to its own scale on close
void hide_one(uintptr_t w, const std::wstring &name)
{
	hud::DisplayInfo di;
	// already hidden: its LIVE scale is checked, not just the list (author 2026-11-29: the main menu's options sometimes
	// showed over a freshly opened bracket - a movie rebuilt at the same wrapper address, or its scale set back by the
	// game, was skipped as "hidden"); shrunk again, keeping the scale saved first, and logged
	for (auto &h : g_t.hidden)
		if (h.w == w)
		{
			// only the movie the caller means, by its LIVE name (author's test 2026-11-29: on_invoke's cached name still
			// said SW_UI_MainMenu for a wrapper now holding Character Select's movie - it was shrunk, the select invisible)
			if (movie_name(w) != name || !hud::clip_info(w, "_root", di, 0) || (hud::di_d(di, 0x18) == 0 && hud::di_d(di, 0x20) == 0))
				return;
			static int logged = 0;
			if (logged < 40)
				++logged, logf("tourney: %ls was visible again (scale %.0f / %.0f, listed as %ls) - hidden again", name.c_str(),
					hud::di_d(di, 0x18), hud::di_d(di, 0x20), h.name.c_str());
			if (h.name != name) // another movie at this wrapper now: its own scale is the one to give back
				h.sx = hud::di_d(di, 0x18), h.sy = hud::di_d(di, 0x20), h.name = name;
			hud::di_d(di, 0x18) = 0, hud::di_d(di, 0x20) = 0;
			hud::clip_info(w, "_root", di, 0x18);
			return;
		}
	if (!hud::clip_info(w, "_root", di, 0))
		return;
	g_t.hidden.push_back({ w, hud::di_d(di, 0x18), hud::di_d(di, 0x20), name });
	hud::di_d(di, 0x18) = 0, hud::di_d(di, 0x20) = 0;
	hud::clip_info(w, "_root", di, 0x18);
	logf("tourney: hid %ls", name.c_str());
}
// v2.0 W6 Build 2b: one hidden movie back at its own scale (the result movie for the player's YOU WIN banner)
void show_one(uintptr_t w)
{
	for (auto it = g_t.hidden.begin(); it != g_t.hidden.end(); ++it)
		if (it->w == w)
		{
			hud::DisplayInfo di;
			if (hud::clip_info(w, "_root", di, 0))
				hud::di_d(di, 0x18) = it->sx, hud::di_d(di, 0x20) = it->sy, hud::clip_info(w, "_root", di, 0x18);
			logf("tourney: %ls shown again", it->name.c_str());
			g_t.hidden.erase(it);
			return;
		}
}
void on_invoke(uintptr_t w) // game thread, inside the game's Invoke: the wrapper is alive
{
	auto &m = g_movies[w];
	uintptr_t mv = 0;
	t7::rd(w + 0x50, mv);
	if (m.name.empty() || mv != m.movie) // a new movie in this wrapper: its own name (not the cached one)
		m.name = movie_name(w);
	m.seen = GetTickCount64();
	t7::rd(w, m.vt), m.movie = mv;
	if (g_t.shown && !keep_visible(m.name))
		hide_one(w, m.name);
	else if (g_t.active && m.name == L"SW_UI_MainMenu") // a running tournament: the main menu stays hidden (a new
		hide_one(w, m.name);                          // wrapper after a fight too)
}

std::string profile_key(ghost::Brain *b, int ch) // the Ghost profile name: "Paul", "DevilJin", "Jack-7"
{
	const auto it = b->profile_names.find(ch);
	if (it == b->profile_names.end() || it->second.empty())
		return {};
	return it->second.front().substr(0, it->second.front().rfind("-P"));
}

// the draw: the player + 7 Ghost Players, characters with Ghost data and a Ghost Player entry
#ifndef T7_PUBLIC
// dev: the texts behind the lobby's banner keys (0x333D90([exe+0x34CE9E0], key), the game's own localisation lookup)
void log_banner_keys()
{
	uint64_t tbl = 0;
	if (!t7::rd(t7::exe_base() + 0x34CE9E0, tbl) || !tbl)
		return;
	for (const char *k : { "tom_msg_207", "tom_msg_177", "tom_msg_186", "tom_msg_187", "tom_msg_188", "tom_msg_189", "tom_msg_190", "tom_msg_191",
		"tom_msg_192", "tom_msg_291", "tom_msg_293_a" })
	{
		const uintptr_t t = gb::fn<uintptr_t(__fastcall *)(uintptr_t, const char *)>(0x333D90)(uintptr_t(tbl), k);
		char b[96] = {};
		if (t)
			t7::safe_copy(b, t, sizeof b - 1);
		logf("tourney: key %s = \"%s\"", k, b);
	}
}
#endif
bool draw(tcore::Type type, int want_ghosts = 7)
{
#ifndef T7_PUBLIC
	log_banner_keys();
#endif
	if (!g_brain2)
		g_gvg_load_req = true; // the second Ghost (Ghost vs Ghost spectating) loads in the background
	ghost::Brain *b = g_brain;
	if (!b)
		return false;
	gplayers::Table table = gplayers::load(g_dir + L"tournament\\ghost_players.txt");
	// W5 5.2: Ghost Players of the add-ons that are on - added; a character that has one gets the add-on's (author
	// 2026-12-05: one Ghost Player per character stays)
	for (const std::wstring &f : addons::ghost_files().players)
	{
		int added = 0, replaced = 0;
		for (auto &[key, pl] : gplayers::load(f))
			++(table.count(key) ? replaced : added), table[key] = pl;
		logf("tourney: add-on Ghost Players: %d added, %d replaced", added, replaced);
	}
	struct Cand { int ch; std::string name; gplayers::Player lines; };
	std::vector<Cand> pool;
	for (const auto &[ch, v] : b->profile_names)
	{
		const std::string key = profile_key(b, ch);
		const auto it = table.find(key);
		if (key.empty() || it == table.end())
			continue;
		pool.push_back({ ch, it->second.name.empty() ? gbm::char_name(b, ch) : it->second.name, it->second });
	}
	if (pool.size() < 3)
		return logf("tourney: only %zu Ghost Players - need 3 or more", pool.size()), false;
	std::shuffle(pool.begin(), pool.end(), g_t.rng);
	const int ghosts = std::clamp(want_ghosts, 3, std::min<int>(7, int(pool.size())));
	const std::string me = steam_name();
	g_t.names = { me.empty() ? ttext::get("you") : me }, g_t.chars = { -1 }, g_t.lines = { {} };
	for (int i = 0; i < ghosts; ++i)
		g_t.names.push_back(pool[i].name), g_t.chars.push_back(pool[i].ch), g_t.lines.push_back(pool[i].lines);
	g_t.type = type;
	g_t.bracket.make_shuffled(type, 1 + ghosts, g_t.rng);
	logf("tourney: %s draw, %d entrants (%zu Ghost Players available)", type == tcore::kSingle ? "single" : "double", 1 + ghosts, pool.size());
	return true;
}

// ---- chat (step 4b; author 2026-11-23: Ghost names in Blue like players; System lines announce rounds / results;
// Ghost lines only at 20% per moment - gplayers::say)
// System lines are split at word boundaries (author's test 2026-11-23: "Semi Finals: your match against AyoRichie. Press
// A when you" - the chat box cuts a line at ~59 characters)
void say_system(const std::string &text)
{
	// (W5 5.10 B: ttext::wrap - a Text add-on's translation is never cut inside a character)
	for (const std::string &line : ttext::wrap(text, 55))
		g_t.chat_queue.push_back({ "", line, true });
}
void say_ghost(int e, const std::vector<std::string> gplayers::Player::*which)
{
	if (e <= 0 || e >= int(g_t.lines.size()))
		return;
	const std::string &line = gplayers::say(g_t.lines[e].*which, g_t.rng);
	if (!line.empty())
		g_t.chat_queue.push_back({ g_t.names[e], line, false });
}
void chat_flush()
{
	if (!tchat::open_now())
		return;
	if (g_t.chat_clear)
		tchat::clear(), g_t.chat_clear = false;
	// one line at a time, 0.15 s apart (author's test 2026-11-23: the dev Ctrl+End posted ~a dozen lines in one frame and
	// the game crashed right after; the chat box is fed like a person typing)
	static ULONGLONG last = 0;
	const ULONGLONG now = GetTickCount64();
	if (g_t.chat_queue.empty() || now - last < 150)
		return;
	last = now;
	const State::Msg m = g_t.chat_queue.front();
	g_t.chat_queue.erase(g_t.chat_queue.begin());
	tchat::add(m.name, m.text, m.system);
}

// The game's movie manager [exe+0x34D67D8] (the loader 0x4D9190 / 0x4D91F0 searches it): a vector of entry pointers at
// +0x28 .. +0x30; entry = { std::string asset path (+0, size +0x10, capacity +0x18), ..., live wrapper +0x28 }.
template <class F> void for_each_loaded_movie(F f)
{
	uint64_t mgr = 0, b = 0, e = 0;
	if (!t7::rd(t7::exe_base() + 0x34D67D8, mgr) || !mgr || !t7::rd(uintptr_t(mgr) + 0x28, b) || !t7::rd(uintptr_t(mgr) + 0x30, e) || e < b ||
		e - b > 8 * 512)
		return;
	for (uint64_t p = b; p < e; p += 8)
	{
		uint64_t ent = 0, w = 0, size = 0, cap = 0, data = 0;
		if (!t7::rd(uintptr_t(p), ent) || !ent || !t7::rd(uintptr_t(ent) + 0x28, w) || !w || !t7::rd(uintptr_t(ent) + 0x10, size) ||
			!t7::rd(uintptr_t(ent) + 0x18, cap) || size == 0 || size > 300)
			continue;
		char buf[304] = {};
		if (cap >= 0x10)
		{
			if (!t7::rd(uintptr_t(ent), data) || !t7::safe_copy(buf, uintptr_t(data), size_t(size)))
				continue;
		}
		else if (!t7::safe_copy(buf, uintptr_t(ent), size_t(size)))
			continue;
		const char *dot = std::strrchr(buf, '.');
		const std::string n = dot ? dot + 1 : buf;
		f(uintptr_t(w), std::wstring(n.begin(), n.end()));
	}
}

// keep_main: the main menu itself (SW_UI_MainMenu) stays hidden - between the matches of a running tournament (author's
// test 2026-11-23: it flashed up when a match was started and when Character Select was left back to the bracket)
void hide_menu(bool hide, bool keep_main = false)
{
	const ULONGLONG now = GetTickCount64();
	if (hide)
	{
		// still the same live wrapper: same vtable, movie and asset name as when it last Invoked (author's test 2026-11-23:
		// the profile card Invokes rarely, so "seen in the last 5 s" missed it from the second opening on)
		for (const auto &[w, m] : g_movies)
		{
			uintptr_t vt = 0, mv = 0;
			if (keep_visible(m.name) || now - m.seen > 30 * 60 * 1000 || !t7::rd(w, vt) || vt != m.vt || !t7::rd(w + 0x50, mv) ||
				mv != m.movie || !mv || movie_name(w) != m.name)
				continue;
			hide_one(w, m.name);
		}
		return;
	}
	std::set<uintptr_t> live; // still loaded (the game's movie manager) - the WINNER! screen hides movies found there
	for_each_loaded_movie([&](uintptr_t w, const std::wstring &) { live.insert(w); });
	std::vector<State::Hidden> kept;
	for (const auto &h : g_t.hidden)
	{
		if (keep_main && h.name == L"SW_UI_MainMenu")
		{
			kept.push_back(h);
			continue;
		}
		const auto it = g_movies.find(h.w);
		hud::DisplayInfo di;
		if (((it != g_movies.end() && movie_name(h.w) == it->second.name) || live.count(h.w)) && hud::clip_info(h.w, "_root", di, 0))
			hud::di_d(di, 0x18) = h.sx, hud::di_d(di, 0x20) = h.sy, hud::clip_info(h.w, "_root", di, 0x18);
	}
	g_t.hidden = std::move(kept);
}

// the red background (author's video, 2026-11-24): the bracket screen switches the menu background to the online scene,
// which opens Content/Movies/Ui/Online.usm - while our screen is up that open is served t7ghost	ournament\Ghost
// Tournament Background.usm (the built-in Jukebox's CreateFileW hook, jb::embed_usm_redirect). Built from the author's
// .mp4 by tools/usm_bg.py (MPEG-1 in Online.usm's own container, encrypted like the game's). No file: the blue one.
// the bracket's music (design doc: "Ball Wall", a Tekken Bowl track in the game files): played by the built-in
// Jukebox's preview path (jb::embed_host_song, library song wem:765555139) while the bracket is up; cleared - the main
// menu's own music back - when it closes (before every match: a set preview song would replace the fights' music)
// 0 off, 1 on, 2 paused for a match (the Jukebox brings it back on the next main-menu music request - the way back
// to the bracket - with no burst of the menu's own theme; author's test 2026-11-24)
int g_music = 0;
// the winner's prize = the online tournament's payout (author 2026-11-24): 250,000 G per entrant in single elimination,
// 500,000 G in double (8 entrants: 2,000,000 / 4,000,000); shown in the bracket corner, the start banner, Congratulations
int prize() { return (g_t.type == tcore::kSingle ? 250000 : 500000) * int(g_t.names.size()); }
void bracket_music(int mode)
{
	if (mode == g_music)
		return;
	g_music = mode;
	if (mode == 1)
		jb::embed_host_song(L"wem:765555139", 37, 85); // 85%: author 2026-11-24; the Jukebox's "Ghost Tournament" entry wins
	else
		jb::embed_host_song(nullptr, mode == 2 ? 37 : -1, 100);
	logf("tourney: bracket music %s", mode == 1 ? "Ball Wall" : mode == 2 ? "paused for the match" : "off - the menu's own");
}
void background_redirect(bool on)
{
	const std::wstring f = g_dir + L"tournament\\Ghost Tournament Background.usm";
	const bool have = on && GetFileAttributesW(f.c_str()) != INVALID_FILE_ATTRIBUTES;
	jb::embed_usm_redirect(have ? L"Online.usm" : nullptr, have ? f.c_str() : nullptr);
}
bool open_screen()
{
	background_redirect(true); // before the screen: creating it opens the online background
	if (!tscreen::create(g_t.type))
		return false;
	g_t.shown = false, g_t.phase = State::kOpen;
	g_t.lit_node = -1; // a new bracket screen: nothing lit yet
	return true;
}

// ---- the options window (W2 step 2b, 2026-11-23; author: the game's own dialog window with < > rows). A real game
// dialog is opened over the main menu the way the pause menu opens its yes / no window (0x4F5632):
//   holder = 0x26BDC0(task list) (0xF8-byte dialog at holder+0x20, registered in the task list like the bracket),
//   0x2A19B0(holder, message key), 0x2A19A0(holder, cursor), 0x2A18E0(holder, 0, 2 = yes / no, sound);
//   done = dialog +0xE9 (0x2A18B0), chosen row = +0xE4 (0x2A1890); then 0x556440(task list, holder).
// Once the game has built the window it is rebuilt as our rows like Ghost Battle's native end-of-match menu
// (gbmenu.hpp: SetButtonType Button_L n through the queued Invoke, $button_big_text<n>, "Start", rows "Select" /
// "Normal"); its menu input comes to us through gbmenu's foreign-dialog hooks. B / Esc = back to the menu. The choices
// are saved in t7ghost.ini [ghost_tournament].
// Author's test 2026-11-23: the yes / no layout flashed up first and our window faded out and in (two rebuilds at 0.3 /
// 0.7 s, each replaying "Start"), and after B the window stayed ~3 s (the handed confirm never finished it - the 3 s
// timeout did). From the window's update 0x49D120: +0xB8 counts frames down to its own build 0x49D600, and +0xEF set =
// it reports done (+0xE9) on its next update. Now: ONE rebuild, two window updates after the game's build (author's
// re-test: rebuilding in the same frame lost to the game's own queued commands, which run a little later - the yes / no
// layout stayed); until our rows are in, the window's _root is scaled to 0 (author: the yes / no layout still flashed
// for ~2 frames; hiding the movie with 0x459550 instead paused it - its queued commands then ran after ours and the
// yes / no layout came back), then its own scale is put back; closing hides the movie at once and sets +0xEF.
namespace opts {

// W5 5.10 B: title, names and help are the texts' NAMES in tourney_text.hpp (ttext::get gives the text - the English
// there, or a Text add-on's); a name it does not know ("3") is shown as it is
struct Row { const char *title; int value, count; const char *const *names; const char *help; };
const char *const kTypeNames[2] = { "type_single", "type_double" };
const char *const kOnOff[2] = { "off", "on" };
const char *const kGhostNames[5] = { "3", "4", "5", "6", "7" };
Row g_rows[4] = {
	{ "type", 0, 2, kTypeNames, "type_help" },
	{ "simultaneous", 1, 2, kOnOff, "simultaneous_help" },
	{ "ghosts", 4, 5, kGhostNames, "ghosts_help" },
	{ "start", 0, 0, nullptr, "start_help" },
};
constexpr int kRows = 4;
// the same window as the quit confirmation (W2, author 2026-11-23: B on the bracket asks first)
Row g_quit_rows[2] = {
	{ "quit_continue", 0, 0, nullptr, "quit_continue_help" },
	{ "quit_leave", 0, 0, nullptr, "quit_leave_help" },
};
// ...and as VS Ghost Opponent's side choice (v2.0 task 2, 2026-12-24; vs_ghost.hpp): Left / Right (texts as they are -
// ttext::get shows a name it does not know unchanged)
Row g_side_rows[2] = {
	{ "Left", 0, 0, nullptr, "Fight on the left side, as Player 1." },
	{ "Right", 0, 0, nullptr, "Fight on the right side, as Player 2." },
};
enum Kind { kOptions, kQuit, kSide };
Kind g_kind = kOptions;
Row *rows() { return g_kind == kQuit ? g_quit_rows : g_kind == kSide ? g_side_rows : g_rows; }
int nrows() { return g_kind == kOptions ? kRows : 2; }
const char *kind_name() { return g_kind == kQuit ? "quit" : g_kind == kSide ? "side" : "options"; }
enum Phase { kNone, kOpening, kOpen, kClosing };
Phase g_phase = kNone;
uintptr_t g_holder = 0, g_owner = 0, g_dlg = 0;
int g_cursor = 0;
bool g_start = false;      // closing with Start / Leave Tournament (else: back to the menu / the bracket)
ULONGLONG g_t0 = 0;
bool g_built = false;      // our rows are in the window
int g_after_build = -1;    // window updates since the game's own build (-1 = not yet)
std::string g_labels[kRows];

std::wstring ini() { return g_dir + L"t7ghost.ini"; }
void load()
{
	g_rows[0].value = std::clamp(int(GetPrivateProfileIntW(L"ghost_tournament", L"type", 0, ini().c_str())), 0, 1);
	g_rows[1].value = std::clamp(int(GetPrivateProfileIntW(L"ghost_tournament", L"simultaneous", 1, ini().c_str())), 0, 1);
	g_rows[2].value = std::clamp(int(GetPrivateProfileIntW(L"ghost_tournament", L"ghosts", 7, ini().c_str())) - 3, 0, 4);
}
void save()
{
	WritePrivateProfileStringW(L"ghost_tournament", L"type", std::to_wstring(g_rows[0].value).c_str(), ini().c_str());
	WritePrivateProfileStringW(L"ghost_tournament", L"simultaneous", std::to_wstring(g_rows[1].value).c_str(), ini().c_str());
	WritePrivateProfileStringW(L"ghost_tournament", L"ghosts", std::to_wstring(g_rows[2].value + 3).c_str(), ini().c_str());
}
uintptr_t wrapper() { uint64_t w = 0; return g_dlg && t7::rd(g_dlg + 0x88, w) ? uintptr_t(w) : 0; }
std::string label(int r)
{
	const Row &x = rows()[r];
	return x.names ? ttext::get(x.title) + ":   &lt;  " + ttext::get(x.names[x.value]) + "  &gt;" : ttext::get(x.title);
}
void set_label(uintptr_t w, int r)
{
	char var[40];
	snprintf(var, sizeof var, "$button_big_text%d", r + 1);
	g_labels[r] = label(r);
	gb::fn<void(__fastcall *)(uintptr_t, const char *, const char *, const char *, bool, bool, int)>(gbm::kSetTextVar)(
		w, var, gbm::lang_code(), g_labels[r].c_str(), false, false, 0x400);
}
void highlight(uintptr_t w)
{
	for (int r = 0; r < nrows(); ++r)
		gbm::play_at(w, gbm::big_path(r), r == g_cursor ? "Select" : "Normal");
	gbm::set_info(w, ttext::get(rows()[g_cursor].help));
}
void build(uintptr_t w)
{
	gbm::GVal a[2];
	a[0].type = 6, a[0].data = uint64_t(uintptr_t("Button_L"));
	const double n = nrows();
	a[1].type = 5, std::memcpy(&a[1].data, &n, 8);
	gb::fn<void(__fastcall *)(uintptr_t, const char *, gbm::GVal *, int)>(gbm::kInvokeQueued)(w, "_root.SetButtonType", a, 2);
	for (int r = 0; r < nrows(); ++r)
		set_label(w, r);
	static std::string msg;
	msg = g_kind == kSide ? std::string("Select Side") : ttext::get(g_kind == kQuit ? "quit_title" : "options_title");
	const char *const kMsg = msg.c_str();
	gbm::GVal m[2];
	m[0].type = 6, m[0].data = uint64_t(uintptr_t(kMsg));
	m[1].type = 5;
	gb::fn<uintptr_t(__fastcall *)(uintptr_t, const char *, gbm::GVal *, int)>(gbm::kInvoke)(
		w, "_root.WindowArea_mc.Window_mc.WindowContents_mc.DT_Message_mc.SetHtmlText", m, 2);
	gb::fn<void(__fastcall *)(uintptr_t, const char *, const char *)>(gbm::kGotoPlay)(w, "_root.WindowArea_mc", "Start");
	for (int i = nrows(); i < 5; ++i)
		gbm::play_at(w, gbm::big_path(i), "Off");
	highlight(w);
	logf("tourney options: %s window built", kind_name());
}

bool open(Kind kind = kOptions)
{
	if (g_phase != kNone)
		return false;
	g_owner = tscreen::owner();
	if (!g_owner)
		return logf("tourney options: no CCharacterSelect owner"), false;
	g_kind = kind;
	if (kind == kOptions)
		load();
	g_holder = gb::fn<uintptr_t(__fastcall *)(uintptr_t)>(0x26BDC0)(g_owner + 0x50);
	if (!g_holder)
		return false;
	t7::rd(g_holder + 0x20, g_dlg);
	gb::fn<void(__fastcall *)(uintptr_t, const char *)>(0x2A19B0)(g_holder, "prc_625"); // replaced once built
	gb::fn<void(__fastcall *)(uintptr_t, int)>(0x2A19A0)(g_holder, 0);
	gb::fn<void(__fastcall *)(uintptr_t, uint8_t, int, bool)>(0x2A18E0)(g_holder, 0, 2, false);
	g_cursor = kind == kOptions ? kRows - 1 : 0, g_built = false, g_after_build = -1, g_start = false, g_t0 = GetTickCount64();
	gbm::g_foreign_trig = 0, gbm::g_foreign_confirm = -1, gbm::g_foreign_dlg = g_dlg;
	g_phase = kOpening;
	logf("tourney options: dialog %p opened", (void *)g_dlg);
	return true;
}
void finish(bool start)
{
	g_start = start, g_phase = kClosing, g_t0 = GetTickCount64();
	if (const uintptr_t w = wrapper())
		gb::fn<void(__fastcall *)(uintptr_t, bool)>(0x459550)(w, false); // gone at once
	*reinterpret_cast<volatile uint8_t *>(g_dlg + 0xEF) = 1;         // done on its next update
	logf("tourney options: closing (%s)", g_kind == kQuit ? (start ? "leave" : "continue") : g_kind == kSide ? (start ? g_cursor ? "right" : "left" : "back") :
		start ? "start" : "back");
	gbm::ui_sound(start ? 0x110 : 0x111);
	if (start && g_kind == kOptions)
		save();
}

// the dialog's per-frame update (gbm::g_foreign_tick) and the menu frames: true = closed this frame, *start = Start chosen
bool tick(bool *start)
{
	if (g_phase == kNone)
		return false;
	const ULONGLONG now = GetTickCount64();
	if (g_phase == kClosing)
	{
		uint8_t done = 0;
		if (!(t7::rd(g_dlg + 0xE9, done) && done) && now - g_t0 < 3000)
			return false;
		if (!done)
			logf("tourney options: the window did not report done in 3 s - removed anyway");
		gbm::g_foreign_dlg = 0;
		if (tscreen::owner() == g_owner)
			gb::fn<void(__fastcall *)(uintptr_t, uintptr_t)>(0x556440)(g_owner + 0x50, g_holder);
		g_phase = kNone, g_holder = g_dlg = 0;
		*start = g_start;
		logf("tourney options: closed (%s)", g_start ? "start" : "back");
		return true;
	}
	const uintptr_t w = wrapper();
	if (!w)
		return false;
	static double sx = 100, sy = 100;
	static bool shrunk = false;
	if (!g_built && !shrunk) // not on screen until our rows are in (the movie keeps running)
	{
		hud::DisplayInfo di;
		if (hud::clip_info(w, "_root", di, 0))
		{
			sx = hud::di_d(di, 0x18), sy = hud::di_d(di, 0x20);
			hud::di_d(di, 0x18) = 0, hud::di_d(di, 0x20) = 0;
			hud::clip_info(w, "_root", di, 0x18);
			shrunk = true;
		}
	}
	int32_t countdown = 1;
	static ULONGLONG last_count = 0;
	if (!g_built && t7::rd(g_dlg + 0xB8, countdown) && countdown == 0 && now - last_count >= 10) // once per frame
	{
		last_count = now;
		if (++g_after_build >= 2) // the game's own build ran 2 updates ago: its queued commands are done
		{
			build(w), g_built = true, g_phase = kOpen;
			hud::DisplayInfo di;
			if (shrunk && hud::clip_info(w, "_root", di, 0))
				hud::di_d(di, 0x18) = sx, hud::di_d(di, 0x20) = sy, hud::clip_info(w, "_root", di, 0x18);
			shrunk = false;
		}
	}
	if (g_phase != kOpen)
		return false;
	const uint32_t in = gbm::g_foreign_trig.exchange(0);
	if (in & (gbm::kInUp | gbm::kInDown))
	{
		g_cursor = (g_cursor + ((in & gbm::kInDown) ? 1 : nrows() - 1)) % nrows();
		gbm::ui_sound(0x111);
		highlight(w);
	}
	if ((in & (gbm::kInLeft | gbm::kInRight)) && rows()[g_cursor].count > 1)
	{
		Row &x = rows()[g_cursor];
		x.value = (x.value + ((in & gbm::kInRight) ? 1 : x.count - 1)) % x.count;
		gbm::ui_sound(0x111);
		set_label(w, g_cursor);
	}
	if ((in & gbm::kInConfirm) && g_kind == kQuit)
		finish(g_cursor == 1); // Leave Tournament / Continue Tournament
	else if ((in & gbm::kInConfirm) && g_kind == kSide)
		finish(true); // the side under the cursor (g_cursor: 0 left, 1 right)
	else if ((in & gbm::kInConfirm) && g_cursor == kRows - 1)
		finish(true);
	return false;
}

} // namespace opts

// VS Ghost Opponent (vs_ghost.hpp): "Select Side" over the main menu; done(chosen, side) when it has closed (game thread)
void (*g_side_done)(bool chosen, int side) = nullptr;
bool open_side_window(void (*done)(bool chosen, int side))
{
	if (g_t.open || g_t.active || opts::g_phase != opts::kNone || !opts::open(opts::kSide))
		return false;
	g_side_done = done;
	offmenu::g_tourney_open = true; // the main menu under the window takes no input
	g_t.prev_pad = 0xFFFF;
	std::fill(std::begin(g_t.prev_keys), std::end(g_t.prev_keys), true);
	return true;
}

// Offline > Ghost Tournament confirmed (game thread): the options window first
bool on_open()
{
	if (g_t.open || opts::g_phase != opts::kNone || !opts::open())
		return false;
	offmenu::g_tourney_open = true; // the main menu under the window takes no input
	g_t.prev_pad = 0xFFFF;
	std::fill(std::begin(g_t.prev_keys), std::end(g_t.prev_keys), true);
	return true;
}

// Start Tournament: the bracket with the chosen settings
bool show_bracket() // (again): the bracket over the main menu - the menu's background scene saved at the start is kept
{                  // (author's test 2026-11-23: saved again after a fight it was a black scene, restored later)
	if (!open_screen())
		return false;
	g_t.open = true, offmenu::g_tourney_open = true;
	g_t.prev_pad = 0xFFFF; // a held press does not count
	std::fill(std::begin(g_t.prev_keys), std::end(g_t.prev_keys), true);
	g_t.sim_t = GetTickCount64();
	return true;
}
bool start_tournament()
{
	const tcore::Type type = opts::g_rows[0].value ? tcore::kDouble : tcore::kSingle;
	if (!draw(type, opts::g_rows[2].value + 3))
		return false;
	g_t.active = true, g_t.match = -1, g_t.launching = g_t.launched = false, g_t.have_result = false;
	g_t.my_chars.clear(), g_t.my_skins.clear(), g_t.my_moku.clear();
	g_t.announced.clear(), g_t.start_banner = true;
	tobi::reset();
	g_t.told_match = g_t.told_gvg = -1, g_t.told_out = g_t.told_champion = false, g_t.chat_clear = true;
	g_t.ghost_black = false, g_t.ghost_exit_t = 0;
	g_t.bg_scene = jb::embed_bg_current(); // the main menu's own scene (kept for the whole tournament)
	if (!open_screen())
		return false;
	g_t.open = true, offmenu::g_tourney_open = true;
	g_t.prev_pad = 0xFFFF; // the confirm press itself is still held
	std::fill(std::begin(g_t.prev_keys), std::end(g_t.prev_keys), true);
	return true;
}

// closing: ask the screen to finish (tourney_screen.hpp), remove it once done (or after 3 s), then the menu comes back
void start_close(State::Phase why)
{
	tscreen::request_close();
	g_t.phase = why, g_t.close_t = GetTickCount64();
}
void close(bool for_match = false) // for_match: on to a match - the main menu itself stays hidden
{
	tchat::close();
	g_t.chat_queue.clear();
	tscreen::remove();
	g_t.open = g_t.shown = false, offmenu::g_tourney_open = false;
	for (const std::string &r : tobi::clear()) // a banner never outlives the bracket; unfinished ones come again
		g_t.announced.erase(r);
	background_redirect(false); // real Online mode keeps its own video
	bracket_music(for_match ? 2 : 0);
	guide_restore();
	hide_menu(false, for_match);
	gbm::restore_tourney_result(); // the shared dialog movie must never stay at scale 0
	if (!g_t.bg_restored)
		jb::embed_bg_scene(g_t.bg_scene); // the bracket switched the background to the online scene
	g_t.bg_restored = false;
	offmenu::g_highlight_tourney = true; // back in the Offline sub-menu on Ghost Tournament (author 2026-11-23)
	logf("tourney: closed (background scene %d back)", g_t.bg_scene);
}

// ---- matches (W2 step 5, first version). The player's match: A on the bracket -> the bracket closes -> the menu is
// pressed through to Ghost Battle (its confirm with the tournament flag, offline_menu.hpp) -> Character Select -> a
// regular fight against the Ghost Player's character (gb::g_choice, ghostbattle.hpp forces type 0), Game Options rounds
// -> the result window reports the score (gbmenu.hpp tournament_items) and returns to the main menu -> the bracket comes
// back with the result. Ghost Player matches are simulated for now (one every 1.5 s while the bracket is up; watching
// them needs F-GVG).
int rounds_to_win()
{
	uint64_t o = 0;
	uint8_t r = 0;
	if (!t7::rd(t7::exe_base() + 0x34CE450, o) || !o || !t7::rd(uintptr_t(o) + 0xA1E0, r))
		return 2;
	return std::clamp(int(r), 1, 5);
}
void fill_looks(); // below (after node_of)
// the log never holds the player's Steam name (standing rule): entrant 0 is "You"
const char *log_name(int e) { return e == 0 ? "You" : e > 0 && e < int(g_t.names.size()) ? g_t.names[e].c_str() : "?"; }
void report(int mi, int win_side, int r0, int r1)
{
	const tcore::Match &x = g_t.bracket.m[mi];
	const int we = x.s[win_side].entrant, le = x.s[1 - win_side].entrant;
	const std::string round = x.round;
	g_t.bracket.report(mi, win_side, r0, r1);
	tscreen::fill(g_t.bracket, g_t.names);
	fill_looks();
	const int wr = win_side ? r1 : r0, lr = win_side ? r0 : r1;
	say_system(ttext::fmt("chat_result", { ttext::round(round), g_t.names[we], g_t.names[le], std::to_string(wr), std::to_string(lr) }));
	say_ghost(we, &gplayers::Player::win), say_ghost(le, &gplayers::Player::lose);
	logf("tourney: %s: %s beats %s %d-%d", round.c_str(), log_name(we), log_name(le), wr, lr);
}
// a ready Ghost match that simulate_one may decide (Simultaneous Battles): the player's own round banner waits for them
// a match may be started (played or spectated) once no banner is pending and its round's banner has played
bool round_open(const char *round) { return !tobi::busy() && tobi::shown(round); }
bool ghost_ready()
{
	const int limit = g_t.bracket.alive(0) ? g_t.bracket.tier_of(0) : 1000;
	for (const int mi : g_t.bracket.playable())
	{
		const tcore::Match &x = g_t.bracket.m[mi];
		if (x.s[0].entrant != 0 && x.s[1].entrant != 0 && x.tier <= limit)
			return true;
	}
	return false;
}
bool simulate_one() // a ready Ghost Player match (not the player's): random winner, plausible round score
{
	// never ahead of the player's round (author 2026-11-23): only matches up to the tier of the player's next match
	const int limit = g_t.bracket.alive(0) ? g_t.bracket.tier_of(0) : 1000;
	for (const int mi : g_t.bracket.playable())
	{
		const tcore::Match &x = g_t.bracket.m[mi];
		if (x.s[0].entrant == 0 || x.s[1].entrant == 0 || x.tier > limit)
			continue;
		if (!g_t.announced.count(x.round)) // its round's banner first (a Loser's round while the player is in the winners')
		{
			g_t.announced.insert(x.round);
			tobi::push_round(x.round);
			return false;
		}
		const int ws = int(g_t.rng() % 2), need = rounds_to_win(), lr = int(g_t.rng() % need);
		report(mi, ws, ws == 0 ? need : lr, ws == 1 ? need : lr);
		return true;
	}
	return false;
}
// the tree node of a match (its first screen slot). Single: node = slot / 2. Double: the online lobby lights winners'
// matches as nodes 0-7 (Round 1 x4, Round 2 x2, Semi Finals, Grand Final) and losers' matches as index + 8 (0x42A324:
// Loser's Round 1 x2, Loser's Round 2 x2, Loser's Round 3, Loser's Final) - author's test 2026-11-24: slot / 2 lit
// Round 2 for a Loser's Round 1 match. Double slots: 0-7 R1, 8-11 LR1, 12-15 R2, 16-19 LR2, 20-21 SF, 22-23 LR3,
// 24-25 LF, 26-27 GF.
int node_of(int slot)
{
	if (g_t.type == tcore::kSingle)
		return slot / 2;
	static const int kNode[14] = { 0, 1, 2, 3, 8, 9, 4, 5, 10, 11, 6, 12, 13, 7 }; // by slot / 2
	return slot >= 0 && slot < 28 ? kNode[slot / 2] : -1;
}
// the lobby's own looks on our bracket (author 2026-11-24): prize, box states, portraits - after every fill
// the state / portrait boxes are numbered like the name slots (author's test 2026-11-24, double elimination: node * 2 +
// side put Loser's Round 1 portraits into Loser's Round 2 and Round 2 states onto Loser's Round 1) - the node numbers
// are only for the tree highlight
int look_idx(int slot) { return slot; }
// the profile picture of an entrant (author 2026-11-24): the player's Steam avatar, a Ghost Player's own picture
uintptr_t avatar_of(int e, int idx)
{
	if (e < 0 || e >= int(g_t.names.size()))
		return 0;
	tavatar::g_slot = e; // one texture per player (the movie's picture e)
	return e == 0 ? tavatar::player() : tavatar::ghost(g_t.names[e]);
}
void fill_looks()
{
	const tcore::Bracket &b = g_t.bracket;
	if (tscreen::g_screen)
		tavatar::begin(tscreen::g_screen_no); // a new bracket screen: new textures (the old ones are gone after a fight)
	tscreen::set_prize(prize()); // what the winner is paid (end_tick)
	for (int mi = 0; mi < int(b.m.size()); ++mi)
	{
		const tcore::Match &x = b.m[mi];
		for (int sd = 0; sd < 2; ++sd)
		{
			const int e = x.s[sd].entrant, idx = look_idx(x.s[sd].slot);
			int state = 10, ch = -1; // Empty: nobody there yet
			if (e >= 0)
			{
				state = !x.done() ? 1 : x.bye ? 6 : (x.winner == e ? 6 : 7); // Battle_Wait / Win / Lose
				if (e == 0)
				{
					const auto it = g_t.my_chars.find(mi);
					ch = it != g_t.my_chars.end() ? it->second : -1; // the player's pick of that match (none before)
				}
				else if (e < int(g_t.chars.size()))
					ch = g_t.chars[e];
			}
			tscreen::set_state(idx, state);
			tscreen::set_icon(idx, ch, e == 0 && g_t.my_skins.count(mi), e == 0 && g_t.my_moku.count(mi));
			if (tscreen::g_screen) // only with a bracket screen (the textures are made for it)
				tscreen::set_avatar(idx, e, avatar_of(e, idx));
		}
	}
	if (b.type == tcore::kSingle && b.champion_slot >= 0)
	{
		const int e = b.champion;
		tscreen::set_state(look_idx(b.champion_slot), e >= 0 ? 6 : 10);
		if (tscreen::g_screen)
			tscreen::set_avatar(look_idx(b.champion_slot), e, avatar_of(e, look_idx(b.champion_slot)));
		tscreen::set_icon(look_idx(b.champion_slot), e > 0 && e < int(g_t.chars.size()) ? g_t.chars[e] : e == 0 && !g_t.my_chars.empty() ?
			std::prev(g_t.my_chars.end())->second : -1, e == 0 && !g_t.my_chars.empty() && g_t.my_skins.count(std::prev(g_t.my_chars.end())->first),
			e == 0 && !g_t.my_chars.empty() && g_t.my_moku.count(std::prev(g_t.my_chars.end())->first));
	}
}
// Ghost vs Ghost (F-GVG, author 2026-11-23): with Simultaneous Battles Off - or once the player is out - the matches are
// played one at a time in bracket order and the Ghost Player matches are FOUGHT by two Ghosts while the player watches
// (each announced in the chat; the player starts it with A - author 2026-11-23, first it started by itself after 4 s).
// Simultaneous Battles On: the Ghost matches of the player's round are decided in the background as before.
bool spectating() { return opts::g_rows[1].value == 0 || !g_t.bracket.alive(0); }
std::wstring wide(const std::string &u)
{
	std::wstring w(size_t(MultiByteToWideChar(CP_UTF8, 0, u.c_str(), int(u.size()), nullptr, 0)), wchar_t(0));
	MultiByteToWideChar(CP_UTF8, 0, u.c_str(), int(u.size()), w.data(), int(w.size()));
	return w;
}
int next_in_order() // the first playable match in bracket order
{
	const auto ready = g_t.bracket.playable();
	return ready.empty() ? -1 : *std::min_element(ready.begin(), ready.end());
}
void start_gvg(int mi)
{
	const tcore::Match &x = g_t.bracket.m[mi];
	const int a = x.s[0].entrant, bb = x.s[1].entrant;
	gb::Choice c;
	c.ch = g_t.chars[bb], c.show_name = wide(g_t.names[bb]), c.p1_ch = g_t.chars[a];
	{
		std::lock_guard lk(gb::g_choice_mx);
		gb::g_choice = c;
	}
	g_t.match = mi, g_t.gvg = true, g_t.gvg_lifted = false;
	g_gvg = true;
	logf("tourney: spectating %s: %s (char %d) vs %s (char %d)%s", x.round, g_t.names[a].c_str(), c.p1_ch, g_t.names[bb].c_str(), c.ch,
		g_brain2 ? "" : " - the second Ghost is not loaded yet");
	gb::g_tourney_fight_set = false;
	g_curtain_up = GetTickCount64(), g_curtain_down = 0;
	g_t.match_close_at = GetTickCount64() + ULONGLONG(kCurtainIn * 1000) + 50;
}
// Character Select of a spectated match: confirmed for the player (game thread, every frame via gbmenu's XInput poll)
void frame_tick()
{
#ifndef T7_PUBLIC
	{ // diagnosis (2026-11-23: nothing was logged during the spectated match's Character Select)
		static ULONGLONG last = 0;
		const ULONGLONG t = GetTickCount64();
		if (g_t.gvg && t - last > 2000)
			last = t, logf("tourney: spectating diag - frame tick (via %d): active %d launched %d fight_set %d since launch %llu ms",
				gbm::g_frame_via.load(), int(g_t.active), int(g_t.launched), int(gb::g_tourney_fight_set.load()), t - g_t.launched_t);
	}
#endif
	// the fight is set up (its loading screen comes): the black lifts - ONCE per match (author's test 2026-11-23: still
	// "set up" at the end of the fight, this lifted the end-of-match black again - result window and menu showed)
	if (g_t.active && g_t.gvg && g_t.launched && gb::g_tourney_fight_set && !g_t.gvg_lifted && g_curtain_up && !g_curtain_down)
		g_curtain_down = GetTickCount64() + 300, g_t.gvg_lifted = true,
		g_mute_until = GetTickCount64() + 300 + 2000; // the announcer's character call ends under the loading screen (author)
	if (!g_t.active || !g_t.gvg || !g_t.launched || gb::g_tourney_fight_set)
		return;
	const ULONGLONG now = GetTickCount64();
	if (now - g_t.launched_t > 20000 || now - g_t.cs_inject_t < 600)
		return;
	g_t.cs_inject_t = now;
	gbm::g_confirm_pulse = now; // Confirm through the game's menu input for ~60 ms (gbmenu.hpp's trigger hook)
	logf("tourney: spectating - Character Select confirmed for the player");
}
void start_match(int mi)
{
	const tcore::Match &x = g_t.bracket.m[mi];
	const int opp = x.s[0].entrant == 0 ? x.s[1].entrant : x.s[0].entrant;
	g_t.gvg = false, g_gvg = false;
	gb::Choice c;
	c.ch = g_t.chars[opp];
	{
		const std::string &u = g_t.names[opp];
		std::wstring w(size_t(MultiByteToWideChar(CP_UTF8, 0, u.c_str(), int(u.size()), nullptr, 0)), wchar_t(0));
		MultiByteToWideChar(CP_UTF8, 0, u.c_str(), int(u.size()), w.data(), int(w.size()));
		c.show_name = w; // the in-match name (ghostbattle.hpp rename_record)
	}
	{
		std::lock_guard lk(gb::g_choice_mx);
		gb::g_choice = c;
	}
	g_t.match = mi;
	logf("tourney: your match %s vs %s (char %d)", x.round, g_t.names[opp].c_str(), c.ch);
	gb::g_tourney_fight_set = false;
	// black while the menu is pressed through to Ghost Battle; the bracket starts closing only once it is fully black
	// (author's test 2026-11-23: its closing animation and the background switch lit up under the half-faded curtain)
	g_curtain_up = GetTickCount64(), g_curtain_down = 0;
	g_t.match_close_at = GetTickCount64() + ULONGLONG(kCurtainIn * 1000) + 50;
}
bool match_launching() { return g_t.launching; }
bool match_pending() // the confirm that starts Ghost Battle takes it (offline_menu.hpp)
{
	if (!g_t.launching)
		return false;
	g_t.launching = false, g_t.launched = true, g_t.launched_t = GetTickCount64();
	if (!g_t.gvg) // spectating: black through the automatic Character Select, lifted when the fight is set up (frame_tick)
		g_curtain_down = GetTickCount64() + kCurtainHold; // Ghost Battle is starting: the game's own fade takes over
	return true;
}
// the result window (gbmenu.hpp, game thread)
void on_result(bool won, int mine, int theirs, int my_char)
{
	if (!g_t.active || g_t.match < 0)
		return;
	curtain_now(); // the result window closes itself - black from here to the bracket
	g_t.have_result = true, g_t.won = won, g_t.mine = mine, g_t.theirs = theirs, g_t.my_char = my_char;
	if (!g_t.gvg)
	{
		g_t.my_chars[g_t.match] = my_char;
		int32_t side = 0;
		const uintptr_t me = gb::player_info(1);
		const bool have = me && t7::rd(me + gb::kInfoSide, side);
		if (have && skapi::side(side ? 1 : 0))
			g_t.my_skins.insert(g_t.match);
		else
			g_t.my_skins.erase(g_t.match);
		if (have && skapi::g_moku_side && skapi::g_moku_side(side ? 1 : 0)) // played as Mokujin
			g_t.my_moku.insert(g_t.match);
		else
			g_t.my_moku.erase(g_t.match);
	}
}
// on the main menu with the bracket closed: press through to Ghost Battle, or bring the bracket back after a match
void between_tick()
{
	const ULONGLONG now = GetTickCount64();
	if (g_t.launching)
	{
		// the Offline sub-menu's confirm starts Ghost Battle (offline_menu.hpp); on the main level, Offline is entered first
		// (author's test 2026-11-23: an injected confirm never reached the main menu - the Offline sub-menu's own confirm check
		// is answered "confirmed" by offline_menu.hpp's confirm_ext instead, while launching)
		if (now - g_t.launch_t < 250)
			return;
		g_t.launch_t = now;
		if (++g_t.launch_presses > 16)
		{
			logf("tourney: could not reach Ghost Battle from the menu (action %d, in sub %d) - match not started", offmenu::action(),
				int(offmenu::g_in_sub));
			g_t.launching = false, g_t.match = -1;
			g_curtain_down = now; // nothing started: the curtain goes
			show_bracket();
			return;
		}
		if (offmenu::g_in_sub) // in a sub-menu: Offline's confirm check starts Ghost Battle (offline_menu.hpp)
		{
			if (offmenu::action() != offmenu::kOffline)
				logf("tourney: in another sub-menu (action %d) - waiting", offmenu::action());
			return;
		}
		if (offmenu::action() == offmenu::kOffline) // the top level on Offline: open it
		{
			offmenu::g_force_main_confirm = true;
			logf("tourney: opening Offline for the match");
			return;
		}
		// the top level elsewhere: Offline is item 2 (Story, Online, Offline, ...); then try the others
		static const int kTry[] = { 2, 1, 3, 0, 4, 5, 6 };
		const int to = kTry[std::min<int>(g_t.launch_presses - 1, int(std::size(kTry)) - 1)];
		offmenu::g_main_goto = to;
		logf("tourney: top-level cursor -> %d (action %d)", to, offmenu::action());
		return;
	}
	if (g_t.launched && !g_t.have_result && now - g_t.launched_t > 3000 && g_t.gvg)
	{
		// a spectated Ghost vs Ghost match left early (skipped) or not started: decided in the background
		gb::g_tourney_fight_set = false;
		const int mi = g_t.match, ws = int(g_t.rng() % 2), need = rounds_to_win(), lr = int(g_t.rng() % need);
		logf("tourney: spectated match left early - decided in the background");
		g_t.launched = false, g_t.match = -1, g_t.gvg = false, g_gvg = false;
		if (mi >= 0)
			report(mi, ws, ws == 0 ? need : lr, ws == 1 ? need : lr);
		show_bracket();
		return;
	}
	if (g_t.launched && !g_t.have_result && now - g_t.launched_t > 3000 && gb::g_tourney_fight_set.exchange(false))
	{
		// the fight had started: quit from its pause menu (author 2026-11-23: no retry by quitting a match about to be
		// lost) = the player leaves the tournament, back to the plain main menu
		logf("tourney: quit from inside the match - the player leaves the tournament");
		g_t.launched = false, g_t.match = -1;
		g_curtain_down = now;
		close();
		g_t.active = false;
		return;
	}
	if (g_t.launched && !g_t.have_result && now - g_t.launched_t > 3000) // back on the menu without a result
	{
		logf("tourney: back from Ghost Battle without a result - the match was not played");
		g_t.launched = false, g_t.match = -1, g_t.told_match = -1;
		show_bracket();
		return;
	}
	if (g_t.have_result && g_t.match >= 0)
	{
		g_t.launched = false;
		const tcore::Match &x = g_t.bracket.m[g_t.match];
		const int me_side = g_t.gvg ? 0 : x.s[0].entrant == 0 ? 0 : 1; // GvG: the first Ghost (s[0]) was P1
		const int ws = g_t.won ? me_side : 1 - me_side;
		report(g_t.match, ws, me_side == 0 ? g_t.mine : g_t.theirs, me_side == 0 ? g_t.theirs : g_t.mine);
		g_t.have_result = false, g_t.match = -1;
		g_t.gvg = false, g_gvg = false;
		show_bracket();
	}
}

// newly pressed: 0 = A / Enter, 1 = Y / Tab, 2 = B / Esc
std::array<bool, 3> pressed()
{
	WORD pad = 0;
	for (DWORD i = 0; i < 4; ++i)
	{
		XINPUT_STATE st{};
		if (gbm::g_xi_orig && gbm::g_xi_orig(i, &st) == ERROR_SUCCESS) // the real XInput (gbmenu.hpp hooks it)
			pad |= st.Gamepad.wButtons;
	}
	DWORD pid = 0;
	GetWindowThreadProcessId(GetForegroundWindow(), &pid);
	const bool fg = pid == GetCurrentProcessId();
	const bool keys[3] = { fg && (GetAsyncKeyState(VK_RETURN) & 0x8000), fg && (GetAsyncKeyState(VK_TAB) & 0x8000),
		fg && (GetAsyncKeyState(VK_ESCAPE) & 0x8000) };
	const WORD bits[3] = { XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_Y, XINPUT_GAMEPAD_B };
	std::array<bool, 3> r{};
	for (int i = 0; i < 3; ++i)
		r[i] = ((pad & bits[i]) && !(g_t.prev_pad & bits[i])) || (keys[i] && !g_t.prev_keys[i]);
	g_t.prev_pad = pad;
	std::copy(keys, keys + 3, g_t.prev_keys);
	return r;
}

// once per main-menu update (game thread)
void options_tick()
{
	bool start = false;
	if (opts::tick(&start))
	{
		if (opts::g_kind == opts::kQuit) // the quit confirmation over the bracket
		{
			g_t.prev_pad = 0xFFFF; // the closing press does not count on the bracket
			std::fill(std::begin(g_t.prev_keys), std::end(g_t.prev_keys), true);
			if (start)
				logf("tourney: left by the player"), start_close(State::kClosing);
			return;
		}
		if (opts::g_kind == opts::kSide) // VS Ghost Opponent's side choice
		{
			offmenu::g_tourney_open = false;
			if (g_side_done)
				g_side_done(start, opts::g_cursor);
			return;
		}
		offmenu::g_tourney_open = false;
		if (start)
			start_tournament();
		return;
	}
	if (opts::g_phase == opts::kOpen && pressed()[2]) // B / Esc: back to the menu (quit window: back to the bracket)
		opts::finish(false);
}

// WINNER! artwork file names by character id (2026-12-25, author: every character's artwork must show, Ghost or not -
// Bob, Fahkumram, Master Raven, Panda, Kunimitsu and Lidia have no Ghost profile). The same spelling as the Ghost profile
// names (no spaces), so a character's file is found either way; the character is the one the player won the final with.
const char *winner_art_name(int ch)
{
	static const char *const kNames[] = {
		"Paul", "Law", "King", "Yoshimitsu", "Hwoarang", "Xiaoyu", "Jin", "Bryan", "Heihachi", "Kazuya",      // 0-9
		"Steve", "Jack-7", "Asuka", "DevilJin", "Feng", "Lili", "Dragunov", "Leo", "Lars", "Alisa",           // 10-19
		"Claudio", "Katarina", "LuckyChloe", "Shaheen", "Josie", "Gigas", "Kazumi", "Kazumi", "Nina", "MasterRaven", // 20-29
		"Lee", "Bob", "Akuma", "Kuma", "Panda", "Eddy", "Eliza", "Miguel", nullptr, nullptr,                  // 30-39
		nullptr, nullptr, nullptr, "Geese", "Noctis", "Anna", "Lei", "Marduk", "ArmorKing", "Julia",          // 40-49
		"Negan", "Zafina", "Ganryu", "Leroy", "Fahkumram", "Kunimitsu", "Lidia" };                            // 50-56
	return ch >= 0 && ch < int(std::size(kNames)) ? kNames[ch] : nullptr;
}

// the end sequence (W2 step 6): Congratulations, then the WINNER! screen (overlay.hpp winner_draw) with the player's
// character's artwork (t7ghost\tournament\winner\<name>.png / .jpg / .jpeg), PLACEHOLDER when it has none
bool prepare_winner()
{
	ghost::Brain *br = g_brain;
	// Mokujin (2026-12-23, the author's Mokujin.jpg): the final match fought as him (the same match as the champion box's icon) -> his own
	// artwork, Jin's when it is missing (his fight is Jin's id 6)
	const bool moku = !g_t.my_chars.empty() && g_t.my_moku.count(std::prev(g_t.my_chars.end())->first);
	const std::string key = moku ? std::string("Mokujin") : br && g_t.my_char >= 0 ? profile_key(br, g_t.my_char) : std::string();
	const std::wstring dir = g_dir + L"tournament\\winner\\";
	// .png, .jpg or .jpeg (author 2026-11-29: jpg keeps the public download small; WIC decodes all three). winner_text.png
	// stays PNG (it needs its alpha).
	auto find_art = [&](const std::wstring &base) {
		for (const wchar_t *ext : { L".png", L".jpg", L".jpeg" })
			if (const std::wstring p = base + ext; GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES)
				return p;
		return std::wstring();
	};
	// the names to look for: the Ghost profile name, then the built-in name of the character id (a character without a
	// Ghost has no profile name; a profile spelled differently still finds the built-in name)
	std::vector<std::string> names;
	if (!key.empty())
		names.push_back(key);
	if (!moku)
		if (const char *n = winner_art_name(g_t.my_char); n && (names.empty() || _stricmp(n, names[0].c_str()) != 0))
			names.push_back(n);
	std::wstring png;
	// W5 5.2: an add-on's artwork for this character first (<its tournament folder>\winner\<name>), then ours
	for (const std::string &n : names)
		for (const std::wstring &d : addons::ghost_files().tournament_dirs)
			if (png.empty())
				png = find_art(d + L"winner\\" + std::wstring(n.begin(), n.end()));
	for (const std::string &n : names)
		if (png.empty())
			png = find_art(dir + std::wstring(n.begin(), n.end()));
	if (png.empty() && moku) // no Mokujin artwork: Jin's (his fight's character, by its built-in name)
		if (const char *jin = winner_art_name(g_t.my_char))
			png = find_art(dir + std::wstring(jin, jin + strlen(jin)));
	// no artwork for this character yet: PLACEHOLDER (the author's picture made for this, 2026-12-24; Leo's until then) - the WINNER! sequence and
	// its chests always run
	if (png.empty())
	{
		logf("tourney: no WINNER! artwork for char %d (%s) - the placeholder instead", g_t.my_char, names.empty() ? "no name for this character" : names.back().c_str());
		png = find_art(dir + L"PLACEHOLDER");
		if (png.empty())
			return logf("tourney: no PLACEHOLDER.jpg / .png / .jpeg either - straight back to the menu"), false;
	}
	int wins = 0, losses = 0; // the player's fought matches (byes not counted)
	for (const tcore::Match &x : g_t.bracket.m)
		if (x.done() && !x.bye && (x.s[0].entrant == 0 || x.s[1].entrant == 0))
			++(x.winner == 0 ? wins : losses);
	std::lock_guard lk(g_winner_mx);
	g_winner_path = png, g_winner_text_path = dir + L"winner_text.png";
	g_winner_name = g_t.names[0];
	g_winner_stats = ttext::fmt("winner_stats", { std::to_string(wins), std::to_string(losses) });
	g_winner_tourneys = ttext::fmt("winner_tournaments", { std::to_string(modes::tournaments_won()) });
	logf("tourney: WINNER! artwork for char %d: %ls", g_t.my_char, png.substr(png.find_last_of(L"\\/") + 1).c_str());
	return true;
}
// ---- the parked bracket (Y on the results screen; author 2026-11-29)
bool is_bracket_movie(const std::wstring &n)
{
	return n.rfind(L"SW_UI_OnlineTournament_Single", 0) == 0 || n.rfind(L"SW_UI_OnlineTournament_Double", 0) == 0;
}
void set_root_scale(uintptr_t w, double s)
{
	hud::DisplayInfo di;
	if (hud::clip_info(w, "_root", di, 0) && (hud::di_d(di, 0x18) != s || hud::di_d(di, 0x20) != s))
		hud::di_d(di, 0x18) = s, hud::di_d(di, 0x20) = s, hud::clip_info(w, "_root", di, 0x18);
}
void park_open() // with the results screen: a new bracket screen (the tournament's one is gone by now)
{
	if (g_t.park || tscreen::g_screen)
		return;
	g_t.park_filled = g_t.on_bracket = false, g_t.park_t = g_t.park_close_t = 0;
	g_results_on_bracket = false, g_results_y = false;
	if (tscreen::create(g_t.type))
		g_t.park = true, logf("tourney: parked bracket made (hidden until Y)");
}
// every results-screen frame: filled once loaded; the shown one at full size, the other at 0 (again each frame - a movie
// can register late)
void park_tick()
{
	if (!g_t.park)
		return;
	if (!g_t.park_filled && tscreen::loaded())
	{
		tscreen::fill(g_t.bracket, g_t.names);
		fill_looks();
		tscreen::show();
		g_t.park_filled = true, g_t.park_t = GetTickCount64();
		logf("tourney: parked bracket filled");
	}
	const bool br = g_t.on_bracket;
	for_each_loaded_movie([br](uintptr_t w, const std::wstring &n) {
		if (is_bracket_movie(n))
			set_root_scale(w, br ? 100 : 0);
		else if (n == L"SW_UI_OnlineTournament_Result")
			set_root_scale(w, br ? 0 : 100);
	});
}
// Y works once the parked bracket's own fly-in (unseen) is over
bool park_ready() { return g_t.park && g_t.park_filled && GetTickCount64() - g_t.park_t > 1500; }
void park_flip()
{
	g_t.on_bracket = !g_t.on_bracket, g_results_on_bracket = g_t.on_bracket;
	park_tick(); // at once, this frame
	logf("tourney: results <-> bracket (Y): %s", g_t.on_bracket ? "bracket" : "results");
}
// closed the game's way (finish, then removal - removed at once its movie stayed loaded, 2026-11-23); true once gone
bool park_close()
{
	if (!g_t.park)
		return true;
	if (!g_t.park_close_t)
		tscreen::request_close(), g_t.park_close_t = GetTickCount64();
	if (!tscreen::closed() && GetTickCount64() - g_t.park_close_t < 3000)
		return false;
	tscreen::remove();
	g_t.park = g_t.park_filled = g_t.on_bracket = false, g_t.park_close_t = 0;
	g_results_on_bracket = false, g_results_y = false;
	logf("tourney: parked bracket closed");
	return true;
}
void end_tick()
{
	const ULONGLONG now = GetTickCount64();
	if (!g_t.congrats_played && tcongrats::loaded())
	{
		tcongrats::play(), g_t.congrats_played = true, g_t.play_t = now;
		g_t.winner_art = prepare_winner();
		logf("tourney: end - Congratulations playing");
	}
	const bool timeout = now - g_t.end_t > 30000;
	if (!(g_t.congrats_played && tcongrats::finished()) && !timeout)
		return;
	logf("tourney: Congratulations %s", tcongrats::finished() ? "finished" : "timed out (30 s)");
	tcongrats::remove();
	// the results screen between Congratulations and the WINNER! screen (author 2026-11-25): placements 1-8 (ties shared),
	// trophies, names and pictures; A goes on
	if (tresult::create(result_rows()))
	{
		g_t.end = State::kResults, g_t.end_t = now, g_results_black = 0;
		g_t.prev_pad = 0xFFFF;
		park_open(); // Y: the bracket (author 2026-11-29)
		return;
	}
	start_winner_art(now);
}
// after the results screen: the black fades in, then the artwork (as Congratulations did before)
void results_tick()
{
	const ULONGLONG now = GetTickCount64();
	const auto p = pressed();
	const bool a = p[0], y = p[1];
	park_tick();
	g_results_y = park_ready() && tresult::shown();
	if (g_t.bracket.champion != 0) // a Ghost won (author 2026-11-29): A = back to the menu, under the curtain
	{
		if (!g_t.ghost_exit_t)
		{
			if (g_curtain_up && !g_curtain_down && tresult::shown())
				g_curtain_down = now; // the screen is up under the black: lift it (its entry animation plays)
			g_results_guide = tresult::shown();
			const bool alive = tresult::tick(false);
			if (y && g_results_y && curtain() <= 0.0f) // Y: results <-> the parked bracket (author 2026-11-29)
				park_flip();
			if ((a && tresult::shown() && curtain() <= 0.0f) || !alive)
			{
				g_t.ghost_exit_t = now, g_curtain_up = now, g_curtain_down = 0, g_results_guide = false, g_results_y = false;
				logf("tourney: results screen (a Ghost won) - back to the menu");
			}
			return;
		}
		g_results_y = false;
		if (curtain() < 1.0f)
		{
			tresult::tick(false);
			return;
		}
		// fully black: the parked bracket closed the game's way, the results screen goes, the menu's movies and
		// background scene come back under the black, held kSettle s for the scene's cross-fade (as the WINNER! screen's
		// exit), then the curtain lifts
		tresult::tick(false);
		if (!park_close())
			return;
		tresult::remove();
		g_results_guide = false, g_results_menu = false, g_t.ghost_exit_t = 0;
		g_t.end = State::kNoEnd;
		close();
		g_t.active = false;
		g_curtain_down = now + ULONGLONG(kSettle * 1000);
		return;
	}
	// the player won: A (on the results or on the bracket) -> the results screen closes; the parked bracket closes with
	// it (its own close animation shows when it is the one up); both gone -> the WINNER! sequence
	const bool alive = tresult::tick(a);
	if (alive && !tresult::closing())
	{
		g_results_guide = tresult::shown();
		if (y && g_results_y)
			park_flip();
		return;
	}
	g_results_guide = false, g_results_y = false;
	if (!park_close() || alive)
		return;
	if (!g_t.winner_art)
		return start_winner_art(now);
	if (!g_results_black)
		g_w_art = g_w_text = g_w_out = g_w_after = g_w_switch = g_w_reveal = 0, g_w_black = now, g_winner_show = true,
		g_results_black = now;
	if (ramp(g_w_black, kBlackIn) >= 1.0f)
		start_winner_art(now);
}
void start_winner_art(ULONGLONG now)
{
	if (g_t.winner_art)
	{
		if (!g_w_black)
			g_w_black = now - 1000, g_winner_show = true;
		g_w_art = now; // the artwork fades in from black
		// the artwork is drawn UNDER the game's UI now (underlay.hpp): every loaded movie except the tournament's own would
		// cover it (author's test 2026-11-23: with the background video hidden, SW_UI_Title's black backdrop covered the
		// artwork - our Invoke-based list only had a stale wrapper for it). Hidden until close() (hide_menu(false)).
		for_each_loaded_movie([](uintptr_t w, const std::wstring &name) {
			if (name.rfind(L"SW_UI_OnlineTournament", 0) != 0 && name != L"SW_UI_Result_Lightning" && w != notices::movie())
				hide_one(w, name);
		});
		g_t.end = State::kWinner, g_t.end_t = now;
		g_t.prev_pad = 0xFFFF; // a held button does not count
		return;
	}
	g_t.end = State::kNoEnd;
	close();
	g_t.active = false;
}
// chests earned by this win (design doc section 7 / author 2026-11-23: one per character for the 1st and 2nd win with
// that character, one for overall wins 1-13; none when both are used up). Until W7 brings the unlock table: always one
// placeholder chest (author).
int chest_count() { return unlk::tourney_chests(); } // W7 Step B: 1 while a reward is left, none after the 15th
// the results screen's rows: every entrant by placement (1 = champion; ties share a place), name and picture
std::vector<tresult::Row> result_rows()
{
	std::vector<tresult::Row> rows;
	const tcore::Bracket &b = g_t.bracket;
	for (int e = 0; e < int(g_t.names.size()) && e < int(b.place.size()); ++e)
		rows.push_back({ g_t.names[e], b.place[e] > 0 ? b.place[e] : 1, avatar_of(e, e), e == 0 });
	std::stable_sort(rows.begin(), rows.end(), [](const tresult::Row &x, const tresult::Row &y) { return x.place < y.place; });
	return rows;
}
void winner_tick() // A: the WINNER! text + name + stats (+ syvo_great); A again: (chests) then the fade out
{
	const ULONGLONG now = GetTickCount64();
	const bool a = pressed()[0];
	if (!g_w_text)
	{
		if (a && ramp(g_w_art, kArtIn) >= 1.0f)
		{
			g_w_text = now;
			wsnd::post_anywhere(L"syvo_great");
		}
		return;
	}
	if (!g_w_out)
	{
		// the chests (author 2026-11-23): A opens 1-2 Rainbow chests in front of the artwork (the WINNER! screen is drawn
		// under the game's UI, underlay.hpp); then the screen stays 1 s and fades out. No chests when every Ghost
		// Tournament unlock is owned (W7) - until then one placeholder chest every time (author).
		if (chests::busy())
		{
			if (chests::tick()) // opened: the reward with the game's notice (placeholder until W7: a money bag, author)
			{
				if (!unlk::show_granted()) // W7 Step B: the unlocked items' windows (the game's own unlock window)
					g_w_after = now;
			}
			return;
		}
		if (notices::g_showing)
		{
			// the player closes the game's notice window with the game's own confirm (offline_menu.hpp lets its confirm
			// check through while the tournament owns the input); our A reader stays out of it
			if (!notices::busy())
				g_w_after = now;
			return;
		}
		if (g_w_after)
		{
			if (now - g_w_after >= 1000)
				g_w_out = now, g_w_after = 0;
			return;
		}
		if (a && ramp(g_w_text, kTextIn) >= 1.0f)
		{
			const int n = chest_count();
			if (n > 0 && chests::start(n, chests::kRainbow))
			{
				logf("tourney: WINNER! - %d chest(s)", n);
				unlk::tourney_grant(); // W7 Step B: recorded now (quitting during the chest keeps it)
			}
			else
				g_w_out = now;
		}
		return;
	}
	if (now - g_w_out < ULONGLONG(kOut * 1000))
		return;
	if (!g_w_switch) // fully black: the menu's own background scene, out of sight (its movie is still hidden)
	{
		g_w_switch = now;
		jb::embed_bg_scene(g_t.bg_scene);
		g_t.bg_restored = true;
		logf("tourney: WINNER! black - background scene %d back", g_t.bg_scene);
		return;
	}
	if (!g_w_reveal)
	{
		if (now - g_w_switch < ULONGLONG(kSettle * 1000))
			return;
		hide_menu(false); // the menu's movies back under the black, then the reveal
		g_w_reveal = now;
		return;
	}
	if (now - g_w_reveal < ULONGLONG(kReveal * 1000))
		return;
	g_winner_show = false;
	g_w_black = g_w_art = g_w_text = g_w_out = g_w_after = g_w_switch = g_w_reveal = 0;
	logf("tourney: WINNER! screen done");
	g_t.end = State::kNoEnd;
	close();
	g_t.active = false;
}

// while a tournament runs, the game's live movies (its movie manager) are checked every frame: SW_UI_MainMenu is
// always hidden, and with the bracket up everything not kept visible (author's test 2026-11-23: after Character Select
// the main menu came back as a NEW wrapper that had not Invoked yet, and showed over the bracket)
void enforce_hidden()
{
	if (!g_t.active)
		return;
	// the movies the bracket needs are never left at scale 0 (author's test 2026-11-24: after a tournament that ended with
	// the WINNER! screen - which hides every movie - the next bracket and its start banner were invisible; SW_UI_Title is
	// what the bracket draws through): put back and logged
	if (g_t.shown)
		for_each_loaded_movie([](uintptr_t w, const std::wstring &name) {
			// not the dialog movie: its windows open from scale 0 (the quit window snapped open - log 2026-11-24) and
			// gbmenu shrinks / restores it for the result window itself
			if (!keep_visible(name) || name.empty() || name == L"SW_UI_Dialog_Steam")
				return;
			hud::DisplayInfo di;
			if (hud::clip_info(w, "_root", di, 0) && hud::di_d(di, 0x18) == 0 && hud::di_d(di, 0x20) == 0)
			{
				hud::di_d(di, 0x18) = 100, hud::di_d(di, 0x20) = 100;
				hud::clip_info(w, "_root", di, 0x18);
				logf("tourney: %ls was at scale 0 under the bracket - put back", name.c_str());
			}
		});
	for_each_loaded_movie([](uintptr_t w, const std::wstring &name) {
		if (name == L"SW_UI_MainMenu" || (g_t.shown && !keep_visible(name)))
			hide_one(w, name);
	});
}
void menu_tick()
{
	unlk::menu_frame(); // W7 Step B: the unlock windows' bookkeeping (+ the dev reward test)
	g_guide_on = false; // the bracket tick turns it on
	enforce_hidden();
	if (opts::g_phase != opts::kNone)
		return options_tick();
	if (g_t.end == State::kWinner)
		return winner_tick();
	if (g_t.end == State::kResults)
		return results_tick();
	if (g_t.end != State::kNoEnd)
		return end_tick();
	if (!g_t.open)
	{
		if (g_t.active)
			between_tick();
		return;
	}
	if (g_t.phase != State::kOpen)
	{
		const bool timeout = GetTickCount64() - g_t.close_t > 3000;
		if (!tscreen::closed() && !timeout)
			return;
		if (timeout)
			logf("tourney: the bracket did not report closed in 3 s - removed anyway");
		const State::Phase why = g_t.phase;
		if (why == State::kToEnd) // the player won: Congratulations over the still-hidden menu (end_tick)
		{
			logf("tourney: end - bracket closed, closing the chat");
			tchat::close();
			g_t.chat_queue.clear();
			logf("tourney: end - removing the bracket");
			tobi::clear();
			tscreen::remove();
			guide_hide();
			g_t.shown = false, g_t.phase = State::kOpen;
			if (g_t.bracket.champion != 0) // a Ghost won: the results screen under the black (it lifts once the screen shows)
			{
				g_t.winner_art = false;
				g_results_menu = true;
				if (tresult::create(result_rows()))
				{
					g_t.end = State::kResults, g_t.end_t = GetTickCount64(), g_results_black = 0, g_t.ghost_exit_t = 0;
					g_t.prev_pad = 0xFFFF;
					park_open(); // Y: the bracket (author 2026-11-29)
					logf("tourney: end (a Ghost won) - results screen");
					return;
				}
				logf("tourney: end (a Ghost won) - no results screen, back to the menu");
				g_results_menu = false;
				g_curtain_down = GetTickCount64() + ULONGLONG(kSettle * 1000);
				g_t.end = State::kNoEnd, close(), g_t.active = false;
				return;
			}
			g_results_menu = false;
			logf("tourney: end - creating Congratulations");
			g_curtain_down = GetTickCount64(); // Congratulations shows over the hidden menu
			g_t.end = State::kCongrats, g_t.end_t = GetTickCount64(), g_t.congrats_played = false;
			const int pay = prize();
			norew::pay(pay);
			modes::add_tournament_win(g_t.my_char); // counted when paid: only the champion gets here
			logf("tourney: tournament won - %d in total", modes::tournaments_won());
			if (!tcongrats::create(ttext::get("congratulations_title"), pay, 5))
				g_t.end = State::kNoEnd, close(), g_t.active = false;
			return;
		}
		close(why == State::kToMatch);
		if (why == State::kToMatch) // on to Ghost Battle (the menu is pressed through by between_tick)
			g_t.launching = true, g_t.launch_t = GetTickCount64(), g_t.launch_presses = 0;
		else
			g_t.active = false;
		return;
	}
	if (!g_t.shown && tscreen::loaded())
	{
		tscreen::fill(g_t.bracket, g_t.names);
		fill_looks();
		tscreen::show();
		hide_menu(true);
		g_t.shown = true;
		tobi::hold_until(GetTickCount64() + 1300); // banners once the black and the bracket's fly-in are over
		bracket_music(1);
		if (g_curtain_up)
			g_curtain_down = GetTickCount64() + 150; // the bracket's own "Start" has begun under it
		gbm::restore_tourney_result(); // the result window's movie (hidden while it closed itself) back to its scale
		logf("tourney: bracket shown");
		if (!tchat::open_now())
			tchat::open(1);
		if (g_t.chat_clear) // a new tournament (the chat stays between its matches)
		{
			g_t.chat_queue.clear();
			say_system(ttext::fmt(g_t.type == tcore::kSingle ? "chat_start_single" : "chat_start_double", { std::to_string(g_t.names.size()) }));
			for (int e = 1; e < int(g_t.names.size()); ++e)
				say_ghost(e, &gplayers::Player::enter);
		}
	}
	chat_flush();
	if (curtain() > 0)
		tobi::hold_until(GetTickCount64() + 700); // still (partly) black: no banner yet
	if (tobi::tick()) // a banner is up: the bracket waits (the online lobby does the same)
	{
		pressed();
		return;
	}
	if (g_t.match_close_at) // A was pressed on the match: wait for the black, then close the bracket
	{
		if (GetTickCount64() >= g_t.match_close_at)
			g_t.match_close_at = 0, start_close(State::kToMatch);
		return;
	}
	const auto p = pressed();
	// no button counts until the bracket is up (author's report 2026-12-24: skipping the win pose after a match, a B pressed while the bracket
	// was still loading left the tournament at once - without the question - and the game went back to the main menu)
	if (!g_t.shown)
		return;
	if (p[2] && !g_t.bracket.over()) // B / Esc: leave the tournament - asked first (author 2026-11-23; also once the
	{                                // player is knocked out - author 2026-11-29). Over: B does nothing (the end runs)
		if (opts::open(opts::kQuit))
			return;
		return start_close(State::kClosing);
	}
	tcore::Bracket &b = g_t.bracket;
	const ULONGLONG now = GetTickCount64();
#ifndef T7_PUBLIC
	// dev shortcut (test the end sequence without playing it through): Ctrl+Shift+W decides every match, the player winning
	// (Ctrl+End is the Simple Select test in main.cpp - using it here opened Simple Select over the menu and crashed)
	{
		static bool was = false;
		const bool now_down = (GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_SHIFT) & 0x8000) && (GetAsyncKeyState('W') & 0x8000);
		if (now_down && !was && !b.over())
		{
			logf("tourney: DEV Ctrl+Shift+W - every match decided, the player winning"); if (g_t.my_char < 0) g_t.my_char = 17; // no match played: Leo
			const int need = rounds_to_win();
			for (int guard = 0; guard < 64 && !b.over(); ++guard)
			{
				const auto ready = b.playable();
				if (ready.empty())
					break;
				const tcore::Match &x = b.m[ready.front()];
				const int ws = x.s[0].entrant == 0 ? 0 : x.s[1].entrant == 0 ? 1 : int(g_t.rng() % 2);
				report(ready.front(), ws, ws == 0 ? need : 0, ws == 1 ? need : 0);
			}
		}
		was = now_down;
	}
	// dev shortcut (double elimination test, milestone c): Ctrl+Shift+L decides the matches up to and including the
	// player's next one, which the player LOSES (Ghost matches random) - then on into the losers' bracket for real
	{
		static bool was = false;
		const bool now_down = (GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_SHIFT) & 0x8000) && (GetAsyncKeyState('L') & 0x8000);
		if (now_down && !was && !b.over() && b.alive(0))
		{
			logf("tourney: DEV Ctrl+Shift+L - matches decided up to the player's next one, lost");
			const int need = rounds_to_win();
			for (int guard = 0; guard < 64 && !b.over(); ++guard)
			{
				const auto ready = b.playable();
				if (ready.empty())
					break;
				const int mi = *std::min_element(ready.begin(), ready.end());
				const tcore::Match &x = b.m[mi];
				const bool mine = x.s[0].entrant == 0 || x.s[1].entrant == 0;
				const int ws = mine ? (x.s[0].entrant == 0 ? 1 : 0) : int(g_t.rng() % 2);
				report(mi, ws, ws == 0 ? need : int(g_t.rng() % need), ws == 1 ? need : int(g_t.rng() % need));
				if (mine)
					break;
			}
		}
		was = now_down;
	}
#endif
	// Simultaneous Battles On: Ghost matches are decided only after the banners (author's test 2026-11-24: one was decided
	// during "The Tournament Begins")
	if (tobi::busy() || g_t.start_banner) // the start banner is queued below, in this same tick: it plays first
		g_t.sim_t = now;
	else if (!b.over() && !spectating() && now - g_t.sim_t > 1500 && simulate_one())
		g_t.sim_t = now;
	if (!b.over() && spectating()) // one match at a time, in bracket order: a Ghost match is announced, then watched
	{
		const int nx = next_in_order();
		const tcore::Match *x = nx >= 0 ? &b.m[nx] : nullptr;
		if (x && x->s[0].entrant != 0 && x->s[1].entrant != 0)
		{
			if (g_t.gvg_next != nx)
				g_t.gvg_next = nx, g_t.gvg_t = now; // (its round's banner is queued from gvg_next below)
			else if (g_t.told_gvg != nx && round_open(x->round)) // the line once A works, as "your match"
			{
				g_t.told_gvg = nx;
				say_system(ttext::fmt("chat_spectate", { g_t.names[x->s[0].entrant], g_t.names[x->s[1].entrant] }));
			}
			else if (p[0] && round_open(x->round))
			{
				g_t.gvg_next = -1;
				return start_gvg(nx);
			}
		}
	}
	int mine = b.next_match_of(0);
	if (mine >= 0 && spectating() && next_in_order() != mine)
		mine = -1; // one at a time: the Ghost matches before it are watched first
	g_guide_a = mine >= 0 ? (round_open(b.m[mine].round) ? 1 : 0) : g_t.gvg_next >= 0 && round_open(b.m[g_t.gvg_next].round) ? 2 : 0;
	{
		// the next match lit on the tree, the way the online lobby marks one ("Select"; the previous one "Select_to_Normal")
		const int nx = mine >= 0 ? mine : g_t.gvg_next;
		const int node = nx >= 0 && !b.over() ? node_of(b.m[nx].s[0].slot) : -1;
		// the banners: "The Tournament Begins" first, then each round's when its first match is next
		if (g_t.start_banner)
			tobi::push_start(prize()), g_t.start_banner = false;
		// (Simultaneous Battles: the player's round only once the Ghost matches before it are decided - author 2026-11-24:
		// Loser's Round 2 banner, its results, THEN the Semi Finals banner, THEN the player may start)
		if (nx >= 0 && !b.over() && (spectating() || !ghost_ready()) && !g_t.announced.count(b.m[nx].round))
			g_t.announced.insert(b.m[nx].round), tobi::push_round(b.m[nx].round);
		if (node != g_t.lit_node)
		{
			if (g_t.lit_node >= 0)
				tscreen::set_node(g_t.lit_node, 2);
			if (node >= 0)
				tscreen::set_node(node, 1);
			g_t.lit_node = node;
		}
	}
	g_guide_on = !b.over(); // over: no buttons left on the bracket (the end runs by itself)
	if (g_guide_on && g_guide_shown != g_guide_a)
		guide_apply(g_guide_a);
	// the "your match" line only once A works: no banner pending and the round's banner played (author 2026-11-24: it
	// came while Loser's Round 1 was still being announced / decided)
	if (mine >= 0 && g_t.told_match != mine && round_open(b.m[mine].round))
	{
		const tcore::Match &x = b.m[mine];
		const int opp = x.s[0].entrant == 0 ? x.s[1].entrant : x.s[0].entrant;
		say_system(ttext::fmt("chat_your_match", { ttext::round(x.round), g_t.names[opp] }));
		g_t.told_match = mine;
	}
	if (!b.alive(0) && !g_t.told_out && !b.over())
		say_system(ttext::get("chat_out")), g_t.told_out = true;
	if (b.over() && !g_t.told_champion)
	{
		say_system(ttext::fmt("chat_champion", { g_t.names[b.champion] }));
		g_t.told_champion = true, g_t.over_t = now;
		guide_hide(); // no button guide while the end starts (B no longer leaves)
		logf("tourney: champion %s", log_name(b.champion));
	}
	if (b.over() && g_t.told_champion)
	{
		if (b.champion == 0 && (p[0] || now - g_t.over_t > 3000)) // the player won: on to Congratulations
			return logf("tourney: end - closing the bracket"), start_close(State::kToEnd);
		// a Ghost won (author 2026-11-29): 4 s, a short fade to black, then the results screen (no Congratulations /
		// WINNER!); A there goes back to the menu
		if (b.champion != 0 && !g_t.ghost_black && now - g_t.over_t >= 4000)
			g_t.ghost_black = true, g_curtain_up = now, g_curtain_down = 0, logf("tourney: end (a Ghost won) - curtain");
		if (b.champion != 0 && g_t.ghost_black && curtain() >= 1.0f)
			return logf("tourney: end (a Ghost won) - closing the bracket"), start_close(State::kToEnd);
	}
	if (p[0] && mine >= 0 && round_open(b.m[mine].round)) // only once its round's banner has played (author 2026-11-24)
		start_match(mine);
}

void install()
{
	offmenu::g_on_tournament = &on_open;
	offmenu::g_menu_tick = &menu_tick;
	offmenu::g_match_pending = &match_pending;
	offmenu::g_match_launching = &match_launching;
	gbm::g_tourney_result = &on_result;
	gbm::g_frame_cb = &frame_tick;
	gbm::g_scene_cb = [](int code) { // the main menu is requested while a match of a running tournament is out
		if (g_t.active && g_t.launched && code != 4) // not Character Select (4): the main menu (1, or 5 from the pause menu)
			curtain_now(), logf("tourney: main menu requested - curtain");
	};
	gbm::g_foreign_tick = &options_tick;
	hud::g_invoke_watch = &on_invoke;
	// the menu's own unlock windows wait until the tournament is over and nothing of ours covers the menu (2026-12-15)
	notices::install_hold([] { return g_t.active || g_t.open || g_t.end != State::kNoEnd || curtain() > 0.0f; });
	// our screens up (options window, bracket incl. its quit dialog, Congratulations, results, WINNER! + chest notice):
	// the game sees only directions and Confirm (author 2026-11-29: X opened the hidden menu's Latest News; every button
	// our screens don't use is blocked). Cancel too (author's test 2026-11-29: B on the bracket also backed the hidden
	// Offline sub-menu out to the top level - its guide with "X Display News" replaced the bracket's): every B on these
	// screens is ours (pressed(): quit window, options window, leave). Never during a match (g_t.open is false then).
	gbm::g_in_keep = [] {
		return g_t.open || g_t.end != State::kNoEnd || opts::g_phase != opts::kNone ? uint32_t(0x100F) : ~0u;
	};
}

} // namespace tourney
