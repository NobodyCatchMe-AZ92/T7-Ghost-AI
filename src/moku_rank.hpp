// v2.0 W7 Mokujin (2026-12-22, the author): Mokujin is RANKLESS - he cannot rank up or down, no rank shows for him (Character Select,
// the VS screen, the lifebar, the result screen's rank gauge, the intro's PROMOTION / DEMOTION MATCH banner), and his matches do not
// count for Jin (whose fighter and record he uses: character 6) - neither the rank nor the match statistics (author: both may stop).
// Character Select also hides his win counter (DT_WINS, author 2026-12-22).
// Facts (the research notes 15.25, static):
//  - The match end 0x3D4950(ctx, winner, loser, draw) (0x3D4B4E): 0x3D46F0 updates the WINNER if it is the player (kind 1, 0x3D0E00):
//    0x3D3620(ctx, rec, other) = its play / win counters of the mode, 0x3D1ED0(ctx, rec, other) = its rank; then 0x3D4610 the LOSER if it
//    is the player: 0x3D34A0(ctx, other, rec) counters, 0x3D1BC0(ctx, other, rec) rank (rec + 0xC034 = the character). All four are
//    skipped for the record of a side that plays Mokujin (rec = 0x3D66E0(0x3D65E0(), side)). The same calls on a stack COPY of a record
//    (0x3D3FD0's promotion preview: 0x3D414B / 0x3D436F) touch no save data and are left alone. (Test 2, 2026-12-22: only the loser pair
//    was hooked at first - 4 Mokujin wins still promoted Jin; the dev probe showed the match end's records.)
//  - 0x545310(side) = that side's promotion / demotion state (record + 0xC09C: 1 promotion, 2 demotion, else 0); the intro banner
//    (SW_UI_AppearStage, object global 0x34D5CE8: 0x2DAC10 writes its mode +0x10 from it, exec 0x44AF00 invokes _root.ShowPromotionPanel /
//    ShowDemotionPanel) and the online lifebar ask it -> 0 for a Mokujin side.
//  - Ranks on screen are the clips RNK_M_L / R_mc: lifebar (hud_hide.hpp, by screen side), Character Select
//    CharacterSelect_mc.PlayerInfo_L / R_mc.RNK_M_*, the VS screen Makuai_mc.PlayerInfo_L / R_mc.RNK_M_* (menu traces); the result
//    screen's _root.RankGauge_mc (norewards_ui.hpp).
#pragma once
namespace moku::rank {
constexpr uintptr_t kStats = 0x3D34A0, kRank = 0x3D1BC0, kWinStats = 0x3D3620, kWinRank = 0x3D1ED0, kPromo = 0x545310, kInfo = 0x3D65E0, kRec = 0x3D66E0;
using UpdFn = void(__fastcall *)(uintptr_t ctx, uintptr_t other, uintptr_t rec);
using PromoFn = int(__fastcall *)(int side);
UpdFn g_stats_orig = nullptr, g_rank_orig = nullptr, g_wstats_orig = nullptr, g_wrank_orig = nullptr; // the winner's two: (ctx, rec, other)
PromoFn g_promo_orig = nullptr;
// the lifebar's PROMOTION / DEMOTION CHANCE notice (author's test 2026-12-24: still shown with Unranked battles): 0x4C2B00(hud, side, promotion) - text
// dan_up_btl / dan_dwn_btl into $Rank_L / R, RNK_M_*_mc.HUD_STATUS_NOTICE_Anim_*_mc visible, gotoAndPlay "Up" / "Down". Its one caller (the HUD's set-up,
// 0x4C3C83) reads the state from 0x545310 only online; offline straight from the record (+0xC09C) - so the promotion state hook did not reach it.
constexpr uintptr_t kNotice = 0x4C2B00;
using NoticeFn = void(__fastcall *)(uintptr_t hud, int side, bool promotion);
NoticeFn g_notice_orig = nullptr;

bool side_moku(int side) { return !sel::online_now() && sel::is_moku(side & 1); }
// F1 > Ghost Battle Mode Settings > Unranked battles (2026-12-24, author: "Disables the ranking system in Ghost Battle mode matches"; answers: Ghost
// Battle, Survival, Ghost Tournament and Team Battle - all on Treasure Battle's flow; the statistics still count; the result screen's rank gauge
// hidden): the same rank hooks as Mokujin's (both players' real records) and the promotion state answered 'none'. The record's own promotion state
// stays as it is - it comes back with the checkbox off. Offline only (Treasure Battle is).
bool unranked()
{
	const ghost::Brain *b = g_brain;
	return b && b->cfg.ghost_battle && b->cfg.gb_unranked && t7::read_global(t7::kBattleType) == t7::kBattleTreasure && !sel::online_now();
}
uintptr_t record_of(int side)
{
	const uintptr_t b = t7::exe_base();
	const uintptr_t info = reinterpret_cast<uintptr_t(__fastcall *)()>(b + kInfo)();
	return info ? reinterpret_cast<uintptr_t(__fastcall *)(uintptr_t, int)>(b + kRec)(info, side) : 0;
}
int side_of(uintptr_t rec)
{
	for (int s = 0; s < 2; ++s)
		if (rec && record_of(s) == rec)
			return s;
	return -1;
}
void __fastcall stats_hook(uintptr_t ctx, uintptr_t other, uintptr_t rec)
{
	if (const int s = side_of(rec); s >= 0 && side_moku(s))
		return logf("moku rank: P%d played Mokujin - the match does not count in Jin's statistics", s + 1);
	g_stats_orig(ctx, other, rec);
}
void __fastcall rank_hook(uintptr_t ctx, uintptr_t other, uintptr_t rec)
{
	if (const int s = side_of(rec); s >= 0 && side_moku(s))
		return logf("moku rank: P%d played Mokujin - no rank change (Jin's rank stays)", s + 1);
	if (const int s = side_of(rec); s >= 0 && unranked())
		return logf("unranked: P%d lost - no rank change (Unranked battles)", s + 1);
	g_rank_orig(ctx, other, rec);
}
void __fastcall wstats_hook(uintptr_t ctx, uintptr_t rec, uintptr_t other)
{
	if (const int s = side_of(rec); s >= 0 && side_moku(s))
		return logf("moku rank: P%d won as Mokujin - the match does not count in Jin's statistics", s + 1);
	g_wstats_orig(ctx, rec, other);
}
void __fastcall wrank_hook(uintptr_t ctx, uintptr_t rec, uintptr_t other)
{
	if (const int s = side_of(rec); s >= 0 && side_moku(s))
		return logf("moku rank: P%d won as Mokujin - no rank change (Jin's rank stays)", s + 1);
	if (const int s = side_of(rec); s >= 0 && unranked())
		return logf("unranked: P%d won - no rank change (Unranked battles)", s + 1);
	g_wrank_orig(ctx, rec, other);
}
void __fastcall notice_hook(uintptr_t hud, int side, bool promotion)
{
	if (unranked())
		return logf("unranked: the lifebar's %s CHANCE notice not shown (side %d, Unranked battles)", promotion ? "PROMOTION" : "DEMOTION", side);
	g_notice_orig(hud, side, promotion);
}
int g_promo_logged[2] = {};
int __fastcall promo_hook(int side)
{
	const int r = g_promo_orig(side);
	if (r && unranked())
	{
		if (g_promo_logged[side & 1] != -r)
			g_promo_logged[side & 1] = -r, logf("unranked: P%d's %s match state answered 'none' (Unranked battles)", (side & 1) + 1, r == 2 ? "demotion" : "promotion");
		return 0;
	}
	if (r && side_moku(side))
	{
		if (g_promo_logged[side & 1] == r)
			return 0;
		g_promo_logged[side & 1] = r;
		MK_DLOG("moku rank: P%d's %s match state answered 'none' (Mokujin; called from exe+0x%llX)", (side & 1) + 1, r == 1 ? "promotion" : "demotion",
			(unsigned long long)(uintptr_t(_ReturnAddress()) - t7::exe_base()));
		return 0;
	}
	return r;
}


// ---- Character Select / the VS screen: their rank clips (movies seen through hud_hide's gotoAndStop hook)
const char *const kCsRank[2] = { "CharacterSelect_mc.PlayerInfo_L_mc.RNK_M_L_mc", "CharacterSelect_mc.PlayerInfo_R_mc.RNK_M_R_mc" };
// the win counter ("13 W" = Jin's wins; author 2026-12-22: hide it for Mokujin too) - a text clip the game fills by Invoke SetHtmlText (menu trace
// 20261129_002204: _root.CharacterSelect_mc.PlayerInfo_L_mc.DT_WINS_L_mc.SetHtmlText "0 W")
const char *const kCsWins[2] = { "CharacterSelect_mc.PlayerInfo_L_mc.DT_WINS_L_mc", "CharacterSelect_mc.PlayerInfo_R_mc.DT_WINS_R_mc" };
const char *const kVsRank[2] = { "Makuai_mc.PlayerInfo_L_mc.RNK_M_L_mc", "Makuai_mc.PlayerInfo_R_mc.RNK_M_R_mc" };
// the VS screen's rage panel (RAGE ART + RAGE DRIVE commands; author 2026-12-24: Mokujin copies the mimicked character's inputs, the panel shows
// Jin's -> hide his side's whole panel). Menu trace 20261129_121204: rows Rage_*_mc.Rageart_*_mc / Rageattack_*_mc (icons Rep_GAIJI_*_01..08,
// text DT_*_01..03), then the game's SetVisible of Rage_L_mc / Rage_R_mc itself.
const char *const kVsRage[2] = { "Makuai_mc.Rage_L_mc", "Makuai_mc.Rage_R_mc" };
uintptr_t g_rage_logged[2] = {};
uintptr_t g_cs_mv = 0; // Character Select's movie (game thread; cleared at its set-up)
int g_cs_hidden[2] = { -1, -1 };
bool starts(const char *p, const char *s) { return std::strncmp(p, s, std::strlen(s)) == 0; }
void vis(uintptr_t mv, const char *path, bool on)
{
	if (hudhide::g_vis_orig)
		hudhide::g_vis_orig(mv, path, on);
}
void after_goto(uintptr_t mv, const char *path) // game thread, after every game gotoAndStop outside the lifebar's own clips
{
	if (path[0] == 'C' && starts(path, "CharacterSelect_mc.PlayerInfo_"))
	{
		if (mv != g_cs_mv)
			g_cs_mv = mv, g_cs_hidden[0] = g_cs_hidden[1] = -1;
		for (int s = 0; s < 2; ++s)
			if (g_cs_hidden[s] == 1 && starts(path, kCsRank[s]))
				vis(mv, kCsRank[s], false); // the game set it again: hidden again
	}
	else if (path[0] == 'M' && starts(path, "Makuai_mc.Rage_"))
		for (int s = 0; s < 2; ++s)
			if (starts(path, kVsRage[s]) && side_moku(s))
			{
				vis(mv, kVsRage[s], false);
				if (g_rage_logged[s] != mv)
					g_rage_logged[s] = mv, MK_DLOG("moku rank: the VS screen's rage panel of side %d hidden (Mokujin)", s);
			}
	else if (path[0] == 'M' && starts(path, "Makuai_mc.PlayerInfo_"))
		for (int s = 0; s < 2; ++s)
			if (starts(path, kVsRank[s]) && side_moku(s))
			{
				vis(mv, kVsRank[s], false);
				MK_DLOG("moku rank: the VS screen's rank of side %d hidden (Mokujin)", s);
			}
}
bool vs_rage_hidden(const char *path) // the game's SetVisible(true) of Mokujin's rage panel -> stays hidden
{
	if (path[0] != 'M' || !starts(path, "Makuai_mc.Rage_"))
		return false;
	for (int s = 0; s < 2; ++s)
		if (std::strcmp(path, kVsRage[s]) == 0 && side_moku(s))
			return true;
	return false;
}
void cs_setup() { g_cs_mv = 0, g_cs_hidden[0] = g_cs_hidden[1] = -1; }
void cs_frame(uintptr_t obj, int side) // every frame and side on Character Select (moku::sel::side_cb)
{
	if (!g_cs_mv || side < 0 || side > 1)
		return;
	// a CPU / dummy cursor: left alone (VS Ghost's CPU team cursor: the rank 'shown again' brought up an empty player panel - 2026-12-23)
	const int want = sel::on_cell(obj, side) && !sel::online_now() && !sel::cpu_cursor(obj, side) ? 1 : 0;
	// test 1 (author 2026-12-22): putting back the visibility READ before hiding left every other character's rank hidden (the read gave
	// 'hidden'); the game shows 'no rank' through RankBG_mc's label ("Off", menu traces), not by hiding the clip -> shown again = visible
	if (want == 1) // while hidden: every frame (the game may show it again)
		vis(g_cs_mv, kCsRank[side], false), vis(g_cs_mv, kCsWins[side], false);
	else if (g_cs_hidden[side] == 1)
		vis(g_cs_mv, kCsRank[side], true), vis(g_cs_mv, kCsWins[side], true);
	if (want != g_cs_hidden[side] && (want || g_cs_hidden[side] == 1))
		MK_DLOG("moku rank: Character Select side %d - rank + win counter %s", side, want ? "hidden (cursor on Mokujin)" : "shown again");
	g_cs_hidden[side] = want;
}

bool lifebar_off(int battle_side) { return side_moku(battle_side); }
bool gauge_off() { return side_moku(0) || side_moku(1) || unranked(); }

void install()
{
	struct H { uintptr_t rva; std::vector<uint8_t> pro; void *hook; void **orig; const char *what; };
	const H hs[] = {
		{ kStats, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20 }, (void *)&stats_hook, (void **)&g_stats_orig, "statistics" },
		{ kRank, { 0x40, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x8D, 0x6C, 0x24, 0xB9 }, (void *)&rank_hook, (void **)&g_rank_orig, "rank update" },
		{ kWinStats, { 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57 }, (void *)&wstats_hook, (void **)&g_wstats_orig, "winner statistics" },
		{ kWinRank, { 0x40, 0x55, 0x56, 0x41, 0x57, 0x48, 0x8D, 0x6C, 0x24, 0xB9 }, (void *)&wrank_hook, (void **)&g_wrank_orig, "winner rank update" },
		{ kPromo, { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0xD9, 0x83, 0xE3, 0x01 }, (void *)&promo_hook, (void **)&g_promo_orig, "promotion state" },
		{ kNotice, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x30 }, (void *)&notice_hook, (void **)&g_notice_orig,
		  "promotion / demotion chance notice" },
	};
	bool all = true;
	for (const H &h : hs)
	{
		void *at = reinterpret_cast<void *>(t7::exe_base() + h.rva);
		if ((!h.pro.empty() && coex::cmp(at, h.pro.data(), h.pro.size()) != 0) || MH_CreateHook(at, h.hook, h.orig) != MH_OK || MH_EnableHook(at) != MH_OK)
			all = false, logf("moku rank: the %s hook is OFF (unexpected code)", h.what);
	}
	hudhide::g_rank_off = &lifebar_off, hudhide::g_after_goto = &after_goto, hudhide::g_moku_hidden = &vs_rage_hidden;
	norew::g_moku_gauge = &gauge_off;
	sel::g_cs_frame = &cs_frame, sel::g_cs_setup = &cs_setup;
	logf("moku rank: %s (Mokujin is rankless)", all ? "ready" : "partly ready");
}
} // namespace moku::rank
