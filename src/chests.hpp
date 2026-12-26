// v2.0 F-CHEST (2026-11-23): the game's Treasure chest opening on demand (Ghost Tournament end; later the machine).
// The opening is its own movie, SW_UI_Result_Lightning (static + live recon, the project log 2026-11-23):
//  - factory 0x5553D0(task list): game allocator 0x9C9D70 (0x40 bytes), ctor 0x53D290 (stores itself in
//    [exe+0x34D6C08]; the dtor 0x53D2C0 clears it), registers {deleter 0x555570, obj} in the task list
//  - state +0x28: 0 idle, 1 playing, 2 done; ready 0x53D380, start 0x53D310(obj, count 1-3, &{type x3}) (count 0 or
//    more than 3 = error path: the frozen result screen seen in W1), done 0x53D370; types 0 Normal, 1 Red, 2 Silver,
//    3 Gold, 4 Rainbow. Live: 2 Rainbow chests on the main menu took 4.9 s, removed with 0x556440, menu fine after.
//  - our chests always play in full (gb::g_own_chests: the forced "Skip treasure chest opening" of Survival / Tournament
//    had cut them to 1 frame with no sound)
//  - (2026-12-26, crash on leaving Ghost Battle after a machine chest: 0x452AEC in the dtor 0x53D2C0) there is ONE chest
//    object at a time: the Treasure result makes its own on the first win and keeps it, found through [exe+0x34D6C08],
//    until the scene ends; the movie manager gives every object the SAME movie. A second object of ours took the global
//    over, and removing it cleared the global and released the movie under the game's object, which then crashed on the
//    freed movie at the scene's end. So, as the game does (0x55560A, 0x556084): use the object that is there, never
//    remove it; only without one (main menu) make our own and remove it.
// Only the animation: the items and the notices are separate (the result coroutine 0x5555A0 grants them after).
#pragma once

namespace chests {

constexpr uintptr_t kFactory = 0x5553D0, kStart = 0x53D310, kReady = 0x53D380, kDone = 0x53D370, kRemove = 0x556440,
	kCurrent = 0x34D6C08;
enum Type { kNormal = 0, kRed = 1, kSilver = 2, kGold = 3, kRainbow = 4 };

enum Phase { kIdle, kCreated, kPlaying };
Phase g_phase = kIdle;
uintptr_t g_obj = 0, g_owner = 0;
bool g_borrowed = false; // g_obj is the game's own (the Treasure result's): never removed by us
int g_count = 0;
int32_t g_types[3] = {};
ULONGLONG g_t0 = 0;

bool busy() { return g_phase != kIdle; }

uintptr_t current() // the chest object there is now (0 = none; its ctor sets the global, its dtor clears it)
{
	uint64_t o = 0;
	return t7::rd(t7::exe_base() + kCurrent, o) ? uintptr_t(o) : 0;
}

void finish(const char *why)
{
	// the game's own object stays as the game leaves it (its chests have run out by themselves); an object that is no longer
	// the current one is gone with its scene
	if (g_obj && !g_borrowed && current() == g_obj && tscreen::owner() == g_owner)
		gb::fn<void(__fastcall *)(uintptr_t, uintptr_t)>(kRemove)(g_owner + 0x50, g_obj);
	logf("chests: %s after %llu ms", why, GetTickCount64() - g_t0);
	g_obj = 0, g_phase = kIdle, g_borrowed = false;
	gb::g_own_chests = false;
}

// game thread. count 1-3 (anything else is refused - the game's error path froze the screen)
bool start(int count, Type type)
{
	if (g_phase != kIdle || count < 1 || count > 3)
		return false;
	g_obj = current(), g_borrowed = g_obj != 0;
	if (!g_borrowed)
	{
		g_owner = tscreen::owner();
		if (!g_owner)
			return logf("chests: no CCharacterSelect owner"), false;
		g_obj = gb::fn<uintptr_t(__fastcall *)(uintptr_t)>(kFactory)(g_owner + 0x50);
		if (!g_obj)
			return logf("chests: the factory gave nothing"), false;
	}
	g_count = count;
	for (int i = 0; i < 3; ++i)
		g_types[i] = i < count ? int32_t(type) : 0;
	g_t0 = GetTickCount64(), g_phase = kCreated;
	gb::g_own_chests = true;
	logf("chests: %d chest(s) of type %d requested (%s chest object)", count, int(type), g_borrowed ? "the game's own" : "a new");
	return true;
}

// game thread, every tick while busy(); returns true on the tick the chests finished
bool tick()
{
	if (g_phase == kIdle)
		return false;
	if (current() != g_obj)
		return finish("the chest object is gone"), true;
	if (g_phase == kCreated && GetTickCount64() - g_t0 > 20000)
		return finish("never ready (20 s)"), true;
	if (g_phase == kCreated)
	{
		if (!gb::fn<bool(__fastcall *)(uintptr_t)>(kReady)(g_obj))
			return false;
		const bool ok = gb::fn<bool(__fastcall *)(uintptr_t, int, int32_t *)>(kStart)(g_obj, g_count, g_types);
		if (!ok)
			return finish("start refused"), true;
		g_phase = kPlaying;
		return false;
	}
	if (gb::fn<bool(__fastcall *)(uintptr_t)>(kDone)(g_obj))
		return finish("opened"), true;
	if (GetTickCount64() - g_t0 > 20000)
		return finish("timed out (20 s)"), true;
	return false;
}

} // namespace chests
