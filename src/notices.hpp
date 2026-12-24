// v2.0 W2 (2026-11-23): an item / money-bag reward with the game's own notice ("Fight Money Obtained" / "Unlocked
// Customization Item"), outside Treasure Battle. Static recon (the project log 2026-11-23 "item notices"):
//  - the NOTICE object is a game-wide singleton [exe+0x34D6C10] (boot 0x3EAD2F, ctor 0x53EED0); its coroutine 0x542E70
//    runs forever and shows whatever is in its show queue +0x30 .. +0x38 (12-byte entries), dispatching by type; the
//    money-bag case 0x544250 picks the bag icon, ADDS the money (0x3CE3E0) and opens the window. Its movie: +0x20.
//  - +0x28 = the PENDING table (profile + 0xA2F0): int count, then 12-byte entries {int id, int value, byte kind,
//    byte show-group}. The unlock-bit setter 0x2B8590(profile + 0x1718, id, notify 1, 1) sets the bit and, with
//    notify, adds the pending entry (0x544EB0: ids < 2976 take kind / group / value from the item table
//    0x338A20([exe+0x34CEA70], id): +2 kind, +3 group, +0xC value). The Treasure result then calls 0x544FE0, which copies
//    the pending entries of its groups into the show queue (0x2DC280(queue, entry)) and waits for the queue to empty.
//  - The Treasure result clears the money-bag bits 0xB54 .. 0xB9F (0x2B84A0 = clear) before its chests, so a bag can be
//    won again. We do the same for our bag, set it with notify, and copy its pending entry into the show queue
//    ourselves (no game coroutine needed); the game's coroutine shows it and pays.
#pragma once

namespace notices {

constexpr uintptr_t kNotice = 0x34D6C10, kItems = 0x34CEA70, kItemFind = 0x338A20, kProfile = 0x34CE450, kSet = 0x2B8590,
	kClear = 0x2B84A0, kPush = 0x2DC280;
constexpr uint32_t kBagFirst = 0xB54, kBagLast = 0xB9F;

uintptr_t notice()
{
	uint64_t n = 0;
	return t7::rd(t7::exe_base() + kNotice, n) ? uintptr_t(n) : 0;
}
uintptr_t movie() // the notice window's movie wrapper (kept visible over the WINNER! artwork)
{
	uint64_t w = 0;
	const uintptr_t n = notice();
	return n && t7::rd(n + 0x20, w) ? uintptr_t(w) : 0;
}
struct Item { bool ok = false; uint8_t kind = 0, group = 0; int32_t value = 0; };
Item item(uint32_t id)
{
	Item it;
	uint64_t table = 0;
	if (!t7::rd(t7::exe_base() + kItems, table) || !table)
		return it;
	const uintptr_t r = gb::fn<uintptr_t(__fastcall *)(uintptr_t, uint32_t)>(kItemFind)(uintptr_t(table), id);
	if (!r)
		return it;
	it.ok = t7::rd(r + 2, it.kind) && t7::rd(r + 3, it.group) && t7::rd(r + 0xC, it.value);
	return it;
}
#ifndef T7_PUBLIC
void log_bags() // dev: the money-bag ids and their amounts
{
	for (uint32_t id = kBagFirst; id <= kBagLast; ++id)
	{
		const Item it = item(id);
		if (it.ok)
			logf("notices: bag id 0x%X kind %u group %u value %d", id, it.kind, it.group, it.value);
	}
}
#endif

std::atomic<bool> g_showing{ false }; // our reward is being shown: no-rewards hooks / notice hiding stand aside
ULONGLONG g_t0 = 0;

int queue_size(uintptr_t n)
{
	uint64_t b = 0, e = 0;
	return n && t7::rd(n + 0x30, b) && t7::rd(n + 0x38, e) && e >= b ? int((e - b) / 12) : -1;
}
int pending_count(uintptr_t n)
{
	uint64_t p = 0;
	int32_t c = -1;
	return n && t7::rd(n + 0x28, p) && p && t7::rd(uintptr_t(p), c) ? c : -1;
}

// game thread: grant item `id` (bit set with notify) and show its notice now. Returns false if nothing was queued.
bool grant_and_show(uint32_t id)
{
	if (!savesafe::ready()) // 2026-12-14: never before the game has read the save (savesafe.hpp)
		return logf("notices: refused - the game has not read the save data yet"), false;
	const uintptr_t n = notice();
	uint64_t prof = 0;
	if (!n || !t7::rd(t7::exe_base() + kProfile, prof) || !prof)
		return logf("notices: no notice object / profile"), false;
	const uintptr_t bits = uintptr_t(prof) + 0x1718;
	g_showing = true, g_t0 = GetTickCount64(), norew::g_own_reward = true;
	if (id >= kBagFirst && id <= kBagLast) // a money bag can be won again (the Treasure result clears these first)
		gb::fn<void(__fastcall *)(uintptr_t, uint32_t, uint8_t, uint8_t)>(kClear)(bits, id, 1, 1);
	const int before = pending_count(n);
	gb::fn<bool(__fastcall *)(uintptr_t, uint32_t, uint8_t, uint8_t)>(kSet)(bits, id, 1, 1);
	uint64_t p = 0;
	t7::rd(n + 0x28, p);
	const int count = pending_count(n);
	bool queued = false;
	for (int i = 0; p && i < count && i < 512; ++i)
	{
		const uintptr_t ent = uintptr_t(p) + 4 + uintptr_t(i) * 12;
		uint32_t eid = 0;
		if (t7::rd(ent, eid) && eid == id)
		{
			gb::fn<void(__fastcall *)(uintptr_t, uintptr_t)>(kPush)(n + 0x30, ent);
			queued = true;
			break;
		}
	}
	const Item it = item(id);
	logf("notices: item 0x%X (kind %u group %u value %d) granted; pending %d -> %d, %s, show queue %d", id, it.kind, it.group, it.value, before,
		count, queued ? "queued" : "NOT queued (no pending entry)", queue_size(n));
	if (!queued)
		g_showing = false, norew::g_own_reward = false;
	return queued;
}
// W7 Step B1 (2026-12-13): the game's unlock window for entries of OUR choosing, no unlock bit touched. The coroutine
// 0x542E70 dispatches every show-queue entry by its kind byte (+8; jump table 0x543644): 6 / 7 / 11 = the customization
// item window (handler 0x543A10(notice, ctx, id, kind) - lifebars.hpp hooks it and answers for our ids). When the
// windows are closed it REMOVES the pending entries with the queue's ids (0x543376), saves, and empties the queue - so
// an id that is in the pending table (a real item's notice still owed to the player) is never used.
ULONGLONG g_guard = 30000; // busy()'s time limit (a series of windows waits for the player: longer)
bool pending_has(uint32_t id)
{
	const uintptr_t n = notice();
	uint64_t p = 0;
	const int count = pending_count(n);
	if (!n || !t7::rd(n + 0x28, p) || !p)
		return false;
	for (int i = 0; i < count && i < 4096; ++i)
		if (uint32_t eid = 0; t7::rd(uintptr_t(p) + 4 + uintptr_t(i) * 12, eid) && eid == id)
			return true;
	return false;
}
bool show_raw(const std::vector<uint32_t> &ids, uint8_t kind)
{
	if (!savesafe::ready()) // 2026-12-14: the game saves the profile after the windows - never before it was read
		return logf("notices: refused - the game has not read the save data yet"), false;
	const uintptr_t n = notice();
	if (!n || ids.empty() || queue_size(n) != 0)
		return logf("notices: no notice object, or its queue is in use"), false;
	for (uint32_t id : ids)
	{
		struct { uint32_t id; int32_t value; uint8_t kind, group; uint16_t pad; } e{ id, 0, kind, 0, 0 };
		gb::fn<void(__fastcall *)(uintptr_t, void *)>(kPush)(n + 0x30, &e);
	}
	g_showing = true, g_t0 = GetTickCount64(), g_guard = 600000, norew::g_own_reward = true;
	logf("notices: %zu window(s) of kind %u queued (show queue %d)", ids.size(), unsigned(kind), queue_size(n));
	return true;
}

// game thread: true while our notice is still up (show queue not empty; 30 s guard)
bool busy()
{
	if (!g_showing)
		return false;
	const uintptr_t n = notice();
	const int q = queue_size(n);
	if (q == 0 || GetTickCount64() - g_t0 > g_guard)
	{
		logf("notices: shown (%s), pending now %d", q == 0 ? "queue empty" : "time guard", pending_count(n));
		g_showing = false, norew::g_own_reward = false, g_guard = 30000;
		// the bag's money / the item bit are kept: the game's own save request (as the tournament prize, norewards.hpp)
		uint64_t prof = 0;
		if (!savesafe::ready())
			logf("notices: NOT saved - the game has not read the save data yet");
		else if (t7::rd(t7::exe_base() + kProfile, prof) && prof)
			gb::fn<void(__fastcall *)(uintptr_t)>(0x2B0000)(uintptr_t(prof)), logf("notices: saved");
	}
	return g_showing;
}

// 2026-12-15 (author's report: black for 30 s after a won final, then the main menu with an unlock window): the main menu
// shows the unlock windows still owed to the player itself - once when it starts (group 6, 0x4CDB27 / 0x4CDC31, and group
// 0, 0x4CFB50) and then every frame (group 0, 0x4CFC2F) - and 0x545180 waits there until they are closed. On the way back
// to the bracket the menu is under our black: the window could not be seen, and the menu's loop (so the tournament too)
// stood still until the curtain's 30 s guard. So while g_hold says so, the menu asks for a group that no entry has: the
// entries stay in the game's pending table, and its every-frame call shows them once the tournament is over. (It still
// waits for windows that are already up - the tournament's own rewards.)
constexpr uintptr_t kShowPending = 0x545180;
constexpr uint8_t kNoGroup = 0xEE;
using ShowPendingFn = void(__fastcall *)(uintptr_t, uintptr_t, uint8_t, uintptr_t);
ShowPendingFn g_show_pending_orig = nullptr;
bool (*g_hold)() = nullptr; // mode_tournament.hpp
#ifndef T7_PUBLIC
std::atomic<bool> g_dev_wait{ false }; // F1 (dev): act as if an unlock window were waiting
bool (*g_dev_show)() = nullptr;        // unlocks.hpp: shows it (a window of ours, nothing is granted)
#endif
std::string waiting(uintptr_t n, uint8_t group) // the pending entries of this group, for the log
{
	std::string t;
	uint64_t p = 0;
	const int count = pending_count(n);
	if (n && t7::rd(n + 0x28, p) && p)
		for (int i = 0; i < count && i < 4096; ++i)
		{
			uint32_t id = 0;
			uint8_t kg[2] = {};
			const uintptr_t e = uintptr_t(p) + 4 + uintptr_t(i) * 12;
			if (t7::rd(e, id) && t7::safe_copy(kg, e + 8, 2) && kg[1] == group)
				t += (t.empty() ? "" : ", ") + std::to_string(id) + " (kind " + std::to_string(kg[0]) + ")";
		}
	return t;
}
void __fastcall show_pending_hook(uintptr_t n, uintptr_t ctx, uint8_t group, uintptr_t flag)
{
	const uintptr_t from = uintptr_t(_ReturnAddress()) - t7::exe_base();
	if (from != 0x4CDB2C && from != 0x4CDC36 && from != 0x4CFB55 && from != 0x4CFC34) // only the main menu's
		return g_show_pending_orig(n, ctx, group, flag);
	const bool hold = g_hold && g_hold();
	static std::string last; // game thread
	std::string now = waiting(n, group);
#ifndef T7_PUBLIC
	if (g_dev_wait)
		now += now.empty() ? "dev test window" : ", dev test window";
#endif
	if (!now.empty())
		now = (hold ? "held until the tournament is over: " : "shown by the main menu: ") + now;
	if (group == 0 || !now.empty())
	{
		if (now != last && !now.empty())
			logf("notices: unlock window(s) %s", now.c_str());
		last = now;
	}
#ifndef T7_PUBLIC
	if (!hold && g_dev_wait && g_dev_show && g_dev_show())
		g_dev_wait = false;
#endif
	g_show_pending_orig(n, ctx, hold ? kNoGroup : group, flag);
}
void install_hold(bool (*hold)())
{
	static const uint8_t pro[] = { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18, 0x56, 0x57, 0x41, 0x56 };
	void *f = reinterpret_cast<void *>(t7::exe_base() + kShowPending);
	g_hold = hold;
	const bool ok = coex::cmp(f, pro, sizeof pro) == 0 && MH_CreateHook(f, reinterpret_cast<void *>(&show_pending_hook),
		reinterpret_cast<void **>(&g_show_pending_orig)) == MH_OK && MH_EnableHook(f) == MH_OK;
	logf("notices: the main menu's unlock windows %s", ok ? "wait while a tournament runs" : "cannot be held back (hook FAILED)");
}

} // namespace notices
