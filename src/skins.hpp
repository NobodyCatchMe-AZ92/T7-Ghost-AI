// v2.0 W7 special skins (2026-12-14 ..; both builds since step 7, 2026-12-17). A skin = new assets in new paths
// (tools/w7sk/build.py) in one pak under t7ghost\skins\, mounted as a live entry; nothing of the game's is replaced.
// The player picks it as a Full Body item in Player Customization (step 1); hair, face and hats come with it (step 2); the
// save keeps the base character's outfit and progress.txt notes the slot (step 3); a fight that wears a noted slot shows
// the skin (step 4), the player's side or a Ghost's. All of it only once she is unlocked = the machine's reward 3
// (step 5), with her own name and portraits (step 6). Offline only. The first try (every Julia, through a spare preset) is
// gone since step 4 (2026-12-15).
// Since 2026-12-17 the code knows no single skin: WHAT a skin is stands in skins_table.hpp (one per base character), k = its index
// there, -1 = none.
// Public build: no switches - unlocked only by the rewards, always Julia online (until the author's online test passed), short log.
#pragma once
#include "skins_table.hpp"
namespace boss { bool ours(); uint64_t player_pose_now(); } // secret_boss.hpp, included later: the machine's fight (+ the player's win pose after her lose pose)
namespace skins {
#ifdef T7_PUBLIC
#define SK_DLOG(...) ((void)0) // a log line per voice line / picture / save: development only
#else
#define SK_DLOG(...) logf(__VA_ARGS__)
#endif
constexpr uint32_t kOrder = 1470; // above the machine's files
struct State // of one skin; game thread unless noted
{
	int live = -1;                     // its pak's csf::g_live index
	bool tried = false;                // mounting was tried (g_mount_once)
	bool in = false;                   // its item went into the game's list
	std::atomic<bool> unlocked{ false };
	uint64_t note[10] = {};            // checksum of the saved outfit that stands for the skin; 0 = none (step 3)
	unsigned pick_seq[10] = {};        // when a select screen last took this slot (gb::g_wear_seq counts; step 4)
	std::atomic<int> voice_bank{ 0 };  // 0 not asked for, 1 loading, 2 loaded, 3 failed
	uint32_t voice_bank_id = 0;
};
State g_st[kN];
bool g_failed = false;            // a function we need could not be hooked: every skin stays hidden
bool any_in()
{
	for (const State &t : g_st)
		if (t.in)
			return true;
	return false;
}
std::atomic<int> g_worn{ 0 };     // fight sides that wore a skin this session (F1 status)

// dev A/B switch (2026-12-15, the purchase crash): everything of the skins off - no item, no hooks ([debug] skins_off,
// read at the start; g_off_next = what the next start will do)
#ifdef T7_PUBLIC
constexpr bool g_off = false;
#else
bool g_off = false, g_off_next = false;
void load_dev_lock(); // step 5: its dev switch
void load_cfg()
{
	g_off = g_off_next = GetPrivateProfileIntW(L"debug", L"skins_off", 0, (g_dir + L"t7ghost.ini").c_str()) != 0;
	load_dev_lock();
	logf("skins: %s", g_off ? "ALL OFF this session (dev switch)" : "on");
}
void save_off(bool off)
{
	g_off_next = off;
	WritePrivateProfileStringW(L"debug", L"skins_off", off ? L"1" : L"0", (g_dir + L"t7ghost.ini").c_str());
}
#endif

std::mutex g_mount_once; // the start's own thread and the game thread may both ask
void voice_load(int k); // its voice bank, below
void moku_voice_load(); // Mokujin's voice bank (2026-12-23), below
bool mount(int k)
{
	const Skin &s = kSkins[k];
	State &t = g_st[k];
	std::lock_guard once(g_mount_once);
	if (t.live >= 0 || t.tried)
		return t.live >= 0;
	t.tried = true;
	const std::wstring path = g_dir + s.pak;
	if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
		return logf("skins: file missing for %s - the costume stays", s.name), false;
	std::lock_guard mk(csf::g_mount_mx);
	const uintptr_t self = csf::g_platform.load();
	const int before = csf::g_nlive.load();
	if (self && csf::mount_live(self, path, kOrder, L"addon:skin-" + std::to_wstring(k + 1), std::string("special skin ") + s.name) && csf::g_nlive.load() > before)
		t.live = before;
	else
		logf("skins: %s's file could not be loaded into the game", s.name);
	return t.live >= 0;
}

// ================================================================ integration step 1 (2026-12-14): the Full Body item
// The first one: "Michelle Chang" in Julia's Player Customization (author's answers 2026-12-14: hair / face fixed to Michelle's with
// it (step 2), hats / glasses / accessories allowed, no tinting, the save keeps Julia's default 1P outfit (step 3)).
// The item list customize_item_data ([0x34CE870], records of 0x40, the research notes 15.6) is GROUPED BY CHARACTER: the record goes
// after Julia's last Full Body item, as a copy of jul_bdf_bikini's (a Full Body item of hers with its own name key, link
// 0) with our id, name and name key. Its name ("t7g_sk_michelle") is answered by the text hook, its thumbnail
// CUS_ITEM_JUL_BDF_MICHELLE is in the skin's pak.
constexpr uintptr_t kItemList = 0x34CE870;
constexpr int kSlotFullBody = 9; // the LIVE list's slot (the file's 10 - 1)
const char *(*g_text_prev)(const char *) = nullptr;

const char *item_text(const char *key)
{
	for (const Skin &s : kSkins)
		if (strcmp(key, s.item_key) == 0)
			return s.item_text;
	return g_text_prev ? g_text_prev(key) : nullptr;
}

// HOW (2026-12-15, author: "the solution we previously had ... investigate TKDataPatcher"): the record goes into the list's
// DATA while the game loads it, as TKDataPatcher's items do (that tool patches the file on disk; we change no file).
// The game reads Binary/list/customize_item_data.bin, then calls the list's finish function 0x324CE0 once (offsets ->
// pointers, slot - 1, the characters' index tables), and only after all lists are finished takes its reference checksums
// (0x33A5B0 -> 0x297550; the research notes 15.14). So the record is put in right BEFORE the finish function: the game itself then
// converts and indexes it. After that the list is never touched again - no taking out, no putting back, also online.
// Too late (the list was finished before our hook) = no items this session.
constexpr uintptr_t kFinishItems = 0x324CE0;
void(__fastcall *g_finish_orig)(uintptr_t) = nullptr;

bool hooks_fit(); // below: are the functions we need as we know them?
std::mutex g_hook_mx;    // install() (the mod's thread) and the list's load (the game's) come in either order
bool g_hooked = false;   // install() is through; then g_failed says whether every hook is in place
void add_records(uintptr_t self)
{
	int want = 0;
	bool has_pak[kN] = {};
	for (int k = 0; k < kN; ++k)
	{
		has_pak[k] = GetFileAttributesW((g_dir + kSkins[k].pak).c_str()) != INVALID_FILE_ATTRIBUTES;
		want += has_pak[k];
		if (!has_pak[k])
			logf("skins: %ls is missing in the t7ghost folder - no %s item", kSkins[k].pak, kSkins[k].name);
	}
	if (!want)
		return;
	if (std::lock_guard lk(g_hook_mx); g_hooked ? g_failed : !hooks_fit())
		return void(logf("skins: no items"));
	uint64_t live = 0;
	const uintptr_t field = csf::image_field(self);
	uint16_t n = 0;
	uint8_t done = 1;
	if (!field || !t7::rd(field, live) || !live || !t7::rd(uintptr_t(live) + 8, n) || !t7::rd(uintptr_t(live) + 0xA, done))
		return void(logf("skins: the item list could not be read while loading - no items"));
	if (done)
		return void(logf("skins: the item list was already finished - no items"));
	if (n < 1000 || n >= 0xFFFF - kN)
		return void(logf("skins: the item list has %u records - no items", unsigned(n)));
	uint8_t *buf = new uint8_t[0x10 + (size_t(n) + want) * 0x40](); // never freed (1.5 MB, once)
	if (!t7::safe_copy(buf, uintptr_t(live), 0x10 + size_t(n) * 0x40))
		return void((delete[] buf, logf("skins: the item list could not be read - no items")));
	auto rec = [&](size_t i) { return buf + 0x10 + i * 0x40; };
	// the file's text fields are offsets from the image's start; the texts stay where the game loaded them, so every offset
	// is moved by (the game's image - ours): the finish function's "+ image" then gives the right address
	const uint64_t move = uint64_t(live) - uintptr_t(buf);
	auto add = [&](uint8_t *q) { uint64_t v; memcpy(&v, q, 8), v += move, memcpy(q, &v, 8); };
	add(buf);
	for (int i = 0; i < n; ++i)
		add(rec(i) + 8), add(rec(i) + 0x18), add(rec(i) + 0x38);
	bool put[kN] = {};
	int added = 0;
	for (int k = 0; k < kN; ++k) // each one behind its own character's last Full Body item
	{
		const Skin &s = kSkins[k];
		if (!has_pak[k])
			continue;
		int tmpl = -1, at = -1;
		bool twice = false;
		for (int i = 0; i < n; ++i)
		{
			uint32_t id = 0;
			memcpy(&id, rec(i), 4);
			twice |= id == s.item;
			if (rec(i)[0x10] != s.ch)
				continue;
			if (id == s.item_template)
				tmpl = i;
			if (rec(i)[0x11] == kSlotFullBody + 1) // the file's numbering here: the finish function takes 1 off
				at = i + 1;
		}
		if (twice)
			logf("skins: the item list already holds id %u - no %s item", s.item, s.name);
		else if (tmpl < 0 || at < 0)
			logf("skins: %s's Full Body items were not found - no %s item", s.base, s.name);
		if (twice || tmpl < 0 || at < 0)
			continue;
		uint8_t r[0x40];
		memcpy(r, rec(tmpl), 0x40);
		memmove(rec(at + 1), rec(at), (size_t(n) - at) * 0x40);
		const uint32_t id = s.item, link = 0, unlock = 0; // (hidden until it is unlocked: on the page, step 5 below)
		const uint64_t pn = uintptr_t(s.item_name) - uintptr_t(buf), pk = uintptr_t(s.item_key) - uintptr_t(buf);
		memcpy(r, &id, 4), memcpy(r + 8, &pn, 8), memcpy(r + 0x14, &link, 4), memcpy(r + 0x18, &pk, 8), memcpy(r + 0x24, &unlock, 4);
		// a base item (fields per TKDataPatcher's documentation, the research notes 15.6): group +0x20 -249, NO colour slots +0x29
		// (author: no tinting), package +0x2C -255 = base, price +0x30 0
		const int32_t group = -249, price = 0;
		memcpy(r + 0x20, &group, 4), r[0x29] = 0, r[0x2C] = uint8_t(-255 & 0xFF), memcpy(r + 0x30, &price, 4);
		memcpy(rec(at), r, 0x40);
		put[k] = true, ++n, ++added;
		logf("skins: item \"%s\" (id %u, %s) put into the item list while the game loads it: record %d, list %u -> %u", s.item_text, s.item,
			s.item_name, at, unsigned(n - 1), unsigned(n));
	}
	if (!added)
		return void(delete[] buf);
	memcpy(buf + 8, &n, 2);
	*reinterpret_cast<volatile uint64_t *>(field) = uintptr_t(buf);
	for (int k = 0; k < kN; ++k)
		g_st[k].in = put[k];
}

void __fastcall finish_hook(uintptr_t self)
{
	uint64_t obj = 0;
	if (!g_off && t7::rd(t7::exe_base() + kItemList, obj) && uintptr_t(obj) == self)
		add_records(self);
	g_finish_orig(self);
	int32_t com = 0;
	t7::rd(self + 0x208, com);
	for (const Skin &s : kSkins)
	{
		int32_t st = 0, ct = 0;
		t7::rd(self + 0x40 + s.ch * 4, st), t7::rd(self + 0x124 + s.ch * 4, ct);
		logf("skins: the game finished the item list: %s's items %d + %d, common from %d", s.base, st, ct, com);
	}
}

// as early as the mod can: before the game loads its lists
void install_early()
{
	if (g_off)
		return;
	void *f = reinterpret_cast<void *>(t7::exe_base() + kFinishItems);
	static const uint8_t pro[] = { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18 };
	const bool ok = coex::cmp(f, pro, sizeof pro) == 0 && MH_CreateHook(f, reinterpret_cast<void *>(&finish_hook),
		reinterpret_cast<void **>(&g_finish_orig)) == MH_OK && MH_EnableHook(f) == MH_OK;
	uint64_t obj = 0, live = 0;
	uint8_t done = 0;
	const uintptr_t field = t7::rd(t7::exe_base() + kItemList, obj) && obj ? csf::image_field(uintptr_t(obj)) : 0;
	if (field && t7::rd(field, live) && live)
		t7::rd(uintptr_t(live) + 0xA, done);
	logf("skins: item list hook %s (the list now: %s)", ok ? "on" : "FAILED", !obj ? "not made yet" : !live ? "made, not read yet" :
		done ? "ALREADY FINISHED - no items this session" : "read, not finished yet");
}

#ifndef T7_PUBLIC
// the game's nine "data is valid" bytes (read only; which check failed when it closes itself)
void valid_bytes()
{
	uint64_t o = 0;
	uint8_t v[9] = {};
	if (t7::rd(t7::exe_base() + 0x34CE320, o) && o && t7::safe_copy(v, uintptr_t(o), 9))
		logf("skins: the game's validity bytes 0-8: %d %d %d %d %d %d %d %d %d", v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8]);
}
#endif

// The skin's files (thumbnail, model): mounted by the start's own thread as soon as the save is read (main menu), and
// asked for again by everything that loads an outfit. (Author's test 2026-12-15: mounted by items_frame only, which does
// not run in the menus, they came 2 s after the first fight had asked for her body -> Michelle was invisible.) Online only
// with the switch below; they replace no file of the game. true = they can be loaded now.
#if defined(T7_TESTER) // the testers' build (author 2026-12-24): semi-online always, no switch (own side, display / sound only - side_may)
constexpr bool online_allowed() { return true; }
#elif defined(T7_PUBLIC)
constexpr bool online_allowed() { return false; }
#else
std::atomic<int> g_online{ 0 }; // F1 (dev), [debug] skin_online: 1 = also online, see side_may
bool online_allowed() { return g_online.load() != 0; }
#endif
bool files_on(int k)
{
	State &t = g_st[k];
	if (g_off || !t.in || g_failed || !csf::g_platform.load() || !mount(k))
		return false;
	const bool on = online_allowed() || !csf::online_now();
	if (csf::g_live[t.live].active.exchange(on) != on)
		logf("skins: %s's files are %s", kSkins[k].name, on ? "on" : "off (online)");
	return on;
}
void setup() // once, the start's own thread
{
	if (g_off || !any_in() || g_failed)
		return;
	if (auto prev = csf::g_text_extra.load(); prev != &item_text)
		g_text_prev = prev, csf::g_text_extra = &item_text;
	for (int i = 0; i < 100 && !csf::g_platform.load(); ++i)
		Sleep(100);
	for (int k = 0; k < kN; ++k)
		if (g_st[k].in)
			logf("skins: %s's files are %s", kSkins[k].name, files_on(k) ? "ready" : "NOT ready - the item has no thumbnail and cannot be worn");
}
// game thread, every frame
void items_frame()
{
	for (int k = 0; k < kN; ++k)
		if (g_st[k].live >= 0)
			files_on(k);
}

// ================================================================ integration step 2 (2026-12-15): her face and hair come
// with the body (author on Michelle: hair fixed to hers; hats / glasses / accessories stay the player's). No hidden items: the
// records of Julia's face and hair stay what they are, only the FILES loaded for them change while the body is worn.
// Slots at run time are the file's MINUS ONE (the game renumbers them when it converts the list): 1 hair, 5 face,
// 8 upper, 9 full body, 10 lower. (the research notes 15.12)
//  - the customization preview: object [0x34D5C18], char +0xC8, worn records +0x1A0 + slot * 8, item set +0x168. Every
//    item's asset comes through 0x417C10(self, record) (synchronous): Julia's hair / face record -> hers while the
//    worn full body is ours. Equip 0x418680 / take off 0x417F50 (nested, with the game's exclusion rules inside): after
//    the outermost one, if ours went on or off, hair and face are loaded again the way the game reloads a slot
//    (0x419DF0: 0x417C10 -> 0x40CC10 -> 0x414A30 = show the slot: hats that hide hair, the mesh).
//  - the customization's first load 0x40FE90 (saved record: 0x20 per slot) and a fight's 0x40F510 (outfit: rows of 0x1C
//    from +8, item id encoded by 0x4AD5E0): both build each file's path with 0x406BF0(out, item name, chr code, slot).
constexpr uintptr_t kLoadCci = 0x417C10, kEquip = 0x418680, kTakeOff = 0x417F50, kTearDown = 0x413FD0 /* the preview goes: its model first, then all 19 slots are taken off */, kSetPut = 0x40CC10, kShowSlot = 0x414A30,
	kCustomLoad = 0x40FE90, kFightLoad = 0x40F510,
	kItemPath = 0x406BF0, kPathRetCustom = 0x410169, kPathRetFight = 0x40F6CE, kEncodeId = 0x4AD5E0, kRecOf = 0x2F9300,
	kCustomMgr = 0x34CE668;
constexpr int kSlotHat = 0, kSlotHair = 1, kSlotFullHead = 2, kSlotGlasses = 4, kSlotFace = 5, kSlotUpper = 8, kSlotBody = 9, kSlotLower = 10;
const char *own_name(const char *name, const char *of, std::span<const char *const> list, const char *end, char (&out)[64])
{
	const size_t n = of ? strlen(of) : 0;
	if (!name || !n || strncmp(name, of, n) != 0)
		return nullptr;
	for (const char *h : list)
		if (!strcmp(name + n, h))
			return snprintf(out, sizeof out, "%s%s%s", of, h, end), out;
	return nullptr;
}
const char *hat_name(int k, const char *name) // the skin's version of a hat item's name; null = none. Game thread (one buffer)
{
	static char out[64];
	return own_name(name, kSkins[k].hat_of, kSkins[k].hats, kSkins[k].hat_end, out);
}
const char *gla_name(int k, const char *name) // .. of a glasses item (skins with a face of their own shape)
{
	static char out[64];
	return own_name(name, kSkins[k].gla_of, kSkins[k].glasses, kSkins[k].hat_end, out);
}
using FnCci = uintptr_t(__fastcall *)(uintptr_t, uintptr_t);
using FnEquip = uintptr_t(__fastcall *)(uintptr_t, uintptr_t, uintptr_t, uintptr_t);
using FnOff = uintptr_t(__fastcall *)(uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t);
using FnLoad7 = uintptr_t(__fastcall *)(uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t);
using FnPath = uintptr_t(__fastcall *)(uintptr_t, const char *, uintptr_t, uintptr_t);
FnCci g_cci_orig = nullptr;
FnEquip g_equip_orig = nullptr;
FnOff g_off_orig = nullptr;
using FnDown = uintptr_t(__fastcall *)(uintptr_t);
FnDown g_down_orig = nullptr;
FnLoad7 g_cload7_orig = nullptr, g_fload_orig = nullptr;
FnPath g_path_orig = nullptr;
// all game thread
int g_depth = 0;            // equip / take-off calls nested in each other
bool g_dressed = false;     // the preview's hair and face are the skin's now
bool g_bare = false;        // .. and its face is the one without its own glasses
bool g_path_bare = false;   // the outfit being loaded has a glasses item
int g_path_custom = -1, g_path_fight = -1; // the skin whose body the outfit being loaded has
uint8_t g_sub_rec[4][0x40]; // the skin's hair / face / hat / glasses: the worn record with its file's name
char g_sub_hat[64], g_sub_gla[64];

uintptr_t worn(uintptr_t self, int slot)
{
	uint64_t r = 0;
	return t7::rd(self + 0x1A0 + slot * 8, r) ? uintptr_t(r) : 0;
}
int shown_skin(uintptr_t self) // the skin of the character in the preview, -1 = it has none
{
	int32_t ch = -1;
	return self && t7::rd(self + 0xC8, ch) ? skin_of(ch) : -1;
}
bool body_worn(uintptr_t self, int k)
{
	const uintptr_t r = worn(self, kSlotBody);
	uint32_t id = 0;
	return r && t7::rd(r, id) && id == kSkins[k].item;
}

uintptr_t __fastcall cci_hook(uintptr_t self, uintptr_t rec)
{
	uint8_t slot = 0xFF;
	const int k = rec ? shown_skin(self) : -1;
	if (k >= 0 && t7::rd(rec + 0x11, slot) && (slot == kSlotHair || slot == kSlotFace || slot == kSlotHat || (slot == kSlotGlasses && kSkins[k].gla_of)) && body_worn(self, k))
	{
		const char *nm = slot != kSlotFace ? kSkins[k].hair : kSkins[k].face_bare && worn(self, kSlotGlasses) ? kSkins[k].face_bare : kSkins[k].face;
		if (slot == kSlotHat || slot == kSlotGlasses)
		{
			uint64_t o = 0;
			char was[64] = {};
			const bool hat = slot == kSlotHat;
			nm = t7::rd(rec + 8, o) && o && t7::safe_copy(was, uintptr_t(o), sizeof was - 1) ? hat ? hat_name(k, was) : gla_name(k, was) : nullptr;
			if (nm)
				strcpy_s(hat ? g_sub_hat : g_sub_gla, nm), nm = hat ? g_sub_hat : g_sub_gla;
		}
		uint8_t *r = g_sub_rec[slot == kSlotFace ? 1 : slot == kSlotHat ? 2 : slot == kSlotGlasses ? 3 : 0];
		if (nm && t7::safe_copy(r, rec, 0x40))
		{
			const uint64_t at = uintptr_t(nm);
			memcpy(r + 8, &at, 8);
			if (const uintptr_t o = g_cci_orig(self, uintptr_t(r)))
				return o;
			logf("skins: %s could not be loaded - %s's own stays", nm, kSkins[k].base);
		}
	}
	return g_cci_orig(self, rec);
}

// the preview's hair and face follow the body
void dress(uintptr_t self)
{
	const int k = shown_skin(self);
	if (k < 0)
		return;
	const bool want = body_worn(self, k);
	const bool bare = want && kSkins[k].face_bare && worn(self, kSlotGlasses), only_face = want && g_dressed;
	if ((want == g_dressed && bare == g_bare) || worn(self, kSlotFullHead)) // a full-head item hides both: when it comes off this runs again
		return;
	const uintptr_t b = t7::exe_base();
	uint64_t set = 0;
	if (!t7::rd(self + 0x168, set) || !set)
		return;
	int done = 0;
	for (int slot : { kSlotHair, kSlotFace, kSlotGlasses, kSlotHat }) // the hat last: it brings its own hair
	{
		if ((only_face && slot != kSlotFace) || (slot == kSlotGlasses && !kSkins[k].gla_of))
			continue;
		const uintptr_t rec = worn(self, slot);
		uint64_t name = 0;
		const uintptr_t cci = rec ? cci_hook(self, rec) : 0;
		if (!cci || !t7::rd(rec + 8, name))
			continue;
		reinterpret_cast<void(__fastcall *)(uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t)>(b + kSetPut)(uintptr_t(set), 0, cci, slot, uintptr_t(name));
		reinterpret_cast<void(__fastcall *)(uintptr_t, int)>(b + kShowSlot)(self, slot);
		++done;
	}
	g_dressed = want, g_bare = bare;
	SK_DLOG("skins: preview: %s's %s (%d loaded)%s", want ? kSkins[k].name : kSkins[k].base, only_face ? "face" : kSkins[k].gla_of ? "hair, face, glasses and hat" : "hair, face and hat", done, bare ? ", own glasses off" : "");
}

uintptr_t __fastcall equip_hook(uintptr_t self, uintptr_t rec, uintptr_t dflt, uintptr_t cci)
{
	++g_depth;
	const uintptr_t r = g_equip_orig(self, rec, dflt, cci);
	if (--g_depth == 0)
		dress(self);
	return r;
}
uintptr_t __fastcall off_hook(uintptr_t self, uintptr_t slot, uintptr_t a, uintptr_t c, uintptr_t d)
{
	++g_depth;
	const uintptr_t r = g_off_orig(self, slot, a, c, d);
	if (--g_depth == 0)
		dress(self);
	return r;
}
// Leaving the customization (or opening another character): there is no model any more while the slots are emptied one by one, so nothing may be shown
// on it. Without this the glasses coming off brought his own face back = the game's crash of 2026-12-18 (0x57036A through 0x414A30)
uintptr_t __fastcall down_hook(uintptr_t self)
{
	++g_depth;
	const uintptr_t r = g_down_orig(self);
	if (--g_depth == 0)
		g_dressed = g_bare = false;
	return r;
}

// ================================================================ integration step 3 (2026-12-15): saving (author: "the
// default 1P outfit plus the slot's other items" is what the save keeps). the research notes 15.15.
// The customization works on a WORKING COPY of the character's ten outfits (customize data [0x34CE668] + 0x20, 0x280 each,
// rows of 0x20: item id, link, colour mask, colours); the data that goes to the file is elsewhere (0x2F9300 gives a slot's
// record there). So Michelle's body lives in the working copy only:
//  - saving (0x2FA0B0 copies all ten over; 0x2F89D0 = copy a slot to another, then all ten): right after it, before the
//    game's own check and the write, every slot with her body gets Julia's default upper + lower (the rows the game itself
//    gives a fresh slot) and is noted in progress.txt with a checksum of what was saved. A slot saved without her, or
//    deleted, loses its note.
//  - opening a character (0x2FA590 fills the working copy): a noted slot whose saved outfit still has that checksum gets
//    her body back, in the working copy only. Changed without the mod, or another save file = the note does not count.
//  - the customization's first load (0x40FE90) reads the saved record: it gets a copy with her body instead.
//  - "anything changed?" (0x2F96F0: working copy against saved) compares the slot's saved form.
//  - last line of defence: before any customization file is written it is looked through for her item (write_check).
constexpr uintptr_t kOpenChar = 0x2FA590, kCommit = 0x2FA0B0, kCopySlot = 0x2F89D0, kSaveFile = 0x2F9FE0, kDelete = 0x2F8DA0,
	kResetAll = 0x2F94E0, kChanged = 0x2F96F0, kRecRetCustom = 0x40FF84, kRecRetFight = 0x40C150, kPreviewObj = 0x34D5C18;
constexpr uint32_t kRow = 0x20, kOutfit = 0x280, kHalf = 0x2653BD0;
using FnRec = uintptr_t(__fastcall *)(uintptr_t, uintptr_t, int, int);
using FnOpen = uintptr_t(__fastcall *)(uintptr_t, int);
using FnIo = uintptr_t(__fastcall *)(uintptr_t, uintptr_t);
using FnIo4 = uintptr_t(__fastcall *)(uintptr_t, uintptr_t, int, int);
using FnChanged = uintptr_t(__fastcall *)(uintptr_t, int, int);
FnRec g_rec_orig = nullptr;
FnOpen g_open_orig = nullptr, g_reset_orig = nullptr;
FnIo g_commit_orig = nullptr, g_save_orig = nullptr;
FnIo4 g_copy_orig = nullptr, g_delete_orig = nullptr;
FnChanged g_changed_orig = nullptr;
// game thread
bool g_notes_read = false;
int g_work_of = -1;         // the skin whose base character is open in the customization (one working copy for all characters)
unsigned g_in_work = 0;     // slots of that working copy the skin was put into (or seen in)
bool g_copying = false;     // inside 0x2F89D0: its write comes next

uint64_t sum(const uint8_t *r)
{
	uint64_t h = 1469598103934665603ull;
	for (uint32_t i = 0; i < kOutfit; ++i)
		h = (h ^ r[i]) * 1099511628211ull;
	return h ? h : 1;
}
void notes_read()
{
	if (g_notes_read)
		return;
	g_notes_read = true;
	for (int k = 0; k < kN; ++k)
	{
		const std::string t = modes::get_str(kSkins[k].note_key);
		for (const char *p = t.c_str(); *p;)
		{
			int slot = 0;
			unsigned long long h = 0;
			if (sscanf_s(p, "%d:%llx", &slot, &h) == 2 && slot >= 1 && slot <= 10)
				g_st[k].note[slot - 1] = h;
			p = strchr(p, ',');
			if (!p)
				break;
			++p;
		}
	}
}
void note_set(int k, int slot, uint64_t h)
{
	notes_read();
	uint64_t (&note)[10] = g_st[k].note;
	if (note[slot] == h)
		return;
	note[slot] = h;
	std::string t;
	for (int i = 0; i < 10; ++i)
		if (note[i])
		{
			char b[40];
			sprintf_s(b, "%s%d:%016llx", t.empty() ? "" : ",", i + 1, (unsigned long long)note[i]);
			t += b;
		}
	modes::set_str(kSkins[k].note_key, t);
	logf("skins: custom %d of %s is %s %s%s", slot + 1, kSkins[k].base, h ? "noted as" : "no longer", kSkins[k].name, h ? " (progress.txt)" : "");
}

uint32_t body_of(const uint8_t *r) { uint32_t id; memcpy(&id, r + kSlotBody * kRow, 4); return id; }
void to_base(int k, uint8_t *r) // an outfit with the skin's body -> what is saved for it
{
	memset(r + kSlotBody * kRow, 0, kRow), memset(r + kSlotUpper * kRow, 0, kRow), memset(r + kSlotLower * kRow, 0, kRow);
	memcpy(r + kSlotUpper * kRow, &kSkins[k].def_upper, 4), memcpy(r + kSlotLower * kRow, &kSkins[k].def_lower, 4);
}
void to_skin(int k, uint8_t *r)
{
	memset(r + kSlotBody * kRow, 0, kRow), memset(r + kSlotUpper * kRow, 0, kRow), memset(r + kSlotLower * kRow, 0, kRow);
	memcpy(r + kSlotBody * kRow, &kSkins[k].item, 4);
}
uint8_t *saved_rec(uintptr_t mgr, int k, int slot) { return reinterpret_cast<uint8_t *>(g_rec_orig(mgr, 0, kSkins[k].ch, slot)); }
uint8_t *work_rec(uintptr_t mgr, int slot) { return reinterpret_cast<uint8_t *>(mgr + 0x20 + uintptr_t(slot) * kOutfit); }
bool is_saved(uintptr_t mgr, int k, int slot) // the game's "this slot is saved" bit
{
	uint16_t m = 0;
	const uint8_t *r = saved_rec(mgr, k, 0);
	return r && t7::rd(uintptr_t(r) - 0x2C + 2, m) && (m >> slot & 1);
}
// whose working copy is it? (0x2FA590 leaves the address of the character's saved outfits at +0x1920) -1 = a character without a skin
int work_skin(uintptr_t mgr)
{
	uint64_t at = 0;
	if (!t7::rd(mgr + 0x1920, at) || !at)
		return -1;
	for (int k = 0; k < kN; ++k)
		if (uintptr_t(at) == uintptr_t(saved_rec(mgr, k, 0)))
			return k;
	return -1;
}
// does this saved slot stand for the skin? (a fight asks this too, step 4)
bool carries(uintptr_t mgr, int k, int slot)
{
	notes_read();
	const State &t = g_st[k];
	if (!t.unlocked || g_off || !t.in || g_failed || !g_rec_orig || slot < 0 || slot > 9 || !t.note[slot] || !is_saved(mgr, k, slot))
		return false;
	const uint8_t *r = saved_rec(mgr, k, slot);
	return r && sum(r) == t.note[slot];
}

// ================================================================ integration step 5 (2026-12-15): the unlock. An item is
// one of the machine's rewards (Michelle: 3): until then it is left out of its character's item list ON THE PAGE, while the game's list itself is never
// touched (the research notes 15.14). The page, its thumbnails and "does this character have such items" all ask two functions:
// 0x323DB0(list, char, slot, out array of record pointers) and 0x323570(list, char, slot) = how many; the page builds its
// thumbnails again when that number changed, so it appears without a restart.
// Locked = also no saved outfit with the skin: those show the base character, their notes stay (unlocked again = the skin again).
// The answer changes only on the main menu (never while the customization is open).
constexpr uintptr_t kListSlot = 0x323DB0, kCountSlot = 0x323570;
bool on_page(int k) { return g_st[k].unlocked && !g_failed; } // (failed = one of the hooks below is missing: it stays hidden)
#ifndef T7_PUBLIC
std::atomic<int> g_dev_lock{ 0 }; // F1 (dev), all skins: 0 = by the rewards, 1 = locked, 2 = unlocked ([debug] skin_lock)
#endif
void copy_saves_once(); // below
void unlock_tick() // game thread, every main-menu frame
{
	static bool first = true;
	bool any = false;
	for (int k = 0; k < kN; ++k)
	{
		bool on = unlk::machine_owns(kSkins[k].reward - 1); // 2026-12-20: by name (unlocks.hpp kMachine)
#ifndef T7_PUBLIC
		if (const int dev = g_dev_lock.load())
			on = dev == 2;
#endif
		if (g_st[k].unlocked.exchange(on) != on || first)
			logf("skins: %s is %s", kSkins[k].name, on ? "unlocked" : "locked");
		if (on)
			any = true, voice_load(k);
	}
	moku_voice_load(); // once his files answer (both builds; his cell needs the unlock anyway)
	first = false;
	static bool copied = false; // the save files: a copy before a skin can be saved in an outfit for the first time
	if (any && !std::exchange(copied, true))
		std::thread(&copy_saves_once).detach();
}
#ifndef T7_PUBLIC
void set_online(int v)
{
	g_online = v;
	WritePrivateProfileStringW(L"debug", L"skin_online", std::to_wstring(v).c_str(), (g_dir + L"t7ghost.ini").c_str());
	logf("skins: online: %s", v ? "on (test)" : "off");
}
void load_dev_lock() { g_online = GetPrivateProfileIntW(L"debug", L"skin_online", 0, (g_dir + L"t7ghost.ini").c_str()) == 1;  g_dev_lock = std::clamp(int(GetPrivateProfileIntW(L"debug", L"skin_lock", 0, (g_dir + L"t7ghost.ini").c_str())), 0, 2); }
void set_dev_lock(int v)
{
	g_dev_lock = v;
	WritePrivateProfileStringW(L"debug", L"skin_lock", std::to_wstring(v).c_str(), (g_dir + L"t7ghost.ini").c_str());
}
#endif
using FnListSlot = uintptr_t(__fastcall *)(uintptr_t, int, int, uintptr_t);
using FnCountSlot = int(__fastcall *)(uintptr_t, int, int);
FnListSlot g_list_orig = nullptr;
FnCountSlot g_count_orig = nullptr;
uintptr_t __fastcall list_hook(uintptr_t list, int ch, int slot, uintptr_t out)
{
	const uintptr_t r = g_list_orig(list, ch, slot, out);
	const int k = slot == kSlotBody ? skin_of(ch) : -1;
	if (k < 0 || !g_st[k].in || on_page(k))
		return r;
	uint64_t data = 0;
	int32_t n = 0;
	if (!t7::rd(out, data) || !data || !t7::rd(out + 8, n) || n < 1 || n > 4096)
		return r;
	uint64_t *e = reinterpret_cast<uint64_t *>(uintptr_t(data)); // this caller's own array
	int keep = 0;
	for (int i = 0; i < n; ++i)
	{
		uint32_t id = 0;
		if (e[i] && t7::rd(uintptr_t(e[i]), id) && id == kSkins[k].item)
			continue;
		e[keep++] = e[i];
	}
	if (keep != n)
		*reinterpret_cast<int32_t *>(out + 8) = keep;
	return r;
}
int __fastcall count_hook(uintptr_t list, int ch, int slot)
{
	const int n = g_count_orig(list, ch, slot);
	const int k = slot == kSlotBody ? skin_of(ch) : -1;
	return k >= 0 && g_st[k].in && !on_page(k) && n > 0 ? n - 1 : n;
}

// after the working copy went into the data to be saved, before the write
void after_commit(uintptr_t mgr)
{
	const int k = work_skin(mgr);
	if (k < 0)
		return;
	if (g_work_of != k)
		g_work_of = k, g_in_work = 0;
	uint64_t (&note)[10] = g_st[k].note;
	int32_t cur = -1, edit = -1;
	uint64_t pv = 0;
	uint8_t pic = 0;
	t7::rd(mgr + 0x4CC4844, cur);
	if (t7::rd(t7::exe_base() + kPreviewObj, pv) && pv && t7::rd(uintptr_t(pv) + 0x2E9, pic) && pic)
		t7::rd(mgr + 0x1D088, edit); // the slot whose picture is being saved
	for (int s = 0; s < 10; ++s)
	{
		uint8_t *r = saved_rec(mgr, k, s);
		const bool counts = is_saved(mgr, k, s) || s == cur || s == edit;
		if (body_of(r) == kSkins[k].item)
		{
			to_base(k, r);
			g_in_work |= 1u << s;
			note_set(k, s, counts ? sum(r) : 0);
			logf("skins: custom %d of %s: the save gets %s's default outfit + the other items", s + 1, kSkins[k].base, kSkins[k].base);
		}
		else
		{
			notes_read();
			// the skin was in this slot and is not any more, or the slot holds something else now
			if (note[s] && ((g_in_work >> s & 1) || !counts || sum(r) != note[s]))
				note_set(k, s, 0);
			g_in_work &= ~(1u << s);
		}
	}
}

uintptr_t __fastcall open_hook(uintptr_t mgr, int ch)
{
	const uintptr_t r = g_open_orig(mgr, ch);
	g_in_work = 0;
	const int k = g_work_of = skin_of(ch);
	if (k < 0 || work_skin(mgr) != k)
		return r;
	int n = 0;
	for (int s = 0; s < 10; ++s)
		if (carries(mgr, k, s))
		{
			if (!files_on(k))
			{
				logf("skins: custom %d of %s is %s's, but the skin's files are not there - %s's outfit is shown", s + 1, kSkins[k].base, kSkins[k].name, kSkins[k].base);
				continue;
			}
			to_skin(k, work_rec(mgr, s)), g_in_work |= 1u << s, ++n;
		}
	SK_DLOG("skins: %s's customization opened: %d slot(s) with %s", kSkins[k].base, n, kSkins[k].name);
	return r;
}
uintptr_t __fastcall commit_hook(uintptr_t mgr, uintptr_t task)
{
	const uintptr_t r = g_commit_orig(mgr, task);
	after_commit(mgr);
	return r;
}
uintptr_t __fastcall copy_hook(uintptr_t mgr, uintptr_t task, int from, int to)
{
	g_copying = true;
	const uintptr_t r = g_copy_orig(mgr, task, from, to);
	g_copying = false;
	return r;
}
uintptr_t __fastcall save_hook(uintptr_t mgr, uintptr_t task)
{
	if (g_copying)
		g_copying = false, after_commit(mgr);
	return g_save_orig(mgr, task);
}
uintptr_t __fastcall delete_hook(uintptr_t mgr, uintptr_t task, int ch, int slot)
{
	if (const int k = skin_of(ch); k >= 0 && slot >= 0 && slot < 10)
		note_set(k, slot, 0);
	return g_delete_orig(mgr, task, ch, slot);
}
uintptr_t __fastcall reset_hook(uintptr_t mgr, int ch) // the game found a character's saved pictures damaged: all ten reset
{
	if (const int k = skin_of(ch); k >= 0)
		for (int s = 0; s < 10; ++s)
			note_set(k, s, 0);
	return g_reset_orig(mgr, ch);
}
uintptr_t __fastcall changed_hook(uintptr_t mgr, int ch, int slot)
{
	const int k = slot < 0 || slot > 9 ? -1 : work_skin(mgr);
	if (k < 0)
		return g_changed_orig(mgr, ch, slot);
	uint8_t *w = work_rec(mgr, slot);
	const bool has = body_of(w) == kSkins[k].item, shown = g_work_of == k && (g_in_work >> slot & 1) && carries(mgr, k, slot);
	if (has != shown)
		return 1;
	if (!has)
		return g_changed_orig(mgr, ch, slot);
	uint8_t keep[kOutfit];
	memcpy(keep, w, kOutfit);
	to_base(k, w);
	const uintptr_t r = g_changed_orig(mgr, ch, slot);
	memcpy(w, keep, kOutfit);
	return r;
}
// the customization's first load asks for the saved outfit: a copy with her body (the saved data stays as it is)
uintptr_t __fastcall rec_hook(uintptr_t mgr, uintptr_t task, int ch, int slot)
{
	const uintptr_t r = g_rec_orig(mgr, task, ch, slot);
	static uint8_t copy[kOutfit];
	const int k = r ? skin_of(ch) : -1;
	if (k < 0)
		return r;
	const uintptr_t ret = uintptr_t(_ReturnAddress()) - t7::exe_base();
	if (g_path_custom == k && ret == kRecRetCustom && t7::safe_copy(copy, r, kOutfit))
	{
		uint32_t glasses = 0;
		memcpy(&glasses, copy + kSlotGlasses * kRow, 4);
		g_path_bare = glasses != 0;
		return to_skin(k, copy), uintptr_t(copy);
	}
	if (slot >= 0 && slot < 10 && ret == kRecRetFight)
		g_st[k].pick_seq[slot] = ++gb::g_wear_seq; // a select screen takes this slot for a fight
	return r;
}

// savesafe's write hook: the last look before a file is written. A skin's item must never be in one.
void write_check(uintptr_t buf, uint64_t size)
{
	const uint32_t n = uint32_t(size);
	if (n == kHalf) // customize1 / 2: 39 characters, 0xFB954 each, outfits from +0x2C
	{
		int found = 0;
		for (uint32_t c = 0; (c + 1) * 0xFB954 <= n; ++c)
			for (int s = 0; s < 10; ++s)
			{
				uint8_t *r = reinterpret_cast<uint8_t *>(buf + c * 0xFB954 + 0x2C + s * kOutfit);
				for (uint32_t k = 0; k < kOutfit; k += 4)
				{
					uint32_t v;
					memcpy(&v, r + k, 4);
					const int sk = skin_of_item(v);
					if (sk < 0)
						continue;
					if (k == kSlotBody * kRow)
						to_base(sk, r);
					else
						memset(r + k, 0, 4);
					++found;
				}
			}
		if (found)
			logf("skins: WARNING: a skin's item was still in %d outfit(s) about to be saved - replaced by the base character's", found);
		else
			SK_DLOG("skins: customization save checked: no skin's item in it");
	}
	else if (n == savesafe::kProfileSize)
	{
		uint32_t enc[kN];
		for (int i = 0; i < kN; ++i)
			enc[i] = reinterpret_cast<uint32_t(__fastcall *)(uint32_t)>(t7::exe_base() + kEncodeId)(kSkins[i].item);
		int found = 0;
		uint32_t at = 0;
		for (uint32_t k = 0; k + 4 <= n; k += 4)
		{
			uint32_t v;
			memcpy(&v, reinterpret_cast<const void *>(buf + k), 4);
			if (skin_of_item(v) >= 0 || std::find(enc, enc + kN, v) != enc + kN)
				++found, at = k;
		}
		if (found)
			logf("skins: WARNING: a skin's item is in the profile about to be saved (%d times, last at +0x%X)", found, at);
	}
}

#ifndef T7_PUBLIC
// F1 (draw thread, dev): which outfits are noted, and whether the copy of the save files exists
std::string notes_text(int k)
{
	std::string t;
	const std::string v = modes::get_str(kSkins[k].note_key);
	for (const char *p = v.c_str(); p && *p; p = strchr(p, ',') ? strchr(p, ',') + 1 : nullptr)
		t += (t.empty() ? "" : ", ") + std::to_string(atoi(p));
	return t.empty() ? "none" : t;
}
bool saves_copied() { return modes::get_int("special_skin_save_copy") != 0; }
#endif

// once: a checked copy of the save files in the mod's own folder before the first save with a skin (author 2026-12-15).
// Own thread, the first time one is unlocked on the main menu (the profile is read by then). Nothing in the game's folder is changed.
void copy_saves_once()
{
	if (modes::get_int("special_skin_save_copy"))
		return;
	Sleep(3000);
	if (savesafe::g_save_dir.empty() || savesafe::g_backup_dir.empty())
		return void(logf("skins: the save folder is not known (save backups off?) - no copy of the save files made"));
	SYSTEMTIME t;
	GetLocalTime(&t);
	wchar_t nm[64];
	swprintf_s(nm, L"before_special_skins_%04u-%02u-%02u_%02u%02u%02u\\", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
	const std::wstring dir = savesafe::g_backup_dir + nm;
	CreateDirectoryW(dir.c_str(), nullptr);
	int ok = 0;
	for (const wchar_t *f : { L"global1.sav", L"customize1.sav", L"customize2.sav" })
	{
		bool a = false, b = false;
		if (CopyFileW((savesafe::g_save_dir + f).c_str(), (dir + f).c_str(), TRUE))
		{
			const uint64_t h1 = savesafe::file_hash(savesafe::g_save_dir + f, a), h2 = savesafe::file_hash(dir + f, b);
			ok += a && b && h1 == h2;
		}
	}
	logf("skins: copy of the save files before the first save with a special skin: %d of 3 copied and checked (%ls)", ok, nm);
	if (ok == 3)
		modes::set_int("special_skin_save_copy", 1);
}

// the customization opens a character: r9 = char, 5th = which saved customization
uintptr_t __fastcall custom_load_hook(uintptr_t h, uintptr_t task, uintptr_t set, uintptr_t ch, uintptr_t idx, uintptr_t a6, uintptr_t a7)
{
	g_depth = 0;
	g_path_custom = -1, g_path_bare = false;
	uint64_t mgr = 0;
	const int k = skin_of(int(ch));
	if (k >= 0 && g_work_of == k && int(idx) >= 0 && int(idx) < 10 && t7::rd(t7::exe_base() + kCustomMgr, mgr) && mgr &&
		(g_in_work >> int(idx) & 1) && carries(uintptr_t(mgr), k, int(idx)) && files_on(k))
		g_path_custom = k;
	g_dressed = g_path_custom >= 0;
	if (g_dressed)
		logf("skins: customization opened on custom %d: %s", int(idx) + 1, kSkins[k].name);
	const uintptr_t r = g_cload7_orig(h, task, set, ch, idx, a6, a7);
	g_bare = g_dressed && k >= 0 && kSkins[k].face_bare && g_path_bare;
	g_path_custom = -1;
	return r;
}

// ================================================================ integration step 4 (2026-12-15): fights. The outfit a
// fight gets is the base character's, here Julia's (the saved record), with no slot number in it, whichever way it came (a select screen 0x40C14B, the
// "last picked" costume kept per character, a Rematch copy, the mod's wear_own_costume for Ghosts and Simple Select). So it
// is compared with her saved slots: the one it equals says whether it is Michelle's. Two saved slots with the same Julia
// pieces and the same other items, only one of them Michelle's: the one picked last counts. Ghosts / CPU need nothing of
// their own: only the Ghost Costume settings with own customizations ever put a saved slot on them .
// Online (2026-12-16, author: semi-online, without what could touch the match): only the player's OWN side may wear her - an opponent's
// Julia can have the same outfit as one of this PC's slots. The own side = battle settings +4, what the game puts into its own packets as
// nPlayerSide (0x36ACB0). The outfit the game knows and sends stays Julia's; the intro and win pose are the game's choice (pose_index).
// Replays (= online matches): Julia.
bool side_may(int side)
{
	if (t7::read_global(t7::kGameMode) == t7::kModeReplay)
		return false;
	if (!csf::online_now())
		return true;
	const uintptr_t cfg = gb::battle_cfg();
	int32_t mine = -1;
	return online_allowed() && cfg && t7::rd(cfg + 4, mine) && mine == side;
}

int fight_slot(uintptr_t mgr, int k, uintptr_t outfit, int side) // the saved slot (0-9) this outfit is, -1 = none
{
	uint8_t have[0x154], o[0x1AC];
	if (!t7::safe_copy(have, outfit + 8, sizeof have))
		return -1;
	int best = -1, n = 0, hers = 0;
	unsigned best_seq = 0;
	const int s2 = side & 1;
	for (int s = 0; s < 10; ++s)
	{
		if (!gb::custom_slot_outfit(kSkins[k].ch, s + 1, o) || memcmp(have, o + 4, sizeof have) != 0)
			continue;
		unsigned q = g_st[k].pick_seq[s];
		if (gb::g_own_worn[s2].ch == kSkins[k].ch && gb::g_own_worn[s2].slot == s + 1)
			q = std::max(q, gb::g_own_seq[s2]);
		++n, hers += carries(mgr, k, s);
		if (best < 0 || q > best_seq || (q == best_seq && carries(mgr, k, s)))
			best = s, best_seq = q;
	}
	if (n > 1 && hers && hers < n)
		logf("skins: side %d: %d saved slots hold this same outfit, %d of them %s's - the last picked counts: custom %d", side, n, hers, kSkins[k].name, best + 1);
	return best;
}

// a fight's customized costume: r9 = the outfit (0x1AC bytes), 5th = char, 6th = side
uintptr_t __fastcall fight_load_hook(uintptr_t h, uintptr_t task, uintptr_t set, uintptr_t outfit, uintptr_t ch, uintptr_t side, uintptr_t a7)
{
	g_path_fight = -1, g_path_bare = false;
	static uint8_t copies[2][0x1AC]; // stays valid after the call; the game's own outfit data stays the base character's
	uint8_t *const copy = copies[int(side) & 1];
	uint64_t mgr = 0;
	if (const int k = skin_of(int(ch)); k >= 0 && g_st[k].in && t7::rd(t7::exe_base() + kCustomMgr, mgr) && mgr)
	{
		const Skin &sk = kSkins[k];
		const bool online = csf::online_now(), replay = t7::read_global(t7::kGameMode) == t7::kModeReplay, may = side_may(int(side));
		if (online)
		{
			const uintptr_t cfg = gb::battle_cfg(), me = gb::player_info(1);
			int32_t mine = -1, info = -1;
			t7::rd(cfg + 4, mine), t7::rd(me + gb::kInfoSide, info);
			SK_DLOG("skins: online: skins %s, own side %d (the player's record says %d)", online_allowed() ? "on" : "off", mine, info);
		}
		const int s = may ? fight_slot(uintptr_t(mgr), k, outfit, int(side)) : -1;
		const bool hers = s >= 0 && carries(uintptr_t(mgr), k, s);
		if (hers && files_on(k) && t7::safe_copy(copy, outfit, sizeof copies[0]))
		{
			auto enc = reinterpret_cast<uint32_t(__fastcall *)(uint32_t)>(t7::exe_base() + kEncodeId);
			const uint32_t ours = enc(sk.item), none = enc(0);
			for (int k : { kSlotUpper, kSlotLower })
				memset(copy + 8 + k * 0x1C, 0, 0x1C), memcpy(copy + 8 + k * 0x1C, &none, 4);
			memset(copy + 8 + kSlotBody * 0x1C, 0, 0x1C), memcpy(copy + 8 + kSlotBody * 0x1C, &ours, 4);
			uint32_t glasses = none;
			memcpy(&glasses, copy + 8 + kSlotGlasses * 0x1C, 4);
			g_path_bare = glasses != none && glasses != 0;
			outfit = uintptr_t(copy), g_path_fight = k, ++g_worn;
			voice_load(k);
		}
		logf("skins: side %d: customized %s, %s: %s%s", int(side), sk.base, !may ? online ? "online, skins off or not the own side" : "a replay" : s < 0 ? "none of the saved slots" :
			("custom " + std::to_string(s + 1)).c_str(), g_path_fight >= 0 ? sk.name : sk.base, hers && g_path_fight < 0 ? " (it is the skin's, but its files are not there)" : "");
	}
	const uintptr_t r = g_fload_orig(h, task, set, outfit, ch, side, a7);
	g_path_fight = -1;
	return r;
}

// ================================================================ integration step 6 (2026-12-15): her name and portraits,
// as new pictures in the skin's pak (<KIND>_JUL_SK1 next to the game's <KIND>_JUL), asked for where a side wears the skin.
// Nothing of the base character's is replaced. (the research notes 15.16)
//  - who wears her: the fight settings (the costume record of the side: type +0x1B4 = 6 customized, the outfit at
//    +0x1B0 as the fight load gets it) compared with the saved slots as in step 4.
//  - VS screen: the picture's path is made by 0x31F600(list, std::string *out, side, swapped) (one caller).
//  - lifebar face and name: the texture requests of 0x4C4A30 / 0x4C5A70 (the path's letter = the screen side; the
//    player = that ^ [hud +0x43]).
//  - Character Select: like Lee -> Violet, once the slot is decided. The game's own three functions (grid panel, big
//    picture, name) show "the character's pictures" out of the screen's map (obj +0x198): for that one call the four
//    pointers of Julia's entry are hers. Cancelled = the game itself puts Julia back. Every frame, so that a screen
//    that comes back with the side already decided and a busy picture change (+0x334) are covered too.
//  - the tournament bracket's small portrait, the unlock window's and the Team Battle boxes' face: skins_api.hpp.
constexpr uintptr_t kTexReq = 0x454D80, kVsPath = 0x31F600, kCsLoad = 0x482FE0, kBrLoad = 0x4E8790;
constexpr uintptr_t kRetFace[2] = { 0x4C4DED, 0x4C6104 }, kRetName[2] = { 0x4C4E7A, 0x4C618F };
constexpr uintptr_t kCsMapFind = 0x47CD40, kCsPanel = 0x47E740, kCsRender = 0x486410, kCsName = 0x4867C0, kSetTex = 0x458370;
constexpr uintptr_t kHuds[2] = { 0x34D6660, 0x34D6648 }; // the HUD objects; the one whose movie (+0x20) asks
const char kUiDir[] = "/Game/UI_common/Texture2D/ReplaceImages";
using FnTexReq = uintptr_t(__fastcall *)(uintptr_t, const char *);
using FnVsPath = uintptr_t(__fastcall *)(uintptr_t, uintptr_t, int, int);
using FnScreen = uintptr_t(__fastcall *)(uintptr_t, uintptr_t);
FnTexReq g_texreq_orig = nullptr;
FnVsPath g_vspath_orig = nullptr;
FnScreen g_csload_orig = nullptr, g_brload_orig = nullptr;

std::string ui_path(int k, const char *kind)
{
	const std::string n = std::string(kind) + "_" + kSkins[k].ui_code;
	return std::string(kUiDir) + "/" + kind + "/" + n + "." + n;
}
bool slot_shows(int ch, int own)
{
	uint64_t mgr = 0;
	const int k = skin_of(ch);
	return k >= 0 && own >= 1 && own <= 10 && t7::rd(t7::exe_base() + kCustomMgr, mgr) && mgr && carries(uintptr_t(mgr), k, own - 1) && files_on(k);
}
int side_skin(int side) // the skin this side wears in the fight settings, -1 = none
{
	const uintptr_t cfg = side == 0 || side == 1 ? gb::battle_cfg() : 0;
	int32_t ch = -1, type = -1;
	const int k = cfg && t7::rd(cfg + gb::kCfgChar + side * 4, ch) ? skin_of(ch) : -1;
	if (k < 0 || !g_st[k].unlocked || !side_may(side))
		return -1;
	const uintptr_t rec = cfg + gb::kCfgCostume + side * gb::kCostumeStride;
	uint64_t mgr = 0;
	if (!t7::rd(rec + 0x1B4, type) || type != gb::kSlotOwnCustom || !t7::rd(t7::exe_base() + kCustomMgr, mgr) || !mgr)
		return -1;
	const int s = fight_slot(uintptr_t(mgr), k, rec + 0x1B0, side);
	return s >= 0 && carries(uintptr_t(mgr), k, s) && files_on(k) ? k : -1;
}
bool side_shows(int side) { return side_skin(side) >= 0; }
// v2.0 W7 Mokujin M3 (2026-12-22): his NAME pictures, code MOK, in skins\MOK.pak (tools/w7sk/skin_mokujin.py UI_PICS); who he is =
// moku_names.hpp (skapi::g_moku_*). Portraits stay Jin's (placeholder art). The lifebar: as a skin's name below. Character Select: the name
// function 0x4867C0(obj, side, variant, force) is hooked (csname_hook) - every call for a side whose cursor is on his cell shows his
// picture (the screen's own per-frame call, the decide, the cancel); the function skips a side whose shown character (+0x50C) is already
// the cursor's (+0x508), and his cell holds Jin's 6 - so when a cursor goes onto his cell or leaves it, +0x50C = -1 makes it show again.
std::string moku_path(const char *kind)
{
	const std::string n = std::string(kind) + "_MOK";
	return std::string(kUiDir) + "/" + kind + "/" + n + "." + n;
}
bool moku_files() { return skapi::g_moku_files && skapi::g_moku_files(); }
int hud_side(uintptr_t w, char c, bool &known) // the fight side of a lifebar picture request (its letter = the screen side)
{
	uint8_t flip = 0;
	known = false;
	for (uintptr_t at : kHuds)
		if (uintptr_t hud = 0, movie = 0; !known && t7::rd(t7::exe_base() + at, hud) && hud && t7::rd(hud + 0x20, movie) && movie == w)
			known = t7::rd(hud + 0x43, flip);
	return int(c == 'R') ^ int(flip != 0);
}
// the lifebar's face / name picture of a side that wears a skin
uintptr_t __fastcall texreq_hook(uintptr_t w, const char *path)
{
	const uintptr_t ret = uintptr_t(_ReturnAddress()) - t7::exe_base();
	const bool face = ret == kRetFace[0] || ret == kRetFace[1], name = ret == kRetName[0] || ret == kRetName[1];
	if ((!face && !name) || !path)
		return g_texreq_orig(w, path);
	if (skapi::g_moku_side && moku_files()) // his lifebar name (M3) and face (2026-12-23)
		for (const char c : { 'L', 'R' })
		{
			char want[32];
			snprintf(want, sizeof want, "HUD_CH_%s_%c_JIN.", face ? "ICON" : "NAME", c);
			if (!strstr(path, want))
				continue;
			bool known = false;
			const int side = hud_side(w, c, known);
			const bool his = skapi::g_moku_side(side);
			logf("moku %s: lifebar %s, side %d (screen %c%s): %s", face ? "pictures" : "names", face ? "face" : "name", side, c, known ? "" : ", HUD not found",
				his ? "MOKUJIN" : "Jin's");
			if (his)
			{
				char kind[24];
				snprintf(kind, sizeof kind, "HUD_CH_%s_%c", face ? "ICON" : "NAME", c);
				return g_texreq_orig(w, moku_path(kind).c_str());
			}
		}
	char want[32];
	for (int i = 0; i < kN * 2; ++i)
	{
		const int k = i / 2;
		const char c = "LR"[i & 1];
		snprintf(want, sizeof want, "HUD_CH_%s_%c_%s.", face ? "ICON" : "NAME", c, kSkins[k].ui_base);
		if (!strstr(path, want))
			continue;
		bool known = false;
		const int side = hud_side(w, c, known);
		const bool hers = kSkins[k].ui_code && side_skin(side) == k && (name || !kSkins[k].ui_names_only);
		SK_DLOG("skins: lifebar %s, side %d (screen %c%s): %s", face ? "face" : "name", side, c, known ? "" : ", HUD not found", hers ? kSkins[k].name : kSkins[k].base);
		if (hers)
			return g_texreq_orig(w, ui_path(k, face ? (c == 'L' ? "HUD_CH_ICON_L" : "HUD_CH_ICON_R") : c == 'L' ? "HUD_CH_NAME_L" : "HUD_CH_NAME_R").c_str());
	}
	return g_texreq_orig(w, path);
}
// the VS screen's picture: the game's std::string (text or pointer +0, length +0x10, room +0x18) gets her path in place
uintptr_t __fastcall vspath_hook(uintptr_t list, uintptr_t out, int side, int swapped)
{
	const uintptr_t r = g_vspath_orig(list, out, side, swapped);
	const bool moku = skapi::g_moku_side && skapi::g_moku_side(side) && moku_files(); // his VS picture (2026-12-23)
	const int k = moku ? -1 : side_skin(side);
	if (!moku && (k < 0 || !kSkins[k].ui_code || kSkins[k].ui_names_only))
		return r;
	uint64_t len = 0, cap = 0, p = out;
	char cur[200] = {};
	if (!t7::rd(out + 0x10, len) || !t7::rd(out + 0x18, cap) || len >= sizeof cur || (cap >= 0x10 && !t7::rd(out, p)) || !t7::safe_copy(cur, uintptr_t(p), size_t(len)))
		return r;
	const std::string path = moku ? (strstr(cur, "/VS_CH_L/") ? moku_path("VS_CH_L") : strstr(cur, "/VS_CH_R/") ? moku_path("VS_CH_R") : std::string())
		: strstr(cur, "/VS_CH_L/") ? ui_path(k, "VS_CH_L") : strstr(cur, "/VS_CH_R/") ? ui_path(k, "VS_CH_R") : std::string();
	if (path.empty() || path.size() > cap)
		return logf("skins: VS screen, side %d: \"%s\" left as it is", side, cur), r;
	memcpy(reinterpret_cast<void *>(uintptr_t(p)), path.c_str(), path.size() + 1);
	*reinterpret_cast<volatile uint64_t *>(out + 0x10) = path.size();
	if (moku)
		logf("moku pictures: VS screen, side %d: MOKUJIN", side);
	else
		SK_DLOG("skins: VS screen, side %d: %s", side, kSkins[k].name);
	return r;
}

// Character Select: her pictures are requested before the screen's own loading, whose load wait then completes them too
enum { kPanel, kName, kL, kR, kPics };
constexpr const char *kCsKind[kPics] = { "CS_CH_PANEL", "CS_CH_NAME", "CS_CH_L", "CS_CH_R" };
constexpr uintptr_t kCsVec[kPics] = { 0x30, 0x48, 0x60, 0x78 }; // in the map's entry: the picture lists
// sticky_*: the Team Battle select's last skin pick per side - its name stays while the cursor stays on it (csname_hook)
struct CsPics { uintptr_t obj = 0, tex[kN][kPics] = {}; bool shown[2] = {}, named[2] = {}, failed[kN] = {}; int sticky_ch[2] = { -1, -1 }, sticky_k[2] = { -1, -1 }; } g_cs;
struct MkPics // Mokujin's pictures on this screen: name (M3); portraits L / R + his grid panel (2026-12-23)
{
	uintptr_t obj = 0, tex = 0, pic[3] = {}; // pic: CS_CH_L, CS_CH_R, CS_CH_PANEL
	bool on[2] = {}, wait[2] = {}, pwait[2] = {}, panel = false;
} g_mk;
uintptr_t __fastcall csload_hook(uintptr_t obj, uintptr_t task)
{
	g_cs = {};
	g_mk = {};
	uintptr_t w = 0;
	if (moku_files() && skapi::g_moku_cell && t7::rd(obj + 0x40, w) && w)
	{
		g_mk.tex = g_texreq_orig(w, moku_path("CS_CH_NAME").c_str()), g_mk.obj = obj;
		g_mk.pic[0] = g_texreq_orig(w, moku_path("CS_CH_L").c_str()), g_mk.pic[1] = g_texreq_orig(w, moku_path("CS_CH_R").c_str());
		g_mk.pic[2] = g_texreq_orig(w, moku_path("CS_CH_PANEL").c_str());
	}
	w = 0;
	for (int k = 0; k < kN; ++k)
		if (kSkins[k].ui_code && g_st[k].unlocked && files_on(k) && t7::rd(obj + 0x40, w) && w)
		{
			for (int i = 0; i < kPics; ++i)
				if (!kSkins[k].ui_names_only || i == kName) // names only: the base's panel and portraits stay
					g_cs.tex[k][i] = g_texreq_orig(w, ui_path(k, kCsKind[i]).c_str());
			g_cs.obj = obj;
		}
	return g_csload_orig(obj, task);
}
// the customization (1-10) with a skin that this side has decided on, 0 = another costume (as in team_select.hpp: the list is stock costumes,
// presets, then the customizations)
int picked(uintptr_t b)
{
	int32_t ch = -1, idx = -1, stock = 0, presets = 0, cid = -1;
	t7::rd(b + 0x508, ch), t7::rd(b + 0x4CC, idx), t7::rd(b + 0x4E0, stock), t7::rd(b + 0x4DC, presets);
	const int k = idx - stock - presets;
	return idx >= 0 && k >= 0 && k < 16 && t7::rd(b + 0x528 + size_t(k) * 8, cid) && slot_shows(ch, cid + 1) ? cid + 1 : 0;
}
// M3: his name picture for a side whose cursor is on his cell (see moku_path above)
using FnShowName = bool(__fastcall *)(uintptr_t, int, int, int);
FnShowName g_csname_orig = nullptr;
bool __fastcall csname_hook(uintptr_t obj, int side, int variant, int force)
{
	const int s = side & 1;
	// a special skin's name in the Team Battle select (author's re-test 2026-12-25: her portrait stayed, the name went back to Eddy's): the select
	// cancels every confirmed pick at once to take the next one, and the game shows the cursor character's name again - every call while the cursor
	// stays on the skin's pick shows the skin's name, as her portrait stays (select_side sets / clears the pick)
	if (obj && g_cs.obj == obj && g_cs.sticky_k[s] >= 0)
	{
		int32_t cur = -1;
		t7::rd(obj + s * 0x440 + 0x508, cur);
		const int k = g_cs.sticky_k[s], v = variant <= 1 ? variant : 0;
		uintptr_t entry = 0, vec = 0, end = 0;
		if (cur == g_cs.sticky_ch[s] && g_cs.tex[k][kName] && v >= 0)
		{
			const int32_t key = cur;
			gb::fn<uintptr_t(__fastcall *)(uintptr_t, uintptr_t *, const int32_t *)>(kCsMapFind)(obj + 0x198, &entry, &key);
			if (entry && t7::rd(entry + kCsVec[kName], vec) && t7::rd(entry + kCsVec[kName] + 8, end) && vec && vec + v * 8 + 8 <= end)
			{
				uintptr_t *slot = reinterpret_cast<uintptr_t *>(vec + v * 8);
				const uintptr_t keep = std::exchange(*slot, g_cs.tex[k][kName]);
				const bool r = g_csname_orig(obj, side, variant, force);
				*slot = keep;
				return r;
			}
		}
	}
	if (!obj || g_mk.obj != obj || !g_mk.tex || !skapi::g_moku_cell || !skapi::g_moku_cell(obj, s))
		return g_csname_orig(obj, side, variant, force);
	uint64_t tex = 0;
	if (!t7::rd(g_mk.tex, tex) || !tex)
		return g_mk.wait[s] = true, g_csname_orig(obj, side, variant, force); // not loaded yet: shown again once it is (moku_select)
	uintptr_t entry = 0, vec = 0, end = 0;
	int32_t key = -1;
	t7::rd(obj + s * 0x440 + 0x508, key);
	gb::fn<uintptr_t(__fastcall *)(uintptr_t, uintptr_t *, const int32_t *)>(kCsMapFind)(obj + 0x198, &entry, &key);
	const int v = variant <= 1 ? variant : 0; // as the function itself picks the variant
	if (!entry || v < 0 || !t7::rd(entry + kCsVec[kName], vec) || !t7::rd(entry + kCsVec[kName] + 8, end) || !vec || vec + v * 8 + 8 > end)
		return g_csname_orig(obj, side, variant, force);
	uintptr_t *slot = reinterpret_cast<uintptr_t *>(vec + v * 8);
	const uintptr_t keep = std::exchange(*slot, g_mk.tex);
	const bool r = g_csname_orig(obj, side, variant, force);
	*slot = keep;
	if (r)
		logf("moku names: Character Select, side %d: MOKUJIN", s);
	return r;
}
// his big portrait (2026-12-23): the picture function 0x486410(obj, side, variant, force) shows the cursor character's (+0x508) left (side 0, the entry's
// list +0x60) or right (side 1, +0x78) picture and skips a side whose shown one (+0x510) is the cursor's - for that call the entry's picture is his
using FnShowPic = bool(__fastcall *)(uintptr_t, int, int, int);
constexpr uintptr_t kCsPic = 0x486410;
FnShowPic g_cspic_orig = nullptr;
bool __fastcall cspic_hook(uintptr_t obj, int side, int variant, int force)
{
	const int s = side & 1;
	// a special skin's portrait in the Team Battle select, as its name (csname_hook; author's re-test 2026-12-25: on the CPU team's side the portrait went
	// back to the base's at once - team_select.hpp cpu_tick sets the side's shown portrait +0x510 to "none" while the CPU browses, for its green panel,
	// so the game shows the cursor character's portrait again): every call while the cursor stays on the skin's pick shows the skin's portrait
	if (obj && g_cs.obj == obj && g_cs.sticky_k[s] >= 0 && !kSkins[g_cs.sticky_k[s]].ui_names_only)
	{
		int32_t cur = -1;
		t7::rd(obj + s * 0x440 + 0x508, cur);
		const int k = g_cs.sticky_k[s], v = variant <= 1 ? variant : 0, i = s ? kR : kL;
		uintptr_t entry = 0, vec = 0, end = 0;
		if (cur == g_cs.sticky_ch[s] && g_cs.tex[k][i] && v >= 0)
		{
			const int32_t key = cur;
			gb::fn<uintptr_t(__fastcall *)(uintptr_t, uintptr_t *, const int32_t *)>(kCsMapFind)(obj + 0x198, &entry, &key);
			if (entry && t7::rd(entry + kCsVec[i], vec) && t7::rd(entry + kCsVec[i] + 8, end) && vec && vec + v * 8 + 8 <= end)
			{
				uintptr_t *slot = reinterpret_cast<uintptr_t *>(vec + v * 8);
				const uintptr_t keep = std::exchange(*slot, g_cs.tex[k][i]);
				const bool r = g_cspic_orig(obj, side, variant, force);
				*slot = keep;
				return r;
			}
		}
	}
	if (!obj || g_mk.obj != obj || !g_mk.pic[s] || !skapi::g_moku_cell || !skapi::g_moku_cell(obj, s))
		return g_cspic_orig(obj, side, variant, force);
	uint64_t tex = 0;
	if (!t7::rd(g_mk.pic[s], tex) || !tex)
		return g_mk.pwait[s] = true, g_cspic_orig(obj, side, variant, force); // not loaded yet: shown again once it is (moku_select)
	uintptr_t entry = 0, vec = 0, end = 0;
	int32_t key = -1;
	t7::rd(obj + s * 0x440 + 0x508, key);
	gb::fn<uintptr_t(__fastcall *)(uintptr_t, uintptr_t *, const int32_t *)>(kCsMapFind)(obj + 0x198, &entry, &key);
	const int v = variant <= 1 ? variant : 0;
	const uintptr_t at = kCsVec[s ? kR : kL];
	if (!entry || v < 0 || !t7::rd(entry + at, vec) || !t7::rd(entry + at + 8, end) || !vec || vec + v * 8 + 8 > end)
		return g_cspic_orig(obj, side, variant, force);
	uintptr_t *slot = reinterpret_cast<uintptr_t *>(vec + v * 8);
	const uintptr_t keep = std::exchange(*slot, g_mk.pic[s]);
	const bool r = g_cspic_orig(obj, side, variant, force);
	*slot = keep;
	if (r)
		logf("moku pictures: Character Select, side %d: his portrait", s);
	return r;
}
void moku_select(uintptr_t obj, int side) // every frame and side
{
	if (!obj || g_mk.obj != obj || !skapi::g_moku_cell)
		return;
	const bool on = skapi::g_moku_cell(obj, side);
	uint64_t tex = 0;
	const bool loaded = g_mk.wait[side] && t7::rd(g_mk.tex, tex) && tex;
	uint64_t ptex = 0;
	const bool ploaded = g_mk.pwait[side] && g_mk.pic[side] && t7::rd(g_mk.pic[side], ptex) && ptex;
	if (on != g_mk.on[side] || loaded || ploaded) // name + portrait shown again (his cell and Jin's hold the same 6)
		*reinterpret_cast<volatile int32_t *>(obj + side * 0x440 + 0x50C) = -1, *reinterpret_cast<volatile int32_t *>(obj + side * 0x440 + 0x510) = -1;
	g_mk.on[side] = on;
	if (loaded)
		g_mk.wait[side] = false;
	if (ploaded)
		g_mk.pwait[side] = false;
	// his grid panel (2026-12-23): every cell's panel is the picture "Rep_CS_CH_PANEL_<cell>" of the movie (0x47E740 names them so, cell = row * width
	// + col); his cell gets his own once, Jin's cell keeps Jin's
	uint64_t pan = 0;
	uintptr_t w = 0;
	if (!g_mk.panel && g_mk.pic[2] && skapi::g_moku_cell_no && t7::rd(g_mk.pic[2], pan) && pan && t7::rd(obj + 0x40, w) && w)
		if (const int cell = skapi::g_moku_cell_no(); cell >= 0)
		{
			char name[32];
			snprintf(name, sizeof name, "Rep_CS_CH_PANEL_%02d", cell);
			g_mk.panel = true;
			const bool ok = gb::fn<bool(__fastcall *)(uintptr_t, uintptr_t, const char *)>(kSetTex)(w, g_mk.pic[2], name);
			logf("moku pictures: his grid panel (%s) %s", name, ok ? "shown" : "NOT shown - Jin's stays");
		}
}
void select_side(uintptr_t obj, int side) // after the screen's own work for this side, every frame
{
	moku_select(obj, side);
	if (g_cs.obj != obj || !obj)
		return;
	const uintptr_t b = obj + side * 0x440;
	uint8_t decided = 0;
	int32_t ch = -1;
	t7::rd(b + 0x4FE, decided), t7::rd(b + 0x508, ch);
	if (g_cs.sticky_k[side] >= 0 && (ch != g_cs.sticky_ch[side] || !teamsel::live()))
		g_cs.sticky_k[side] = -1; // the cursor left the pick (or the select is no Team Battle select): the game's names again
	const int k = skin_of(ch);
	if (decided != 1 || k < 0 || !kSkins[k].ui_code)
		return void(g_cs.shown[side] = false);
	if (g_cs.shown[side] || g_cs.failed[k])
		return;
	const int own = side_may(side) ? picked(b) : 0;
	if (!own)
		return;
	uint64_t tex[kPics] = {};
	uintptr_t entry = 0, vec[kPics] = {};
	const int32_t key = ch;
	gb::fn<uintptr_t(__fastcall *)(uintptr_t, uintptr_t *, const int32_t *)>(kCsMapFind)(obj + 0x198, &entry, &key);
	bool ok = entry != 0;
	const auto mine = [&](int i) { return !kSkins[k].ui_names_only || i == kName; };
	for (int i = 0; i < kPics && ok; ++i)
	{
		uintptr_t end = 0;
		if (!mine(i))
			continue;
		ok = g_cs.tex[k][i] && t7::rd(g_cs.tex[k][i], tex[i]) && tex[i] && t7::rd(entry + kCsVec[i], vec[i]) && vec[i] && t7::rd(entry + kCsVec[i] + 8, end) && end > vec[i];
	}
	if (!ok)
		return void((g_cs.failed[k] = true, logf("skins: Character Select: %s's pictures did not load - %s's stay", kSkins[k].name, kSkins[k].base)));
	uintptr_t keep[kPics] = {};
	for (int i = 0; i < kPics; ++i)
		if (mine(i))
			keep[i] = std::exchange(*reinterpret_cast<uintptr_t *>(vec[i]), g_cs.tex[k][i]);
	using FnShow = bool(__fastcall *)(uintptr_t, int, int, int);
	const bool done = gb::fn<FnShow>(kCsRender)(obj, side, 0, 1); // false = still busy with the last change: next frame
	// the name with the portrait, busy or not (author's clean-install test 2026-12-25, Team Battle VS Ghost: Christie's portrait came but
	// Eddy's name stayed - the busy portrait call already took her picture, and the Team Battle select cancels each confirmed pick at once
	// to take the next one, so a "done" frame never came and the name was never asked for). The name function sets its picture at once.
	const bool named = gb::fn<FnShow>(kCsName)(obj, side, 0, 1);
	if (done)
		gb::fn<void(__fastcall *)(uintptr_t, int, int)>(kCsPanel)(obj, ch, 0);
	if (named && !done && !g_cs.named[side])
		logf("skins: Character Select, side %d: %s's name (portrait still changing)", side, kSkins[k].name);
	g_cs.named[side] = named && !done;
	for (int i = 0; i < kPics; ++i)
		if (mine(i))
			*reinterpret_cast<uintptr_t *>(vec[i]) = keep[i];
	if ((done || named) && teamsel::live() && g_cs.sticky_k[side] != k)
		g_cs.sticky_ch[side] = ch, g_cs.sticky_k[side] = k, logf("skins: Team Battle select, side %d: %s's name kept while the cursor stays", side, kSkins[k].name);
	if (done)
		g_cs.shown[side] = true, SK_DLOG("skins: Character Select, side %d: custom %d - %s", side, own, kSkins[k].name);
}

// the tournament bracket: the same way (requested before the screen's own icons)
struct { uintptr_t screen = 0, tex[kN] = {}, moku = 0; } g_br;
uintptr_t __fastcall brload_hook(uintptr_t screen, uintptr_t task)
{
	g_br = {};
	uintptr_t w = 0;
	for (int k = 0; k < kN; ++k)
		if (kSkins[k].ui_code && !kSkins[k].ui_names_only && g_st[k].unlocked && files_on(k) && t7::rd(screen + 0x978, w) && w)
			g_br.tex[k] = g_texreq_orig(w, ui_path(k, "TOU_CH_ICON").c_str()), g_br.screen = screen;
	if (moku_files() && t7::rd(screen + 0x978, w) && w) // Mokujin's (2026-12-23)
		g_br.moku = g_texreq_orig(w, moku_path("TOU_CH_ICON").c_str()), g_br.screen = screen;
	return g_brload_orig(screen, task);
}
bool moku_bracket(uintptr_t screen, int idx) // the bracket's slot idx gets Mokujin's small portrait
{
	uint64_t tex = 0;
	uintptr_t w = 0, name = 0;
	const bool ok = screen && g_br.screen == screen && g_br.moku && t7::rd(g_br.moku, tex) && tex && t7::rd(screen + 0x978, w) && w &&
		t7::rd(screen + 0x888 + uintptr_t(idx) * 8, name) && name && gb::fn<bool(__fastcall *)(uintptr_t, uintptr_t, uintptr_t)>(kSetTex)(w, g_br.moku, name);
	logf("moku pictures: tournament bracket box %d: %s", idx, ok ? "MOKUJIN" : "Jin's (his picture not ready)");
	return ok;
}
bool bracket_icon(uintptr_t screen, int idx, int ch)
{
	const int k = skin_of(ch);
	uint64_t tex = 0;
	uintptr_t w = 0, name = 0;
	return k >= 0 && screen && g_br.screen == screen && g_br.tex[k] && t7::rd(g_br.tex[k], tex) && tex && t7::rd(screen + 0x978, w) && w &&
		t7::rd(screen + 0x888 + uintptr_t(idx) * 8, name) && name && gb::fn<bool(__fastcall *)(uintptr_t, uintptr_t, uintptr_t)>(kSetTex)(w, g_br.tex[k], name);
}
const char *reward_face(int reward, const char *face) // reward 0-based
{
	static std::string name[kN];
	for (int k = 0; k < kN; ++k)
		if (reward == kSkins[k].reward - 1 && kSkins[k].ui_code && !kSkins[k].ui_names_only && files_on(k))
		{
			if (name[k].empty())
				name[k] = std::string("HUD_CH_ICON_L_") + kSkins[k].ui_code;
			return name[k].c_str();
		}
	return face;
}
bool box_face(int ch, const wchar_t *&pak, const char *&code) // any thread: the skin's pak and its pictures' code
{
	static const std::vector<std::wstring> paks = [] {
		std::vector<std::wstring> v;
		for (const Skin &s : kSkins)
			v.push_back(g_dir + s.pak);
		return v;
	}();
	const int k = skin_of(ch);
	if (k < 0 || !kSkins[k].ui_code || kSkins[k].ui_names_only)
		return false;
	return pak = paks[k].c_str(), code = kSkins[k].ui_code, true;
}

uintptr_t __fastcall path_hook(uintptr_t out, const char *name, uintptr_t chr, uintptr_t slot)
{
	if (const int k = g_path_custom >= 0 ? g_path_custom : g_path_fight; k >= 0)
	{
		const Skin &s = kSkins[k];
		const uintptr_t ret = uintptr_t(_ReturnAddress()) - t7::exe_base();
		if (ret == (g_path_custom >= 0 ? kPathRetCustom : kPathRetFight))
		{
			if (int(slot) == kSlotHair && name && strncmp(name, s.hair_of, strlen(s.hair_of)) == 0)
				name = s.hair;
			else if (int(slot) == kSlotFace)
				name = s.face_bare && g_path_bare ? s.face_bare : s.face;
			else if (int(slot) == kSlotHat)
				if (const char *h = hat_name(k, name))
					name = h;
			else if (int(slot) == kSlotGlasses)
				if (const char *g = gla_name(k, name))
					name = g;
		}
	}
	return g_path_orig(out, name, chr, slot);
}

// ================================================================ voice (2026-12-15): the skin's own Wwise bank in its pak (tools/
// w7sk/voicebank.py), with an event "<prefix><event>" (hers: jul_sk1_) for every voice event of the base character's it replaces. The game goes on choosing the
// line, moving the face and setting the volume; only the event's name changes at the post call (warmup_sound.hpp). (the research notes 15.17)
//  - shouts, pain, KO: 0x793620(fighter, voice id, face), 0x7933C0(fighter, group) or a move's cue 0x793510(fighter, value, face; the
//    Rage Art's go on without 0x793620: author's test 2026-12-16) -> 0x735FA0(voice id) puts the id into the
//    event queue, WITHOUT the fighter; 0x2DBE70(_, voice id) posts it later. So the id carries a mark for a side that wears a skin
//    (ids end at 0x65F), taken off again before the game sees it: Julia against Michelle, each has her own voice.
//  - intro and win pose lines: 0x2DC340(_, fighter, event name), posted at once.
//  - the announcer's name call: posted inside Character Select's decide function (which picks Violet's over Lee's the same way).
constexpr uintptr_t kVoicePut = 0x735FA0, kVoiceAuto = 0x7933C0, kVoiceCue = 0x793510, kVoicePlay = 0x2DBE70, kVoiceNamed = 0x2DC340;
constexpr int kVoiceMark = 0x10000; // x (skin + 1); the queue keeps the id as 32 bits
using FnVoicePut = void(__fastcall *)(int);
using FnVoiceAuto = void(__fastcall *)(uintptr_t, int);
using FnVoiceCue = void(__fastcall *)(uintptr_t, int, uint8_t);
using FnVoicePlay = uintptr_t(__fastcall *)(uintptr_t, int);
using FnVoiceNamed = uintptr_t(__fastcall *)(uintptr_t, uintptr_t, const char *);
FnVoicePut g_vput_orig = nullptr;
FnVoiceAuto g_vauto_orig = nullptr;
FnVoiceCue g_vcue_orig = nullptr;
FnVoicePlay g_vplay_orig = nullptr;
FnVoiceNamed g_vnamed_orig = nullptr;
std::atomic<int> g_voice_lines{ 0 };
thread_local int t_voice_sk = -1; // the game is posting a line of a side that wears this skin
thread_local int t_call_sk = -1;  // ... the announcer's call for a pick that wears it
void voice_bank_done(uint32_t, const void *, int result, int, void *cookie)
{
	const int k = int(intptr_t(cookie));
	if (k < 0 || k >= kN)
		return;
	g_st[k].voice_bank = result == 1 ? 2 : 3;
	logf("skins: %s's voice bank %s (result %d)", kSkins[k].name, result == 1 ? "loaded" : "NOT loaded - the base character's voice", result);
}
void voice_load(int k) // game thread; once per session, stays loaded (Michelle: about 3 MB)
{
	int none = 0;
	State &t = g_st[k];
	if (!kSkins[k].voice || !files_on(k) || !t.voice_bank.compare_exchange_strong(none, 1))
		return;
	const int r = reinterpret_cast<csf::banks::LoadWCb>(t7::exe_base() + csf::banks::kLoadWCb)(kSkins[k].voice->bank, reinterpret_cast<void *>(&voice_bank_done),
		reinterpret_cast<void *>(intptr_t(k)), -1, &t.voice_bank_id);
	if (r != 1)
		t.voice_bank = 3, logf("skins: %s's voice bank not found (%d) - %s's voice", kSkins[k].name, r, kSkins[k].base);
}
// Customization (2026-12-24, author: "previewing the intro/win poses only shows that skin's intro/win poses while that skin is equipped"): game mode 4
// (the research notes 2026-12-20). There a fighter "wears" the skin while the preview has the skin's Full Body item on (highlighted or selected, as cusidle) and
// shows that skin's character - its voice, subtitles, mouth, own scenes and Raven's raised intro camera then follow as in a fight.
constexpr int kModeCustomization = 4;
bool in_customization() { return t7::read_global(t7::kGameMode) == kModeCustomization; }
int preview_worn(uintptr_t f)
{
	uint64_t pv = 0;
	int32_t ch = -1;
	if (!f || !in_customization() || !t7::rd(t7::exe_base() + kPreviewObj, pv) || !pv || !t7::rd(f + 0xDC, ch))
		return -1;
	const int k = shown_skin(uintptr_t(pv));
	return k >= 0 && skin_of(ch) == k && g_st[k].unlocked && files_on(k) && body_worn(uintptr_t(pv), k) ? k : -1;
}
// the skin this fighter wears, -1 = none. The fight settings' answer, kept for a second: voices come several times a second
int worn_by(uintptr_t f)
{
	if (in_customization())
		return preview_worn(f);
	static std::mutex mx;
	static uint64_t at[2] = {};
	static int is[2] = { -1, -1 }, of[2] = { -1, -1 };
	int32_t ch = -1, side = -1;
	const int k = f && t7::rd(f + 0xDC, ch) ? skin_of(ch) : -1;
	if (k < 0 || !t7::rd(f + 0x14D8, side) || side < 0 || side > 1)
		return -1;
	std::lock_guard lk(mx);
	const uint64_t now = GetTickCount64();
	if (!at[side] || of[side] != k || now - at[side] > 1000)
		is[side] = side_skin(side), at[side] = now, of[side] = k;
	return is[side] == k ? k : -1;
}
bool any_voice()
{
	for (const State &t : g_st)
		if (t.voice_bank == 2)
			return true;
	return false;
}
int voice_skin(uintptr_t f) // the skin this fighter speaks as: worn, and its bank is loaded
{
	const int k = any_voice() ? worn_by(f) : -1;
	return k >= 0 && g_st[k].voice_bank == 2 ? k : -1;
}
// v2.0 W7 Mokujin's voice (2026-12-23, the author's): his own bank in skins\MOK.pak (tools/w7sk/voicebank.py, skin_mokujin.py VOICE):
// jin_mok_jz_s00 [_2 .. _5] = MOKUJIN 1-5, jin_mok_syvo_name_jin = his announcer call. moku_voice.hpp decides when a line plays (in place of
// the mimicked character's intro / win line); the post call (voice_name) names his event while skapi::t_moku_line is set.
std::atomic<int> g_moku_bank{ 0 }; // 0 not asked, 1 loading, 2 loaded, 3 failed (he stays silent)
uint32_t g_moku_bank_id = 0;
thread_local bool t_moku_call = false; // the announcer's call for a pick of his cell
void moku_bank_done(uint32_t, const void *, int result, int, void *)
{
	g_moku_bank = result == 1 ? 2 : 3;
	logf("moku voice: his voice bank %s (result %d)", result == 1 ? "loaded" : "NOT loaded - he stays silent", result);
}
void moku_voice_load() // game thread; once per session, stays loaded
{
	int none = 0;
	if (!moku_files() || !g_moku_bank.compare_exchange_strong(none, 1))
		return;
	const int r = reinterpret_cast<csf::banks::LoadWCb>(t7::exe_base() + csf::banks::kLoadWCb)(L"AkBankVoiceJIN_MOK", reinterpret_cast<void *>(&moku_bank_done),
		nullptr, -1, &g_moku_bank_id);
	if (r != 1)
		g_moku_bank = 3, logf("moku voice: his voice bank not found (%d) - he stays silent", r);
}
std::atomic<int> g_moku_quiet{ 0 }; // fight voices of a Mokujin fighter dropped (a count for the log)
void __fastcall voice_put_hook(int id)
{
	// Mokujin (author 2026-12-23): no voice in the fight at all - every fight voice (shouts, pain, KO, move cues, the Rage Art's) comes
	// through here with its fighter named (0x793620 / 0x7933C0 / 0x793510 set t_voice_of); his own lines are intro / win only (moku_voice.hpp)
	if (skapi::t_voice_of && skapi::g_moku_fighter && skapi::g_moku_fighter(skapi::t_voice_of))
	{
		if (!g_moku_quiet++)
			logf("moku voice: his fight voice is silent (first: voice %d)", id);
		return;
	}
	const int k = id >= 0 && id < 0x65E ? voice_skin(skapi::t_voice_of) : -1;
	g_vput_orig(k >= 0 ? id + kVoiceMark * (k + 1) : id);
}
void __fastcall voice_auto_hook(uintptr_t f, int group)
{
	const skapi::VoiceOf who(f);
	g_vauto_orig(f, group);
}
void __fastcall voice_cue_hook(uintptr_t f, int value, uint8_t face) // a move's voice cue; the Rage Art's (face = 0) reach the queue only here
{
	const skapi::VoiceOf who(f);
	g_vcue_orig(f, value, face);
}
uintptr_t __fastcall voice_play_hook(uintptr_t self, int id)
{
	const int mark = id > 0 ? id / kVoiceMark : 0;
	const bool ours = mark >= 1 && mark <= kN;
	t_voice_sk = ours ? mark - 1 : -1;
	const uintptr_t r = g_vplay_orig(self, ours ? id % kVoiceMark : id);
	t_voice_sk = -1;
	return r;
}
uintptr_t __fastcall voice_named_hook(uintptr_t self, uintptr_t f, const char *ev)
{
	if (f && ev && skapi::g_moku_voice && skapi::g_moku_voice(self, f, ev))
		return 0; // Mokujin: never the mimicked character's line (moku_voice.hpp plays his own, later)
	t_voice_sk = voice_skin(f);
	const uintptr_t r = g_vnamed_orig(self, f, ev);
	t_voice_sk = -1;
	return r;
}
bool voice_name(const wchar_t *name, wchar_t *out, size_t n) // from the post call, any thread
{
	if (const int line = skapi::t_moku_line; line > 0) // Mokujin's line (moku_voice.hpp posts it only with his bank loaded)
	{
		if (line == 1)
			swprintf_s(out, n, L"jin_mok_jz_s00");
		else
			swprintf_s(out, n, L"jin_mok_jz_s00_%d", line);
		return true;
	}
	if (t_moku_call && g_moku_bank == 2 && wcscmp(name, L"syvo_name_jin") == 0) // his announcer call
	{
		swprintf_s(out, n, L"jin_mok_syvo_name_jin");
		logf("moku voice: the announcer calls MOKUJIN");
		return true;
	}
	const bool call = t_call_sk >= 0;
	const int k = call ? t_call_sk : t_voice_sk;
	if (k < 0 || g_st[k].voice_bank != 2)
		return false;
	const Voice &v = *kSkins[k].voice;
	if (call ? wcscmp(name, v.call) != 0 : std::none_of(v.events.begin(), v.events.end(), [&](const wchar_t *e) { return wcsncmp(name, e, wcslen(e)) == 0; }))
		return false;
	int line = 1;
	for (const VoicePick &p : v.picks)
		if (wcscmp(name, p.event) == 0)
		{
			static thread_local std::minstd_rand rng(std::random_device{}()); // our own: the game's random numbers stay as they are
			line = 1 + int(rng() >> 8) % p.lines;
		}
	if (line > 1)
		swprintf_s(out, n, L"%s%.60s_%d", v.prefix, name, line);
	else
		swprintf_s(out, n, L"%s%.60s", v.prefix, name);
	++g_voice_lines;
	SK_DLOG("skins: voice: %ls", out);
	return true;
}

using FnDecide = void(__fastcall *)(uintptr_t, int, bool);
constexpr uintptr_t kDecide = 0x485560;
FnDecide g_decide_orig = nullptr;
void __fastcall decide_hook(uintptr_t obj, int side, bool flag)
{
	int32_t ch = -1;
	if ((side == 0 || side == 1) && t7::rd(obj + side * 0x440 + 0x508, ch) && skin_of(ch) >= 0 && side_may(side) && picked(obj + side * 0x440) != 0)
		t_call_sk = skin_of(ch);
	t_moku_call = (side == 0 || side == 1) && skapi::g_moku_cell && skapi::g_moku_cell(obj, side); // his cell: his own name call
	g_decide_orig(obj, side, flag);
	t_call_sk = -1, t_moku_call = false;
}

// ---------------------------------------------------------------- subtitles (2026-12-16): a skin's words under its lines. 0x449CD0(manager,
// fighter, move name) looks the move up in the character's table and adds text, start, end (frames) with 0x448C60: for a side that
// wears a skin the added line gets the skin's text and times; the base character's call is never touched. The Rage Art's lines come by number
// (property 0x829F -> 0x2E48C0(_, fighter, &number, &frames)): the skin's
// line for the start-up, none for the others. (the research notes 15.17)
constexpr uintptr_t kSubShow = 0x449CD0, kSubAdd = 0x448C60, kSubNum = 0x2E48C0;
using FnSubNum = void(__fastcall *)(uintptr_t, uintptr_t, const int *, const int *);
FnSubNum g_subnum_orig = nullptr;
using FnSubShow = void(__fastcall *)(uintptr_t, uintptr_t, const char *);
using FnSubAdd = uintptr_t(__fastcall *)(uintptr_t, const char *, uint32_t, uint32_t);
FnSubShow g_subshow_orig = nullptr;
FnSubAdd g_subadd_orig = nullptr;
thread_local const SubLine *t_sub = nullptr;
uintptr_t __fastcall sub_add_hook(uintptr_t list, const char *text, uint32_t from, uint32_t to)
{
	if (const SubLine *s = t_sub)
	{
		SK_DLOG("skins: subtitle: \"%s\" (frames %u-%u)", s->text, s->from, s->to);
		return g_subadd_orig(list, s->text, s->from, s->to);
	}
	return g_subadd_orig(list, text, from, to);
}
void __fastcall sub_show_hook(uintptr_t mgr, uintptr_t f, const char *move)
{
	if (f && skapi::g_moku_fighter && skapi::g_moku_fighter(f))
		return; // Mokujin (2026-12-23): never the mimicked character's words, and he has none of his own

	const SubLine *const was = t_sub;
	if (const int k = !was && move ? voice_skin(f) : -1; k >= 0)
	{
		const Voice &v = *kSkins[k].voice;
		for (const SubLine &s : v.subs)
			if (strcmp(move, s.move) == 0)
				t_sub = &s;
		if (!t_sub && std::any_of(v.sub_poses.begin(), v.sub_poses.end(), [&](const char *p) { return strncmp(move, p, strlen(p)) == 0; }))
			return; // an intro / win pose without a line of the skin's (online the game picks them): no words of the base's either
	}
	g_subshow_orig(mgr, f, move);
	t_sub = was;
}
void __fastcall sub_num_hook(uintptr_t self, uintptr_t f, const int *number, const int *frames)
{
	if (f && skapi::g_moku_fighter && skapi::g_moku_fighter(f))
		return; // Mokujin: no Rage Art words either

	const int k = number ? voice_skin(f) : -1;
	const Voice *const v = k >= 0 ? kSkins[k].voice : nullptr;
	if (!v || *number < v->rage_first || *number > v->rage_last)
		return g_subnum_orig(self, f, number, frames);
	if (!v->sub_rage || *number != v->rage_first)
		return; // the old line is already off the screen, or the skin says other words there (Raven: shouts) than the base's
	t_sub = v->sub_rage;
	g_subnum_orig(self, f, number, frames);
	t_sub = nullptr;
}

// ---------------------------------------------------------------- mouth in scenes (2026-12-16; intros 2026-12-17): Rage Art, intro, .. play one face clip each
// (property 0x84C2; Julia's: 0x21 = start-up, 0x22 = after the hit) with the base character's words in the lips; the voice cues do not touch the face there.
// 0x767E30(anim object, float4 out[90]) writes the face of the tick: 45 joints, each a translation and a quaternion. While a skin is
// worn the mouth's joints get its own timeline instead, made of shapes from the base's clips; eyes and brows stay. (the research notes 15.18)
constexpr int kFaceChannels = 90;
constexpr int kMouthJoints[] = { 22, 26, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40 }; // cheeks, upper lip, jaw, lower lip, corners, tongue
constexpr int kSecondTable = 0x4000; // in a clip number: the face object's table at +0x18 instead of +0x10
constexpr uintptr_t kFacePose = 0x767E30, kClipOf = 0x749170, kClipSample = 0x73EA30;
using FnFacePose = int(__fastcall *)(uintptr_t, float (*)[4]);
using FnClipOf = uintptr_t(__fastcall *)(uintptr_t, int);
using FnClipSample = int(__fastcall *)(uintptr_t, float (*)[4], float, uint8_t);
using FnFighterOf = uintptr_t(__fastcall *)(uintptr_t);
FnFacePose g_facepose_orig = nullptr;

void mouth_weights(std::span<const MouthKey> keys, float tick, float (&w)[kMouthShapesMax])
{
	const int count = int(keys.size());
	if (!count)
		return void(w[0] = 1.0f);
	const auto add = [&w](const MouthKey &k, float part) {
		w[k.shape] += part * k.percent / 100.0f;
		w[0] += part * (1.0f - k.percent / 100.0f);
	};
	int i = 0;
	while (i < count && keys[i].tick <= tick)
		++i;
	if (i == 0 || i == count)
		return add(keys[i ? count - 1 : 0], 1.0f);
	const float part = (tick - keys[i - 1].tick) / (keys[i].tick - keys[i - 1].tick);
	add(keys[i - 1], 1.0f - part);
	add(keys[i], part);
}
void mouth_pose(const Mouth &m, std::span<const MouthKey> keys, const uintptr_t (&tables)[2], float tick, float (*out)[4])
{
	float w[kMouthShapesMax] = {}, shape[kFaceChannels][4], sum[_countof(kMouthJoints) * 2][4] = {};
	mouth_weights(keys, tick, w);
	for (int s = 0; s < int(m.shapes.size()); ++s)
	{
		if (w[s] <= 0.0f)
			continue;
		const uintptr_t table = tables[m.shapes[s].clip & kSecondTable ? 1 : 0];
		const uintptr_t data = table ? reinterpret_cast<FnClipOf>(t7::exe_base() + kClipOf)(table, m.shapes[s].clip & ~kSecondTable) : 0;
		if (!data || reinterpret_cast<FnClipSample>(t7::exe_base() + kClipSample)(data, shape, m.shapes[s].tick, 0) != kFaceChannels)
			return;
		for (int c = 0; c < static_cast<int>(_countof(sum)); ++c)
		{
			const float *v = shape[kMouthJoints[c / 2] * 2 + (c & 1)];
			const bool flip = (c & 1) && sum[c][0] * v[0] + sum[c][1] * v[1] + sum[c][2] * v[2] + sum[c][3] * v[3] < 0.0f; // q and -q = the same turn
			for (int k = 0; k < 4; ++k)
				sum[c][k] += (flip ? -w[s] : w[s]) * v[k];
		}
	}
	for (int c = 1; c < static_cast<int>(_countof(sum)); c += 2)
	{
		const float len = sqrtf(sum[c][0] * sum[c][0] + sum[c][1] * sum[c][1] + sum[c][2] * sum[c][2] + sum[c][3] * sum[c][3]);
		if (!(len > 0.5f && len < 1.1f))
			return; // not quaternions: leave the game's face
		for (float &v : sum[c])
			v /= len;
	}
	for (int c = 0; c < static_cast<int>(_countof(sum)); ++c)
		memcpy(out[kMouthJoints[c / 2] * 2 + (c & 1)], sum[c], sizeof(sum[c]));
}
const MouthScene *mouth_scene(const Skin &s, int clip)
{
	if (s.mouth)
		for (const MouthScene &m : s.mouth->scenes)
			if (m.clip == clip)
				return &m;
	return nullptr;
}
bool is_mouth_clip(int clip) // of any skin: sorts out nearly every call before the fighter is looked at
{
	for (const Skin &s : kSkins)
		if (mouth_scene(s, clip))
			return true;
	return false;
}
// ---------------------------------------------------------------- a taller skin's intro camera (2026-12-18, author: fr_s02's last shot
// "seems to focus in on his mouth instead of his whole face" - Raven's head sits 7 cm above Master Raven's). From the moment a wearer's face
// starts the skin's lift_clip (the intro's scene clip, property 0x84C2; it plays only in that intro) until the fighter's move (+0x350) changes,
// the final view (main.cpp cam_set_hook, exe+0x34DE4F0 = what the intro draws, the research notes 18.5) goes up by lift_mm: eye and look-at together,
// a straight lift like Camera Height, every shot of that intro. Only this screen's view: nothing of the fight.
// Author's tests 2026-12-18: (1) "battle phase 1" never came - the intro runs in phase 0; (2) ending with the face clip (3.2 s) may drop the
// last shot, "still half a head too low" -> held for the whole move, and a dev slider (F1) for the height; (3) the slider "isn't doing anything"
// though the log shows 280 / 400 mm lifted for his whole intro: the screen does not draw this intro from 0x34DE4F0 (as the boss's win pose,
// the research notes 18.5) -> EVERY view the setter writes goes up, except one copied from a view already lifted (its eye + look-at equal one we
// just handed out), so nothing goes up twice. Dev log: how many views were lifted / passed as copies. (4) Works; the author picked 10 cm
// with a dev slider (removed again), now Raven's lift_mm.
namespace rage { int view_lift(bool &active); void view_settled(); } // below: a skin's own Rage Art start-up camera, down for a shorter skin
bool intro_lift(uintptr_t dst, float *v)
{
	static float out[64][6];   // the last lifted views (eye, look-at): a view equal to one is a copy of it
	static int out_n = 0, lifted_n = 0, copies_n = 0;
	static uintptr_t slots[48];
	static int slots_n = 0;
	struct Held { int move = -1; uint64_t from = 0; };
	static Held held[2];
	static int was[2] = { -1, -1 }, logged = -1;
	int lift = 0, who = -1;
	const bool fight = t7::read_global(0x34CD4E0 + 0x14) == 4;
	for (int i = 0; i < 2; ++i)
	{
		if (fight)
			was[i] = -1; // the next intro's clip counts as new even if the face still holds it
		const uintptr_t f = t7::exe_base() + (i ? t7::kLiveP2 : t7::kLiveP1);
		uintptr_t face = 0;
		int clip = 0, move = -1;
		const int k = worn_by(f);
		if (k < 0 || !kSkins[k].lift_clip || !t7::rd(f + 0x350, move))
		{
			held[i].move = -1;
			continue;
		}
		if (!fight && t7::rd(f + 0x20, face) && face && t7::rd(face + 0x20, clip) && clip != was[i])
		{
			if ((clip & 0x4000) && !fight) // dev log: a wearer's scene clips outside the fight
				SK_DLOG("skins: intro camera: P%d's face clip 0x%X, move %d (phase %d)", i + 1, clip, move, t7::read_global(0x34CD4E0 + 0x14));
			if (clip == kSkins[k].lift_clip)
				held[i].move = move, held[i].from = GetTickCount64();
			was[i] = clip;
		}
		if (held[i].move >= 0 && move != held[i].move)
			held[i].move = -1;
		if (held[i].move >= 0)
			lift = kSkins[k].lift_mm, who = i;
	}
	bool rage_active = false;
	if (!lift) // 2026-12-20: Bruce's Rage Art start-up shot (Fahkumram's, framed for a taller man) - the same straight move, down
		if (const int rl = rage::view_lift(rage_active); rl)
			lift = rl, who = 2;
	if (who != logged)
	{
		SK_DLOG("skins: intro camera %s (battle phase %d, %d mm, %.1f s; before: %d views lifted, %d copies passed, %d slots)",
			who < 0 ? "back to the game's" : who == 2 ? "moved for a skin's own Rage Art start-up" : who ? "up for P2's intro" : "up for P1's intro",
			t7::read_global(0x34CD4E0 + 0x14), lift, logged >= 0 && logged < 2 ? double(GetTickCount64() - held[logged].from) / 1000.0 : 0.0, lifted_n, copies_n, slots_n);
		logged = who, lifted_n = copies_n = slots_n = out_n = 0;
	}
	if (!lift || dst == t7::exe_base() + 0x34DE6F0) // the smoothed battle camera follows its own last value: lifting it would pile up
		return false;
	for (int j = 0; j < std::min(out_n, 64); ++j)
		if (memcmp(out[j], v, 3 * sizeof(float)) == 0 && memcmp(out[j] + 3, v + 4, 3 * sizeof(float)) == 0)
			return ++copies_n, false; // already up
	if (slots_n < 48 && std::find(slots, slots + slots_n, dst) == slots + slots_n)
		slots[slots_n++] = dst;
	float mm = float(lift);
	if (who == 2)
	{ // the Rage Art start-up: full on the close-up, less as the shot goes back out to the fight's own view (author's test 2026-12-20: lowered all
	  // the way, the zoom-out "appears unnecessarily lowered" and the camera jumped up when it ended) - by how far this view is from the battle
	  // camera's (eye + look-at, 2 m or more = all of it); held after the start-up rows until the view is back (rage::view_settled)
		float bc[7] = {};
		float w = 1.0f;
		if (t7::safe_copy(bc, t7::exe_base() + 0x34DE6F0, sizeof bc))
			w = std::clamp((std::hypot(v[0] - bc[0], v[1] - bc[1], v[2] - bc[2]) + std::hypot(v[4] - bc[4], v[5] - bc[5], v[6] - bc[6])) / 2000.0f, 0.0f, 1.0f);
		if (w < 0.01f && !rage_active)
			rage::view_settled();
		mm *= w;
		if (std::fabs(mm) < 0.5f)
			return false;
	}
	v[1] += mm, v[5] += mm; // +y = up, in mm
	float *o = out[out_n++ % 64];
	memcpy(o, v, 3 * sizeof(float)), memcpy(o + 3, v + 4, 3 * sizeof(float));
	++lifted_n;
	return true;
}
// ---------------------------------------------------------------- own scenes (2026-12-19, Bruce's Win Pose 4 from Tekken 6; table: OwnScene)
// While the base's win pose with the scene's face clip plays (pose_win forces it; property 0x84C2 = the clip on phase 8's first frame), a side that
// wears the skin is put into a copy of that move (0xB0 bytes) with the skin's body animation and length, and without its voice / property lists (the
// voice, subtitle and face clip have already run - his own line, the research notes 18.x). Then, until the battle phase changes: the hand players follow the body
// on the skin's finger animation (warmup.hpp build_hand_mota), the face is sampled from the skin's face animation by the game's own decoder
// (face_pose_hook), and every view the setter writes is the skin's camera (cam_set_hook), anchored where the body is DRAWN (scenes play at the
// stage origin: the root slot of the fighter's bone buffer on frames 1-5, as the machine's scenes). The phase-8 camera exit (secret_boss.hpp
// camend_hook) answers "no" until the body's last frame and "yes" from then on, so the part lasts exactly as long as the skin's animation (Josie's
// camera animation is shorter or longer). Offline battles only: online the game's own pose plays (pose_index answers -1 there).
namespace cuspose { uintptr_t pose_row(uintptr_t ms, int kind); } // below: the base's move a Customization preview entry plays for the skin (0 = none)
namespace scene
{
struct Files
{
	bool tried = false, ok = false;
	uint8_t *body = nullptr, *body_be = nullptr, *face = nullptr, *mota = nullptr; // body_be: for a moveset kept big-endian (warmup.hpp play())
	uint32_t frames = 0, face_frames = 0, cam_frames = 0;
	std::vector<float> cam; // 7 floats a frame (t6anim.py camera())
	std::vector<float> root_y;  // the body's root height per frame (movement + root channel), for the floor height
	std::vector<float> root_xz; // .. and its x / z: the drawn root less this = the scene's origin (the camera's anchor; intro B stands 27 cm aside)
};
enum Kind { kIntro = 0, kWin = 1 };
constexpr const char *kKindName[2] = { "intro", "win pose" };
Files g_files[kN][2];
const OwnScene *scene_of(int k, int kind) { return kind == kIntro ? kSkins[k].intro_scene : kSkins[k].win_scene; }
bool in_phase(int kind, int phase) { return kind == kIntro ? phase == 0 || phase == 1 : phase == 8; } // intro scenes start in phase 0 (the research notes 15.18)
struct Side
{
	alignas(16) uint8_t move[0xB0] = {};
	bool active = false, done[2] = {}; // done = this intro / phase 8 had its scene
	int kind = kWin;
	int k = -1, n = 0;                 // the skin, frames since the start
	bool said_bit = false, set_bit = false, said_cam = false;
	uint32_t props[4][3] = {};         // our copy's extra property list (move +0x80): the base's voice entry when it comes after frame 1 (12-byte entries, zero-ended)
	uintptr_t f = 0;
	float px = 0, pz = 0, yaw = 0;     // the camera's anchor
	float floor = 0;                   // the stage's floor height (Season 3 stages: Island Paradise 7 m, Cave of Enlightenment 30 m)
	int anchored = 0;
	uint8_t hand_save[2][warmup::kHandPlayerSize] = {};
	bool hands = false, said_face = false;
	uintptr_t ms = 0;  // the fighter's moveset (+0x1520) when the scene started: the saved hand players point into it
	int views = 0;     // dev log: the game's own views seen
	float bc[14] = {}; // the smoothed battle camera 0x34DE6F0 before the scene's first write to it (put back when an intro ends)
	bool bc_saved = false;
};
Side g_side[2];

uint8_t *read_file(const std::wstring &p, size_t &n)
{
	std::ifstream f(p, std::ios::binary);
	std::vector<char> v((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
	n = v.size();
	if (v.empty())
		return nullptr;
	auto *m = static_cast<uint8_t *>(VirtualAlloc(nullptr, v.size(), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)); // kept: the game points at it
	if (m)
		memcpy(m, v.data(), v.size());
	return m;
}
const Files *files(int k, int kind) // game thread
{
	Files &F = g_files[k][kind];
	const OwnScene *s = scene_of(k, kind);
	if (F.tried || !s)
		return F.ok ? &F : nullptr;
	F.tried = true;
	const std::wstring at = g_dir + L"skins\\" + s->dir + L"\\" + s->name;
	size_t n = 0;
	std::vector<char> v;
	auto whole = [&](const std::wstring &p, std::vector<char> &out) {
		std::ifstream f(p, std::ios::binary);
		out.assign((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
		return warmup::whole_c8(out);
	};
	if (!whole(at + L".bin", v))
		return logf("skins: %s's own %s: %ls.bin missing or damaged - the base's plays", kSkins[k].name, kKindName[kind], s->name), nullptr;
	F.body = static_cast<uint8_t *>(VirtualAlloc(nullptr, v.size(), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
	if (!F.body)
		return nullptr;
	memcpy(F.body, v.data(), v.size()), memcpy(&F.frames, F.body + 4, 4);
	{
		const uint32_t nb = *reinterpret_cast<uint16_t *>(F.body + 2);
		const float *val = reinterpret_cast<const float *>(F.body + 8 + nb * 4);
		for (uint32_t f = 0; f < F.frames && nb >= 2; ++f)
		{
			const float *r = &val[size_t(f) * nb * 3];
			F.root_y.push_back(r[1] + r[4]), F.root_xz.push_back(r[0] + r[3]), F.root_xz.push_back(r[2] + r[5]);
		}
	}
	if ((F.body_be = static_cast<uint8_t *>(VirtualAlloc(nullptr, v.size(), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE))))
		memcpy(F.body_be, v.data(), v.size()), warmup::byteswap_c8(F.body_be), *reinterpret_cast<uint32_t *>(F.body_be + 4) = _byteswap_ulong(F.frames);
	std::vector<char> h[2];
	if (whole(at + L"_HandL.bin", h[0]) && whole(at + L"_HandR.bin", h[1]))
		F.mota = warmup::build_hand_mota(h, F.frames);
	if (whole(at + L"_Face.bin", v) && *reinterpret_cast<uint16_t *>(v.data() + 2) == kFaceChannels)
		if ((F.face = static_cast<uint8_t *>(VirtualAlloc(nullptr, v.size(), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE))))
			memcpy(F.face, v.data(), v.size()), memcpy(&F.face_frames, F.face + 4, 4);
	if (uint8_t *c = read_file(at + L"_Cam.bin", n); c && n >= 8 && !memcmp(c, "T6CM", 4))
	{
		uint32_t fr = 0;
		memcpy(&fr, c + 4, 4);
		if (fr && n >= 8 + size_t(fr) * 28)
			F.cam.assign(reinterpret_cast<float *>(c + 8), reinterpret_cast<float *>(c + 8) + size_t(fr) * 7), F.cam_frames = fr;
	}
	F.ok = true;
	logf("skins: %s's own %s loaded: body %u frames, fingers %s, face %u frames, camera %u frames", kSkins[k].name, kKindName[kind], F.frames, F.mota ? "yes" : "NO",
		F.face_frames, F.cam_frames);
	return &F;
}
bool drawn_anchor(int idx, float &x, float &z, float &yaw, float *y = nullptr) // the root slot of the fighter's bone buffer (secret_boss.hpp drawn_anchor)
{
	float m[40];
	if (!warmup::g_main_mats[idx] || !t7::safe_copy(m, warmup::g_main_mats[idx], sizeof m))
		return false;
	for (int i = 16; i < 31; ++i)
		if (!std::isfinite(m[i]))
			return false;
	if (std::hypot(m[24], m[26]) < 0.5f || std::fabs(m[28]) > 100000 || std::fabs(m[30]) > 100000)
		return false;
	x = m[28], z = m[30], yaw = std::atan2(m[24], m[26]);
	if (y)
		*y = m[29];
	return true;
}
// the hand players back as they were. In phase 8 (the animation's end): all of it. Late (author's test 2026-12-19: Arcade went straight on to the
// next fight, the mod saw phase 8 end only there and put back the last match's pointers - the warmup then read freed memory and the game crashed):
// only the two list pointers, only into players that still hold our MOTA, and only while the fighter still has the same moveset; else they stay on
// our MOTA (it is never freed; the stance asks for the +0x08 list anyway) and the game's own next request takes over.
// the fighter's base position and facing (+0xE0 / +0xE8, +0x1B8): where the scene is drawn from, readable from the scene's first frame on (the drawn root
// still shows the base's own pose there - author's test 2026-12-19: the intro's camera "twisted" for a frame)
bool base_anchor(uintptr_t p, float &x, float &z, float &yaw)
{
	float bx = 0, bz = 0, by = 0;
	if (!t7::rd(p + 0xE0, bx) || !t7::rd(p + 0xE8, bz) || !t7::rd(p + 0x1B8, by) || !std::isfinite(bx) || !std::isfinite(bz) || !std::isfinite(by) ||
		std::fabs(bx) > 100000 || std::fabs(bz) > 100000 || std::fabs(by) > 7.0f)
		return false;
	x = bx, z = bz, yaw = by;
	return true;
}
void hands_restore(uintptr_t p, Side &s, bool late)
{
	if (!s.hands)
		return;
	s.hands = false;
	uintptr_t ms = 0;
	t7::rd(p + 0x1520, ms);
	if (!late && ms == s.ms)
		return void(memcpy(reinterpret_cast<void *>(p + warmup::kHandPlayers), s.hand_save, sizeof s.hand_save));
	int put = 0, left = 0;
	for (int h = 0; h < 2; ++h)
	{
		uint8_t *hp = reinterpret_cast<uint8_t *>(p + warmup::kHandPlayers + h * warmup::kHandPlayerSize);
		uint8_t *now = nullptr;
		if (!t7::rd(uintptr_t(hp), now) || now != g_files[s.k][s.kind].mota)
			continue; // the game set this player itself
		if (ms && ms == s.ms)
			memcpy(hp, s.hand_save[h], 16), ++put;
		else
			++left;
	}
	logf("skins: %s's hands after a late end: %d player(s) back on the moveset's lists, %d left on ours (%s)", kSkins[s.k].name, put, left,
		ms == s.ms ? "same moveset" : "the moveset changed");
}
void stop(Side &s, uintptr_t p, const char *why)
{
	if (!s.active)
		return;
	hands_restore(p, s, !in_customization() && !in_phase(s.kind, t7::read_global(0x34CD4E0 + 0x14)));
	s.active = false;
	// (author's test 2026-12-25, VS Ghost Opponent, Bruce on P2 = the last intro before round 1) the smoothed battle camera held his intro's last view: the
	// round 1 camera shot starts from it (zoomed on the other side) and the game's smoothing pulled it back to the fight view in a fast pan. It follows its
	// own last value, so the value from before his intro goes back - as after the game's own intros, which never write it
	if (s.bc_saved && s.kind == kIntro)
	{
		memcpy(reinterpret_cast<void *>(t7::exe_base() + 0x34DE6F0), s.bc, sizeof s.bc);
		warmup::g_cam_relock = true;
		logf("skins: %s's own intro: the battle camera from before it put back", s.k >= 0 ? kSkins[s.k].name : "?");
	}
	s.bc_saved = false;
	logf("skins: %s's own %s ended after %d frames (%s)", s.k >= 0 ? kSkins[s.k].name : "?", kKindName[s.kind], s.n, why);
}
// the move's frame counter (1 = its first frame; the machine's scene cameras index frame t - 1); 0 until the game plays our move: before that the
// counter holds the 99999 that asks for the move change (author's test 1: read as "over", it ended the part on the first frame)
int frame_of(const Side &s);
void anchor_log(uintptr_t p, int idx, const Side &s);
int frame_of(const Side &s)
{
	int32_t t = 0;
	uintptr_t cur = 0;
	if (!t7::rd(s.f + warmup::kCurMove, cur) || cur != uintptr_t(s.move) || !t7::rd(s.f + warmup::kMoveTimer, t) || t < 0 || t > 100000 - 2)
		return 0;
	return t;
}
// dev (author's test 2026-12-19: on Cave of Enlightenment his camera stood out of bounds; his drawn root read 16137 / -1085 facing -15 deg there,
// about 150 / 1084 facing 0 or 180 on four other stages): the drawn root with its height, the fight fields, the round-start base position
void anchor_log(uintptr_t p, int idx, const Side &s)
{
	float m[40] = {}, fx = 0, fz = 0, bx = 0, bz = 0, yaw = 0;
	int16_t shown = 0;
	if (warmup::g_main_mats[idx])
		t7::safe_copy(m, warmup::g_main_mats[idx], sizeof m);
	t7::rd(p + 0x1610, fx), t7::rd(p + 0x1618, fz), t7::rd(p + 0xE0, bx), t7::rd(p + 0xE8, bz), t7::rd(p + 0x1B8, yaw), t7::rd(p + 0x1C2, shown);
	SK_DLOG("skins: own %s frame %d (%d): drawn root %.0f %.0f %.0f (fwd %.3f %.3f) | anchor %.0f %.0f %.1f deg | fight fields %.0f %.0f, base %.0f %.0f, "
		"yaw %.3f, shown %.1f deg", kKindName[s.kind], frame_of(s), s.n, m[28], m[29], m[30], m[24], m[26], s.px, s.pz, s.yaw * 57.29578f, fx, fz, bx, bz, yaw, shown * 180.0f / 32768.0f);
}
// game thread, once per fighter per frame (main.cpp decode_hook)
void tick(uintptr_t p, int idx)
{
	Side &s = g_side[idx];
	const int phase = t7::read_global(0x34CD4E0 + 0x14);
	const bool cus = in_customization(); // the preview's poses (2026-12-24): one battle phase for all, the move tells which
	if (s.active && !cus && !in_phase(s.kind, phase))
		stop(s, p, "the battle phase moved on");
	if (s.active && cus && worn_by(p) != s.k)
		stop(s, p, "the skin's item came off the preview");
	for (int kd : { kIntro, kWin })
		if (cus || !in_phase(kd, phase))
			s.done[kd] = false;
	if (s.active)
	{
		const Files &F = g_files[s.k][s.kind];
		const OwnScene &sc = *scene_of(s.k, s.kind);
		uintptr_t cur = 0;
		t7::rd(p + warmup::kCurMove, cur);
		if (++s.n > 2 && cur != uintptr_t(s.move))
			return stop(s, p, "the game started another move");
		const int t = frame_of(s);
		if (s.n == 1 || t == 1)
			logf("skins: %s's own %s: frame %d of the game's count after %d frame(s) (phase %d)", kSkins[s.k].name, kKindName[s.kind], t, s.n, phase);
		if (s.n <= 5 || s.anchored < 1)
			if (float y = 0, x = 0, z = 0, yaw = 0; drawn_anchor(idx, x, z, yaw, &y))
			{ // the scene's origin = the drawn root less the file's root at this frame (x / z turned by the facing, all x drawn_k) = the fighter's base position
			  // and facing (+0xE0 / +0xE8, +0x1B8; equal in every log: the intro's start point, the win pose's stage start point) - those are used, the drawn
			  // one is the fallback. The floor = the drawn root's height less the file's (the views are in world height; Season 3 stages have it high up)
				const int f = std::clamp(t - 1, 0, int(F.root_y.size()) - 1);
				const float cy = cosf(yaw), sy = sinf(yaw), rx = F.root_xz.empty() ? 0.0f : F.root_xz[f * 2] * sc.drawn_k,
							rz = F.root_xz.empty() ? 0.0f : F.root_xz[f * 2 + 1] * sc.drawn_k;
				const float ox = x - (rx * cy + rz * sy), oz = z - (-rx * sy + rz * cy);
				if (!base_anchor(p, s.px, s.pz, s.yaw))
					s.px = ox, s.pz = oz, s.yaw = yaw;
				s.floor = F.root_y.empty() ? 0.0f : y - F.root_y[f] * sc.drawn_k;
				if (++s.anchored == 1 || s.n == 5)
					logf("skins: %s's own %s: camera anchor %.0f %.0f facing %.1f deg (from the drawn root %.0f %.0f facing %.1f), floor at %.0f mm", kSkins[s.k].name,
						kKindName[s.kind], s.px, s.pz, s.yaw * 57.29578f, ox, oz, yaw * 57.29578f, s.floor);
			}
		if (s.kind == kIntro && t > 0) // the intro part moves on on the scene-done bit (+0xC40 bit 1): kept clear until our last 3 frames, then set (the research notes 18.1)
		{
			volatile uint32_t *bits = reinterpret_cast<volatile uint32_t *>(p + 0xC40);
			if (t + 3 <= int(F.frames))
			{
				if ((*bits & 1) && !s.said_bit)
					s.said_bit = true, logf("skins: %s's own intro frame %d: the game marked the scene done (the base's intro over) - held until his ends", kSkins[s.k].name, t);
				*bits &= ~1u;
			}
			else
			{
				if (!s.set_bit)
					s.set_bit = true, logf("skins: %s's own intro frame %d of %u: scene done", kSkins[s.k].name, t, F.frames);
				*bits |= 1u;
			}
		}
		if (s.n <= 3 || s.n == 10 || s.n == 60)
			anchor_log(p, idx, s);
		if (F.mota && t >= int(F.frames))
		{
			if (s.hands)
				hands_restore(p, s, false), logf("skins: %s's own %s: last frame - the hand players are the game's again", kSkins[s.k].name, kKindName[s.kind]);
		}
		else if (F.mota && s.hands && cur == uintptr_t(s.move))
			for (int h = 0; h < 2; ++h)
			{
				uint8_t *hp = reinterpret_cast<uint8_t *>(p + warmup::kHandPlayers + h * warmup::kHandPlayerSize);
				*reinterpret_cast<uint8_t **>(hp) = F.mota;
				*reinterpret_cast<int32_t *>(hp + 0x14) = h;
				*reinterpret_cast<float *>(hp + 0x10) = float(std::clamp<int>(t, 0, int(F.frames) - 1));
			}
		return;
	}
	int kind = in_phase(kWin, phase) ? kWin : in_phase(kIntro, phase) ? kIntro : -1;
	// the machine's fight (author 2026-12-20: "Start with Bruce's own win pose in the machine's fight. Don't worry about his intro"): no intro of ours;
	// the win pose only once the player's own win pose is handed back after her lose pose (secret_boss.hpp lose stage 2: the game's move restarted -
	// before that the player stands in their idle, hidden, while the face may still hold the scene clip from phase 8's first frame)
	const bool machine = !cus && boss::ours();
	const int k = worn_by(p);
	uintptr_t face = 0, cur = 0, ms = 0;
	if (cus)
	{ // Customization: while the fighter plays the base's move a preview entry was pointed at (cuspose) - never on what comes after it, whose face may
	  // still hold the scene's clip
		kind = -1;
		if (k >= 0 && t7::rd(p + warmup::kCurMove, cur) && cur && t7::rd(p + 0x1520, ms))
			for (int kd : { kIntro, kWin })
				if (scene_of(k, kd) && cur == cuspose::pose_row(ms, kd))
					kind = kd;
	}
	else if (t7::read_global(t7::kGameMode) != t7::kModePractice)
		return;
	if (kind < 0 || s.done[kind] || csf::online_now() || (machine && kind != kWin))
		return;
	if (k < 0 || !scene_of(k, kind))
		return;
	int clip = 0;
	if (!t7::rd(p + 0x20, face) || !face || !t7::rd(face + 0x20, clip) || clip != scene_of(k, kind)->clip || !t7::rd(p + warmup::kCurMove, cur) || !cur)
		return;
	if (machine && cur != uintptr_t(boss::player_pose_now()))
		return;
	if (machine)
		logf("skins: %s's own win pose after the machine's lose pose", kSkins[k].name);
	s.done[kind] = true;
	const Files *F = files(k, kind);
	if (!F)
		return;
	uintptr_t anim = 0;
	uint8_t first = 0;
	t7::rd(cur + 0x10, anim);
	const bool little = anim && t7::rd(anim, first) && (first == 0xC8 || first == 0x64);
	if (!little && !F->body_be)
		return;
	memcpy(s.move, reinterpret_cast<void *>(cur), sizeof s.move);
	*reinterpret_cast<uintptr_t *>(s.move + 0x10) = uintptr_t(little ? F->body : F->body_be);
	*reinterpret_cast<int32_t *>(s.move + 0x68) = int32_t(F->frames);
	for (int o : { 0x78, 0x80, 0x88, 0x90 }) // voice, properties, start / end properties: they have run (or would run twice)
		*reinterpret_cast<uintptr_t *>(s.move + o) = 0;
	// .. except the voice by move name (0x84CB) when the base posts it after frame 1: Josie's intro mu_s00 has it at frame 2 (her win pose at the move's
	// start, 0x8001) - author's test 2026-12-19: his intro had no voice. Kept as it is (frame word, id, value) in a list of our own.
	memset(s.props, 0, sizeof s.props);
	int np = 0;
	uintptr_t pl = 0;
	if (t7::rd(cur + 0x80, pl) && pl)
		for (int i = 0; i < 64 && np < 3; ++i)
		{
			uint32_t e[3] = {};
			if (!t7::safe_copy(e, pl + i * 12, sizeof e) || !e[1])
				break;
			if (e[1] == 0x84CB && !(e[0] & 0x8000))
				memcpy(s.props[np++], e, sizeof e);
		}
	if (np)
		*reinterpret_cast<uintptr_t *>(s.move + 0x80) = uintptr_t(&s.props[0][0]);
	if (F->mota)
		memcpy(s.hand_save, reinterpret_cast<void *>(p + warmup::kHandPlayers), sizeof s.hand_save), s.hands = true;
	s.active = true, s.kind = kind, s.k = k, s.f = p, s.n = 0, s.anchored = 0, s.said_face = false, s.views = 0, s.ms = 0, s.floor = 0;
	s.said_bit = s.set_bit = s.said_cam = false, s.bc_saved = false;
	t7::rd(p + 0x1520, s.ms);
	if (float y = 0; drawn_anchor(idx, s.px, s.pz, s.yaw, &y) && !F->root_y.empty())
		s.floor = y - F->root_y[0] * scene_of(k, kind)->drawn_k; // near enough for the frame before the game plays our move (the base's pose is drawn)
	base_anchor(p, s.px, s.pz, s.yaw);
	*reinterpret_cast<uintptr_t *>(p + warmup::kNextMove) = uintptr_t(s.move);
	*reinterpret_cast<int32_t *>(p + warmup::kMoveTimer) = 99999;
	int32_t was = 0;
	t7::rd(p + warmup::kMoveId, was);
	logf("skins: P%d %s - his own %s replaces move %d (%u frames, %s-endian moveset, phase %d, anchor %.0f %.0f facing %.1f deg, floor %.0f, %d voice entr%s kept)",
		idx + 1, kSkins[k].name, kKindName[kind], was, F->frames, little ? "little" : "big", phase, s.px, s.pz, s.yaw * 57.29578f, s.floor, np, np == 1 ? "y" : "ies");
}
// The base's scene camera is not started for a skin's own intro (author's tests 2026-12-20: two one-frame "twists" in his intro = Josie's mu_s00 camera
// changing shot at frames 110 and 250, views +0x34DCA50 / +0x34DCA90; every view the setter writes gets his camera, yet the cut reached the screen another
// way; holding the camera object's time or looking for its data in that player did not work - the player holds none). A scene camera is started by the
// move's first-frame property 0x8435 = 0x4000 + its entry in camera bank 2 (fighter +0x14A8; T7_Josie.tkmvst: mu_s00 0x4066 = entry 102, 312 frames;
// mu_w01 0x406B = 107, 254); it runs before 0x84C2. Skipped, the game falls back to its plain intro camera, which his camera replaces.
// ghostbattle.hpp propexec_hook, game thread.
bool hold_prop(uintptr_t f, uint32_t id, uint32_t value)
{
	if (id != 0x8435 || !(value & 0x4000))
		return false;
	// win poses too (Christie 2026-12-20: one twist in her Win Pose 5 once it played on Eddy's cp_w02, whose camera cuts; cp_w00's did not): the same skip
	// in phase 8, also in the machine's fight (as the win scene itself, start_scene)
	const int phase = t7::read_global(0x34CD4E0 + 0x14);
	int kind = in_phase(kIntro, phase) ? kIntro : in_phase(kWin, phase) ? kWin : -1;
	const int k = worn_by(f);
	if (in_customization()) // the preview's poses (2026-12-24): the camera's entry tells which
	{
		kind = -1;
		for (int kd : { kIntro, kWin })
			if (k >= 0 && scene_of(k, kd) && scene_of(k, kd)->base_cam == int(value & 0x3FFF))
				kind = kd;
	}
	else if (t7::read_global(t7::kGameMode) != t7::kModePractice || (kind == kIntro && boss::ours()))
		return false;
	if (kind < 0 || csf::online_now())
		return false;
	const OwnScene *sc = k >= 0 ? scene_of(k, kind) : nullptr;
	if (!sc || sc->base_cam != int(value & 0x3FFF) || !files(k, kind))
		return false;
	logf("skins: %s's own %s: the base's scene camera (0x8435 = %X) not started - the skin's own camera plays", kSkins[k].name, kKindName[kind], value);
	return true;
}
// the camera exit of phase 8 (and of the intro, if it asks; secret_boss.hpp camend_hook): -1 = no scene of ours, 0 = hold the part, 1 = end it now
int exit_answer(bool game)
{
	for (Side &s : g_side)
		if (s.active)
		{
			const int t = frame_of(s), own = t >= int(g_files[s.k][s.kind].frames) ? 1 : 0;
			if (game && !own && !s.said_cam)
				s.said_cam = true, logf("skins: %s's own %s frame %d: the game's camera animation ended (the base's) - held until his ends", kSkins[s.k].name,
					kKindName[s.kind], t);
			return own;
		}
	return -1;
}
// the face of the tick (face_pose_hook): the skin's own face animation at the body's frame
bool face(uintptr_t f, float (*out)[4])
{
	for (Side &s : g_side)
		if (s.active && s.f == f)
		{
			const Files &F = g_files[s.k][s.kind];
			if (!F.face)
				return false;
			const float t = float(std::clamp(frame_of(s) - 1, 0, int(F.face_frames) - 1));
			float tmp[kFaceChannels][4];
			const int n = reinterpret_cast<FnClipSample>(t7::exe_base() + kClipSample)(uintptr_t(F.face), tmp, t, 0);
			if (n != kFaceChannels)
			{
				if (!s.said_face)
					s.said_face = true, logf("skins: %s's own face animation: the decoder gave %d channels - the game's face stays", kSkins[s.k].name, n);
				return false;
			}
			memcpy(out, tmp, sizeof tmp);
			return true;
		}
	return false;
}
// every view the setter writes while a scene of ours plays (main.cpp cam_set_hook): the skin's camera at the body's frame (held after its last). The
// smoothed battle camera 0x34DE6F0 too (author's test 2026-12-19: left alone in the intro, the picture "twisted" for a frame twice - at the base's own shot
// changes, around his first and last word - and the win pose, where it is replaced, never did). Replacing (not lifting, as intro_lift) cannot drift.
bool view(uintptr_t dst, float *v)
{
	for (Side &s : g_side)
	{
		if (!s.active)
			continue;
		{ // dev (author's tests 2026-12-20: two one-frame "twists" in his intro, at about frames 100 and 260 = his subtitle's start and end): per view slot, the
		  // game's own value when it jumps > 0.5 m or turns > 20 deg in a frame, and frames in which the final view 0x34DE4F0 was not set through the setter
			struct Seen { uintptr_t dst; int at; float v[7]; };
			static Seen seen[24] = {};
			static int final_at = -9;
			const int t = frame_of(s);
			Seen *e = nullptr;
			for (Seen &x : seen)
				if (x.dst == dst || !x.dst)
				{
					e = &x;
					break;
				}
			if (e)
			{
				const float fl = std::hypot(v[4] - v[0], v[5] - v[1], v[6] - v[2]), fo = std::hypot(e->v[4] - e->v[0], e->v[5] - e->v[1], e->v[6] - e->v[2]);
				const float dot = fl > 1 && fo > 1 ? ((v[4] - v[0]) * (e->v[4] - e->v[0]) + (v[5] - v[1]) * (e->v[5] - e->v[1]) + (v[6] - v[2]) * (e->v[6] - e->v[2])) / (fl * fo) : 1;
				if (e->dst && t == e->at + 1 && (std::hypot(v[0] - e->v[0], v[1] - e->v[1], v[2] - e->v[2]) > 500.0f || dot < 0.94f))
					SK_DLOG("skins: own %s frame %d: view +0x%llX (game's) jumps: eye %.0f %.0f %.0f look-at %.0f %.0f %.0f fov %.1f (was eye %.0f %.0f %.0f)", kKindName[s.kind],
						t, static_cast<unsigned long long>(dst - t7::exe_base()), v[0], v[1], v[2], v[4], v[5], v[6], v[12], e->v[0], e->v[1], e->v[2]);
				e->dst = dst, e->at = t, memcpy(e->v, v, sizeof e->v);
			}
			if (dst == t7::exe_base() + 0x34DE4F0)
			{
				if (t > final_at + 1 && final_at > 0)
					SK_DLOG("skins: own %s frames %d-%d: the final view was NOT set through the setter", kKindName[s.kind], final_at + 1, t - 1);
				final_at = t;
			}
		}
		const Files &F = g_files[s.k][s.kind];
		if (!F.cam_frames)
			return false;
		if (dst == t7::exe_base() + 0x34DE6F0 && !s.bc_saved)
			s.bc_saved = t7::safe_copy(s.bc, dst, sizeof s.bc);
		if (s.views < 6) // dev: what the game itself would have shown (its own camera for the base's pose), the first views
			++s.views, SK_DLOG("skins: own %s frame %d: the game's view eye %.0f %.0f %.0f, look-at %.0f %.0f %.0f, fov %.1f", kKindName[s.kind], frame_of(s), v[0], v[1],
				v[2], v[4], v[5], v[6], v[12]);
		const int k = std::clamp(frame_of(s) - 1, 0, int(F.cam_frames) - 1);
		const float *c = &F.cam[size_t(k) * 7], sc = scene_of(s.k, s.kind)->cam_scale;
		const float ca = cosf(c[3]), sa = sinf(c[3]), cb = cosf(c[4]), sb = sinf(c[4]), cc = cosf(c[5]), sn = sinf(c[5]);
		const float up[3] = { cc * sb * sa - sn * ca, sn * sb * sa + cc * ca, cb * sa };          // R = Rz Ry Rx: up = column 1, forward = -column 2
		const float fw[3] = { -(cc * sb * ca + sn * sa), -(sn * sb * ca - cc * sa), -(cb * ca) };
		const float cy = cosf(s.yaw), sy = sinf(s.yaw);
		auto rot = [&](float x, float z, float &ox, float &oz) { ox = x * cy + z * sy, oz = -x * sy + z * cy; };
		float ex, ez, fx, fz, ux, uz;
		rot(c[0] * sc, c[2] * sc, ex, ez), rot(fw[0], fw[2], fx, fz), rot(up[0], up[2], ux, uz);
		v[0] = s.px + ex, v[1] = s.floor + c[1] * sc, v[2] = s.pz + ez;
		v[4] = v[0] + fx * 1000.0f, v[5] = v[1] + fw[1] * 1000.0f, v[6] = v[2] + fz * 1000.0f;
		v[8] = ux, v[9] = up[1], v[10] = uz;
		v[12] = 2.0f * atanf(tanf(c[6] * 0.5f) * 16.0f / 9.0f) * 180.0f / 3.14159265f;
		return true;
	}
	return false;
}
} // namespace scene
// ---------------------------------------------------------------- own idle (2026-12-20, Bruce's idle from Tekken 6; table: OwnIdle)
// The base's stance (alias 0x8001; Josie: move 1425 Ba_sKAM00_, animation muss_kamae, 50 frames, its end goes back to itself = the loop) is pointed at
// the skin's idle in the fighter's OWN moveset (+0x1520; each side loads its own - not done if both sides share one): move +0x10 = the animation (byte
// order as the moveset's), +0x68 = its length. The game loops it itself with every cancel of the stance as it is. While the fighter stands in it the hand
// players follow the idle's fingers (as the warmups do) and get their own back when it leaves. Offline battles only (not online, not replays, not the
// machine's fight); put back when that no longer holds. A new moveset (next match) starts clean - the old one is never written again.
std::atomic<int> g_idle_other{ 0 }; // F1 (dev): 1 = the table's other idle instead of its default
namespace idle
{
struct Files
{
	bool tried = false;
	uint8_t *le = nullptr, *be = nullptr, *mota = nullptr;
	uint32_t frames = 0;
};
Files g_files[kN][2];
struct Side
{
	uintptr_t ms = 0, stance = 0, orig_anim = 0, last_move = 0; // last_move: dev log of the moves he plays
	int32_t orig_len = 0;
	uintptr_t also[2] = {}, also_anim[2] = {}; // OwnIdle::also rows patched (their animation only) and what they had
	int patched = -1;             // the version in the moveset now, -1 = none
	bool hands = false;
	uint8_t hand_save[2][warmup::kHandPlayerSize] = {};
	int k = -1;
};
Side g_side[2];
const Files *files(int k, int v)
{
	Files &F = g_files[k][v];
	const OwnIdle *d = kSkins[k].idle;
	if (!d)
		return nullptr;
	if (F.tried)
		return F.le ? &F : nullptr;
	F.tried = true;
	const std::wstring at = g_dir + L"skins\\" + d->dir + L"\\" + (v ? d->other : d->name);
	auto whole = [&](const std::wstring &p, std::vector<char> &out) {
		std::ifstream f(p, std::ios::binary);
		out.assign((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
		return warmup::whole_c8(out);
	};
	std::vector<char> b, h[2];
	if (!whole(at + L".bin", b))
		return logf("skins: %s's own idle (%ls) missing or damaged - the base's stance stays", kSkins[k].name, v ? d->other : d->name), nullptr;
	auto *le = static_cast<uint8_t *>(VirtualAlloc(nullptr, b.size(), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)); // kept: the moveset points at it
	auto *be = static_cast<uint8_t *>(VirtualAlloc(nullptr, b.size(), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
	if (!le || !be)
		return nullptr;
	memcpy(le, b.data(), b.size()), memcpy(be, b.data(), b.size()), memcpy(&F.frames, le + 4, 4);
	warmup::byteswap_c8(be), *reinterpret_cast<uint32_t *>(be + 4) = _byteswap_ulong(F.frames);
	if (whole(at + L"_HandL.bin", h[0]) && whole(at + L"_HandR.bin", h[1]))
		F.mota = warmup::build_hand_mota(h, F.frames);
	F.le = le, F.be = be;
	logf("skins: %s's own idle loaded (%ls): %u frames, fingers %s", kSkins[k].name, v ? d->other : d->name, F.frames, F.mota ? "yes" : "NO");
	return &F;
}
void hands_back(uintptr_t p, Side &s)
{
	if (!s.hands)
		return;
	s.hands = false;
	const uint8_t *mota = s.patched >= 0 ? g_files[s.k][s.patched].mota : nullptr;
	for (int h = 0; h < 2; ++h)
	{
		uint8_t *hp = reinterpret_cast<uint8_t *>(p + warmup::kHandPlayers + h * warmup::kHandPlayerSize);
		uint8_t *now = nullptr;
		if (!t7::rd(uintptr_t(hp), now) || now != mota)
			continue; // the game set this player itself (the next move's own hands)
		memcpy(hp, s.hand_save[h], warmup::kHandPlayerSize); // the stance's hands, blending from ours (as the warmups)
		*reinterpret_cast<int32_t *>(hp + 0x18) = 10;
	}
}
void unpatch(uintptr_t p, Side &s, const char *why)
{
	if (s.patched < 0)
		return;
	hands_back(p, s);
	uintptr_t ms = 0;
	if (t7::rd(p + 0x1520, ms) && ms == s.ms && s.stance)
	{
		*reinterpret_cast<uintptr_t *>(s.stance + 0x10) = s.orig_anim, *reinterpret_cast<int32_t *>(s.stance + 0x68) = s.orig_len;
		for (int a = 0; a < 2; ++a)
			if (s.also[a])
				*reinterpret_cast<uintptr_t *>(s.also[a] + 0x10) = s.also_anim[a];
	}
	for (int a = 0; a < 2; ++a)
		s.also[a] = s.also_anim[a] = 0;
	logf("skins: %s's own idle taken out of the stance (%s)", s.k >= 0 ? kSkins[s.k].name : "?", why);
	s.patched = -1;
}
// game thread, once per fighter per frame (skins::scene_tick)
void tick(uintptr_t p, int idx)
{
	Side &s = g_side[idx];
	uintptr_t ms = 0, cur = 0;
	int32_t move_id = 0;
	t7::rd(p + 0x1520, ms), t7::rd(p + warmup::kCurMove, cur), t7::rd(p + warmup::kMoveId, move_id);
	if (ms != s.ms) // a new moveset (next match): the old one is not ours to write any more
	{
		if (s.patched >= 0)
			logf("skins: %s's own idle: a new moveset - starts clean", s.k >= 0 ? kSkins[s.k].name : "?");
		s = Side{}, s.ms = ms;
	}
	if (!ms)
		return;
	const uintptr_t other = t7::exe_base() + (idx ? t7::kLiveP1 : t7::kLiveP2);
	uintptr_t other_ms = 0;
	t7::rd(other + 0x1520, other_ms);
	const int k = worn_by(p);
	// (the machine's fight too - author 2026-12-20; her side never wears a skin, and a shared moveset is refused)
	const bool may = k >= 0 && kSkins[k].idle && t7::read_global(t7::kGameMode) == t7::kModePractice && !csf::online_now() && other_ms != ms;
	const int v = g_idle_other.load() ? 1 : 0;
	if (s.patched >= 0 && (!may || s.patched != v || s.k != k))
		unpatch(p, s, !may ? "not allowed here" : "the other version picked");
	if (!may)
		return;
	const Files *F = files(k, v);
	if (!F)
		return;
	if (uintptr_t now = 0; s.patched >= 0 && s.stance && t7::rd(s.stance + 0x10, now) && now != uintptr_t(F->le) && now != uintptr_t(F->be))
	{ // the game wrote the moveset again in place (author 2026-12-20: a VS rematch showed Josie's stance - same moveset address, rows fresh): patch it again
		logf("skins: %s's own idle: the game put the base's stance back (a rematch?) - again", kSkins[k].name);
		if (s.hands)
			hands_back(p, s);
		s.patched = -1, s.stance = 0;
		for (int a = 0; a < 2; ++a)
			s.also[a] = s.also_anim[a] = 0;
	}
#ifndef T7_PUBLIC
	if (k >= 0 && cur != s.last_move) // dev (step 5, author 2026-12-20: after a run stopped with back he shows the base's stance for a moment): which moves
	{
		uintptr_t moves = 0, anim = 0;
		int32_t len = 0;
		static int said = 0;
		if (t7::rd(ms + 0x210, moves) && cur >= moves && t7::rd(cur + 0x10, anim) && t7::rd(cur + 0x68, len) && said < 400)
			++said, logf("skins: %s plays move %lld (id %d, %d frames%s)", kSkins[k].name, (long long)((cur - moves) / 0xB0), move_id, len,
				s.orig_anim && anim == s.orig_anim ? ", the base's stance animation" : "");
		s.last_move = cur;
	}
#endif
	if (s.k == -2)
		return;
	if (s.patched < 0)
	{
		if (!s.stance)
		{ // the stance move = the moveset's alias 0x8001 (alias table at moveset +0x98, u16 each; as secret_boss.hpp player_idle). Author 2026-12-20: in a
		  // later practice session he showed Josie's stance - the row then taken was "what plays under the stance's id", and a session starts in move
		  // 2111 (76 frames, also id 0x8001) before 1425 (50 frames, the stance): his idle went into 2111.
			uintptr_t moves = 0;
			uint64_t n = 0;
			uint16_t idle = 0;
			if (!t7::rd(ms + 0x210, moves) || !t7::rd(ms + 0x218, n) || !moves || !t7::rd(ms + 0x98 + 2, idle) || idle >= n)
				return;
			s.stance = moves + uintptr_t(idle) * 0xB0;
		}
		uintptr_t anim = 0;
		uint8_t first = 0;
		if (!t7::rd(s.stance + 0x10, anim) || !anim || !t7::rd(anim, first) || !t7::rd(s.stance + 0x68, s.orig_len))
			return;
		const bool little = first == 0xC8 || first == 0x64;
		if (MEMORY_BASIC_INFORMATION mb{}; VirtualQuery(reinterpret_cast<void *>(s.stance), &mb, sizeof mb) != sizeof mb || mb.State != MEM_COMMIT ||
			!(mb.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) || (mb.Protect & PAGE_GUARD) ||
			s.stance + 0x70 > uintptr_t(mb.BaseAddress) + mb.RegionSize)
		{
			logf("skins: %s's own idle: the stance's row cannot be written - the base's stance stays", kSkins[k].name);
			s.k = -2; // not again for this moveset (s.stance stays set, patched stays -1)
			return;
		}
		s.orig_anim = anim, s.k = k;
		*reinterpret_cast<uintptr_t *>(s.stance + 0x10) = uintptr_t(little ? F->le : F->be);
		*reinterpret_cast<int32_t *>(s.stance + 0x68) = int32_t(F->frames);
		s.patched = v;
		uintptr_t moves = 0;
		uint64_t n = 0;
		t7::rd(ms + 0x210, moves), t7::rd(ms + 0x218, n);
		for (int a = 0; a < 2; ++a)
		{ // the other rows that play the stance animation: in the same moveset block (the same writable region), with the expected length
			const auto &al = kSkins[k].idle->also[a];
			if (al.move <= 0 || uint64_t(al.move) >= n)
				continue;
			const uintptr_t row = moves + uintptr_t(al.move) * 0xB0;
			int32_t len = 0;
			uintptr_t an = 0;
			if (MEMORY_BASIC_INFORMATION mb{}; VirtualQuery(reinterpret_cast<void *>(row), &mb, sizeof mb) != sizeof mb || mb.State != MEM_COMMIT ||
				!(mb.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) || (mb.Protect & PAGE_GUARD) || row + 0x70 > uintptr_t(mb.BaseAddress) + mb.RegionSize ||
				!t7::rd(row + 0x68, len) || len != al.frames || !t7::rd(row + 0x10, an) || !an)
			{
				logf("skins: %s's own idle: move %d is not the expected one (%d frames) - left as it is", kSkins[k].name, al.move, len);
				continue;
			}
			s.also[a] = row, s.also_anim[a] = an;
			*reinterpret_cast<uintptr_t *>(row + 0x10) = uintptr_t(little ? F->le : F->be);
			logf("skins: %s's own idle also plays in move %d (%d frames kept)", kSkins[k].name, al.move, len);
		}
		logf("skins: P%d %s - his own idle (%ls, %u frames) is the stance now (was %d frames, %s-endian moveset)", idx + 1, kSkins[k].name,
			v ? kSkins[k].idle->other : kSkins[k].idle->name, F->frames, s.orig_len, little ? "little" : "big");
	}
	// fingers: while the stance plays
	const bool in = cur && (cur == s.stance || (s.also[0] && cur == s.also[0]) || (s.also[1] && cur == s.also[1])) && F->mota;
	if (in)
	{
		const bool start = !s.hands;
		if (start)
			memcpy(s.hand_save, reinterpret_cast<void *>(p + warmup::kHandPlayers), sizeof s.hand_save), s.hands = true;
		int32_t t = 0;
		t7::rd(p + warmup::kMoveTimer, t);
		for (int h = 0; h < 2; ++h)
		{
			uint8_t *hp = reinterpret_cast<uint8_t *>(p + warmup::kHandPlayers + h * warmup::kHandPlayerSize);
			*reinterpret_cast<uint8_t **>(hp) = F->mota;
			*reinterpret_cast<int32_t *>(hp + 0x14) = h;
			*reinterpret_cast<float *>(hp + 0x10) = float(std::clamp<int>(t, 0, int(F->frames) - 1));
			if (start)
				*reinterpret_cast<int32_t *>(hp + 0x18) = 8; // blend in from the hands before
		}
	}
	else if (s.hands)
		hands_back(p, s);
}
} // namespace idle

// ---------------------------------------------------------------- own idle in Customization (2026-12-20, author: "make Bruce's own idle pose appear in
// customization mode, too, when his full body item is selected or highlighted ... When not highlighted or selected, Josie returns to her own idle pose")
// The preview runs on the fighters' movesets (probe in that screen, 2026-12-20: game mode 4, both fighter slots hold Josie's moveset and play move 552
// Mut_CST, animation muyt_item, looping into itself). While the preview object (+0x1A0 worn records) has the skin's Full Body item on (body_worn: the
// highlighted one is worn by the preview, as the hair / face logic uses it), that row is pointed at the skin's idle (as the stance in a fight: +0x10 / +0x68)
// and the fighter's fingers follow it; the move is restarted on each switch so the game blends between the two. Put back when the item comes off.
namespace cusidle
{
struct Side
{
	uintptr_t ms = 0, row = 0, orig_anim = 0;
	int32_t orig_len = 0;
	bool on = false, hands = false;
	uint8_t hand_save[2][warmup::kHandPlayerSize] = {};
	int k = -1;
	const uint8_t *mota = nullptr;
	uint32_t frames = 0;
};
Side g_side[2];
void restart(uintptr_t p, uintptr_t row)
{
	*reinterpret_cast<volatile int32_t *>(p + warmup::kMoveTimer) = 99999;
	*reinterpret_cast<volatile uint64_t *>(p + warmup::kNextMove) = row;
}
void off(uintptr_t p, Side &s, uintptr_t cur, const char *why)
{
	uintptr_t ms = 0;
	if (t7::rd(p + 0x1520, ms) && ms == s.ms && s.row)
		*reinterpret_cast<uintptr_t *>(s.row + 0x10) = s.orig_anim, *reinterpret_cast<int32_t *>(s.row + 0x68) = s.orig_len;
	if (s.hands)
		for (int h = 0; h < 2; ++h)
		{
			uint8_t *hp = reinterpret_cast<uint8_t *>(p + warmup::kHandPlayers + h * warmup::kHandPlayerSize);
			if (*reinterpret_cast<const uint8_t **>(hp) == s.mota)
				memcpy(hp, s.hand_save[h], warmup::kHandPlayerSize), *reinterpret_cast<int32_t *>(hp + 0x18) = 10;
		}
	s.hands = false, s.on = false;
	if (cur && cur == s.row)
		restart(p, s.row);
	logf("skins: Customization: %s's own idle off (%s) - the base's pose", s.k >= 0 ? kSkins[s.k].name : "?", why);
}
// game thread, once per fighter per frame (skins::idle_tick)
void tick(uintptr_t p, int idx)
{
	Side &s = g_side[idx];
	uintptr_t ms = 0, cur = 0;
	t7::rd(p + 0x1520, ms), t7::rd(p + warmup::kCurMove, cur);
	if (ms != s.ms)
		s = Side{}, s.ms = ms; // a new moveset: the old one is not ours to write
	if (!ms)
		return;
	int want = -1;
	uint64_t pv = 0;
	int32_t ch = -1;
	if (t7::rd(t7::exe_base() + kPreviewObj, pv) && pv)
		if (const int k = shown_skin(uintptr_t(pv)); k >= 0 && kSkins[k].idle && kSkins[k].idle->custom > 0 && body_worn(uintptr_t(pv), k) &&
			t7::rd(p + 0xDC, ch) && skin_of(ch) == k)
			want = k;
	if (!s.row && want >= 0)
	{
		uintptr_t moves = 0;
		uint64_t n = 0;
		const int m = kSkins[want].idle->custom;
		if (!t7::rd(ms + 0x210, moves) || !t7::rd(ms + 0x218, n) || !moves || uint64_t(m) >= n)
			return;
		const uintptr_t row = moves + uintptr_t(m) * 0xB0;
		if (MEMORY_BASIC_INFORMATION mb{}; VirtualQuery(reinterpret_cast<void *>(row), &mb, sizeof mb) != sizeof mb || mb.State != MEM_COMMIT ||
			!(mb.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) || (mb.Protect & PAGE_GUARD) || row + 0x70 > uintptr_t(mb.BaseAddress) + mb.RegionSize)
			return;
		s.row = row;
	}
	const bool in = want >= 0 && cur && cur == s.row; // only while the fighter plays the preview's move
	if (s.on)
	{
		uintptr_t now = 0;
		if (!in || want != s.k)
			return off(p, s, cur, !in && want >= 0 ? "the preview's move left" : "the item came off");
		if (t7::rd(s.row + 0x10, now) && now != s.orig_anim && *reinterpret_cast<int32_t *>(s.row + 0x68) == int32_t(s.frames))
		{ // ours: the fingers follow
			int32_t t = 0;
			t7::rd(p + warmup::kMoveTimer, t);
			for (int h = 0; h < 2; ++h)
			{
				uint8_t *hp = reinterpret_cast<uint8_t *>(p + warmup::kHandPlayers + h * warmup::kHandPlayerSize);
				const bool start = !s.hands;
				if (start)
					memcpy(s.hand_save[h], hp, warmup::kHandPlayerSize);
				*reinterpret_cast<const uint8_t **>(hp) = s.mota;
				*reinterpret_cast<int32_t *>(hp + 0x14) = h;
				*reinterpret_cast<float *>(hp + 0x10) = float(std::clamp<int>(t, 0, int(s.frames) - 1));
				if (start)
					*reinterpret_cast<int32_t *>(hp + 0x18) = 8;
			}
			s.hands = true;
		}
		else
			s.on = false, s.hands = false, logf("skins: Customization: the game wrote the preview's move again - %s's idle again", kSkins[s.k].name);
		return;
	}
	if (!in)
		return;
	const idle::Files *F = idle::files(want, g_idle_other.load() ? 1 : 0);
	uintptr_t anim = 0;
	uint8_t first = 0;
	if (!F || !t7::rd(s.row + 0x10, anim) || !anim || !t7::rd(anim, first) || !t7::rd(s.row + 0x68, s.orig_len))
		return;
	const bool little = first == 0xC8 || first == 0x64;
	if (!little && !F->be)
		return;
	s.orig_anim = anim, s.k = want, s.mota = F->mota, s.frames = F->frames;
	*reinterpret_cast<uintptr_t *>(s.row + 0x10) = uintptr_t(little ? F->le : F->be);
	*reinterpret_cast<int32_t *>(s.row + 0x68) = int32_t(F->frames);
	s.on = true;
	restart(p, s.row);
	logf("skins: Customization: P%d %s's own idle on the preview (move %d, was %d frames)", idx + 1, kSkins[want].name, kSkins[want].idle->custom, s.orig_len);
}
} // namespace cusidle

// ---------------------------------------------------------------- the skin's own poses in Customization (2026-12-24, author: "previewing the intro/win
// poses only shows that skin's intro/win poses while that skin is equipped"; answers: every intro entry plays the skin's intro and every win entry its win
// pose, Miharu fu_w00 there (fu_w01 shows the loser - in the preview another copy of her), the cameras as in a fight)
// The preview starts a pose through the alias 0x8000 move (moveset +0x98) like a fight, but by its own entries: cancels with condition 564 = 34 (the
// Customization phase) and 560 = the entry (fighter +0xCF4: Intro 1 / 2, Win Pose 1 / 2 = 0-3; a short two-entry list before them with 806 = 0, intro
// 0 / win 1). A fight picks by 588 (pose_index). While the preview shows the skin (preview_worn), those cancels' moves (+0x24) are pointed at the base's
// moves the skin's poses are: an entry that went to one of the base's intros (588 + 569 cancels) -> the skin's intro (pose_intro2 on entry 1 if it has
// one), to a win pose (588 + 564 = 8) -> its win pose (pose_win_alone if it has one). Kept per moveset (both preview fighters may share one); put back
// when the item comes off; a moveset neither fighter holds any more is forgotten, never written.
namespace cuspose
{
struct Patch
{
	uintptr_t ms = 0;
	int k = -1, n = 0;
	uintptr_t at[16] = {};
	uint16_t orig[16] = {}, now[16] = {};
	uintptr_t row[2] = {}; // the base's moves the skin's intro / win pose are (scene::tick)
};
Patch g_p[2];
constexpr uint32_t kReqEnd = 881;
bool writable(uintptr_t a, size_t n)
{
	MEMORY_BASIC_INFORMATION mb{};
	return VirtualQuery(reinterpret_cast<void *>(a), &mb, sizeof mb) == sizeof mb && mb.State == MEM_COMMIT && (mb.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) &&
		!(mb.Protect & PAGE_GUARD) && a + n <= uintptr_t(mb.BaseAddress) + mb.RegionSize;
}
int req(uintptr_t cancel, uint32_t cond) // the value condition cond asks for in this cancel's requirement list, -1 = not in it
{
	uintptr_t l = 0;
	if (!t7::rd(cancel + 8, l) || !l)
		return -1;
	for (int i = 0; i < 32; ++i)
	{
		uint32_t e[2] = {};
		if (!t7::safe_copy(e, l + i * 8, sizeof e) || e[0] == kReqEnd)
			return -1;
		if (e[0] == cond)
			return int(e[1]);
	}
	return -1;
}
uintptr_t pose_row(uintptr_t ms, int kind)
{
	for (const Patch &e : g_p)
		if (ms && e.ms == ms && e.n)
			return e.row[kind ? 1 : 0];
	return 0;
}
void restore(Patch &e, const char *why)
{
	int back = 0;
	for (int i = 0; i < e.n; ++i)
		if (*reinterpret_cast<volatile uint16_t *>(e.at[i] + 0x24) == e.now[i])
			*reinterpret_cast<volatile uint16_t *>(e.at[i] + 0x24) = e.orig[i], ++back;
	logf("skins: Customization: %s's poses off the preview (%s) - %d of %d entries back to %s's", kSkins[e.k].name, why, back, e.n, kSkins[e.k].base);
	e = Patch{};
}
void patch(Patch &e, uintptr_t ms, int k)
{
	const Skin &S = kSkins[k];
	e = Patch{}, e.ms = ms, e.k = k; // tried once per moveset and item: no retry every frame
	uintptr_t moves = 0, cl = 0;
	uint64_t n = 0;
	uint16_t a0 = 0;
	if (S.pose_intro < 0 && S.pose_win < 0)
		return;
	if (!t7::rd(ms + 0x210, moves) || !t7::rd(ms + 0x218, n) || !moves || !t7::rd(ms + 0x98, a0) || a0 >= n || !t7::rd(moves + uintptr_t(a0) * 0xB0 + 0x20, cl) || !cl)
		return void(logf("skins: Customization: %s's poses: the preview's move list not readable - %s's play", S.name, S.base));
	// the base's intros / win poses by number (588 = N), and the preview's entries
	int intro[8], win[8];
	std::fill(std::begin(intro), std::end(intro), -1), std::fill(std::begin(win), std::end(win), -1);
	uintptr_t ent[16];
	int ne = 0, c = 0;
	for (; c < 256; ++c)
	{
		const uintptr_t at = cl + uintptr_t(c) * 0x28;
		uint32_t cmd[2] = {};
		uint16_t mv = 0;
		if (!t7::safe_copy(cmd, at, sizeof cmd) || !t7::rd(at + 0x24, mv))
			return void(logf("skins: Customization: %s's poses: cancel %d not readable", S.name, c));
		if (cmd[0] == 0x8000 && cmd[1] == 0)
			break;
		if (cmd[0] || cmd[1])
			continue;
		const int pose = req(at, 588);
		if (pose >= 0 && pose < 8 && req(at, 569) == 0 && intro[pose] < 0)
			intro[pose] = mv;
		else if (pose >= 0 && pose < 8 && req(at, 564) == 8 && win[pose] < 0)
			win[pose] = mv;
		else if (pose < 0 && req(at, 564) == 34 && req(at, 560) >= 0 && ne < 16)
			ent[ne++] = at;
	}
	const auto valid = [](int pose, const int *tab) { return pose >= 0 && pose < 8 ? tab[pose] : -1; };
	const int to_win = valid(S.pose_win_alone >= 0 ? S.pose_win_alone : S.pose_win, win);
	for (int i = 0; i < ne; ++i)
	{
		uint16_t mv = 0;
		t7::rd(ent[i] + 0x24, mv);
		const bool is_intro = std::find(std::begin(intro), std::end(intro), int(mv)) != std::end(intro);
		const bool is_win = !is_intro && std::find(std::begin(win), std::end(win), int(mv)) != std::end(win);
		const int to = is_intro ? valid(S.pose_intro2 >= 0 && req(ent[i], 560) == 1 ? S.pose_intro2 : S.pose_intro, intro) : is_win ? to_win : -1;
		if (to < 0 || uint64_t(to) >= n || !writable(ent[i] + 0x24, 2))
			continue;
		e.at[e.n] = ent[i], e.orig[e.n] = mv, e.now[e.n] = uint16_t(to), ++e.n;
		*reinterpret_cast<volatile uint16_t *>(ent[i] + 0x24) = uint16_t(to);
	}
	const int ri = valid(S.pose_intro, intro);
	e.row[0] = ri >= 0 ? moves + uintptr_t(ri) * 0xB0 : 0, e.row[1] = to_win >= 0 ? moves + uintptr_t(to_win) * 0xB0 : 0;
	logf("skins: Customization: %s's poses on the preview: %d of %d entries (move %d's %d cancels) -> intro move %d%s, win pose move %d", S.name, e.n, ne, a0, c,
		ri, S.pose_intro2 >= 0 ? " (entry 1: its second intro)" : "", to_win);
}
// game thread, once per fighter per frame (skins::idle_tick)
void tick(uintptr_t p, int idx)
{
	const uintptr_t base = t7::exe_base();
	uintptr_t ms = 0, m1 = 0, m2 = 0;
	t7::rd(p + 0x1520, ms), t7::rd(base + t7::kLiveP1 + 0x1520, m1), t7::rd(base + t7::kLiveP2 + 0x1520, m2);
	for (Patch &e : g_p)
		if (e.ms && e.ms != m1 && e.ms != m2)
		{
			if (e.n)
				logf("skins: Customization: %s's preview moveset is gone - nothing to put back", kSkins[e.k].name);
			e = Patch{};
		}
	if (!ms)
		return;
	const int want = preview_worn(p);
	Patch *e = nullptr;
	for (Patch &x : g_p)
		if (x.ms == ms)
			e = &x;
	if (e && e->k != want)
	{
		if (e->n)
			restore(*e, want >= 0 ? "another skin" : "the item came off");
		else
			*e = Patch{};
		e = nullptr;
	}
	if (e || want < 0)
		return;
	for (Patch &x : g_p)
		if (!x.ms)
			return patch(x, ms, want);
	(void)idx;
}
} // namespace cuspose

// ---------------------------------------------------------------- own rage art (2026-12-20, Bruce: Fahkumram's; table: OwnRage)
// Source = the other character's moveset file as the game ships it (mothead\bin\<code>mot.bin: header, 19 table pairs {u64 offset, u64 count} from +0x150,
// rows relative to file offset 0x2E8, references = row numbers; then big-endian "MOTA" blocks: 0 = the character's own body animations, 4 = cameras).
// The game's own converter makes a MOTA little-endian in place: exe+0x7490D0(mota) (checks the magic, swaps the header, exe+0x73F2B0 on each animation,
// sets +0x11). The eight rows and everything they reach (cancels, requirements, cancel extradata, hit conditions, reactions, pushbacks, properties) are
// copied with their row numbers made pointers; move numbers into the other character's moveset are mapped: its Rage Art rows -> the base's, any other
// by the move's name in the base's moveset (fatal00, the guard / knockdown reactions ..). Properties that point into the other character's own banks
// are left out in step 1 (face 0x84C2, voice 0x84C4 / 0x84C5 / 0x84CB, subtitles 0x829F) and the camera ones get the base's values. Offline only, the
// same rules as the own idle (not online, not a shared moveset); put back when no longer allowed; patched again when a rematch rewrites the rows.
namespace rage
{
enum T { kReact, kReq, kHit, kProj, kPush, kPushX, kCancel, kGCancel, kCancelX, kProp, kSProp, kEProp, kMove, kClip, kNT = 19 };
constexpr size_t kSize[kNT] = { 0x70, 8, 0x18, 0xA8, 0x10, 2, 0x28, 0x28, 4, 12, 0x10, 0x10, 0xB0, 4, 0x10, 8, 4, 12, 0x10 };
constexpr uint64_t kNone = ~0ull;
constexpr uint32_t kFileBase = 0x2E8;
struct Src
{
	bool tried = false, ok = false, built = false;
	std::vector<uint8_t> f;
	uint64_t off[kNT] = {}, cnt[kNT] = {};
	uint8_t *mota0 = nullptr, *mota4 = nullptr, *mota1 = nullptr; // body animations, cameras, hands (converted)
	int hand_row = -1, hand_end = 0x7FFFFFFF; // the row that sets his hand poses (0x8429 / 0x842A) and the frame its hands go back (0x842C)
	uint8_t *work[kNT] = {};               // our copies of the tables (relocated where reached)
	uint8_t rows[8][0xB0] = {};            // the eight rows, ready but for the base's own fields
	std::vector<std::pair<uint8_t *, uint32_t>> cams; // his camera properties (0x8439 / 0x843A) in our copy and their own values
	int cam_mode = -1;                     // what they hold now: 1 = his own (his camera list is in), 0 = the base's
	int cam_row = -1, cam_frame = 0;       // the row and frame his start-up camera starts (0x8439 / 0x843A)
	struct Throw { int row; uint32_t id, value; };
	std::vector<Throw> throws;             // his throw-camera properties (0x843D: the finish's camera pick, see camera())
	std::string fail;
};
Src g_src[kN];
struct Side
{
	uintptr_t ms = 0, rows[8] = {};
	uint8_t orig[8][0xB0] = {};
	bool patched = false;
	int k = -1;
	uintptr_t cam_orig = 0;               // the fighter's own camera list at +0x14A0 before ours
	int cam = -1;                         // 1 = his camera list is in, 0 = refused (the base's was not empty), -1 = not tried
	struct TCam { uintptr_t at = 0; size_t len = 0; uint8_t orig[12 * 8] = {}, ours[12 * 8] = {}; };
	TCam tcam[2];                         // the base's throw-camera lists his finish uses (live), their bytes and ours
	int ntcam = 0;
	bool tcam_on = false;
	uintptr_t hand_list[2] = {};          // the hand players' own lists before his (his finish only)
	bool hand_on = false, said_hands = false;
};
Side g_side[2];
const uint8_t *frow(const Src &S, int t, uint64_t i) { return S.f.data() + kFileBase + S.off[t] + i * kSize[t]; }
const char *fname(const Src &S, uint64_t o) { return reinterpret_cast<const char *>(S.f.data() + kFileBase + o); }
uint8_t *mota_entry(uint8_t *m, uint32_t i) // after the game's conversion (little-endian)
{
	const uint32_t n = *reinterpret_cast<uint32_t *>(m + 0xC);
	return i < n ? m + *reinterpret_cast<uint32_t *>(m + 0x14 + 4 * i) : nullptr;
}
bool convert(uint8_t *m)
{
	__try
	{
		return reinterpret_cast<bool(__fastcall *)(uint8_t *)>(t7::exe_base() + 0x7490D0)(m) && m[0x11];
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return false;
	}
}
// read the file and convert its animation / camera blocks (once). v2.0c: the moveset file comes through the game's own file
// manager (gamefile.hpp: inside tkdata.bin on a normal install - up to v2.0c the loose file was opened, which only an
// unpacked install has). Game thread: never waits - returns -1 while the game is still reading it (try again next frame),
// else 1 ready / 0 not usable.
int load(int k)
{
	Src &S = g_src[k];
	if (S.tried)
		return S.ok;
	const OwnRage *r = kSkins[k].rage;
	std::string rel = "Binary/mothead/bin/";
	for (const wchar_t *c = r->code; *c; ++c)
		rel += char(*c);
	rel += "mot.bin";
	if (const int st = gfile::status(rel); st == gfile::kNone || st == gfile::kLoading)
		return -1;
	S.tried = true;
	if (!gfile::take(rel, S.f))
		S.f.clear();
	auto bad = [&](const char *why) { S.fail = why; logf("skins: %s's own Rage Art: %s not usable (%s) - the base's Rage Art stays", kSkins[k].name, rel.c_str(), why); return 0; };
	if (S.f.size() < 0x1000)
		return bad("missing or too small");
	size_t end = 0;
	for (int t = 0; t < kNT; ++t)
	{
		memcpy(&S.off[t], S.f.data() + 0x150 + 16 * t, 8), memcpy(&S.cnt[t], S.f.data() + 0x158 + 16 * t, 8);
		if (S.cnt[t] > 0x100000 || kFileBase + S.off[t] + S.cnt[t] * kSize[t] > S.f.size())
			return bad("table out of range");
		end = std::max<size_t>(end, kFileBase + S.off[t] + S.cnt[t] * kSize[t]);
	}
	for (int i = 0; i < 8; ++i)
		if (uint64_t(r->from[i]) >= S.cnt[kMove])
			return bad("too few moves");
	// the MOTA blocks after the tables, in order
	size_t at[7] = {};
	int nb = 0;
	for (size_t o = end; o + 4 <= S.f.size() && nb < 7; ++o)
		if (!memcmp(S.f.data() + o, "MOTA", 4))
			at[nb++] = o, o += 0x13;
	if (nb < 6)
		return bad("no animation blocks");
	at[6] = S.f.size();
	auto block = [&](int b) -> uint8_t * {
		const size_t n = (b + 1 < nb ? at[b + 1] : S.f.size()) - at[b];
		auto *m = static_cast<uint8_t *>(VirtualAlloc(nullptr, n, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)); // kept: the moveset points at it
		if (!m)
			return nullptr;
		memcpy(m, S.f.data() + at[b], n);
		return convert(m) ? m : nullptr;
	};
	S.mota0 = block(0), S.mota4 = block(4), S.mota1 = block(1);
	if (!S.mota0)
		return bad("its animations could not be converted");
	for (int t : { kReact, kReq, kHit, kPush, kPushX, kCancel, kCancelX, kProp, kSProp, kEProp, kClip })
	{
		const size_t n = std::max<size_t>(S.cnt[t] * kSize[t], 16);
		S.work[t] = static_cast<uint8_t *>(VirtualAlloc(nullptr, n, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
		if (!S.work[t])
			return bad("out of memory");
		if (S.cnt[t])
			memcpy(S.work[t], frow(S, t, 0), S.cnt[t] * kSize[t]);
	}
	logf("skins: %s's own Rage Art loaded from %lsmot.bin: %llu moves, animations %u, cameras %u", kSkins[k].name, r->code,
		(unsigned long long)S.cnt[kMove], *reinterpret_cast<uint32_t *>(S.mota0 + 0xC), S.mota4 ? *reinterpret_cast<uint32_t *>(S.mota4 + 0xC) : 0);
	return S.ok = true;
}
template <class V> void put(uint8_t *row, size_t o, V v) { memcpy(row + o, &v, sizeof v); }
template <class V> V get(const uint8_t *row, size_t o) { V v; memcpy(&v, row + o, sizeof v); return v; }
// A cancel's option word (+0x26), which the game works out when it loads a moveset (exe+0x713DE0, the cancel loop at 0x715250) - the file holds 0, and
// a cancel left at 0 never fires (author's test 2026-12-20: his start-up played to its end, never went on to the next part). The same steps, with the
// game's own requirement-list tests (each walks the cancel's list at +8 to 881): 1 = no command, 2 = 0x6FD3B0, 4 = 0x6FD3E0, 8 = 0x6FD7E0(0x84CE),
// 0x10 = not 0x6FD6A0 (for a command, or a list with 0x83 / 0x84 / 0x85), 0x40 / 0x80 from the extradata value, 0x100 for most aliases. Checked offline:
// the rule gives all 10267 of Josie's cancels the values her loaded moveset holds.
uint16_t cancel_option(uint8_t *c)
{
	using Test = bool(__fastcall *)(uint8_t *);
	using Has = bool(__fastcall *)(uint8_t *, uint32_t);
	const uintptr_t x = t7::exe_base();
	uint16_t o = 0;
	__try
	{
		const bool empty = get<uint32_t>(c, 0) == 0 && get<uint32_t>(c, 4) == 0;
		const Has has = reinterpret_cast<Has>(x + 0x6FD7E0);
		if (empty)
			o = 1;
		if (reinterpret_cast<Test>(x + 0x6FD3B0)(c))
			o |= 2;
		if (reinterpret_cast<Test>(x + 0x6FD3E0)(c))
			o |= 4;
		if (has(c, 0x84CE))
			o |= 8;
		if ((!empty || has(c, 0x83) || has(c, 0x84) || has(c, 0x85)) && !reinterpret_cast<Test>(x + 0x6FD6A0)(c))
			o |= 0x10;
		const uint32_t e = *reinterpret_cast<uint32_t *>(get<uint64_t>(c, 0x10));
		if ((e & 0x3C00) != 0x2800)
			o |= 0x40;
		if ((e & 0x3F) == 0x16)
			o |= 0x80;
		const uint16_t m = get<uint16_t>(c, 0x24);
		if ((m & 0x8000) && (m == 0x8024 || m <= 0x801D || m >= 0x8028))
			o |= 0x100;
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return 0;
	}
	return o;
}
// relocate everything the eight rows reach (once; the move numbers are mapped against the base's live moveset `ms`)
bool build(int k, uintptr_t ms)
{
	Src &S = g_src[k];
	if (S.built)
		return true;
	const OwnRage *r = kSkins[k].rage;
	uintptr_t moves = 0;
	uint64_t n = 0;
	int top = 0;
	for (int i = 0; i < 8; ++i)
		top = std::max(top, r->to[i]);
	if (!t7::rd(ms + 0x210, moves) || !t7::rd(ms + 0x218, n) || !moves || n <= uint64_t(top)) // (build 1 wanted 2200 rows: Josie has 2195 - nothing was built)
		return logf("skins: %s's own Rage Art: the base's moveset has %llu moves - not built", kSkins[k].name, (unsigned long long)n), false;
	std::unordered_map<std::string, int> base_names;
	for (uint64_t i = 0; i < n; ++i)
	{
		uintptr_t np = 0;
		char nm[64] = {};
		if (t7::rd(moves + i * 0xB0, np) && np && t7::safe_copy(nm, np, sizeof nm - 1))
			base_names.emplace(nm, int(i));
	}
	int unmapped = 0;
	auto mv = [&](uint16_t m) -> uint16_t {
		if (m >= 0x8000)
			return m; // an alias: the base's own
		for (int i = 0; i < 8; ++i)
			if (m == r->from[i])
				return uint16_t(r->to[i]);
		if (m < S.cnt[kMove])
			if (auto it = base_names.find(fname(S, get<uint64_t>(frow(S, kMove, m), 0))); it != base_names.end())
				return uint16_t(it->second);
		++unmapped;
		logf("skins: %s's own Rage Art: move %u (%s) has no match in the base's moveset - the base's stance instead", kSkins[k].name, m,
			m < S.cnt[kMove] ? fname(S, get<uint64_t>(frow(S, kMove, m), 0)) : "?");
		return 0x8001;
	};
	auto ptr = [&](int t, uint64_t i) -> uint64_t { return i == kNone || i >= S.cnt[t] ? 0 : uint64_t(uintptr_t(S.work[t] + i * kSize[t])); };
	std::vector<bool> done[kNT];
	for (int t = 0; t < kNT; ++t)
		done[t].assign(size_t(S.cnt[t]), false);
	auto reqs = [&](uint64_t i) {
		for (; i < S.cnt[kReq] && !done[kReq][i]; ++i)
		{
			done[kReq][i] = true;
			if (get<uint32_t>(S.work[kReq] + i * 8, 0) == 881)
				break;
		}
	};
	int counts[kNT] = {};
	for (int ri = 0; ri < 8; ++ri)
	{
		const uint8_t *src = frow(S, kMove, r->from[ri]);
		uint8_t *row = S.rows[ri];
		memcpy(row, src, 0xB0);
		// cancels
		for (uint64_t c = get<uint64_t>(src, 0x20); c < S.cnt[kCancel] && !done[kCancel][c]; ++c)
		{
			done[kCancel][c] = true, ++counts[kCancel];
			uint8_t *cr = S.work[kCancel] + c * 0x28;
			const uint64_t rq = get<uint64_t>(cr, 8), ex = get<uint64_t>(cr, 0x10);
			reqs(rq);
			put<uint64_t>(cr, 8, ptr(kReq, rq)), put<uint64_t>(cr, 0x10, ptr(kCancelX, ex)), put<uint16_t>(cr, 0x24, mv(get<uint16_t>(cr, 0x24)));
			put<uint16_t>(cr, 0x26, cancel_option(cr));
			if (get<uint32_t>(cr, 0) == 0x8000 && get<uint32_t>(cr, 4) == 0)
				break;
		}
		// hit conditions -> reactions -> pushbacks
		for (uint64_t h = get<uint64_t>(src, 0x60); h < S.cnt[kHit] && !done[kHit][h]; ++h)
		{
			done[kHit][h] = true, ++counts[kHit];
			uint8_t *hr = S.work[kHit] + h * 0x18;
			const uint64_t rq = get<uint64_t>(hr, 0), re = get<uint64_t>(hr, 0x10);
			const bool last = rq < S.cnt[kReq] && get<uint32_t>(frow(S, kReq, rq), 0) == 881;
			reqs(rq);
			put<uint64_t>(hr, 0, ptr(kReq, rq)), put<uint64_t>(hr, 0x10, ptr(kReact, re));
			if (re < S.cnt[kReact] && !done[kReact][re])
			{
				done[kReact][re] = true, ++counts[kReact];
				uint8_t *rr = S.work[kReact] + re * 0x70;
				for (int pb = 0; pb < 7; ++pb)
				{
					const uint64_t p = get<uint64_t>(rr, pb * 8);
					put<uint64_t>(rr, pb * 8, ptr(kPush, p));
					if (p < S.cnt[kPush] && !done[kPush][p])
					{
						done[kPush][p] = true, ++counts[kPush];
						uint8_t *pr = S.work[kPush] + p * 0x10;
						put<uint64_t>(pr, 8, ptr(kPushX, get<uint64_t>(pr, 8)));
					}
				}
				for (int m = 0; m < 16; ++m)
					put<uint16_t>(rr, 0x4C + m * 2, mv(get<uint16_t>(rr, 0x4C + m * 2)));
			}
			if (last)
				break;
		}
		// properties: copied as a list of our own, the ones of the other character's banks left out, the cameras the base's
		const uint64_t pl = get<uint64_t>(src, 0x80);
		if (pl < S.cnt[kProp] && !done[kProp][pl])
		{
			uint8_t *out = S.work[kProp] + pl * 12;
			uint64_t w = 0;
			std::vector<uint32_t> spoken; // frames with a subtitle (0x829F): his voice cues there are his spoken lines - silent for the skin (author 2026-12-20)
			for (uint64_t i = pl; i < S.cnt[kProp] && get<uint32_t>(frow(S, kProp, i), 4) != 0; ++i)
				if (get<uint32_t>(frow(S, kProp, i), 4) == 0x829F)
					spoken.push_back(get<uint32_t>(frow(S, kProp, i), 0));
			for (uint64_t i = pl; i < S.cnt[kProp]; ++i)
			{
				done[kProp][i] = true;
				uint8_t e[12];
				memcpy(e, frow(S, kProp, i), 12);
				const uint32_t id = get<uint32_t>(e, 4);
				if (id == 0)
				{
					memcpy(out + w * 12, e, 12);
					break;
				}
				// step 3 (author 2026-12-20: "Bruce should stay silent during the spoken lines. During grunts, Bruce should use his own grunts"): left out =
				// his face (0x84C2, his face list's numbers), 0x84CB, the subtitles (0x829F) and his voice (group 2) at a subtitle's frame; kept = his grunts
				// (group 2 numbers 0 / 5 / 6 = Josie's atk slots, which the skin's voice map fills with Bruce's), the victim's voice (groups 3 / 9) and the
				// sound effects (shared banks 1 / 6 / 7 / 0xF; 0x7000034 / 35 and 0xF000207 / 209 / 20A are his alone - kept to hear whether they play)
				if (id == 0x84C2 || id == 0x84CB || id == 0x829F)
					continue;
				if ((id == 0x84C4 || id == 0x84C5) && (get<uint32_t>(e, 8) >> 24) == 2 &&
					std::find(spoken.begin(), spoken.end(), get<uint32_t>(e, 0)) != spoken.end())
					continue;
				if (id == 0x8429 || id == 0x842A)
					S.hand_row = ri;
				if (id == 0x842C && get<uint32_t>(e, 0) < 0x8000)
					S.hand_end = std::min<int>(S.hand_end, int(get<uint32_t>(e, 0)));
				memcpy(out + w * 12, e, 12);
				if (id == 0x8439 || id == 0x843A)
				{
					S.cams.push_back({ out + w * 12, get<uint32_t>(e, 8) });
					if (S.cam_row < 0)
						S.cam_row = ri, S.cam_frame = int(get<uint32_t>(e, 0) & 0x7FFF);
				}
				if (id == 0x843D)
					S.throws.push_back({ ri, id, get<uint32_t>(e, 8) });
				++w, ++counts[kProp];
			}
		}
		for (int sp : { 0x88, 0x90 }) // start / end properties: requirement lists
		{
			const int t = sp == 0x88 ? kSProp : kEProp;
			for (uint64_t i = get<uint64_t>(src, sp); i < S.cnt[t] && !done[t][i]; ++i)
			{
				done[t][i] = true, ++counts[t];
				uint8_t *e = S.work[t] + i * 0x10;
				const uint64_t rq = get<uint64_t>(e, 0);
				reqs(rq), put<uint64_t>(e, 0, ptr(kReq, rq));
				if (get<uint32_t>(e, 8) == 0)
					break;
			}
		}
		// the row: pointers ours, the animation from the converted block, its length from the animation
		uint8_t *an = mota_entry(S.mota0, uint32_t(get<uint64_t>(src, 0x10)));
		if (!an || (an[0] != 0x64 && an[0] != 0xC8))
			return logf("skins: %s's own Rage Art: row %d has no animation in the file", kSkins[k].name, r->from[ri]), false;
		const uint32_t frames = an[0] == 0xC8 ? get<uint32_t>(an, 4) : get<uint16_t>(an, 4 + 2 * get<uint16_t>(an, 2));
		put<uint64_t>(row, 0x10, uint64_t(uintptr_t(an)));
		put<uint64_t>(row, 0x20, ptr(kCancel, get<uint64_t>(src, 0x20)));
		put<uint64_t>(row, 0x60, ptr(kHit, get<uint64_t>(src, 0x60)));
		put<int32_t>(row, 0x68, int32_t(frames));
		put<uint64_t>(row, 0x78, 0);                                    // voice clips: step 3
		put<uint64_t>(row, 0x80, ptr(kProp, pl));
		put<uint64_t>(row, 0x88, ptr(kSProp, get<uint64_t>(src, 0x88)));
		put<uint64_t>(row, 0x90, ptr(kEProp, get<uint64_t>(src, 0x90)));
	}
	logf("skins: %s's own Rage Art built: %d cancels, %d hit conditions, %d reactions, %d pushbacks, %d properties kept, %d unmatched move(s)", kSkins[k].name,
		counts[kCancel], counts[kHit], counts[kReact], counts[kPush], counts[kProp], unmapped);
	return S.built = true;
}
// His cameras (step 2, 2026-12-20): 0x8439 (P1 side, fighter +0x14D4 == 0) / 0x843A (P2) start a camera animation through exe+0x75DCC0(fighter +0x14A0,
// value): a value without 0x4000 = an entry of the list at +0x14A0 (the moveset's own cameras - his file's block 4, 13), with 0x4000 = of the list at +0x14A8
// (Josie's Rage Art: 0x4060 / 0x4061). An entry past the end is clamped to entry 0 (0x755710). His list goes in only where the fighter's own is empty
// (Josie's file has none); otherwise his camera properties get the base's values. Put back when his Rage Art comes out.
uint32_t mota_count(uintptr_t m)
{
	char mg[4] = {};
	uint32_t n = 0;
	uint8_t sw = 0;
	if (!m || !t7::safe_copy(mg, m, 4) || memcmp(mg, "MOTA", 4) || !t7::rd(m + 0x11, sw) || !t7::rd(m + 0xC, n))
		return 0;
	return sw ? n : _byteswap_ulong(n);
}
// His finish camera (step 2b, 2026-12-20; author: the start-up had his camera, the finish still Josie's): property 0x843D (value v) picks the finish's
// camera from the moveset's throw-camera table (+0x270, rows of 0x10: side, list) - a list (+0x260 table, rows of 12: weight u32, kind u16, P1 camera u16,
// P2 camera u16) the game picks from at random (exe+0x722330, sets fighter +0x36C). Fahkumram's entry 0x19 = kind 0x15, cameras 2 / 3 (his own list);
// Josie's entry 0x19 = 0x4062 / 0x4063 (the shared bank), used by nothing but her Rage Art's finish (checked in mutmot.bin). So while his camera list is
// in, the base's list at the value its own Rage Art uses holds his entries, and it is put back after. Only if his list fits in the base's.
void throws_prepare(uintptr_t ms, Side &s, Src &S)
{
	s.ntcam = 0, s.tcam_on = false;
	uintptr_t tt = 0, tx = 0;
	uint64_t tn = 0, xn = 0;
	if (!t7::rd(ms + 0x270, tt) || !t7::rd(ms + 0x278, tn) || !t7::rd(ms + 0x260, tx) || !t7::rd(ms + 0x268, xn) || !tt || !tx)
		return;
	for (const auto &th : S.throws)
	{
		if (s.ntcam >= 2 || th.row < 0 || th.row >= 8)
			break;
		// the value the base's own Rage Art row uses for the same property
		uintptr_t pl = 0;
		uint32_t vb = ~0u;
		memcpy(&pl, s.orig[th.row] + 0x80, 8);
		for (int i = 0; pl && i < 200; ++i)
		{
			uint32_t e[3] = {};
			if (!t7::safe_copy(e, pl + i * 12, 12) || e[1] == 0)
				break;
			if (e[1] == th.id)
			{
				vb = e[2];
				break;
			}
		}
		// his list
		if (th.value >= S.cnt[18] || vb >= tn)
		{
			logf("skins: %s's own Rage Art: his finish camera has no place in the base's (%u, %u) - the base's", kSkins[s.k].name, th.value, vb);
			continue;
		}
		const uint64_t hx = get<uint64_t>(frow(S, 18, th.value), 8);
		size_t hl = 0;
		while (hx + hl < S.cnt[17] && hl < 8 && get<uint16_t>(frow(S, 17, hx + hl), 4) != 0)
			++hl;
		uintptr_t lx = 0;
		size_t ll = 0;
		t7::rd(tt + uintptr_t(vb) * 0x10 + 8, lx);
		for (uint16_t kind = 1; lx && ll < 8 && t7::rd(lx + ll * 12 + 4, kind) && kind != 0;)
			++ll;
		MEMORY_BASIC_INFORMATION mb{};
		if (!hl || !lx || ll < hl || ll >= 8 || VirtualQuery(reinterpret_cast<void *>(lx), &mb, sizeof mb) != sizeof mb || mb.State != MEM_COMMIT ||
			!(mb.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) || lx + (ll + 1) * 12 > uintptr_t(mb.BaseAddress) + mb.RegionSize)
		{
			logf("skins: %s's own Rage Art: his finish camera list (%zu) does not fit the base's (%zu) - the base's", kSkins[s.k].name, hl, ll);
			continue;
		}
		Side::TCam &c = s.tcam[s.ntcam++];
		c.at = lx, c.len = (ll + 1) * 12;
		t7::safe_copy(c.orig, lx, c.len);
		memcpy(c.ours, c.orig, c.len);
		for (size_t i = 0; i < hl; ++i)
			memcpy(c.ours + i * 12, frow(S, 17, hx + i), 12);
		memset(c.ours + hl * 12, 0, 12); // his list ends where his ends
		logf("skins: %s's own Rage Art: his finish camera (%u: %zu pick(s), kind %#x, cameras %#x / %#x) ready for the base's %u", kSkins[s.k].name, th.value, hl,
			get<uint16_t>(c.ours, 4), get<uint16_t>(c.ours, 6), get<uint16_t>(c.ours, 8), vb);
	}
}
void throws_set(Side &s, bool on)
{
	if (on == s.tcam_on)
		return;
	for (int i = 0; i < s.ntcam; ++i)
		memcpy(reinterpret_cast<void *>(s.tcam[i].at), on ? s.tcam[i].ours : s.tcam[i].orig, s.tcam[i].len);
	s.tcam_on = on;
}
// His hands (step 3, author 2026-12-20: "His own"): 0x8429 / 0x842A (value: pose hi byte, blend lo byte) = exe+0x740A70 -> the hand player at fighter
// +0x1460 / +0x1480 plays entry 0 of its own list (a sheet of poses) at frame = the pose; 0x842C puts both back on the character's default poses (a
// table by character). The list = the moveset's MOTA block 1 (19 bones), so his poses need his list: it goes on both players while his row with those
// properties plays, up to the frame of its 0x842C, then the base's again (as the own idle does for its fingers). Runs before the own idle each frame.
void hands_set(uintptr_t p, Side &s, bool on)
{
	if (on == s.hand_on || s.k < 0)
		return;
	const Src &S = g_src[s.k];
	for (int h = 0; h < 2; ++h)
	{
		auto *hp = reinterpret_cast<uintptr_t *>(p + warmup::kHandPlayers + h * warmup::kHandPlayerSize);
		if (on)
			s.hand_list[h] = *hp, *hp = uintptr_t(S.mota1);
		else if (*hp == uintptr_t(S.mota1))
			*hp = s.hand_list[h];
	}
	s.hand_on = on;
	if (on && !s.said_hands)
		s.said_hands = true, logf("skins: %s's own Rage Art: his hand poses (%u in his list) in his finish, up to frame %d", kSkins[s.k].name,
			mota_count(uintptr_t(S.mota1)), S.hand_end);
}
void hands(uintptr_t p, Side &s)
{
	const Src &S = g_src[s.k];
	uintptr_t cur = 0;
	int32_t tm = 0;
	t7::rd(p + warmup::kCurMove, cur), t7::rd(p + warmup::kMoveTimer, tm);
	hands_set(p, s, S.mota1 && S.hand_row >= 0 && cur && cur == s.rows[S.hand_row] && tm < S.hand_end);
}
// The start-up camera's height (author 2026-12-20: Fahkumram's start-up shot is "around 1 head's length too elevated above Bruce's head"; the finish's
// shots are fine): from his camera row's camera frame until the finish (the rows after it but _n / _y), while his camera list is in, every view the
// setter writes moves by OwnRage::start_lift_mm (intro_lift does the moving: eye and look-at together, the smoothed battle camera left alone).
uint64_t g_lift_held[2] = {}; // the start-up rows have ended: the move goes on until the view is back (or 5 s)
void view_settled() { g_lift_held[0] = g_lift_held[1] = 0; }
int view_lift(bool &active)
{
	active = false;
	for (int i = 0; i < 2; ++i)
	{
		const Side &s = g_side[i];
		if (!s.patched || s.k < 0 || s.cam != 1 || !kSkins[s.k].rage || !kSkins[s.k].rage->start_lift_mm)
		{
			g_lift_held[i] = 0;
			continue;
		}
		const Src &S = g_src[s.k];
		if (S.cam_row < 0 || S.cam_row > 5)
			continue;
		const uintptr_t p = t7::exe_base() + (i ? t7::kLiveP2 : t7::kLiveP1);
		uintptr_t cur = 0;
		int32_t tm = 0;
		if (!t7::rd(p + warmup::kCurMove, cur) || !cur || !t7::rd(p + warmup::kMoveTimer, tm))
			continue;
		for (int r = S.cam_row; r <= 5; ++r)
			if (cur == s.rows[r] && (r > S.cam_row || tm >= S.cam_frame))
			{
				g_lift_held[i] = GetTickCount64(), active = true;
				return kSkins[s.k].rage->start_lift_mm;
			}
		if (cur == s.rows[6] || cur == s.rows[7]) // the finish: its own shots (a cut)
			g_lift_held[i] = 0;
		if (g_lift_held[i] && GetTickCount64() - g_lift_held[i] < 5000)
			return kSkins[s.k].rage->start_lift_mm;
		g_lift_held[i] = 0;
	}
	return 0;
}
void camera(uintptr_t p, Side &s, Src &S, const OwnRage *r)
{
	uintptr_t cur = 0;
	t7::rd(p + 0x14A0, cur);
	if (S.mota4 && s.cam != 0 && cur != uintptr_t(S.mota4))
	{
		if (const uint32_t n = mota_count(cur); n)
		{
			logf("skins: %s's own Rage Art: the fighter's own camera list is not empty (%u) - the base's cameras", kSkins[s.k].name, n);
			s.cam = 0;
		}
		else
		{
			if (s.cam == 1)
				logf("skins: %s's own Rage Art: the game set the fighter's camera list again - his put back in", kSkins[s.k].name);
			s.cam_orig = cur, s.cam = 1;
			*reinterpret_cast<uintptr_t *>(p + 0x14A0) = uintptr_t(S.mota4);
			logf("skins: %s's own Rage Art: his camera list (%u) is in (the fighter's was %s)", kSkins[s.k].name, mota_count(uintptr_t(S.mota4)), cur ? "empty" : "none");
		}
	}
	const int want = S.mota4 && s.cam == 1 ? 1 : 0;
	if (want != S.cam_mode)
	{
		for (auto &c : S.cams)
			put<uint32_t>(c.first, 8, want ? c.second : r->cam[get<uint32_t>(c.first, 4) - 0x8439]);
		S.cam_mode = want;
	}
	throws_set(s, want == 1);
}
void unpatch(uintptr_t p, Side &s, const char *why)
{
	if (!s.patched)
		return;
	if (uintptr_t cur = 0; s.cam == 1 && t7::rd(p + 0x14A0, cur) && cur == uintptr_t(g_src[s.k].mota4))
		*reinterpret_cast<uintptr_t *>(p + 0x14A0) = s.cam_orig;
	s.cam = -1;
	uintptr_t ms = 0;
	if (t7::rd(p + 0x1520, ms) && ms == s.ms)
		throws_set(s, false), hands_set(p, s, false);
	s.hand_on = false;
	s.ntcam = 0, s.tcam_on = false;
	if (ms == s.ms)
		for (int i = 0; i < 8; ++i)
			if (s.rows[i])
				memcpy(reinterpret_cast<void *>(s.rows[i]), s.orig[i], 0xB0);
	s.patched = false;
	logf("skins: %s's own Rage Art taken out (%s)", s.k >= 0 ? kSkins[s.k].name : "?", why);
}
// game thread, once per fighter per frame (skins::idle_tick)
void tick(uintptr_t p, int idx)
{
	Side &s = g_side[idx];
	uintptr_t ms = 0;
	t7::rd(p + 0x1520, ms);
	if (ms != s.ms)
	{ // a new moveset: never leave his camera list on the fighter
		if (uintptr_t cur = 0; s.cam == 1 && s.k >= 0 && t7::rd(p + 0x14A0, cur) && cur == uintptr_t(g_src[s.k].mota4))
			*reinterpret_cast<uintptr_t *>(p + 0x14A0) = s.cam_orig, logf("skins: his camera list taken off the fighter (a new moveset)");
		s = Side{}, s.ms = ms;
	}
	if (!ms)
		return;
	const uintptr_t other = t7::exe_base() + (idx ? t7::kLiveP1 : t7::kLiveP2);
	uintptr_t other_ms = 0;
	t7::rd(other + 0x1520, other_ms);
	const int k = worn_by(p);
	const bool may = k >= 0 && kSkins[k].rage && t7::read_global(t7::kGameMode) == t7::kModePractice && !csf::online_now() && other_ms != ms;
	if (s.patched && (!may || s.k != k))
		unpatch(p, s, "not allowed here");
	if (!may || s.k == -2)
		return;
	if (s.patched)
	{ // a rematch rewrites the rows in place
		uintptr_t a = 0;
		if (t7::rd(s.rows[0] + 0x10, a) && a == get<uint64_t>(g_src[k].rows[0], 0x10))
			return camera(p, s, g_src[k], kSkins[k].rage), hands(p, s);
		logf("skins: %s's own Rage Art: the game put the base's rows back (a rematch?) - again", kSkins[k].name);
		s.patched = false;
	}
	const int lr = load(k);
	if (lr < 0)
		return; // the game is still reading the moveset file (v2.0c): next frame
	if (!lr || !build(k, ms))
	{
		s.k = -2;
		return;
	}
	const OwnRage *r = kSkins[k].rage;
	uintptr_t moves = 0;
	uint64_t n = 0;
	t7::rd(ms + 0x210, moves), t7::rd(ms + 0x218, n);
	for (int i = 0; i < 8; ++i)
	{
		const uintptr_t row = moves + uintptr_t(r->to[i]) * 0xB0;
		uintptr_t np = 0;
		char nm[32] = {};
		MEMORY_BASIC_INFORMATION mb{};
		if (uint64_t(r->to[i]) >= n || !t7::rd(row, np) || !t7::safe_copy(nm, np, sizeof nm - 1) || strncmp(nm, "Ba_RageArts", 11) != 0 ||
			VirtualQuery(reinterpret_cast<void *>(row), &mb, sizeof mb) != sizeof mb || mb.State != MEM_COMMIT ||
			!(mb.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) || row + 0xB0 > uintptr_t(mb.BaseAddress) + mb.RegionSize)
		{
			logf("skins: %s's own Rage Art: the base's row %d is not its Rage Art (%s) - the base's stays", kSkins[k].name, r->to[i], nm);
			s.k = -2;
			return;
		}
		s.rows[i] = row;
	}
	for (int i = 0; i < 8; ++i)
	{
		memcpy(s.orig[i], reinterpret_cast<void *>(s.rows[i]), 0xB0);
		uint8_t row[0xB0];
		memcpy(row, g_src[k].rows[i], 0xB0);
		memcpy(row, s.orig[i], 0x10);                // the base's name and animation name (anything keyed by name stays the base's)
		memcpy(row + 0x28, s.orig[i] + 0x28, 8), memcpy(row + 0x38, s.orig[i] + 0x38, 8), memcpy(row + 0x48, s.orig[i] + 0x48, 8);
		memcpy(row + 0x78, s.orig[i] + 0x78, 8); // voice clips: the base's (her "Rage Art" shout list = his, entry for entry)
		memcpy(reinterpret_cast<void *>(s.rows[i]), row, 0xB0);
	}
	s.patched = true, s.k = k;
	throws_prepare(ms, s, g_src[k]);
	camera(p, s, g_src[k], r);
	logf("skins: P%d %s - Fahkumram's Rage Art is in the moveset (rows %d-%d, offline)", idx + 1, kSkins[k].name, r->to[0], r->to[7]);
}
} // namespace rage
// ---------------------------------------------------------------- own move animation (2026-12-20, Bruce: Paul's ki charge; table: OwnAnim)
// A row of the base's moveset gets the animation (+0x10) and length (+0x68) of another row of the SAME moveset (the animation is the game's own, already
// where the moveset wants it) and, when the table gives spark frames, a property list (+0x80, 12 bytes an entry, ends at id 0) that is the base's
// with its 0x802e entries replaced. Offline only, the same rules as the own Rage Art; put back when no longer allowed; again after a rematch.
namespace ownanim
{
struct Side
{
	uintptr_t ms = 0, row = 0;
	uint8_t orig[0xB0] = {};
	bool patched = false;
	int k = -1; // -2 = refused for this moveset
};
Side g_side[2];
uint8_t g_props[2][64 * 12] = {}; // our property lists (never freed: an old moveset may still point at one)
bool row_named(uintptr_t moves, uint64_t n, int i, const char *want, uintptr_t &row)
{
	row = moves + uintptr_t(i) * 0xB0;
	uintptr_t np = 0;
	char nm[40] = {};
	return i >= 0 && uint64_t(i) < n && t7::rd(row, np) && np && t7::safe_copy(nm, np, sizeof nm - 1) && strcmp(nm, want) == 0;
}
void unpatch(uintptr_t p, Side &s, const char *why)
{
	if (!s.patched)
		return;
	uintptr_t ms = 0;
	if (t7::rd(p + 0x1520, ms) && ms == s.ms)
		memcpy(reinterpret_cast<void *>(s.row), s.orig, 0xB0);
	s.patched = false;
	logf("skins: %s's own %s animation taken out (%s)", s.k >= 0 ? kSkins[s.k].name : "?", s.k >= 0 ? kSkins[s.k].own_anim->name : "?", why);
}
void tick(uintptr_t p, int idx)
{
	Side &s = g_side[idx];
	uintptr_t ms = 0;
	t7::rd(p + 0x1520, ms);
	if (ms != s.ms)
		s = Side{}, s.ms = ms;
	if (!ms)
		return;
	const uintptr_t other = t7::exe_base() + (idx ? t7::kLiveP1 : t7::kLiveP2);
	uintptr_t other_ms = 0;
	t7::rd(other + 0x1520, other_ms);
	const int k = worn_by(p);
	const bool may = k >= 0 && kSkins[k].own_anim && t7::read_global(t7::kGameMode) == t7::kModePractice && !csf::online_now() && other_ms != ms;
	if (s.patched && (!may || s.k != k))
		unpatch(p, s, "not allowed here");
	if (!may || s.k == -2)
		return;
	const OwnAnim *a = kSkins[k].own_anim;
	uint8_t *mine = g_props[idx];
	if (s.patched)
	{ // a rematch rewrites the rows in place
		uintptr_t cur = 0;
		if (t7::rd(s.row + 0x80, cur) && cur == uintptr_t(mine))
			return;
		logf("skins: %s's own %s animation: the game put the base's row back (a rematch?) - again", kSkins[k].name, a->name);
		s.patched = false;
	}
	uintptr_t moves = 0, row = 0, src = 0, anim = 0, props = 0;
	uint64_t n = 0;
	int32_t len = 0;
	t7::rd(ms + 0x210, moves), t7::rd(ms + 0x218, n);
	MEMORY_BASIC_INFORMATION mb{};
	if (!moves || !row_named(moves, n, a->row, a->name, row) || !row_named(moves, n, a->anim_of, a->anim_name, src) || !t7::rd(src + 0x10, anim) || !anim ||
		!t7::rd(src + 0x68, len) || !t7::rd(row + 0x80, props) || !props || VirtualQuery(reinterpret_cast<void *>(row), &mb, sizeof mb) != sizeof mb ||
		mb.State != MEM_COMMIT || !(mb.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) || (mb.Protect & PAGE_GUARD) || row + 0xB0 > uintptr_t(mb.BaseAddress) + mb.RegionSize)
	{
		logf("skins: %s's own %s animation: row %d / %d not as expected - the base's stays", kSkins[k].name, a->name, a->row, a->anim_of);
		s.k = -2;
		return;
	}
	// the property list: the base's, its 0x802e entries (sparks) swapped for the table's at the first one's place
	uint8_t list[64 * 12] = {};
	int out = 0;
	bool fx_done = a->nfx == 0;
	for (int i = 0; i < 48; ++i)
	{
		uint32_t e[3] = {};
		if (!t7::safe_copy(e, props + uintptr_t(i) * 12, 12))
		{
			logf("skins: %s's own %s animation: its property list cannot be read - the base's stays", kSkins[k].name, a->name);
			s.k = -2;
			return;
		}
		if (e[1] == 0x802E && a->nfx)
		{
			if (!fx_done)
				for (int f = 0; f < a->nfx && out < 62; ++f)
				{
					const uint32_t fx[3] = { a->fx[f].frame, 0x802E, a->fx[f].value };
					memcpy(list + 12 * out++, fx, 12);
				}
			fx_done = true;
			continue;
		}
		memcpy(list + 12 * out++, e, 12);
		if (!e[1] || out >= 63)
			break; // the end entry (id 0) is copied as it is
	}
	memcpy(mine, list, sizeof list);
	memcpy(s.orig, reinterpret_cast<void *>(row), 0xB0);
	*reinterpret_cast<uintptr_t *>(row + 0x10) = anim;
	*reinterpret_cast<int32_t *>(row + 0x68) = len;
	*reinterpret_cast<uintptr_t *>(row + 0x80) = uintptr_t(mine);
	s.row = row, s.patched = true, s.k = k;
	logf("skins: P%d %s - row %d (%s) plays row %d's animation (%s, %d frames), %d spark(s) moved (offline)", idx + 1, kSkins[k].name, a->row, a->name, a->anim_of,
		a->anim_name, len, a->nfx);
}
} // namespace ownanim
void scene_tick(uintptr_t p, int idx) { scene::tick(p, idx); }
void idle_tick(uintptr_t p, int idx) { rage::tick(p, idx), ownanim::tick(p, idx), idle::tick(p, idx), cusidle::tick(p, idx), cuspose::tick(p, idx); } // main.cpp: before warmup::tick (author 2026-12-20: the warmup blended into Josie's idle)
// warmups (warmup.hpp; offline already): a skin with warmup_round1 plays only that one, in round 1
int warmup_rule(uintptr_t f, int round, int sit, bool &own_only)
{
	const int k = worn_by(f);
	if (k < 0 || kSkins[k].warmup_round1 < 0)
		return sit;
	own_only = true;
	return round == 1 ? kSkins[k].warmup_round1 : -1;
}
bool scene_view(uintptr_t dst, float *v) { return scene::view(dst, v); }
int scene_exit(bool game) { return scene::exit_answer(game); }
bool hold_prop(uintptr_t f, uint32_t id, uint32_t value) { return scene::hold_prop(f, id, value); }

bool any_mouth_rest()
{
	for (const Skin &s : kSkins)
		if (s.mouth_rest && s.mouth)
			return true;
	return false;
}
int __fastcall face_pose_hook(uintptr_t anim, float (*out)[4])
{
	const int n = g_facepose_orig(anim, out);
	if (n != kFaceChannels || !any_voice())
		return n;
	const uintptr_t f = (*reinterpret_cast<FnFighterOf **>(anim))[6](anim); // as the game's function asks for it
	if ((scene::g_side[0].active || scene::g_side[1].active) && scene::face(f, out)) // an own scene: the skin's whole face
		return n;
	uintptr_t face = 0, tables[2] = {};
	int clip = 0;
	float tick = 0;
	uint8_t on = 1;
	if (f && t7::rd(f + 0x20, face) && face && t7::rd(face + 0x20, clip) && t7::rd(face + 0x2C, on) && (is_mouth_clip(clip) || any_mouth_rest()) &&
		t7::rd(face + 0x10, tables) && t7::rd(face + 0x24, tick))
		if (const int k = voice_skin(f); k >= 0 && kSkins[k].mouth)
		{
			if (const MouthScene *m = mouth_scene(kSkins[k], clip))
				mouth_pose(*kSkins[k].mouth, m->keys, tables, tick, out);
			else if (kSkins[k].mouth_rest && (clip == 0 || !on)) // 2026-12-18 (author: Raven's idle mouth "slightly open"): no line = shut
			{
				static thread_local int was = -2;
				if (const int now = on ? clip : -1; now != was)
					SK_DLOG("skins: %s's mouth shut at rest (%s)", kSkins[k].name, on ? "expression clip 0" : "face off"), was = now;
				mouth_pose(*kSkins[k].mouth, {}, tables, 0.0f, out);
			}
		}
	return n;
}

// ---------------------------------------------------------------- intro and win pose (2026-12-16): only the ones she has lines for, jl_s01
// and jl_w00 (Michelle; every skin: pose_intro / pose_win in the table). A moveset picks them with a list of conditions: first 588 "the pose index is N" (the game never sets one: -1, the
// condition is then false), then the held button, then chance. For a side that wears her 588 answers with her pose, so the other two
// are never asked; every other fighter, online play and replays get the game's own answer. The condition's code is a case inside the
// evaluator 0x6F5490 (rsi = the fighter, edi = N, bl = the answer, rsp aligned): a small stub calls pose_index().
constexpr uintptr_t kPoseCase = 0x6F88A5, kReqDone = 0x6F56E7;
void *g_pose_orig = nullptr;
int pose_index(uintptr_t f) // game thread; -1 = the game's own choice
{
	const int k = csf::online_now() ? -1 : worn_by(f); // online both PCs have to play the same one
	if (k < 0)
		return -1;
	const bool win = t7::read_global(0x34CD4E0 + 0x14) == 8; // battle phase 8 = the win pose
	int pose = win ? kSkins[k].pose_win : kSkins[k].pose_intro;
	if (win && kSkins[k].pose_win_alone >= 0) // her win pose shows the loser as well
	{
		const uintptr_t p1 = t7::exe_base() + t7::kLiveP1, p2 = t7::exe_base() + t7::kLiveP2;
		int32_t other = -1;
		if (boss::ours() || (t7::rd((f == p1 ? p2 : p1) + 0xDC, other) && other == kSkins[k].pose_win_not))
			pose = kSkins[k].pose_win_alone;
	}
	if (!win && kSkins[k].pose_intro2 >= 0)
	{ // one of two at random: the moveset asks once per candidate, so a side keeps its pick while it is being asked (and 3 s after)
		static thread_local std::minstd_rand rng(std::random_device{}()); // our own: the game's random numbers stay as they are
		static uintptr_t who[2] = {};
		static int picked[2] = {};
		static ULONGLONG at[2] = {};
		const ULONGLONG now = GetTickCount64();
		const int s = f == t7::exe_base() + t7::kLiveP1 ? 0 : 1;
		if (who[s] != f || now - at[s] > 3000)
			who[s] = f, picked[s] = (rng() >> 8) & 1 ? kSkins[k].pose_intro2 : pose;
		at[s] = now, pose = picked[s];
	}
	if (pose < 0)
		return -1;
	static ULONGLONG said = 0;
	if (const ULONGLONG now = GetTickCount64(); now - said > 2000)
		said = now, SK_DLOG("skins: %s: %s's (%d)", win ? "win pose" : "intro", kSkins[k].name, pose);
	return pose;
}
void *pose_stub()
{
	uint8_t *page = static_cast<uint8_t *>(VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
	if (!page)
		return nullptr;
	size_t n = 0;
	auto b = [&](std::initializer_list<uint8_t> l) { for (uint8_t x : l) page[n++] = x; };
	auto d64 = [&](uint64_t v) { memcpy(page + n, &v, 8), n += 8; };
	b({ 0x48, 0x89, 0xF1 });                                   // mov rcx, rsi
	b({ 0x48, 0xB8 }), d64(uint64_t(&pose_index));             // mov rax, pose_index
	b({ 0xFF, 0xD0 });                                         // call rax
	b({ 0x85, 0xC0, 0x78, 0x11 });                             // test eax, eax; js own
	b({ 0x39, 0xF8, 0x0F, 0x94, 0xC3 });                       // cmp eax, edi; sete bl
	b({ 0x48, 0xB8 }), d64(t7::exe_base() + kReqDone);         // mov rax, the evaluator's end
	b({ 0xFF, 0xE0 });                                         // jmp rax
	b({ 0x48, 0xB8 }), d64(uint64_t(&g_pose_orig));            // own: mov rax, &the game's case
	b({ 0xFF, 0x20 });                                         // jmp [rax]
	DWORD old = 0;
	VirtualProtect(page, 4096, PAGE_EXECUTE_READ, &old);
	FlushInstructionCache(GetCurrentProcess(), page, n);
	return page;
}

// ---------------------------------------------------------------- bone lengths (2026-12-17, Raven): a skin with a body of its own lengths. The game
// takes the lengths from the CHARACTER, not from the mesh worn, so a man's upper body would be drawn packed around her joints. They are
// changed only in what Unreal is GIVEN: T7's anim node copies the fighter's bones one by one into the mesh's pose, 0x249CE60(node,
// slot, fighter, slot data = local 4x4 + world 4x4, component, ..); for a component that shows a mesh of such a skin it gets a corrected
// copy. The game's own bone buffer is never written: reach, hurt areas, throws, projectiles and online play stay the base character's
// (the machine's lengths are written into that buffer, secret_boss.hpp - there the bigger body has to count). Any thread.
constexpr uintptr_t kBoneGive = 0x249CE60, kNames = 0x86AD70, kMotionOf = 0x758890 /* (fighter) = its motion part, bones at [+0x28] */;
constexpr int kSlotParent[22] = { -1, 0, 1, 0, 2, 4, 2, 6, 7, 8, 2, 10, 11, 12, 3, 14, 15, 3, 17, 18, 16, 19 };
using FnGive = void(__fastcall *)(uintptr_t, int, uintptr_t, const float *, uintptr_t, uintptr_t, uintptr_t, uintptr_t);
FnGive g_give_orig = nullptr;
std::atomic<bool> g_lengths_on{ true }; // F1 (dev)
std::atomic<uint64_t> g_mesh_skin[1024]; // by the mesh's name index: (index + 1) << 8 | skin + 1; taken by another mesh = the next one

bool name_text(int32_t i, char (&out)[96]) // an Unreal name's text
{
	const uintptr_t t = reinterpret_cast<uintptr_t(__fastcall *)()>(t7::exe_base() + kNames)();
	uint64_t chunk = 0, e = 0;
	int32_t flags = 1;
	out[0] = out[95] = 0;
	if (i < 0 || !t7::rd(t + uintptr_t(i >> 14) * 8, chunk) || !chunk || !t7::rd(uintptr_t(chunk) + uintptr_t(i & 0x3FFF) * 8, e) || !e ||
		!t7::rd(uintptr_t(e), flags) || (flags & 1)) // bit 0 = wide characters: no mesh of ours
		return false;
	for (int n = 0; n < 95; ++n)
		if (!t7::rd(uintptr_t(e) + 0x10 + n, out[n]) || !out[n])
			return out[n] = 0, n > 0;
	return true;
}
int mesh_skin(uintptr_t comp, uintptr_t fighter) // the skin with own lengths whose mesh this component shows, -1 = none
{
	uint64_t mesh = 0;
	int32_t nm = -1;
	if (!t7::rd(comp + 0x6C8, mesh) || !mesh || !t7::rd(uintptr_t(mesh) + 0x18, nm) || nm < 0)
		return -1;
	const uint32_t h = (uint32_t(nm) * 2654435761u) >> 22;
	uint32_t at = h;
	for (int n = 0; n < 16; ++n, at = (at + 1) & 1023)
	{
		const uint64_t v = g_mesh_skin[at].load(std::memory_order_relaxed);
		if ((v >> 8) == uint64_t(nm) + 1)
			return int(v & 0xFF) - 1;
		if (!v)
			break;
	}
	char t[96];
	int r = -1;
	if (name_text(nm, t))
		for (int k = 0; k < kN && r < 0; ++k)
			if (const Lengths *l = kSkins[k].lengths; l && !strncmp(t, l->mesh_of, strlen(l->mesh_of)) && std::string_view(t).ends_with(l->mesh))
				r = k;
	g_mesh_skin[at].store((uint64_t(nm) + 1) << 8 | uint64_t(r + 1), std::memory_order_relaxed);
	int32_t ch = -1;
	if (const int b = t7::rd(fighter + 0xDC, ch) ? skin_of(ch) : -1; b >= 0 && kSkins[b].lengths)
		SK_DLOG("skins: drawn on %s's bones: %s%s", kSkins[b].base, t, r >= 0 ? " (own lengths)" : "");
	return r;
}
// What else the fighter wears (hats, the sword) has the game's own meshes but goes by the same lengths: a hat sat 7 cm low on the head, the drawn sword
// beside the hand (author's test 2026-12-18). So: every mesh of a fighter on whom a mesh of the skin was drawn just now.
struct Wearer { std::atomic<uintptr_t> fighter{ 0 }; std::atomic<uint64_t> seen{ 0 }; std::atomic<int> skin{ -1 }; };
Wearer g_wearer[8];
int drawn_skin(uintptr_t comp, uintptr_t fighter)
{
	const uint64_t now = GetTickCount64();
	const int k = mesh_skin(comp, fighter);
	Wearer *old = &g_wearer[0];
	for (Wearer &w : g_wearer)
	{
		if (w.fighter.load(std::memory_order_acquire) == fighter)
		{
			if (k >= 0)
				return w.skin.store(k, std::memory_order_relaxed), w.seen.store(now, std::memory_order_relaxed), k;
			return now - w.seen.load(std::memory_order_relaxed) < 300 ? w.skin.load(std::memory_order_relaxed) : -1;
		}
		if (w.seen.load(std::memory_order_relaxed) < old->seen.load(std::memory_order_relaxed))
			old = &w;
	}
	if (k >= 0)
		old->skin.store(k, std::memory_order_relaxed), old->seen.store(now, std::memory_order_relaxed), old->fighter.store(fighter, std::memory_order_release);
	return k;
}
// The fighter's skeleton as the game loaded it ([[motion + 0x3D8]]): count at +8, then from +0x1C 76 bytes a bone: name, parent (+0x44), hash. Its
// numbers are the buffer's slots: 0-21 the body, then fingers, face and Unreal's helper bones (twist, elbow, shoulder blade, "offset" ..), which
// carry most of a mesh. The numbers from the end of the body on differ between characters, so the parents are read, never assumed.
struct Rig
{
	uintptr_t desc = 0;
	int n = 0, skin = -1;
	uint32_t last = 0;              // the last bone's hash
	std::array<int16_t, 256> parent{}, beside{}; // beside: the body bone with a length of its own that a bone lies along (same parent, same side), -1 = none
};
std::atomic<const Rig *> g_rig[8];      // every skeleton met (fights and menus hold up to six fighters); a replaced one is never freed, another thread may still read it
int g_rig_next = 0;
std::mutex g_rig_mtx;

const Rig *rig_of(uintptr_t motion, int skin)
{
	uint64_t a = 0, desc = 0;
	int32_t n = 0;
	uint32_t last = 0;
	if (!t7::rd(motion + 0x3D8, a) || !a || !t7::rd(uintptr_t(a), desc) || !desc || !t7::rd(uintptr_t(desc) + 8, n) || n < 22 || n > 256 ||
		!t7::rd(uintptr_t(desc) + 0x1C + (n - 1) * 0x4C + 0x48, last))
		return nullptr;
	const auto known = [&]() -> const Rig * {
		for (const auto &a : g_rig)
			if (const Rig *r = a.load(std::memory_order_acquire); r && r->desc == desc && r->n == n && r->skin == skin && r->last == last)
				return r;
		return nullptr;
	};
	if (const Rig *r = known())
		return r;
	std::lock_guard lock(g_rig_mtx);
	if (const Rig *r = known())
		return r;
	auto r = std::make_unique<Rig>();
	r->desc = uintptr_t(desc), r->n = n, r->skin = skin, r->last = last;
	char side_of[256] = {};
	for (int i = 0; i < n; ++i)
	{
		char t[0x40] = {};
		int32_t p = -1;
		if (!t7::safe_copy(t, uintptr_t(desc) + 0x1C + i * 0x4C, sizeof t - 1) || !t7::rd(uintptr_t(desc) + 0x1C + i * 0x4C + 0x44, p) ||
			(i ? p < 0 || p >= i : false) || (i < 22 && i && p != kSlotParent[i]))
			return nullptr; // not the skeleton this was made for
		const char *s = strncmp(t, "HLP_", 4) ? t : t + 4;
		side_of[i] = (*s == 'L' || *s == 'R') && s[1] == '_' ? *s : 0;
		r->parent[i] = int16_t(i ? p : -1);
	}
	for (int i = 0; i < n; ++i)
	{
		r->beside[i] = -1;
		for (int k = 1; k < 22 && i && r->beside[i] < 0; ++k)
			if (k != i && r->parent[k] == r->parent[i] && kSkins[skin].lengths->f[k] != 1.0f && side_of[k] == side_of[i])
				r->beside[i] = int16_t(k);
	}
	SK_DLOG("skins: %s's bones on %s's skeleton: %d bones read", kSkins[skin].name, kSkins[skin].base, n);
	const Rig *out = r.release();
	g_rig[g_rig_next++ % int(std::size(g_rig))].store(out, std::memory_order_release);
	return out;
}

// The whole figure larger (Lengths::scale, Bruce 2026-12-19): every bone's world position x scale about the FLOOR POINT under her root bone, every local
// offset x scale; the meshes are built from the base's pose x scale (tools/w7sk/fit.py SCALE), so the rotations stay as they are. The bone data is in the
// stage's world (mm, y up). The floor's height there differs per stage and level (7000 on the author's test stage of 2026-12-19: with y = 0 taken as the
// floor he hung 39 cm in the air; before that the hip was the origin and his feet stood 6 cm in the floor): it is the fighter's own floor height, +0x1B0,
// the value the game's dust / quake effects use with the body point (the research notes 18.x "floor spot"). Refused when it cannot be the floor under this root.
bool floor_point(const float *data, int slot, uintptr_t fighter, float (&o)[3])
{
	float w[3], fl = 0;
	if (!t7::safe_copy(w, uintptr_t(data - slot * 40 + 28), sizeof w) || !t7::rd(fighter + 0x1B0, fl))
		return false;
	o[0] = w[0], o[1] = fl, o[2] = w[2];
	return std::isfinite(o[0]) && std::isfinite(o[2]) && std::isfinite(fl) && w[1] - fl > -500.0f && w[1] - fl < 4000.0f;
}
std::atomic<uint64_t> g_scale_log{ 0 };

void __fastcall bone_give_hook(uintptr_t node, int slot, uintptr_t fighter, const float *data, uintptr_t comp, uintptr_t a6, uintptr_t a7, uintptr_t a8)
{
	alignas(16) float t[40];
	if (const int k = data && slot >= 0 && slot < 256 && g_lengths_on.load(std::memory_order_relaxed) ? drawn_skin(comp, fighter) : -1;
		k >= 0 && t7::safe_copy(t, uintptr_t(data), sizeof t))
	{
		const uintptr_t motion = reinterpret_cast<uintptr_t(__fastcall *)(uintptr_t)>(t7::exe_base() + kMotionOf)(fighter);
		const Rig *const r = motion ? rig_of(motion, k) : nullptr;
		const float *const f = kSkins[k].lengths->f;
		const auto vec = [&](int b, int at, float (&v)[3]) { return t7::safe_copy(v, uintptr_t(data + (b - slot) * 40 + at), 12); };
		// a longer bone moves everything behind it along itself; a bone that lies along a longer one keeps its share of the way (the twist helper in
		// the middle of the upper arm stays in the middle) = fit.py relength, what the meshes are built with
		bool ok = r && slot < r->n;
		for (int b = slot, n = 0; ok && b > 0 && n < 32; b = r->parent[b], ++n)
		{
			const int p = r->parent[b], c = b < 22 && f[b] != 1.0f ? b : r->beside[b];
			if (c < 0)
				continue;
			float from[3], to[3], me[3];
			ok = vec(p, 28, from) && vec(c, 28, to) && vec(b, 28, me);
			float share = 1, vv = 0, tv = 0;
			for (int i = 0; i < 3; ++i)
				to[i] -= from[i], me[i] -= from[i], vv += to[i] * to[i], tv += me[i] * to[i];
			if (c != b)
				share = vv > 1e-3f ? std::clamp(tv / vv, 0.0f, 1.0f) : 0.0f;
			for (int i = 0; ok && i < 3; ++i)
				t[28 + i] += share * (f[c] - 1.0f) * to[i];
			if (float lc[3]; b == slot && ok && (ok = vec(c, 12, lc)))
				for (int i = 0; i < 3; ++i)
					t[12 + i] += share * (f[c] - 1.0f) * lc[i]; // the local half: the offset from the parent
		}
		if (const float s = kSkins[k].lengths->scale; ok && s != 1.0f)
		{
			float o[3] = {};
			const float was = t[29];
			if ((ok = floor_point(data, slot, fighter, o)))
				for (int i = 0; i < 3; ++i)
					t[28 + i] = o[i] + s * (t[28 + i] - o[i]), t[12 + i] *= s;
			if (const uint64_t now = GetTickCount64(); slot == 0 && now - g_scale_log.load(std::memory_order_relaxed) > 3000)
			{
				g_scale_log.store(now, std::memory_order_relaxed);
				float low = 1e9f, v[3]; // the lowest leg bone as the game has it: a few cm above 0 while he stands = the floor is y 0
				for (int b = 14; b < 22; ++b)
					if (vec(b, 28, v))
						low = (std::min)(low, v[1]);
				SK_DLOG("skins: %s x %.4f about the floor (height %.1f) under (%.1f, %.1f)%s; root %.1f above it, drawn %.1f; her lowest leg bone %.1f above it", kSkins[k].name,
					s, o[1], o[0], o[2], ok ? "" : " NOT applied", was - o[1], t[29] - o[1], low - o[1]);
			}
		}
		if (ok)
			return g_give_orig(node, slot, fighter, t, comp, a6, a7, a8);
	}
	g_give_orig(node, slot, fighter, data, comp, a6, a7, a8);
}

struct Hook { uintptr_t rva; uint8_t pro[16]; void *hook; void **orig; const char *what; };
const std::vector<Hook> &hooks() // the two that hide the items first: if a later one fails they are still hidden
{
	static void *const stub = pose_stub();
	static const std::vector<Hook> hs = {
		{ kListSlot, { 0x44, 0x89, 0x44, 0x24, 0x18, 0x89, 0x54, 0x24, 0x10, 0x53, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41 }, (void *)&list_hook, (void **)&g_list_orig, "item page list" },
		{ kCountSlot, { 0x40, 0x53, 0x41, 0x55, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x4C, 0x63, 0xEA, 0x45, 0x8B, 0xF8 }, (void *)&count_hook, (void **)&g_count_orig, "item count" },
		{ kItemPath, { 0x48, 0x89, 0x5C, 0x24, 0x18, 0x44, 0x89, 0x4C, 0x24, 0x20, 0x48, 0x89, 0x54, 0x24, 0x10, 0x48 }, (void *)&path_hook, (void **)&g_path_orig, "item path" },
		{ kLoadCci, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x50, 0x48, 0x8B, 0xDA, 0x48, 0x8B, 0xF9 }, (void *)&cci_hook, (void **)&g_cci_orig, "item load" },
		{ kTakeOff, { 0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20, 0x57, 0x41, 0x56, 0x41, 0x57, 0x48 }, (void *)&off_hook, (void **)&g_off_orig, "take off" },
		{ kEquip, { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x44, 0x88, 0x44, 0x24, 0x18, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41 }, (void *)&equip_hook, (void **)&g_equip_orig, "equip" },
		{ kTearDown, { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x56, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xD9, 0xE8, 0x7E, 0x09 }, (void *)&down_hook, (void **)&g_down_orig, "preview closed" },
		{ kCustomLoad, { 0x48, 0x8B, 0xC4, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48 }, (void *)&custom_load_hook, (void **)&g_cload7_orig, "customization load" },
		{ kFightLoad, { 0x48, 0x8B, 0xC4, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48 }, (void *)&fight_load_hook, (void **)&g_fload_orig, "fight outfit load" },
		{ kRecOf, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0x49, 0x63, 0xF9 }, (void *)&rec_hook, (void **)&g_rec_orig, "saved outfit" },
		{ kOpenChar, { 0x48, 0x89, 0x6C, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x20 }, (void *)&open_hook, (void **)&g_open_orig, "open character" },
		{ kCommit, { 0x48, 0x8B, 0x81, 0x20, 0x19, 0x00, 0x00, 0x48, 0x8D, 0x51, 0x20, 0xB9, 0x32, 0x00, 0x00, 0x00 }, (void *)&commit_hook, (void **)&g_commit_orig, "save outfits" },
		{ kCopySlot, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0x48, 0x8B, 0xFA }, (void *)&copy_hook, (void **)&g_copy_orig, "copy outfit" },
		{ kSaveFile, { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x56, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xD9, 0x48, 0x8B, 0xF2 }, (void *)&save_hook, (void **)&g_save_orig, "write outfits" },
		{ kDelete, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57 }, (void *)&delete_hook, (void **)&g_delete_orig, "delete outfit" },
		{ kResetAll, { 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48 }, (void *)&reset_hook, (void **)&g_reset_orig, "reset outfits" },
		{ kChanged, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x48 }, (void *)&changed_hook, (void **)&g_changed_orig, "outfit changed" },
		{ kTexReq, { 0x48, 0x89, 0x5C, 0x24, 0x18, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0x48, 0x8B, 0x0D }, (void *)&texreq_hook, (void **)&g_texreq_orig, "picture request" },
		{ kVsPath, { 0x44, 0x88, 0x4C, 0x24, 0x20, 0x56, 0x57, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x38, 0x4C }, (void *)&vspath_hook, (void **)&g_vspath_orig, "VS picture" },
		{ kCsLoad, { 0x48, 0x89, 0x5C, 0x24, 0x18, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57 }, (void *)&csload_hook, (void **)&g_csload_orig, "Character Select pictures" },
		{ kCsPic, { 0x40, 0x55, 0x57, 0x41, 0x54, 0x48, 0x8B, 0xEC, 0x48, 0x83, 0xEC, 0x70, 0x48, 0x8B, 0x41, 0x40 }, (void *)&cspic_hook, (void **)&g_cspic_orig, "Character Select portrait" },
		{ kCsName, { 0x40, 0x55, 0x56, 0x48, 0x83, 0xEC, 0x38, 0x48, 0x8B, 0x41, 0x40, 0x41, 0x0F, 0xB6, 0xE9, 0x48 }, (void *)&csname_hook, (void **)&g_csname_orig, "Character Select name" },
		{ kVoicePut, { 0x40, 0x53, 0x48, 0x81, 0xEC, 0x00, 0x01, 0x00, 0x00, 0x80, 0x3D, 0x5C, 0x58, 0xDA, 0x02, 0x00 }, (void *)&voice_put_hook, (void **)&g_vput_orig, "voice queue" },
		{ kVoiceAuto, { 0x48, 0x85, 0xC9, 0x0F, 0x84, 0x45, 0x01, 0x00, 0x00, 0x48, 0x89, 0x5C, 0x24, 0x20, 0x57, 0x48 }, (void *)&voice_auto_hook, (void **)&g_vauto_orig, "attack shout" },
		{ kVoiceCue, { 0x40, 0x56, 0x41, 0x54, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0xB1, 0xDC, 0x00, 0x00, 0x00 }, (void *)&voice_cue_hook, (void **)&g_vcue_orig, "voice cue" },
		{ kFacePose, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x01, 0x48, 0x8B, 0xFA }, (void *)&face_pose_hook, (void **)&g_facepose_orig, "face pose" },
		{ kSubNum, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x40, 0x49 }, (void *)&sub_num_hook, (void **)&g_subnum_orig, "subtitle by number" },
		{ kVoicePlay, { 0x48, 0x89, 0x5C, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x8B, 0x05, 0xDF, 0xBB, 0x1D }, (void *)&voice_play_hook, (void **)&g_vplay_orig, "voice line" },
		{ kVoiceNamed, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x81, 0xEC, 0x40, 0x04, 0x00, 0x00, 0x48, 0x8B, 0x05 }, (void *)&voice_named_hook, (void **)&g_vnamed_orig, "intro / win line" },
		{ kDecide, { 0x48, 0x89, 0x5C, 0x24, 0x20, 0x55, 0x56, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57, 0x48, 0x81, 0xEC }, (void *)&decide_hook, (void **)&g_decide_orig, "Character Select decide" },
		{ kSubShow, { 0x40, 0x55, 0x53, 0x41, 0x55, 0x48, 0x8D, 0x6C, 0x24, 0xB9, 0x48, 0x81, 0xEC, 0x90, 0x00, 0x00 }, (void *)&sub_show_hook, (void **)&g_subshow_orig, "subtitle" },
		{ kSubAdd, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57 }, (void *)&sub_add_hook, (void **)&g_subadd_orig, "subtitle line" },
		{ kPoseCase, { 0xE8, 0x46, 0xAA, 0x03, 0x00, 0x48, 0x8B, 0xC8, 0x48, 0x8B, 0x10, 0xFF, 0x92, 0x70, 0x03, 0x00 }, stub, &g_pose_orig, "intro / win pose choice" },
		{ kBoneGive, { 0x89, 0x54, 0x24, 0x10, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57, 0x48, 0x8D }, (void *)&bone_give_hook, (void **)&g_give_orig, "bone lengths" },
		{ kBrLoad, { 0x48, 0x89, 0x5C, 0x24, 0x18, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57 }, (void *)&brload_hook, (void **)&g_brload_orig, "bracket pictures" },
	};
	return hs;
}
// before the item goes into the list: is every function we need there as we know it? Another program may have changed one
bool hooks_fit()
{
	for (const Hook &h : hooks())
		if (!h.hook || coex::cmp(reinterpret_cast<const void *>(t7::exe_base() + h.rva), h.pro, sizeof h.pro) != 0)
			return logf("skins: the %s function is not as expected (changed by another mod?)", h.what), false;
	return true;
}

void install()
{
	std::thread([] {
		while (!savesafe::ready())
			Sleep(500);
		setup();
	}).detach();
	if (g_off)
		return;
	unlk::g_on_menu = &unlock_tick;
	savesafe::g_before_write = &write_check; // first: it counts even when a hook below cannot be placed
	if (!g_finish_orig)
		return; // no list hook = nothing to dress
	std::lock_guard lk(g_hook_mx);
	g_hooked = true;
	for (const Hook &h : hooks())
	{
		uint8_t *f = reinterpret_cast<uint8_t *>(t7::exe_base() + h.rva);
		if (!h.hook || coex::cmp(f, h.pro, sizeof h.pro) != 0 || MH_CreateHook(f, h.hook, h.orig) != MH_OK || MH_EnableHook(f) != MH_OK)
			return void((g_failed = true, logf("skins: the %s function could not be used - every skin stays hidden", h.what)));
	}
	skapi::g_box_face = &box_face, skapi::g_moku_bracket = &moku_bracket;
	skapi::g_slot = &slot_shows, skapi::g_side = &side_shows, skapi::g_select = &select_side, skapi::g_bracket = &bracket_icon;
	skapi::g_reward_face = &reward_face, skapi::g_voice_name = &voice_name, skapi::g_hold_prop = &hold_prop, skapi::g_warmup = &warmup_rule;
	logf("skins: hair and face follow the body, saves keep the base character's outfit (%d skin(s), %zu hooks)", kN, hooks().size());
}

} // namespace skins
#undef SK_DLOG
