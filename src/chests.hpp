// v2.0 F-CHEST (2026-11-23): the game's Treasure chest opening on demand (Ghost Tournament end; later the machine).
// The opening is its own movie, SW_UI_Result_Lightning (static + live recon, the project log 2026-11-23):
//  - factory 0x5553D0(task list): game allocator 0x9C9D70 (0x40 bytes), ctor 0x53D290 (stores itself in
//    [exe+0x34D6C08]; the dtor 0x53D2C0 clears it), registers {deleter 0x555570, obj} in the task list
//  - state +0x28: 0 idle, 1 playing, 2 done; ready 0x53D380, start 0x53D310(obj, count 1-3, &{type x3}) (count 0 or
//    more than 3 = error path: the frozen result screen seen in W1), done 0x53D370; types 0 Normal, 1 Red, 2 Silver,
//    3 Gold, 4 Rainbow. Live: 2 Rainbow chests on the main menu took 4.9 s, removed with 0x556440, menu fine after.
//  - our chests always play in full (gb::g_own_chests: the forced "Skip treasure chest opening" of Survival / Tournament
//    had cut them to 1 frame with no sound)
// Only the animation: the items and the notices are separate (the result coroutine 0x5555A0 grants them after).
#pragma once

namespace chests {

constexpr uintptr_t kFactory = 0x5553D0, kStart = 0x53D310, kReady = 0x53D380, kDone = 0x53D370, kRemove = 0x556440;
enum Type { kNormal = 0, kRed = 1, kSilver = 2, kGold = 3, kRainbow = 4 };

enum Phase { kIdle, kCreated, kPlaying };
Phase g_phase = kIdle;
uintptr_t g_obj = 0, g_owner = 0;
int g_count = 0;
int32_t g_types[3] = {};
ULONGLONG g_t0 = 0;

bool busy() { return g_phase != kIdle; }

void finish(const char *why)
{
	if (g_obj && tscreen::owner() == g_owner)
		gb::fn<void(__fastcall *)(uintptr_t, uintptr_t)>(kRemove)(g_owner + 0x50, g_obj);
	logf("chests: %s after %llu ms", why, GetTickCount64() - g_t0);
	g_obj = 0, g_phase = kIdle;
	gb::g_own_chests = false;
}

// game thread. count 1-3 (anything else is refused - the game's error path froze the screen)
bool start(int count, Type type)
{
	if (g_phase != kIdle || count < 1 || count > 3)
		return false;
	g_owner = tscreen::owner();
	if (!g_owner)
		return logf("chests: no CCharacterSelect owner"), false;
	g_obj = gb::fn<uintptr_t(__fastcall *)(uintptr_t)>(kFactory)(g_owner + 0x50);
	if (!g_obj)
		return logf("chests: the factory gave nothing"), false;
	g_count = count;
	for (int i = 0; i < 3; ++i)
		g_types[i] = i < count ? int32_t(type) : 0;
	g_t0 = GetTickCount64(), g_phase = kCreated;
	gb::g_own_chests = true;
	logf("chests: %d chest(s) of type %d requested", count, int(type));
	return true;
}

// game thread, every tick while busy(); returns true on the tick the chests finished
bool tick()
{
	if (g_phase == kIdle)
		return false;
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
