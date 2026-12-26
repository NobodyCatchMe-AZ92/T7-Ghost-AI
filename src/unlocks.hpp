// v2.0 W7 Step B (2026-12-13): the unlock rewards (author's plan approved 2026-12-13; both builds since the end of
// Step B, 2026-12-14, with the lifebars; the F1 counters and the reward test are dev only).
//  - Ghost Tournament: one reward per won tournament, counted by progress.txt tourney_rewards (0..15, starts at 0 with
//    this build: the wins counted before give nothing - author). Rewards 1..14 = lifebar items (kTourney), 15 = the
//    new character Mokujin (recorded as mokujin_unlocked=1 + mokujin_popup_owed=1; 2026-12-22 his window after the chest -
//    "New Character: MOKUJIN" + the author's second row; owed until it is shown: else on the next main menu). After 15: no chest.
//  - The tournament's WINNER! screen (mode_tournament.hpp winner_tick): 1 Rainbow chest; the reward is RECORDED when
//    the chest starts (quitting during the animation keeps it), its windows (the game's own unlock window,
//    lbar::show_unlocks - one per item, "n/N") come after the chest.
//  - The machine (Step B4): one reward per chest on her result screen (mode_secret_result.hpp); 2026-12-20: five in 2.0, remembered by
//    name (progress.txt machine_owned), more switched on by a later update (kMachineLive, below). The reward is
//    RECORDED when its chest starts (not in a dev preview); the window after the chest names it ("Special Skin: X (for
//    Y)" / "New Character: X", author 2026-12-13) with the base character's lifebar face as a placeholder picture
//    (Jin for the new characters) - the items themselves are usable once built.
// Log prefix "unlocks:".
#pragma once
namespace unlk {

constexpr int kTourneyMax = 15;
// the lifebar items (lbar::kHuds index) each Ghost Tournament reward unlocks (the author's list 2026-12-13); 15 = Mokujin
const std::vector<int> kTourney[kTourneyMax] = {
	{ 0, 1, 2, 3 }, // 1: Tekken 7 lifebars pack (T7 Vanilla, Season 1, 2, 3) - 4 windows
	{ 4 },          // 2: Rainbow
	{ 5 },          // 3: Tekken 2
	{ 6 },          // 4: Lightning
	{ 7 },          // 5: Tekken 4
	{ 8 },          // 6: Tekken Mobile
	{ 9 },          // 7: Vaporwave
	{ 10 },         // 8: Tekken Tag Tournament
	{ 11, 12 },     // 9: Tekken Tag Tournament 2 + Tekken Revolution - 2 windows
	{ 13 },         // 10: Tekken 5
	{ 14 },         // 11: Tekken 5: Dark Resurrection
	{ 15 },         // 12: Tekken 1
	{ 16 },         // 13: Tekken 3
	{ 17 },         // 14: Tekken 6
	{},             // 15: NEW CHARACTER Mokujin (his own window, kMokuText)
};
// Mokujin's unlock window (the author 2026-12-22: two rows as the special skins' windows); Jin's lifebar face as the placeholder picture
constexpr const char *kMokuText = "New Character: MOKUJIN\nSelect him from Character Select in all offline game modes.";
// his face: his own picture (2026-12-23, the author's portraits in skins\MOK.pak), Jin's if his files do not answer
const char *moku_face() { return skapi::g_moku_files && skapi::g_moku_files() ? "HUD_CH_ICON_L_MOK" : "HUD_CH_ICON_L_JIN"; }
int tourney_given() { return std::clamp(modes::get_int("tourney_rewards", 0), 0, kTourneyMax); }
// (author 2026-12-25) the counter drives the unlock: tourney_rewards = 15 unlocks him too (a player may edit progress.txt)
bool moku_unlocked() { return modes::get_int("mokujin_unlocked", 0) == 1 || tourney_given() >= kTourneyMax; }
int owned_for(int n) // the lifebar items of rewards 1..n
{
	int mask = 0;
	for (int r = 0; r < n && r < kTourneyMax; ++r)
		for (int i : kTourney[r])
			mask |= 1 << i;
	return mask;
}
std::string items_text(const std::vector<int> &items)
{
	std::string s;
	for (int i : items)
		s += (s.empty() ? "" : ", ") + std::string(lbar::kHuds[i].name);
	return s.empty() ? "NEW CHARACTER Mokujin" : s;
}

#ifndef T7_PUBLIC
// dev (F1): exactly n rewards given - the counter, the owned lifebar items (rewards 1..n, nothing else) and Mokujin
void set_tourney(int n)
{
	n = std::clamp(n, 0, kTourneyMax);
	modes::set_int("tourney_rewards", n);
	lbar::set_owned(owned_for(n));
	modes::set_int("mokujin_unlocked", n >= kTourneyMax ? 1 : 0);
	modes::set_int("mokujin_popup_owed", n >= kTourneyMax ? 1 : 0);
	logf("unlocks: dev - Ghost Tournament rewards set to %d of %d (lifebar items of rewards 1..%d owned%s)", n, kTourneyMax, n,
		n >= kTourneyMax ? ", Mokujin unlocked" : "");
}
#endif

std::vector<int> g_show; // game thread: the windows of the reward just granted
bool g_moku_show = false; // game thread: reward 15 was just granted - Mokujin's window after the chest
// game thread: Mokujin's window queued -> no longer owed
bool moku_window()
{
	if (!lbar::show_windows({ { kMokuText, moku_face(), true, true } }))
		return false;
	modes::set_int("mokujin_popup_owed", 0);
	logf("unlocks: Mokujin's unlock window shown");
	return true;
}

int tourney_chests() { return tourney_given() < kTourneyMax ? 1 : 0; } // after reward 15: none
// game thread, when the chest starts: the next reward is recorded
void tourney_grant()
{
	const int r = tourney_given() + 1;
	if (r > kTourneyMax)
		return;
	modes::set_int("tourney_rewards", r);
	int mask = lbar::g_owned.load();
	for (int i : kTourney[r - 1])
		mask |= 1 << i;
	lbar::set_owned(mask);
	if (r == kTourneyMax)
		modes::set_int("mokujin_unlocked", 1), modes::set_int("mokujin_popup_owed", 1), g_moku_show = true;
	g_show = kTourney[r - 1];
	logf("unlocks: Ghost Tournament reward %d of %d granted - %s", r, kTourneyMax, items_text(kTourney[r - 1]).c_str());
}
// game thread, after the chest: the granted items' windows; false = nothing to show (Mokujin) or not shown
bool show_granted()
{
	if (g_moku_show)
	{
		g_moku_show = false;
		const bool ok = moku_window();
		if (!ok)
			logf("unlocks: Mokujin's unlock window could not be queued - it comes on the main menu");
		return ok;
	}
	if (g_show.empty())
		return false;
	const std::vector<int> v = std::move(g_show);
	g_show.clear();
	const bool ok = lbar::show_unlocks(v);
	if (!ok)
		logf("unlocks: the unlock window(s) could not be queued");
	return ok;
}

// ---- the machine's rewards (B4; 2026-12-20 the author's "machine unlocks FINAL (v2.0a)", Unlockables List ALT.docx)
// 2.0 has FIVE: Christie, Michelle, Miharu, Raven, Bruce (in this order). The list below already holds the later ones (author: "set aside
// chests 6-10 and potentially 11-15 as content for future updates") - kMachineLive says how many of its first entries are switched on; a
// future update adds its entries and raises kMachineLive (by rows of 5; only our own updates add chests - author). The result screen shows
// kMachineLive chests (mode_secret_result.hpp), room for kMachineSlots.
// What a player has won is remembered BY NAME (progress.txt machine_owned = the rewards' keys, comma-separated; author 2026-12-20: what was won
// stays unlocked, the next chest gives the next reward in the list not owned yet). machine_rewards = how many are owned (kept for older builds).
// (author 2026-12-25) the counter drives the unlocks: machine_rewards = N owns the first N switched-on rewards of the list as well (a player
// may edit progress.txt; rewards are always given in the list's order, so what was won is such a first part). The old order of the dev
// saves from before 2026-12-20 (converted once, then remembered by name) is gone.
constexpr int kMachineSlots = 15; // the result screen's room: 3 rows of 5
struct MReward { const char *key; const char *text; const char *face; bool character; };
// texts: author 2026-12-20 "Special Skin: [NAME IN ALL CAPS] (for [base character] - equip it in Customization Mode)" - the bracket on a line of its
// own, as the lifebar windows ("<name>\n(Health Gauge - Equip it in Player Customization)") and the game's own unlock windows lay it out
const MReward kMachine[] = {
	{ "christie", "Special Skin: CHRISTIE\n(for Eddy - equip it in Customization Mode)", "HUD_CH_ICON_L_EDD", false },
	{ "michelle", "Special Skin: MICHELLE\n(for Julia - equip it in Customization Mode)", "HUD_CH_ICON_L_JUL", false },
	{ "miharu", "Special Skin: MIHARU\n(for Xiaoyu - equip it in Customization Mode)", "HUD_CH_ICON_L_XIA", false },
	{ "raven", "Special Skin: RAVEN\n(for Master Raven - equip it in Customization Mode)", "HUD_CH_ICON_L_FRV", false },
	{ "bruce", "Special Skin: BRUCE\n(for Josie - equip it in Customization Mode)", "HUD_CH_ICON_L_MUT", false },
	// a future update (the author's list, "machine unlocks (future update)"): not switched on in 2.0
	{ "wang", "New Character: WANG JINREI", "HUD_CH_ICON_L_JIN", true },
	{ "angel", "Special Skin: ANGEL\n(for Devil Jin - equip it in Customization Mode)", "HUD_CH_ICON_L_DVJ", false },
	{ "forest_law", "Special Skin: FOREST LAW\n(for Law - equip it in Customization Mode)", "HUD_CH_ICON_L_LAW", false },
	{ "jun", "Special Skin: JUN\n(for Asuka - equip it in Customization Mode)", "HUD_CH_ICON_L_ASK", false },
	{ "alex", "New Character: ALEX", "HUD_CH_ICON_L_JIN", true },
};
constexpr int kMachineKnown = int(std::size(kMachine));
constexpr int kMachineLive = 5; // switched on in this version (the first entries of kMachine)
static_assert(kMachineLive % 5 == 0 && kMachineLive <= kMachineKnown && kMachineKnown <= kMachineSlots && kMachineKnown <= 32, "rows of 5, a mask of 32");
std::string one_line(const char *s) { std::string r(s); std::replace(r.begin(), r.end(), '\n', ' '); return r; } // for the log / F1
int find_key(const std::string &k)
{
	for (int i = 0; i < kMachineKnown; ++i)
		if (k == kMachine[i].key)
			return i;
	return -1;
}
#ifndef T7_PUBLIC
std::atomic<int> g_dev_live{ 0 }; // F1 (dev): 0 = kMachineLive, else this many chests switched on (a test of a future update's rows)
#endif
int machine_live()
{
#ifndef T7_PUBLIC
	if (const int d = g_dev_live.load())
		return std::clamp(d, 5, kMachineKnown / 5 * 5);
#endif
	return kMachineLive;
}
void save_owned(uint32_t mask)
{
	std::string v;
	int n = 0;
	for (int i = 0; i < kMachineKnown; ++i)
		if (mask >> i & 1)
			v += (v.empty() ? "" : ",") + std::string(kMachine[i].key), ++n;
	modes::set_str("machine_owned", v), modes::set_int("machine_rewards", n);
}
uint32_t machine_owned() // the rewards won, by kMachine index: the names in machine_owned + the first machine_rewards switched-on ones
{
	static std::string was = "\x01";
	static int was_n = -1;
	static uint32_t mask = 0;
	const std::string v = modes::get_str("machine_owned");
	const int n = std::clamp(modes::get_int("machine_rewards", 0), 0, machine_live());
	if (v != was || n != was_n)
	{
		mask = n >= 32 ? ~0u : (1u << n) - 1;
		for (size_t a = 0; a <= v.size();)
		{
			const size_t b = std::min(v.find(',', a), v.size());
			if (const int k = find_key(v.substr(a, b - a)); k >= 0)
				mask |= 1u << k;
			a = b + 1;
		}
		was = v, was_n = n;
	}
	return mask;
}
bool machine_owns(int idx) { return idx >= 0 && idx < kMachineKnown && (machine_owned() >> idx & 1); }
int machine_next() // the next reward a chest gives (kMachine index), -1 = all of the switched-on ones owned
{
	const uint32_t m = machine_owned();
	for (int i = 0; i < machine_live(); ++i)
		if (!(m >> i & 1))
			return i;
	return -1;
}
int machine_given() // her open chests = the switched-on rewards owned
{
	const uint32_t m = machine_owned();
	int n = 0;
	for (int i = 0; i < machine_live(); ++i)
		n += m >> i & 1;
	return n;
}
#ifndef T7_PUBLIC
void set_machine(int n) // dev (F1): exactly the first n of the list owned
{
	n = std::clamp(n, 0, kMachineKnown);
	save_owned(n >= 32 ? ~0u : (1u << n) - 1);
	logf("unlocks: dev - machine rewards set to the first %d of the list (%d switched on)", n, machine_live());
}
#endif
void (*g_on_menu)() = nullptr; // skins.hpp: what is unlocked is looked up here (main menu, every frame)
int g_mshow = -1; // game thread: the machine reward whose window comes after the chest (kMachine index)
// game thread, when her chest starts: the next reward not owned is recorded (not in a dev preview), its window owed; chest = her chest's number
void machine_grant(int chest, bool preview)
{
	const int k = machine_next();
	if (k < 0)
		return;
	if (!preview)
		save_owned(machine_owned() | 1u << k);
	g_mshow = k;
	logf("unlocks: machine chest %d of %d %s - %s", chest, machine_live(), preview ? "shown (dev preview, not saved)" : "granted", one_line(kMachine[k].text).c_str());
}
bool machine_show() // game thread, after the chest: false = no window
{
	const int k = g_mshow;
	g_mshow = -1;
	if (k < 0)
		return false;
	const MReward &m = kMachine[k];
	const char *face = skapi::g_reward_face ? skapi::g_reward_face(int(&m - kMachine), m.face) : m.face;
	const bool ok = lbar::show_windows({ { m.text, face, true, m.character } });
	if (!ok)
		logf("unlocks: the machine reward's window could not be queued");
	return ok;
}

#ifndef T7_PUBLIC
// dev (F1): the next reward played on the main menu as a won tournament would (chest, record, windows)
std::atomic<bool> g_test{ false };
enum TestPhase { kIdle, kChest, kWindows };
TestPhase g_tp = kIdle;
bool testing() { return g_tp != kIdle; }
bool dev_waiting_window() // notices::g_dev_show: stands for an unlock window of the game's that waits for the main menu
{
	if (g_tp != kIdle || !lbar::show_windows({ { "Test: a window that was waiting\n(nothing was unlocked)", skapi::g_reward_face ? skapi::g_reward_face(2, kMachine[2].face) : kMachine[2].face, true, false } }))
		return false;
	return g_tp = kWindows, true;
}

#endif

bool g_menu_window = false; // game thread: Mokujin's owed window was queued by menu_frame - nobody else follows it
// game thread, every main-menu frame (mode_tournament.hpp menu_tick)
void menu_frame()
{
	lbar::frame();
	// follow it until it is closed (2026-12-26: notices::g_showing stayed on for the whole session, so every later unlock
	// window was refused - the machine's chest opened without saying what was in it)
	if (g_menu_window && !notices::busy())
		g_menu_window = false;
	if (g_on_menu)
		g_on_menu();
	// Mokujin's window still owed (the game closed during his chest, or it could not be queued): once, on the main menu
	if (!g_moku_show && modes::get_int("mokujin_popup_owed", 0) == 1 && moku_unlocked() && savesafe::ready() && !tourney::g_t.active &&
		!chests::busy() && !notices::g_showing && !notices::busy()
#ifndef T7_PUBLIC
		&& g_tp == kIdle
#endif
	)
		g_menu_window = moku_window();
#ifndef T7_PUBLIC
	notices::g_dev_show = &dev_waiting_window;
	switch (g_tp)
	{
	case kIdle:
		if (!g_test.exchange(false))
			break;
		if (!savesafe::ready())
			logf("unlocks: dev test refused - the game has not read the save data yet");
		else if (tourney::g_t.active || chests::busy() || notices::g_showing)
			logf("unlocks: dev test refused - a tournament / chest / window is running");
		else if (!tourney_chests())
			logf("unlocks: dev test - every Ghost Tournament reward is given already (no chest after %d)", kTourneyMax);
		else if (chests::start(1, chests::kRainbow))
			tourney_grant(), g_tp = kChest;
		else
			logf("unlocks: dev test - the chest could not start");
		break;
	case kChest:
		if (!chests::busy() || chests::tick())
			g_tp = show_granted() ? kWindows : kIdle;
		break;
	case kWindows:
		if (!notices::busy())
			g_tp = kIdle, logf("unlocks: dev test done");
		break;
	}
#endif
}

} // namespace unlk
