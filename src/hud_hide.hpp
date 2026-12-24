// v2.0 (author 2026-12-13): F1 > HUD & Screen Modifiers - the lifebar / HUD name-area options, all instant (ticking /
// unticking mid-fight switches at once), every mode, online too (only what this screen draws changes):
//  - "Force Character Names over Usernames"  [modifiers] character_names: the character's own name picture (the game's
//    HUD_CH_NAME texture, the one it shows offline) instead of the username part of a lifebar
//  - "Hide Ranks"          [modifiers] hide_ranks          RNK_M_L / R_mc            (lifebar movie)
//  - "Hide Title Plates"   [modifiers] hide_titles         SHO_L / R_mc              (lifebar movie)
//  - "Hide Account Icons"  [modifiers] hide_account_icons  HUD_Top_mc.Rep_AccountIcon_L / R_mc   (SW_UI_HUD movie)
//  - "Hide Win Counter"    [modifiers] hide_win_counter    HUD_Bottom_mc.WINS_Counter_L / R_root_mc (SW_UI_HUD movie)
//
// How (the research notes 18.12 / 18.13): the HUD parts are Scaleform clips the game sets through gotoAndStop 0x453E70 / gotoAndPlay
// 0x453950 (movie, path, label) and SetVisible 0x458AD0 (movie, path, bool), always with the path strings of its own
// tables / literals - so a call is recognised by its path POINTER.
//  - Names: the clip table exe+0x282D610 (0x68 per screen side: +0 Rep_HUD_CH_NAME = the name picture, +8 TXT_base1, +0x10
//    USERNAME, +0x20 DT_BATTLE_RECORED, +0x48 UserName_Area, +0x50 TXT_base2, +0x58 DT_TEKKEN_POWER; +0x30 RNK_M and
//    +0x38 SHO are left to their own options). While on, each game gotoAndStop on these gets the picture state's label
//    (name picture "On", the rest "Off" = 0x4C5A70's picture branch) and the game's own label is kept; a toggle replays
//    the picture state or the kept labels. The name texture is loaded for both kinds of side (author-tested 2026-12-13).
//  - Hide options: SetVisible(false) on the part's top clip - after every game call that touches that clip, on a toggle,
//    and once per new movie; the game's own SetVisible calls on it are kept (restored on untick; never seen = visible).
// Toggles and per-movie applies run in the lifebar's per-frame call 0x4C6D80 (game thread, only while a fight's lifebar
// runs). The game's answers (0x3D0F50) are never changed here - her fight keeps its own hook in secret_boss.hpp.
// (Files from 2026-12-13 before the hide options: charnames.hpp.)
#pragma once

namespace hudhide {

constexpr uintptr_t kGoto = 0x453E70, kPlay = 0x453950, kVis = 0x458AD0, kHudFrame = 0x4C6D80, kGaugeObj = 0x34D6660,
	kHudObj = 0x34D6648, kClipTable = 0x282D610;
constexpr int kClipOff[] = { 0x00, 0x08, 0x10, 0x20, 0x48, 0x50, 0x58 }; // the names' clips ([0] = the name picture)
constexpr int kClips = 7;
constexpr int kOrder[kClips] = { 4, 1, 2, 3, 5, 6, 0 };                  // UserName_Area before its USERNAME child

using GotoFn = uintptr_t(__fastcall *)(uintptr_t, const char *, const char *, uintptr_t);
using VisFn = bool(__fastcall *)(uintptr_t, const char *, bool);
using FrameFn = void(__fastcall *)(uintptr_t);
GotoFn g_goto_orig = nullptr, g_play_orig = nullptr;
VisFn g_vis_orig = nullptr;
FrameFn g_frame_orig = nullptr;
bool g_ready = false;

// ---- names
std::atomic<bool> g_names{ false };
const char *g_path[2][kClips] = {};
struct Kept { uintptr_t mv = 0; char label[24] = {}; bool set = false; };
Kept g_kept[2][kClips];
std::mutex g_mx;
std::atomic<bool> g_names_shown{ false };

// ---- hide options
enum { kRanks, kTitles, kIcons, kWins, kGroups };
struct Group {
	const wchar_t *key;
	const char *what;
	bool hud_movie;                // false = the lifebar movie, true = SW_UI_HUD
	uintptr_t lit[2][5];           // extra path literals the game uses for the clip (RVAs, 0 = none)
	std::atomic<bool> on{ false };
	const char *path[2] = {};      // the clip's path (the game's own string)
	uintptr_t ptrs[2][6] = {};     // every path pointer that means this clip
	std::atomic<int> kept[2] = { -1, -1 }; // the game's last SetVisible value (-1 = never seen)
	bool applied = false;          // the option's state last put on screen (its log line)
	bool applied_s[2] = {};        // per screen side: hidden on screen now (the option, or Mokujin's rank)
	uintptr_t applied_mv = 0;      // the movie it was put on
};
Group g_grp[kGroups] = {
	{ L"hide_ranks", "ranks", false, { { 0x282DD78 }, { 0x282DD88 } } },
	{ L"hide_titles", "title plates", false, { {}, {} } },
	{ L"hide_account_icons", "account icons", true, { { 0x282BE68, 0x282BE88, 0x282BEF8, 0x282C000 }, { 0x282BEB0, 0x282BED0, 0x282BF18, 0x282C038, 0x282C058 } } },
	{ L"hide_win_counter", "win counter", true, { { 0x282CC30 }, { 0x282CC58 } } },
};

// v2.0 W7 Mokujin (2026-12-22, author: he is rankless): his side's rank is hidden whatever the option says (moku_rank.hpp sets it;
// battle side -> true = hide). The lifebar's screen side = battle side ^ [hud + 0x43] (hud = global kGaugeObj).
bool (*g_rank_off)(int battle_side) = nullptr;
// ... and a gotoAndStop on any other movie (Character Select / the VS screen's rank clips: moku_rank.hpp), after the game's call
void (*g_after_goto)(uintptr_t mv, const char *path) = nullptr;
bool (*g_keep_hidden)(const char *path) = nullptr; // true = the game's 'show' of this clip is made a 'hide' (team_select.hpp: VS Ghost's CPU-team player panel)
bool (*g_moku_hidden)(const char *path) = nullptr; // the same for Mokujin's clips (moku_rank.hpp: the VS screen's rage panel)
int swap_now()
{
	uintptr_t hud = 0;
	uint8_t s = 0;
	return t7::rd(t7::exe_base() + kGaugeObj, hud) && hud && t7::rd(hud + 0x43, s) ? (s & 1) : 0;
}
bool want_hidden(int g, int screen_side)
{
	if (g_grp[g].on.load())
		return true;
	return g == kRanks && g_rank_off && g_rank_off(screen_side ^ swap_now());
}

std::wstring ini() { return g_dir + L"t7ghost.ini"; }
void load()
{
	g_names = GetPrivateProfileIntW(L"modifiers", L"character_names", 0, ini().c_str()) != 0;
	for (Group &g : g_grp)
		g.on = GetPrivateProfileIntW(L"modifiers", g.key, 0, ini().c_str()) != 0;
}
void set_names(bool on) // F1 > HUD & Screen Modifiers
{
	g_names = on;
	WritePrivateProfileStringW(L"modifiers", L"character_names", on ? L"1" : L"0", ini().c_str());
}
void set_hide(int g, bool on)
{
	g_grp[g].on = on;
	WritePrivateProfileStringW(L"modifiers", g_grp[g].key, on ? L"1" : L"0", ini().c_str());
}

int names_clip(const char *path, int &side)
{
	for (side = 0; side < 2; ++side)
		for (int k = 0; k < kClips; ++k)
			if (path == g_path[side][k])
				return k;
	return -1;
}
int group_of(const char *path, int &side)
{
	const uintptr_t p = uintptr_t(path);
	for (int g = 0; g < kGroups; ++g)
		for (side = 0; side < 2; ++side)
			for (uintptr_t q : g_grp[g].ptrs[side])
				if (q && p == q)
					return g;
	return -1;
}
const char *picture_label(int k) { return k == 0 ? "On" : "Off"; }

// after a game call that touched a hidden part: hidden again at once
void rehide(uintptr_t mv, const char *path)
{
	int side = 0;
	if (const int g = group_of(path, side); g >= 0 && want_hidden(g, side))
		g_vis_orig(mv, g_grp[g].path[side], false);
}

uintptr_t __fastcall goto_hook(uintptr_t mv, const char *path, const char *label, uintptr_t x)
{
	if (!g_ready || !path)
		return g_goto_orig(mv, path, label, x);
	int side = 0, k = names_clip(path, side);
	if (k >= 0)
	{
		const bool on = g_names.load();
		{
			std::lock_guard lk(g_mx);
			Kept &r = g_kept[side][k];
			r.mv = mv, r.set = label != nullptr;
			if (label)
				strncpy_s(r.label, label, _TRUNCATE);
		}
		g_names_shown = on; // the game is setting the area now: what it shows from here follows the option
		return g_goto_orig(mv, path, on ? picture_label(k) : label, x);
	}
	const uintptr_t r = g_goto_orig(mv, path, label, x);
	rehide(mv, path);
	if (g_after_goto)
		g_after_goto(mv, path);
	return r;
}
uintptr_t __fastcall play_hook(uintptr_t mv, const char *path, const char *label, uintptr_t x)
{
	const uintptr_t r = g_play_orig(mv, path, label, x);
	if (g_ready && path)
		rehide(mv, path);
	return r;
}
bool __fastcall vis_hook(uintptr_t mv, const char *path, bool vis)
{
	if (vis && path && ((g_keep_hidden && g_keep_hidden(path)) || (g_moku_hidden && g_moku_hidden(path))))
		vis = false;
	int side = 0, g = -1;
	if (!g_ready || !path || (g = group_of(path, side)) < 0)
		return g_vis_orig(mv, path, vis);
	g_grp[g].kept[side] = vis ? 1 : 0;
	return g_vis_orig(mv, path, want_hidden(g, side) ? false : vis);
}

uintptr_t hud_movie()
{
	uintptr_t obj = 0, mv = 0;
	return t7::rd(t7::exe_base() + kHudObj, obj) && obj && t7::rd(obj, mv) ? mv : 0;
}

// the lifebar's per-frame call (only while a fight's lifebar runs): toggles and new movies are put on screen here
void __fastcall frame_hook(uintptr_t hud)
{
	g_frame_orig(hud);
	uintptr_t gmv = 0;
	if (!hud || !t7::rd(hud + 0x20, gmv) || !gmv)
		return;
	// names
	if (const bool on = g_names.load(); on != g_names_shown.load())
	{
		g_names_shown = on;
		Kept kept[2][kClips];
		{
			std::lock_guard lk(g_mx);
			memcpy(kept, g_kept, sizeof kept);
		}
		int n = 0;
		for (int side = 0; side < 2; ++side)
			for (int k : kOrder)
				if (kept[side][k].set && kept[side][k].mv == gmv) // this fight's movie only
					g_goto_orig(gmv, g_path[side][k], on ? picture_label(k) : kept[side][k].label, 0), ++n;
		logf("hudhide: %s (%d lifebar parts switched)", on ? "character names shown" : "the game's names back", n);
	}
	// hide options
	const uintptr_t hmv = hud_movie();
	for (int gi = 0; gi < kGroups; ++gi)
	{
		Group &g = g_grp[gi];
		const uintptr_t mv = g.hud_movie ? hmv : gmv;
		if (!mv)
			continue;
		const bool on = g.on.load();
		if (mv != g.applied_mv) // a new movie: nothing of ours is on it yet - it is left as the game sets it up unless hidden now
			g.applied_s[0] = g.applied_s[1] = false;
		for (int side = 0; side < 2; ++side) // per screen side (2026-12-22: Mokujin's rank is one side only)
		{
			const bool want = want_hidden(gi, side);
			if (want == g.applied_s[side] && (mv == g.applied_mv || !want))
				continue;
			const int kept = g.kept[side].load();
			g_vis_orig(mv, g.path[side], want ? false : kept != 0); // shown again: the game's own value (never seen = visible)
			if (gi == kRanks && want != on)
				logf("hudhide: the rank of lifebar side %c %s (Mokujin)", side ? 'R' : 'L', want ? "hidden" : "shown again");
			g.applied_s[side] = want;
		}
		if (on != g.applied)
			logf("hudhide: %s %s", g.what, on ? "hidden" : "shown again");
		g.applied = on, g.applied_mv = mv;
	}
}

void install()
{
	load();
	const uintptr_t base = t7::exe_base();
	const char *rnk[2] = {}, *sho[2] = {};
	for (int side = 0; side < 2; ++side)
	{
		uintptr_t p = 0;
		for (int k = 0; k < kClips; ++k)
		{
			if (!t7::rd(base + kClipTable + side * 0x68 + kClipOff[k], p) || !p)
				return logf("hudhide: clip table not as expected - options off");
			g_path[side][k] = reinterpret_cast<const char *>(p);
		}
		if (!t7::rd(base + kClipTable + side * 0x68 + 0x30, p) || !p)
			return logf("hudhide: clip table not as expected - options off");
		rnk[side] = reinterpret_cast<const char *>(p);
		if (!t7::rd(base + kClipTable + side * 0x68 + 0x38, p) || !p)
			return logf("hudhide: clip table not as expected - options off");
		sho[side] = reinterpret_cast<const char *>(p);
		for (int g = 0; g < kGroups; ++g)
		{
			Group &gr = g_grp[g];
			int n = 0;
			if (g == kRanks)
				gr.ptrs[side][n++] = uintptr_t(rnk[side]);
			if (g == kTitles)
				gr.ptrs[side][n++] = uintptr_t(sho[side]);
			for (uintptr_t l : gr.lit[side])
				if (l)
					gr.ptrs[side][n++] = base + l;
			gr.path[side] = reinterpret_cast<const char *>(gr.ptrs[side][0]);
		}
	}
	// the strings must be the ones the code above was written for
	const struct { const char *got, *want; } chk[] = {
		{ g_path[0][0], "Rep_HUD_CH_NAME.Rep_HUD_CH_NAME_L_mc" }, { g_path[1][4], "UserName_Area_R_mc" },
		{ g_grp[kRanks].path[0], "RNK_M_L_mc" }, { reinterpret_cast<const char *>(g_grp[kRanks].ptrs[1][1]), "RNK_M_R_mc" },
		{ g_grp[kTitles].path[1], "SHO_R_mc" },
		{ g_grp[kIcons].path[0], "HUD_Top_mc.Rep_AccountIcon_L_mc" }, { reinterpret_cast<const char *>(g_grp[kIcons].ptrs[1][4]), "HUD_Top_mc.Rep_AccountIcon_R_mc" },
		{ g_grp[kWins].path[0], "HUD_Bottom_mc.WINS_Counter_L_root_mc" }, { g_grp[kWins].path[1], "HUD_Bottom_mc.WINS_Counter_R_root_mc" },
	};
	for (const auto &c : chk)
		if (strcmp(c.got, c.want))
			return logf("hudhide: HUD names not as expected (%s) - options off", c.want);
	static const uint8_t goto_pro[] = { 0x48, 0x89, 0x5C, 0x24, 0x18, 0x55, 0x56, 0x57 }; // 0x453E70 and 0x453950
	static const uint8_t vis_pro[] = { 0x40, 0x55, 0x56, 0x57, 0x41, 0x56 };
	static const uint8_t frame_pro[] = { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20 };
	auto *go = reinterpret_cast<void *>(base + kGoto), *pl = reinterpret_cast<void *>(base + kPlay), *vi = reinterpret_cast<void *>(base + kVis),
		*fr = reinterpret_cast<void *>(base + kHudFrame);
	const bool ok = !coex::cmp(go, goto_pro, sizeof goto_pro) && !coex::cmp(pl, goto_pro, sizeof goto_pro) &&
		!coex::cmp(vi, vis_pro, sizeof vis_pro) && !coex::cmp(fr, frame_pro, sizeof frame_pro) &&
		MH_CreateHook(go, reinterpret_cast<void *>(&goto_hook), reinterpret_cast<void **>(&g_goto_orig)) == MH_OK &&
		MH_CreateHook(pl, reinterpret_cast<void *>(&play_hook), reinterpret_cast<void **>(&g_play_orig)) == MH_OK &&
		MH_CreateHook(vi, reinterpret_cast<void *>(&vis_hook), reinterpret_cast<void **>(&g_vis_orig)) == MH_OK &&
		MH_CreateHook(fr, reinterpret_cast<void *>(&frame_hook), reinterpret_cast<void **>(&g_frame_orig)) == MH_OK;
	g_ready = ok; // before enabling: the hooks read it
	if (!ok || MH_EnableHook(go) != MH_OK || MH_EnableHook(pl) != MH_OK || MH_EnableHook(vi) != MH_OK || MH_EnableHook(fr) != MH_OK)
		return g_ready = false, logf("hudhide: hooks failed - options off");
	logf("hudhide: ready (names %d, hide ranks %d, titles %d, account icons %d, win counter %d)", int(g_names.load()),
		int(g_grp[kRanks].on.load()), int(g_grp[kTitles].on.load()), int(g_grp[kIcons].on.load()), int(g_grp[kWins].on.load()));
}

} // namespace hudhide
