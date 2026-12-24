// v2.0 W3 step 3d (2026-11-29): VS Team Battle - the two-player fight chain on VS Battle's own flow. Included by
// main.cpp after team_select.hpp (uses gb::, gbm::, modes::g_team, the carry globals of main.cpp).
//
// How VS does it (recon 2026-11-29, the project log "W3 step 3d"): the battle flow 0x3F4870(flow, ctx) runs a fight and then
// its result handler 0x3FA310(flow, ctx), which waits for the window's answer (0x30F6F0, returns to exe+0x3FA42C):
// 0 Rematch, 1 Simple Select, 2 Stage Select, 3 Character Select, else Main Menu. Simple Select ends in the Rematch path
// with flow +0xAC = 1: the game then copies player infos 1 / 2 into the fight - but it reloads no stage, and the fighter's
// look comes from the info's costume data (author's test 2026-11-29: Lee drawn as Kazumi, the stage never changed). So
// Next Battle = the window's own "Stage Select" answer (2, scene 5) under the black curtain, whose random stage is
// confirmed for the players (team_select.hpp) - the next pair goes in at that confirm, before the fight is set up,
// exactly as the first fight (on_stage_confirmed). The window (the same native list window as Treasure's) is built with our
// rows through gbmenu's extension (g_ext_rows: its SetButtonType count; labels $button_big_text<n>): Next Battle /
// Return to Main Menu, or - a team out - the result line and Return to Main Menu. The loser drives it, as vanilla VS.
// Rules (author 2026-11-25): one round, the loser's fighter out (both on a draw), the winner stays with health + 10%,
// a random stage every fight, nothing saved.
#pragma once

namespace teamvs {

constexpr uintptr_t kFlow = 0x3F4870, kResult = 0x3FA310, kAnswer = 0x30F6F0, kRetAnswer = 0x3FA42C;
constexpr int kAnsRematch = 0, kAnsStageSelect = 2, kAnsMainMenu = 4;
// Next Battle's route: the game's rematch with new characters (fast, in place) or the hidden Stage Select (a full load;
// author 2026-11-29: right but "REALLY long" - kept as the fallback)
bool g_fast_next = true; // (2026-11-29: the scene loop's next battle, as Ghost Battle - see next_battle_fast)
// (was false: // author's tests 2026-11-29: in place, parts of the old fighter / arena stayed (model, moves, voice,
                           // geometry - three tries); the Stage Select route loads everything right. To be revisited.

std::atomic<bool> g_run{ false }; // a VS Team Battle run (game thread)
bool g_quiet_load = false;        // the next battle loads with Ghost Battle's loading screen, not the VS screen
uintptr_t g_flow = 0;             // the battle flow object (its result handler's rcx)
int g_next_stage = -1, g_last_stage = -1;
// the result window being taken over: its rows and the result line
bool g_window_want = false; // the result handler started: the next window build is ours
uintptr_t g_window = 0;     // that window (dialog)
std::vector<std::string> g_rows, g_descs;
std::string g_message;
ULONGLONG g_built_at = 0; // our window was built (labels re-applied for a moment)

bool live() { return g_run && t7::read_global(t7::kBattleType) == t7::kBattleVs; }

// the side's player info (VS: ids 1 / 2; matched by the info's own side field)
uintptr_t info_of(int side)
{
	for (int id = 0; id < 4; ++id)
		if (const uintptr_t i = gb::player_info(id))
		{
			int32_t s = -1;
			if (t7::rd(i + gb::kInfoSide, s) && s == side)
				return i;
		}
	return 0;
}

// a side's fighter in its picked costume, into the fight settings and the player info (the rematch path copies the info)
void dress(uintptr_t cfg, int side, int ch, int slot, int own)
{
	const uintptr_t info = info_of(side);
	if (cfg)
		gb::fn<void(__fastcall *)(uintptr_t, int, int)>(gb::kFnCfgSetChar)(cfg, side, ch);
	if (info)
		gb::fn<void(__fastcall *)(uintptr_t, int)>(gb::kFnInfoSetChar)(info, ch);
	if (cfg && info)
	{
		if (!(own > 0 && gb::wear_own_costume(cfg, side, info, ch, own)))
			gb::set_costume(cfg, side, info, own > 0 ? 0 : slot);
	}
	// the select's own preview writes the custom costume's id into the info (exe+0x485A64): -1 = none
	if (info)
		*reinterpret_cast<volatile int32_t *>(info + 0xC298) = own > 0 ? own : -1;
}
// the player info dressed the way Character Select's own preview does it (exe+0x4859A1 .. 0x485AD9): costume slot
// (0x3CD690), the custom costume's id (+0xC298), then the character (0x3CD6A0) - which rebuilds the info's costume data
// the rematch copies into the fight (exe+0x3FA78F); author's test 2026-11-29: without it the new fighter kept the
// previous one's look
void dress_info(int side, int ch, int slot, int own)
{
	const uintptr_t info = info_of(side);
	if (!info)
		return;
	const uintptr_t b = t7::exe_base();
	reinterpret_cast<void(__fastcall *)(uintptr_t, int)>(b + 0x3CD690)(info, own > 0 ? 6 : slot);
	// (the info's custom costume number counts from 1 - author's test 2026-11-29: custom 5 came out as custom 4, custom 1
	// as Default with the 0-based id)
	*reinterpret_cast<volatile int32_t *>(info + 0xC298) = own > 0 ? own : -1;
	const bool refresh = reinterpret_cast<bool(__fastcall *)(uintptr_t)>(b + 0x3CD640)(info);
	reinterpret_cast<void(__fastcall *)(uintptr_t, int)>(b + 0x3CD6A0)(info, ch);
	if (refresh)
		if (const uintptr_t r = reinterpret_cast<uintptr_t(__fastcall *)(uintptr_t)>(b + 0x3CFCF0)(info + 0x70))
		{
			uint8_t f = 0;
			if (t7::rd(r + 0x288, f) && f)
				reinterpret_cast<void(__fastcall *)(uintptr_t)>(b + 0x3D5A20)(info + 0x70);
		}
	// a customised costume: its outfit straight into the info's costume data (0x3CFCF0(info + 0x70) + 0xD8 - what the fight
	// copies into its costume block with 0x292E30, exe+0x3FA772). Author's test 2026-11-29: otherwise the game's "last
	// picked" custom costume of that character came (Leo custom 4 for custom 5) or Default (Katarina custom 2)
	if (own > 0)
	{
		uint8_t o[0x1AC] = {};
		const uintptr_t r = reinterpret_cast<uintptr_t(__fastcall *)(uintptr_t)>(b + 0x3CFCF0)(info + 0x70);
		if (r && gb::custom_slot_outfit(ch, own, o))
			std::memcpy(reinterpret_cast<void *>(r + 0xD8), o, sizeof o), logf("teamvs: P%d char %d - custom costume %d into the player info", side + 1, ch, own);
		else
			logf("teamvs: P%d char %d - custom costume %d NOT found", side + 1, ch, own);
	}
}

// both current fighters (+ the stage when one is chosen) for the coming fight
void apply_pair(const char *why)
{
	modes::Team &t = modes::g_team;
	const uintptr_t cfg = gb::battle_cfg();
	for (int side = 0; side < 2; ++side) // VS: team k = side k
	{
		const size_t i = size_t(t.at[side]);
		if (i >= t.ch[side].size())
			continue;
		const int c = t.ch[side][i], slot = i < t.cos[side].size() ? t.cos[side][i] : 0, own = i < t.own[side].size() ? t.own[side][i] : 0;
		dress(cfg, side, c, slot, own);
		// ...and the player info the select's own way (author's test 2026-11-29: custom costumes came out random / default -
		// VS's fight setup takes the costume from the info)
		dress_info(side, c, slot, own);
	}
	if (cfg)
		gb::fn<void(__fastcall *)(uintptr_t, int)>(gb::kFnCfgSetRounds)(cfg, 1); // one round per fight
	if (g_next_stage >= 0)
	{
		// W4 4.7: g_next_stage may be a Custom Slot id - csf::fight_stage gives the id for the game (and routes a row-4 slot)
		int id = csf::fight_stage(g_next_stage, "Team Battle");
		if (id < 0)
			g_last_stage = g_next_stage = gb::kStages[gb::g_rng() % std::size(gb::kStages)], id = csf::fight_stage(g_next_stage, "Team Battle");
		if (cfg)
			gb::fn<void(__fastcall *)(uintptr_t, int)>(gb::kFnCfgSetStage)(cfg, id);
		for (int side = 0; side < 2; ++side)
			if (const uintptr_t info = info_of(side))
				gb::fn<void(__fastcall *)(uintptr_t, int)>(gb::kFnInfoSetStage)(info, id);
	}
	// the round dots (team_hud.hpp): P1 = team 0, P2 = team 1; each side has knocked out the other team's fallen
	t.team_of[0] = 0, t.team_of[1] = 1, t.elims[0] = t.at[1], t.elims[1] = t.at[0];
	logf("teamvs: %s - fight %d: P1 #%d (char %d) vs P2 #%d (char %d), stage %d", why, t.fights + 1, t.at[0] + 1, t.current(0), t.at[1] + 1,
		t.current(1), g_next_stage);
}

// ---- the battle flow: each fight starts here (the first one: #1 vs #1, as the select's last picks are on the cfg)
using FlowFn = void(__fastcall *)(uintptr_t, uintptr_t);
FlowFn g_flow_orig = nullptr;
// (the fight is already set up and loading when the flow starts - author's test 2026-11-29: the pair set here gave Leo's /
// Asuka's models Jin's / Lee's data; the first pair goes in at Stage Select's confirm instead, first_fight()). Here:
// one round per fight, and the flow object.
void log_stage(const char *when)
{
	const uintptr_t cfg = gb::battle_cfg();
	int32_t cs = -1, i0 = -1, i1 = -1, c0 = -1, c1 = -1;
	if (cfg)
		t7::rd(cfg + gb::kCfgStage, cs), t7::rd(cfg + gb::kCfgChar, c0), t7::rd(cfg + gb::kCfgChar + 0x460, c1);
	if (const uintptr_t a = info_of(0))
		t7::rd(a + 0x18, i0);
	if (const uintptr_t b = info_of(1))
		t7::rd(b + 0x18, i1);
	int32_t f[6] = {};
	if (g_flow)
		t7::safe_copy(f, g_flow + 0x8, sizeof f);
	logf("teamvs: %s - cfg stage %d, chars %d / %d, info stages %d / %d, live stage %d | flow +8: %d %d %d %d %d %d", when, cs, c0, c1, i0, i1,
		t7::read_global(t7::kStageId), f[0], f[1], f[2], f[3], f[4], f[5]);
}
void __fastcall flow_hook(uintptr_t flow, uintptr_t ctx)
{
	csf::fight_flow(flow); // W4: which stage is loaded now (every mode)
	if (live())
	{
		g_flow = flow;
		if (const uintptr_t cfg = gb::battle_cfg())
			gb::fn<void(__fastcall *)(uintptr_t, int)>(gb::kFnCfgSetRounds)(cfg, 1); // one round per fight
		log_stage("the battle flow starts");
	}
	g_flow_orig(flow, ctx);
}
// Stage Select's random stage was just confirmed (team_select.hpp): nothing of the fight is loaded yet - the current pair
// (the first fight: #1 vs #1; after Next Battle: the winner and the loser's next)
void on_stage_confirmed()
{
	if (!g_run)
		return;
	g_next_stage = -1; // Stage Select's own random stage
	apply_pair(modes::g_team.fights == 0 ? "first fight (at Stage Select's confirm)" : "next fight (at Stage Select's confirm)");
}

// ---- the fight is over: count it (the result handler starts)
void tally()
{
	modes::Team &t = modes::g_team;
	const int w0 = t7::read_global(0x34CD4E0 + 0x20), w1 = t7::read_global(0x34CD4E0 + 0x110); // rounds won P1 / P2
	const int pm[2] = { g_fight_permille[0].load(), g_fight_permille[1].load() };
	if (w0 >= w1)
		++t.at[1]; // P2's fighter is out
	if (w1 >= w0)
		++t.at[0]; // P1's fighter is out
	++t.fights;
	g_carry_permille = -1;
	if (w0 != w1 && !t.over())
	{
		const int w = w0 > w1 ? 0 : 1; // the winner stays: their health carries over
		g_carry_side = w, g_carry_permille = pm[w] >= 0 ? pm[w] : 1000;
	}
	const int left0 = int(t.ch[0].size()) - std::min(t.at[0], int(t.ch[0].size())), left1 = int(t.ch[1].size()) - std::min(t.at[1], int(t.ch[1].size()));
	logf("teamvs: fight %d %s (%d-%d, health P1 %d / P2 %d permille) - left: P1 %d, P2 %d%s", t.fights,
		w0 > w1 ? "P1 won" : w1 > w0 ? "P2 won" : "draw", w0, w1, pm[0], pm[1], left0, left1,
		g_carry_permille >= 0 ? (g_carry_side == 0 ? " - P1's fighter stays" : " - P2's fighter stays") : "");
	g_rows.clear(), g_descs.clear(), g_message.clear();
	if (t.over())
	{
		const bool out0 = t.at[0] >= int(t.ch[0].size()), out1 = t.at[1] >= int(t.ch[1].size());
		g_message = out0 && out1 ? "Draw" : out1 ? "Player 1 wins!" : "Player 2 wins!";
		logf("teamvs: run over - %s", g_message.c_str());
	}
	else
		g_rows.push_back("Next Battle"), g_descs.push_back("Fight the next battle. The winner's health carries over, plus 10%.");
	g_rows.push_back("Return to Main Menu");
	g_descs.push_back(t.over() ? "Return to the Main Menu." : "End the VS Team Battle and return to the Main Menu.");
}

using ResultFn = void(__fastcall *)(uintptr_t, uintptr_t);
ResultFn g_result_orig = nullptr;
// v2.0 task 2 VS Ghost Opponent (vs_ghost.hpp), not a VS Team Battle run: the result handler starts / the window's answer
void (*g_other_result)(uintptr_t flow) = nullptr;
int (*g_other_answer)(int answer) = nullptr;
void __fastcall result_hook(uintptr_t flow, uintptr_t ctx)
{
	if (live())
	{
		g_flow = flow;
		log_stage("fight over");
		tally();
		g_window_want = true, g_window = 0;
	}
	else if (g_other_result)
		g_other_result(flow);
	g_result_orig(flow, ctx);
}

// ---- the window: our rows (gbmenu's extension)
uintptr_t wrapper(uintptr_t dlg) { uintptr_t w = 0; return dlg && t7::rd(dlg + 0x88, w) ? w : 0; }
int ext_rows(uintptr_t dlg)
{
	if (!g_window_want || !live())
		return 0;
	g_window_want = false, g_window = dlg; // the first window build after the fight: the result window
	return int(g_rows.size());
}
// the window's labels: VS writes them on the buttons themselves (Button_L<n>.DT_Button_L_mc.SetHtmlText, author's test
// 2026-11-29: our text variables changed nothing, 5 buttons stood in a 2-row box); the unused buttons "Off"
void labels(uintptr_t w)
{
	for (int r = 0; r < 5; ++r)
	{
		if (r >= int(g_rows.size()))
		{
			gbm::play_at(w, gbm::big_path(r), "Off");
			continue;
		}
		gbm::GVal a[2];
		a[0].type = 6, a[0].data = uint64_t(uintptr_t(g_rows[size_t(r)].c_str()));
		a[1].type = 5;
		const std::string path = gbm::big_path(r) + ".DT_Button_L_mc.SetHtmlText";
		gb::fn<uintptr_t(__fastcall *)(uintptr_t, const char *, gbm::GVal *, int)>(gbm::kInvoke)(w, path.c_str(), a, 2);
	}
}
void ext_built(uintptr_t dlg)
{
	const uintptr_t w = wrapper(dlg);
	if (dlg != g_window || !w)
		return;
	g_built_at = GetTickCount64();
	labels(w);
	if (!g_message.empty())
	{
		gbm::GVal m[2];
		m[0].type = 6, m[0].data = uint64_t(uintptr_t(g_message.c_str()));
		m[1].type = 5;
		gb::fn<uintptr_t(__fastcall *)(uintptr_t, const char *, gbm::GVal *, int)>(gbm::kInvoke)(
			w, "_root.WindowArea_mc.Window_mc.WindowContents_mc.DT_Message_mc.SetHtmlText", m, 2);
	}
	gbm::set_info(w, g_descs.empty() ? std::string() : g_descs[0]);
	logf("teamvs: result window - %zu rows%s%s", g_rows.size(), g_message.empty() ? "" : ", ", g_message.c_str());
}
void ext_tick(uintptr_t dlg)
{
	// the game writes its own button texts right after the build (author's test 2026-11-29: "Rematch" / "Simple
	// Select" until the cursor moved): ours again for the window's first second
	if (dlg && dlg == g_window && live() && GetTickCount64() - g_built_at < 1000)
		if (const uintptr_t w = wrapper(dlg))
			labels(w);
}
void ext_cursor(uintptr_t dlg, int idx)
{
	if (!dlg || dlg != g_window || !live() || g_rows.empty())
		return;
	const int last = int(g_rows.size()) - 1;
	if (idx < 0 || idx > last)
	{
		// the window still counts the game's 5 entries: the cursor stays on our rows (the last one)
		*reinterpret_cast<volatile int32_t *>(dlg + 0xB4) = last, *reinterpret_cast<volatile int32_t *>(dlg + 0xE4) = last;
		gbm::g_cursor_orig(dlg, last);
		idx = last;
	}
	if (const uintptr_t w = wrapper(dlg))
		labels(w), gbm::set_info(w, g_descs[size_t(idx)]);
}

// ---- the answer: Next Battle = the game's rematch with new characters; Return to Main Menu = its own
// The fast Next Battle (recon round 2, 2026-11-29): Ghost Battle's next opponent is no in-place rematch - its result state
// (0x3FB1E0) hands flow +0x9A to its menu (0x53D230), the flow loop leaves when +0x97 / +0x9A is set (exe+0x3F49A0 /
// 0x3F4B64), and the scene loop (0x3F8358 -> 0x3FC610 -> 0x3F7C00) sets the next battle up and loads it in the same
// scene (0x3FBAC0, setup 0x3FBB90): ~8.6 s from the choice vs ~12.7 s through the hidden Stage Select. So: the pair, their
// costumes and a random stage into the settings + infos (as for fight 1, which loads right), flow +0x9A, answer 0.
bool next_battle_fast()
{
	if (!g_flow)
		return false;
	const int s = gb::random_stage(g_last_stage, -1); // W4 4.7: the game's stages + the Custom Slots
	g_last_stage = g_next_stage = s;
	apply_pair("Next Battle (the scene loop's next battle)"); // fight settings + infos (dress_info) + stage + dots
	*reinterpret_cast<volatile uint8_t *>(g_flow + 0x9A) = 1;
	// no "VS" interlude screen (author 2026-11-29: Ghost Battle has none). The battle loading 0x3F0E60 picks its screen:
	// loader +0x7B set -> 0x3DCE50 (Ghost Battle's), else 0x3EF380 = SW_UI_Makuai (the VS screen). The loader object
	// (ctor 0x3EF920) keeps itself in exe+0x34D5B88; Treasure's mode code sets +0x7B (0x3E2BD8 / 0x3E5F74). (+0x9F on the
	// flow - test 2026-11-29 - changed nothing.)
	g_quiet_load = true; // the loading 0x3F0E60 sets +0x7B on its own object (load_hook)
	log_stage("Next Battle (fast) set");
	return true;
}
void next_battle()
{
	// the window's "Stage Select": its random stage confirmed for the players under the black, muted (as the first fight)
	teamsel::g_skip_stage = true;
	const ULONGLONG now = GetTickCount64();
	tourney::g_curtain_up = now, tourney::g_curtain_down = now + 8000;
	logf("teamvs: Next Battle - via Stage Select's random stage (hidden)");
	if (g_carry_permille >= 0)
		g_carry_armed = true, logf("teamvs: next fight armed - P%d health %d.%d%% + 10%%", g_carry_side.load() + 1, g_carry_permille / 10,
			g_carry_permille % 10);
}
using AnswerFn = int(__fastcall *)(uintptr_t, uintptr_t, uintptr_t);
AnswerFn g_answer_orig = nullptr;
int __fastcall answer_hook(uintptr_t w, uintptr_t ctx, uintptr_t flag)
{
	int r = g_answer_orig(w, ctx, flag);
	if (uintptr_t(_ReturnAddress()) - t7::exe_base() != kRetAnswer)
		return r;
	if (!live())
		return g_other_answer ? g_other_answer(r) : r;
	if (!g_window)
		return r;
	const bool next = r == 0 && !modes::g_team.over(); // (any other answer = our last row, Return to Main Menu)
	g_window = 0;
	if (next && g_fast_next && next_battle_fast())
	{
		r = kAnsRematch;
		if (g_carry_permille >= 0)
			g_carry_armed = true, logf("teamvs: next fight armed - P%d health %d.%d%% + 10%%", g_carry_side.load() + 1, g_carry_permille / 10,
				g_carry_permille % 10);
	}
	else if (next)
		next_battle(), r = kAnsStageSelect;
	else
	{
		r = kAnsMainMenu;
		g_run = false, modes::g_vs_team = false;
		logf("teamvs: Return to Main Menu - the run ends");
	}
	return r;
}

// ---- the run: started by the team select (team_select.hpp, the teams complete on VS Battle)
void begin()
{
	modes::Team &t = modes::g_team;
	t.at[0] = t.at[1] = 0, t.fights = 0, t.elims[0] = t.elims[1] = 0;
	g_run = true, modes::g_vs_team = true;
	g_next_stage = -1, g_last_stage = -1, g_flow = 0, g_window_want = false, g_window = 0;
	g_carry_permille = -1, g_carry_armed = false;
	logf("teamvs: VS Team Battle run starts - P1 %zu vs P2 %zu", t.ch[0].size(), t.ch[1].size());
}
void end_if_running(const char *why)
{
	if (g_run.exchange(false))
		modes::g_vs_team = false, logf("teamvs: run ended (%s)", why);
}

// the battle loading 0x3F0E60(obj, ctx): [obj+0x7B] and player info 0 -> 0x3DCE50 (Ghost Battle's screen), else the VS
// screen (0x3EF380). Logged every time; +0x7B set for our next battle.
using LoadFn = void(__fastcall *)(uintptr_t, uintptr_t);
LoadFn g_load_orig = nullptr;
void __fastcall load_hook(uintptr_t obj, uintptr_t ctx)
{
	uintptr_t glob = 0;
	uint8_t f = 0;
	t7::rd(t7::exe_base() + 0x34D5B88, glob), t7::rd(obj + 0x7B, f);
	const uintptr_t i0 = gb::player_info(0);
	const bool force = g_quiet_load && live();
	logf("teamvs: battle loading - obj %p (global loader %p), +7B %d, player info 0 %p, battle type %d%s", (void *)obj, (void *)glob, f,
		(void *)i0, t7::read_global(t7::kBattleType), force ? " - no interlude screen (ours)" : "");
	const uintptr_t cfg = force ? gb::battle_cfg() : 0;
	int32_t mode = -1;
	if (force && cfg && t7::rd(cfg, mode) && mode == 6)
	{
		// our next battle: no interlude screen at all - the routine sees game mode 5 for its check (exe+0x3F0EF6 ->
		// 0x3F0F29 -> 0x3F1CC9) and skips the screen as the game does for modes 5 / 8, after its own setup calls; mode 6
		// back at once (that path returns without waiting). (Its +0x7B screen with P1's info = the boss intermission -
		// author's test 2026-11-29: Heihachi's boss loading screen.)
		g_quiet_load = false;
		*reinterpret_cast<volatile int32_t *>(cfg) = 5;
		g_load_orig(obj, ctx);
		*reinterpret_cast<volatile int32_t *>(cfg) = mode;
		logf("teamvs: battle loading - done without the interlude screen");
		return;
	}
	g_load_orig(obj, ctx);
}
void install()
{
	struct H { uintptr_t rva; std::vector<uint8_t> pro; void *hook; void **orig; };
	const H hs[] = {
		{ kFlow, { 0x40, 0x53, 0x57, 0x48, 0x83, 0xEC, 0x28 }, (void *)&flow_hook, (void **)&g_flow_orig },
		{ kResult, { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x55, 0x56, 0x57 }, (void *)&result_hook, (void **)&g_result_orig },
		{ kAnswer, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57 }, (void *)&answer_hook, (void **)&g_answer_orig },
		{ 0x3F0E60, { 0x41, 0x54, 0x41, 0x55, 0x48, 0x81, 0xEC, 0xC8, 0x00, 0x00, 0x00 }, (void *)&load_hook, (void **)&g_load_orig },
	};
	bool ok = true;
	for (const H &h : hs)
		ok = ok && !coex::cmp(reinterpret_cast<void *>(t7::exe_base() + h.rva), h.pro.data(), h.pro.size());
	for (const H &h : hs)
		ok = ok && MH_CreateHook(reinterpret_cast<void *>(t7::exe_base() + h.rva), h.hook, h.orig) == MH_OK;
	for (const H &h : hs)
		ok = ok && MH_EnableHook(reinterpret_cast<void *>(t7::exe_base() + h.rva)) == MH_OK;
	if (ok)
		gbm::g_ext_rows = &ext_rows, gbm::g_ext_built = &ext_built, gbm::g_ext_cursor = &ext_cursor, gbm::g_ext_tick = &ext_tick;
	logf("teamvs: VS Team Battle %s", ok ? "ready" : "OFF (unexpected code)");
}

} // namespace teamvs
