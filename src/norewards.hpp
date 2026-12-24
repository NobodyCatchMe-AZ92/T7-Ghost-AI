// v2.0 W1 step 5b (2026-11-22): Survival gives no rewards (design doc / author: no fight money, chest items or Treasure
// progress). Survival runs on the game's Treasure Battle flow; the rewards are skipped where the game hands them out.
// History (the project log 2026-11-22): restoring the save data afterwards (record rec = 0x3CDA60([exe+0x34D55A0], 1) + its profile
// mirror) undid the money but crashed the game at the KO of the next won fight and left chest items owned; giving the
// chest movie 0 chests froze the result screen. The popups are hidden in norewards_ui.hpp.
#pragma once

namespace norew {

// Survival and Ghost Tournament fights give no rewards (the tournament's rewards come at its end - design doc)
// (2026-12-23: only in those modes' fights - Ghost Battle's type; the mode stays remembered after a run, so a VS / Arcade result screen after
// one had its reward notices, fight money and rank gauge hidden too)
bool active()
{
	const int m = modes::g_active;
	return (m == modes::kSurvival || m == modes::kTournament || m == modes::kTeam) && t7::read_global(t7::kBattleType) == t7::kBattleTreasure;
} // + Team Battle (author 2026-11-25)
std::atomic<uint64_t> g_bag_confirm_at{ 0 }; // set by norewards_ui.hpp, read by gbmenu.hpp's menu input hook

// ---- at the source (2026-11-22, found with the write probe recon_writes.hpp: hardware breakpoints on the money and the
// unlock key during two Survival wins). In Survival's Treasure-type fights these are not called:
//  - 0x3CE210(money object, amount): adds fight money - the end-of-fight award (from 0x3D2FC2, the Win / Health / Time
//    bonus sum); the game's general "add fight money" (10 callers), so only skipped in Survival
//  - 0x3CE3E0(money object, amount): adds the money-bag money (from 0x544365, the chest reward)
//  - the unlock-bit setter 0x2B8590 when the chest item loop calls it (returns to 0x5557DD): the chest item
// the mod's own reward (notices.hpp: the Ghost Tournament's money bag) is being given: no skipping, no hiding
std::atomic<bool> g_own_reward{ false };
bool skip_now() { return !g_own_reward && active() && t7::read_global(t7::kBattleType) == t7::kBattleTreasure; }
// the Ghost Tournament's own prize (mode_tournament.hpp, author 2026-11-23: a real, paid prize): the game's add-fight-
// money 0x3CE210 on the save record's money object (rec = 0x3CDA60([exe+0x34D55A0], 1); money object = rec + 0x90,
// as Customization reads it via 0x3D66B0 + 0xA02CF0), called past our Survival / tournament skip
bool pay(int amount);
using AddMoneyFn = void(__fastcall *)(uintptr_t, int32_t);
using BagMoneyFn = void(__fastcall *)(uintptr_t, int64_t);
AddMoneyFn g_add_orig = nullptr;
BagMoneyFn g_bag_orig = nullptr;
void __fastcall add_hook(uintptr_t money, int32_t amount)
{
	if (skip_now())
		return logf("survival: fight money +%d not given", amount);
	g_add_orig(money, amount);
}
void __fastcall bag_hook(uintptr_t money, int64_t amount)
{
	if (skip_now())
		return logf("survival: money bag +%lld not given", (long long)amount);
	g_bag_orig(money, amount);
}
using SetBitFn = void(__fastcall *)(uintptr_t, uint32_t, uint8_t, uint8_t);
SetBitFn g_bit_orig = nullptr;
void __fastcall bit_hook(uintptr_t set, uint32_t id, uint8_t a, uint8_t b)
{
	if (uintptr_t(_ReturnAddress()) - t7::exe_base() == 0x5557DD && skip_now())
		return logf("survival: chest item %u not unlocked", id);
	g_bit_orig(set, id, a, b);
}
void install()
{
	const uintptr_t base = t7::exe_base();
	struct H { uintptr_t rva; std::vector<uint8_t> pro; void *fn; void **orig; const char *name; };
	const H hooks[] = {
		{ 0x3CE210, { 0x48, 0x89, 0x74, 0x24, 0x10, 0x57 }, reinterpret_cast<void *>(&add_hook), reinterpret_cast<void **>(&g_add_orig), "fight money" },
		{ 0x3CE3E0, { 0x48, 0x85, 0xD2, 0x0F, 0x84 }, reinterpret_cast<void *>(&bag_hook), reinterpret_cast<void **>(&g_bag_orig), "money bag" },
		{ 0x2B8590, { 0x40, 0x56, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57 }, reinterpret_cast<void *>(&bit_hook),
			reinterpret_cast<void **>(&g_bit_orig), "chest item" } };
	for (const H &h : hooks)
	{
		void *t = reinterpret_cast<void *>(base + h.rva);
		const bool ok = (h.pro.empty() || coex::cmp(t, h.pro.data(), h.pro.size()) == 0) && MH_CreateHook(t, h.fn, h.orig) == MH_OK &&
			MH_EnableHook(t) == MH_OK;
		logf("survival: no-rewards hook %s %s", h.name, ok ? "on" : "FAILED");
	}
}
bool pay(int amount)
{
	if (!savesafe::ready()) // 2026-12-14: the prize is saved at once - never before the game has read the save
		return logf("tourney: prize NOT paid - the game has not read the save data yet"), false;
	uint64_t owner = 0;
	const uintptr_t base = t7::exe_base();
	if (amount <= 0 || !t7::rd(base + 0x34D55A0, owner) || !owner)
		return false;
	const uintptr_t rec = reinterpret_cast<uintptr_t(__fastcall *)(uintptr_t, int)>(base + 0x3CDA60)(uintptr_t(owner), 1);
	if (!rec)
		return false;
	auto add = g_add_orig ? g_add_orig : reinterpret_cast<AddMoneyFn>(base + 0x3CE210);
	add(rec + 0x90, amount);
	// saved at once (author's test 2026-11-23: after a restart the prize was gone - the game writes its save only at
	// certain moments): the game's own save request 0x2B0000(profile [exe+0x34CE450]) - it syncs the save record into
	// the profile (0x3D5FF0) and starts the write (0x2B01A0); the option menus call it the same way (0x3E116B, 0x4AF1D2)
	uint64_t prof = 0;
	if (t7::rd(base + 0x34CE450, prof) && prof)
		reinterpret_cast<void(__fastcall *)(uintptr_t)>(base + 0x2B0000)(uintptr_t(prof));
	logf("tourney: prize %d G paid and saved", amount);
	return true;
}

} // namespace norew
