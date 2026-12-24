// v2.0 W3 step 3a + 3b (2026-11-29): the Team Battle Character Select - several picks per side on the game's own
// Character Select, a team size per side, B undo, repeats refused, the picks stored for the fight chain, and the
// author's team boxes (t7ghost\teambattle\) with the game's own character faces. Included by main.cpp after gbmenu.hpp
// and team_hud.hpp (uses gbm::g_sel_filter, teamhud::pak_file / dxt5_srv, wsnd).
//
// How the game's Character Select works (recon 2026-11-29, the project log "W3 step 3 recon" + "W3 step 3a + 3b"):
//  - the per-side loop (exe+0x481A40) calls, every frame for each side: 0x484350(obj, side) (the side's input: browse /
//    confirmed) unless the costume window is open, 0x4872E0(obj, ctx, side) while the side browses (B = the back
//    dialog / leaving), then 0x47E090(obj, side) (its animations). Per-side blocks 0x440 apart: obj +0x4FE pick
//    confirmed, +0x503 costume window open, +0x508 character under the cursor (= the pick), +0x4C4 costume-slot cursor
//    (-1 = A / the last-used costume).
//  - browsing input: pressed bits 0x3ED5F0 (return address exe+0x484878), repeat bits 0x3ED510 (exe+0x484864); every
//    pick route (A, X costume window, the 0x10 direct pick) asks the character-available check 0x31FF80 first; false =
//    the game's own refusal (its error sound 0xCD, no Decide).
//  - the confirmed side's cancel check 0x2C3E90 (return address exe+0x484482); answered true once = the game's own
//    cancel (flag cleared, its "back" animation): that is how a side gets its next pick.
//  - leaving the screen: exe+0x481E42 waits until both sides' flags are set; the P2 half reads our gate byte.
// Who sets it up: g_armed (the Offline entry "VS Team Battle") -> the next VS Battle Character Select
// is a Team Battle select. Flow per side: size (Down / Right +1, Up / Left -1, 1-8, A = done, B = the game's back) ->
// picks (each one comes back off with B, the last one too; none left + B = back to the size) -> team complete. The
// screen leaves when both teams are complete; the picks go into modes::g_team. Back from Stage Select to Character
// Select (author's test 2026-11-29): the same teams come back (g_resume) until a fight starts or the select is left
// without both teams complete.
#pragma once
#include <wincodec.h>

namespace teamsel {

constexpr uintptr_t kSideFn = 0x47E090, kHandler = 0x484350, kBackFn = 0x4872E0, kCancelChk = 0x2C3E90, kConfirmChk = 0x2C3ED0,
	kAvail = 0x31FF80;
constexpr uintptr_t kRetConfirmedCancel = 0x484482, kRetBrowseTrig = 0x484878, kRetBrowseRep = 0x484864;
constexpr uintptr_t kRetConfirmedTrig = 0x484478; // the confirmed side's pressed read (its cancel check follows)
constexpr uintptr_t kRetBack[] = { 0x48736F, 0x4873B2, 0x4873E0 }; // 0x4872E0's cancel checks
constexpr uintptr_t kRetAvail[] = { 0x484954, 0x484CD1, 0x4852EA }; // X (costume window), 0x10 direct pick, A
constexpr uintptr_t kCodes = 0x3438470; // the exe's character code table (char id -> "PAU", "LAW" ...)
constexpr int kCodeCount = 57, kMax = 8, kRandom = 0xFE;
constexpr ULONGLONG kStale = 300; // ms without the screen's per-side call = the screen is gone

std::atomic<bool> g_armed{ false }; // the next VS Battle Character Select is a Team Battle select (dev; W3 step 3d: the menu)
// Team Battle VS Ghost (W3 step 3c): Ghost Battle's select while a Team Battle run is requested (the Offline entry). The
// player's team first; then the CPU team with the game's own Practice "pick the dummy" flow (recon 2026-11-29: obj +0x158
// = 1 in Practice - once a side confirms and the other side has no player (+0x4FC = 0), the loop exe+0x481D5E starts
// the second cursor there, driven by the same pad). While the player picks, +0x159 = 1 (as VS) routes the leave check
// through the gate; when the player's team is complete: +0x158 = 1, +0x159 = 0 (as Practice).
bool g_cpu = false;   // this select is Team Battle VS Ghost
bool g_skip_stage = false; // VS Team Battle: the teams are complete - Stage Select's random stage is confirmed for the players
void (*g_on_vs_teams)() = nullptr;  // team_vs.hpp: both VS teams complete - the run starts
void (*g_on_plain_select)() = nullptr; // team_vs.hpp: an ordinary Character Select - no run goes on
void (*g_on_stage_confirmed)() = nullptr; // team_vs.hpp: Stage Select's random stage confirmed - the first pair goes in
int g_player = 0;     // the player's screen side there (controller 2 = the right side)
// v2.0 W7 Mokujin (set by moku when it is built in): every frame and side on Character Select / a pick refused or not / the
// side's confirmed pick is on Mokujin's cell
void (*g_side_cb)(uintptr_t obj, int side) = nullptr;
// v2.0 task 2 VS Ghost Opponent (vs_ghost.hpp): before each side's update of any Character Select; the side its CPU
// picks on (-1 = the mode is not running) - that side's player panel stays hidden
bool (*g_pre_side)(uintptr_t obj, int side) = nullptr; // true = the game's own per-side display call is left out this frame
int (*g_cpu_side_ext)() = nullptr;
bool (*g_refuse)(uintptr_t obj, int side, int ch) = nullptr;
bool (*g_moku_cell)(uintptr_t obj, int side) = nullptr;
ULONGLONG g_b_eaten = 0; // a B taken by the CPU team's undo (not also the player's cancel in the same frame)

enum Phase { kSize = 0, kPick = 1, kDone = 2 };
struct Side
{
	int phase = kSize, size = 3, n = 0;
	int ch[kMax] = {}, cos[kMax] = {}, own[kMax] = {};
	bool skin[kMax] = {}; // the pick shows a special skin (its face in the box)
	bool moku[kMax] = {}; // v2.0 W7: the pick was Mokujin's cell
	bool active = true; // VS Ghost: the CPU team waits for the player's team
	bool has(int c, bool m) const // m: the pick is Mokujin (he and Jin are different characters here - author 2026-12-23)
	{
		for (int i = 0; i < n; ++i)
			if (ch[i] == c && moku[i] == m)
				return true;
		return false;
	}
};
// game thread
Side g_s[2];
int g_last_size[2] = { 3, 3 };
uintptr_t g_obj = 0;
std::atomic<ULONGLONG> g_seen{ 0 };
bool g_live = false, g_committed = false;
bool g_resume = false;    // both teams were completed: the next Character Select (back from Stage Select) has them again
Side g_saved[2];
bool g_resumed[2] = {};   // a resumed side still to be matched with the game's state (its first frame)
uint8_t g_prev_flag[2] = {};
bool g_repaint[2] = {}; // VS Ghost: the CPU cursor's cell is redrawn (green) once the side browses again after our cancel
std::atomic<bool> g_want_cancel[2] = {};
uint32_t g_rep[2] = {};
thread_local int t_side = -1, t_back_side = -1;

bool live() { return g_live && GetTickCount64() - g_seen < kStale; }
// B on a side still choosing its size = the game's "Return to the main menu?" dialog; while it is up the screen's
// per-side calls stop (author's test 2026-11-29: "No" came back to a plain VS select - the pause read as a new screen)
std::atomic<ULONGLONG> g_back_at{ 0 };
bool dialog_up(ULONGLONG within) { return GetTickCount64() - gbm::g_dlg_tick.load() < within; }

// what the overlay draws (render thread reads a copy)
struct View
{
	bool on = false;
	int phase[2] = {}, size[2] = {}, n[2] = {};
	int ch[2][kMax] = {};
	bool active[2] = {};
};
std::mutex g_view_mx;
View g_view;
void publish()
{
	View v;
	v.on = live();
	for (int s = 0; s < 2; ++s)
	{
		v.phase[s] = g_s[s].phase, v.size[s] = g_s[s].size, v.n[s] = g_s[s].n, v.active[s] = g_s[s].active;
		for (int i = 0; i < kMax; ++i)
			v.ch[s][i] = g_s[s].moku[i] && skapi::g_moku_files && skapi::g_moku_files() ? skapi::kMokuBox // his own face (2026-12-23)
				: g_s[s].ch[i] + (g_s[s].skin[i] ? skapi::kSkinKey : 0);
	}
	std::lock_guard lk(g_view_mx);
	g_view = v;
}

// the select screen's own sounds (posted by name on the object its last named sound used: the menu's)
void ui_sound(const wchar_t *ev)
{
	if (wsnd::g_post_orig)
		if (const uint64_t go = wsnd::g_last_go; go)
			wsnd::g_post_orig(ev, go, 0, nullptr, nullptr, 0, nullptr, 0);
}

std::string team_str(const Side &s)
{
	std::string r;
	for (int i = 0; i < s.n; ++i)
		r += (r.empty() ? "" : " ") + std::to_string(s.ch[i]);
	return r;
}

// ---- the screen: start, picks (0x47E090, after the game's own call) ----
using SideFn = void(__fastcall *)(uintptr_t, int);
SideFn g_side_orig = nullptr;
volatile uint8_t *g_gate = nullptr;
// The gate's patch is in place ONLY while a Team Battle select is live; every other select runs the game's own
// instruction (author's test 2026-11-29: Practice's select runs only P1's side until the dummy pick, so a gate updated
// in P2's call kept a stale "P2 confirmed" from an earlier screen and Practice left right after P1's pick).
uint8_t g_gate_patch[7] = {}, g_gate_orig[7] = {};
bool g_gate_on = false;
void set_gate(bool on)
{
	if (!g_gate || on == g_gate_on)
		return;
	if (on)
		*g_gate = 0; // nobody leaves before the first update
	const uintptr_t at = t7::exe_base() + 0x481E47;
	DWORD old = 0;
	if (!VirtualProtect(reinterpret_cast<void *>(at), 7, PAGE_EXECUTE_READWRITE, &old))
		return;
	std::memcpy(reinterpret_cast<void *>(at), on ? g_gate_patch : g_gate_orig, 7);
	VirtualProtect(reinterpret_cast<void *>(at), 7, old, &old);
	FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void *>(at), 7);
	g_gate_on = on;
}

void start(uintptr_t obj)
{
	g_back_at = 0;
	if (g_live && !g_committed && (g_resume || g_armed)) // the last Team Battle select was left without both teams
		g_resume = false, g_armed = false, logf("teamsel: Team Battle select left without both teams - its teams are dropped");
	g_obj = obj;
	const int bt = t7::read_global(t7::kBattleType);
	const bool vs = bt == t7::kBattleVs, ghost = bt == t7::kBattleTreasure;
	g_live = vs ? (g_armed || g_resume) : ghost && modes::g_requested == modes::kTeam;
	g_cpu = ghost && g_live;
	g_player = 0;
	if (g_cpu)
	{
		uint8_t h = 0;
		t7::rd(obj + 0x4FC + 0x440, h); // the side with a player (+0x4FC): controller 2 plays on the right
		g_player = h ? 1 : 0;
	}
	g_committed = false;
	for (int s = 0; s < 2; ++s)
	{
		g_s[s] = Side{}, g_s[s].size = g_last_size[s], g_prev_flag[s] = 0, g_want_cancel[s] = false, g_rep[s] = 0, g_resumed[s] = false, g_repaint[s] = false;
		if (g_live && g_resume && vs)
			g_s[s] = g_saved[s], g_resumed[s] = true;
		if (g_cpu && s != g_player)
			g_s[s].active = false;
	}
	set_gate(g_live);
	if (!g_live && g_on_plain_select)
		g_on_plain_select();
	if (g_live)
		logf("teamsel: Team Battle Character Select on (screen %p)%s", (void *)obj, g_cpu ? g_player ? " - VS Ghost, the player on the right" :
			" - VS Ghost: the player's team, then the CPU team" : g_resume ? " - back from Stage Select, the teams kept" :
			" - each side: team size, then the picks");
}

void pick_tick(uintptr_t obj, int side)
{
	uint8_t flag = 0, costume_open = 0;
	t7::rd(obj + 0x4FE + side * 0x440, flag), t7::rd(obj + 0x503 + side * 0x440, costume_open);
	Side &s = g_s[side];
	if (!s.active)
	{
		g_prev_flag[side] = flag;
		return;
	}
	// a team-complete side the game un-confirmed by a path of its own (no cancel through our hook): its last pick reopens
	if (live() && s.phase == kDone && !flag && g_prev_flag[side] == 1 && s.n > 0)
		--s.n, s.phase = kPick, logf("teamsel: side %d un-confirmed by the game - pick %d (char %d) reopened", side, s.n + 1, s.ch[s.n]);
	if (g_resumed[side])
	{
		// back from Stage Select: a side the game shows browsing again has its last pick reopened (B takes it off, A
		// picks again - as a single vanilla pick)
		g_resumed[side] = false, g_prev_flag[side] = flag;
		if (!flag && s.phase == kDone && s.n > 0)
			--s.n, s.phase = kPick;
		logf("teamsel: side %d back with %d/%d picks (%s)", side, s.n, s.size, flag ? "confirmed" : "browsing");
		return;
	}
	if (live() && flag == 1 && g_prev_flag[side] == 0 && !costume_open && s.phase == kPick && s.n < s.size)
	{
		int32_t ch = -1, idx = -1, n_stock = 0, n_preset = 0, cid = -1;
		const uintptr_t b = obj + side * 0x440;
		t7::rd(b + 0x508, ch), t7::rd(b + 0x4CC, idx), t7::rd(b + 0x4E0, n_stock), t7::rd(b + 0x4DC, n_preset);
		// the decided costume (+0x4CC, set by the pick itself - A: the last-used one, 0x482CB0; X: the costume window) is
		// an index into the side's costume list (exe+0x4859A1, the select's own preview): stock costumes [0, +0x4E0) =
		// slots 0..; presets next (+0x4DC of them) = slots 7..; then the player's customised costumes = slot 6, custom id
		// in the list at +0x528 (8 bytes each)
		int slot = 0, own = 0;
		if (idx >= 0 && idx < n_stock)
			slot = idx;
		else if (idx >= n_stock && idx < n_stock + n_preset)
			slot = 7 + (idx - n_stock);
		else if (idx >= n_stock + n_preset && idx - n_stock - n_preset < 16 && t7::rd(b + 0x528 + size_t(idx - n_stock - n_preset) * 8, cid))
			slot = 6, own = cid + 1; // the customization record index 0.. = custom slot 1..
		s.ch[s.n] = ch, s.cos[s.n] = slot, s.own[s.n] = own, s.skin[s.n] = skapi::slot(ch, own), s.moku[s.n] = g_moku_cell && g_moku_cell(obj, side), ++s.n;
		if (s.n < s.size)
			g_want_cancel[side] = true, g_repaint[side] = g_cpu && side != g_player; // the game's own cancel on the next frame: the side picks again
		else
			s.phase = kDone;
		logf("teamsel: side %d pick %d/%d - char %d, costume index %d (stock %d, presets %d, custom id %d) -> slot %d custom %d%s", side, s.n, s.size, ch,
			idx, n_stock, n_preset, cid, slot, own, s.phase == kDone ? " - team complete" : "");
	}
	g_prev_flag[side] = flag;
}

// the "both sides picked" gate (exe+0x481E47's P2 compare reads this byte): P2's real flag, held at 0 until both teams
// are complete; when they are, the teams go into modes::g_team
// VS Ghost: the CPU team's turn follows the player's team (the select's mode bytes, see g_cpu)
void cpu_tick(uintptr_t obj)
{
	if (!g_cpu || !live())
		return;
	Side &p = g_s[g_player], &c = g_s[g_player ^ 1];
	const bool turn = p.phase == kDone;
	if (turn && !c.active)
	{
		c = Side{}, c.size = g_last_size[g_player ^ 1], c.active = true;
		uint8_t f = 0;
		t7::rd(obj + 0x4FE + (g_player ^ 1) * 0x440, f);
		g_prev_flag[g_player ^ 1] = f;
		logf("teamsel: VS Ghost - the CPU team's turn (its size, then its picks)");
	}
	else if (!turn && c.active)
	{
		uint8_t b[2] = {};
		t7::safe_copy(b, obj + 0x4FC + (g_player ^ 1) * 0x440, 2);
		c.active = false;
		logf("teamsel: VS Ghost - back to the player's team (CPU side +4FC %02X +4FD %02X)", b[0], b[1]);
	}
	// +0x159 only for a player on the LEFT: there P1's flag alone would leave the screen (exe+0x481DD6). On the right the
	// check already goes through the gate - and +0x159 = 1 makes each side read its own pad (exe+0x484836), which left
	// controller 2's player with no input at all (author's test 2026-11-29: stuck on the size choice).
	const uint8_t want158 = turn ? 1 : 0, want159 = turn || g_player == 1 ? 0 : 1;
	uint8_t m[2] = {};
	t7::safe_copy(m, obj + 0x158, 2);
	if (m[0] != want158)
		*reinterpret_cast<volatile uint8_t *>(obj + 0x158) = want158;
	if (m[1] != want159)
		*reinterpret_cast<volatile uint8_t *>(obj + 0x159) = want159;
	// the CPU cursor's green: after a pick comes back (our cancel) the game rebuilds the side's panel in 0x47E090 and
	// plays "CPU_Start" only while +0x4FD is set AND +0x510 is 0xFF (no previous pick - as on the game's own CPU start);
	// otherwise the side's own (P2 blue) panel (author's test 2026-11-29). +0x510 back to "none" while the CPU browses.
	const int cs = g_player ^ 1;
	uint8_t cflag = 0;
	int32_t prev = 0;
	if (c.active && t7::rd(obj + 0x4FE + cs * 0x440, cflag) && !cflag && t7::rd(obj + 0x510 + cs * 0x440, prev) && prev != 0xFF)
		*reinterpret_cast<volatile int32_t *>(obj + 0x510 + cs * 0x440) = 0xFF;
	// ...and its cursor cell: the cancel leaves the cell in the side's own colour (P2 blue / P1 red) and the cell highlight
	// 0x47E250 (every frame from 0x47E090) redraws only when the cell index +0x4B8 differs from the last one +0x4BC
	// (author's test 2026-11-29: blue until the cursor moved). "No last cell" (-1) = redrawn next frame, green (+0x4FD).
	if (c.active && !cflag && g_repaint[cs])
		g_repaint[cs] = false, *reinterpret_cast<volatile int32_t *>(obj + 0x4BC + cs * 0x440) = -1;
}

void gate_update(uintptr_t obj)
{
	uint8_t p2 = 0;
	t7::rd(obj + 0x93E, p2);
	const bool on = live(), done = g_s[0].phase == kDone && g_s[1].phase == kDone;
	if (on && done && !g_committed)
	{
		g_committed = true;
		if (!g_cpu)
		{
			g_armed = false; // after the fight the next Character Select is an ordinary one again (the menu entry arms it)
			g_resume = true, g_saved[0] = g_s[0], g_saved[1] = g_s[1]; // back from Stage Select = these teams again
			g_skip_stage = true; // no Stage Select in Team Battle (author 2026-11-25): its random stage
			// ...hidden and muted like the Ghost Tournament's menu steps (author 2026-11-29): its black curtain 0.5 s after
			// the last pick (author: "wait another 0.5 seconds"), silent once fully black; lifted once the random stage is
			// confirmed (else after 8 s at the latest)
			const ULONGLONG now = GetTickCount64();
			tourney::g_curtain_up = now + 500, tourney::g_curtain_down = now + 8000;
		}
		modes::Team t; // team 0 = the player's (VS Ghost) / P1's (VS)
		for (int k = 0; k < 2; ++k)
		{
			const Side &src = g_s[g_cpu ? (k == 0 ? g_player : g_player ^ 1) : k];
			t.ch[k].assign(src.ch, src.ch + src.n), t.cos[k].assign(src.cos, src.cos + src.n), t.own[k].assign(src.own, src.own + src.n);
			t.moku[k].assign(src.moku, src.moku + src.n);
		}
		modes::g_team = t;
		logf("teamsel: teams complete - %s [%s] vs %s [%s] (stored for the fight chain)", g_cpu ? "you" : "P1", team_str(g_s[g_cpu ? g_player : 0]).c_str(),
			g_cpu ? "CPU" : "P2", team_str(g_s[g_cpu ? g_player ^ 1 : 1]).c_str());
		if (!g_cpu && g_on_vs_teams)
			g_on_vs_teams(); // VS Team Battle: the run starts with these teams
	}
	if (g_gate)
		*g_gate = on && !done ? 0 : p2;
}

void __fastcall side_hook(uintptr_t obj, int side)
{
	const ULONGLONG now = GetTickCount64();
	if (obj == g_obj && now - g_seen >= kStale && g_back_at && dialog_up(1500))
		g_back_at = 0, logf("teamsel: back from the game's dialog - the Team Battle select goes on"); // "No"
	else if (obj != g_obj || now - g_seen >= kStale)
		start(obj);
	g_seen = now;
	if (!(g_pre_side && g_pre_side(obj, side)))
		g_side_orig(obj, side);
	if (skapi::g_select)
		skapi::g_select(obj, side & 1);
	if (g_side_cb && side >= 0 && side <= 1)
		g_side_cb(obj, side);
	if (side < 0 || side > 1)
		return;
	pick_tick(obj, side);
	cpu_tick(obj);
	// every side's call (Ghost Battle's select runs only the player's side until the CPU pick): the last one of the frame
	// sets the gate before the both-picked check (exe+0x481E42)
	gate_update(obj);
	publish();
	if (live())
		wsnd::g_mute_names_until = now + kStale; // the select screen's name call is muted (author 2026-11-25)
}

// ---- input: the side being handled (0x484350 / 0x4872E0 wrap the reads) ----
using HandlerFn = void(__fastcall *)(uintptr_t, int);
HandlerFn g_handler_orig = nullptr;
void __fastcall handler_hook(uintptr_t obj, int side)
{
	t_side = side;
	g_handler_orig(obj, side);
	t_side = -1;
}
using BackFn = void(__fastcall *)(uintptr_t, uintptr_t, int);
BackFn g_back_orig = nullptr;
void __fastcall back_hook(uintptr_t obj, uintptr_t ctx, int side)
{
	t_back_side = side;
	g_back_orig(obj, ctx, side);
	t_back_side = -1;
}

using CheckFn = bool(__fastcall *)(uint32_t *);
CheckFn g_cancel_orig = nullptr;
uint32_t cancel_bit() // the button layout decides which of 0x1000 / 0x2000 is "cancel" (exe+0x2C3E90)
{
	uint32_t b = 0x2000;
	return g_cancel_orig && g_cancel_orig(&b) ? 0x2000u : 0x1000u;
}

// the size choice: the browsing side's pad bits (gbmenu's input hooks call this with the read's return address); while
// the side chooses its size its cursor gets nothing but B. VS Ghost: B on the CPU team (no game path while the player's
// team is confirmed - 0x4872E0 is not called) and the player's cancel kept from undoing the player's team meanwhile.
void in_filter(uintptr_t ra, uint32_t *out, bool trig)
{
	const int side = t_side;
	// v2.0 W7 Mokujin M2 (author 2026-12-22): on his cell X does not open the costume window - the pressed bit 0x4000 (pad X and its
	// key) is taken away before the handler's check at exe+0x484902, the same silent nothing as on the Random cell (side +0x500
	// cannot be borrowed: A would pick at random). The button guide stays as it is (the author's choice)
	if (trig && ra == kRetBrowseTrig && out && (*out & 0x4000u) && side >= 0 && side <= 1 && g_moku_cell && g_obj && g_moku_cell(g_obj, side))
	{
		*out &= ~0x4000u;
		logf("moku select: side %d - X on Mokujin's cell: no costume window", side);
	}
	if (!out || side < 0 || side > 1 || !live())
		return;
	if (trig && ra == kRetConfirmedTrig)
	{
		if (g_cpu && side == g_player && g_s[side ^ 1].active && (g_s[side ^ 1].phase != kSize || GetTickCount64() - g_b_eaten < 150))
			*out &= ~cancel_bit(); // the CPU team is being picked: B is its own
		return;
	}
	if (ra != (trig ? kRetBrowseTrig : kRetBrowseRep))
		return;
	Side &s = g_s[side];
	if (trig && g_cpu && side != g_player && s.phase == kPick && (*out & cancel_bit()))
	{
		*out &= ~cancel_bit();
		if (s.n > 0)
			--s.n, logf("teamsel: CPU side B - pick %d (char %d) off the team", s.n + 1, s.ch[s.n]);
		else
			s.phase = kSize, logf("teamsel: CPU side B - back to its team size");
		ui_sound(L"SE_Cancel");
		g_b_eaten = GetTickCount64();
		return;
	}
	if (s.phase != kSize)
		return;
	if (!trig)
	{
		g_rep[side] = *out, *out = 0; // read first (exe+0x48485F), used with the pressed bits below
		return;
	}
	const uint32_t pressed = *out;
	*out = pressed & cancel_bit(); // B goes on (VS: unused here; VS Ghost CPU size: the game's own back to the player's team)
	// as the game's cursor: a fresh press first, else the auto-repeat (exe+0x484F14 / 0x48501D)
	const uint32_t dir = (pressed & 0xF) ? pressed : g_rep[side];
	const int was = s.size;
	if (dir & (2 | 8)) // Down / Right (author 2026-11-29: down adds a box, as the column grows downwards)
		s.size = std::min(s.size + 1, kMax);
	else if (dir & (1 | 4)) // Up / Left
		s.size = std::max(s.size - 1, 1);
	if (s.size != was)
		ui_sound(L"SE_Select");
	uint32_t in = pressed;
	if (reinterpret_cast<bool(__fastcall *)(uint32_t *)>(t7::exe_base() + kConfirmChk)(&in))
	{
		s.phase = kPick, g_last_size[side] = s.size;
		ui_sound(L"SE_Decide");
		logf("teamsel: side %d team size %d", side, s.size);
	}
}

bool __fastcall cancel_hook(uint32_t *in)
{
	const uintptr_t ra = uintptr_t(_ReturnAddress()) - t7::exe_base();
	if (ra == kRetConfirmedCancel && t_side >= 0 && t_side < 2 && live())
	{
		const int side = t_side;
		if (g_want_cancel[side].exchange(false))
			return true; // ours: the side picks its next member
		const bool r = g_cancel_orig(in);
		Side &s = g_s[side];
		if (r && s.n > 0) // B on a confirmed pick: the game cancels it, it comes off the team
		{
			--s.n, s.phase = kPick;
			logf("teamsel: side %d B - pick %d (char %d) off the team", side, s.n + 1, s.ch[s.n]);
		}
		return r;
	}
	if ((ra == kRetBack[0] || ra == kRetBack[1] || ra == kRetBack[2]) && t_back_side >= 0 && t_back_side < 2 && live())
	{
		Side &s = g_s[t_back_side];
		if (s.phase == kSize)
		{
			const bool r = g_cancel_orig(in); // the game's own back (its dialog / leaving the screen)
			if (r)
				g_back_at = GetTickCount64();
			return r;
		}
		if (!g_cancel_orig(in))
			return false;
		if (s.n > 0)
			--s.n, logf("teamsel: side %d B - pick %d (char %d) off the team", t_back_side, s.n + 1, s.ch[s.n]);
		else
			s.phase = kSize, logf("teamsel: side %d B - back to the team size", t_back_side);
		ui_sound(L"SE_Cancel");
		return false;
	}
	return g_cancel_orig(in);
}

// a character already in the side's team: the game's own "not available" refusal (error sound, no Decide)
using AvailFn = bool(__fastcall *)(uintptr_t, int, uint8_t);
AvailFn g_avail_orig = nullptr;
bool __fastcall avail_hook(uintptr_t mgr, int ch, uint8_t flag)
{
	const bool r = g_avail_orig(mgr, ch, flag);
	const uintptr_t ra = uintptr_t(_ReturnAddress()) - t7::exe_base();
	if (r && (ra == kRetAvail[0] || ra == kRetAvail[1] || ra == kRetAvail[2]) && t_side >= 0 && t_side <= 1 && g_refuse && g_obj && g_refuse(g_obj, t_side, ch))
		return false; // v2.0 W7: Mokujin refused for this cursor (moku logs why)
	if (!r || (ra != kRetAvail[0] && ra != kRetAvail[1] && ra != kRetAvail[2]) || t_side < 0 || t_side > 1 || !live())
		return r;
	const Side &s = g_s[t_side];
	int c = ch;
	if (c == kRandom)
		t7::rd(g_obj + 0x64, c); // the character the '?' would give now (exe+0x485392)
	if (s.phase == kPick && s.has(c, c == ch && g_moku_cell && g_moku_cell(g_obj, t_side)))
	{
		logf("teamsel: side %d - char %d is already in the team: refused", t_side, c);
		return false;
	}
	return r;
}

bool install_gate()
{
	const uintptr_t at = t7::exe_base() + 0x481E47;
	static const uint8_t orig[] = { 0x44, 0x38, 0xAF, 0x3E, 0x09, 0x00, 0x00 }; // cmp byte ptr [rdi+0x93E], r13b
	if (std::memcmp(reinterpret_cast<void *>(at), orig, sizeof orig))
		return false;
	// the byte lives INSIDE the exe image, in the zero-filled slack after .data's last byte up to its page end (writable,
	// mapped, unused by the game, always within rip-relative reach). 2026-11-29: a page VirtualAlloc'ed right below the
	// exe hung the game at boot (author's black screen, reproduced) - never allocate next to the exe.
	void *slot = nullptr;
	{
		const uintptr_t base = t7::exe_base();
		const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(base);
		const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS64 *>(base + dos->e_lfanew);
		const IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
		for (int i = 0; i < nt->FileHeader.NumberOfSections && !slot; ++i, ++sec)
		{
			if (std::memcmp(sec->Name, ".data", 6) != 0 || !(sec->Characteristics & IMAGE_SCN_MEM_WRITE))
				continue;
			const uintptr_t end = base + sec->VirtualAddress + sec->Misc.VirtualSize, page_end = (end + 0xFFF) & ~uintptr_t(0xFFF);
			const uintptr_t s = page_end - 0x40; // well past the last byte, 16-aligned
			if (s >= ((end + 15) & ~uintptr_t(15)) + 16)
				slot = reinterpret_cast<void *>(s);
		}
	}
	if (!slot)
		return false;
	const int64_t disp = int64_t(uintptr_t(slot)) - int64_t(at + 7);
	if (disp < INT32_MIN || disp > INT32_MAX)
		return false;
	uint8_t patch[7] = { 0x44, 0x38, 0x2D }; // cmp byte ptr [rip+disp], r13b
	const int32_t d32 = int32_t(disp);
	std::memcpy(patch + 3, &d32, 4);
	std::memcpy(g_gate_patch, patch, 7), std::memcpy(g_gate_orig, orig, 7);
	g_gate = static_cast<volatile uint8_t *>(slot); // patched by set_gate() while a Team Battle select is live
	return true;
}

// VS Ghost's CPU team (2026-12-23, author: an empty player panel 'NOT_LOGGED_IN' from the start of the CPU team's picks): every frame the
// screen shows the player panel PlayerInfo_L / R_mc of each side whose cursor is a player's (+0x4FC, exe+0x481A90 -> 0x458AD0 true); the
// CPU team's cursor reads +0x4FC = 1 (the Practice dummy flow driven by the player's pad), so the game showed a panel with no account in
// it. That side's panel stays hidden, as for any CPU side.
bool cpu_panel(const char *path)
{
	static const char *const kPanel[2] = { "CharacterSelect_mc.PlayerInfo_L_mc", "CharacterSelect_mc.PlayerInfo_R_mc" };
	if (const int ext = g_cpu_side_ext ? g_cpu_side_ext() : -1; ext == 0 || ext == 1)
		return std::strcmp(path, kPanel[ext]) == 0; // VS Ghost Opponent: the CPU's side
	else if (ext == 2)
		return std::strcmp(path, kPanel[0]) == 0 || std::strcmp(path, kPanel[1]) == 0; // Ghost VS Ghost: both sides
	return g_cpu && live() && std::strcmp(path, kPanel[g_player ^ 1]) == 0;
}
void install()
{
	hudhide::g_keep_hidden = &cpu_panel;
	struct H { uintptr_t rva; std::vector<uint8_t> pro; void *hook; void **orig; };
	const H hs[] = {
		{ kSideFn, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57 }, (void *)&side_hook, (void **)&g_side_orig },
		{ kHandler, { 0x4C, 0x8B, 0xDC, 0x55, 0x53, 0x41, 0x55 }, (void *)&handler_hook, (void **)&g_handler_orig },
		{ kBackFn, { 0x40, 0x55, 0x57, 0x48, 0x83, 0xEC, 0x48 }, (void *)&back_hook, (void **)&g_back_orig },
		{ kCancelChk, { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9 }, (void *)&cancel_hook, (void **)&g_cancel_orig },
		{ kAvail, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18 }, (void *)&avail_hook, (void **)&g_avail_orig },
	};
	bool ok = true;
	for (const H &h : hs)
		ok = ok && !coex::cmp(reinterpret_cast<void *>(t7::exe_base() + h.rva), h.pro.data(), h.pro.size());
	for (const H &h : hs)
		ok = ok && MH_CreateHook(reinterpret_cast<void *>(t7::exe_base() + h.rva), h.hook, h.orig) == MH_OK;
	for (const H &h : hs)
		ok = ok && MH_EnableHook(reinterpret_cast<void *>(t7::exe_base() + h.rva)) == MH_OK;
	const bool gate = ok && install_gate();
	if (ok)
		gbm::g_sel_filter = &in_filter;
	offmenu::g_on_team_vs = [](bool armed) {
		if (g_armed.exchange(armed) != armed || armed)
			logf("teamsel: VS Team Battle %s", armed ? "armed - the VS Battle Character Select is the team select" : "disarmed");
	};
	offmenu::g_stage_confirm = [] {
		if (!g_skip_stage)
			return false;
		g_skip_stage = false;
		const ULONGLONG now = GetTickCount64(); // the game's own fade to the loading screen takes over under the black
		tourney::g_curtain_down = now + tourney::kCurtainHold, tourney::g_mute_until = now + tourney::kCurtainHold;
		logf("teamsel: Stage Select - its random stage confirmed (VS Team Battle), hidden and muted");
		if (g_on_stage_confirmed)
			g_on_stage_confirmed();
		return true;
	};
	teamhud::g_fight_cb = [] {
		if (g_resume)
			g_resume = false, logf("teamsel: a fight starts - the select's teams are no longer resumed");
	};
	logf("teamsel: Team Battle Character Select %s", ok && gate ? "ready" : ok ? "hooks on, both-picked gate OFF (unexpected code)" : "OFF (unexpected code)");
}

// ======================= render thread: the team boxes (W3 step 3b) =======================
// The author's layers (t7ghost\teambattle\, 3840 x 2160, transparent, already in place): the 8 boxes and the 8 box
// numbers per side. Cut into pieces at load (each row of opaque pixels = one piece, top to bottom), drawn scaled to the
// screen. A box holding a pick shows the game's own face of that character (HUD_CH_ICON_L / _R from the user's pak)
// under the box's glass.
struct Piece { float x0, y0, x1, y1; std::vector<uint8_t> px; int w = 0, h = 0; ID3D11ShaderResourceView *srv = nullptr; };
std::vector<Piece> g_box[2], g_num[2];
std::atomic<int> g_assets{ 0 }; // 0 not loaded, 1 loading, 2 pixels ready, 3 textures made, -1 failed
std::mutex g_face_mx;
std::map<int, std::vector<uint8_t>> g_face_data[2]; // char -> uasset (worker -> render thread)
std::map<int, ID3D11ShaderResourceView *> g_face[2];
std::set<int> g_face_asked[2];

bool read_png(const std::wstring &path, std::vector<uint8_t> &px, UINT &w, UINT &h)
{
	const HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	IWICImagingFactory *f = nullptr;
	IWICBitmapDecoder *dec = nullptr;
	IWICBitmapFrameDecode *frame = nullptr;
	IWICFormatConverter *conv = nullptr;
	bool ok = false;
	if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) &&
		SUCCEEDED(f->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec)) &&
		SUCCEEDED(dec->GetFrame(0, &frame)) && SUCCEEDED(f->CreateFormatConverter(&conv)) &&
		SUCCEEDED(conv->Initialize(frame, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) &&
		SUCCEEDED(conv->GetSize(&w, &h)) && w && h)
	{
		px.resize(size_t(w) * h * 4);
		ok = SUCCEEDED(conv->CopyPixels(nullptr, w * 4, UINT(px.size()), px.data()));
	}
	if (conv) conv->Release();
	if (frame) frame->Release();
	if (dec) dec->Release();
	if (f) f->Release();
	if (SUCCEEDED(co))
		CoUninitialize();
	return ok;
}
// one layer -> its pieces, top to bottom (rows with any pixel above alpha 8, then that row band's x extent)
bool cut(const std::wstring &file, std::vector<Piece> &out)
{
	std::vector<uint8_t> px;
	UINT w = 0, h = 0;
	if (!read_png(g_dir + L"teambattle\\" + file, px, w, h))
		return logf("teamsel: %ls could not be read", file.c_str()), false;
	auto a = [&](UINT x, UINT y) { return px[(size_t(y) * w + x) * 4 + 3] > 8; };
	std::vector<bool> row(h);
	for (UINT y = 0; y < h; ++y)
		for (UINT x = 0; x < w && !row[y]; ++x)
			row[y] = a(x, y);
	const float sx = 3840.0f / float(w), sy = 2160.0f / float(h); // positions in the 3840 x 2160 layout
	for (UINT y = 0; y < h;)
	{
		if (!row[y]) { ++y; continue; }
		UINT y1 = y;
		while (y1 < h && row[y1])
			++y1;
		UINT x0 = w, x1 = 0;
		for (UINT yy = y; yy < y1; ++yy)
			for (UINT x = 0; x < w; ++x)
				if (a(x, yy))
					x0 = std::min(x0, x), x1 = std::max(x1, x + 1);
		Piece p;
		p.x0 = x0 * sx, p.y0 = y * sy, p.x1 = x1 * sx, p.y1 = y1 * sy, p.w = int(x1 - x0), p.h = int(y1 - y);
		p.px.resize(size_t(p.w) * p.h * 4);
		for (int r = 0; r < p.h; ++r)
			std::memcpy(&p.px[size_t(r) * p.w * 4], &px[(size_t(y + r) * w + x0) * 4], size_t(p.w) * 4);
		out.push_back(std::move(p));
		y = y1;
	}
	return true;
}
void load_assets()
{
	std::thread([] {
		bool ok = cut(L"Team Battle 8 boxes P1.png", g_box[0]) && cut(L"Team Battle 8 boxes P2.png", g_box[1]) &&
			cut(L"Team Battle box numbers P1.png", g_num[0]) && cut(L"Team Battle box numbers P2.png", g_num[1]);
		for (int s = 0; s < 2 && ok; ++s)
			if (g_box[s].size() != kMax || g_num[s].size() != kMax)
				ok = false, logf("teamsel: side %d layers have %zu boxes / %zu numbers (8 each expected)", s, g_box[s].size(), g_num[s].size());
		if (ok)
			logf("teamsel: team boxes loaded (box 1 at %.0f,%.0f %.0f x %.0f in 3840 x 2160)", g_box[0][0].x0, g_box[0][0].y0,
				g_box[0][0].x1 - g_box[0][0].x0, g_box[0][0].y1 - g_box[0][0].y0);
		g_assets = ok ? 2 : -1;
	}).detach();
}
ID3D11ShaderResourceView *rgba_srv(ID3D11Device *dev, const uint8_t *px, int w, int h)
{
	D3D11_TEXTURE2D_DESC td{};
	td.Width = UINT(w), td.Height = UINT(h), td.MipLevels = 1, td.ArraySize = 1, td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	td.SampleDesc.Count = 1, td.Usage = D3D11_USAGE_IMMUTABLE, td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	D3D11_SUBRESOURCE_DATA sd{ px, UINT(w * 4), 0 };
	ID3D11Texture2D *tex = nullptr;
	ID3D11ShaderResourceView *srv = nullptr;
	if (SUCCEEDED(dev->CreateTexture2D(&td, &sd, &tex)))
		dev->CreateShaderResourceView(tex, nullptr, &srv), tex->Release();
	return srv;
}

// the game's character code ("JIN") from its own table in the exe
std::string code_of(int ch)
{
	if (ch < 0 || ch >= kCodeCount)
		return {};
	uintptr_t p = 0;
	char c[8] = {};
	if (!t7::rd(t7::exe_base() + kCodes + size_t(ch) * 8, p) || !p || !t7::safe_copy(c, p, 7))
		return {};
	std::string s(c);
	if (s.size() < 2 || s.size() > 4 || !std::all_of(s.begin(), s.end(), [](char k) { return (k >= 'A' && k <= 'Z') || (k >= '0' && k <= '9'); }))
		return {};
	return s;
}
// a face for a box: read from the pak by a worker (the pak index is read per file), made a texture here
ID3D11ShaderResourceView *face(ID3D11Device *dev, int side, int ch)
{
	if (auto it = g_face[side].find(ch); it != g_face[side].end())
		return it->second;
	std::vector<uint8_t> data;
	{
		std::lock_guard lk(g_face_mx);
		if (auto it = g_face_data[side].find(ch); it != g_face_data[side].end())
			data = std::move(it->second), g_face_data[side].erase(it);
		else
		{
			if (g_face_asked[side].insert(ch).second)
			{
				const wchar_t *skin_pak = nullptr; // a special skin's own face
				const char *skin_code = nullptr;
				static const std::wstring moku_pak = g_dir + L"skins\\MOK.pak";
				if (ch == skapi::kMokuBox)
					skin_pak = moku_pak.c_str(), skin_code = "MOK"; // Mokujin: HUD_CH_ICON_L / R_MOK from his pak
				else if (const auto of = ch >= skapi::kSkinKey ? skapi::g_box_face.load() : nullptr; !of || !of(ch % skapi::kSkinKey, skin_pak, skin_code))
					skin_pak = nullptr, skin_code = nullptr;
				const std::string code = skin_code ? std::string(skin_code) : code_of(ch % skapi::kSkinKey);
				std::thread([side, ch, code, skin_pak] {
					const char *lr = side ? "R" : "L";
					std::vector<uint8_t> d;
					for (const char *sfx : { "", "_1" })
						if (d.empty() && !code.empty())
						{
							const std::string name = std::string("/HUD_CH_ICON_") + lr + "_" + code + sfx + ".uasset";
							d = teamhud::pak_file(name.c_str(), skin_pak);
						}
					logf("teamsel: face of char %d (%s, side %d) %s", ch, code.empty() ? "no code" : code.c_str(), side, d.empty() ? "NOT found" : "read");
					std::lock_guard lk2(g_face_mx);
					g_face_data[side][ch] = std::move(d);
				}).detach();
			}
			return nullptr;
		}
	}
	ID3D11ShaderResourceView *srv = data.empty() ? nullptr : teamhud::dxt5_srv(dev, data);
	g_face[side][ch] = srv; // nullptr = none (the box stays empty)
	return srv;
}

bool want_draw()
{
	std::lock_guard lk(g_view_mx);
	const ULONGLONG now = GetTickCount64();
	// (author's clean-install test 2026-12-25) the select was left with Yes: its dialog has gone and the screen did not come back - the
	// flag goes too, or the next game dialog anywhere (another mode's Side Selection "Return to the main menu?") showed the boxes again
	if (g_back_at && now - g_seen >= kStale && !dialog_up(1500))
		g_back_at = 0;
	return g_view.on && (now - g_seen < kStale || (g_back_at && dialog_up(300))); // the boxes stay behind the dialog
}
// render thread: the team columns on top of Character Select
void draw(ImDrawList *dl, const ImVec2 &ds, ID3D11Device *dev)
{
	View v;
	{
		std::lock_guard lk(g_view_mx);
		v = g_view;
	}
	if (!v.on || !dl || !dev)
		return;
	int st = g_assets;
	if (st == 0 && g_assets.compare_exchange_strong(st, 1))
		load_assets();
	if (g_assets == 2)
	{
		for (int s = 0; s < 2; ++s)
			for (auto *set : { &g_box[s], &g_num[s] })
				for (Piece &p : *set)
					p.srv = rgba_srv(dev, p.px.data(), p.w, p.h), std::vector<uint8_t>().swap(p.px);
		g_assets = 3;
	}
	if (g_assets != 3)
		return;
	const float kx = ds.x / 3840.0f, ky = ds.y / 2160.0f;
	const float t = float(GetTickCount64() % 100000) / 1000.0f;
	const float pulse = 0.5f + 0.5f * std::sin(t * 6.2831853f * 1.2f); // 1.2 Hz
	auto img = [&](const Piece &p, float a) {
		if (p.srv)
			dl->AddImage(ImTextureRef(reinterpret_cast<ImTextureID>(p.srv)), ImVec2(p.x0 * kx, p.y0 * ky), ImVec2(p.x1 * kx, p.y1 * ky),
				ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, int(std::clamp(a, 0.0f, 1.0f) * 255)));
	};
	for (int s = 0; s < 2; ++s)
	{
		if (!v.active[s])
			continue; // VS Ghost: the CPU column appears on its turn
		const int size = std::clamp(v.size[s], 1, kMax);
		for (int i = 0; i < size; ++i)
		{
			const Piece &b = g_box[s][i];
			if (i < v.n[s])
				if (ID3D11ShaderResourceView *f = face(dev, s, v.ch[s][i]))
				{
					// cover the box: the face (192 x 200) cropped to the box's shape, centred
					const float bw = b.x1 - b.x0, bh = b.y1 - b.y0, fa = 192.0f / 200.0f, ba = bw / bh;
					ImVec2 uv0(0, 0), uv1(1, 1);
					if (fa > ba)
						uv0.x = (1 - ba / fa) / 2, uv1.x = 1 - uv0.x;
					else
						uv0.y = (1 - fa / ba) / 2, uv1.y = 1 - uv0.y;
					dl->AddImage(ImTextureRef(reinterpret_cast<ImTextureID>(f)), ImVec2(b.x0 * kx, b.y0 * ky), ImVec2(b.x1 * kx, b.y1 * ky), uv0, uv1);
				}
			// the size being chosen: the whole column breathes; picking: the box for the next pick does
			float a = 1.0f;
			if (v.phase[s] == kSize || (v.phase[s] == kPick && i == v.n[s]))
				a = 0.55f + 0.45f * pulse;
			img(b, a);
			img(g_num[s][i], 1.0f);
		}
	}
}

} // namespace teamsel
