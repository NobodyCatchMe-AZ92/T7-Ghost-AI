// v2.0 W7 (2026-12-13): the unlockable lifebars / HUDs - Player Customization > Lifebar items (Step A), unlocked by the
// rewards (unlocks.hpp, Step B). Both builds since the end of Step B (2026-12-14); the F1 switcher, the 1080p / 1440p
// choice and the HUD file trace stay dev only.
//
// Storage (W7 option C, author 2026-12-13): all lifebars / HUDs are in ONE pak, t7ghost\lifebars\lifebars.pak, each
// file stored once whichever HUDs and paths use it (tools/lifebar_store.py: 797 MB of HUD paks -> 393 MB), entries
// TekkenGame/Content/T7G_LB/<n>.uasset. lifebars.idx says, per HUD pak of the original mods (a HUD's 1080p or 1440p
// set), which game file is which stored file. While a HUD is active, the game's lookup of one of its files
// (FindFileInPakFiles, csf::find_hook -> redirect()) is answered with the stored file's entry; every other lookup is
// untouched, so the game's own HUD files (or ~Mods / add-ons) are used for the rest.
#pragma once
namespace unlk { int owned_for(int n); int tourney_given(); } // unlocks.hpp
namespace lbar
{
struct Hud { const char *name; const wchar_t *pak, *pak1440; };
// in the order of the Ghost Tournament unlocks; the display names are the author's (2026-12-13)
const Hud kHuds[] = {
	{ "T7 Vanilla Lifebar", L"T7RebornHUD_P.pak", nullptr },
	{ "T7 Season 1 Lifebar", L"S1LifebarRedone_P.pak", nullptr },
	{ "T7 Season 2 Lifebar", L"S2LifebarRedone_P.pak", nullptr },
	{ "T7 Season 3 Lifebar", L"S3LifebarRedone_P.pak", nullptr },
	{ "Rainbow Lifebar", L"RainbowBar_P.pak", nullptr },
	{ "Tekken 2 Lifebar", L"T2RebornHUD1080p_P.pak", L"T2RebornHUD_1440p_P.pak" },
	{ "Lightning Lifebar", L"LightningBar_P.pak", nullptr },
	{ "Tekken 4 Lifebar", L"T4RebornHUDX_P.pak", nullptr },
	{ "Tekken Mobile Lifebar", L"TMobileRebornHUD1080p_P.pak", nullptr },
	{ "Vaporwave Lifebar", L"VaporwaveHUD_P.pak", nullptr },
	{ "Tekken Tag Tournament Lifebar", L"TTTRebornHUD1080p_P.pak", L"TTTRebornHUD_1440p_P.pak" },
	{ "Tekken Tag Tournament 2 Lifebar", L"TTT2RebornHUD1080p_P.pak", L"TTT2RebornHUD_1440p_P.pak" },
	{ "Tekken Revolution Lifebar", L"TRRebornHUD1080_P.pak", L"TRRebornHUD_1440p_P.pak" },
	{ "Tekken 5 Lifebar", L"T5_Lifebar_P.pak", nullptr },
	{ "Tekken 5: Dark Resurrection Lifebar", L"T5DRRebornHUD1080p_P.pak", L"T5DRRebornHUD_1440p_P.pak" },
	{ "Tekken 1 Lifebar", L"T1RebornHUD1080p_P.pak", nullptr },
	{ "Tekken 3 Lifebar", L"T3RebornHUD1080p_P.pak", L"T3RebornHUD_1440p_P.pak" },
	// Tekken 6: Sonny4546's lifebar (TK6LIFEBAR_P.pak) + The13arracuda's round dots, timer / win digits and name pictures
	// (T6BR Reborn HUD) - sets combined by tools/lifebar_store.py (author 2026-12-13)
	{ "Tekken 6 Lifebar", L"T6Combined1080", L"T6Combined1440" },
};
constexpr int kCount = int(sizeof kHuds / sizeof kHuds[0]);
constexpr uint32_t kOrder = 1200; // the store pak (its paths are its own, so the order does not matter)

std::atomic<int> g_screen_h{ 0 }; // the back buffer's height (overlay's Present hook)
std::atomic<int> g_sel{ -1 };     // -1 = the game's own HUD
std::atomic<int> g_res{ 0 };      // 0 = by the screen (1440p files from 1440 lines), 1 = 1080p files, 2 = 1440p files
std::mutex g_mx;
// one HUD pak's files (a HUD's 1080p or 1440p set): game path (lower case, from "tekkengame/") -> stored file
struct Set { std::unordered_map<std::wstring, int> files; bool msg = false; /* has round message pictures */ };
Set g_sets[kCount][2];            // read once (load_index), never changed afterwards
std::vector<std::pair<uint64_t, uint32_t>> g_blob; // stored file -> offset / size of its bytes in lifebars.pak
bool g_index_ok = false;
std::atomic<const Set *> g_cur{ nullptr }; // the active HUD's set (the lookups read it from loader threads)
int g_store = -2;                 // csf::g_live index of lifebars.pak; -1 = could not be mounted, -2 = not tried (g_mx)
std::atomic<int> g_gen{ 0 };      // +1 at every change of the active set (team dots reload their images)
std::string g_status = "the game's own HUD"; // g_mx
std::atomic<bool> g_busy{ false };
std::atomic<bool> g_active{ false }; // one of the paks answers now
int g_msg_owner = -1;                // whose round messages the game's movie has (g_mx; -1 = the game's own)

// ---- W7 Lifebar Add-Ons (author 2026-12-13): the Lifebars add-ons (addons.hpp, !ADD-ONs) are Player Customization
// items too - listed FIRST (right after the default lifebar, before our 18), always available, their menu pictures made
// here from the add-on's own frame / fill (no picture of the maker's is read). Choice: g_sel = kCount + k (k = its place
// in g_aitems, A-Z), kept as progress.txt lifebar_addon=<its add-on key>. While equipped its paks answer
// (addons::set_lifebar_paks: live paks of the add-on system); g_cur stays null (the store is not involved). Its 1440p
// set = its paks with "1440" in the file name (if it has both kinds).
constexpr int kMaxA = 48;
struct AFile { std::wstring pak; uint64_t off = 0; };
struct AItem
{
	std::wstring key;
	std::string name;
	std::vector<std::wstring> paks[2];                  // [0] 1080p (or the only set), [1] 1440p
	std::unordered_map<std::string, AFile> files[2];    // content-relative lower-case name ("ui_common/...") -> where
	bool msg[2] = {};                                   // has round message pictures (SW_UI_GameMessage)
};
std::mutex g_amx;
std::vector<std::shared_ptr<const AItem>> g_aitems; // g_amx
std::string g_asig;                  // g_amx: the list's signature (keys, names, paks)
bool g_alist_seen = false;           // g_amx: the add-on list arrived once
std::wstring g_pending_key;          // g_amx: the saved add-on choice, until the first add-on list
std::shared_ptr<const AItem> g_acur; // g_amx: the equipped add-on (apply_now)
int g_acur_k = 0;                    // g_amx: its set in use
std::atomic<int> g_na{ 0 };          // add-on items known (<= kMaxA)
std::atomic<int> g_agen{ 0 };        // +1 at every new add-on list (its pictures are made again)
char g_akey[kMaxA][16];              // "t7g_lba_<k>" (records point at these: never freed)
char g_aname[kMaxA][128];            // the display names (the text lookup returns these)
char g_atex[kMaxA][3][48];           // HUD_GAU_LIFE_2NN ... for k (code 200 + kCount + k)

// Which of the game's own lifebars the fight HUD loads: 0x4C47A0(hud, side, kind) looks the local player's equipped
// lifebar id up with 0x3229F0(list, id) (its return address there: 0x4C4811) and loads that lifebar's frame textures
// (..._NNN). The HUD paks replace the DEFAULT lifebar's frames (id 0), so while one of them is active the fight HUD is
// given id 0 - whatever the player has equipped in Player Customization (nothing is written to the save).
constexpr uintptr_t kFindGauge = 0x3229F0, kHudRet = 0x4C4811;
using FindGaugeFn = int(__fastcall *)(uintptr_t, uint32_t);
FindGaugeFn g_find_gauge_orig = nullptr;
__declspec(noinline) int __fastcall find_gauge_hook(uintptr_t list, uint32_t id)
{
	if (uintptr_t(_ReturnAddress()) == t7::exe_base() + kHudRet && (g_active.load(std::memory_order_relaxed) || id >= 200))
		id = 0; // 200+ = our items (below): never a texture name of the fight HUD
	return g_find_gauge_orig(list, id);
}

void apply_now();
void install_items();
void load_index();
bool redirect(const wchar_t *name, wchar_t *out, size_t n);
std::vector<uint8_t> active_file(const char *suffix);
void install()
{
	static const uint8_t pro[] = { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20 };
	uint8_t *f = reinterpret_cast<uint8_t *>(t7::exe_base() + kFindGauge);
	uint8_t call[5] = {};
	const bool ok = !coex::cmp(f, pro, sizeof pro) && t7::safe_copy(call, t7::exe_base() + kHudRet - 5, 5) && call[0] == 0xE8 &&
		MH_CreateHook(f, reinterpret_cast<void *>(&find_gauge_hook), reinterpret_cast<void **>(&g_find_gauge_orig)) == MH_OK && MH_EnableHook(f) == MH_OK;
	logf(ok ? "lbar: lifebar items ready to equip" : "lbar: the lifebar lookup was not found - HUDs keep the equipped lifebar's frame");
	load_index();
	install_items();
	csf::g_find_redirect = &redirect;
	teamhud::g_dot_source = &active_file;
	const int sel = modes::get_int("lifebar", -1); // W7 Step A: the equipped item (t7ghost\progress.txt)
#ifndef T7_PUBLIC
	csf::g_hud_trace = true; // research build 2: from the game's start (the trace is dev only)
	const std::wstring ini = g_dir + L"t7ghost.ini";
	g_res = std::clamp(int(GetPrivateProfileIntW(L"debug", L"lifebar_files", 0, ini.c_str())), 0, 2); // dev F1 choice
	// (the timed self-test of the round message reload, [debug] gmsg_selftest, was removed 2026-12-14: rule 4 of the
	// save safeguards - no timer-driven tests)
#endif
	if (sel >= 0 && sel < kCount)
	{
		g_sel = sel;
		std::thread([] {
			const ULONGLONG t0 = GetTickCount64();
			while (!csf::g_platform.load() && GetTickCount64() - t0 < 120000)
				Sleep(20);
			// the 1080p / 1440p choice needs the screen's height (first Present); a HUD with one version does not wait
			const int s = g_sel.load();
			if (s >= 0 && s < kCount && kHuds[s].pak1440 && g_res.load() == 0)
				while (!g_screen_h.load() && GetTickCount64() - t0 < 30000)
					Sleep(20);
			logf("lbar: the saved choice is applied %llu ms after the mod's start", GetTickCount64() - t0);
			bool no = false;
			if (g_busy.compare_exchange_strong(no, true))
				apply_now(), g_busy = false;
		}).detach();
	}
}

bool want1440()
{
	const int r = g_res.load();
	return r == 2 || (r == 0 && g_screen_h.load() >= 1440);
}

// t7ghost\lifebars\lifebars.idx (made by tools/lifebar_store.py); once, at the start
void load_index()
{
	std::ifstream f(g_dir + L"lifebars\\lifebars.idx");
	if (!f)
		return void(logf("lbar: lifebars\\lifebars.idx missing - the lifebar items have no HUDs"));
	std::string line;
	Set *cur = nullptr;
	size_t files = 0;
	while (std::getline(f, line))
	{
		if (line.size() > 2 && line[0] == 'B' && line[1] == ' ')
		{
			unsigned long long n = 0, off = 0, sz = 0;
			if (sscanf_s(line.c_str() + 2, "%llu %llu %llu", &n, &off, &sz) == 3 && n == g_blob.size())
				g_blob.push_back({ off, uint32_t(sz) });
		}
		else if (line.size() > 2 && line[0] == 'Z' && line[1] == ' ') // option A: compressed (the game reads it, we do not)
		{
			if (size_t(atoll(line.c_str() + 2)) == g_blob.size())
				g_blob.push_back({ 0, 0 });
		}
		else if (line.size() > 2 && line[0] == 'P' && line[1] == ' ')
		{
			cur = nullptr;
			const std::wstring pak(line.begin() + 2, line.end());
			for (int i = 0; i < kCount; ++i)
				for (int k = 0; k < 2; ++k)
					if (const wchar_t *p = k ? kHuds[i].pak1440 : kHuds[i].pak; p && _wcsicmp(p, pak.c_str()) == 0)
						cur = &g_sets[i][k];
		}
		else if (cur)
		{
			const size_t sp = line.find(' ');
			if (sp == std::string::npos)
				continue;
			const int n = atoi(line.c_str());
			if (n < 0 || size_t(n) >= g_blob.size())
				continue;
			cur->files[std::wstring(line.begin() + sp + 1, line.end())] = n, ++files;
			if (line.find("/sw_ui_gamemessage/", sp) != std::string::npos)
				cur->msg = true;
		}
	}
	g_index_ok = !g_blob.empty();
	logf("lbar: store index read: %zu stored files, %zu HUD files", g_blob.size(), files);
}

// csf::find_hook, any thread: the stored file's name for a game file of the active HUD
bool redirect(const wchar_t *name, wchar_t *out, size_t n)
{
	const Set *cur = g_cur.load(std::memory_order_acquire);
	if (!cur || !name)
		return false;
	while (name[0] == L'.' && name[1] == L'.' && (name[2] == L'/' || name[2] == L'\\'))
		name += 3;
	wchar_t low[320];
	size_t i = 0;
	for (; name[i] && i + 1 < sizeof low / sizeof low[0]; ++i)
		low[i] = name[i] == L'\\' ? L'/' : wchar_t(towlower(name[i]));
	if (name[i])
		return false;
	low[i] = 0;
	if (wcsstr(low, L"/cus_gau_life/")) // W7 Step A: the menu thumbnails stay each item's own
		return false;
	const auto it = cur->files.find(std::wstring(low, i));
	if (it == cur->files.end())
		return false;
	swprintf_s(out, n, L"../../../TekkenGame/Content/T7G_LB/%d.uasset", it->second);
	return true;
}

// the bytes of a file of the active HUD whose path ends with `suffix` (team_hud.hpp: dots 6-8); empty = not in it
std::vector<uint8_t> active_file(const char *suffix)
{
	const Set *cur = g_cur.load();
	if (!cur)
	{
		std::shared_ptr<const AItem> a;
		int k = 0;
		{
			std::lock_guard ak(g_amx);
			a = g_acur, k = g_acur_k;
		}
		if (!a || !g_active.load())
			return {};
		std::string suf;
		for (const char *c = suffix; *c; ++c)
			suf += char(tolower(static_cast<unsigned char>(*c)));
		for (const auto &[rel, f] : a->files[k])
			if (rel.size() >= suf.size() && rel.compare(rel.size() - suf.size(), suf.size(), suf) == 0)
			{
				std::vector<uint8_t> d;
				std::string err;
				return stlay::read_entry(csf::lp(f.pak), f.off, d, err) ? d : std::vector<uint8_t>{};
			}
		return {};
	}
	std::wstring suf;
	for (const char *c = suffix; *c; ++c)
		suf += wchar_t(tolower(static_cast<unsigned char>(*c)));
	for (const auto &[path, n] : cur->files)
		if (path.size() >= suf.size() && path.compare(path.size() - suf.size(), suf.size(), suf) == 0)
		{
			if (!g_blob[n].second)
				return {}; // compressed in the store (the tool keeps the dot images uncompressed)
			std::vector<uint8_t> d(g_blob[n].second);
			FILE *fp = _wfopen((g_dir + L"lifebars\\lifebars.pak").c_str(), L"rb");
			if (!fp)
				return {};
			_fseeki64(fp, int64_t(g_blob[n].first), SEEK_SET);
			const bool ok = fread(d.data(), 1, d.size(), fp) == d.size();
			fclose(fp);
			return ok ? d : std::vector<uint8_t>{};
		}
	return {};
}

void set_active(const Set *s, bool addon = false)
{
	g_cur.store(s, std::memory_order_release);
	g_active = s != nullptr || addon;
	++g_gen;
	++teamhud::g_dot_gen;
}

// the choice takes effect (mounting the store first if needed); a worker thread
void apply_now()
{
	std::lock_guard lk(g_mx);
	const int sel = g_sel.load();
	if (sel >= kCount) // an add-on lifebar
	{
		std::shared_ptr<const AItem> a;
		{
			std::lock_guard ak(g_amx);
			if (sel - kCount < int(g_aitems.size()))
				a = g_aitems[size_t(sel - kCount)];
		}
		if (!a)
			return void((g_sel = -1, set_active(nullptr), addons::set_lifebar_paks({}), g_status = "the game's own HUD",
				logf("lbar: the chosen add-on lifebar is gone - the game's own HUD")));
		const int k = (want1440() && !a->paks[1].empty()) || a->paks[0].empty() ? 1 : 0;
		{
			std::lock_guard ak(g_amx);
			g_acur = a, g_acur_k = k;
		}
		addons::set_lifebar_paks(a->paks[k]);
		set_active(nullptr, true);
		if (const int owner = a->msg[k] ? 1000 + sel : -1; owner != g_msg_owner)
			g_msg_owner = owner, gmsg::request();
		const bool two = !a->paks[0].empty() && !a->paks[1].empty();
		g_status = a->name + " (add-on" + (two ? (k ? ", 1440p files)" : ", 1080p files)") : ")") + " - lifebar from the next load";
		logf("lbar: add-on lifebar %s chosen (%zu pak file(s)%s, screen height %d) - from the next load", a->name.c_str(),
			a->paks[k].size(), two ? (k ? ", 1440p" : ", 1080p") : "", g_screen_h.load());
		return;
	}
	{
		std::lock_guard ak(g_amx);
		g_acur.reset();
	}
	addons::set_lifebar_paks({});
	if (sel < 0)
	{
		set_active(nullptr);
		if (g_msg_owner != -1)
			g_msg_owner = -1, gmsg::request();
		g_status = "the game's own HUD";
		logf("lbar: the game's own HUD from the next load");
		return;
	}
	const Hud &h = kHuds[sel];
	if (!g_index_ok)
		return void(g_status = "lifebars\\lifebars.idx missing or unreadable");
	if (g_store == -2)
	{
		const std::wstring path = g_dir + L"lifebars\\lifebars.pak";
		std::lock_guard mk(csf::g_mount_mx);
		const uintptr_t self = csf::g_platform.load();
		const int before = csf::g_nlive.load();
		g_store = GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES && self &&
			csf::mount_live(self, path, kOrder, L"addon:lifebar-store", "lifebar store") && csf::g_nlive.load() > before ? before : -1;
		if (g_store >= 0)
			csf::g_live[g_store].active = true; // its own paths only: nothing of the game's is ever answered from it
	}
	if (g_store < 0)
		return void((g_status = "lifebars\\lifebars.pak missing or not mounted", logf("lbar: the store pak is missing or could not be mounted")));
	const int k = want1440() && h.pak1440 ? 1 : 0;
	const Set &set = g_sets[sel][k];
	if (set.files.empty())
		return void((g_status = std::string(h.name) + ": not in the store index", logf("lbar: %s is not in the store index", h.name)));
	set_active(&set);
	if (const int owner = set.msg ? sel : -1; owner != g_msg_owner)
		g_msg_owner = owner, gmsg::request();
	g_status = std::string(h.name) + (h.pak1440 ? (k ? " (1440p files)" : " (1080p files)") : " (one version)") + " - lifebar from the next load";
	logf("lbar: %s chosen (%ls, %zu files, screen height %d) - from the next load", h.name, k ? h.pak1440 : h.pak, set.files.size(), g_screen_h.load());
}

// the choice is kept in t7ghost\progress.txt (lifebar=n, W7 Step A; research build 2 had [debug] lifebar_test in the
// ini) and the dev build's 1080p / 1440p setting in t7ghost.ini ([debug] lifebar_files; public = by the screen);
// applied again at the
// game's start, as soon as the pak system is seen - the round messages' movie (SW_UI_GameMessage) is loaded once, early,
// and not again for a fight
void save()
{
	const int s = g_sel.load();
	std::string akey;
	{
		std::lock_guard ak(g_amx);
		if (s >= kCount && s - kCount < int(g_aitems.size()))
			akey = csf::narrow(g_aitems[size_t(s - kCount)]->key);
		else if (s == -1)
			akey = csf::narrow(g_pending_key); // not seen yet (the add-on scan runs): kept
	}
	if (const int v = s < kCount ? s : -1; modes::get_int("lifebar", -1) != v)
		modes::set_int("lifebar", v);
	if (modes::get_str("lifebar_addon") != akey)
		modes::set_str("lifebar_addon", akey);
#ifndef T7_PUBLIC
	WritePrivateProfileStringW(L"debug", L"lifebar_files", std::to_wstring(g_res.load()).c_str(), (g_dir + L"t7ghost.ini").c_str());
#endif
}

void apply()
{
	save();
	bool no = false;
	if (g_busy.compare_exchange_strong(no, true))
		std::thread([] {
			for (int want = g_sel.load();; want = g_sel.load()) // a change made meanwhile is applied too
			{
				apply_now();
				if (g_sel.load() == want)
					break;
			}
			g_busy = false;
		}).detach();
}

std::string status()
{
	std::lock_guard lk(g_mx);
	return g_status;
}

// ================================================================ W7 Step A: the lifebars as Player Customization items
// (author 2026-12-13): at the bottom of Player Customization > Lifebar, hidden until unlocked; equipping one = that HUD
// for the whole screen, also online. How:
//  - the list: customize_gauge_tex_list ([0x34CE868], records of 0x30, the research notes 15.4) gets records for ALL our items and
//    all add-on places, at its end, while the game loads it: right before the list's finish function (0x3230B0). The
//    game takes its reference checksum after that (the research notes 15.14), so the list is never touched again: until 2026-12-15
//    it was swapped when the page was built, and the next purchase would have closed the game. Which of them are SHOWN
//    (owned / installed now) is decided in the page's own entry table (0x504450 hook, one entry at a time).
//  - the pictures: t7ghost\lifebars\items\thumbs\<n>.png (the menu thumbnail) and preview\<n>.png (the page's big
//    frame), put into renamed copies of the game's own default-lifebar textures, made here at run time (no game file
//    is shipped) -> t7ghost\lifebars\items.pak, mounted live.
//  - the name: the game's text lookup (csf::text_hook) answers "t7g_lb_<n>" with the display name.
//  - the save: the game's save and the player data keep the game's lifebar that was equipped before (0x2B1B10 hook =
//    the save; 0x4FF5F0 hook = the player data, when the page is left); our choice is "lifebar=n" in progress.txt. The
//    page is shown our item as the equipped one (0x2B1530 / 0x506C60 hooks). So removing the mod leaves a clean save,
//    and neither the fight HUD nor online data ever see an id the game does not know.
constexpr int kBase = 200;
// the place of each item in the menu (author 2026-12-13): T7 Vanilla, S1, S2, S3, T1, T2, T3, TTT, T4, T5, T5DR, T6,
// TTT2, T Revolution, T Mobile, Rainbow, Lightning, Vaporwave - indexed by item n (kHuds order)
constexpr int kMenuRank[] = { 0, 1, 2, 3, 15, 5, 16, 8, 14, 17, 7, 12, 13, 9, 10, 4, 6, 11 };
static_assert(sizeof kMenuRank / sizeof kMenuRank[0] == kCount);
constexpr uintptr_t kGaugeList = 0x34CE868, kBuildPage = 0x5020E0, kSavedGauge = 0x2B1530, kSaveGauge = 0x2B1B10,
	kShowChoice = 0x506C60, kLeavePage = 0x4FF5F0, kPlayerRec = 0x3D66B0, kPreview = 0x5067C0, kSetVisible = 0x458AD0;
std::atomic<int> g_owned{ 0 };    // bit n = item n unlocked (progress.txt lifebars_owned)
std::atomic<int> g_items_shown{ -1 }; // items on the page (set when it is built; -1 = not built yet)
int g_page_owned = 0;                 // game thread: g_owned when the page was built
std::atomic<int> g_items_state{ 0 };  // items.pak: 0 not yet, 1 being made, 2 mounted, -1 failed
std::atomic<int> g_na_listed{ 0 };    // add-on items on the page
bool g_list_in = false;               // our records are in the game's list (since it was loaded)
int g_list_game = 0;                  // the game's own records in it (ours follow)
char g_key[kCount][16];     // "t7g_lb_<n>" (the records point at these: never freed)
char g_tex[kCount][3][48];  // HUD_GAU_LIFE_2NN, ..._BACK_NORMAL_L_2NN, ..._FRAME_NORMAL_L_2NN

// W7 Step B: our unlock windows (show_windows below). The game's lifebar window writes "<name>\n(<unlock_msg_008>)"
// with a format literal of its own (one per site, each used by that site only - checked over the whole .text):
// while one of OUR windows asks for unlock_msg_008 the literal reads "%s%s" and the line is "", so the whole text is
// ours (author 2026-12-13: "Special Skin: MICHELLE (for Julia)", "New Character: ALEX"; lifebars "<name>\n(Health
// Gauge - Equip it in Player Customization)"); for the game's own windows the literal is put back at the same moment.
constexpr uintptr_t kFmtLit[2] = { 0x285FBD8, 0x285FCD8 }; // "%s\n(%s)" at 0x54186A / 0x541A89 (8 bytes each)
constexpr uintptr_t kPathLit = 0x285FFE0;                  // "%s/CUS_GAU_LIFE/%s.%s" (0x543B25), 24 bytes to the next
constexpr int kMaxW = 8;
std::atomic<bool> g_our_windows{ false }; // our unlock windows are queued / up (show_windows .. notices done)
bool g_title_char = false;                // game thread: our series is new characters -> the game's "Character Unlocked"
char g_wkey[kMaxW][16];                   // "t7g_w_<i>" - the name keys of the series' windows
std::string g_wtext[kMaxW];               // their texts (game thread; not changed while a series is up)
// a literal of the exe, rewritten in place: true when it now reads `want` (its bytes are checked against `orig` /
// `want` first - anything else = not this game version: left alone)
bool set_lit(uintptr_t rva, const char *orig, const char *want, size_t room)
{
	char *p = reinterpret_cast<char *>(t7::exe_base() + rva);
	const size_t lo = strlen(orig) + 1, lw = strlen(want) + 1;
	if (lw > room || lo > room)
		return false;
	char cur[32] = {};
	if (!t7::safe_copy(cur, uintptr_t(p), room))
		return false;
	if (memcmp(cur, want, lw) == 0)
		return true;
	if (memcmp(cur, orig, lo) != 0 && memcmp(cur, "%s%s", 5) != 0 && memcmp(cur, "%s/HUD_CH_ICON_L/%s.%s", 23) != 0)
		return false;
	DWORD old = 0;
	if (!VirtualProtect(p, room, PAGE_EXECUTE_READWRITE, &old))
		return false;
	memset(p, 0, room == 24 ? 24 : lo > lw ? lo : lw);
	memcpy(p, want, lw);
	VirtualProtect(p, room, old, &old);
	return true;
}
const char *text_for(const char *key)
{
	if (key[0] == 'u')
	{
		const bool ours = g_our_windows.load() && notices::g_showing;
		if (strcmp(key, "unlock_msg_008") == 0) // just before the window's text is formatted
		{
			for (uintptr_t a : kFmtLit)
				set_lit(a, "%s\n(%s)", ours ? "%s%s" : "%s\n(%s)", 8);
			return ours ? "" : nullptr;
		}
		if (strcmp(key, "unlock_msg_003") == 0) // the title: "\1<key>" = the game's own text of that key
			return ours && g_title_char ? "\1unlock_msg_002" : nullptr;
		return nullptr;
	}
	if (strncmp(key, "t7g_w_", 6) == 0)
	{
		const int k = atoi(key + 6);
		return k >= 0 && k < kMaxW && !g_wtext[k].empty() ? g_wtext[k].c_str() : nullptr;
	}
	if (strncmp(key, "t7g_lba_", 8) == 0)
	{
		const int k = atoi(key + 8);
		return k >= 0 && k < g_na.load() ? g_aname[k] : nullptr;
	}
	if (strncmp(key, "t7g_lb_", 7) != 0)
		return nullptr;
	const int n = atoi(key + 7);
	return n >= 0 && n < kCount ? kHuds[n].name : nullptr;
}

// while the game loads its lists, right before this list's finish function (which turns the text offsets into pointers)
constexpr uintptr_t kFinishGauges = 0x3230B0, kAppend = 0x504450, kAppendRet = 0x503899, kUnlockedAt = 0x322FE0, kNewProfileRet = 0x2B16DF;
void add_records(uintptr_t self)
{
	uint64_t live = 0;
	uint16_t n = 0;
	uint8_t done = 1;
	const uintptr_t field = csf::image_field(self);
	if (!field || !t7::rd(field, live) || !live || !t7::rd(uintptr_t(live) + 8, n) || !t7::rd(uintptr_t(live) + 0xA, done))
		return void(logf("lbar: the lifebar list could not be read while loading - no lifebar items"));
	if (done)
		return void(g_list_in ? (void)0 : (void)logf("lbar: the lifebar list was already finished - no lifebar items"));
	const size_t ours = kCount + kMaxA, recs = n + ours;
	if (n == 0 || recs > 300) // a profile has 301 places per list, by position (0x2B1570)
		return void(logf("lbar: the lifebar list has %u records - no lifebar items", unsigned(n)));
	uint8_t *buf = new uint8_t[0x10 + recs * 0x30](); // never freed (8 KB, once)
	if (!t7::safe_copy(buf, uintptr_t(live), 0x10 + size_t(n) * 0x30))
		return void((delete[] buf, logf("lbar: the lifebar list could not be read - no lifebar items")));
	auto rec = [&](size_t i) { return buf + 0x10 + i * 0x30; };
	// the texts stay where the game loaded them: every offset (from the image's start) is moved by (the game's image - ours)
	const uint64_t move = uint64_t(live) - uintptr_t(buf);
	auto add = [&](uint8_t *q) { uint64_t v; memcpy(&v, q, 8), v += move, memcpy(q, &v, 8); };
	add(buf);
	// the page sorts its entries by the record's +2 word (comparator 0x4FFF50; its only reader is the page build 0x50386F):
	// the default lifebar has 0, the game's others 1..94. Add-on lifebars (author 2026-12-13) go right after the default,
	// then ours in the author's order, then the game's others.
	for (size_t r = 0; r < n; ++r)
	{
		for (int o : { 0x10, 0x18, 0x20, 0x28 })
			add(rec(r) + o);
		uint16_t o = 0;
		memcpy(&o, rec(r) + 2, 2);
		if (r && o)
			o = uint16_t(std::min<int>(0xFFFF, o + kCount + kMaxA)), memcpy(rec(r) + 2, &o, 2);
	}
	for (size_t k = 0; k < ours; ++k)
	{
		const int i = int(k) < kCount ? int(k) : -1, a = int(k) - kCount; // i = our lifebar, else add-on place a
		uint8_t *r = rec(n + k);
		memcpy(r, rec(0), 0x30); // the default lifebar's record
		const uint16_t id = uint16_t(kBase + k), none = 0xFFFF, order = uint16_t(i >= 0 ? 1 + kMaxA + kMenuRank[i] : 1 + a);
		const uint32_t price = 0;
		memcpy(r, &id, 2), memcpy(r + 2, &order, 2), memcpy(r + 4, &price, 4), r[8] = 0, memcpy(r + 0xA, &none, 2);
		const char *texts[4] = { i >= 0 ? g_key[i] : g_akey[a], i >= 0 ? g_tex[i][0] : g_atex[a][0], i >= 0 ? g_tex[i][1] : g_atex[a][1],
			i >= 0 ? g_tex[i][2] : g_atex[a][2] };
		for (int t = 0; t < 4; ++t)
		{
			const uint64_t v = uintptr_t(texts[t]) - uintptr_t(buf);
			memcpy(r + 0x10 + t * 8, &v, 8);
		}
	}
	const uint16_t cnt = uint16_t(recs);
	memcpy(buf + 8, &cnt, 2);
	*reinterpret_cast<volatile uint64_t *>(field) = uintptr_t(buf);
	g_list_in = true, g_list_game = n;
	logf("lbar: lifebar list: %d lifebar + %d add-on places put in while the game loads it, %u -> %u records", kCount, kMaxA, unsigned(n), unsigned(cnt));
}
void(__fastcall *g_finish_orig)(uintptr_t) = nullptr;
void __fastcall finish_hook(uintptr_t self)
{
	uint64_t obj = 0;
	if (t7::rd(t7::exe_base() + kGaugeList, obj) && uintptr_t(obj) == self)
		add_records(self);
	g_finish_orig(self);
}
// the page adds its entries one by one (the count at table - 8 is raised just before): ours that are not owned / not
// installed are left out here - the page's own table, not the game's list
uintptr_t(__fastcall *g_append_orig)(uintptr_t, uintptr_t) = nullptr;
uintptr_t __fastcall append_hook(uintptr_t table, uintptr_t entry)
{
	if (uintptr_t(_ReturnAddress()) - t7::exe_base() == kAppendRet)
	{
		const int k = int(*reinterpret_cast<const uint32_t *>(entry)) - kBase;
		if (k >= 0 && k < kCount + kMaxA && (k < kCount ? !(g_page_owned >> k & 1) : k - kCount >= g_na_listed.load()))
			return --*reinterpret_cast<int32_t *>(table - 8), 0;
	}
	return g_append_orig(table, entry);
}
// a NEW profile notes for each place of the list whether it is free (0x2B1570): ours = what an unused place has, so that
// no save ever holds a trace of them
uint8_t(__fastcall *g_unlocked_orig)(uintptr_t, uint32_t) = nullptr;
uint8_t __fastcall unlocked_hook(uintptr_t list, uint32_t index)
{
	if (g_list_in && int(index) >= g_list_game && uintptr_t(_ReturnAddress()) - t7::exe_base() == kNewProfileRet)
		return 0;
	return g_unlocked_orig(list, index);
}

// as early as the mod can (before the game loads its lists): the names the records point at, the three hooks above
void install_early()
{
	for (int i = 0; i < kCount; ++i)
	{
		sprintf_s(g_key[i], "t7g_lb_%d", i);
		sprintf_s(g_tex[i][0], "HUD_GAU_LIFE_%03d", kBase + i);
		sprintf_s(g_tex[i][1], "HUD_GAU_LIFE_BACK_NORMAL_L_%03d", kBase + i);
		sprintf_s(g_tex[i][2], "HUD_GAU_LIFE_FRAME_NORMAL_L_%03d", kBase + i);
	}
	for (int k = 0; k < kMaxA; ++k)
	{
		sprintf_s(g_akey[k], "t7g_lba_%d", k);
		sprintf_s(g_atex[k][0], "HUD_GAU_LIFE_%03d", kBase + kCount + k);
		sprintf_s(g_atex[k][1], "HUD_GAU_LIFE_BACK_NORMAL_L_%03d", kBase + kCount + k);
		sprintf_s(g_atex[k][2], "HUD_GAU_LIFE_FRAME_NORMAL_L_%03d", kBase + kCount + k);
	}
	struct H { uintptr_t at; std::vector<uint8_t> pro; void *hook; void **orig; const char *what; };
	const H hs[] = { // the list hook last: nothing goes into the list without the other two
		{ kAppend, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0x48, 0x8B, 0xFA }, (void *)&append_hook, (void **)&g_append_orig, "page entry" },
		{ kUnlockedAt, { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x63, 0xDA, 0x33, 0xD2 }, (void *)&unlocked_hook, (void **)&g_unlocked_orig, "free check" },
		{ kFinishGauges, { 0x48, 0x83, 0xEC, 0x28, 0x33, 0xD2, 0xE8 }, (void *)&finish_hook, (void **)&g_finish_orig, "list finish" },
	};
	for (const H &h : hs)
	{
		void *f = reinterpret_cast<void *>(t7::exe_base() + h.at);
		if (coex::cmp(f, h.pro.data(), h.pro.size()) != 0 || MH_CreateHook(f, h.hook, h.orig) != MH_OK || MH_EnableHook(f) != MH_OK)
			return void(logf("lbar: the %s function was not found - no lifebar items", h.what));
	}
	logf("lbar: lifebar list hook on");
}

// the game's default-lifebar textures the item pictures are renamed copies of: [0] the menu thumbnail (300 x 48), [1] the
// BACK (796 x 124, renamed only), [2] the FRAME (796 x 124, the page's big preview). csf::g_artwork_mx held.
struct Tmpl { const char *base; UINT W, H; const wchar_t *dir; };
const Tmpl kTmpl[3] = { { "HUD_GAU_LIFE", 300, 48, L"thumbs" }, { "HUD_GAU_LIFE_BACK_NORMAL_L", 796, 124, nullptr },
	{ "HUD_GAU_LIFE_FRAME_NORMAL_L", 796, 124, L"preview" } };
bool read_templates(std::vector<uint8_t> tmpl[3], std::string dir[3])
{
	const std::map<std::string, csf::PakFile> &ix = csf::vanilla_ui();
	for (int k = 0; k < 3; ++k)
	{
		std::string rel = std::string("ui_common/texture2d/replaceimages/") + (k ? kTmpl[k].base : "CUS_GAU_LIFE") + "/" + kTmpl[k].base + "_000.uasset";
		for (char &c : rel)
			c = char(tolower(c));
		const auto it = ix.find(rel);
		if (it == ix.end() || !csf::read_pak_file(it->second, tmpl[k]))
			return logf("lbar: the game's lifebar picture %s could not be read - no item pictures", kTmpl[k].base), false;
		dir[k] = it->second.name; // the path as the game's own pak has it
		if (dir[k].rfind("../../../", 0) == 0)
			dir[k].erase(0, 9);
		dir[k] = dir[k].substr(0, dir[k].find_last_of('/') + 1);
	}
	return true;
}

// worker thread: t7ghost\lifebars\items.pak (the items' menu pictures) made and mounted
void make_items()
{
	const ULONGLONG t0 = GetTickCount64();
	while (!csf::g_platform.load() && GetTickCount64() - t0 < 120000)
		Sleep(100);
	std::vector<std::pair<std::string, std::vector<uint8_t>>> files;
	std::string why;
	int pictures = 0;
	{
		std::lock_guard aw(csf::g_artwork_mx);
		std::vector<uint8_t> tmpls[3];
		std::string dirs[3];
		if (!read_templates(tmpls, dirs))
			return void(g_items_state = -1);
		const Tmpl *tt = kTmpl;
		for (int k = 0; k < 3; ++k)
		{
			const std::vector<uint8_t> &tmpl = tmpls[k];
			const std::string &dir = dirs[k];
			for (int i = 0; i < kCount; ++i)
			{
				std::vector<uint8_t> f = tmpl, px;
				if (!csf::rename_asset(f, tt[k].base, kBase + i, true, why))
					return void((logf("lbar: item picture %s %d not made (%s)", tt[k].base, i, why.c_str()), g_items_state = -1));
				if (tt[k].dir)
				{
					const std::wstring png = g_dir + L"lifebars\\items\\" + tt[k].dir + L"\\" + std::to_wstring(i) + L".png";
					if (csf::load_image(png, tt[k].W, tt[k].H, px, false) && px.size() >= size_t(tt[k].W) * tt[k].H * 4 &&
						csf::put_picture(f, px, tt[k].W, tt[k].H, why))
						++pictures;
					else
						logf("lbar: item %d: %ls\\%d.png missing or unusable (%s) - the game's default picture", i, tt[k].dir, i, why.c_str());
				}
				files.push_back({ dir + g_tex[i][k] + ".uasset", std::move(f) });
			}
		}
	}
	const std::wstring path = g_dir + L"lifebars\\items.pak";
	if (!csf::write_pak(path, files))
		return void((logf("lbar: lifebars\\items.pak could not be written"), g_items_state = -1));
	{
		std::lock_guard mk(csf::g_mount_mx);
		const uintptr_t self = csf::g_platform.load();
		const int before = csf::g_nlive.load();
		if (!(self && csf::mount_live(self, path, kOrder + 1, L"addon:lifebar-items", "lifebar item pictures") && csf::g_nlive.load() > before))
			return void((logf("lbar: lifebars\\items.pak could not be loaded into the game"), g_items_state = -1));
		csf::g_live[before].active = true; // its own names only (..._2NN)
	}
	g_items_state = 2;
	logf("lbar: item pictures made and mounted (%zu files, %d pictures, %llu ms)", files.size(), pictures, GetTickCount64() - t0);
}

// the item the page shows as equipped: the choice, if it is in the list
int shown_choice()
{
	const int s = g_sel.load();
	if (g_items_shown.load() <= 0)
		return -1;
	if (s >= kCount)
		return s - kCount < g_na_listed.load() ? s : -1;
	return s >= 0 && (g_owned.load() >> s & 1) ? s : -1;
}

using U4Fn = uintptr_t(__fastcall *)(uintptr_t, uintptr_t, uintptr_t, uintptr_t);
using SavedFn = uint32_t(__fastcall *)();
using SaveFn = void(__fastcall *)(uint32_t);
U4Fn g_build_orig = nullptr, g_show_orig = nullptr, g_leave_orig = nullptr, g_preview_orig = nullptr;
SavedFn g_saved_orig = nullptr;
SaveFn g_save_orig = nullptr;

uintptr_t __fastcall build_hook(uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d)
{
	// what the page shows this time (append_hook)
	const int na = g_list_in ? std::min(g_na.load(), kMaxA) : 0;
	g_page_owned = g_list_in ? g_owned.load() : 0, g_na_listed = na;
	int own = 0;
	for (int i = 0; i < kCount; ++i)
		own += g_page_owned >> i & 1;
	g_items_shown = own + na;
	logf("lbar: lifebar page: %d of our lifebars + %d add-on lifebar(s) shown%s", own, na, g_items_state.load() == 2 ? "" : " (their pictures are not ready yet)");
	return g_build_orig(a, b, c, d);
}
// the save's lifebar (one caller: the page's set-up, 0x504E7C)
uint32_t __fastcall saved_hook()
{
	const int s = shown_choice();
	return s >= 0 ? uint32_t(kBase + s) : g_saved_orig();
}
// the page's confirm (0x4FF7B9): an item of ours -> our choice, the save keeps the game's lifebar it had
void __fastcall save_hook(uint32_t id)
{
	{
		std::lock_guard ak(g_amx);
		g_pending_key.clear(); // a choice made: the saved add-on one is replaced
	}
	if (id >= uint32_t(kBase) && id < uint32_t(kBase + kCount + g_na_listed.load()))
	{
		if (id >= uint32_t(kBase + kCount))
			logf("lbar: add-on lifebar %u (%s) equipped in Player Customization", id - kBase - kCount, g_aname[id - kBase - kCount]);
		else
			logf("lbar: item %u equipped in Player Customization", id - kBase);
		if (g_sel.load() != int(id) - kBase)
			g_sel = int(id) - kBase, apply();
		return g_save_orig(g_saved_orig());
	}
	if (g_sel.load() >= 0)
		logf("lbar: a lifebar of the game equipped in Player Customization - the game's own HUD"), g_sel = -1, apply();
	g_save_orig(id);
}
volatile uint32_t *pd_gauge() // the local player data's lifebar id (the research notes 15.4)
{
	const uintptr_t rec = reinterpret_cast<uintptr_t(__fastcall *)()>(t7::exe_base() + kPlayerRec)();
	uint32_t probe;
	return rec && t7::rd(rec + 0x20 + 0xDC, probe) ? reinterpret_cast<volatile uint32_t *>(rec + 0x20 + 0xDC) : nullptr;
}
// the page shows the player data's lifebar as the equipped one: ours for this call
uintptr_t __fastcall show_hook(uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d)
{
	const int s = shown_choice();
	volatile uint32_t *g = s >= 0 ? pd_gauge() : nullptr;
	if (!g)
		return g_show_orig(a, b, c, d);
	const uint32_t old = *g;
	*g = uint32_t(kBase + s);
	const uintptr_t r = g_show_orig(a, b, c, d);
	*g = old;
	return r;
}
// leaving the page (its confirm wrote our id into the player data): the game's lifebar back
uintptr_t __fastcall leave_hook(uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d)
{
	const uintptr_t r = g_leave_orig(a, b, c, d);
	if (volatile uint32_t *g = pd_gauge(); g && *g >= uint32_t(kBase))
	{
		const uint32_t real = g_saved_orig();
		logf("lbar: player data lifebar %u -> %u (the save's)", *g, real);
		*g = real;
	}
	return r;
}

// the page's big preview (0x5067C0(screen, lifebar id or -1 = the cursor's)) puts the item's BACK / FRAME textures into
// the movie; the movie draws its own bar fill over the frame (Preview_mc.HUD_mc.GAU_Life_Frame_L_mc.GAU_Life_green_L_mc
// + its mask, SW_UI_PlayerCustomize), placed for the game's frames. Our preview frames carry the item's own fill, so
// that fill is hidden while one of our items is previewed (author's test 2026-12-13: the game's fill covered the T4 one).
const char kPrevFill[] = "Preview_mc.HUD_mc.GAU_Life_Frame_L_mc.GAU_Life_green_L_mc";
const char kPrevMask[] = "Preview_mc.HUD_mc.GAU_Life_Frame_L_mc.GAU_Life_mask_green_L_mc";
uintptr_t __fastcall preview_hook(uintptr_t screen, uintptr_t id, uintptr_t c, uintptr_t d)
{
	const uintptr_t r = g_preview_orig(screen, id, c, d);
	int32_t want = int32_t(id), pos = 0, col = 0, cnt = 0;
	uint64_t arr = 0, movie = 0;
	if (want == -1 && t7::rd(screen + 0x708, pos) && t7::rd(screen + 0x710, col) && t7::rd(screen + 0x8C0, cnt) &&
		t7::rd(screen + 0x8C8, arr) && arr && pos + col * 2 >= 0 && pos + col * 2 < cnt)
		t7::rd(uintptr_t(arr) + size_t(pos + col * 2) * 0x58, want);
	if (t7::rd(screen + 0x20, movie) && movie)
	{
		const bool ours = want >= kBase && want < kBase + kCount + kMaxA;
		auto vis = reinterpret_cast<bool(__fastcall *)(uintptr_t, const char *, bool)>(t7::exe_base() + kSetVisible);
		vis(uintptr_t(movie), kPrevFill, !ours), vis(uintptr_t(movie), kPrevMask, !ours);
	}
	return r;
}

// The Tekken 6 lifebar's round dots (author 2026-12-13): Sonny4546's gauge movie leaves the game's dot places, which sit
// too close to the timer for its shorter bar - dot 1 should be a little inside where the bar's rounded end begins. The 5
// dot clips of each side are moved toward the portrait by one dot step (the game's dots are 40 movie px apart) when the
// movie is set up; dots 6-8 (team_hud.hpp) follow dots 4 / 5. Script changes keep a clip's place (the timeline no longer
// moves it). Only this lifebar.
constexpr int kT6 = 17;
constexpr double kT6DotShift = 40.0;
void gauge_cb(uintptr_t wrapper)
{
	const Set *cur = g_cur.load();
	if (!cur || (cur != &g_sets[kT6][0] && cur != &g_sets[kT6][1]))
		return;
	static uintptr_t last_mw = 0;
	uintptr_t mw = 0;
	if (!t7::rd(wrapper + 0x50, mw) || !mw || mw == last_mw)
		return;
	last_mw = mw;
	int moved = 0;
	for (int s = 0; s < 2; ++s)
		for (int i = 1; i <= 5; ++i)
		{
			char path[96];
			snprintf(path, sizeof path, "_root.GAU_Life_Frame_Area_%s_mc.RNDcounter_%s_%d_mc", s ? "R" : "L", s ? "R" : "L", i);
			hud::DisplayInfo di;
			if (!hud::clip_info(wrapper, path, di, 0))
				continue;
			hud::di_d(di, 0x00) += s ? kT6DotShift : -kT6DotShift;
			moved += hud::clip_info(wrapper, path, di, 0x01);
		}
	logf("lbar: Tekken 6 lifebar: %d round dot clips moved %.0f px toward the portraits", moved, kT6DotShift);
}

// ---- Lifebar Add-Ons: their menu pictures, made at run time as tools/lifebar_items.py makes ours: the add-on's lifebar
// frame (HUD_GAU_LIFE_FRAME_NORMAL_L_000), its bar fill (GAU_Life_green) drawn over it, each the game's own when the
// add-on has none. Pictures = premultiplied RGBA floats.
struct Pic { int w = 0, h = 0; std::vector<float> px; };
// a texture uasset's first mip (DXT1 / DXT5 / B8G8R8A8): the format's FString, w / h 16 bytes before it, the pixels 32
// bytes after it (as team_hud.hpp dxt5_srv)
bool decode_tex(const std::vector<uint8_t> &d, Pic &out)
{
	static const char *const fmts[] = { "PF_DXT1", "PF_DXT5", "PF_B8G8R8A8" };
	auto rd32 = [&](size_t o) { int32_t v; memcpy(&v, &d[o], 4); return v; };
	for (size_t k = d.size() >= 64 ? d.size() - 32 : 0; k > 20; --k)
		for (int f = 0; f < 3; ++f)
		{
			const size_t fl = strlen(fmts[f]) + 1;
			if (k + fl > d.size() || memcmp(&d[k], fmts[f], fl) != 0 || rd32(k - 4) != int32_t(fl))
				continue;
			const int32_t w = rd32(k - 16), h = rd32(k - 12);
			const size_t q = k + fl + 16;
			if (w <= 0 || h <= 0 || w > 4096 || h > 4096 || q + 16 > d.size())
				return false;
			const size_t bw = (size_t(w) + 3) / 4, bh = (size_t(h) + 3) / 4;
			const size_t need = f == 2 ? size_t(w) * h * 4 : bw * bh * (f == 1 ? 16 : 8);
			if (rd32(q + 4) < int32_t(need) || q + 16 + need > d.size())
				return false; // the pixels are not inline
			const uint8_t *s = &d[q + 16];
			out.w = w, out.h = h, out.px.assign(size_t(w) * h * 4, 0.f);
			auto put = [&](size_t x, size_t y, float r, float g, float b, float a) {
				if (x >= size_t(w) || y >= size_t(h))
					return;
				float *p = &out.px[(y * w + x) * 4];
				p[0] = r * a / 255.f, p[1] = g * a / 255.f, p[2] = b * a / 255.f, p[3] = a;
			};
			if (f == 2)
			{
				for (size_t i = 0; i < size_t(w) * h; ++i)
					put(i % w, i / w, s[i * 4 + 2], s[i * 4 + 1], s[i * 4], s[i * 4 + 3]);
				return true;
			}
			for (size_t by = 0; by < bh; ++by)
				for (size_t bx = 0; bx < bw; ++bx, s += f == 1 ? 16 : 8)
				{
					float al[16];
					const uint8_t *c = s;
					if (f == 1)
					{
						const int a0 = s[0], a1 = s[1];
						int ap[8] = { a0, a1 };
						for (int i = 1; i < 7; ++i)
							ap[i + 1] = a0 > a1 ? ((7 - i) * a0 + i * a1) / 7 : i < 5 ? ((5 - i) * a0 + i * a1) / 5 : i == 5 ? 0 : 255;
						uint64_t bits = 0;
						memcpy(&bits, s + 2, 6);
						for (int i = 0; i < 16; ++i)
							al[i] = float(ap[(bits >> (3 * i)) & 7]);
						c = s + 8;
					}
					uint16_t c0, c1;
					uint32_t idx;
					memcpy(&c0, c, 2), memcpy(&c1, c + 2, 2), memcpy(&idx, c + 4, 4);
					float pal[4][4];
					auto c565 = [](uint16_t v, float *o) { o[0] = ((v >> 11) & 31) * 255.f / 31, o[1] = ((v >> 5) & 63) * 255.f / 63, o[2] = (v & 31) * 255.f / 31, o[3] = 255; };
					c565(c0, pal[0]), c565(c1, pal[1]);
					const bool four = f == 1 || c0 > c1;
					for (int j = 0; j < 3; ++j)
						pal[2][j] = four ? (2 * pal[0][j] + pal[1][j]) / 3 : (pal[0][j] + pal[1][j]) / 2,
						pal[3][j] = four ? (pal[0][j] + 2 * pal[1][j]) / 3 : 0;
					pal[2][3] = 255, pal[3][3] = four ? 255.f : 0.f;
					for (int i = 0; i < 16; ++i)
					{
						const float *p = pal[(idx >> (2 * i)) & 3];
						put(bx * 4 + i % 4, by * 4 + i / 4, p[0], p[1], p[2], f == 1 ? al[i] : p[3]);
					}
				}
			return true;
		}
	return false;
}
// area average (premultiplied), as the tool's resize()
Pic resize(const Pic &s, int w, int h)
{
	Pic o;
	o.w = w, o.h = h, o.px.assign(size_t(w) * h * 4, 0.f);
	for (int y = 0; y < h; ++y)
	{
		const int y0 = y * s.h / h, y1 = std::max(int(std::ceil(double(y + 1) * s.h / h)), y0 + 1);
		for (int x = 0; x < w; ++x)
		{
			const int x0 = x * s.w / w, x1 = std::max(int(std::ceil(double(x + 1) * s.w / w)), x0 + 1);
			float acc[4] = {};
			int n = 0;
			for (int yy = y0; yy < std::min(y1, s.h); ++yy)
				for (int xx = x0; xx < std::min(x1, s.w); ++xx, ++n)
					for (int c = 0; c < 4; ++c)
						acc[c] += s.px[(size_t(yy) * s.w + xx) * 4 + c];
			for (int c = 0; c < 4 && n; ++c)
				o.px[(size_t(y) * w + x) * 4 + c] = acc[c] / n;
		}
	}
	return o;
}
void over(Pic &d, const Pic &s, int ox, int oy)
{
	for (int y = 0; y < s.h; ++y)
		for (int x = 0; x < s.w; ++x)
		{
			if (x + ox < 0 || y + oy < 0 || x + ox >= d.w || y + oy >= d.h)
				continue;
			const float *a = &s.px[(size_t(y) * s.w + x) * 4];
			float *b = &d.px[(size_t(y + oy) * d.w + x + ox) * 4];
			for (int c = 0; c < 4; ++c)
				b[c] = a[c] + b[c] * (1 - a[3] / 255.f);
		}
}
std::vector<uint8_t> to_bgra(const Pic &p)
{
	std::vector<uint8_t> o(size_t(p.w) * p.h * 4);
	for (size_t i = 0; i < size_t(p.w) * p.h; ++i)
	{
		const float *s = &p.px[i * 4];
		const float a = std::clamp(s[3], 0.f, 255.f), m = a > 0.001f ? 255.f / a : 0;
		o[i * 4 + 0] = uint8_t(std::clamp(s[2] * m + 0.5f, 0.f, 255.f));
		o[i * 4 + 1] = uint8_t(std::clamp(s[1] * m + 0.5f, 0.f, 255.f));
		o[i * 4 + 2] = uint8_t(std::clamp(s[0] * m + 0.5f, 0.f, 255.f));
		o[i * 4 + 3] = uint8_t(a + 0.5f);
	}
	return o;
}

const char kFrameRel[] = "ui_common/texture2d/replaceimages/hud_gau_life_frame_normal_l/hud_gau_life_frame_normal_l_000.uasset";
const char kFillRel[] = "ui_common/texture2d/replaceimages/hud_gau_life/gau_life_green.uasset";
std::mutex g_apic_mx;
int g_apic_n = 0, g_apic_live = -1; // g_apic_mx: files written this session; the mounted one (csf::g_live index)
// worker thread, after every new add-on list: lifebars\addon_items_<n>.pak (their pictures) made and mounted
void make_aitems()
{
	std::lock_guard pk(g_apic_mx);
	const int gen = g_agen.load();
	std::vector<std::shared_ptr<const AItem>> items;
	{
		std::lock_guard ak(g_amx);
		items = g_aitems;
	}
	if (items.empty())
		return;
	const ULONGLONG t0 = GetTickCount64();
	while (!csf::g_platform.load() && GetTickCount64() - t0 < 120000)
		Sleep(100);
	std::vector<std::pair<std::string, std::vector<uint8_t>>> files;
	std::string why;
	int own = 0;
	{
		std::lock_guard aw(csf::g_artwork_mx);
		std::vector<uint8_t> tmpls[3];
		std::string dirs[3];
		if (!read_templates(tmpls, dirs))
			return;
		const std::map<std::string, csf::PakFile> &ix = csf::vanilla_ui();
		auto game = [&](const char *rel, Pic &p) {
			const auto it = ix.find(rel);
			std::vector<uint8_t> d;
			return it != ix.end() && csf::read_pak_file(it->second, d) && decode_tex(d, p);
		};
		Pic gframe, gfill;
		if (!game(kFrameRel, gframe) || !game(kFillRel, gfill))
			return void(logf("lbar: the game's lifebar frame / fill could not be read - no add-on lifebar pictures"));
		for (size_t a = 0; a < items.size() && g_agen.load() == gen; ++a)
		{
			const AItem &it = *items[a];
			const int k = it.paks[0].empty() ? 1 : 0;
			auto mine = [&](const char *rel, Pic &p) {
				const auto f = it.files[k].find(rel);
				std::vector<uint8_t> d;
				std::string err;
				return f != it.files[k].end() && stlay::read_entry(csf::lp(f->second.pak), f->second.off, d, err) && decode_tex(d, p);
			};
			Pic frame, fill;
			const bool own_frame = mine(kFrameRel, frame), own_fill = mine(kFillRel, fill);
			own += own_frame || own_fill;
			Pic canvas;
			canvas.w = 796, canvas.h = 124, canvas.px.assign(size_t(796) * 124 * 4, 0.f);
			over(canvas, resize(own_frame ? frame : gframe, 796, 124), 0, 0);
			over(canvas, resize(own_fill ? fill : gfill, 752, 76), (796 - 752) / 2 + 4, (124 - 76) / 2 + 2); // the fill over the frame
			const std::vector<uint8_t> big = to_bgra(canvas), thumb = to_bgra(resize(canvas, 300, 48));
			logf("lbar: add-on lifebar %s: picture from %s frame + %s fill", it.name.c_str(), own_frame ? "its" : "the game's", own_fill ? "its" : "the game's");
			for (int t = 0; t < 3; ++t)
			{
				std::vector<uint8_t> f = tmpls[t];
				if (!csf::rename_asset(f, kTmpl[t].base, kBase + kCount + int(a), true, why))
					return void(logf("lbar: add-on lifebar picture %s %zu not made (%s)", kTmpl[t].base, a, why.c_str()));
				if (t != 1 && !csf::put_picture(f, t == 0 ? thumb : big, kTmpl[t].W, kTmpl[t].H, why))
					logf("lbar: add-on lifebar %zu: picture not put in (%s) - the game's default picture", a, why.c_str());
				files.push_back({ dirs[t] + g_atex[a][t] + ".uasset", std::move(f) });
			}
		}
	}
	if (g_agen.load() != gen)
		return; // a newer list: its own thread makes them
	const std::wstring path = g_dir + L"lifebars\\addon_items_" + std::to_wstring(g_apic_n++) + L".pak";
	if (!csf::write_pak(path, files))
		return void(logf("lbar: %ls could not be written", path.c_str()));
	std::lock_guard mk(csf::g_mount_mx);
	const uintptr_t self = csf::g_platform.load();
	const int before = csf::g_nlive.load();
	if (!(self && csf::mount_live(self, path, kOrder + 2, L"addon:lifebar-addon-items-" + std::to_wstring(g_apic_n), "add-on lifebar pictures") &&
		csf::g_nlive.load() > before))
		return void(logf("lbar: %ls could not be loaded into the game", path.c_str()));
	csf::g_live[before].active = true; // its own names only (..._2NN)
	if (g_apic_live >= 0)
		csf::g_live[g_apic_live].active = false;
	g_apic_live = before;
	logf("lbar: add-on lifebar pictures made and mounted (%zu add-on(s), %d with pictures of their own, %llu ms)", items.size(), own, GetTickCount64() - t0);
}

// the add-on list changed (addons.hpp: after a scan + mount, or a checkbox; no lock of theirs held)
void on_addons()
{
	std::vector<addons::LifebarAddon> list = addons::lifebar_addons();
	if (list.size() > size_t(kMaxA))
		logf("lbar: %zu add-on lifebars - only the first %d are listed", list.size(), kMaxA), list.resize(kMaxA);
	std::string sig;
	for (const addons::LifebarAddon &l : list)
	{
		sig += csf::narrow(l.key) + "|" + l.name;
		for (const std::wstring &p : l.paks)
			sig += "|" + csf::narrow(p);
		sig += "\n";
	}
	{
		std::lock_guard ak(g_amx);
		if (g_alist_seen && sig == g_asig)
			return;
	}
	std::vector<std::shared_ptr<const AItem>> items;
	for (const addons::LifebarAddon &l : list)
	{
		auto it = std::make_shared<AItem>();
		it->key = l.key, it->name = l.name;
		for (const std::wstring &p : l.paks)
		{
			std::wstring fn = p.substr(p.find_last_of(L"\\/") + 1);
			const int k = fn.find(L"1440") != std::wstring::npos ? 1 : 0;
			it->paks[k].push_back(p);
			csf::pak_index(p, [&](const std::string &n, uint64_t off, uint64_t, uint32_t) {
				const std::string r = csf::content_rel(n);
				if (r.empty())
					return;
				it->files[k][r] = { p, off }; // the later pak wins (A-Z, as their orders)
				if (r.find("/sw_ui_gamemessage/") != std::string::npos)
					it->msg[k] = true;
			});
		}
		items.push_back(std::move(it));
	}
	int new_sel = -2;
	bool forget = false;
	{
		std::lock_guard ak(g_amx);
		const int s = g_sel.load();
		const std::wstring cur = s >= kCount && s - kCount < int(g_aitems.size()) ? g_aitems[size_t(s - kCount)]->key : std::wstring();
		auto find = [&](const std::wstring &key) {
			for (size_t i = 0; i < items.size(); ++i)
				if (items[i]->key == key)
					return int(i);
			return -1;
		};
		g_aitems = items, g_asig = sig;
		for (size_t i = 0; i < items.size(); ++i)
		{
			std::string n = items[i]->name.substr(0, 120);
			while (n.size() < items[i]->name.size() && !n.empty() && (static_cast<unsigned char>(n.back()) & 0xC0) == 0x80)
				n.pop_back(); // not in the middle of a UTF-8 letter
			if (n.size() < items[i]->name.size() && !n.empty() && static_cast<unsigned char>(n.back()) >= 0xC0)
				n.pop_back();
			strcpy_s(g_aname[i], n.c_str());
		}
		g_na = int(items.size());
		if (!cur.empty())
			new_sel = find(cur) >= 0 ? kCount + find(cur) : -1;
		else if (!g_pending_key.empty())
		{
			if (const int i = find(g_pending_key); i >= 0)
				new_sel = kCount + i;
			else
				forget = true;
			g_pending_key.clear();
		}
		g_alist_seen = true;
	}
	++g_agen;
	logf("lbar: %zu add-on lifebar(s) listed in Player Customization", items.size());
	std::thread(make_aitems).detach();
	if (new_sel != -2)
		g_sel = new_sel, apply(); // the equipped one again (its place or its files may have changed), or the game's if it is gone
	else if (forget)
		logf("lbar: the saved add-on lifebar is not installed (or switched off) - the game's own HUD"), save();
}

// ================================================================ W7 Step B1: the game's own unlock window for our items
// The customization item window's handler 0x543A10(notice, ctx, id, kind) finds a lifebar by its UNLOCK id in the gauge
// list (0x322F70 name key, 0x322A50 index -> 0x322CF0 thumbnail name; record +0xA), loads "CUS_GAU_LIFE/<thumbnail>"
// and adds {texture, name, id} to the notice's lifebar vector (+0xC0); the window coroutine 0x540640 then shows one
// window per entry (picture sized by the texture, "<name>\n(<unlock_msg_008>)", OK) and waits for the confirm each time.
// Ours: an entry with a free id below 600 is queued (notices::show_raw - no unlock bit, nothing in the save), and
// for that id the three lookups answer with the item's name key and thumbnail during the call (the list itself is not
// touched: the research notes 15.14).
constexpr uintptr_t kNoticeItem = 0x543A10;
struct Pop { uint32_t id; const char *key; const char *thumb; bool face; }; // face: thumb = HUD_CH_ICON_L/<thumb>
std::vector<Pop> g_pops;              // game thread: the windows queued and not yet closed
const Pop *g_pop_now = nullptr;       // game thread: the one being handed to the game
constexpr uintptr_t kGaugeName = 0x322F70, kGaugeIndex = 0x322A50, kGaugeThumb = 0x322CF0, kThumbRet = 0x543B1E;
using LookFn = uintptr_t(__fastcall *)(uintptr_t, uintptr_t);
LookFn g_gname_orig = nullptr, g_gindex_orig = nullptr, g_gthumb_orig = nullptr;
uintptr_t __fastcall gname_hook(uintptr_t list, uintptr_t unlock) // name key by unlock id (only caller: 0x543AD7)
{
	return g_pop_now && uint32_t(unlock) == g_pop_now->id ? uintptr_t(g_pop_now->key) : g_gname_orig(list, unlock);
}
uintptr_t __fastcall gindex_hook(uintptr_t list, uintptr_t unlock) // index by unlock id (only caller: 0x543AF4)
{
	return g_pop_now && uint32_t(unlock) == g_pop_now->id ? 0 : g_gindex_orig(list, unlock);
}
uintptr_t __fastcall gthumb_hook(uintptr_t list, uintptr_t index) // thumbnail name by index (0x543B19 and the page)
{
	return g_pop_now && uintptr_t(_ReturnAddress()) - t7::exe_base() == kThumbRet ? uintptr_t(g_pop_now->thumb) : g_gthumb_orig(list, index);
}
using NoticeItemFn = void(__fastcall *)(uintptr_t, uintptr_t, uint32_t, uint32_t);
NoticeItemFn g_notice_item_orig = nullptr;
void __fastcall notice_item_hook(uintptr_t notice, uintptr_t ctx, uint32_t id, uint32_t kind)
{
	const Pop *p = nullptr;
	for (const Pop &q : g_pops)
		if (q.id == id)
			p = &q;
	if (!p)
		return g_notice_item_orig(notice, ctx, id, kind);
	g_pop_now = p;
	// a character's lifebar face (HUD_CH_ICON_L_<code>, 192 x 200 - the window sizes itself to the picture): the
	// picture path's literal names that folder for this one call
	const bool face = p->face && set_lit(kPathLit, "%s/CUS_GAU_LIFE/%s.%s", "%s/HUD_CH_ICON_L/%s.%s", 24);
	g_notice_item_orig(notice, ctx, id, kind);
	if (face)
		set_lit(kPathLit, "%s/CUS_GAU_LIFE/%s.%s", "%s/CUS_GAU_LIFE/%s.%s", 24);
	g_pop_now = nullptr;
	logf("lbar: unlock window for %s (%s%s) handed to the game", p->key, p->face ? "HUD_CH_ICON_L/" : "", p->thumb);
}
// game thread: a series of our unlock windows, one after another ("n/N"); text = the whole text under the picture,
// thumb = a CUS_GAU_LIFE picture or (face) a character's HUD_CH_ICON_L picture
struct Win { std::string text; std::string thumb; bool face = false; bool character = false; };
char g_wthumb[kMaxW][48];
bool show_windows(const std::vector<Win> &wins)
{
	// busy() closes an earlier series whose windows are gone; only a window that is really still up refuses a new one
	if (!g_notice_item_orig || notices::busy())
		return logf("lbar: unlock window(s) not queued - %s", g_notice_item_orig ? "an earlier one is still up" : "no hook"), false;
	g_our_windows = false;
	g_pops.clear(); // the windows of an earlier series are closed (notices::g_showing is off)
	std::vector<uint32_t> ids;
	uint32_t id = 599;
	bool chars = !wins.empty();
	for (size_t i = 0; i < wins.size() && i < kMaxW; ++i)
	{
		while (id > 0 && notices::pending_has(id))
			--id;
		if (!id)
			break;
		sprintf_s(g_wkey[i], "t7g_w_%zu", i);
		strncpy_s(g_wthumb[i], wins[i].thumb.c_str(), _TRUNCATE);
		g_wtext[i] = wins[i].text;
		chars = chars && wins[i].character;
		g_pops.push_back({ id, g_wkey[i], g_wthumb[i], wins[i].face }), ids.push_back(id--);
	}
	g_title_char = chars;
	if (ids.empty() || !notices::show_raw(ids, 6))
		return g_pops.clear(), g_our_windows = false, false;
	g_our_windows = true;
	return true;
}
// game thread: the unlock windows of these lifebar items (n = kHuds index), one after another
bool show_unlocks(const std::vector<int> &items)
{
	std::vector<Win> w;
	for (int n : items)
		if (n >= 0 && n < kCount)
			w.push_back({ std::string(kHuds[n].name) + "\n(Health Gauge - Equip it in Player Customization)", g_tex[n][0] });
	return show_windows(w);
}
// game thread, every frame (the timed self-tests were removed 2026-12-14 - they ran before the save was read)
void frame()
{
}

void set_owned(int mask)
{
	g_owned = mask;
	modes::set_int("lifebars_owned", mask);
	if (const int s = g_sel.load(); s >= 0 && s < kCount && !(mask >> s & 1))
		g_sel = -1, apply();
}

void install_items()
{
	// (author 2026-12-25) the counter drives the unlocks: tourney_rewards = n owns the lifebar items of rewards 1..n as well (a player may
	// edit progress.txt); the merged list is written back
	const int stored = modes::get_int("lifebars_owned", 0), owned = stored | unlk::owned_for(unlk::tourney_given());
	g_owned = owned;
	if (owned != stored)
		modes::set_int("lifebars_owned", owned), logf("lbar: lifebars_owned %d -> %d (tourney_rewards %d)", stored, owned, unlk::tourney_given());
	struct H { uintptr_t at; std::vector<uint8_t> pro; void *hook; void **orig; const char *what; };
	const H hs[] = {
		{ kBuildPage, { 0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57, 0x48, 0x8D, 0xAC, 0x24 }, (void *)&build_hook, (void **)&g_build_orig, "page build" },
		{ kSavedGauge, { 0x48, 0x8B, 0x05, 0x19, 0xCF, 0x21, 0x03, 0x8B, 0x80, 0x14, 0x17, 0x00, 0x00, 0xC3 }, (void *)&saved_hook, (void **)&g_saved_orig, "saved lifebar" },
		{ kSaveGauge, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20 }, (void *)&save_hook, (void **)&g_save_orig, "lifebar save" },
		{ kShowChoice, { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x70 }, (void *)&show_hook, (void **)&g_show_orig, "page choice" },
		{ kLeavePage, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18 }, (void *)&leave_hook, (void **)&g_leave_orig, "page leave" },
		{ kPreview, { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x81, 0xEC, 0xB0, 0x00, 0x00, 0x00 }, (void *)&preview_hook, (void **)&g_preview_orig, "page preview" },
		{ kNoticeItem, { 0x40, 0x55, 0x53, 0x56, 0x41, 0x54, 0x41, 0x56, 0x48, 0x8D, 0xAC, 0x24, 0xF0, 0xFE, 0xFF, 0xFF }, (void *)&notice_item_hook, (void **)&g_notice_item_orig, "unlock window" },
		{ kGaugeName, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0xF2 }, (void *)&gname_hook, (void **)&g_gname_orig, "lifebar name" },
		{ kGaugeIndex, { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0xFA }, (void *)&gindex_hook, (void **)&g_gindex_orig, "lifebar index" },
		{ kGaugeThumb, { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x63, 0xDA, 0x33, 0xD2 }, (void *)&gthumb_hook, (void **)&g_gthumb_orig, "lifebar thumbnail" },
	};
	bool ok = true;
	for (const H &h : hs)
		if (coex::cmp(reinterpret_cast<void *>(t7::exe_base() + h.at), h.pro.data(), h.pro.size()) != 0)
			ok = false, logf("lbar: items: unexpected code at the %s (0x%llX)", h.what, (unsigned long long)h.at);
	if (ok)
		for (const H &h : hs)
		{
			void *f = reinterpret_cast<void *>(t7::exe_base() + h.at);
			if (MH_CreateHook(f, h.hook, h.orig) != MH_OK || MH_EnableHook(f) != MH_OK)
				ok = false, logf("lbar: items: the %s hook failed", h.what);
		}
	if (!ok)
		return void(logf("lbar: lifebar items OFF"));
	csf::g_text_extra = &text_for;
	hud::g_gauge_cb = &gauge_cb;
	{
		std::lock_guard ak(g_amx);
		g_pending_key = addons::widen(modes::get_str("lifebar_addon"));
	}
	// the add-on pictures of earlier sessions (a new file per add-on list: a mounted pak cannot be rewritten)
	WIN32_FIND_DATAW fd;
	if (const HANDLE h = FindFirstFileW((g_dir + L"lifebars\\addon_items_*.pak").c_str(), &fd); h != INVALID_HANDLE_VALUE)
	{
		do
			DeleteFileW((g_dir + L"lifebars\\" + fd.cFileName).c_str());
		while (FindNextFileW(h, &fd));
		FindClose(h);
	}
	addons::g_lifebar_items = true;
	addons::g_lifebars_changed = &on_addons;
	std::thread(make_items).detach();
	int k = 0;
	for (int i = 0; i < kCount; ++i)
		k += g_owned.load() >> i & 1;
	logf("lbar: lifebar items ready (%d of %d owned)", k, kCount);
}
} // namespace lbar
