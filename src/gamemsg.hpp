// v2.0 W7 (2026-12-13): reload the round messages' movie (SW_UI_GameMessage: "Round 1", "Fight!", "K.O." ...) while the
// game runs, so a lifebar / HUD that replaces its pictures (T4 Reborn HUD X) shows them without a restart.
//
// How the game has it (static, the research notes (docs/research) 15.8): the HUD object [exe+0x34D6630] (made once by 0x4B87F0) runs an
// endless task 0x4B88A0: it loads the movie once - 0x4D9190(movie manager [0x34D67D8], task, path, 1, 0, 0), which
// waits (fiber yields) until the manager has made it - hides its 11 banner clips, then loops: show / hide the movie,
// watch the current banner, wait one frame (0x5463D0(task, 1), returning to 0x4B8AB0). Other code shows a banner with
// 0x4B8C20(obj, kind, arg) and hides one with 0x4B8AF0(obj, kind); both use the movie at obj + 0x20. Freeing it (the
// object's own destructor 0x4B8850): 0x459550(movie, 0), 0x452AC0(movie), 0x4DA630(manager, movie) (= "not in use";
// the manager drops the entry later). A package still in memory is used again without a file being read, so the old
// movie must be collected (UWorld::ForceGarbageCollection, as csf's "same level files" path) before the new load.
//
// The reload runs INSIDE the movie's own task, from its one-frame wait (ghostbattle.hpp waitf_hook calls loop_wait):
// the task's loop is suspended meanwhile, and the show / hide calls of other code are skipped (hooks below) - so the old
// pointer is never used after it was freed. It waits for a quiet moment: no banner (obj + 0x28 == -1) and the movie
// hidden (obj + 0x2F == 0).
#pragma once
namespace gmsg
{
constexpr uintptr_t kObj = 0x34D6630, kMgr = 0x34D67D8, kLoad = 0x4D9190, kRelease = 0x4DA630, kMovieVis = 0x459550,
	kStop = 0x452AC0, kClipVis = 0x458AD0, kHide = 0x4B8AF0, kShow = 0x4B8C20, kPath = 0x2829290, kGameMode = 0x34CE030,
	kForceGc = 0x156FA10;
std::atomic<int> g_req{ 0 };       // a reload is wanted
std::atomic<bool> g_busy{ false }; // the movie is being reloaded (obj + 0x20 must not be used)
std::atomic<int> g_count{ 0 };     // reloads done this session
bool g_ready = false;

using HideFn = void(__fastcall *)(uintptr_t, int);
using ShowFn = void(__fastcall *)(uintptr_t, int, int);
HideFn g_hide_orig = nullptr;
ShowFn g_show_orig = nullptr;
void __fastcall hide_hook(uintptr_t obj, int kind)
{
	if (!g_busy.load(std::memory_order_relaxed))
		g_hide_orig(obj, kind);
}
void __fastcall show_hook(uintptr_t obj, int kind, int arg)
{
	if (g_busy.load(std::memory_order_relaxed))
		return logf("gmsg: banner %d skipped (the round messages are being reloaded)", kind);
	g_show_orig(obj, kind, arg);
}

// a reload at the next quiet moment (any thread)
void request()
{
	if (!g_ready)
		return void(logf("gmsg: reload asked, but the reload is not available (unexpected code)"));
	uintptr_t obj = 0, mv = 0;
	if (!t7::rd(t7::exe_base() + kObj, obj) || !obj || !t7::rd(obj + 0x20, mv) || !mv)
		return void(logf("gmsg: the round messages are not loaded yet - nothing to reload (they load with the new files)"));
	g_req = 1;
	logf("gmsg: reload of the round messages asked");
}

bool listed(uintptr_t w) // the movie manager still has an entry for this movie
{
	uint64_t mgr = 0, b = 0, e = 0;
	if (!t7::rd(t7::exe_base() + kMgr, mgr) || !mgr || !t7::rd(uintptr_t(mgr) + 0x28, b) || !t7::rd(uintptr_t(mgr) + 0x30, e) || e < b ||
		e - b > 8 * 512)
		return false;
	for (uint64_t p = b; p < e; p += 8)
	{
		uint64_t ent = 0, lw = 0;
		if (t7::rd(uintptr_t(p), ent) && ent && t7::rd(uintptr_t(ent) + 0x28, lw) && lw == w)
			return true;
	}
	return false;
}

// game thread, the movie task's one-frame wait (ghostbattle.hpp waitf_hook, return address 0x4B8AB0)
void loop_wait(uintptr_t task)
{
	if (!g_req.load(std::memory_order_relaxed))
		return;
	const uintptr_t base = t7::exe_base();
	uintptr_t obj = 0, old = 0, mgr = 0;
	int32_t banner = 0;
	uint8_t shown = 1;
	if (!t7::rd(base + kObj, obj) || !obj || !t7::rd(obj + 0x20, old) || !old || !t7::rd(base + kMgr, mgr) || !mgr)
		return;
	if (!t7::rd(obj + 0x28, banner) || banner != -1 || !t7::rd(obj + 0x2F, shown) || shown)
		return; // a banner is on: later
	g_req = 0;
	g_busy = true;
	const ULONGLONG t0 = GetTickCount64();
	auto wait = [&](int n) { gb::g_waitf_orig(task, n); };
	// 1. free the old movie, as the object's destructor does
	reinterpret_cast<void(__fastcall *)(uintptr_t, uint8_t)>(base + kMovieVis)(old, 0);
	reinterpret_cast<void(__fastcall *)(uintptr_t)>(base + kStop)(old);
	reinterpret_cast<void(__fastcall *)(uintptr_t, uintptr_t)>(base + kRelease)(mgr, old);
	int dropped = -1;
	for (int f = 1; f <= 300; ++f)
	{
		wait(1);
		if (!listed(old))
		{
			dropped = f;
			break;
		}
	}
	// 2. collect it (twice: a package may only be purged a frame or two after its owner went)
	int took[2] = { -1, -1 };
	for (int pass = 0; pass < 2; ++pass)
	{
		wait(2);
		uint64_t gm = 0, vt = 0, fn = 0;
		if (!t7::rd(base + kGameMode, gm) || !gm || !t7::rd(uintptr_t(gm), vt) || !vt || !t7::rd(uintptr_t(vt) + 0x118, fn) || !fn)
			break;
		const uintptr_t world = reinterpret_cast<uintptr_t(__fastcall *)(uintptr_t)>(uintptr_t(fn))(uintptr_t(gm));
		if (!world)
			break;
		reinterpret_cast<void(__fastcall *)(uintptr_t, uint8_t)>(base + kForceGc)(world, 1);
		for (int f = 1; f <= 240; ++f)
		{
			wait(1);
			uint8_t asked = 1;
			if (!t7::rd(world + 0x844, asked) || !asked)
			{
				took[pass] = f;
				break;
			}
		}
	}
	// 3. load it again (waits until the manager has made it) and set it up as the task does
	const uintptr_t nw = reinterpret_cast<uintptr_t(__fastcall *)(uintptr_t, uintptr_t, const char *, int, uint8_t, int)>(base + kLoad)(
		mgr, task, reinterpret_cast<const char *>(base + kPath), 1, 0, 0);
	if (!nw)
	{
		// never seen: the banners stay off for this session rather than touching the freed movie
		*reinterpret_cast<volatile uint8_t *>(obj + 0x2E) = 0;
		return void(logf("gmsg: the round messages could not be loaded again - banners off until the game restarts"));
	}
	*reinterpret_cast<volatile uintptr_t *>(obj + 0x20) = nw;
	static const char *clips[] = { "Round_mc", "ReadyFight_mc", "TimeUp_mc", "KO_mc", "WKO_mc", "Great_mc", "Perfect_mc", "Draw_mc",
		"YouWin_mc", "YouLose_mc", "Continue_mc" };
	for (const char *c : clips)
		reinterpret_cast<void(__fastcall *)(uintptr_t, const char *, uint8_t)>(base + kClipVis)(nw, c, 0);
	uint8_t a = 0, b = 0;
	t7::rd(obj + 0x2C, a), t7::rd(obj + 0x2D, b);
	const uint8_t on = a && b;
	reinterpret_cast<void(__fastcall *)(uintptr_t, uint8_t)>(base + kMovieVis)(nw, on);
	*reinterpret_cast<volatile uint8_t *>(obj + 0x2F) = on;
	g_busy = false;
	++g_count;
	logf("gmsg: round messages reloaded in %llu ms (old movie dropped after %d frame(s), collections after %d / %d frame(s); -1 = not seen)",
		GetTickCount64() - t0, dropped, took[0], took[1]);
}

void install()
{
	const uintptr_t base = t7::exe_base();
	static const uint8_t hide_pro[] = { 0x83, 0xFA, 0x0B, 0x0F, 0x87 }, show_pro[] = { 0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20, 0x57 },
		rel_pro[] = { 0x48, 0x85, 0xD2, 0x74, 0x24, 0x48, 0x8B, 0x41, 0x28 }, load_pro[] = { 0x48, 0x83, 0xEC, 0x48, 0x8B, 0x44, 0x24, 0x78 },
		wait_call[] = { 0xE8 };
	static const char path[] = "/Game/UI_common/flash/SW_UI_GameMessage/SW_UI_GameMessage.SW_UI_GameMessage";
	auto *h = reinterpret_cast<void *>(base + kHide), *s = reinterpret_cast<void *>(base + kShow);
	const bool code = !coex::cmp(h, hide_pro, sizeof hide_pro) && !coex::cmp(s, show_pro, sizeof show_pro) &&
		!coex::cmp(reinterpret_cast<void *>(base + kRelease), rel_pro, sizeof rel_pro) &&
		!coex::cmp(reinterpret_cast<void *>(base + kLoad), load_pro, sizeof load_pro) &&
		!std::memcmp(reinterpret_cast<void *>(base + 0x4B8AAB), wait_call, 1) && !coex::cmp(reinterpret_cast<void *>(base + kPath), path, sizeof path) &&
		gb::g_waitf_orig;
	g_ready = code && MH_CreateHook(h, reinterpret_cast<void *>(&hide_hook), reinterpret_cast<void **>(&g_hide_orig)) == MH_OK &&
		MH_CreateHook(s, reinterpret_cast<void *>(&show_hook), reinterpret_cast<void **>(&g_show_orig)) == MH_OK && MH_EnableHook(h) == MH_OK &&
		MH_EnableHook(s) == MH_OK;
	if (g_ready)
		gb::g_loop_wait_cb = &loop_wait;
	logf(g_ready ? "gmsg: round message reload ready" : "gmsg: round message reload OFF (unexpected code)");
}
} // namespace gmsg
