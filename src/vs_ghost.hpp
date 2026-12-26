// v2.0 task 2 (2026-12-24): "VS Ghost Opponent" - Offline > VS Ghost Opponent: the player picks a side, their own
// character, a CPU character and the stage, and fights that CPU on VS Battle's own flow (the full VS screen, VS's Stage
// Select and result window; nothing ranked, nothing saved). The CPU side is played by the Ghost AI when the character
// has a Ghost profile, else by the game's own CPU at the game's Arcade difficulty. Included by main.cpp after
// team_vs.hpp (uses offmenu::, tourney::open_side_window, teamsel:: / teamvs:: / gbm:: callbacks, g_vsgo_cpu).
//
// How it is built (feasibility 2026-12-24, the research notes (docs/research) section 20):
//  - The entry's confirm opens "Select Side" - the game's own list window (the Ghost Tournament's options window,
//    tourney::opts kind kSide) over the main menu. With a side chosen the Offline sub-menu's confirm check is answered
//    "confirmed" on VS Battle (offmenu::g_vsgo_launch): VS Battle starts, armed as ours.
//  - VS's Character Select starts with the game's Controller Setup ("Player 1: press the button on your controller", then
//    Player 2): its reset 0x4841E0(select) un-assigns every device (0x3ED170(bindings, class, port, i, j, -1)) and
//    0x47F430(select), called every frame while select +0x159 (VS: each side reads its own controller) is set, assigns
//    the first device that presses to controller 0 and the second to controller 1. Here: every device goes to the
//    player's controller P = their side (the same call), the setup is marked done (select +0 / +1), and the select runs
//    the game's own Practice flow: +0x158 = 1, +0x159 = 0 (both cursors read controller slot 2, which is mapped to
//    controller P), the CPU side's "has a player" flag (+0x4FC) cleared. The game then does the rest itself: the
//    player's pick, then the CPU cursor on the other side driven by the same controller (exe+0x481D5E), B back to the
//    player's pick, and the screen leaves when both have picked. Stage Select reads slot 2 as well.
//  - Controller slot 2 = "the menus' controller": VS maps it to the loser's controller before the result window
//    (exe+0x3FA39F: 0x2BFEE0(map, 2, loser, 0)). While the mode runs every such call maps it to the player's
//    controller (mapset_hook), so the result window, Stage Select and Simple Select are the player's.
//  - The result window's Simple Select (class at exe+0x476780, task 0x478430) stays VS's own two-player screen (+0x641 =
//    1: panel k reads controller slot k and writes player info k + 1, which VS's rematch takes the fighters from). The
//    player's panel has the player's controller already; the CPU's panel gets the player's buttons once the player's
//    panel is decided, B there goes back to the player's panel (simple_filter). (Author's test 2026-12-24: with +0x641
//    = 0 one controller moved both panels at once and the CPU's pick never reached the fight.)
//  - The CPU's picks in Character Select: the select's preview (exe+0x485979 .. 0x485AD9: costume slot, custom costume,
//    character into the side's player info) and its cursor start (0x47FD72) take player info 0 for a side whose CPU
//    cursor runs (+0x4FD) - Practice's dummy. VS's fight is set up from infos 1 / 2 (author's test: the CPU came in
//    another costume than the one picked). Those two lookups get the CPU side's VS info instead (info_hook).
//  - The fight: the CPU side's fighter is held at controller type 1 (main.cpp vsgo_cpu_hold), the Ghost AI gets that
//    side (ai_side); the live CPU level is set from the Arcade difficulty.
//  - The result window is VS's own. VS lets the LOSER drive it: here its input always comes from the player's
//    controller. Its top row reads "Rematch: < Same Stage >" / "< New Stage >" (left / right on that row); New Stage =
//    the scene loop's next battle (flow +0x9A, as VS Team Battle's Next Battle) on a random other stage.
//
// v2.0 task 3 (2026-12-24): "Ghost VS Ghost" - Offline > Ghost VS Ghost runs the same VS Battle flow with the player on the
// left (no Select Side): the player picks the left Ghost's character, then the right one's with the same controller (the
// CPU cursor), then the stage, and watches. Both sides are the mode's (main.cpp g_vsgo_both): a side with a Ghost profile
// is driven by a Ghost (the first Brain / the tournament's second Brain, loaded when the mode is armed), a side without one
// by the game's CPU at the Arcade difficulty; neither Ghost learns. Both sides' player panels stay hidden in Character
// Select. The result window, Simple Select and the way out are VS Ghost Opponent's.
#pragma once

namespace vsgo {

constexpr uintptr_t kSetupReset = 0x4841E0, kSetup = 0x47F430, kMapSet = 0x2BFEE0, kAssign = 0x3ED170, kSimpleTask = 0x478430;
constexpr uintptr_t kInfoFind = 0x3CDA60, kRetPreviewInfo = 0x485995, kRetCursorInfo = 0x47FD77; // (info list, id) and its two CPU-cursor callers
constexpr uintptr_t kRestore = 0x3ED6F0; // (input object [exe+0x34D5B78]): every device back to its default controller - on the way to the main menu
constexpr uintptr_t kInputSys = 0x2C57A0, kDevClass = 0x2C4840, kBindings = 0x2C3130, kSlotMap = 0x2C4880;
constexpr uintptr_t kArcadeDifficulty = 0xA1DC; // game options object: 1 Easy .. 5 Ultra Hard (4 / 5 seen live)
constexpr uintptr_t kAiLevel = 0x34E0488, kAiStrength = 0x34E048C; // the live CPU level 0..4 / strength (the research notes 3.3)

std::atomic<bool> g_armed{ false }; // a side was chosen in the menu: the next VS Battle Character Select is ours
std::atomic<bool> g_run{ false };   // our VS Battle is on (from its Character Select until the main menu)
bool g_spectate = false;            // task 3: Ghost VS Ghost (both sides the mode's; the player on the left only picks)
bool g_gvg_ours = false;            // g_gvg (main.cpp, the second Ghost on) was set by this mode
int g_side = 0;                     // the player's side = their controller (0 left, 1 right)
ULONGLONG g_armed_at = 0;
uintptr_t g_select = 0;             // the Character Select object set up as ours
uintptr_t g_flow = 0, g_window = 0; // the battle flow / our result window (dialog)
bool g_window_want = false, g_new_stage = false;
ULONGLONG g_built_at = 0;
int g_fight_logged = -1;
std::atomic<ULONGLONG> g_seen{ 0 }; // the last time one of the mode's screens / its fight was running
uintptr_t g_simple = 0;             // the result window's Simple Select while it runs
uintptr_t g_select_sig = 0;         // g_select's +0x1E8 (its first clip path, a string in the exe): "this is still that select"
ULONGLONG g_select_reset_at = 0, g_select_tick_at = 0;
ULONGLONG g_simple_mine_at = 0;     // since when the player's panel there is decided (0 = it is not)

template <class F> F fn(uintptr_t rva) { return reinterpret_cast<F>(t7::exe_base() + rva); }
// (the battle type = the Offline sub-menu's cursor: VS Battle from the menu's confirm on; the game mode turns 2 later)
bool in_vs() { return t7::read_global(t7::kBattleType) == t7::kBattleVs && t7::read_global(t7::kGameMode) != t7::kModeOnline; }
bool live() { return g_run && in_vs(); }
int cpu_side() { return live() ? g_spectate ? 2 : 1 - g_side : -1; } // (2 = both sides: Ghost VS Ghost)
const char *mode_name() { return g_spectate ? "Ghost VS Ghost" : "VS Ghost Opponent"; }

void stop(const char *why)
{
	const bool was = g_run.exchange(false), armed = g_armed.exchange(false);
	offmenu::g_vsgo_launch = false;
	g_vsgo_cpu = -1, g_vsgo_both = false, g_select = 0, g_window = 0, g_window_want = false, g_flow = 0, g_simple = 0;
	if (g_gvg_ours)
		g_gvg = false, g_gvg_ours = false;
	if (was || armed)
		logf("vsgo: %s off (%s)", mode_name(), why);
	g_spectate = false;
}

// ---- the menu: Select Side, then VS Battle
void side_done(bool chosen, int side)
{
	if (!chosen)
	{
		offmenu::highlight(offmenu::kVsGhost); // back on the entry
		logf("vsgo: Select Side closed - back to the menu");
		return;
	}
	g_side = side ? 1 : 0;
	g_armed = true, g_armed_at = GetTickCount64();
	offmenu::g_vsgo_launch = true; // the sub-menu's confirm check starts VS Battle
	logf("vsgo: side chosen - %s; VS Battle starts", g_side ? "right" : "left");
}
bool on_menu_confirm()
{
	stop("the entry was confirmed again");
	return tourney::open_side_window(&side_done);
}
bool on_gvg_confirm() // Ghost VS Ghost: armed at once - the player on the left; the second Ghost loads in the background
{
	stop("Ghost VS Ghost confirmed");
	g_side = 0, g_spectate = true;
	g_armed = true, g_armed_at = GetTickCount64();
	g_gvg_load_req = true;
	logf("vsgo: Ghost VS Ghost armed - VS Battle starts (second Ghost %s)", g_brain2 ? "loaded" : "loading");
	return true;
}
// Leaving for the main menu (the result window's last row, the pause menu, B on Character Select: exe+0x3FA4AE, 0x30F672,
// 0x528C34 - each followed by the main menu's scene request) the game gives every device its default controller back
// and maps the controller slots anew: the run ends right there, before that happens (the slots are not ours any more)
using RestoreFn = void(__fastcall *)(uintptr_t);
RestoreFn g_restore_orig = nullptr;
void __fastcall restore_hook(uintptr_t mgr)
{
	if (g_run)
	{
		logf("vsgo: the game gives the controllers back (from exe+0x%llX)", (unsigned long long)(uintptr_t(_ReturnAddress()) - t7::exe_base()));
		stop("leaving for the main menu");
	}
	g_restore_orig(mgr);
}
void on_menu_tick() // once per main-menu frame: back in the menu = the run is over; a start that never came is dropped
{
	const ULONGLONG now = GetTickCount64();
	if (g_run && now - g_seen > 3000) // (a way out the hook above did not see; not while one of the mode's screens ran a moment ago)
	{
		stop("back at the main menu");
		uintptr_t mgr = 0;
		if (g_restore_orig && t7::rd(t7::exe_base() + gbm::kInputObj, mgr) && mgr)
			g_restore_orig(mgr), logf("vsgo: controllers given back (the game's own call)");
	}
	if (g_armed && !offmenu::g_vsgo_launch && now - g_armed_at > 8000)
		stop("VS Battle did not start");
}

// ---- Character Select: the player's controller, the Practice flow
uintptr_t slot_map()
{
	const uintptr_t sys = fn<uintptr_t(__fastcall *)()>(kInputSys)();
	return sys ? fn<uintptr_t(__fastcall *)(uintptr_t)>(kSlotMap)(sys) : 0;
}
using MapSetFn = void(__fastcall *)(uintptr_t, int, int, uint8_t);
MapSetFn g_mapset_orig = nullptr;
// every device (keyboard, pads) drives the player's controller P - the call the game's Controller Setup makes for the
// device that pressed
int assign_devices(int ctrl)
{
	const uintptr_t sys = fn<uintptr_t(__fastcall *)()>(kInputSys)();
	if (!sys)
		return 0;
	int n = 0;
	for (int cls = 0; cls < 2; ++cls)
	{
		const uintptr_t dev = fn<uintptr_t(__fastcall *)(uintptr_t, int)>(kDevClass)(sys, cls);
		uintptr_t vt = 0;
		if (!dev || !t7::rd(dev, vt) || !vt)
			continue;
		auto vcall = [&](size_t off) { uintptr_t f = 0; t7::rd(vt + off, f); return f; };
		const auto ports = reinterpret_cast<uint32_t(__fastcall *)(uintptr_t)>(vcall(0x50));
		const auto subs = reinterpret_cast<uint32_t(__fastcall *)(uintptr_t, uint32_t)>(vcall(0x58));
		const auto parts = reinterpret_cast<uint32_t(__fastcall *)(uintptr_t, uint32_t)>(vcall(0x60));
		if (!ports || !subs || !parts)
			continue;
		// (the loops of the game's own reset, exe+0x484218: class, vtable +0x50 count, +0x58 / +0x60 counts per entry)
		const uint32_t np = std::min<uint32_t>(ports(dev), 256);
		for (uint32_t port = 0; port < np; ++port)
		{
			const uint32_t ns = std::min<uint32_t>(subs(dev, port), 256), nq = std::min<uint32_t>(parts(dev, port), 256);
			for (uint32_t i = 0; i < ns; ++i)
				for (uint32_t j = 0; j < nq; ++j)
				{
					const uintptr_t bind = fn<uintptr_t(__fastcall *)()>(kBindings)();
					if (!bind)
						continue;
					fn<void(__fastcall *)(uintptr_t, uint32_t, uint32_t, uint32_t, uint32_t, int)>(kAssign)(bind, uint32_t(cls), port, i, j, ctrl);
					++n;
				}
		}
	}
	return n;
}
// the select's fields for our mode; true = this select is ours. The sides' player flags (+0x4FC) are set from outside the
// select AFTER its controller reset (its start-up waits for one at exe+0x480B70), so the CPU side's flag is cleared again
// on every call: from each side's display call and from every menu-button read (select_poll).
bool select_setup(uintptr_t obj, const char *from)
{
	if (!obj || !(g_armed || g_run) || !in_vs())
		return false;
	g_seen = GetTickCount64();
	// VS's own select: the first one asks for the Controller Setup (+0x169); coming back to it from the result window
	// ("Character Select") it does not (+0x169 = 0 - author's test 2026-12-24: both cursors came up, the right one dead)
	uint8_t vs_setup = 0;
	if (!t7::rd(obj + 0x169, vs_setup) || (!vs_setup && !g_run))
		return false;
	g_select_tick_at = g_seen;
	const int cpu = 1 - g_side;
	uint8_t m[2] = {}, done[2] = {}, has = 0, cpu_started = 0;
	t7::safe_copy(m, obj + 0x158, 2), t7::safe_copy(done, obj, 2);
	t7::rd(obj + 0x4FC + cpu * 0x440, has), t7::rd(obj + 0x4FD + cpu * 0x440, cpu_started);
	const bool fresh = obj != g_select || !g_run || (vs_setup && (!done[0] || !done[1]));
	if (fresh)
	{
		const int n = assign_devices(g_side);
		if (const uintptr_t map = slot_map(); map && g_mapset_orig)
			g_mapset_orig(map, 2, g_side, 0); // the menus' slot (Character Select's Practice flow, Stage Select)
		if (vs_setup)
			*reinterpret_cast<volatile uint8_t *>(obj) = 1, *reinterpret_cast<volatile uint8_t *>(obj + 1) = 1; // the Controller Setup: both done
		g_select = obj, g_select_reset_at = GetTickCount64();
		t7::rd(obj + 0x1E8, g_select_sig);
		if (!g_run.exchange(true))
			g_armed = false;
		g_vsgo_cpu = cpu;
		if (g_spectate)
			g_vsgo_both = true, g_gvg = true, g_gvg_ours = true;
		logf("vsgo: %s - Character Select set up (%s) - the player on the %s (controller %d, %d device entries), CPU on the %s; mode bytes were "
			"%d / %d, CPU side player flag %d / cursor started %d%s", mode_name(), from, g_side ? "right" : "left", g_side, n, cpu ? "right" : "left", m[0],
			m[1], has, cpu_started,
			vs_setup ? "" : " (back from the result window: no Controller Setup)");
	}
	if (m[0] != 1)
		*reinterpret_cast<volatile uint8_t *>(obj + 0x158) = 1; // as Practice: the other side is picked after the player's
	if (m[1] != 0)
		*reinterpret_cast<volatile uint8_t *>(obj + 0x159) = 0; // not VS's "each side reads its own controller"
	if (has && !cpu_started) // the CPU side has no player: the game starts its cursor after the player's pick (+0x4FD)
		*reinterpret_cast<volatile uint8_t *>(obj + 0x4FC + cpu * 0x440) = 0;
	return true;
}
using SelFn = void(__fastcall *)(uintptr_t);
SelFn g_reset_orig = nullptr, g_setup_orig = nullptr;
void __fastcall reset_hook(uintptr_t obj)
{
	g_reset_orig(obj);
	if (g_select == obj)
		g_select = 0; // (the game un-assigned every device: ours again)
	select_setup(obj, "the controller reset");
}
void __fastcall setup_hook(uintptr_t obj)
{
	if (select_setup(obj, "the Controller Setup")) // no "press the button on your controller" prompts
		return;
	g_setup_orig(obj);
}
// before each side's display call (team_select.hpp's hook): whatever the game set after its reset is put right again; the
// CPU's side is not drawn (big portrait, name) before its cursor has started (author's test 2026-12-24, CPU on the left:
// the left side was processed for one frame with its player flag still set and showed its last character's portrait)
bool select_tick(uintptr_t obj, int side)
{
	if ((side != 0 && side != 1) || !select_setup(obj, "the first update") || side != 1 - g_side)
		return false;
	uint8_t cpu_started = 0;
	t7::rd(obj + 0x4FD + side * 0x440, cpu_started);
	return !cpu_started;
}
// the CPU's picks go to the CPU side's VS player info (1 / 2), not to Practice's info 0 (see the header)
using InfoFn = uintptr_t(__fastcall *)(uintptr_t, int);
InfoFn g_info_orig = nullptr;
uintptr_t __fastcall info_hook(uintptr_t list, int id)
{
	if (id == 0 && g_run)
	{
		const uintptr_t ra = uintptr_t(_ReturnAddress()) - t7::exe_base();
		if ((ra == kRetPreviewInfo || ra == kRetCursorInfo) && g_select && live())
		{
			id = 2 - g_side; // the CPU's side 1 - g_side -> info id side + 1
			static int logged = 0;
			if (logged < 6)
				++logged, logf("vsgo: the CPU cursor's player info - id %d (the CPU side's VS info) for the select's %s", id,
					ra == kRetPreviewInfo ? "preview" : "cursor start");
		}
	}
	return g_info_orig(list, id);
}
// the menus' slot stays on the player's controller while the mode runs (VS maps it to controller 1, other code to 0)
void __fastcall mapset_hook(uintptr_t map, int slot, int ctrl, uint8_t swap)
{
	if (slot == 2 && (g_armed || g_run) && in_vs() && ctrl != g_side)
	{
		static int logged = 0;
		if (logged < 24)
			++logged, logf("vsgo: menu controller slot - controller %d asked (from exe+0x%llX), the player's (%d) set", ctrl,
				(unsigned long long)(uintptr_t(_ReturnAddress()) - t7::exe_base()), g_side);
		ctrl = g_side;
	}
	g_mapset_orig(map, slot, ctrl, swap);
}

// ---- the result window's Simple Select: the player's panel first, then the CPU's - both with the player's controller.
// VS's screen: panel k (obj +0x688 + k * 0x378; +0x256 = 1 once decided) reads controller slot k with 0x3ED510 / 0x3ED5F0
// from the class's own code (exe+0x478AF6 / 0x478B0D in its loop, 0x479CB2 .. 0x479DCF in the panel input).
constexpr uintptr_t kSimpleLo = 0x476000, kSimpleHi = 0x47E090; // the class's code
constexpr ULONGLONG kSimpleHold = 250;                          // ms a panel's decision settles before the other panel listens
using TaskFn = void(__fastcall *)(uintptr_t, uintptr_t);
TaskFn g_simple_orig = nullptr;
void __fastcall simple_hook(uintptr_t obj, uintptr_t ctx)
{
	const bool ours = obj && live();
	if (ours)
	{
		uint8_t f[4] = {};
		t7::safe_copy(f, obj + 0x640, 4);
		g_simple = obj, g_simple_mine_at = 0, g_seen = GetTickCount64();
		logf("vsgo: Simple Select %p - the player's panel (%s) first, then the CPU's (flags %d %d %d %d)", (void *)obj, g_side ? "right" : "left",
			f[0], f[1], f[2], f[3]);
	}
	g_simple_orig(obj, ctx);
	if (ours && g_simple == obj)
	{
		// backed out (+0x670): the game builds the result window again - ours; else no window comes before the next fight
		uint8_t cancelled = 0;
		t7::rd(obj + 0x670, cancelled);
		g_simple = 0, g_window_want = cancelled != 0;
		logf("vsgo: Simple Select %s", cancelled ? "backed out - the result window comes back" : "done");
	}
}
void simple_filter(uintptr_t ra, uintptr_t mgr, int slot, uint32_t *out, bool trig)
{
	// any menu read while our Character Select is up (its start-up, or it ran a moment ago - and it is still that object):
	// the CPU side's player flag, before the select's own frame loop meets it
	if (const uintptr_t sel = g_select; sel && g_run)
	{
		const ULONGLONG now = GetTickCount64();
		uintptr_t sig = 0;
		uint8_t has = 0, started = 0;
		const uintptr_t side = sel + (1 - g_side) * 0x440;
		if ((now - g_select_reset_at < 5000 || now - g_select_tick_at < 300) && g_select_sig && t7::rd(sel + 0x1E8, sig) && sig == g_select_sig &&
			t7::rd(side + 0x4FC, has) && has && t7::rd(side + 0x4FD, started) && !started && live())
			*reinterpret_cast<volatile uint8_t *>(side + 0x4FC) = 0;
	}
	const uintptr_t obj = g_simple;
	if (!obj || !out || ra < kSimpleLo || ra >= kSimpleHi || slot < 0 || slot > 1 || !live())
		return;
	const ULONGLONG now = GetTickCount64();
	g_seen = now;
	uint8_t mine = 0, theirs = 0;
	if (!t7::rd(obj + 0x688 + g_side * 0x378 + 0x256, mine) || !t7::rd(obj + 0x688 + (1 - g_side) * 0x378 + 0x256, theirs))
		return;
	const bool me_done = mine == 1, cpu_done = theirs == 1;
	static bool was_done = false;
	static ULONGLONG undone_at = 0;
	if (me_done && !g_simple_mine_at)
		g_simple_mine_at = now, logf("vsgo: Simple Select - the player's panel is decided, the CPU's panel takes the controller");
	else if (!me_done && g_simple_mine_at)
		g_simple_mine_at = 0, undone_at = now, logf("vsgo: Simple Select - back on the player's panel");
	if (cpu_done != was_done)
		was_done = cpu_done, logf("vsgo: Simple Select - the CPU's panel %s", cpu_done ? "is decided" : "is open again");
	const uint32_t cancel = teamsel::cancel_bit(), confirm = cancel == 0x2000u ? 0x1000u : 0x2000u;
	if (slot == g_side) // the player's own panel: after its decision only B (back to it) - and nothing once both are decided
	{
		if (me_done)
			*out = cpu_done ? 0 : (*out & cancel);
		else if (now - undone_at < kSimpleHold)
			*out &= ~(cancel | confirm); // the B that brought it back does not also leave the screen
		return;
	}
	// the CPU's panel: the player's buttons once the player's panel has settled; B stays with the player's panel
	uint32_t pad = 0;
	const auto read = trig ? gbm::g_menu_trig_orig : gbm::g_menu_rep_orig;
	if (me_done && !cpu_done && now - g_simple_mine_at >= kSimpleHold && read)
		read(mgr, &pad, g_side), pad &= ~cancel;
	*out = pad;
}

// ---- the fight: the CPU's level (called for the CPU side's fighter every frame, main.cpp vsgo_cpu_hold)
void fight_tick(uintptr_t)
{
	static const int kStrength[5] = { 0, 5, 10, 17, 19 };
	g_seen = GetTickCount64();
	uintptr_t opt = 0;
	int32_t diff = -1;
	if (!t7::rd(t7::exe_base() + gbm::kOptionsObj, opt) || !opt || !t7::rd(opt + kArcadeDifficulty, diff))
		return;
	const int level = std::clamp(int(diff) - 1, 0, 4);
	const int was_level = t7::read_global(kAiLevel), was_str = t7::read_global(kAiStrength);
	// what the game itself had: the values met on the first frame after a pause of this tick (a new fight's loading)
	static ULONGLONG last = 0;
	static int found_level = -1, found_str = -1;
	const ULONGLONG now = GetTickCount64();
	if (now - last > 1500)
	{
		found_level = was_level, found_str = was_str, g_fight_logged = -1;
		// a fight (re)starts: no result window is pending any more (author's test 2 2026-12-24, log: after a finished Simple
		// Select the next window built - the pause menu - was taken for the result window)
		g_window_want = false, g_window = 0;
	}
	last = now;
	// the level only (author's test 2, log: a fresh VS start had level 4 with Ultra Hard and strength 9 - a value the Practice
	// table 0 / 5 / 10 / 17 / 19 does not hold; the strength is the game's own business)
	(void)kStrength;
	if (was_level != level)
		*reinterpret_cast<volatile int32_t *>(t7::exe_base() + kAiLevel) = level;
	if (g_fight_logged < 0 && t7::read_global(0x34CD4E0 + 0x14) == 4)
		g_fight_logged = 1, logf("vsgo: fight (%s) - CPU side P%d, Arcade difficulty %d -> CPU level %d (the game had level %d / strength %d when the fight "
			"loaded, %d / %d now)", mode_name(), 2 - g_side, diff, level, found_level, found_str, was_level, was_str);
}

// ---- the result window (VS's own): the player's controller, "Rematch: < Same Stage / New Stage >"
uintptr_t wrapper(uintptr_t dlg) { uintptr_t w = 0; return dlg && t7::rd(dlg + 0x88, w) ? w : 0; }
void label(uintptr_t w)
{
	static std::string text;
	text = g_new_stage ? "Rematch:   &lt;  New Stage  &gt;" : "Rematch:   &lt;  Same Stage  &gt;";
	gbm::GVal a[2];
	a[0].type = 6, a[0].data = uint64_t(uintptr_t(text.c_str()));
	a[1].type = 5;
	const std::string path = gbm::big_path(0) + ".DT_Button_L_mc.SetHtmlText";
	gb::fn<uintptr_t(__fastcall *)(uintptr_t, const char *, gbm::GVal *, int)>(gbm::kInvoke)(w, path.c_str(), a, 2);
}
void on_result(uintptr_t flow) // the result handler starts: the next window built is the result window
{
	if (!live())
		return;
	g_flow = flow, g_window_want = true, g_window = 0, g_new_stage = false;
	logf("vsgo: fight over (rounds P1 %d - P2 %d) - the result window is the player's", t7::read_global(0x34CD4E0 + 0x20),
		t7::read_global(0x34CD4E0 + 0x110));
}
void (*g_prev_seen)(uintptr_t) = nullptr;
void on_dialog_built(uintptr_t dlg)
{
	if (g_prev_seen)
		g_prev_seen(dlg);
	if (!live())
		return;
	if (g_window_want)
		g_window_want = false, g_window = dlg, g_built_at = GetTickCount64(), logf("vsgo: result window %p", (void *)dlg);
	if (dlg == g_window)
		if (const uintptr_t w = wrapper(dlg))
			label(w);
	g_seen = GetTickCount64();
}
void (*g_prev_cursor)(uintptr_t, int) = nullptr;
void on_cursor(uintptr_t dlg, int idx)
{
	if (g_prev_cursor)
		g_prev_cursor(dlg, idx);
	if (dlg && dlg == g_window && live())
		if (const uintptr_t w = wrapper(dlg))
			label(w); // (the game rewrites its button texts on a cursor move)
}
void (*g_prev_tick)(uintptr_t) = nullptr;
void on_dialog_tick(uintptr_t dlg)
{
	if (g_prev_tick)
		g_prev_tick(dlg);
	if (dlg && dlg == g_window && live())
		g_seen = GetTickCount64();
	// the game writes its own button texts right after the build (team_vs.hpp): ours again for the window's first second
	if (dlg && dlg == g_window && live() && GetTickCount64() - g_built_at < 1000)
		if (const uintptr_t w = wrapper(dlg))
			label(w);
}
// the window's menu buttons (already the player's: slot 2): left / right on the top row flips Same Stage / New Stage
void on_dialog_input(uintptr_t dlg, uint32_t *out, bool trig)
{
	if (!out || !dlg || dlg != g_window || !live())
		return;
	int32_t row = -1; // the window's cursor = +0xE4 (its mover 0x2C42D0 at exe+0x49D28B; author's test 2026-12-24: +0xB4 is not it)
	if (!t7::rd(dlg + 0xE4, row) || row != 0)
		return;
	if (trig && (*out & (gbm::kInLeft | gbm::kInRight)))
	{
		g_new_stage = !g_new_stage;
		gbm::ui_sound(0x111);
		if (const uintptr_t w = wrapper(dlg))
			label(w);
	}
	*out &= ~(gbm::kInLeft | gbm::kInRight);
}
// Rematch on a new stage: a random other stage into the fight settings and both player infos, then the scene loop's next
// battle (flow +0x9A; team_vs.hpp next_battle_fast) - a full load with the VS screen
bool new_stage_rematch()
{
	const uintptr_t cfg = gb::battle_cfg();
	if (!g_flow || !cfg)
		return false;
	int32_t cur = -1;
	t7::rd(cfg + gb::kCfgStage, cur);
	int pick = gb::random_stage(cur, t7::read_global(t7::kStageId));
	int id = csf::fight_stage(pick, "VS Ghost Opponent"); // (a Custom Slot's own id -> the id for the game)
	if (id < 0)
		pick = gb::kStages[gb::g_rng() % std::size(gb::kStages)], id = csf::fight_stage(pick, "VS Ghost Opponent");
	gb::fn<void(__fastcall *)(uintptr_t, int)>(gb::kFnCfgSetStage)(cfg, id);
	for (int side = 0; side < 2; ++side)
		if (const uintptr_t info = teamvs::info_of(side))
			gb::fn<void(__fastcall *)(uintptr_t, int)>(gb::kFnInfoSetStage)(info, id);
	*reinterpret_cast<volatile uint8_t *>(g_flow + 0x9A) = 1;
	logf("vsgo: Rematch on a new stage - stage %d (was %d), the scene loop's next battle", pick, cur);
	return true;
}
// B on Character Select (author's clean-install test 2026-12-25, both modes): the mode runs the select the Practice way (+0x159 = 0),
// so its back function 0x4872E0 took Practice's route - "chasel_msg_037" (Return to side selection?) and Yes = scene 4 (Character
// Select: VS's select only started over). While the mode runs it takes VS Battle's own route: the game's "chasel_msg_036" (Return to
// main menu?) and Yes = scene 1 (the main menu). Picked out by the calls' return addresses inside 0x4872E0.
constexpr uintptr_t kDlgKeyA = 0x2A1AC0, kDlgKeyB = 0x2A19B0, kRetKeyA = 0x48741B, kRetKeyB = 0x487426, kRetBackScene = 0x4874B1;
using DlgKeyFn = uintptr_t(__fastcall *)(uintptr_t, const char *);
DlgKeyFn g_keya_orig = nullptr, g_keyb_orig = nullptr;
const char *back_key(const char *key, bool mine) // mine = called from 0x4872E0's dialog
{
	return mine && key && live() && !strcmp(key, "chasel_msg_037") ? "chasel_msg_036" : key;
}
uintptr_t __fastcall keya_hook(uintptr_t h, const char *key)
{
	const bool mine = uintptr_t(_ReturnAddress()) - t7::exe_base() == kRetKeyA;
	return g_keya_orig(h, back_key(key, mine));
}
uintptr_t __fastcall keyb_hook(uintptr_t h, const char *key)
{
	const bool mine = uintptr_t(_ReturnAddress()) - t7::exe_base() == kRetKeyB;
	const char *k = back_key(key, mine);
	if (k != key)
		logf("vsgo: B on Character Select - \"Return to main menu?\" (VS Battle's own question)");
	return g_keyb_orig(h, k);
}
int scene_fix(int code, uintptr_t ra)
{
	if (ra != kRetBackScene || code != 4 || !live())
		return code;
	logf("vsgo: Character Select left with Yes - the main menu (scene 4 -> 1)");
	return 1;
}

int on_answer(int r) // the result window's answer: 0 Rematch, 1 Simple Select, 2 Stage Select, 3 Character Select, else Main Menu
{
	if (!live() || !g_window)
		return r;
	g_window = 0;
	logf("vsgo: result window answer %d%s", r, r == 0 ? g_new_stage ? " (Rematch: New Stage)" : " (Rematch: Same Stage)" : "");
	if (r == teamvs::kAnsRematch && g_new_stage && !new_stage_rematch())
		logf("vsgo: no battle flow / settings - the rematch stays on the same stage");
	if (r == 1)
		g_new_stage = false; // Simple Select (simple_hook: backed out there, the game builds the result window again)
	return r; // (Return to Main Menu: the run ends when the game gives the controllers back, restore_hook)
}

// ---- the player's own Controller Setup (2026-12-26, author + a player: LT = 1+2+3+4 and RT = Rage Art did nothing here).
// The save keeps the Controller Setup three times per controller (profile +0x9DF8, [controller * 8 + kind] * 0x3C): kind 0 = the
// one-player modes, 1 / 2 = VS Battle's player 1 / 2. VS's flow applies 1 and 2 when it starts (0x3E6880), so the player got
// VS's set (the game's default unless changed inside VS). In our mode the player's controller gets the one-player set (that of
// controller 0, the one every one-player mode uses), and the Controller Setup screen shows and changes that set for them.
// VS's own sets are neither used nor changed; the main menu's scene applies the one-player set again by itself (0x3E8672).
constexpr uintptr_t kSetApply = 0x2AE310, kSetLoad = 0x491590, kSetSave = 0x491E20, kPlayerInfos = 0x3D65E0, kPlayerOfSide = 0x3D66E0;
constexpr uintptr_t kSetTable = 0x9DF8, kSetFlag = 0x10198, kInfoFlag = 0xC1E0; // the flag: one byte per kind, copied to the player's info
bool own_setup(int ctrl, int kind) { return (g_armed || g_run) && !g_spectate && ctrl == g_side && (kind == 1 || kind == 2); }
using SetApplyFn = void(__fastcall *)(uintptr_t, int, int);
using SetLoadFn = int(__fastcall *)(uintptr_t, int, int, uint32_t);
using SetSaveFn = void(__fastcall *)(uintptr_t, int, int, uint32_t, int);
SetApplyFn g_set_apply_orig = nullptr;
SetLoadFn g_set_load_orig = nullptr;
SetSaveFn g_set_save_orig = nullptr;
void __fastcall set_apply_hook(uintptr_t table, int kind, int ctrl)
{
	if (!table || !own_setup(ctrl, kind))
		return g_set_apply_orig(table, kind, ctrl);
	// the function reads table[ctrl * 8 + kind]: moved so that this is entry 0
	g_set_apply_orig(table - uintptr_t(ctrl * 8 + kind) * 0x3C, kind, ctrl);
	uint8_t flag = 0;
	fn<uintptr_t(__fastcall *)()>(kPlayerInfos)();
	const uintptr_t info = fn<uintptr_t(__fastcall *)(uintptr_t, int)>(kPlayerOfSide)(0, ctrl);
	if (info && t7::rd(table - kSetTable + kSetFlag, flag))
		*reinterpret_cast<volatile uint8_t *>(info + kInfoFlag) = flag;
	int32_t type = -1, vs = -1;
	t7::rd(table, type), t7::rd(table + uintptr_t(ctrl * 8 + kind) * 0x3C, vs);
	logf("vsgo: the player's one-player Controller Setup (type %d) on controller %d, not VS Battle's (type %d)", type, ctrl, vs);
}
int __fastcall set_load_hook(uintptr_t screen, int ctrl, int kind, uint32_t field)
{
	const bool own = own_setup(ctrl, kind);
	return g_set_load_orig(screen, own ? 0 : ctrl, own ? 0 : kind, field);
}
void __fastcall set_save_hook(uintptr_t screen, int ctrl, int kind, uint32_t field, int value)
{
	const bool own = own_setup(ctrl, kind);
	if (own && field == 0)
		logf("vsgo: Controller Setup changed - kept as the player's one-player setup (type %d)", value);
	g_set_save_orig(screen, own ? 0 : ctrl, own ? 0 : kind, field, value);
}
void install_setup()
{
	static const uint8_t pa[] = { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x41, 0x56, 0x41, 0x57 },
		ps[] = { 0x44, 0x89, 0x4C, 0x24, 0x20, 0x44, 0x89, 0x44, 0x24, 0x18, 0x89, 0x54, 0x24, 0x10, 0x48, 0x89, 0x4C, 0x24, 0x08, 0x48 };
	void *a = reinterpret_cast<void *>(t7::exe_base() + kSetApply), *l = reinterpret_cast<void *>(t7::exe_base() + kSetLoad),
		 *s = reinterpret_cast<void *>(t7::exe_base() + kSetSave);
	const bool ok = !coex::cmp(a, pa, sizeof pa) && !coex::cmp(l, ps, sizeof ps) && !coex::cmp(s, ps, sizeof ps) &&
		MH_CreateHook(a, reinterpret_cast<void *>(&set_apply_hook), reinterpret_cast<void **>(&g_set_apply_orig)) == MH_OK &&
		MH_CreateHook(l, reinterpret_cast<void *>(&set_load_hook), reinterpret_cast<void **>(&g_set_load_orig)) == MH_OK &&
		MH_CreateHook(s, reinterpret_cast<void *>(&set_save_hook), reinterpret_cast<void **>(&g_set_save_orig)) == MH_OK &&
		MH_EnableHook(a) == MH_OK && MH_EnableHook(l) == MH_OK && MH_EnableHook(s) == MH_OK;
	logf("vsgo: the player's own Controller Setup in VS Ghost Opponent %s", ok ? "ready" : "OFF (unexpected code)");
}

void install()
{
	struct H { uintptr_t rva; std::vector<uint8_t> pro; void *hook; void **orig; };
	const H hs[] = {
		{ kSetupReset, { 0x48, 0x8B, 0xC4, 0x41, 0x55, 0x48, 0x83, 0xEC, 0x50, 0x80, 0xB9, 0x69, 0x01 }, (void *)&reset_hook, (void **)&g_reset_orig },
		{ kSetup, { 0x48, 0x8B, 0xC4, 0x57, 0x48, 0x83, 0xEC, 0x60, 0x80, 0xB9, 0x69, 0x01 }, (void *)&setup_hook, (void **)&g_setup_orig },
		{ kMapSet, { 0x48, 0x89, 0x6C, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x20 }, (void *)&mapset_hook, (void **)&g_mapset_orig },
		{ kInfoFind, { 0x48, 0x8B, 0x01, 0x4C, 0x8B, 0x41, 0x08, 0x49, 0x3B, 0xC0 }, (void *)&info_hook, (void **)&g_info_orig },
		{ kRestore, { 0x48, 0x89, 0x4C, 0x24, 0x08, 0x41, 0x55, 0x48, 0x83, 0xEC, 0x60 }, (void *)&restore_hook, (void **)&g_restore_orig },
		{ kSimpleTask, { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x50 },
			(void *)&simple_hook, (void **)&g_simple_orig },
	};
	static const uint8_t kAssignPro[] = { 0x40, 0x53, 0x55, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0xDA };
	bool ok = jbx::g_active && !coex::cmp(reinterpret_cast<void *>(t7::exe_base() + kAssign), kAssignPro, sizeof kAssignPro);
	for (const H &h : hs)
		ok = ok && !coex::cmp(reinterpret_cast<void *>(t7::exe_base() + h.rva), h.pro.data(), h.pro.size());
	for (const H &h : hs)
		ok = ok && MH_CreateHook(reinterpret_cast<void *>(t7::exe_base() + h.rva), h.hook, h.orig) == MH_OK;
	for (const H &h : hs)
		ok = ok && MH_EnableHook(reinterpret_cast<void *>(t7::exe_base() + h.rva)) == MH_OK;
	if (ok)
	{
		install_setup();
		offmenu::g_on_vs_ghost = &on_menu_confirm;
		offmenu::g_on_gvg = &on_gvg_confirm;
		offmenu::g_vsgo_off = [] { stop("another Offline entry was confirmed"); };
		offmenu::g_vsgo_menu_tick = &on_menu_tick;
		teamsel::g_pre_side = &select_tick;
		teamsel::g_cpu_side_ext = &cpu_side;
		teamvs::g_other_result = &on_result;
		teamvs::g_other_answer = &on_answer;
		g_prev_seen = gbm::g_ext_seen, gbm::g_ext_seen = &on_dialog_built;
		g_prev_cursor = gbm::g_ext_cursor, gbm::g_ext_cursor = &on_cursor;
		g_prev_tick = gbm::g_ext_tick, gbm::g_ext_tick = &on_dialog_tick;
		gbm::g_ext_in = &on_dialog_input;
		gbm::g_slot_filter = &simple_filter;
		// Simple Select: no Mokujin in a Ghost's panel (the CPU's / both in Ghost VS Ghost); the CPU panel reads the player's buttons
		gbm::g_ss_hide_panels = [](uintptr_t obj) -> int { return obj && obj == g_simple && live() ? (g_spectate ? 3 : 1 << (1 - g_side)) : -1; };
		gbm::g_ss_slot_of = [](uintptr_t obj, int, int slot) -> int { return obj && obj == g_simple && live() ? g_side : slot; };
		g_vsgo_fight_tick = &fight_tick;
		g_vsgo_cfg_char = [](int side) -> int {
			int32_t ch = -1;
			const uintptr_t cfg = gb::battle_cfg();
			return cfg && t7::rd(cfg + gb::kCfgChar + uintptr_t(side & 1) * 0x460, ch) && ch >= 0 && ch < 256 ? int(ch) : -1;
		};
	}
	logf("vsgo: VS Ghost Opponent + Ghost VS Ghost %s", ok ? "ready" : "OFF (unexpected code, or the menu extensions are off)");
	if (!ok)
		return;
	// the way out of Character Select (above); without it B there keeps the game's Practice question
	static const uint8_t pa[] = { 0x48, 0x8B, 0x49, 0x20, 0xE9 }, pb[] = { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x50, 0x48, 0x8B, 0x05 };
	void *a = reinterpret_cast<void *>(t7::exe_base() + kDlgKeyA), *b = reinterpret_cast<void *>(t7::exe_base() + kDlgKeyB);
	const bool back = !coex::cmp(a, pa, sizeof pa) && !coex::cmp(b, pb, sizeof pb) &&
		MH_CreateHook(a, reinterpret_cast<void *>(&keya_hook), reinterpret_cast<void **>(&g_keya_orig)) == MH_OK &&
		MH_CreateHook(b, reinterpret_cast<void *>(&keyb_hook), reinterpret_cast<void **>(&g_keyb_orig)) == MH_OK &&
		MH_EnableHook(a) == MH_OK && MH_EnableHook(b) == MH_OK;
	if (back)
		gbm::g_scene_fix = &scene_fix;
	logf("vsgo: B on Character Select %s", back ? "asks \"Return to main menu?\"" : "keeps the game's own question (unexpected code)");
}

} // namespace vsgo
