// v2.0 F-MENU (W1 step 1, 2026-11-22): extra entries in the main menu's OFFLINE sub-menu. First: "Survival", the 5th
// item under Arcade / Ghost Battle / VS / Practice .
//
// How the game does it (the project log 2026-11-22): the Offline sub-menu is the main menu's own panel Menu_mc.SubMenu_mc
// (10 slots Sub0-Sub9; item clip paths at menu+0x2F0, texts $Sub<i> / $Sub<i>_Glow), built by exe+0x4CE740 for action
// id 2 (+0x4B4) with 4 items; its input (0x4D0D40) runs the list cursor with a HARD-CODED count of 4 and keeps the
// cursor in the global exe+0x34D67B0, which IS the battle type that confirm starts (1 = Treasure = Ghost Battle).
//
// Our entry is drawn in the free slot Sub4, like Jukebox Infinity's virtual main-menu entry: in the Offline list-cursor
// call the list is 5 long; on index 4 the game's cursor stays on 1 (Ghost Battle) while we draw the highlight and the
// description; confirming there starts Ghost Battle with the Survival flag (modes.hpp). The list cursor, confirm and
// info functions are hooked once, by the built-in Jukebox code: we get its extension callbacks
// (jb::embed_set_menu_ext). The sub-menu build itself is hooked here. Game thread only.
#pragma once

namespace offmenu {

constexpr uintptr_t kSubBuild = 0x4CE740;        // (menu): (re)builds the cursor item's sub-menu panel
constexpr uintptr_t kFromSubCursor = 0x4D0DF1;   // return address of the Offline list-cursor call (0x4D0DEC)
constexpr uintptr_t kFromSubConfirm = 0x4D0E50;  // return address of the sub-menu confirm check (0x4D0E4B)
constexpr uintptr_t kFromMainCursor = 0x4D0941;  // the main level's list-cursor call: we are not in a sub-menu
constexpr uintptr_t kSubCursor = 0x34D67B0;      // the sub cursor = battle type
constexpr uintptr_t kGotoPlay = 0x453950, kSetTextRaw = 0x458020, kCallVoid = 0x450C50;
constexpr uintptr_t kOptionsObj = 0x34CE450, kLangIndex = 0x3E0F0, kLangCode = 0x2AFDD0, kInfoBar = 0x34D6780;
constexpr uintptr_t kSfx = 0x441270, kSoundMgr = 0x440D10;
constexpr int kOffline = 2, kGameItems = 4, kGhostBattle = 1, kVsBattle = 2;

template <class F> F fn(uintptr_t rva) { return reinterpret_cast<F>(t7::exe_base() + rva); }

uintptr_t g_menu = 0;      // the main-menu controller (from the build / info calls)
// ---- our entries (author's order 2026-11-22: Arcade, Ghost Battle, Ghost Tournament, [Team Battle,] Survival, VS,
// [VS Team Battle,] Practice). Each one has a visual position, a table index (clip-path table menu+0x2F0, entries 4+ are
// free) and is drawn in slot Sub<visual position>; the game's own items move down past them.
// (kEntries in visual order - vis_of() relies on it - and their tables 4, 5, 6 ... in the same order: set_table() points
// table 4 + i at entry i's slot; author's test 2026-11-29: tables 6 / 5 swapped the two entries' highlights. Index 0 =
// Ghost Tournament)
// under = the game's own item kept under the entry's highlight - the one its confirm starts (the cursor = battle type)
struct Entry { const char *label; int vis; int table; std::string (*info)(); int under; };
std::string tournament_info();
std::string survival_info();
std::string team_ghost_info();
std::string team_vs_info();
std::string vs_ghost_info();
std::string gvg_info();
const Entry kEntries[] = {
	// author's order 2026-12-24: Arcade, Ghost Battle, Ghost Tournament, VS Ghost Opponent, Team Battle VS Ghost, Survival, VS Battle,
	// VS Team Battle, Ghost VS Ghost, Practice
	{ "Ghost Tournament", 2, 4, &tournament_info, kGhostBattle },
	{ "VS Ghost Opponent", 3, 5, &vs_ghost_info, kVsBattle }, // v2.0 task 2 (2026-12-24): VS Battle against a CPU (vs_ghost.hpp)
	{ "Team Battle VS Ghost", 4, 6, &team_ghost_info, kGhostBattle }, // v2.0 W3 step 3c (author's name 2026-11-29)
	{ "Survival", 5, 7, &survival_info, kGhostBattle },
	{ "VS Team Battle", 7, 8, &team_vs_info, kVsBattle }, // v2.0 W3 step 3d: starts VS Battle
	{ "Ghost VS Ghost", 8, 9, &gvg_info, kVsBattle }, // v2.0 task 3 (2026-12-24): VS Battle, two Ghosts, the player watches (vs_ghost.hpp)
};
constexpr int kVsGhost = 1, kTeamGhost = 2, kSurvivalEntry = 3, kTeamVs = 4, kGhostVsGhost = 5;
bool (*g_on_gvg)() = nullptr; // vs_ghost.hpp: Ghost VS Ghost confirmed - arm it (false = not now); VS Battle then starts
// VS Ghost Opponent (vs_ghost.hpp): its confirm opens "Select Side" (false = not now); with a side chosen g_vsgo_launch
// makes the sub-menu's confirm check start VS Battle; g_vsgo_off = any other Offline entry was confirmed
bool (*g_on_vs_ghost)() = nullptr;
void (*g_vsgo_off)() = nullptr;
void (*g_vsgo_menu_tick)() = nullptr; // once per main-menu frame
std::atomic<bool> g_vsgo_launch{ false };
void (*g_on_team_vs)(bool armed) = nullptr; // team_select.hpp: the next VS Battle select is a Team Battle select (or not)
bool (*g_stage_confirm)() = nullptr;        // team_select.hpp: confirm Stage Select's random stage for the player
constexpr int kNEntries = int(std::size(kEntries)), kVisCount = kGameItems + kNEntries;
int g_virtual = -1;        // the cursor is on our entry kEntries[g_virtual] (-1 = on a game item)
bool (*g_on_tournament)() = nullptr; // mode_tournament.hpp: open the Ghost Tournament (game thread); false = not now
bool g_tourney_open = false;         // the tournament screen is up: the main menu's input is swallowed
bool g_highlight_tourney = false;    // the tournament closed: light Ghost Tournament in the sub-menu (nothing was lit)
bool (*g_match_pending)() = nullptr; // mode_tournament.hpp: a tournament match is being started (it pressed confirm)
bool (*g_match_launching)() = nullptr; // the same, without taking it (the sub cursor is held on Ghost Battle meanwhile)
// mode_tournament.hpp, starting a match from the main menu's top level (after a fight the menu comes back there, author's
// test 2026-11-23): the top-level cursor is put on g_main_goto, and the top level's confirm check (0x2C3ED0 called from
// 0x4D09B6) is answered "confirmed" once - Offline opens, then the sub-menu's check starts Ghost Battle
constexpr uintptr_t kFromMainConfirm = 0x4D09BB;
std::atomic<int> g_main_goto{ -1 };
std::atomic<bool> g_force_main_confirm{ false };
bool g_in_sub = false;     // the sub-menu is being navigated (sub-level cursor calls), not the main level
std::atomic<bool> g_on{ true };

const char *lang_code()
{
	uintptr_t o = 0;
	if (!t7::rd(t7::exe_base() + kOptionsObj, o) || !o)
		return "us";
	int32_t i = 0;
	t7::rd(o + kLangIndex, i);
	const char *c = fn<const char *(__fastcall *)(int, bool)>(kLangCode)(i, false);
	return c ? c : "us";
}
uintptr_t wrapper() { uintptr_t w = 0; return g_menu && t7::rd(g_menu + 0x20, w) ? w : 0; }
const char *item_path(int i) { uintptr_t p = 0; return g_menu && t7::rd(g_menu + 0x2F0 + i * 8, p) ? reinterpret_cast<const char *>(p) : nullptr; }
void play(int i, const char *label)
{
	if (const uintptr_t w = wrapper(); w && item_path(i))
		fn<void(__fastcall *)(uintptr_t, const char *, const char *)>(kGotoPlay)(w, item_path(i), label);
}
void set_text(const char *var, const char *text)
{
	if (const uintptr_t w = wrapper())
		fn<void(__fastcall *)(uintptr_t, const char *, const char *, const char *, bool, bool, int)>(kSetTextRaw)(w, var, lang_code(), text, false, false, 0x400);
}
void set_info(const char *text)
{
	uintptr_t bar = 0, w = 0;
	if (!t7::rd(t7::exe_base() + kInfoBar, bar) || !bar || !t7::rd(bar + 0x20, w) || !w)
		return;
	fn<void(__fastcall *)(uintptr_t, const char *, const char *, const char *, bool, bool, int)>(kSetTextRaw)(w, "$InfoText0", lang_code(), text, true, false, 0x400);
	fn<void(__fastcall *)(uintptr_t, const char *)>(kCallVoid)(w, "_root.RefreshScroll");
}
void sfx_cursor() { fn<void(__fastcall *)(uintptr_t, int)>(kSfx)(fn<uintptr_t(__fastcall *)()>(kSoundMgr)(), 0x111); }
int action() { int32_t a = -1; return g_menu && t7::rd(g_menu + 0x4B4, a) ? a : -1; }

std::string tournament_info()
{
	return ttext::get("menu_entry_help") + "<img src = '$COMMAND_BLANK' vspace='-12'>";
}
std::string team_ghost_info() // author's text 2026-11-29
{
	return "Pick a team of up to 8 characters and face off against the CPU."
		"<img src = '$COMMAND_BLANK' vspace='-12'>";
}
std::string team_vs_info() // author's text 2026-11-29
{
	return "Pick a team of up to 8 characters and face off against a second player."
		"<img src = '$COMMAND_BLANK' vspace='-12'>";
}
std::string vs_ghost_info() // author's text 2026-12-24
{
	return "Choose a CPU character to fight and the stage to fight on."
		"<img src = '$COMMAND_BLANK' vspace='-12'>";
}
std::string gvg_info() // author's OK 2026-12-24
{
	return "Choose two characters and a stage, then watch their Ghosts fight."
		"<img src = '$COMMAND_BLANK' vspace='-12'>";
}
std::string survival_info()
{
	char b[256];
	snprintf(b, sizeof b, "Fight Ghost after Ghost with one health bar - how many can you beat in a row? Best streak: %d"
		"<img src = '$COMMAND_BLANK' vspace='-12'>", modes::survival_best());
	return b;
}

// ---- the clip-path table while the Offline panel is up (other sub-menus get the original table): the game's items keep
// their logical index (the cursor = battle type) and are drawn in the slot of their visual position; our entries use
// table entries 4+ pointed at their own slots. Texts are per slot ($Sub<n> by name) and are rewritten after the build.
int vis_of(int logical) // game item -> visual position
{
	int v = logical;
	for (const Entry &e : kEntries)
		if (e.vis <= v)
			++v;
	return v;
}
int logical_of(int vis) // visual position -> game item (-1 = one of ours)
{
	for (int l = 0; l < kGameItems; ++l)
		if (vis_of(l) == vis)
			return l;
	return -1;
}
int entry_at(int vis)
{
	for (int i = 0; i < kNEntries; ++i)
		if (kEntries[i].vis == vis)
			return i;
	return -1;
}
uint64_t g_orig_paths[10] = {};
bool g_have_paths = false;
void set_table(bool offline)
{
	if (!g_menu)
		return;
	static uintptr_t captured_for = 0;
	if (!g_have_paths || captured_for != g_menu) // a new main-menu object starts with the game's own table
	{
		captured_for = g_menu;
		for (int i = 0; i < 10; ++i)
			t7::rd(g_menu + 0x2F0 + i * 8, g_orig_paths[i]);
		g_have_paths = true;
	}
	for (int i = 0; i < kVisCount; ++i)
	{
		int slot = i;
		if (offline)
			slot = i < kGameItems ? vis_of(i) : kEntries[i - kGameItems].vis;
		*reinterpret_cast<volatile uint64_t *>(g_menu + 0x2F0 + i * 8) = g_orig_paths[slot];
	}
}
void set_text_key(const char *var, const char *key)
{
	if (const uintptr_t w = wrapper())
		fn<void(__fastcall *)(uintptr_t, const char *, const char *, uintptr_t, bool, int)>(0x4570E0)(w, var, key, 0, true, 0x400);
}

// draw our entries and fix the slot texts (after the game built the Offline panel, which hides table entries 4-9)
void draw_entry()
{
	char var[16], glow[24];
	for (int i = 0; i < kNEntries; ++i)
	{
		const Entry &e = kEntries[i];
		play(e.table, g_virtual == i && g_in_sub ? "Select" : "Normal");
		// (W5 5.10 B: the Ghost Tournament's entry goes by name - tourney_text.hpp - so a Text add-on may change it)
		const std::string label = (e.info == &tournament_info ? ttext::get("menu_entry") : std::string(e.label)) + "<img src = '$COMMAND_BLANK' vspace='-12'>";
		snprintf(var, sizeof var, "$Sub%d", e.vis), snprintf(glow, sizeof glow, "$Sub%d_Glow", e.vis);
		set_text(var, label.c_str()), set_text(glow, label.c_str());
	}
	static const char *const kKeys[kGameItems] = { "menu_main_21", "menu_main_22", "menu_main_23", "menu_main_24" };
	for (int l = 2; l < kGameItems; ++l) // the game wrote VS / Practice into the slots of their logical index
	{
		snprintf(var, sizeof var, "$Sub%d", vis_of(l)), snprintf(glow, sizeof glow, "$Sub%d_Glow", vis_of(l));
		set_text_key(var, kKeys[l]), set_text_key(glow, kKeys[l]);
	}
}
void highlight(int entry) // our entry lit, Ghost Battle (the game's cursor item underneath) not
{
	play(kEntries[entry].under, "Normal");
	for (int i = 0; i < kNEntries; ++i)
		play(kEntries[i].table, i == entry ? "Select" : "Normal");
	set_info(kEntries[entry].info().c_str());
}

using BuildFn = void(__fastcall *)(uintptr_t);
BuildFn g_build_orig = nullptr;
void __fastcall build_hook(uintptr_t menu)
{
	g_menu = menu;
	const bool offline = g_on && action() == kOffline;
	set_table(offline);
	g_build_orig(menu);
	if (offline)
		draw_entry();
}

// ---- the Jukebox extension callbacks (jukebox/src/mainmenu.hpp)
using CursorFn = uintptr_t(__fastcall *)(uintptr_t, int *, int, const uint8_t *, uintptr_t);
void (*g_menu_tick)() = nullptr; // mode_tournament.hpp: once per main-menu frame (game thread)
void menu_tick() // the main level's update (after_update_ext) and the sub-menu's list cursor both call it - once a frame
{
	static ULONGLONG last = 0;
	const ULONGLONG now = GetTickCount64();
	savesafe::g_menu_seen = true; // the save guard's fallback signal (savesafe.hpp)
	if (now - last < 8)
		return;
	last = now;
	if (g_menu_tick)
		g_menu_tick();
	if (g_vsgo_menu_tick)
		g_vsgo_menu_tick();
}
bool cursor_ext(uintptr_t from, uintptr_t padA, int *cursor, int count, const uint8_t *sel, uintptr_t padB, CursorFn orig, uintptr_t *ret)
{
	if (from == kFromSubCursor) // author's test 2026-11-22: the after-update callback does not run in the sub-menu
		menu_tick();
	if (g_tourney_open && (from == kFromMainCursor || from == kFromSubCursor)) // the tournament screen owns the input
		return *ret = 0, true;
	if (from == kFromMainCursor && cursor)
		if (const int to = g_main_goto.exchange(-1); to >= 0)
			*cursor = to;
	if (from == kFromMainCursor) // the main level: the sub-menu is not being navigated. Like the game's own entries,
	{                           // our entry stays the remembered position for the next time Offline is entered.
		if (g_in_sub)
		{
			g_in_sub = false;
			if (action() == kOffline && g_virtual >= 0)
				play(kEntries[g_virtual].table, "Normal");
		}
		return false;
	}
	if (from != kFromSubCursor || !g_on || !cursor || count != kGameItems || action() != kOffline)
		return false;
	// starting a tournament match: the sub-menu's own cursor on Ghost Battle - its confirm (checked after this call in the
	// same frame) starts the battle type under the cursor (author's test 2026-11-23: it stood on Arcade - Arcade started)
	if (g_match_launching && g_match_launching())
	{
		*cursor = kGhostBattle, g_virtual = -1, g_in_sub = true;
		return false;
	}
	if (g_vsgo_launch) // VS Ghost Opponent, a side chosen: the cursor on VS Battle for the confirm check below
	{
		*cursor = kVsBattle, g_in_sub = true;
		return false;
	}
	if (!g_in_sub) // just entered: the game highlighted its remembered entry - Ghost Battle if it was one of ours
	{
		g_in_sub = true;
		if (g_virtual >= 0 && *cursor == kEntries[g_virtual].under)
			highlight(g_virtual);
		else
			g_virtual = -1;
	}
	if (g_highlight_tourney && !g_tourney_open)
	{
		g_highlight_tourney = false;
		g_virtual = 0, *cursor = kGhostBattle;
		highlight(0);
	}
	uint8_t vsel[kVisCount];
	for (int v = 0; v < kVisCount; ++v)
		vsel[v] = logical_of(v) < 0 ? 1 : sel ? sel[logical_of(v)] : 1;
	const int logical = *cursor;
	const int v = g_virtual >= 0 ? kEntries[g_virtual].vis : vis_of(logical);
	int nv = v;
	*ret = orig(padA, &nv, kVisCount, vsel, padB);
	if (nv == v)
		return true;
	const int was = g_virtual;
	if (const int e = entry_at(nv); e >= 0) // onto one of ours: the game's cursor stays on Ghost Battle
	{
		g_virtual = e;
		*cursor = kEntries[e].under;
		if (logical == kEntries[e].under)
			sfx_cursor(); // the game sees no change: no sound of its own
		// (otherwise the game highlights Ghost Battle right after this call, then writes the info line: info_ext then
		// puts our highlight back - the sub-menu input runs outside the main-menu update, so no after-update callback)
		highlight(e);
		logf("offline menu: %s highlighted", kEntries[e].label);
		return true;
	}
	g_virtual = -1;
	*cursor = logical_of(nv);
	if (was >= 0)
	{
		play(kEntries[was].table, "Normal");
		if (*cursor == logical) // back onto Ghost Battle: the game sees no change - redo its highlight, sound and info
		{
			play(*cursor, "Select");
			sfx_cursor();
			if (g_menu)
				fn<void(__fastcall *)(uintptr_t)>(0x4D27A0)(g_menu);
		}
	}
	return true;
}

constexpr uintptr_t kFromNoticeConfirm = 0x54460F; // return address of the item notice's confirm check
constexpr uintptr_t kFromStageConfirm = 0x52E3A5; // Stage Select's confirm check (in its loop 0x52D840)
bool confirm_ext(uintptr_t from, bool result, bool *out)
{
	if (from == kFromStageConfirm && g_stage_confirm && g_stage_confirm())
		return *out = true, true; // VS Team Battle: no Stage Select - its random stage, confirmed for the player
	if (from == kFromMainConfirm && g_force_main_confirm.exchange(false))
		return *out = true, true; // a tournament match: into the Offline sub-menu
	// the tournament screen owns the input - except the game's item notice window (its confirm check 0x2C3ED0 from
	// exe+0x54460A in its input loop 0x5445C0; author's test 2026-11-23: the Ghost Tournament's money-bag notice could not
	// be closed while this swallowed every confirm)
	if (g_tourney_open && result && from != kFromNoticeConfirm)
		return *out = false, true;
	// a Ghost Tournament match: the sub-menu's confirm check is answered "confirmed" - Ghost Battle starts (the game's
	// cursor stays on it under our entries)
	if (from == kFromSubConfirm && g_match_pending && action() == kOffline && t7::read_global(kSubCursor) == kGhostBattle && g_match_pending())
	{
		modes::request(modes::kTournament);
		logf("offline menu: Ghost Tournament match - Ghost Battle starts in tournament mode");
		*out = true;
		return true;
	}
	// VS Ghost Opponent with a side chosen: the check is answered "confirmed" - VS Battle starts (the game's cursor stays
	// on it under our entry)
	if (from == kFromSubConfirm && g_vsgo_launch && action() == kOffline && t7::read_global(kSubCursor) == kVsBattle)
	{
		g_vsgo_launch = false;
		modes::request(modes::kGhostBattle); // no mode of ours on the Ghost Battle side
		if (g_on_team_vs)
			g_on_team_vs(false);
		play(kEntries[kVsGhost].table, "Decide");
		if (g_menu && g_have_paths) // the game's own "Decide" on VS Battle plays on our slot (as below)
			*reinterpret_cast<volatile uint64_t *>(g_menu + 0x2F0 + kVsBattle * 8) = g_orig_paths[kEntries[kVsGhost].vis];
		logf("offline menu: VS Ghost Opponent - VS Battle starts");
		*out = true;
		return true;
	}
	if (from == kFromSubConfirm && result && action() == kOffline && g_vsgo_off)
		g_vsgo_off(); // any Offline entry confirmed: a VS Ghost Opponent run / start that was left over is dropped
	if (from == kFromSubConfirm && result && g_virtual < 0 && action() == kOffline)
	{
		modes::request(modes::kGhostBattle); // any Offline entry: a run that is not one of ours
		if (g_on_team_vs)
			g_on_team_vs(false);
	}
	// only a confirm IN the Offline sub-menu is ours (author's test 2026-11-23: g_virtual remembers the Offline position, so
	// Options > Game Options opened the Ghost Tournament - and could have started Survival)
	if (from != kFromSubConfirm || !result || g_virtual < 0 || !g_on || !g_in_sub || action() != kOffline)
		return false;
	const Entry &e = kEntries[g_virtual];
	if (g_virtual == 0) // Ghost Tournament: opens over the main menu (mode_tournament.hpp)
	{
		const bool ok = g_on_tournament && g_on_tournament();
		if (ok)
			play(e.table, "Decide"), fn<void(__fastcall *)(uintptr_t, int)>(kSfx)(fn<uintptr_t(__fastcall *)()>(kSoundMgr)(), 0x110);
		logf("offline menu: Ghost Tournament confirmed%s", ok ? "" : " - not available");
		*out = false; // the game's own confirm does not run
		return true;
	}
	if (g_virtual == kVsGhost) // VS Ghost Opponent: "Select Side" opens over the main menu (vs_ghost.hpp); VS Battle after it
	{
		const bool ok = g_on_vs_ghost && g_on_vs_ghost();
		if (ok)
			fn<void(__fastcall *)(uintptr_t, int)>(kSfx)(fn<uintptr_t(__fastcall *)()>(kSoundMgr)(), 0x110);
		logf("offline menu: VS Ghost Opponent confirmed%s", ok ? " - Select Side" : " - not available");
		*out = false; // the game's own confirm does not run yet
		return true;
	}
	if (g_virtual == kGhostVsGhost) // Ghost VS Ghost: VS Battle starts at once (the game's cursor is on it), armed as ours
	{
		if (!(g_on_gvg && g_on_gvg()))
		{
			logf("offline menu: Ghost VS Ghost confirmed - not available");
			*out = false;
			return true;
		}
		modes::request(modes::kGhostBattle);
		if (g_on_team_vs)
			g_on_team_vs(false);
		play(e.table, "Decide");
		if (g_menu && g_have_paths)
			*reinterpret_cast<volatile uint64_t *>(g_menu + 0x2F0 + e.under * 8) = g_orig_paths[e.vis];
		logf("offline menu: Ghost VS Ghost confirmed - VS Battle starts");
		*out = true;
		return true;
	}
	const bool team = g_virtual == kTeamGhost;
	if (g_virtual == kTeamVs) // VS Team Battle: VS Battle starts; its Character Select is the team select (team_select.hpp)
	{
		modes::request(modes::kGhostBattle); // no mode of ours on the Ghost Battle side
		if (g_on_team_vs)
			g_on_team_vs(true);
	}
	else
		modes::request(team ? modes::kTeam : modes::kSurvival); // Team Battle VS Ghost: Ghost Battle's select becomes the team select (team_select.hpp)
	play(e.table, "Decide");
	// the game now plays its own "Decide" on its cursor item (Ghost Battle): point that table entry at our slot until
	// the panel is rebuilt, so Ghost Battle does not flash up (author's test 2026-11-22)
	if (g_menu && g_have_paths)
		*reinterpret_cast<volatile uint64_t *>(g_menu + 0x2F0 + e.under * 8) = g_orig_paths[e.vis];
	logf("offline menu: %s confirmed - %s", e.label, g_virtual == kTeamVs ? "VS Battle starts with the team select" :
		team ? "Ghost Battle starts in Team Battle mode" : "Ghost Battle starts in Survival mode");
	*out = true; // the game's own confirm (Ghost Battle) runs: the cursor is on 1
	return true;
}

bool info_ext(uintptr_t menu)
{
	if (g_virtual < 0 || !g_in_sub || menu != g_menu || action() != kOffline)
		return false;
	highlight(g_virtual); // the game's highlight of Ghost Battle came just before
	return true;
}

void after_update_ext(uintptr_t)
{
	menu_tick();
}

void install()
{
	static const uint8_t pro[] = { 0x48, 0x89, 0x5C, 0x24, 0x20, 0x55, 0x56, 0x57, 0x41, 0x55, 0x41, 0x56 };
	void *t = reinterpret_cast<void *>(t7::exe_base() + kSubBuild);
	if (!jbx::g_active)
	{
		logf("offline menu: OFF (the menu extensions live in the built-in Jukebox Infinity, which is off)");
		return;
	}
	const bool ok = coex::cmp(t, pro, sizeof pro) == 0 && MH_CreateHook(t, (void *)&build_hook, (void **)&g_build_orig) == MH_OK &&
		MH_EnableHook(t) == MH_OK;
	if (ok)
		jb::embed_set_menu_ext((void *)&cursor_ext, (void *)&confirm_ext, (void *)&info_ext, (void *)&after_update_ext);
	logf("offline menu: %s", ok ? "Ghost Tournament + Team Battle VS Ghost + Survival + VS Team Battle + VS Ghost Opponent + Ghost VS Ghost entries on" : "OFF (sub-menu build prologue differs)");
}

} // namespace offmenu
