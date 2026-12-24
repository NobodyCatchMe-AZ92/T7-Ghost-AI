// v2.0 W7 Mokujin M2 (2026-12-22): his MODEL on the Mokujin side's fighter (Models\Mokujin\Mokujin START HERE.md section 9; the
// author approved the route 2026-12-22). NOT a Customization item: skins\MOK.pak (tools/w7sk/build.py skin_mokujin) holds the
// set /Game/Character/Item/Sets/JIN/CS_JIN_mokujin (face = head log + eyes, hair = sprout, full body = every other piece) in NEW
// asset paths only - nothing of Jin's is replaced, plain Jin looks as always.
// How it reaches the fighter (the research notes "The fight's costume dispatch in full"): the game dresses a side in 0x40B5D0(helper, task,
// side); a stock costume or a preset goes to the loader 0x40D900(helper, task, char, slot), which for a preset slot 7 + n COPIES the
// name in entry n of the character's row of the preset table (0x34CE898, not a checksummed list) and loads the set of that name.
// ghostbattle.hpp's hooks on both ask slot_for() which slot to load: for the Mokujin side the set's name goes into Jin's entry 0
// (borrowed: build 1's first empty entry crashed, see slot_for), the loader gets slot 7, and done() puts the entry back as soon as the loader returns. His cell always decides
// Jin's stock costume 1 (sel hooks below), so the fight's settings never hold a customized costume (type 6 = another loader).
// Character Select (author 2026-12-22): X does not open the costume window on his cell (team_select.hpp in_filter, the game's own
// silent skip as on the Random cell); the button guide stays as it is (the author: not to be pursued).
// Offline only (Mokujin is refused online); the pak answers only while no online mode runs.
namespace moku::model {
constexpr uint32_t kOrder = 1480;  // above the special skins (1470)
constexpr int kJin = 6;
const char kPreset[] = "jin_mokujin"; // the game takes the name from its 4th letter: CS_JIN + "_mokujin"
std::mutex g_mx;
int g_live = -1;
bool g_tried = false;
uintptr_t g_at = 0, g_old = 0;     // the borrowed preset entry + what it held

bool mount()
{
	std::lock_guard lk(g_mx);
	if (g_live >= 0 || g_tried)
		return g_live >= 0;
	g_tried = true;
	const std::wstring path = g_dir + L"skins\\MOK.pak";
	if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
		return logf("moku model: skins\\MOK.pak missing - Mokujin keeps Jin's look"), false;
	std::lock_guard mk(csf::g_mount_mx);
	const uintptr_t self = csf::g_platform.load();
	const int before = csf::g_nlive.load();
	if (self && csf::mount_live(self, path, kOrder, L"addon:mokujin-model", "Mokujin model") && csf::g_nlive.load() > before)
		g_live = before;
	else
		logf("moku model: his file could not be loaded into the game");
	if (g_live >= 0)
		csf::g_live[g_live].active = !csf::online_now();
	return g_live >= 0;
}

// game thread, every frame: the files answer offline only
void tick()
{
	if (g_live >= 0)
	{
		const bool on = !csf::online_now();
		if (csf::g_live[g_live].active.exchange(on) != on)
			logf("moku model: his files are %s", on ? "on" : "off (online)");
	}
}

void restore(const char *why)
{
	if (!g_at)
		return;
	uintptr_t cur = 0;
	if (t7::rd(g_at, cur) && cur == reinterpret_cast<uintptr_t>(kPreset))
		*reinterpret_cast<volatile uintptr_t *>(g_at) = g_old;
	g_at = 0;
	MK_DLOG("moku model: Jin's preset entry put back (%s)", why);
}

// ghostbattle.hpp dress_load_hook: the slot the loader 0x40D900 is to load for this side
int slot_for(int side, int ch, int slot)
{
	if (ch != kJin || !sel::is_moku(side) || csf::online_now())
		return slot;
	restore("a new load");
	if (!mount() || !csf::g_live[g_live].active.load())
		return logf("moku model: side %d - his files are not ready, Jin's costume slot %d stays", side, slot), slot;
	const uintptr_t data = gb::list_data(gb::kPresetTable);
	uint16_t count = 0;
	if (!data || !t7::rd(data + 8, count) || count > 128)
		return logf("moku model: no preset list - Jin's costume slot %d stays", slot), slot;
	// Build 1 crashed here (author 2026-12-22, VS loading screen): it borrowed the FIRST EMPTY entry (10) and asked for slot 7 + 10. But
	// the game's reader 0x3261B0 hands the loader only the entries that are filled AND not on a second list (0x325CA0: names left out,
	// e.g. presets not owned) - for Jin that list is shorter, slot 17 read past its end. Entry 0 is never behind a left-out one: his
	// name there is always the reader's first = slot 7, whatever the rest of the row holds. The entry is put back after the loader
	for (uintptr_t e = data + 0x10, end = e + count * 0x198; e < end; e += 0x198)
	{
		uint16_t key = 0;
		uintptr_t name = 0;
		if (!t7::rd(e, key) || (key & 0xFF) != kJin)
			continue;
		if (!t7::rd(e + 8, name))
			break;
		g_at = e + 8, g_old = name;
		*reinterpret_cast<volatile uintptr_t *>(g_at) = reinterpret_cast<uintptr_t>(kPreset);
		MK_DLOG("moku model: side %d wears his set (Jin's preset entry 0 borrowed, slot %d; the fight's slot %d)", side, gb::kSlotPreset1, slot);
		return gb::kSlotPreset1;
	}
	logf("moku model: no preset row for Jin - his costume slot %d stays", slot);
	return slot;
}
void done() { restore("loaded"); }

// ---- Character Select: his cell decides Jin's stock costume 1 and leaves Jin's remembered costume alone ----
// 0x482CB0(obj, side, type, value): a costume record -> the side's costume list index (A / direct pick / the costume window / preview)
using IdxFn = int(__fastcall *)(uintptr_t, int, int, int);
IdxFn g_idx_orig = nullptr;
int __fastcall idx_hook(uintptr_t obj, int side, int type, int value)
{
	const int r = g_idx_orig(obj, side, type, value);
	if (r != 0 && side >= 0 && side <= 1 && sel::on_cell(obj, side))
		return 0;
	return r;
}
// 0x482C00(obj, side, &type, &value): the side's decided costume -> a record; at 0x484E03 (A) and 0x485F8D (the costume window) the
// game writes it straight into the last-used tables 0x34D6100 / 0x34D6360 (player * 0x4B + char) - for his cell they keep Jin's
constexpr uintptr_t kRetLastUsed[] = { 0x484E08, 0x485F92 };
using RecFn = void(__fastcall *)(uintptr_t, int, int32_t *, int32_t *);
RecFn g_rec_orig = nullptr;
void __fastcall rec_hook(uintptr_t obj, int side, int32_t *type, int32_t *value)
{
	const uintptr_t ra = uintptr_t(_ReturnAddress()) - t7::exe_base();
	if ((ra == kRetLastUsed[0] || ra == kRetLastUsed[1]) && side >= 0 && side <= 1 && sel::on_cell(obj, side))
		return logf("moku model: side %d picked Mokujin - Jin's remembered costume stays", side);
	g_rec_orig(obj, side, type, value);
}

// The fight set-up's mirror rule (exe 0x40CB3A..0x40CBCF, inside a larger function): both sides the same character with the same stock
// costume -> one side (usually P2) gets the other one of the pair (1P <-> 2P, 3P <-> 4P; cfg +0x1B4 and its player info). Mokujin
// wears Jin's stock 1P underneath, so plain Jin was put into 2P (author 2026-12-22, build 1b test step 1). For the two character
// reads of that rule only (0x2C8620(cfg, side), return addresses below), the Mokujin side reads as no character of the game: no
// mirror, plain Jin keeps his own costume. Two Mokujins: left out too (2026-12-23)
constexpr uintptr_t kRetMirror[] = { 0x40CB3F, 0x40CB4B };
using CharFn = int(__fastcall *)(uintptr_t, int);
CharFn g_cfgchar_orig = nullptr;
int __fastcall cfgchar_hook(uintptr_t cfg, int side)
{
	const int r = g_cfgchar_orig(cfg, side);
	const uintptr_t ra = uintptr_t(_ReturnAddress()) - t7::exe_base();
	if ((ra != kRetMirror[0] && ra != kRetMirror[1]) || r != kJin || side < 0 || side > 1)
		return r;
	if (!sel::is_moku(side))
		return r;
	MK_DLOG("moku model: side %d is Mokujin - the game's same-character costume rule left out (the other side keeps its own costume)", side);
	return 0x100 * (side + 1) + r; // two Mokujins read differently too (2026-12-23: the rule put P2's Jin underneath into 2P, and Simple Select
	                               // back to plain Jin kept it) - his set does not depend on the slot
}

// Simple Select's confirm 0x477090 has the same rule of its own (author 2026-12-23: Mokujin vs Mokujin, Simple Select P2 -> Jin = Jin in 2P):
// it compares the two player infos' characters (+0x10) and stock costumes directly and writes the pair's other one with the setter
// 0x3CD690(info, costume) at 0x4771C5. That one write is left out while a side plays Mokujin (moku_names.hpp's confirm hook sets the
// picks before the game's confirm runs)
constexpr uintptr_t kRetSsMirror = 0x4771CA;
using SetCostFn = void(__fastcall *)(uintptr_t, int);
SetCostFn g_setcost_orig = nullptr;
void __fastcall setcost_hook(uintptr_t info, int costume)
{
	if (uintptr_t(_ReturnAddress()) - t7::exe_base() == kRetSsMirror && (sel::is_moku(0) || sel::is_moku(1)))
		return void(MK_DLOG("moku model: Simple Select's same-character costume rule left out (costume %d not given; Mokujin plays)", costume));
	g_setcost_orig(info, costume);
}

void install()
{
	struct H { uintptr_t rva; std::vector<uint8_t> pro; void *hook; void **orig; const char *what; };
	const H hs[] = {
		{ 0x482CB0, { 0x48, 0x63, 0xC2, 0x4C, 0x69, 0xD0, 0x40, 0x04, 0x00, 0x00 }, (void *)&idx_hook, (void **)&g_idx_orig, "costume index" },
		{ 0x482C00, { 0x48, 0x63, 0xC2, 0x4C, 0x8D, 0x91, 0xE8, 0x01, 0x00, 0x00 }, (void *)&rec_hook, (void **)&g_rec_orig, "costume record" },
		{ 0x2C8620, { 0x83, 0xFA, 0x02, 0x72, 0x03, 0x33, 0xC0, 0xC3, 0x8B, 0xC2 }, (void *)&cfgchar_hook, (void **)&g_cfgchar_orig, "fight character read" },
		{ 0x3CD690, { 0x89, 0x91, 0xA8, 0xC0, 0x00, 0x00, 0xC3 }, (void *)&setcost_hook, (void **)&g_setcost_orig, "player costume set" },
	};
	for (const H &h : hs)
	{
		void *at = reinterpret_cast<void *>(t7::exe_base() + h.rva);
		if (coex::cmp(at, h.pro.data(), h.pro.size()) != 0 || MH_CreateHook(at, h.hook, h.orig) != MH_OK || MH_EnableHook(at) != MH_OK)
			logf("moku model: the %s hook is OFF (unexpected code)", h.what);
	}
	gb::g_dress_slot = &slot_for, gb::g_dress_done = &done;
	std::thread([] {
		while (!savesafe::ready())
			Sleep(500);
		for (int i = 0; i < 100 && !csf::g_platform.load(); ++i)
			Sleep(100);
		logf("moku model: his files are %s", mount() ? "ready" : "NOT ready - Mokujin keeps Jin's look");
	}).detach();
}
} // namespace moku::model
