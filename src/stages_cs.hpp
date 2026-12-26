// v2.0 W4 step 4.1 (2026-12-03): Custom Stage Framework - the folder scan and the settings behind the F1 section.
// No game change yet (the redirect is step 4.2). Design: the author's (the project log 2026-11-30 .. 12-03, memory
// t7-stage-select-references): every stage mod replaces a vanilla stage (same file paths).
//  - Win64\Custom Stage Framework\: each top-level FOLDER = one stage (searched recursively for .pak files, name =
//    the folder's name); each loose .pak in the root = one stage (name = file name, a trailing "_P" removed).
//  - The stage pak of a folder = the pak(s) holding stage levels (Maps/stgNN_<sub>.umap); several -> the largest;
//    none decidable (unreadable index) -> the largest pak. Every OTHER pak of the folder is an add-on (author
//    2026-12-04, e.g. Forgotten Realm Vanilla + its colour-grading S_ForgottenV2_P.pak): mounted with it at a
//    higher priority (its files win over the stage pak's; between add-ons the alphabetically later one wins) and on /
//    off with it. A second pak with levels of ANOTHER stage = an orange warning (one stage per folder).
//  - The base stage = the level most of its Maps/stgNN_*.umap belong to (stgNN -> stage id via the game's own
//    Content\Binary\list\stage_list_console.bin, read only).
//  - Choice per stage: Custom Slot (default) / Replace <stage> / Disabled, saved in t7ghost.ini [custom_stages];
//    one Replace per base stage (choosing it switches the other one to Disabled); Custom Slots get slots 1..14
//    alphabetically, the rest "no free slot".
//  - ~Mods (searched recursively, read only) is checked for paks replacing the same stage -> a warning in F1.
// Pak index reader: UE4 pak v3 / v4 (T7 = UE 4.14), unencrypted index, read only.
#pragma once

#include <intrin.h>
#include "stillmovie.hpp" // W4 4.5: still-image Stage Select previews (pure functions, namespace stillmv)
#include "bc7enc.hpp"     // W5 5.10 C: BC7 blocks for the few pictures the game stores that way (pure, namespace bc7w)
#include "nametitle.hpp"  // W5 5.10 C: a character's name pictures from a name (pure, namespace nmpic)
#include "stagetitle.hpp" // W4 4.5d: generated Stage Select titles (pure functions, namespace sttitle)
#include <memory>
#include <d3d11.h>
#include <d3dcompiler.h> // a stage mod's BC7 pictures (stages_art.hpp decode_bc7)
#include "stagelayout.hpp" // W4 4.6: a stage's layout from its level files (pure functions, namespace stlay)
#include <random>
#include "stages_api.hpp" // W4 4.7: fight_slots / fight_stage for the fight code that comes before this file

namespace csf {

constexpr int kSlots = 14;
enum Choice { kCustomSlot = 0, kReplace = 1, kDisabled = 2 };

struct Mod
{
	std::wstring name;     // display name (folder / pak name)
	std::wstring key;      // ini key (name with = ; [ ] replaced)
	std::wstring dir;      // the stage folder ("" for a loose pak)
	std::wstring pak;      // the chosen stage pak (full path)
	std::vector<std::wstring> addons; // the folder's other paks (full paths, alphabetical by file name)
	std::string warning;   // shown in orange in F1 (e.g. levels of two stages in one folder)
	std::vector<std::wstring> other_files; // every other file of the folder (loose files for the redirect, 4.2)
	std::string level;     // "stg02" ("" = no stage data found)
	int stage_id = -1;     // vanilla stage id of the level (-1 unknown)
	std::string stage_name; // "Jungle Outpost (evening)"
	int umaps = 0;         // stage level files in the pak
	Choice choice = kCustomSlot;
	bool show_name = true; // 4.5e: as a Replace, the stage shows this mod's name (F1 checkbox, default on)
	int slot = 0;         // 1..14 for a Custom Slot, 0 = none ("no free slot" when choice == kCustomSlot)
	int custom_id = -1;    // the Custom Slot's own stage id (kSlotIds[slot - 1]), -1 = none
	std::vector<std::wstring> mods_conflicts; // ~Mods paks replacing the same level
	std::string note;      // why it is not usable, or other remarks
	int layout = 0;        // 4.6: stlay::Verdict of its layout against the stage it was made for (0 = not checked yet)
	std::string layout_why; // the first difference / why it could not be checked (log + dev line)
};

std::mutex g_mx;
std::vector<Mod> g_mods;      // guarded by g_mx
std::set<std::string> g_tilde_levels; // the levels ~Mods paks replace ("stg08" ...), from the last scan; guarded by g_mx (W6 6c)
std::wstring g_root;          // ...\Win64\Custom Stage Framework\ (guarded by g_mx)
bool g_root_exists = false;   // guarded by g_mx
std::atomic<bool> g_scanning{ false };
std::atomic<int> g_scan_count{ 0 };
std::atomic<bool> g_choice_changed{ false }; // a dropdown changed: the tick republishes (4.2)

std::wstring g_win64_override; // tests only (tests/csf_test.cpp): a stand-in Win64 folder

std::wstring win64_dir()
{
	if (!g_win64_override.empty())
		return g_win64_override;
	wchar_t p[MAX_PATH] = {};
	GetModuleFileNameW(nullptr, p, MAX_PATH);
	std::wstring s(p);
	return s.substr(0, s.find_last_of(L"\\/") + 1);
}

// long-path form for every file call (2026-12-03 test: deep stage folders passed 260 characters): the full path,
// ".." resolved, with the \\?\ prefix (\\?\UNC\ for network paths)
std::wstring lp(const std::wstring &path)
{
	if (path.rfind(L"\\\\?\\", 0) == 0)
		return path;
	const DWORD n = GetFullPathNameW(path.c_str(), 0, nullptr, nullptr);
	if (!n)
		return path;
	std::wstring full(n, L' ');
	full.resize(GetFullPathNameW(path.c_str(), n, full.data(), nullptr));
	if (full.rfind(L"\\\\", 0) == 0)
		return L"\\\\?\\UNC\\" + full.substr(2);
	return L"\\\\?\\" + full;
}

std::string narrow(const std::wstring &w)
{
	if (w.empty())
		return {};
	const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), int(w.size()), nullptr, 0, nullptr, nullptr);
	std::string s(size_t(n), '\0');
	WideCharToMultiByte(CP_UTF8, 0, w.c_str(), int(w.size()), s.data(), n, nullptr, nullptr);
	return s;
}

// ---------------------------------------------------------------- pak index (read only)
// Returns false when the file is not a readable v3 / v4 pak with a plain index. names = every entry, mount point
// prepended ("../../../TekkenGame/Content/Maps/stg02_geom.umap").
// every file of a pak: fn(mount + name, offset of its entry header, size, compression method)
template <class F> bool pak_index(const std::wstring &path, F &&fn)
{
	HANDLE f = CreateFileW(lp(path).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
	if (f == INVALID_HANDLE_VALUE)
		return false;
	LARGE_INTEGER size{};
	GetFileSizeEx(f, &size);
	auto read_at = [&](uint64_t off, void *dst, DWORD n) {
		LARGE_INTEGER li;
		li.QuadPart = LONGLONG(off);
		DWORD got = 0;
		return SetFilePointerEx(f, li, nullptr, FILE_BEGIN) && ReadFile(f, dst, n, &got, nullptr) && got == n;
	};
	bool ok = false;
	uint8_t foot[45] = {};
	if (size.QuadPart > 64 && read_at(uint64_t(size.QuadPart) - 45, foot, 45))
	{
		uint32_t magic = 0, ver = 0;
		uint64_t ioff = 0, isize = 0;
		memcpy(&magic, foot + 1, 4), memcpy(&ver, foot + 5, 4), memcpy(&ioff, foot + 9, 8), memcpy(&isize, foot + 17, 8);
		if (magic == 0x5A6F12E1 && foot[0] == 0 && (ver == 3 || ver == 4) && isize > 8 && isize < (256u << 20) &&
			ioff + isize <= uint64_t(size.QuadPart))
		{
			std::vector<uint8_t> ix(static_cast<size_t>(isize));
			if (read_at(ioff, ix.data(), DWORD(isize)))
			{
				size_t p = 0;
				auto fstr = [&](std::string &out) -> bool {
					if (p + 4 > ix.size())
						return false;
					int32_t len;
					memcpy(&len, &ix[p], 4), p += 4;
					if (len == 0)
						return out.clear(), true;
					if (len > 0)
					{
						if (p + size_t(len) > ix.size())
							return false;
						out.assign(reinterpret_cast<const char *>(&ix[p]), size_t(len)), p += size_t(len);
					}
					else
					{
						const size_t n = size_t(-int64_t(len));
						if (p + 2 * n > ix.size())
							return false;
						std::wstring w(reinterpret_cast<const wchar_t *>(&ix[p]), n);
						p += 2 * n;
						out = narrow(w);
					}
					while (!out.empty() && out.back() == '\0')
						out.pop_back();
					return true;
				};
				std::string mount;
				int32_t count = 0;
				if (fstr(mount) && p + 4 <= ix.size())
				{
					memcpy(&count, &ix[p], 4), p += 4;
					ok = count >= 0 && count < 1000000;
					for (int32_t i = 0; ok && i < count; ++i)
					{
						std::string nm;
						if (!fstr(nm) || p + 48 > ix.size())
						{
							ok = false;
							break;
						}
						uint32_t comp;
						uint64_t eoff = 0, esize = 0;
						memcpy(&comp, &ix[p + 24], 4), memcpy(&eoff, &ix[p], 8), memcpy(&esize, &ix[p + 8], 8);
						p += 48; // offset, size, uncompressed size, compression, SHA-1
						if (comp)
						{
							if (p + 4 > ix.size())
							{
								ok = false;
								break;
							}
							uint32_t nb;
							memcpy(&nb, &ix[p], 4);
							p += 4 + size_t(nb) * 16;
						}
						p += 5; // encrypted flag, compression block size
						if (p > ix.size())
						{
							ok = false;
							break;
						}
						fn(mount + nm, eoff, esize, comp);
					}
				}
			}
		}
	}
	CloseHandle(f);
	return ok;
}

bool pak_names(const std::wstring &path, std::vector<std::string> &names)
{
	return pak_index(path, [&](const std::string &n, uint64_t, uint64_t, uint32_t) { names.push_back(n); });
}

// stage levels in a pak: "stg02" -> number of Maps/stg02_<sub>.umap
std::map<std::string, int> pak_levels(const std::vector<std::string> &names)
{
	std::map<std::string, int> lv;
	for (const std::string &n : names)
	{
		const size_t m = n.rfind("/Maps/");
		if (m == std::string::npos)
			continue;
		const std::string f = n.substr(m + 6);
		if (f.find('/') != std::string::npos || f.size() < 10 || _strnicmp(f.c_str(), "stg", 3) != 0 ||
			_stricmp(f.c_str() + f.size() - 5, ".umap") != 0)
			continue;
		const size_t us = f.rfind('_');
		if (us == std::string::npos || us < 4)
			continue;
		std::string base = f.substr(0, us);
		for (char &c : base)
			c = char(tolower(c));
		++lv[base];
	}
	return lv;
}

// ---------------------------------------------------------------- vanilla stages (read only)
// level name -> stage id from the game's loose stage_list_console.bin (BNBin list: {u64 strings, u64 count}, records
// of 0x50 from 0x10: byte id, u64 level-name offset at +8); the first id that is a playable stage wins
std::map<std::string, int> vanilla_levels()
{
	std::map<std::string, int> m;
	const std::wstring path = win64_dir() + L"..\\..\\Content\\Binary\\list\\stage_list_console.bin";
	FILE *f = _wfopen(lp(path).c_str(), L"rb");
	if (!f)
		return m;
	std::vector<uint8_t> d;
	fseek(f, 0, SEEK_END), d.resize(size_t(ftell(f))), fseek(f, 0, SEEK_SET);
	const bool ok = fread(d.data(), 1, d.size(), f) == d.size();
	fclose(f);
	if (!ok || d.size() < 0x10)
		return m;
	uint64_t cnt = 0;
	memcpy(&cnt, &d[8], 8);
	auto playable = [](int id) {
		for (const gbm::StageEntry &e : gbm::kStageMenu)
			if (e.id == id)
				return true;
		return false;
	};
	for (uint64_t r = 0; r < cnt && 0x10 + (r + 1) * 0x50 <= d.size(); ++r)
	{
		const size_t o = size_t(0x10 + r * 0x50);
		const int id = d[o];
		uint64_t so = 0;
		memcpy(&so, &d[o + 8], 8);
		if (so >= d.size() || !memchr(&d[size_t(so)], 0, d.size() - size_t(so)))
			continue;
		std::string lv(reinterpret_cast<const char *>(&d[size_t(so)]));
		for (char &c : lv)
			c = char(tolower(c));
		// the first id of a level wins, unless a later one is a playable stage and the first is not
		if (auto it = m.find(lv); it == m.end() || (!playable(it->second) && playable(id)))
			m[lv] = id;
	}
	return m;
}

// W4 4.5e: every record of the game's stage table (stage_list_console.bin, read once): id, level (lower case), art
// code (+0x10) and text name key (+0x28) - the file holds string OFFSETS from its start
struct VRec { int id; std::string level, code, key; };
const std::vector<VRec> &vanilla_records()
{
	static const std::vector<VRec> v = [] {
		std::vector<VRec> out;
		const std::wstring path = win64_dir() + L"..\\..\\Content\\Binary\\list\\stage_list_console.bin";
		FILE *f = _wfopen(lp(path).c_str(), L"rb");
		if (!f)
			return out;
		std::vector<uint8_t> d;
		fseek(f, 0, SEEK_END), d.resize(size_t(ftell(f))), fseek(f, 0, SEEK_SET);
		const bool ok = fread(d.data(), 1, d.size(), f) == d.size();
		fclose(f);
		if (!ok || d.size() < 0x10)
			return out;
		uint64_t cnt = 0;
		memcpy(&cnt, &d[8], 8);
		auto str = [&](size_t at) {
			uint64_t so = 0;
			memcpy(&so, &d[at], 8);
			return so && so < d.size() && memchr(&d[size_t(so)], 0, d.size() - size_t(so)) ? std::string(reinterpret_cast<const char *>(&d[size_t(so)])) : std::string();
		};
		for (uint64_t r = 0; r < cnt && 0x10 + (r + 1) * 0x50 <= d.size(); ++r)
		{
			const size_t o = size_t(0x10 + r * 0x50);
			VRec v{ d[o], str(o + 8), str(o + 0x10), str(o + 0x28) };
			for (char &c : v.level)
				c = char(tolower(c));
			out.push_back(std::move(v));
		}
		return out;
	}();
	return v;
}

// the art codes of a level's records (no duplicates)
std::vector<std::string> level_codes(const std::string &level)
{
	std::vector<std::string> v;
	for (const VRec &r : vanilla_records())
		if (r.level == level && !r.code.empty() && std::find(v.begin(), v.end(), r.code) == v.end())
			v.push_back(r.code);
	return v;
}

// the text name keys of a level's records that NO other level's record uses (renaming one renames only this stage)
std::vector<std::string> level_name_keys(const std::string &level)
{
	std::vector<std::string> v;
	for (const VRec &r : vanilla_records())
		if (r.level == level && !r.key.empty() && std::find(v.begin(), v.end(), r.key) == v.end())
		{
			bool shared = false;
			for (const VRec &o : vanilla_records())
				shared = shared || (o.key == r.key && o.level != level);
			if (!shared)
				v.push_back(r.key);
		}
	return v;
}

std::string stage_name(int id)
{
	for (const gbm::StageEntry &e : gbm::kStageMenu)
		if (e.id == id)
			return e.name;
	return id >= 0 ? "stage " + std::to_string(id) : "an unknown stage";
}

// ---------------------------------------------------------------- settings
std::wstring ini_file() { return g_dir + L"t7ghost.ini"; }

std::wstring ini_key(const std::wstring &name)
{
	std::wstring k = name;
	for (wchar_t &c : k)
		if (c == L'=' || c == L';' || c == L'[' || c == L']')
			c = L'_';
	return k;
}

Choice load_choice(const std::wstring &key)
{
	wchar_t buf[32] = {};
	GetPrivateProfileStringW(L"custom_stages", key.c_str(), L"slot", buf, 32, ini_file().c_str());
	if (_wcsicmp(buf, L"replace") == 0)
		return kReplace;
	if (_wcsicmp(buf, L"disabled") == 0)
		return kDisabled;
	return kCustomSlot;
}

void save_choice(const Mod &m)
{
	const wchar_t *v = m.choice == kReplace ? L"replace" : m.choice == kDisabled ? L"disabled" : L"slot";
	WritePrivateProfileStringW(L"custom_stages", m.key.c_str(), v, ini_file().c_str());
}

// 4.5e "Show custom stage name" (Replace only; author 2026-12-05: default ticked): t7ghost.ini [custom_stage_names]
bool load_show_name(const std::wstring &key)
{
	return GetPrivateProfileIntW(L"custom_stage_names", key.c_str(), 1, ini_file().c_str()) != 0;
}

// the Custom Slots' own stage ids (W4 4.3): ids the game's stage table does not use and that stay below its
// highest id 59 (so per-stage arrays sized for the game's ids stay in bounds): 12-22, 25-27. Slot N = kSlotIds[N - 1].
constexpr int kSlotIds[kSlots] = { 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 25, 26, 27 };

// slots 1..14 for the Custom Slot stages, alphabetically (case-insensitive); call with g_mx held
void assign_slots(std::vector<Mod> &mods)
{
	std::vector<Mod *> cs;
	for (Mod &m : mods)
		if (m.slot = 0, m.custom_id = -1; m.choice == kCustomSlot && !m.level.empty() && m.stage_id >= 0)
			cs.push_back(&m);
	std::sort(cs.begin(), cs.end(), [](const Mod *a, const Mod *b) { return _wcsicmp(a->name.c_str(), b->name.c_str()) < 0; });
	for (size_t i = 0; i < cs.size() && i < kSlots; ++i)
		cs[i]->slot = int(i) + 1, cs[i]->custom_id = kSlotIds[i];
}

// one Replace per level: keep `keep`, switch every other Replace of that level to Disabled; call with g_mx held
void one_replace(std::vector<Mod> &mods, size_t keep)
{
	for (size_t i = 0; i < mods.size(); ++i)
		if (i != keep && mods[i].choice == kReplace && mods[i].level == mods[keep].level)
		{
			mods[i].choice = kDisabled, save_choice(mods[i]);
			logf("csf: %s set to Disabled - %s now replaces %s", narrow(mods[i].name).c_str(), narrow(mods[keep].name).c_str(),
				mods[keep].stage_name.c_str());
		}
}

// the F1 dropdown: index = Choice
void set_choice(const std::wstring &key, Choice c)
{
	std::lock_guard lk(g_mx);
	size_t i = 0;
	while (i < g_mods.size() && g_mods[i].key != key)
		++i;
	if (i >= g_mods.size() || g_mods[i].level.empty())
		return;
	g_mods[i].choice = c;
	save_choice(g_mods[i]);
	if (c == kReplace)
		one_replace(g_mods, i);
	assign_slots(g_mods);
	logf("csf: %s -> %s", narrow(g_mods[i].name).c_str(), c == kReplace ? "Replace" : c == kDisabled ? "Disabled" : "Custom Slot");
	g_choice_changed = true; // the tick publishes loose files + flags (outside g_mx)
}

// the F1 checkbox "Show custom stage name"
void set_show_name(const std::wstring &key, bool on)
{
	std::lock_guard lk(g_mx);
	for (Mod &m : g_mods)
		if (m.key == key)
		{
			m.show_name = on;
			WritePrivateProfileStringW(L"custom_stage_names", m.key.c_str(), on ? L"1" : L"0", ini_file().c_str());
			logf("csf: %s - show custom stage name %s", narrow(m.name).c_str(), on ? "on" : "off");
		}
	g_choice_changed = true;
}

// ---------------------------------------------------------------- the scan
void find_paks(const std::wstring &dir, std::vector<std::wstring> &paks, std::vector<std::wstring> &others, int depth = 0)
{
	if (depth > 8)
		return;
	WIN32_FIND_DATAW fd;
	HANDLE h = FindFirstFileW(lp(dir + L"*").c_str(), &fd);
	if (h == INVALID_HANDLE_VALUE)
		return;
	do
	{
		const std::wstring n = fd.cFileName;
		if (n == L"." || n == L"..")
			continue;
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			find_paks(dir + n + L"\\", paks, others, depth + 1);
		else if (n.size() > 4 && _wcsicmp(n.c_str() + n.size() - 4, L".pak") == 0)
			paks.push_back(dir + n);
		else
			others.push_back(dir + n);
	} while (FindNextFileW(h, &fd));
	FindClose(h);
}

uint64_t file_size(const std::wstring &p)
{
	WIN32_FILE_ATTRIBUTE_DATA a{};
	if (!GetFileAttributesExW(lp(p).c_str(), GetFileExInfoStandard, &a))
		return 0;
	return (uint64_t(a.nFileSizeHigh) << 32) | a.nFileSizeLow;
}

std::wstring strip_p(std::wstring n)
{
	if (n.size() > 4 && _wcsicmp(n.c_str() + n.size() - 4, L".pak") == 0)
		n.resize(n.size() - 4);
	if (n.size() > 2 && (n.compare(n.size() - 2, 2, L"_P") == 0 || n.compare(n.size() - 2, 2, L"_p") == 0))
		n.resize(n.size() - 2);
	return n;
}

// one stage from its paks: the stage pak, its level, the base stage
void inspect(Mod &m, const std::vector<std::wstring> &paks, const std::map<std::string, int> &vanilla)
{
	struct Cand { std::wstring path; uint64_t size; std::map<std::string, int> levels; bool readable; };
	std::vector<Cand> cands;
	for (const std::wstring &p : paks)
	{
		std::vector<std::string> names;
		Cand c{ p, file_size(p), {}, pak_names(p, names) };
		if (c.readable)
			c.levels = pak_levels(names);
		cands.push_back(std::move(c));
	}
	if (cands.empty())
		return void(m.note = "no .pak file found");
	const Cand *best = nullptr;
	for (const Cand &c : cands) // the largest pak holding stage levels
		if (!c.levels.empty() && (!best || c.size > best->size))
			best = &c;
	if (!best)
	{
		bool any_unreadable = false;
		for (const Cand &c : cands) // nothing decidable -> the largest
			any_unreadable = any_unreadable || !c.readable;
		if (!any_unreadable)
			return void(m.note = "no stage levels (Maps/stgNN_*.umap) found in its pak(s)");
		for (const Cand &c : cands)
			if (!best || c.size > best->size)
				best = &c;
		m.pak = best->path;
		return void(m.note = "its pak could not be inspected - the largest pak is used, the stage it replaces is unknown");
	}
	m.pak = best->path;
	for (const Cand &c : cands)
		if (&c != best)
			m.addons.push_back(c.path);
	auto fname = [](const std::wstring &p) { return p.substr(p.find_last_of(L"\\/") + 1); };
	std::sort(m.addons.begin(), m.addons.end(),
		[&](const std::wstring &a, const std::wstring &b) { return _wcsicmp(fname(a).c_str(), fname(b).c_str()) < 0; });
	const std::pair<const std::string, int> *top = nullptr;
	for (const auto &lv : best->levels)
		if (!top || lv.second > top->second)
			top = &lv;
	m.level = top->first, m.umaps = top->second;
	if (auto it = vanilla.find(m.level); it != vanilla.end())
		m.stage_id = it->second;
	m.stage_name = stage_name(m.stage_id);
	if (best->levels.size() > 1)
		m.note = "its pak holds levels of " + std::to_string(best->levels.size()) + " stages - " + m.level + " (the most files) is used";
	for (const Cand &c : cands) // another pak with levels of ANOTHER stage: one stage per folder
		for (const auto &lv : c.levels)
			if (&c != best && lv.first != m.level && m.warning.empty())
				m.warning = narrow(fname(c.path)) + " holds levels of another stage (" + lv.first + "). Each stage needs its own folder; " +
					narrow(fname(best->path)) + " (the largest) is used for this one, the other pak only as an add-on.";
}

void scan()
{
	const std::wstring win64 = win64_dir();
	const std::wstring root = win64 + L"Custom Stage Framework\\";
	const DWORD attr = GetFileAttributesW(lp(root).c_str());
	const bool exists = attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY);
	const std::map<std::string, int> vanilla = vanilla_levels();
	std::vector<Mod> mods;
	if (exists)
	{
		WIN32_FIND_DATAW fd;
		HANDLE h = FindFirstFileW(lp(root + L"*").c_str(), &fd);
		if (h != INVALID_HANDLE_VALUE)
		{
			do
			{
				const std::wstring n = fd.cFileName;
				if (n == L"." || n == L"..")
					continue;
				Mod m;
				std::vector<std::wstring> paks;
				if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
				{
					m.name = n, m.dir = root + n + L"\\";
					find_paks(m.dir, paks, m.other_files);
				}
				else if (n.size() > 4 && _wcsicmp(n.c_str() + n.size() - 4, L".pak") == 0)
					m.name = strip_p(n), paks.push_back(root + n);
				else
					continue; // other loose files in the root belong to no stage
				m.key = ini_key(m.name);
				inspect(m, paks, vanilla);
				m.choice = m.level.empty() ? kDisabled : load_choice(m.key);
				m.show_name = load_show_name(m.key);
				mods.push_back(std::move(m));
			} while (FindNextFileW(h, &fd));
			FindClose(h);
		}
	}
	// ~Mods: paks replacing the same levels (warning only; never touched)
	std::vector<std::wstring> mpaks, mothers;
	find_paks(win64 + L"..\\..\\Content\\Paks\\~Mods\\", mpaks, mothers);
	std::map<std::string, std::vector<std::wstring>> mods_levels;
	for (const std::wstring &p : mpaks)
	{
		std::vector<std::string> names;
		if (pak_names(p, names))
			for (const auto &lv : pak_levels(names))
				mods_levels[lv.first].push_back(p.substr(p.find_last_of(L"\\/") + 1));
	}
	for (Mod &m : mods)
		if (auto it = mods_levels.find(m.level); !m.level.empty() && it != mods_levels.end())
			m.mods_conflicts = it->second;
	// one Replace per level (a hand-edited ini may hold two): the alphabetically first one keeps it
	std::sort(mods.begin(), mods.end(), [](const Mod &a, const Mod &b) { return _wcsicmp(a.name.c_str(), b.name.c_str()) < 0; });
	for (size_t i = 0; i < mods.size(); ++i)
		if (mods[i].choice == kReplace)
			one_replace(mods, i);
	assign_slots(mods);
	int slots = 0, repl = 0;
	for (const Mod &m : mods)
	{
		slots += m.slot > 0, repl += m.choice == kReplace;
		logf("csf: %s - %s%s (%d level files in %s)%s%s", narrow(m.name).c_str(), m.level.empty() ? "not usable" : m.level.c_str(),
			m.level.empty() ? "" : (" = " + m.stage_name).c_str(), m.umaps, narrow(m.pak.substr(m.pak.find_last_of(L"\\/") + 1)).c_str(),
			m.choice == kReplace ? ", Replace" : m.choice == kDisabled ? ", Disabled" : m.slot ? (", Custom Slot " + std::to_string(m.slot)).c_str() : ", no free slot",
			m.mods_conflicts.empty() ? "" : ", ALSO replaced by a ~Mods pak");
		for (const std::wstring &a : m.addons)
			logf("csf:   + add-on %s", narrow(a.substr(a.find_last_of(L"\\/") + 1)).c_str());
		if (!m.warning.empty())
			logf("csf:   WARNING: %s", m.warning.c_str());
		if (!m.note.empty())
			logf("csf:   note: %s", m.note.c_str());
	}
	logf("csf: scan %d - %s, %zu stage(s), %d Custom Slot(s), %d Replace, %zu ~Mods pak(s) checked", g_scan_count.load() + 1,
		exists ? "folder found" : "no Custom Stage Framework folder", mods.size(), slots, repl, mpaks.size());
	std::lock_guard lk(g_mx);
	for (Mod &m : mods) // 4.6: an unchanged mod keeps its layout result until check_layouts has looked again
		for (const Mod &o : g_mods)
			if (o.key == m.key && o.pak == m.pak && o.level == m.level && o.addons == m.addons)
				m.layout = o.layout, m.layout_why = o.layout_why;
	g_mods = std::move(mods), g_root = root, g_root_exists = exists;
	g_tilde_levels.clear();
	for (const auto &lv : mods_levels)
		g_tilde_levels.insert(lv.first);
	++g_scan_count;
}

#include "stages_layout.hpp" // W4 4.6: the online compatibility check + the layout route (inside namespace csf)

#ifndef CSF_SCAN_ONLY // tests/csf_test.cpp builds only the scan
// ---------------------------------------------------------------- 4.2: the redirect core
// W4 4.0 recon (the project log 2026-12-03): every pak lookup = FPakPlatformFile::FindFileInPakFiles 0x1D7E9A0(this, name,
// FPakFile **out), which asks each mounted pak in order via FPakFile::Find 0x1D7E600(pak, name); levels are looked
// up per fight (no cache). Mount = 0x1D82B80(this, filename, order, mount path or null) (UE 4.14, "_P" adds 100).
//  - our stage paks are mounted by us at order 1000 (+100 for _P: above ~Mods' 103), never in ~Mods;
//  - FPakFile::Find answers "not here" for one of OUR paks while its stage is not active -> the game falls through to
//    the next pak (~Mods / vanilla) exactly as if ours were not mounted;
//  - active (4.2): set to Replace and not online (Replace = offline only until the layout check, W4 4.6); Custom
//    Slot activation per fight comes in 4.3;
//  - loose .usm files of a stage folder (under a TekkenGame\ sub-folder, e.g. Riverside's StageSelect_RP.usm):
//    opened from the folder when the game folder has none - through the built-in Jukebox's host list
//    (jb::embed_usm_map) or, with the Jukebox off, our own CreateFileW hook.
constexpr uintptr_t kFindInPaks = 0x1D7E9A0, kPakFind = 0x1D7E600, kMount = 0x1D82B80, kLobby = 0x34CEEF8;
constexpr uint32_t kOrder = 1000;
using FindInPaksFn = void *(__fastcall *)(uintptr_t, const wchar_t *, uintptr_t *);
using PakFindFn = void *(__fastcall *)(uintptr_t, void *);
using MountFn = bool(__fastcall *)(uintptr_t, const wchar_t *, uint32_t, const wchar_t *);
FindInPaksFn g_find_orig = nullptr;
PakFindFn g_pakfind_orig = nullptr;
std::atomic<uintptr_t> g_platform{ 0 }; // the FPakPlatformFile (seen in the first lookup)
// a dev tap on every lookup (chars_probe's W4 trace): self, name, result entry, answering pak
using TapFn = void (*)(uintptr_t, const wchar_t *, void *, uintptr_t);
std::atomic<TapFn> g_find_tap{ nullptr };
// dev (4.8): every level file lookup until this tick, with who answered ("fresh load" cases: which level files the
// game really reads again)
std::atomic<ULONGLONG> g_maps_trace_until{ 0 };
// dev (W7 lifebar research 2026-12-13): who answers for a few HUD files (set by the dev lifebar switcher, lifebars.hpp)
std::atomic<bool> g_hud_trace{ false };
// v2.0 W7 (2026-12-13): the lifebar store (lifebars.hpp) - a game file of the active HUD is answered with its stored copy
std::atomic<bool (*)(const wchar_t *, wchar_t *, size_t)> g_find_redirect{ nullptr };
// v2.0 W7 Step A (lifebars.hpp, dev): text keys "t7g_..." of our own Player Customization items -> their names
std::atomic<const char *(*)(const char *)> g_text_extra{ nullptr };

struct Live
{
	std::atomic<uintptr_t> pak{ 0 };      // our mounted FPakFile
	std::atomic<bool> active{ false };
	std::atomic<bool> slot{ false };      // active as a Custom Slot (not a Replace)
	std::atomic<ULONGLONG> logged{ 0 };   // last "serves" log line
};
constexpr int kMaxLive = 256; // W5 5.3: the add-ons' paks are live entries too (64 until then)
Live g_live[kMaxLive];
std::atomic<int> g_nlive{ 0 };
// W5 5.3: which FPakFile addresses may be ours - 4096 bits, one set per mounted pak (mount_live), so live_of() says
// "not ours" for the game's and ~Mods' paks with one read however many paks we have mounted (it runs for every pak a
// lookup tries)
std::atomic<uint64_t> g_live_bits[64];
inline unsigned live_bit(uintptr_t pak) { return unsigned((uint64_t(pak) * 0x9E3779B97F4A7C15ull) >> 52); }
// W5 5.3: an add-on's pak (addons.hpp mounts it with this key prefix and sets its `active` itself)
inline bool addon_key(const std::wstring &key) { return key.rfind(L"addon:", 0) == 0; }
std::wstring g_live_key[kMaxLive], g_live_path[kMaxLive]; // written once per entry before g_nlive grows (g_mx)
std::string g_live_name[kMaxLive];
// 4.5e: a mod's NAME pak (csf_name_<gen>_<n>.pak, stages_art.hpp): the title it shows as a Replace with "Show custom
// stage name" ticked, under the replaced stage's own title paths. Mounted as a live entry with the mod's key; only
// the CURRENT one per mod (mod key -> path) may answer. Guarded by g_mx.
std::map<std::wstring, std::wstring> g_name_pak;
bool is_name_pak(const std::wstring &path) { return path.find(L"\\csf_art\\csf_name_") != std::wstring::npos; }
void rep_names(const std::set<std::wstring> &showing); // the replaced stages' text names (below, near text_hook; g_mx held)

int live_of(uintptr_t pak)
{
	const unsigned b = live_bit(pak);
	if (!((g_live_bits[b >> 6].load(std::memory_order_relaxed) >> (b & 63)) & 1))
		return -1;
	const int n = g_nlive.load(std::memory_order_acquire);
	for (int i = 0; i < n; ++i)
		if (g_live[i].pak.load(std::memory_order_relaxed) == pak)
			return i;
	return -1;
}

// "not in this pak" for one of our stage paks (FPakFile::Find - our own hook, or the built-in Jukebox's through
// host_filter): the stage is not active; or it is active as a CUSTOM SLOT and the file is Stage Select art.
// W4 4.5 (author's crash 2026-12-04 21:02:45, Riverside's Custom Slot fight after Hideaway; the same signs as the 03:01
// freeze): the VS screen asked for SS_ST_NAME_02 and Riverside's pak answered with ITS OWN copy - while the game's own
// SS_ST_*_02 (loaded for Stage Select) may still be in memory under the same name -> the loader thread crashed. A Custom
// Slot's art is the generated csf_art copy (own art code); its stage pak never answers for the base stage's Stage
// Select art. Replace stages keep answering (theirs is the only copy in the session).
bool refuse(int i, const wchar_t *name)
{
	if (i < 0)
		return false;
	if (!g_live[i].active.load(std::memory_order_relaxed))
		return true;
	return name && g_live[i].slot.load(std::memory_order_relaxed) &&
		(wcsstr(name, L"/ReplaceImages/SS_ST_") || wcsstr(name, L"/Movies/Ui/StageSelect_") ||
			wcsstr(name, L"/replaceimages/ss_st_") || wcsstr(name, L"/movies/ui/stageselect_"));
}

// FPakFile::Find(this, const FString &file): the second argument is an FString (its first field = the characters)
void *__fastcall pakfind_hook(uintptr_t pak, void *fs)
{
	const wchar_t *name = fs ? *reinterpret_cast<const wchar_t *const *>(fs) : nullptr;
	if (refuse(live_of(pak), name))
		return nullptr;
	return g_pakfind_orig(pak, fs);
}

// the stage the game is setting up for a fight (author's 4.3 test 2026-12-04: the stage id globals 0x34DF550 /
// 0x34E9800 change only AFTER the level files are looked up -> the first pick of a Custom Slot loaded the vanilla
// stage, and the mod stayed on in the menus): 0x32BD20(stage table, id) hands out the level name of the stage being
// set up, before anything loads - hooked (levelname_hook); Stage Select opening clears it (find_hook)
std::atomic<int> g_pending{ -1 };
// W4 4.4 (author's test 2026-12-04: a row-4 id in the parked cell showed no preview and Confirm did nothing - the
// game keeps per-stage entries (obj+0x28) built at the set-up for the ids then on the grid): the parked cell holds the
// row-4 slot's BASE stage id; Confirm there notes base -> Custom Slot, and the fight set-up for that base id counts as
// the Custom Slot's (rematches too) until Stage Select opens again.
// W4 4.7: "routes" = fights set up as a BASE stage that are a Custom Slot's (base stage id -> Custom Slot id). A row-4
// slot has no record of its own, so every way to its fight goes through one:
//  - Confirm on our 4th row (4.4), Stage Select's Random and Treasure Battle's random stage (random_hook), our own
//    picks (fight_stage: Ghost Battle's rotation, Team Battle, Simple Select): ONE route, replaced by the next pick;
//  - Arcade Battle's stage plan (cpupick_hook): one per planned row-4 stage, only while the battle type is the one
//    the plan was made in.
// Dropped when Stage Select opens (find_hook), when Character Select or the main menu appears (frame_cb) and by
// whoever picks next. (Before 4.7 the one route stayed until the next Stage Select: a row-4 fight in VS, then a mode
// without Stage Select on the same base stage, loaded the Custom Slot again.)
std::mutex g_route_mx;
std::map<int, int> g_routes;
std::atomic<int> g_nroutes{ 0 };
std::atomic<bool> g_route_arcade{ false }, g_route_hold{ false };
std::atomic<int> g_route_bt{ -1 }; // the battle type of the plan (g_route_arcade)
std::atomic<unsigned> g_route_gen{ 0 }; // a route or an art swap was made (frame_cb: only a screen opening AFTER it ends it)
void update_active();
void restore_record(); // 4.5b (B)
int routed(int id)
{
	if (!g_nroutes.load(std::memory_order_relaxed) || g_route_hold.load())
		return id;
	if (g_route_arcade.load() && t7::read_global(t7::kBattleType) != g_route_bt.load())
		return id;
	std::lock_guard lk(g_route_mx);
	const auto it = g_routes.find(id);
	return it == g_routes.end() ? id : it->second;
}
void route_clear(const char *why)
{
	bool had = false;
	{
		std::lock_guard lk(g_route_mx);
		had = !g_routes.empty();
		g_routes.clear(), g_nroutes = 0;
	}
	g_route_arcade = false, g_route_hold = false;
	restore_record();
	if (had)
		logf("csf: Custom Slot route dropped (%s)", why);
}
void route_add(int base, int custom)
{
	std::lock_guard lk(g_route_mx);
	g_routes[base] = custom;
	g_nroutes = int(g_routes.size());
	++g_route_gen;
}

#ifndef T7_PUBLIC
// dev (4.6): where a round starts. A mod may move or turn the round's start marker (TekkenPlayerStart ... GAME_START:
// Blossom Shrine faces 90 where Geometric Plane faces 0; Brimstone and Forest has two, one 2.85 m off the middle) -
// the log shows what the game does with it: both fighters' root positions the first times they stand still for a
// second after a stage's level files were looked up (the intro / round 1, then up to two more).
std::atomic<ULONGLONG> g_stage_load_tick{ 0 };
void start_probe()
{
	static ULONGLONG seen = 0;
	static float last[6] = {};
	static int still = 0, logged = 0;
	static bool moved = false;
	const ULONGLONG load = g_stage_load_tick.load();
	if (!load)
		return;
	if (load != seen)
		seen = load, logged = 0, still = 0, moved = false;
	if (logged >= 3 || GetTickCount64() - load > 240000)
		return;
	float p[6] = {};
	const uintptr_t b = t7::exe_base();
	if (!t7::safe_copy(p, b + t7::kLiveP1 + 0x1610, 12) || !t7::safe_copy(p + 3, b + t7::kLiveP2 + 0x1610, 12))
		return;
	bool same = true;
	for (int i = 0; i < 6; ++i)
		same = same && std::fabs(p[i] - last[i]) < 1.f;
	memcpy(last, p, sizeof last);
	if (!same)
		return void((moved = true, still = 0));
	if (!moved || ++still != 10)
		return;
	moved = false, ++logged;
	logf("csf dev: start positions %d (stage id %d) - P1 (%.0f, %.0f, %.0f) P2 (%.0f, %.0f, %.0f), middle (%.0f, %.0f), P1 -> P2 direction %.0f deg",
		logged, t7::read_global(t7::kStageId), p[0], p[1], p[2], p[3], p[4], p[5], (p[0] + p[3]) / 2, (p[2] + p[5]) / 2,
		std::atan2(p[5] - p[2], p[3] - p[0]) * 57.29578f);
}
#endif

void *__fastcall find_hook(uintptr_t self, const wchar_t *name, uintptr_t *out)
{
	if (!g_platform.load(std::memory_order_relaxed))
		g_platform.store(self);
#ifndef T7_PUBLIC
	if (name && wcsstr(name, L"/Maps/stg"))
		g_stage_load_tick = GetTickCount64();
#endif
	if (name && (g_pending.load(std::memory_order_relaxed) != -1 || g_nroutes.load(std::memory_order_relaxed) != 0) &&
		wcsstr(name, L"SW_UI_StageSelect/Rep_SS_ST_"))
	{
		g_pending = -1, route_clear("Stage Select opens"), update_active(); // Stage Select opens: no Custom Slot fight now
		if (jbx::g_active.load())
			jb::embed_custom_current(nullptr);
	}
	uintptr_t local = 0;
	wchar_t moved[96];
	auto redir = g_find_redirect.load(std::memory_order_relaxed);
	void *r = g_find_orig(self, redir && redir(name, moved, sizeof moved / sizeof moved[0]) ? moved : name, out ? out : &local);
	const uintptr_t pak = out ? *out : local;
	if (r && name)
		if (const int i = live_of(pak); i >= 0)
		{
			const ULONGLONG now = GetTickCount64();
			if (now - g_live[i].logged.load() > 20000) // one line per stage per load
			{
				g_live[i].logged = now;
				char nm[260];
				WideCharToMultiByte(CP_UTF8, 0, name, -1, nm, sizeof nm, nullptr, nullptr);
				logf("csf: %s serves %s (and the rest of its files)", g_live_name[i].c_str(), nm);
			}
		}
#ifndef T7_PUBLIC
	if (name && g_maps_trace_until.load(std::memory_order_relaxed) > GetTickCount64() && wcsstr(name, L"/Maps/"))
	{
		const int i = r ? live_of(pak) : -1;
		const wchar_t *leaf = wcsrchr(name, L'/');
		logf("csf trace: %ls <- %s", leaf ? leaf + 1 : name, !r ? "NOT FOUND" : i >= 0 ? g_live_name[i].c_str() : "the game");
	}
#endif
#ifndef T7_PUBLIC
	if (name && g_hud_trace.load(std::memory_order_relaxed))
	{
		wchar_t low[320];
		size_t n = 0;
		for (; name[n] && n + 1 < sizeof low / sizeof low[0]; ++n)
			low[n] = wchar_t(towlower(name[n]));
		low[n] = 0;
		if (wcsstr(low, L"/sw_ui_hud/sw_ui_hud.") || wcsstr(low, L"/sw_ui_hud_gauge/sw_ui_hud_gauge.") || wcsstr(low, L"/hud_gau_life/gau_life_green.") ||
			wcsstr(low, L"/hud_gau_timer/num01_0.") || wcsstr(low, L"/sw_ui_gamemessage/sw_ui_gamemessage.") || wcsstr(low, L"/sw_ui_gamemessage/moji_fight_set.") || wcsstr(low, L"/hud_ch_name_l/hud_ch_name_l_leo.") ||
			wcsstr(low, L"/hud_gau_life_frame_normal_l/hud_gau_life_frame_normal_l_000."))
		{
			const int i = r ? live_of(pak) : -1;
			const wchar_t *leaf = wcsrchr(name, L'/');
			logf("lbar trace: %ls <- %s", leaf ? leaf + 1 : name, !r ? "NOT FOUND" : i >= 0 ? g_live_name[i].c_str() : "the game / ~Mods");
		}
	}
#endif
	if (TapFn t = g_find_tap.load(std::memory_order_relaxed))
		t(self, name, r, pak);
	return r;
}

// online = a Steam lobby, or game mode 1 held for 1.5 s. Offline menus flick through mode 1 for ~0.1 s when a mode
// opens (author's crash 2026-12-04 01:19:23: the Custom Slot tables were swapped out and back while VS Battle opened)
std::atomic<ULONGLONG> g_mode1_since{ 0 };
bool online_now()
{
	const uintptr_t b = t7::exe_base();
	int mode = 0;
	uint64_t lobby = 0;
	t7::rd(b + t7::kGameMode, mode), t7::rd(b + kLobby, lobby);
	if (lobby != 0)
		return true;
	if (mode != t7::kModeOnline)
		return g_mode1_since = 0, false;
	ULONGLONG since = g_mode1_since.load();
	if (!since)
		g_mode1_since = since = GetTickCount64();
	return GetTickCount64() - since >= 1500;
}

bool fight_on(int id) { return id >= 0 && g_pending.load() == id; }

// who is active now (both hooks read the flags): called every tick and after every change.
//  - a Custom Slot stage: while the stage being set up for the fight is its own id (g_pending, 4.3);
//  - a Replace stage: offline, except while a Custom Slot of the same level is the fight (exactly one mod answers);
//  - online (4.6, author 2026-12-05): Custom Slots never; a Replace only when its layout is the SAME as the stage's
//    own (Mod::layout == stlay::kSame - unique, unchecked or not yet checked = the vanilla stage); its custom name
//    and title apply online too
void update_active()
{
	const bool online = online_now();
	std::lock_guard lk(g_mx);
	std::string slot_level; // the level a Custom Slot fight is using now
	for (const Mod &m : g_mods)
		if (!online && m.choice == kCustomSlot && m.custom_id >= 0 && fight_on(m.custom_id))
			slot_level = m.level;
	const int n = g_nlive.load();
	std::set<std::wstring> showing; // 4.5e: Replace mods active now with "Show custom stage name" ticked
	for (int i = 0; i < n; ++i)
	{
		if (addon_key(g_live_key[i]))
			continue; // W5 5.3: an add-on's pak - addons.hpp decides (refresh_paks)
		bool act = false, slot = false;
		const char *why = "";
		for (const Mod &m : g_mods)
		{
			if (m.key != g_live_key[i])
				continue;
			if (m.pak == g_live_path[i] || std::find(m.addons.begin(), m.addons.end(), g_live_path[i]) != m.addons.end())
			{
				if (!online && m.choice == kCustomSlot && m.custom_id >= 0 && fight_on(m.custom_id))
					act = true, slot = true, why = "its Custom Slot fight";
				else if (m.choice == kReplace && m.level != slot_level && (!online || m.layout == stlay::kSame))
				{
					act = true, why = online ? "replaces its stage - online, same layout" : "replaces its stage";
					if (m.show_name && m.pak == g_live_path[i])
						showing.insert(m.key);
				}
			}
		}
		if (is_name_pak(g_live_path[i]))
			continue; // 4.5e: a name pak - decided below, once every stage pak is
		g_live[i].slot = slot; // before active: the filter must hold from the first lookup
		if (g_live[i].active.exchange(act) != act)
			logf("csf: %s %s%s%s", g_live_name[i].c_str(), act ? "ACTIVE (" : online ? "inactive (online)" : "inactive", why, act ? ")" : "");
	}
	// 4.5e: a name pak answers while its mod replaces its stage with the checkbox ticked, and only the mod's current one
	for (int i = 0; i < n; ++i)
		if (is_name_pak(g_live_path[i]))
		{
			auto np = g_name_pak.find(g_live_key[i]);
			const bool act = showing.count(g_live_key[i]) && np != g_name_pak.end() && np->second == g_live_path[i];
			g_live[i].slot = false;
			if (g_live[i].active.exchange(act) != act)
				logf("csf: %s %s", g_live_name[i].c_str(), act ? "ACTIVE (shows its title)" : online ? "inactive (online)" : "inactive");
		}
	rep_names(showing);
}

// ---------------------------------------------------------------- 4.3: the Custom Slots in the game's tables
// Stage table [exe+0x34CE998] and Stage Select order [exe+0x34CE9A0] (W0 S6): list objects whose loaded file image
// is reached as [[[obj+0x28][0]]]+0x48 (0x329170) - {u64, u64 count (read as a word), records from +0x10}.
//  - stage table: records of 0x50 (byte id, then absolute string pointers: level name +8, code, name key ...);
//    0x32B860 finds a record by id. We hand it a COPY of the image with one record per Custom Slot appended (a copy
//    of its base stage's record with the slot's id: same level, settings, sound bank, art code, name key) through
//    the image pointer; the original image is never changed and comes back while online.
//  - Stage Select order: rows of 11 stage ids at obj+0x40 (0x32CF00, the cells) and obj+0x58 (0x32CE30, the
//    availability check), 0xFF = empty. The Custom Slots take the cells that were empty (end of row 3: 3 cells
//    until the 4th row exists, 4.4); online they are emptied again.
constexpr uintptr_t kStageTable = 0x34CE998, kOrderTable = 0x34CE9A0;

uintptr_t image_field(uintptr_t obj) // address of the image pointer (0 = not loaded)
{
	uint64_t arr = 0, e = 0, h = 0;
	if (!obj || !t7::rd(obj + 0x28, arr) || !arr || !t7::rd(arr, e) || !e || !t7::rd(e, h) || !h)
		return 0;
	return uintptr_t(h + 0x48);
}

// the Stage Select cursor sound for OUR row-4 moves (dev sound log 2026-12-04: Stage Select's movie plays 0x1C through
// the shared helper 0x2DBC30 -> 0x441270; 0x1A = the other menus' cursor, 0x111 = the dialogs')
constexpr int kCursorSound = 0x1C;
std::vector<int> g_row4_ids; // W4 4.4: Custom Slot ids of our own 4th row (did not fit into the game's empty cells)
std::vector<int> g_row4_base; // their base stage ids (same order)
std::vector<FightSlot> g_fight_slots; // W4 4.7: the Custom Slots a fight can be set up on now (apply_tables keeps it)
// the game's first "cursor moved" refresh of a Stage Select screen comes ~65 ms after its movie appears; panels added
// BEFORE it crashed the game (author's test 2026-12-04, 02:10) - the row is made on the first frame after it
std::atomic<ULONGLONG> g_ss_refresh_tick{ 0 };

// W4 4.5 (stages_art.hpp): a Custom Slot record's own art code once its art pak is mounted; generations mounted
std::string art_code_for(int custom_id);

// W4 4.5d (D1): a Custom Slot's TEXT name (VS / loading screen, menus, ...) = its folder name in capitals (author
// 2026-12-05). Its record's name key (+0x28) is "csf_nm_<id>" - only in our table copy, never online - and the
// game's text lookup 0x333D90(table, key) (774 callers) is hooked: those keys get the name, any other key goes
// through untouched. The names are noted where the table code reads the mods (under g_mx), not in the hook.
constexpr uintptr_t kTextLookup = 0x333D90;
using TextFn = uintptr_t(__fastcall *)(uintptr_t, const char *);
TextFn g_text_orig = nullptr;
std::mutex g_name_mx;
std::map<int, const char *> g_name_text; // custom id -> UTF-8 name (never freed: the game may keep the pointer)
std::map<int, std::string> g_name_keys;  // custom id -> "csf_nm_<id>" (stable: the base record points at it, 4.5b B)
void note_name(int id, const std::wstring &name)
{
	std::wstring u = name;
	if (!u.empty())
		CharUpperBuffW(u.data(), DWORD(u.size()));
	const std::string s = narrow(u);
	std::lock_guard lk(g_name_mx);
	const char *&p = g_name_text[id];
	if (p && s == p)
		return;
	char *b = new char[s.size() + 1];
	memcpy(b, s.c_str(), s.size() + 1);
	p = b;
}
std::string name_key(int id) { return "csf_nm_" + std::to_string(id); }

// 4.5e (author 2026-12-05): a Replace with "Show custom stage name" ticked, while it replaces its stage (offline):
// the replaced stage's own name keys (those no other level uses) answer with the mod's name in capitals
std::atomic<bool> g_rep_any{ false };
std::map<std::string, const char *, std::less<>> g_rep_text; // name key -> UTF-8 name; g_name_mx
const char *interned_upper(const std::wstring &name) // never freed (the game may keep the pointer); g_name_mx held
{
	static std::map<std::wstring, const char *> pool;
	const char *&p = pool[name];
	if (!p)
	{
		std::wstring u = name;
		if (!u.empty())
			CharUpperBuffW(u.data(), DWORD(u.size()));
		const std::string s = narrow(u);
		char *b = new char[s.size() + 1];
		memcpy(b, s.c_str(), s.size() + 1);
		p = b;
	}
	return p;
}
void rep_names(const std::set<std::wstring> &showing) // g_mx held (update_active)
{
	std::map<std::string, const std::wstring *> want;
	for (const Mod &m : g_mods)
		if (showing.count(m.key))
		{
			const std::vector<std::string> keys = level_name_keys(m.level);
			for (const std::string &k : keys)
				want[k] = &m.name;
			static std::set<std::wstring> warned;
			if (keys.empty() && warned.insert(m.key).second)
				logf("csf: %s - %s has no name key of its own - its text name stays", narrow(m.name).c_str(), m.stage_name.c_str());
		}
	std::lock_guard lk(g_name_mx);
	bool same = want.size() == g_rep_text.size();
	auto b = g_rep_text.begin();
	for (auto a = want.begin(); same && a != want.end(); ++a, ++b)
		same = a->first == b->first && interned_upper(*a->second) == b->second;
	if (same)
		return;
	g_rep_text.clear();
	for (const auto &[k, n] : want)
	{
		g_rep_text[k] = interned_upper(*n);
		logf("csf: text name %s -> \"%s\" (Replace, show custom stage name)", k.c_str(), g_rep_text[k]);
	}
	if (want.empty())
		logf("csf: text names of replaced stages back to the game's own");
	g_rep_any = !g_rep_text.empty();
}

uintptr_t __fastcall text_hook(uintptr_t tbl, const char *key)
{
	// v2.0 W5 5.10 (author 2026-12-05): a Text add-on's names come first - they overrule a stage mod's own name
	// too, and they apply online as well (names only; addons.hpp). In order: the add-on's name for the stage MOD
	// shown under this key (by the mod's name), the add-on's name for the game's own name of the key, the stage
	// mod's own name, the game's.
	if (key && ((key[0] == 't' && key[1] == '7' && key[2] == 'g' && key[3] == '_') || // W7 Step A: our items' names
		(key[0] == 'u' && (strcmp(key, "unlock_msg_008") == 0 || strcmp(key, "unlock_msg_003") == 0)))) // W7 Step B: our unlock windows
		if (auto f = g_text_extra.load(std::memory_order_relaxed))
			if (const char *t = f(key))
				return t[0] == '\1' ? g_text_orig(tbl, t + 1) : uintptr_t(t); // "\1<key>": the game's text of another key
	const char *mod = nullptr; // a stage mod's own name for this key
	if (key && key[0] == 'c' && key[1] == 's' && key[2] == 'f' && strncmp(key, "csf_nm_", 7) == 0)
	{
		std::lock_guard lk(g_name_mx);
		if (auto it = g_name_text.find(atoi(key + 7)); it != g_name_text.end() && it->second)
			mod = it->second;
	}
	else if (key && g_rep_any.load(std::memory_order_relaxed))
	{
		std::lock_guard lk(g_name_mx);
		if (auto it = g_rep_text.find(std::string_view(key)); it != g_rep_text.end())
			mod = it->second;
	}
	if (mod)
		if (const char *t = addons::stage_mod_text(mod))
			return uintptr_t(t);
	if (key)
		if (const char *t = addons::game_text(key))
			return uintptr_t(t);
	if (mod)
		return uintptr_t(mod);
	return g_text_orig(tbl, key);
}
extern std::atomic<int> g_art_gen;

struct TableState
{
	uintptr_t field = 0, orig = 0;   // stage table: image pointer field, the game's own image
	uint64_t orig_count = 0;
	uintptr_t ofield = 0, oorig = 0; // Stage Select order: image pointer field, the game's own image
	int rows = 0;                    // the game's order rows (word +8 of its image), 11 cells each from +0x10
	std::vector<uint8_t> cells;      // the game's own order cells (rows * 11; 0xFF empty, 0xFE Random)
	std::string applied = "?";       // signature of what is in the tables now
	int rows_now = 0;                // rows of the order image in use (3, or 4 with the 4th row)
	std::vector<std::pair<int, int>> slots_now; // (custom id, base id) in use
	uint64_t written = 0, owritten = 0; // the image pointers we put in the fields last (0 = none yet)
} g_tables;

// the Stage Select grids the game built from the order image (0x32D360 rebuilds them from the image; at boot they
// do not exist yet): patch the rows that exist, so a change shows without waiting for a rebuild
void patch_grids(uintptr_t ot, const std::vector<uint8_t> &cells, int rows)
{
	for (uintptr_t g : { uintptr_t(0x40), uintptr_t(0x58) })
	{
		uint64_t arr = 0, end = 0;
		if (!t7::rd(ot + g, arr) || !arr || !t7::rd(ot + g + 8, end) || end < arr)
			continue;
		const int built = int((end - arr) / 0x18); // rows the game built (it rebuilds when the image changes)
		for (int r = 0; r < rows && r < built; ++r)
		{
			uint64_t row = 0;
			uint8_t probe;
			if (!t7::rd(uintptr_t(arr + 0x18 * r), row) || !row || !t7::rd(uintptr_t(row), probe))
				continue;
			for (int c = 0; c < 11; ++c)
				*reinterpret_cast<volatile uint8_t *>(row + c) = cells[size_t(r) * 11 + c];
		}
	}
}

// the stage table image = the game's records + one per given slot + the row-4 extras (parked / fight); game thread
void write_records(const std::vector<std::pair<int, int>> &with)
{
	// the image = the file stage_list_console.bin: {u64 string area offset, u64 count (a word), records of 0x50, the
	// string area}. A record's text fields (+08 level, +10 art code, +28 +30 +38 names, +40 sound bank) are OFFSETS
	// from the image start - until the game converts them, ONCE, in the image that is in the field then, into
	// pointers (header +0 too). Author's crashes 2026-12-04: (02:10 .. 02:36) records appended over the string area's
	// place -> garbage art codes -> the engine's fatal "LoadPackageAsync ... SS_ST_RND_<garbage>"; (02:42 .. 02:57) a
	// copy built later (row 4 park / unpark) still held offsets after the game's one conversion -> 0x32BD20 handed out
	// 0xF65 as a level name pointer. Our copy: header, the game's records, ours, then the string area moved behind
	// them; offsets if the image in the field still has offsets, pointers into our copy if it has been converted.
	TableState &T = g_tables;
	if (!T.field || !T.orig)
		return;
	static const int kOff[] = { 0x08, 0x10, 0x28, 0x30, 0x38, 0x40 };
	const size_t n = size_t(T.orig_count & 0xFFFF);
	uint64_t ss = 0, live = 0, live_ss = 0;
	t7::rd(T.orig, ss), t7::rd(T.field, live);
	const uint64_t osub = ss == T.orig + 0x10 + n * 0x50 ? T.orig : 0; // the game's own image already converted
	ss -= osub;
	const bool to_ptr = live && t7::rd(uintptr_t(live), live_ss) && live_ss > 0x100000; // the live image is converted
	if (ss != 0x10 + n * 0x50)
	{
		logf("csf: stage table layout not as expected (string area at 0x%llX, %zu records) - no Custom Slot records", ss, n);
		if (!to_ptr || osub) // never hand back offsets once the game has converted
			*reinterpret_cast<volatile uint64_t *>(T.field) = T.orig, T.written = T.orig;
		return;
	}
	auto off_of = [&](uint64_t v) -> uint64_t { return v - osub; }; // a field's offset from the image start
	size_t end = size_t(ss); // the string area's end: the last string reached + its terminator
	for (size_t r = 0; r < n; ++r)
		for (int f : kOff)
		{
			uint64_t v = 0;
			if (!t7::rd(T.orig + 0x10 + r * 0x50 + size_t(f), v) || off_of(v) < ss || off_of(v) > 0x100000)
				continue;
			char s[257] = {};
			t7::safe_copy(s, T.orig + uintptr_t(off_of(v)), 256);
			end = std::max(end, size_t(off_of(v)) + strnlen(s, 256) + 1);
		}
	const size_t k_max = with.size(), strings = end - size_t(ss);
	const size_t nss = 0x10 + (n + k_max) * 0x50, delta = nss - size_t(ss);
	uint8_t *buf = new uint8_t[nss + strings + 16 + 32 * k_max](); // never freed (a few KB per change); + art codes, name keys
	const uint64_t add = to_ptr ? uint64_t(uintptr_t(buf)) : 0;
	t7::safe_copy(buf, T.orig, 0x10 + n * 0x50);
	t7::safe_copy(buf + nss, T.orig + uintptr_t(ss), strings);
	for (size_t r = 0; r < n; ++r) // the game's records: fields moved with the string area
		for (int f : kOff)
		{
			uint64_t v = 0;
			memcpy(&v, buf + 0x10 + r * 0x50 + size_t(f), 8);
			if (off_of(v) >= ss && off_of(v) < end)
				v = off_of(v) + delta + add, memcpy(buf + 0x10 + r * 0x50 + size_t(f), &v, 8);
		}
	size_t k = n;
	for (const auto &[id, base] : with) // ours: copies of the (already moved) base records
		for (size_t r = 0; r < n; ++r)
			if (buf[0x10 + r * 0x50] == uint8_t(base))
			{
				memcpy(buf + 0x10 + k * 0x50, buf + 0x10 + r * 0x50, 0x50);
				buf[0x10 + k * 0x50] = uint8_t(id);
				// 4.7: a full share in the game's own picks whatever its base stage has - +0x24 = its weight in the random
				// stage pick (0x32BAC0; the stages with two looks have 50, Kinder Gym / Geometric Plane 25), +0x18 bit 5 =
				// in the CPU stage plan (Arcade; Mishima Dojo, Devil's Pit and three more are not)
				buf[0x10 + k * 0x50 + 0x24] = 100, buf[0x10 + k * 0x50 + 0x18] |= 0x20;
				// W4 4.5: its own art code (its generated assets are mounted), behind the string area
				const size_t so = nss + strings + 32 * (k - n);
				if (const std::string ac = art_code_for(id); !ac.empty() && ac.size() < 15)
				{
					memcpy(buf + so, ac.c_str(), ac.size() + 1);
					const uint64_t v = so + add;
					memcpy(buf + 0x10 + k * 0x50 + 0x10, &v, 8);
				}
				// W4 4.5d: its own text name key (+0x28), answered by text_hook
				{
					const std::string nk = name_key(id);
					memcpy(buf + so + 16, nk.c_str(), nk.size() + 1);
					const uint64_t v = so + 16 + add;
					memcpy(buf + 0x10 + k * 0x50 + 0x28, &v, 8);
				}
				++k;
				break;
			}
	const uint64_t hdr = nss + add;
	memcpy(buf, &hdr, 8);
	const uint16_t count = uint16_t(k); // the game reads a word; the bytes after it are another field
	memcpy(buf + 8, &count, 2);
	*reinterpret_cast<volatile uint64_t *>(T.field) = uintptr_t(buf);
	T.written = uintptr_t(buf);
	logf("csf: stage table copy: %zu records (%zu ours), text fields as %s", k, k - n, to_ptr ? "pointers (converted by the game)" : "offsets");
}

// dev (2026-12-04, crashes 16 / 17: 0x32BD20 returned a record's level field as a POINTER while it held an offset):
// the +08 field of every record in the image now in the field, to see when / where the game turns offsets into pointers
void dev_fields(const char *when)
{
#ifndef T7_PUBLIC
	TableState &T = g_tables;
	uint64_t img = 0, ss = 0, o0 = 0;
	uint16_t cnt = 0;
	if (!T.field || !t7::rd(T.field, img) || !img)
		return;
	t7::rd(uintptr_t(img), ss), t7::rd(uintptr_t(img) + 8, cnt), t7::rd(T.orig + 0x18, o0);
	std::string l;
	for (int i = 0; i < int(cnt) && i < 64; ++i)
	{
		uint8_t id = 0;
		uint64_t v = 0;
		t7::rd(uintptr_t(img) + 0x10 + uintptr_t(i) * 0x50, id), t7::rd(uintptr_t(img) + 0x18 + uintptr_t(i) * 0x50, v);
		char b[40];
		snprintf(b, sizeof b, " %d:%llX", int(id), v);
		l += b;
	}
	logf("csf: dev fields (%s) image %p%s, +0 %llX, %d records, the game's own image #0 +08 = %llX:%s", when,
		reinterpret_cast<void *>(img), img == T.written ? " (ours)" : img == T.orig ? " (the game's)" : " (OTHER)", ss, int(cnt), o0, l.c_str());
#else
	(void)when;
#endif
}

// game thread only (frame callback): the game reads these tables on its own thread; changed in a safe order -
// stage records are added BEFORE their ids reach the order list / grids and leave AFTER the ids are gone
void apply_tables()
{
	const uintptr_t b = t7::exe_base();
	uint64_t st = 0, ot = 0;
	t7::rd(b + kStageTable, st), t7::rd(b + kOrderTable, ot);
	const uintptr_t field = image_field(uintptr_t(st)), ofield = image_field(uintptr_t(ot));
	if (!field || !ofield)
		return;
	TableState &T = g_tables;
	if (T.applied == "moved")
		return; // logged once; Custom Slots stay off this session
	uint64_t cur = 0, ocur = 0;
	t7::rd(field, cur), t7::rd(ofield, ocur);
	if (!T.orig)
	{
		uint64_t rows = 0;
		if (!cur || !ocur || !t7::rd(uintptr_t(ocur) + 8, rows) || (rows & 0xFFFF) == 0 || (rows & 0xFFFF) > 8)
			return; // not loaded yet
		T.field = field, T.orig = uintptr_t(cur), T.ofield = ofield, T.oorig = uintptr_t(ocur), T.rows = T.rows_now = int(rows & 0xFFFF);
		t7::rd(T.orig + 8, T.orig_count);
		T.cells.assign(size_t(T.rows) * 11, 0xFF);
		t7::safe_copy(T.cells.data(), T.oorig + 0x10, T.cells.size());
		logf("csf: stage table %llu records, Stage Select order %d rows of 11", T.orig_count & 0xFFFF, T.rows);
		for (int r = 0; r < T.rows; ++r)
		{
			char l[64] = {};
			for (int c = 0; c < 11; ++c)
				snprintf(l + 3 * c, 4, "%02X ", T.cells[size_t(r) * 11 + c]);
			logf("csf:   order row %d: %s", r, l);
		}
	}
	if (T.field != field || T.ofield != ofield)
		return logf("csf: the stage tables moved - Custom Slots off this session"), g_fight_slots.clear(), void(T.applied = "moved");
	// the game RELOADED a table (author's crashes 2026-12-04 02:10 .. 02:33: the stage table image in the field was no
	// longer ours -> the grid's Custom Slot ids found no record -> empty / garbage art codes -> the engine's fatal
	// "LoadPackageAsync ... SS_ST_RND_<garbage>"): its new image is the new original; everything is applied again
	if ((T.written && cur != T.written) || (T.owritten && ocur != T.owritten))
	{
		uint64_t rows = 0;
		if (!cur || !ocur || !t7::rd(uintptr_t(ocur) + 8, rows) || (rows & 0xFFFF) == 0 || (rows & 0xFFFF) > 8)
			return; // mid-reload
		logf("csf: the game reloaded its stage tables (stage %s, order %s) - Custom Slots applied again",
			cur != T.written ? "new" : "same", ocur != T.owritten ? "new" : "same");
		if (cur != T.written)
			T.orig = uintptr_t(cur), t7::rd(T.orig + 8, T.orig_count);
		if (ocur != T.owritten)
		{
			T.oorig = uintptr_t(ocur), T.rows = T.rows_now = int(rows & 0xFFFF);
			T.cells.assign(size_t(T.rows) * 11, 0xFF);
			t7::safe_copy(T.cells.data(), T.oorig + 0x10, T.cells.size());
		}
		T.written = T.owritten = 0, T.slots_now.clear(), T.applied = "?";
	}
	// what should be there
	const bool online = online_now();
	std::vector<std::pair<int, int>> slots; // custom id, base id
	std::map<int, std::pair<int, std::wstring>> slot_info; // custom id -> slot number, name (4.7)
	std::string sig = online ? "online" : "";
	if (!online)
	{
		std::lock_guard lk(g_mx);
		for (const Mod &m : g_mods)
			if (m.choice == kCustomSlot && m.custom_id >= 0 && m.stage_id >= 0)
				slot_info[m.custom_id] = { m.slot, m.name },
				slots.push_back({ m.custom_id, m.stage_id }), sig += std::to_string(m.custom_id) + ":" + std::to_string(m.stage_id) + ",",
					note_name(m.custom_id, m.name); // 4.5d: its text name
		sig += "art" + std::to_string(g_art_gen.load()); // W4 4.5: newly mounted art codes -> the records again
	}
	if (sig == T.applied)
		return;
	// the order cells: the game's empty cells (0xFF) in reading order, then a 4th row when more slots need it (W4 4.4)
	size_t empty = 0;
	for (uint8_t c : T.cells)
		empty += c == 0xFF;
	// NO 4th row in the game's data (2026-12-04, two crashes on reaching Stage Select): the Stage Select object keeps
	// the cursor's row limits in a FIXED table for 3 rows (+0x19C, 3 x 0xC; +0x1C0 first used row, +0x1C8 a pointer)
	// and 0x52E0A9 reads the three rows unrolled - 4 rows overwrite the fields after it. Extra slots wait (4.4 design).
	const int rows = T.rows;
	(void)empty;
	std::vector<uint8_t> cells = T.cells;
	cells.resize(size_t(rows) * 11, 0xFF);
	size_t next = 0;
	for (uint8_t &c : cells)
		if (c == 0xFF && next < slots.size())
			c = uint8_t(slots[next++].first);
	// only the slots that get a game cell have records (+ the row-4 extras); records first, then the ids
	const std::vector<std::pair<int, int>> in_cells(slots.begin(), slots.begin() + std::ptrdiff_t(next));
	std::vector<std::pair<int, int>> both = T.slots_now; // old + new records while the order changes
	for (const auto &s : in_cells)
		if (std::find(both.begin(), both.end(), s) == both.end())
			both.push_back(s);
	write_records(both);
	// the order list image (header + cells + the original's tail; row count = rows)
	uintptr_t oimg = T.oorig;
	if (next || rows != T.rows)
	{
		uint8_t *obuf = new uint8_t[0x10 + cells.size() + 0x40]; // never freed
		t7::safe_copy(obuf, T.oorig, 0x10);
		const uint16_t rw = uint16_t(rows);
		memcpy(obuf + 8, &rw, 2);
		memcpy(obuf + 0x10, cells.data(), cells.size());
		t7::safe_copy(obuf + 0x10 + cells.size(), T.oorig + 0x10 + T.cells.size(), 0x40);
		oimg = uintptr_t(obuf);
	}
	*reinterpret_cast<volatile uint64_t *>(T.ofield) = oimg;
	T.owritten = oimg;
	patch_grids(uintptr_t(ot), cells, rows);
	// now the records of slots that are no longer in a cell can go
	T.slots_now = in_cells, T.rows_now = rows, T.applied = sig;
	g_row4_ids.clear(), g_row4_base.clear();
	for (size_t i = next; i < slots.size() && g_row4_ids.size() < 11; ++i)
		g_row4_ids.push_back(slots[i].first), g_row4_base.push_back(slots[i].second);
	// W4 4.7: the Custom Slots a fight can be set up on now, in slot order (fight_slots)
	g_fight_slots.clear();
	for (size_t i = 0; i < slots.size() && i < next + 11; ++i)
	{
		FightSlot f;
		f.id = slots[i].first, f.base = slots[i].second, f.row4 = i >= next;
		if (const auto it = slot_info.find(f.id); it != slot_info.end())
			f.slot = it->second.first, f.wname = it->second.second, f.name = narrow(f.wname);
		g_fight_slots.push_back(f);
	}
	std::sort(g_fight_slots.begin(), g_fight_slots.end(), [](const FightSlot &a, const FightSlot &b) { return a.slot < b.slot; });
	// ... and the built-in Jukebox's stage list: an entry per Custom Slot, in slot order, after Island Paradise (author
	// 2026-12-05); its assignments belong to the stage's NAME
	if (jbx::g_active.load())
	{
		std::vector<const wchar_t *> names;
		std::vector<int> bases;
		for (const FightSlot &f : g_fight_slots)
			names.push_back(f.wname.c_str()), bases.push_back(f.base);
		jb::embed_custom_stages(names.data(), bases.data(), int(names.size()));
	}
	write_records(in_cells);
#ifndef T7_PUBLIC
	{ // dev (2026-12-04, crash 15): the records' fields - the game's image and ours, with the strings they reach
		auto dump = [](const char *tag, uintptr_t img, int idx) {
			const uintptr_t r = img + 0x10 + uintptr_t(idx) * 0x50;
			std::string l;
			for (int f = 0; f < 0x50; f += 8)
			{
				uint64_t v = 0;
				t7::rd(r + f, v);
				char s[40] = {};
				char b[96];
				if (f && v < 0x100000 && (f == 8 || f == 0x10 || f >= 0x28 && f <= 0x40) && t7::safe_copy(s, img + uintptr_t(v), 24))
				{
					for (char &c : s)
						if (c && (c < 0x20 || c > 0x7E))
							c = '?';
					snprintf(b, sizeof b, " +%02X=%llX'%.24s'", f, v, s);
				}
				else
					snprintf(b, sizeof b, " +%02X=%llX", f, v);
				l += b;
			}
			logf("csf: dev rec %s #%d @%p:%s", tag, idx, reinterpret_cast<void *>(r), l.c_str());
		};
		uint64_t now_img = 0;
		t7::rd(T.field, now_img);
		const int n = int(T.orig_count & 0xFFFF);
		logf("csf: dev stage image orig %p, now %p, %d records", reinterpret_cast<void *>(T.orig), reinterpret_cast<void *>(now_img), n);
		dump("orig", T.orig, 0);
		for (const auto &[id, base] : T.slots_now)
			for (int i = 0; i < n; ++i)
			{
				uint8_t rid = 0;
				if (t7::rd(T.orig + 0x10 + uintptr_t(i) * 0x50, rid) && rid == uint8_t(base))
					dump("orig base", T.orig, i);
			}
		uint16_t cnt = 0;
		t7::rd(uintptr_t(now_img) + 8, cnt);
		for (int i = n; i < int(cnt); ++i)
			dump("ours", uintptr_t(now_img), i);
	}
#endif
	logf("csf: tables %s - %zu Custom Slot record(s), %zu in the game's cells, %zu in our 4th row", online ? "back to the game's own (online)" : "set",
		slots.size(), next, g_row4_ids.size());
}

// ---------------------------------------------------------------- 4.4: the Stage Select movie's 4th row
// The movie is ActionScript 3 (W4 4.4 recon): its panels are instances of SW_UI_StageSelect_fla.ThumbPanel_mc_33 named
// ThumbArea_mc.Panel00..32 (the game finds them by name: StageSelect_mc.ThumbArea_mc.Panel%02d); rows 93 apart, columns
// 156 apart. For a 4th row: 11 new instances (GFx Movie::CreateObject = slot 0x170 of [movie+0x18]'s vtable,
// 0x20C1810), named Panel33..43 (object interface SetMember, slot 0x28), ThumbArea_mc.addChild, placed one row below
// row 3. Their thumbnail clip (Rep_SS_ST_S_mc: one frame per image slot, labels Panel00..32 - no spare image slots)
// shows the base stage's cell image. The author's mockup: everything from the bottom row up moves up one row
// (ThumbArea_mc, StagePanel_mc, InfoPanel_mc); guides / markers / background stay.
constexpr double kRowStep = 93.0;
struct MovieDone
{
	uintptr_t wrapper = 0;
	int rows = 0;
	ULONGLONG seen = 0, first = 0;
	bool made = false;
	bool l_done = false; // StageSelect_mc moved up
};
std::vector<MovieDone> g_ss_done; // game thread

bool get_xy(uintptr_t w, const std::string &path, double &x, double &y)
{
	hud::DisplayInfo di;
	if (!hud::clip_info(w, path.c_str(), di, 0))
		return false;
	x = hud::di_d(di, 0x00), y = hud::di_d(di, 0x08);
	return true;
}
bool set_xy(uintptr_t w, const std::string &path, double x, double y)
{
	hud::DisplayInfo di;
	if (!hud::clip_info(w, path.c_str(), di, 0))
		return false;
	hud::di_d(di, 0x00) = x, hud::di_d(di, 0x08) = y;
	return hud::clip_info(w, path.c_str(), di, 1 | 2);
}

std::string vanilla_art_code(int id); // stages_art.hpp
// Infinite Azure's stage id (the record whose art code is "20"); -1 = not found
int ia_stage_id()
{
	static int id = -2;
	if (id == -2)
	{
		id = -1;
		for (int i = 0; i < 0x60 && id < 0; ++i)
			if (vanilla_art_code(i) == "20")
				id = i;
	}
	return id;
}

// ---- W4 4.5b C: a row-4 panel's OWN grid thumbnail. The movie's 33 image slots (Rep_SS_ST_S_00..32) are all bound to
// the game's cells, so the panel gets a flash.display.Loader that loads the slot's SS_ST_S texture through the
// game's img:// support. How the game reads the address (LoadProtocolImage 0xF4B110 -> LoadImageFile 0xF4A530 ->
// loader 0xF4AF70 -> resolver 0xF41910): "img://X" -> "/ package//X" -> name "/X" -> package = before the first
// '.', object = after it, found in memory or loaded. So the address is the object path WITHOUT its leading slash;
// "img:///Game/..." (package "//Game/...") or a name without '.' ends in UE's fatal "LoadPackageAsync ... ''"
// (author's 4 crashes 2026-12-04 / 05). Only made for a texture the set-up batch has loaded (row4_thumb_code), so
// nothing is loaded here. The Loader sits in the panel's thumbnail clip (Rep_SS_ST_S_mc, image centred on its
// origin - author's screenshot 2026-12-05 00:19: at (0, 0) it hung down-right by half the size), over the borrowed
// Infinite Azure frame, which stays as the fallback.
std::string row4_thumb_code(uintptr_t w, size_t k); // defined with the row-4 art (below)
bool get_num(uintptr_t w, const std::string &path, double &out)
{
	uintptr_t mw = 0;
	if (!w || !t7::rd(w + 0x50, mw) || !mw)
		return false;
	const uintptr_t movie = gb::fn<uintptr_t(__fastcall *)(uintptr_t)>(hud::kGetMovie)(mw);
	if (!movie)
		return false;
	hud::GfxValue v;
	gb::fn<void(__fastcall *)(uintptr_t, hud::GfxValue *, const char *)>(hud::kGetVariable)(movie, &v, path.c_str());
	const uint32_t ty = v.type & 0x4F; // 3 int, 4 unsigned, 5 number (double)
	if (ty == 5)
		std::memcpy(&out, &v.data, 8);
	else if (ty == 3)
		out = double(int32_t(v.data));
	else if (ty == 4)
		out = double(uint32_t(v.data));
	else
		return false;
	return true;
}
using GfxCreateFn = void(__fastcall *)(uintptr_t, hud::GfxValue *, const char *, const hud::GfxValue *, unsigned);
void gfx_release(hud::GfxValue &v)
{
	if (v.iface && ((v.type >> 6) & 1))
		reinterpret_cast<void(__fastcall *)(uintptr_t, hud::GfxValue *, uintptr_t)>(*reinterpret_cast<uintptr_t *>(
			*reinterpret_cast<uintptr_t *>(v.iface) + 0x10))(v.iface, &v, v.data);
}
bool add_thumb(uintptr_t w, uintptr_t impl, GfxCreateFn create, const std::string &clip, const std::string &code)
{
	static const char kName[] = "csf_thumb";
	double x, y, cw = 0, ch = 0;
	if (get_xy(w, clip + "." + kName, x, y))
		return true; // already there
	for (const char c : code) // the address must stay a valid object path (see above)
		if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_'))
			return false;
	if (code.empty() || !get_num(w, clip + ".width", cw) || !get_num(w, clip + ".height", ch) || cw < 8 || ch < 8)
		return false;
	hud::GfxValue ld;
	create(impl, &ld, "flash.display.Loader", nullptr, 0);
	if (!ld.iface || (ld.type & 0x0F) < 8)
		return false;
	hud::GfxValue s;
	s.type = 6, s.data = uintptr_t(kName);
	reinterpret_cast<bool(__fastcall *)(uintptr_t, uintptr_t, const char *, const hud::GfxValue *, bool)>(
		*reinterpret_cast<uintptr_t *>(*reinterpret_cast<uintptr_t *>(ld.iface) + 0x28))(ld.iface, ld.data, "name", &s, true);
	gbm::GVal arg;
	std::memcpy(&arg, &ld, sizeof ld);
	gb::fn<uintptr_t(__fastcall *)(uintptr_t, const char *, gbm::GVal *, int)>(gbm::kInvoke)(w, (clip + ".addChild").c_str(), &arg, 1);
	gfx_release(ld);
	if (!set_xy(w, clip + "." + kName, -cw / 2, -ch / 2))
		return false;
	char url[256];
	snprintf(url, sizeof url, "img://Game/UI_common/Texture2D/ReplaceImages/SS_ST_S/SS_ST_S_%s.SS_ST_S_%s", code.c_str(), code.c_str());
	hud::GfxValue u, rq;
	u.type = 6, u.data = uintptr_t(url);
	create(impl, &rq, "flash.net.URLRequest", &u, 1);
	if (!rq.iface || (rq.type & 0x0F) < 8)
		return false;
	std::memcpy(&arg, &rq, sizeof rq);
	gb::fn<uintptr_t(__fastcall *)(uintptr_t, const char *, gbm::GVal *, int)>(gbm::kInvoke)(
		w, (clip + "." + kName + ".load").c_str(), &arg, 1);
	gfx_release(rq);
	return true;
}

// The cursor clips above the row-4 panels (author 2026-12-05: on row 4 the cursor's outline showed but not its red /
// blue tint over the picture - the panels are added last, so they covered the cursor's fill): addChild of a clip
// that is already a child moves it to the front; both cursors, in their own order (getChildIndex).
int raise_cursors(uintptr_t w, const std::string &ta)
{
	uintptr_t mw = 0;
	if (!w || !t7::rd(w + 0x50, mw) || !mw)
		return 0;
	const uintptr_t movie = gb::fn<uintptr_t(__fastcall *)(uintptr_t)>(hud::kGetMovie)(mw);
	if (!movie)
		return 0;
	struct C { hud::GfxValue v; double idx = -1; bool ok = false; } c[2];
	const char *const names[2] = { ".Cursor_Red_mc", ".Cursor_Blue_mc" };
	for (int i = 0; i < 2; ++i)
	{
		gb::fn<void(__fastcall *)(uintptr_t, hud::GfxValue *, const char *)>(hud::kGetVariable)(movie, &c[i].v, (ta + names[i]).c_str());
		c[i].ok = (c[i].v.type & 0x8F) == 0xA && c[i].v.iface; // a display object
		if (!c[i].ok)
			continue;
		hud::GfxValue res;
		gb::fn<bool(__fastcall *)(uintptr_t, const char *, hud::GfxValue *, hud::GfxValue *, int)>(teamhud::kInvokeR)(
			w, (ta + ".getChildIndex").c_str(), &res, &c[i].v, 1);
		const uint32_t ty = res.type & 0x4F;
		if (ty == 5)
			std::memcpy(&c[i].idx, &res.data, 8);
		else if (ty == 3 || ty == 4)
			c[i].idx = double(int32_t(res.data));
		gfx_release(res);
	}
	int n = 0;
	const int first = c[0].idx <= c[1].idx ? 0 : 1;
	for (const int i : { first, 1 - first })
		if (c[i].ok)
		{
			gbm::GVal arg;
			std::memcpy(&arg, &c[i].v, sizeof c[i].v);
			gb::fn<uintptr_t(__fastcall *)(uintptr_t, const char *, gbm::GVal *, int)>(gbm::kInvoke)(w, (ta + ".addChild").c_str(), &arg, 1);
			++n;
		}
	for (C &x : c)
		gfx_release(x.v);
	return n;
}

// 11 panels in a 4th row; false = not ready yet (try again next frame)
bool add_row(uintptr_t w, const std::vector<uint8_t> &cells)
{
	const std::string ta = "_root.StageSelect_mc.ThumbArea_mc";
	double x22, y22, x0, y0;
	if (!get_xy(w, ta + ".Panel22", x22, y22) || !get_xy(w, ta + ".Panel00", x0, y0))
		return false;
	uintptr_t mw = 0;
	t7::rd(w + 0x50, mw);
	const uintptr_t movie = mw ? gb::fn<uintptr_t(__fastcall *)(uintptr_t)>(hud::kGetMovie)(mw) : 0;
	uint64_t impl = 0, vt = 0, create = 0;
	if (!movie || !t7::rd(movie + 0x18, impl) || !impl || !t7::rd(uintptr_t(impl), vt) || !t7::rd(uintptr_t(vt + 0x170), create) ||
		create - t7::exe_base() != 0x20C1810)
		return logf("csf: Stage Select: CreateObject not where expected - no 4th row"), true;
	using CreateFn = void(__fastcall *)(uintptr_t, hud::GfxValue *, const char *, const hud::GfxValue *, unsigned);
	int made = 0, thumbs = 0;
	for (int k = 0; k < 11; ++k)
	{
		char nm[16];
		snprintf(nm, sizeof nm, "Panel%02d", 33 + k);
		const std::string path = ta + "." + nm;
		double tx, ty;
		if (!get_xy(w, path, tx, ty)) // not made yet for this movie
		{
			hud::GfxValue v;
			reinterpret_cast<CreateFn>(create)(uintptr_t(impl), &v, "SW_UI_StageSelect_fla.ThumbPanel_mc_33", nullptr, 0);
			if (!v.iface || (v.type & 0x0F) < 8)
				continue;
			const uintptr_t ivt = *reinterpret_cast<uintptr_t *>(v.iface);
			hud::GfxValue s;
			s.type = 6, s.data = uintptr_t(nm);
			reinterpret_cast<bool(__fastcall *)(uintptr_t, uintptr_t, const char *, const hud::GfxValue *, bool)>(
				*reinterpret_cast<uintptr_t *>(ivt + 0x28))(v.iface, v.data, "name", &s, true);
			gbm::GVal arg;
			std::memcpy(&arg, &v, sizeof v);
			gb::fn<uintptr_t(__fastcall *)(uintptr_t, const char *, gbm::GVal *, int)>(gbm::kInvoke)(w, (ta + ".addChild").c_str(), &arg, 1);
			if ((v.type >> 6) & 1)
				reinterpret_cast<void(__fastcall *)(uintptr_t, hud::GfxValue *, uintptr_t)>(*reinterpret_cast<uintptr_t *>(ivt + 0x10))(v.iface, &v, v.data);
		}
		const double x = x0 + 156.0 * k, y = y22 + kRowStep;
		if (!set_xy(w, path, x, y))
			continue;
		++made;
		// its thumbnail: the movie has 33 image slots, all bound to the game's cells - a row-4 panel shows Infinite
		// Azure's cell image (author 2026-12-04: the fallback for row-4 slots = Infinite Azure's thumbnail)
		const uint8_t id = 33 + k < int(cells.size()) ? cells[size_t(33 + k)] : 0xFF;
		int base_cell = -1;
		if (id != 0xFF)
			if (const int ia = ia_stage_id(); ia >= 0)
				for (size_t c = 0; c < 33 && c < g_tables.cells.size(); ++c)
					if (g_tables.cells[c] == uint8_t(ia))
						base_cell = int(c);
		if (id == 0xFF) // no stage: the panel's own "Off" frame, as the game shows its empty cells
			gb::fn<void(__fastcall *)(uintptr_t, const char *, const char *)>(teamhud::kGotoAndStop)(w, path.c_str(), "Off");
		if (base_cell >= 0)
		{
			char label[16];
			snprintf(label, sizeof label, "Panel%02d", base_cell);
			gb::fn<void(__fastcall *)(uintptr_t, const char *, const char *)>(teamhud::kGotoAndStop)(w, (path + ".Rep_SS_ST_S_mc").c_str(), label);
		}
		if (id != 0xFF) // 4.5b C: its own thumbnail on top, when the set-up batch has loaded it
			if (const std::string code = row4_thumb_code(w, size_t(k)); !code.empty())
				thumbs += add_thumb(w, uintptr_t(impl), reinterpret_cast<GfxCreateFn>(create), path + ".Rep_SS_ST_S_mc", code);
	}
	const int raised = raise_cursors(w, ta);
	logf("csf: Stage Select: 4th row of %d panels, %d with their own thumbnail, %d cursor clip(s) raised above them", made, thumbs, raised);
	return true;
}

// game thread, every frame: the tables, then every Stage Select movie gets its 4th row once
void frame()
{
	apply_tables();

	const ULONGLONG now = GetTickCount64();
	if (g_tables.rows == 3 && g_row4_ids.size())
	{
		std::vector<uint8_t> cells(44, 0xFF); // the panels' own view: rows 0-2 as the game has them + our row 4
		{
			uint64_t ocur = 0;
			t7::rd(g_tables.ofield, ocur);
			t7::safe_copy(cells.data(), uintptr_t(ocur) + 0x10, 33);
		}
		for (size_t k = 0; k < g_row4_ids.size() && k < 11; ++k)
			cells[33 + k] = uint8_t(g_row4_ids[k]);
		const int rows = 4;
		tourney::for_each_loaded_movie([&](uintptr_t w, const std::wstring &n) {
			if (n.find(L"SW_UI_StageSelect") == std::wstring::npos)
				return;
			// not while the game's Stage Select set-up runs (author's crashes 2026-12-04 01:27 / 01:28 / 01:40: the row was
			// added the moment the movie appeared; 02:10 again with no wait): made on the first frame after the game's
			// first cursor refresh of this screen (~65 ms in), or after 1.5 s if that refresh is not seen
			for (MovieDone &md : g_ss_done)
				if (md.wrapper == w)
				{
					md.seen = now;
					// the layout one row up (the author's mockup) = the PARENT StageSelect_mc, on the movie's first frame
					// (author's tests 2026-12-04 02:41 .. 03:17): the screen's opening animation is StageSelect_mc's own
					// timeline (frames 1-50, ~0.87 s) tweening ThumbArea (y 174 -> 300, alpha), StagePanel (x 300 -> 164,
					// alpha 0 -> 100) and InfoPanel (alpha); a script write to one of them during it was overwritten
					// (ThumbArea) or took it out of the animation (StagePanel / InfoPanel stayed invisible). The root
					// timeline does not animate StageSelect_mc, so moving it leaves the tweens intact - no wait, no jump.
					if (!md.l_done)
					{
						double x, y;
						if (get_xy(w, "_root.StageSelect_mc", x, y) && set_xy(w, "_root.StageSelect_mc", x, y - kRowStep))
							md.l_done = true;
					}
					// the panels after the game's first cursor refresh of the screen (~80 ms in; earlier, during its
					// set-up, crashed - 2026-12-04 01:27 .. 01:40), or after 2 s if no refresh is seen
					if (!md.made && (g_ss_refresh_tick.load() > md.first || now - md.first >= 2000) && add_row(w, cells))
						md.made = true, logf("csf: Stage Select: layout up at frame 1, 4th row %llu ms in", now - md.first);
					return;
				}
			g_ss_done.push_back({ w, rows, now, now, false });
			logf("csf: Stage Select movie seen (wrapper %p)", reinterpret_cast<void *>(w));
			dev_fields("Stage Select opens");
		});
	}
	// forget movies that are gone (a new Stage Select = a new wrapper; an address may be reused)
	g_ss_done.erase(std::remove_if(g_ss_done.begin(), g_ss_done.end(), [&](const MovieDone &md) { return now - md.seen > 1000; }),
		g_ss_done.end());
}

// ---------------------------------------------------------------- 4.4: our 4th row's cursor
// The game's Stage Select stays at 3 rows (its object holds 3 rows of cursor limits). Down on the bottom row enters
// OUR row 4 (the game never sees that Down): the game's cursor stays parked on its bottom-row cell, whose id byte (both
// grids) becomes the hovered row-4 stage while we are there - so the game's own preview / name / info show it and the
// game's own Confirm picks it (its thumbnail was bound when the screen opened and does not change). A changed hover
// forces the game's "cursor moved" refresh (previous column = -1). Left / Right move along row 4, Up goes back; the
// cursor clips are moved onto the row-4 panel. The parked byte goes back on Up, Cancel, a new Stage Select or the
// fight set-up. Stage Select object: cursor column +0x178, row +0x17C, previous +0x180 / +0x184, columns +0x168, rows
// +0x16C, movie wrapper +0x20; its input reads return to exe+0x52E0FB (held) / 0x52E111 (pressed).
constexpr uintptr_t kSsRefresh = 0x52F060, kRetSsHeld = 0x52E0FB, kRetSsPressed = 0x52E111;
constexpr uint32_t kBtnUp = 1, kBtnDown = 2, kBtnLeft = 4, kBtnRight = 8, kBtnConfirm = 0x1000;
std::atomic<uintptr_t> g_ss_obj{ 0 };
struct Row4
{
	bool on = false;
	int k = 0;              // hovered row-4 index
	int col = -1, row = -1; // the parked game cell
	uint8_t saved = 0xFF;   // its own id
	bool parked = false;    // the byte is swapped now
} g_r4; // game thread

// W4 4.5b (B): a row-4 fight is set up as its BASE stage, so the VS / loading screen showed the base stage's name +
// thumbnail (SS_ST_*_<the base record's art code>). From Confirm on a row-4 slot until Stage Select / Character Select
// opens again, the base record in OUR table copy carries the slot's art code (generated, only in csf_art - no second
// copy of any game file, unlike the 21:02 crash) and (4.5d) its text name key. Only with the text fields as pointers
// (the game converts them once, before any Stage Select).
struct RecSwap { uintptr_t field = 0; uint64_t saved = 0; uintptr_t field2 = 0; uint64_t saved2 = 0; int base = -1, custom = -1; } g_rswap;
std::mutex g_rswap_mx;
void restore_record()
{
	std::lock_guard lk(g_rswap_mx);
	if (!g_rswap.field && !g_rswap.field2)
		return;
	if (g_tables.written)
	{
		uint64_t live = 0;
		t7::rd(g_tables.field, live);
		if (live == g_tables.written) // still our image (a rebuilt one starts clean)
		{
			if (g_rswap.field)
				*reinterpret_cast<volatile uint64_t *>(g_rswap.field) = g_rswap.saved;
			if (g_rswap.field2)
				*reinterpret_cast<volatile uint64_t *>(g_rswap.field2) = g_rswap.saved2;
		}
	}
	logf("csf: row 4: base record's art code and name restored");
	g_rswap = {};
}
void record_art(int base, int custom)
{
	restore_record();
	static std::map<int, std::string> codes; // stable strings (the table points at them)
	const std::string code = art_code_for(custom);
	if (!g_tables.written)
		return;
	uint64_t live = 0, ss = 0;
	if (!t7::rd(g_tables.field, live) || live != g_tables.written || !t7::rd(uintptr_t(live), ss) || ss < 0x100000)
		return logf("csf: row 4: table not converted yet - the fight shows its base stage's name");
	uint16_t cnt = 0;
	t7::rd(uintptr_t(live) + 8, cnt);
	for (size_t r = 0; r < cnt; ++r)
	{
		uint8_t id = 0xFF;
		const uintptr_t rec = uintptr_t(live) + 0x10 + r * 0x50;
		if (!t7::rd(rec, id) || id != uint8_t(base))
			continue;
		std::lock_guard lk(g_rswap_mx);
		if (!code.empty())
		{
			std::string &s = codes[custom];
			s = code;
			g_rswap.field = rec + 0x10;
			t7::rd(g_rswap.field, g_rswap.saved);
			*reinterpret_cast<volatile uint64_t *>(g_rswap.field) = uint64_t(uintptr_t(s.c_str()));
		}
		const char *nk = nullptr; // 4.5d: the slot's text name
		{
			std::lock_guard nl(g_name_mx);
			std::string &k = g_name_keys[custom];
			if (k.empty())
				k = name_key(custom);
			nk = k.c_str();
		}
		g_rswap.field2 = rec + 0x28;
		t7::rd(g_rswap.field2, g_rswap.saved2);
		g_rswap.base = base, g_rswap.custom = custom, ++g_route_gen;
		*reinterpret_cast<volatile uint64_t *>(g_rswap.field2) = uint64_t(uintptr_t(nk));
		logf("csf: row 4: base stage %d's record shows art code %s and name key %s for the fight", base, code.empty() ? "(base)" : code.c_str(), nk);
		return;
	}
}

void put_cell(int col, int row, uint8_t v) // both grids (rows the game built)
{
	uint64_t ot = 0;
	t7::rd(t7::exe_base() + kOrderTable, ot);
	for (uintptr_t g : { uintptr_t(0x40), uintptr_t(0x58) })
	{
		uint64_t arr = 0, end = 0, rowp = 0;
		if (!ot || !t7::rd(uintptr_t(ot) + g, arr) || !arr || !t7::rd(uintptr_t(ot) + g + 8, end) || int((end - arr) / 0x18) <= row ||
			!t7::rd(uintptr_t(arr + 0x18 * row), rowp) || !rowp)
			continue;
		*reinterpret_cast<volatile uint8_t *>(rowp + col) = v;
	}
}

// W4 4.5b (A): the hovered row-4 slot's OWN preview. The game's per-stage entries (obj+0x28: a vector of entry
// pointers, built by the set-up for the ids on the grid; entry +08 id, +10 art code (char *), +18 still, +20 Random
// image, +28 grid thumbnail, +30 map, +38 title) feed the cursor refresh (still / map / title, 0x52F22A..) and the
// entry's own task 0x52E770, which builds the preview movie "StageSelect_<+10>" while the entry is hovered. The parked
// cell holds the BASE id, so while a row-4 slot is hovered the base entry gets the slot's art code + textures (loaded
// like the game's: 0x454D80(movie wrapper, "/Game/.../SS_ST_X_<code>.SS_ST_X_<code>") - kept by the wrapper's list,
// freed with the game's own). Restored on Up / Left / Right / Cancel (the screen is alive); a closing screen drops
// its entries with ours in them - harmless (the wrapper's own textures, our static strings).
constexpr uintptr_t kSsLoadTex = 0x454D80, kSsLoadWait = 0x454E50; // request a texture / the load wait
struct R4Art { std::string code; uintptr_t tex[4] = {}; uintptr_t thumb = 0; bool thumb_ok = false; }; // +18 still, +20 Random image, +30 map, +38 title; the grid thumbnail (4.5b C)
std::set<std::string> g_code_strs; // the art code strings entries point at (never erased: stable addresses)
std::vector<R4Art> g_r4art;  // per row-4 index (game thread)
uintptr_t g_r4art_w = 0;     // the movie wrapper they were loaded with
struct EntrySwap { uintptr_t o = 0, entry = 0; uint64_t saved[5] = {}; } g_eswap; // +10 +18 +20 +30 +38
constexpr int kEntryOff[5] = { 0x10, 0x18, 0x20, 0x30, 0x38 };

// once per screen: every row-4 slot's own still, Random image, map and title, REQUESTED (0x454D80: the result is a
// request whose first field becomes the texture) inside Stage Select's set-up, right before the set-up's one
// load wait (0x454E50 called from exe+0x52DDE5) - so the game's own batch completes ours too. 2026-12-04 tries:
// requests at cursor time with no wait -> empty textures + the preview movie never finished -> stuck cursor;
// a second wait of our own from the cursor refresh -> never returned, Stage Select stuck at open.
constexpr uintptr_t kSsSetupWaitRet = 0x52DDEA;
using SsWaitFn = void(__fastcall *)(uintptr_t, uintptr_t);
SsWaitFn g_ss_wait_orig = nullptr;
std::vector<std::string> g_r4codes;

void request_row4(uintptr_t w)
{
	g_r4art_w = w, g_r4art.assign(g_row4_ids.size(), R4Art{}), g_r4codes.assign(g_row4_ids.size(), std::string());
	for (size_t k = 0; k < g_row4_ids.size(); ++k)
	{
		g_r4codes[k] = art_code_for(g_row4_ids[k]);
		if (g_r4codes[k].empty())
			continue;
		static const char *kKind[4] = { "L", "RND", "MAP", "NAME" };
		for (int i = 0; i < 4; ++i)
		{
			char path[256];
			snprintf(path, sizeof path, "/Game/UI_common/Texture2D/ReplaceImages/SS_ST_%s/SS_ST_%s_%s.SS_ST_%s_%s", kKind[i], kKind[i],
				g_r4codes[k].c_str(), kKind[i], g_r4codes[k].c_str());
			g_r4art[k].tex[i] = gb::fn<uintptr_t(__fastcall *)(uintptr_t, const char *)>(kSsLoadTex)(w, path);
		}
		char sp[256]; // 4.5b C: its grid thumbnail, in memory for the panel's img:// Loader
		snprintf(sp, sizeof sp, "/Game/UI_common/Texture2D/ReplaceImages/SS_ST_S/SS_ST_S_%s.SS_ST_S_%s", g_r4codes[k].c_str(), g_r4codes[k].c_str());
		g_r4art[k].thumb = gb::fn<uintptr_t(__fastcall *)(uintptr_t, const char *)>(kSsLoadTex)(w, sp);
	}
}

void check_row4(ULONGLONG ms)
{
	for (size_t k = 0; k < g_r4art.size() && k < g_r4codes.size(); ++k)
	{
		if (g_r4codes[k].empty())
			continue;
		uint64_t tex[4] = {};
		for (int i = 0; i < 4; ++i)
			if (g_r4art[k].tex[i])
				t7::rd(g_r4art[k].tex[i], tex[i]);
		if (tex[0] && tex[2] && tex[3])
			g_r4art[k].code = g_r4codes[k];
		uint64_t th = 0;
		if (g_r4art[k].thumb)
			t7::rd(g_r4art[k].thumb, th);
		g_r4art[k].thumb_ok = th != 0;
		logf("csf: row 4: slot %zu's own preview art (code %s) %s, set-up wait %llu ms (still %p, map %p, title %p, thumbnail %p)", k,
			g_r4codes[k].c_str(), g_r4art[k].code.empty() ? "NOT loaded - base stage's preview" : "loaded", ms,
			reinterpret_cast<void *>(tex[0]), reinterpret_cast<void *>(tex[2]), reinterpret_cast<void *>(tex[3]), reinterpret_cast<void *>(th));
	}
}

// the art code of row-4 slot k when its grid thumbnail is loaded in THIS screen (wrapper w); else empty
std::string row4_thumb_code(uintptr_t w, size_t k)
{
	return g_r4art_w == w && k < g_r4art.size() && k < g_r4codes.size() && g_r4art[k].thumb_ok ? g_r4codes[k] : std::string();
}

void __fastcall ss_wait_hook(uintptr_t w, uintptr_t ctx)
{
	const bool setup = uintptr_t(_ReturnAddress()) == t7::exe_base() + kSsSetupWaitRet && w && !g_row4_ids.empty();
	if (setup)
		request_row4(w);
	const ULONGLONG t0 = GetTickCount64();
	g_ss_wait_orig(w, ctx);
	if (setup)
		check_row4(GetTickCount64() - t0);
}

void restore_entry()
{
	if (!g_eswap.entry)
		return;
	const uintptr_t o = g_eswap.o;
	uint64_t b = 0, e = 0;
	bool there = o == g_ss_obj.load() && t7::rd(o + 0x28, b) && t7::rd(o + 0x30, e) && b && e > b && (e - b) / 8 < 256;
	if (there)
	{
		there = false;
		for (uint64_t q = b; q < e && !there; q += 8)
		{
			uint64_t ent = 0;
			there = t7::rd(uintptr_t(q), ent) && ent == g_eswap.entry;
		}
	}
	if (there)
		for (int i = 0; i < 5; ++i)
			*reinterpret_cast<volatile uint64_t *>(g_eswap.entry + uintptr_t(kEntryOff[i])) = g_eswap.saved[i];
	g_eswap = {};
}

// the row-4 slot k's art onto its base stage's entry (nothing if its art is not generated / mounted)
void swap_entry(uintptr_t o, int k, int base)
{
	restore_entry();
	if (k < 0 || k >= int(g_row4_ids.size()))
		return;
	uint64_t w = 0;
	if (!t7::rd(o + 0x20, w) || !w)
		return;
	if (g_r4art_w != uintptr_t(w) || k >= int(g_r4art.size()))
		return; // not requested in this screen's set-up (ss_wait_hook)
	const R4Art &a = g_r4art[size_t(k)];
	if (a.code.empty())
		return; // no art of its own loaded: the base stage's preview (as before 4.5b)

	// the base entry
	uint64_t b = 0, e = 0, entry = 0;
	if (!t7::rd(o + 0x28, b) || !t7::rd(o + 0x30, e) || !b || e <= b || (e - b) / 8 > 256)
		return;
	for (uint64_t q = b; q < e && !entry; q += 8)
	{
		uint64_t ent = 0;
		int id = -1;
		if (t7::rd(uintptr_t(q), ent) && ent && t7::rd(uintptr_t(ent + 8), id) && id == base)
			entry = ent;
	}
	if (!entry)
		return;
	g_eswap.o = o, g_eswap.entry = uintptr_t(entry);
	for (int i = 0; i < 5; ++i)
		t7::rd(uintptr_t(entry) + uintptr_t(kEntryOff[i]), g_eswap.saved[i]);
	const char *cstr = g_code_strs.insert(a.code).first->c_str();
	const uint64_t now[5] = { uint64_t(uintptr_t(cstr)), a.tex[0], a.tex[1] ? a.tex[1] : g_eswap.saved[2], a.tex[2], a.tex[3] };
	for (int i = 0; i < 5; ++i)
		*reinterpret_cast<volatile uint64_t *>(uintptr_t(entry) + uintptr_t(kEntryOff[i])) = now[i];
}

void unpark(const char *why)
{
	if (!g_r4.parked)
		return;
	// only the grid tables: the Stage Select OBJECT may be gone by now (2026-12-05: "Stage Select closed" and the fight
	// set-up wrote its +0x180 here - into freed memory once the screen was down). Up sets +0x180 itself.
	put_cell(g_r4.col, g_r4.row, g_r4.saved);
	g_r4.parked = false;
	logf("csf: row 4: cell (%d, %d) back to stage %d (%s)", g_r4.col, g_r4.row, g_r4.saved, why);
}

void park(uintptr_t o)
{
	const int base = g_r4.k < int(g_row4_base.size()) ? g_row4_base[size_t(g_r4.k)] : -1;
	if (base < 0)
		return;
	put_cell(g_r4.col, g_r4.row, uint8_t(base)); // the base stage: it has the game's preview entry
	swap_entry(o, g_r4.k, base);                  // ... showing the row-4 slot's own art (4.5b)
	g_r4.parked = true;
	*reinterpret_cast<volatile int *>(o + 0x180) = -1; // "cursor moved": the game shows the hovered stage
}

void place_cursor(uintptr_t o)
{
	uint64_t w = 0;
	if (!t7::rd(o + 0x20, w) || !w)
		return;
	const std::string ta = "_root.StageSelect_mc.ThumbArea_mc";
	double x0, y0, x22, y22;
	if (!get_xy(uintptr_t(w), ta + ".Panel00", x0, y0) || !get_xy(uintptr_t(w), ta + ".Panel22", x22, y22))
		return;
	for (const char *c : { ".Cursor_Red_mc", ".Cursor_Blue_mc" })
		set_xy(uintptr_t(w), ta + c, x0 + 156.0 * g_r4.k, y22 + kRowStep);
}

// the stage id in a cell of the game's grid (0xFF = empty / unreadable)
uint8_t grid_cell(int col, int row)
{
	uint8_t v = 0xFF;
	uint64_t ot = 0, arr = 0, rowp = 0;
	t7::rd(t7::exe_base() + kOrderTable, ot);
	if (ot && t7::rd(uintptr_t(ot) + 0x40, arr) && arr && t7::rd(uintptr_t(arr + 0x18 * row), rowp) && rowp)
		t7::rd(uintptr_t(rowp + col), v);
	return v;
}

void (*g_prev_sel_filter)(uintptr_t, uint32_t *, bool) = nullptr;
void sel_filter(uintptr_t ra, uint32_t *out, bool trig)
{
	if (g_prev_sel_filter)
		g_prev_sel_filter(ra, out, trig);
	if (!out || (ra != kRetSsHeld && ra != kRetSsPressed))
		return;
	const uintptr_t o = g_ss_obj.load();
	static uintptr_t seen_o = 0;
	if (o != seen_o)
		seen_o = o, logf("csf: Stage Select input read (obj %p, read from exe+0x%llX)", reinterpret_cast<void *>(o), uint64_t(ra));
	int cols = 0, rows = 0, col = 0, row = 0;
	if (!o || g_row4_ids.empty() || !t7::rd(o + 0x168, cols) || !t7::rd(o + 0x16C, rows) || !t7::rd(o + 0x178, col) || !t7::rd(o + 0x17C, row) ||
		rows != 3 || cols != 11)
		return;
	const int n = int(g_row4_ids.size());
	int first = 0; // the game's first row with stages (+0x1C0; its own Down on the bottom row wraps to it)
	if (!t7::rd(o + 0x1C0, first) || first < 0 || first >= rows)
		first = 0;
	// The game reads "held, with its repeat pulses" first (+8 of its frame) and "pressed" second (+0x20). Left / Right:
	// pressed = one step, wrapping; else a repeat pulse = one step, stopping at the row's end. Up / Down: pressed only.
	// Row 4 does the same (author 2026-12-05: holding Left / Right did not scroll along row 4).
	static uint32_t held = 0;
	if (!trig)
		held = *out & (kBtnLeft | kBtnRight);
	if (!g_r4.on)
	{
		// Down on the bottom row / Up on the first row -> the row-4 slot of that column if there is one, else the game's
		// own wrap (author 2026-12-05; before, Down in a column without a slot went to the last slot)
		const bool down = trig && (*out & kBtnDown) && row == rows - 1 && col < n;
		const bool up = trig && !down && (*out & kBtnUp) && row == first && col < n && rows - 1 != first;
		if (down || up)
		{
			const int prow = rows - 1; // the parked cell: the bottom row's, in the cursor's column
			const uint8_t saved = grid_cell(col, prow);
			if (row != prow)
				*reinterpret_cast<volatile int *>(o + 0x17C) = prow; // the game's cursor: onto the cell that gets parked
			g_r4 = { true, std::min(col, n - 1), col, prow, saved, false };
			park(o);
			gbm::ui_sound(kCursorSound); // author 2026-12-04: moving onto row 4 was silent (the game never saw that Down)
			logf("csf: row 4 entered at %d (%s; cell (%d, %d) parked, its stage %d)", g_r4.k, down ? "Down" : "Up from the first row", col,
				prow, saved);
		}
		if (g_r4.on)
			*out &= ~(kBtnDown | kBtnUp | kBtnLeft | kBtnRight);
		return;
	}
	// in row 4: the game sees no directions; Confirm / Cancel pass (Confirm picks the parked = hovered stage)
	if (trig)
	{
		if (*out & kBtnUp)
		{
			restore_entry(), unpark("Up"), g_r4.on = false, gbm::ui_sound(kCursorSound);
			*reinterpret_cast<volatile int *>(o + 0x178) = std::min(g_r4.k, cols - 1); // straight up
			*reinterpret_cast<volatile int *>(o + 0x180) = -1;
		}
		else if (*out & kBtnDown) // author 2026-12-05: Down on row 4 wraps to the first row, same column
		{
			restore_entry(), unpark("Down"), g_r4.on = false, gbm::ui_sound(kCursorSound);
			int c = std::min(g_r4.k, cols - 1);
			while (c > 0 && grid_cell(c, first) == 0xFF) // as the game's own Down: the nearest stage to the left
				--c;
			*reinterpret_cast<volatile int *>(o + 0x178) = c;
			*reinterpret_cast<volatile int *>(o + 0x17C) = first;
			*reinterpret_cast<volatile int *>(o + 0x180) = -1;
		}
		else if (*out & (kBtnLeft | kBtnRight))
		{
			const int k = (g_r4.k + ((*out & kBtnRight) ? 1 : n - 1)) % n;
			if (k != g_r4.k)
				g_r4.k = k, park(o), gbm::ui_sound(kCursorSound);
		}
		else if (held == kBtnLeft || held == kBtnRight) // a repeat pulse: one step, no wrap
		{
			const int k = std::clamp(g_r4.k + (held == kBtnRight ? 1 : -1), 0, n - 1);
			if (k != g_r4.k)
				g_r4.k = k, park(o), gbm::ui_sound(kCursorSound);
		}
		held = 0;
		// Cancel: the game's own check (0x52F350, before these reads) opens its "back to Character Select?" dialog; No =
		// row 4 goes on as it is, Yes = its scene request -> on_scene puts everything back
		if ((*out & kBtnConfirm) && g_r4.on && g_r4.k < n)
		{
			const int pb = g_row4_base[size_t(g_r4.k)], pc = g_row4_ids[size_t(g_r4.k)];
			route_clear("a row-4 Confirm"), route_add(pb, pc);
			record_art(pb, pc);
			logf("csf: row 4: Confirm on Custom Slot id %d (base stage %d)", pc, pb);
		}
	}
	*out &= ~(kBtnDown | kBtnUp | kBtnLeft | kBtnRight);
	if (g_r4.on)
		place_cursor(o);
}

// the Stage Select object: from its "cursor moved" refresh 0x52F060(obj, ctx) (2026-12-04: a hook on the set-up
// 0x52D840 itself came with crashes inside the set-up - removed). The cursor always moves before the bottom row.
using SsRefreshFn = uint64_t(__fastcall *)(uintptr_t, uintptr_t);
SsRefreshFn g_ss_refresh_orig = nullptr;
uint64_t __fastcall ss_refresh_hook(uintptr_t obj, uintptr_t ctx)
{
	g_ss_refresh_tick = GetTickCount64() + 1; // + 1: strictly after the movie's first sighting in the same tick
	if (g_ss_obj.exchange(obj) != obj)
	{
		logf("csf: Stage Select object %p", reinterpret_cast<void *>(obj));
		g_r4.on = false, g_r4.parked = false, g_eswap = {}; // a new screen: nothing of ours is parked in it
	}
	const uint64_t r = g_ss_refresh_orig(obj, ctx);
	// the refresh puts the game's cursor onto its own (parked) cell: back onto the row-4 panel before anything is drawn
	// (author 2026-12-05: the parked row-3 cell flashed as hovered on every Left / Right along row 4 - the cursor sat
	// there until the next frame callback)
	if (g_r4.on)
		place_cursor(obj);
	return r;
}

// The game asks for another scene from Stage Select's "back to Character Select?" dialog (exe+0x52F44E): the screen is
// torn down next. Everything of ours in it is put back NOW, while its object lives, and the object is forgotten
// (author 2026-12-05: crash on going back from row 4 - until then the cell / entry stayed as they were and the frame
// callback kept moving the cursor clips through the object for as long as the movie was still listed).
constexpr uintptr_t kRetSsBack = 0x52F44E;
void on_scene(int code, uintptr_t ra)
{
	if (ra != kRetSsBack)
		return;
	const bool ours = g_r4.on || g_r4.parked || g_eswap.entry;
	restore_entry();
	unpark("Stage Select is left");
	g_r4.on = false, g_ss_obj = 0;
	if (ours)
		logf("csf: row 4: put back before Stage Select closes (scene %d)", code);
}

void (*g_prev_frame_cb)() = nullptr;
void frame_cb()
{
	if (g_prev_frame_cb)
		g_prev_frame_cb();
	frame();
	if (g_r4.parked || g_rswap.field || g_rswap.field2 || g_nroutes.load())
	{
		bool cs = false, ss = false, mm = false;
		tourney::for_each_loaded_movie([&](uintptr_t, const std::wstring &n) {
			// 2026-12-20 (author: Practice -> Simple Select -> the same Riverside Promenade brought Jungle Outpost's walls back):
			// Simple Select (SW_UI_CharacterSelect_Simple) is no Character Select - dropping the route there set the next
			// fight up as the base stage, our pak went inactive, and the game kept the loaded geometry but reloaded
			// stg02_reload (the walls) from the base stage. A different stage picked there is not routed anyway; Ghost
			// AI's own Simple Select picks through fight_stage, which drops the route itself
			cs = cs || (n.find(L"SW_UI_CharacterSelect") != std::wstring::npos && n.find(L"SW_UI_CharacterSelect_Simple") == std::wstring::npos);
			ss = ss || n.find(L"SW_UI_StageSelect") != std::wstring::npos;
			mm = mm || n.find(L"SW_UI_MainMenu") != std::wstring::npos;
		});
		// 4.7: a route / an art swap ends when Character Select or the main menu APPEARS after it was made (Stage Select
		// itself: find_hook - it is still on screen right after Confirm). Before 4.7 "Character Select is loaded" ended
		// the swap - Ghost Battle and Arcade set their first fight up while it still is.
		static unsigned seen_gen = ~0u;
		static bool was_cs = false, was_mm = false;
		if (const unsigned gen = g_route_gen.load(); gen != seen_gen)
			seen_gen = gen, was_cs = cs, was_mm = mm;
		if ((cs && !was_cs) || (mm && !was_mm))
			route_clear(cs && !was_cs ? "Character Select opens" : "the main menu");
		was_cs = cs, was_mm = mm;
		if (g_r4.parked && !ss) // safety net (on_scene does it first): the screen is gone - the tables only
			unpark("Stage Select closed"), g_r4.on = false, g_eswap = {}, g_ss_obj = 0;
	}
	// (the cursor clips are placed by the input filter and right after the game's own refresh - never from here: the
	// Stage Select object may be gone while its movie is still listed)
}

// loose .usm files of the stage folders: name -> path, for the non-Disabled stages
std::mutex g_usm_mx;
std::map<std::wstring, std::wstring> g_usm; // lower-case file name -> full path (own hook)
std::map<std::wstring, std::wstring> g_art_usm; // generated still previews (stages_art.hpp): name -> csf_art\ path; g_usm_mx
using CreateFileWFn = HANDLE(WINAPI *)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
CreateFileWFn g_cfw_orig = nullptr;
bool g_own_cfw = false;

HANDLE WINAPI cfw_hook(LPCWSTR name, DWORD acc, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD disp, DWORD flags, HANDLE tmpl)
{
	if (name)
		if (const size_t n = wcslen(name); n > 4 && _wcsicmp(name + n - 4, L".usm") == 0)
		{
			const wchar_t *slash = name + n;
			while (slash > name && slash[-1] != L'\\' && slash[-1] != L'/')
				--slash;
			std::wstring key(slash);
			for (wchar_t &c : key)
				c = towlower(c);
			std::wstring to;
			{
				std::lock_guard lk(g_usm_mx);
				if (auto it = g_usm.find(key); it != g_usm.end())
					to = it->second;
			}
			if (!to.empty() && GetFileAttributesW(name) == INVALID_FILE_ATTRIBUTES)
				return g_cfw_orig(lp(to).c_str(), acc, share, sa, disp, flags, tmpl);
		}
	return g_cfw_orig(name, acc, share, sa, disp, flags, tmpl);
}

void publish_loose()
{
	std::map<std::wstring, std::wstring> want;
	{
		std::lock_guard lk(g_mx);
		for (const Mod &m : g_mods)
		{
			if (m.choice == kDisabled || m.level.empty())
				continue;
			for (const std::wstring &f : m.other_files)
			{
				std::wstring low = f;
				for (wchar_t &c : low)
					c = towlower(c);
				if (low.size() < 4 || low.compare(low.size() - 4, 4, L".usm") != 0 || low.find(L"\\tekkengame\\") == std::wstring::npos)
					continue;
				const std::wstring key = low.substr(low.find_last_of(L"\\/") + 1);
				if (!want.count(key))
					want[key] = f;
			}
		}
	}
	std::map<std::wstring, std::wstring> old;
	{
		std::lock_guard lk(g_usm_mx);
		for (const auto &a : g_art_usm) // our generated names (StageSelect_q0.usm, ...) never clash with a mod's
			want.insert(a);
		old = g_usm, g_usm = want;
	}
	if (jbx::g_active)
	{
		for (const auto &o : old)
			if (!want.count(o.first))
				jb::embed_usm_map(o.first.c_str(), nullptr);
		for (const auto &w : want)
			jb::embed_usm_map(w.first.c_str(), w.second.c_str());
	}
	for (const auto &w : want)
		if (!old.count(w.first))
			logf("csf: loose movie %s served from %s (%s)", narrow(w.first).c_str(), narrow(w.second).c_str(),
				jbx::g_active ? "Jukebox host list" : g_own_cfw ? "own CreateFileW hook" : "NO HOOK");
}

// mount every usable stage's pak once (after the game shows frames: the pak system exists, the Jukebox has started)
std::mutex g_mount_mx;
bool mount_live(uintptr_t self, const std::wstring &path, uint32_t order, const std::wstring &key, const std::string &name);
void mount_new()
{
	std::lock_guard mk(g_mount_mx);
	const uintptr_t self = g_platform.load();
	if (!self)
		return logf("csf: no pak lookup seen yet - nothing mounted");
	// (path, order, key, name): UE adds 100 to the order of a "_P" pak - the add-ons' orders are chosen so that their
	// EFFECTIVE order is above the stage pak's (k-th add-on: stage + 1 + k), whatever their names end with
	struct Todo { std::wstring path; uint32_t order; std::wstring key; std::string name; };
	auto has_p = [](const std::wstring &p) { return strip_p(p.substr(p.find_last_of(L"\\/") + 1)).size() + 4 < p.substr(p.find_last_of(L"\\/") + 1).size(); };
	std::vector<Todo> todo;
	{
		std::lock_guard lk(g_mx);
		for (const Mod &m : g_mods)
		{
			if (m.level.empty() || m.pak.empty())
				continue;
			const uint32_t eff = kOrder + (has_p(m.pak) ? 100 : 0);
			std::vector<std::pair<std::wstring, uint32_t>> paks{ { m.pak, kOrder } };
			for (size_t k = 0; k < m.addons.size(); ++k)
				paks.push_back({ m.addons[k], eff + 1 + uint32_t(k) - (has_p(m.addons[k]) ? 100 : 0) });
			for (const auto &[path, order] : paks)
			{
				bool have = false;
				for (int i = 0; i < g_nlive.load(); ++i)
					have = have || _wcsicmp(g_live_path[i].c_str(), path.c_str()) == 0;
				if (!have)
					todo.push_back({ path, order, m.key, narrow(m.name) });
			}
		}
	}
	for (const Todo &t : todo)
		if (!mount_live(self, t.path, t.order, t.key, t.name))
			break;
}

// mount one pak as a live entry (inactive until update_active says so): its FPakFile is found as the new entry of the
// platform file's pak list. g_mount_mx held. false = no room for more entries.
bool mount_live(uintptr_t self, const std::wstring &path, uint32_t order, const std::wstring &key, const std::string &name)
{
	if (g_nlive.load() >= kMaxLive)
		return logf("csf: more than %d paks mounted by the mod - the rest are not mounted", kMaxLive), false;
	// the paks already mounted, to find the new one afterwards
	auto list = [&] {
		std::vector<uintptr_t> v;
		uint64_t data = 0;
		int32_t n = 0;
		t7::rd(self + 0x10, data), t7::rd(self + 0x18, n);
		for (int i = 0; i < n && i < 4096; ++i)
		{
			uint64_t e[2] = {};
			if (t7::safe_copy(e, uintptr_t(data + 16 * i), sizeof e))
				v.push_back(uintptr_t(e[1]));
		}
		return v;
	};
	const std::vector<uintptr_t> before = list();
	const std::wstring full = lp(path).substr(4); // UE wants a plain path (no \\?\)
	const bool ok = reinterpret_cast<MountFn>(t7::exe_base() + kMount)(self, full.c_str(), order, nullptr);
	uintptr_t pak = 0;
	for (uintptr_t p : list())
		if (std::find(before.begin(), before.end(), p) == before.end())
			pak = p;
	if (!ok || !pak)
		return logf("csf: could not mount %s (%s, mount %d, pak %p)", name.c_str(), narrow(path).c_str(), int(ok), reinterpret_cast<void *>(pak)), true;
	const int i = g_nlive.load();
	g_live[i].active = false, g_live[i].pak = pak;
	{
		std::lock_guard lk(g_mx);
		g_live_key[i] = key, g_live_path[i] = path, g_live_name[i] = name;
	}
	g_live_bits[live_bit(pak) >> 6].fetch_or(1ull << (live_bit(pak) & 63));
	g_nlive.store(i + 1, std::memory_order_release);
	const std::wstring fn = full.substr(full.find_last_of(L"\\/") + 1);
	logf("csf: mounted %s (%s) at order %u -> pak %p", name.c_str(), narrow(fn).c_str(),
		order + (strip_p(fn).size() + 4 < fn.size() ? 100 : 0), reinterpret_cast<void *>(pak));
	return true;
}

// ---------------------------------------------------------------- 4.7: fights on a Custom Slot from lists and picks
const std::vector<FightSlot> &fight_slots()
{
	static const std::vector<FightSlot> none;
	return online_now() ? none : g_fight_slots;
}

int fight_stage(int id, const char *who)
{
	route_clear(who);
	for (const FightSlot &f : g_fight_slots)
		if (f.id == id)
		{
			if (online_now())
				return -1;
			if (!f.row4)
				return logf("csf: %s: Custom Slot %d \"%s\" (stage id %d)", who, f.slot, f.name.c_str(), id), id;
			route_add(f.base, f.id);
			record_art(f.base, f.id);
			logf("csf: %s: Custom Slot %d \"%s\" (4th row, id %d) - set up as its base stage %d", who, f.slot, f.name.c_str(), id, f.base);
			return f.base;
		}
	for (int k : kSlotIds)
		if (k == id)
			return logf("csf: %s: Custom Slot id %d is not available now", who, id), -1;
	return id;
}

// The game's own random stage: 0x32BAC0(stage table, mode) -> a stage id, weighted (static, 2026-12-05). Mode 0: every
// record with +0x18 bit 7 whose DLC is owned (0x2B83A0([0x34CE450] + 0x1718, record +0x48) != 1), weight = byte +0x24
// (100; 50 for the stages with two looks; 25 Kinder Gym / Geometric Plane); mode 1: +0x19 bit 0, weight +0x25. Six
// callers: Stage Select's Random at Confirm (0x52E534: the stage of the Random cell), Treasure Battle (0x439247,
// 0x439B88), the CPU plan's fallback (0x3E393E), 0x382522, 0x41FD94. Custom Slots in a game cell have records (copies of
// their base's, weight 100 since 4.7), so they are in already; a row-4 slot has none - with its share of the weights
// (100 each) the pick becomes one of them: the game gets its base stage and the route makes it the slot.
constexpr uintptr_t kRandStage = 0x32BAC0, kDlcOwned = 0x2B83A0, kGameOptions = 0x34CE450;
constexpr uintptr_t kRetSsRandom = 0x52E539, kRetTreasureA = 0x43924C, kRetTreasureB = 0x439B8D;
using RandStageFn = uint8_t(__fastcall *)(uintptr_t, uint8_t);
RandStageFn g_rand_orig = nullptr;
std::atomic<unsigned> g_random_picks{ 0 };
unsigned random_picks() { return g_random_picks.load(); }
std::mt19937 g_pick_rng{ std::random_device{}() }; // game thread

// our live stage table image (0 = not ours now)
uintptr_t live_table(uintptr_t table)
{
	uint64_t st = 0, live = 0;
	if (!g_tables.written || !t7::rd(t7::exe_base() + kStageTable, st) || (table && table != st) || !t7::rd(g_tables.field, live) || live != g_tables.written)
		return 0;
	return uintptr_t(live);
}
// the records' total weight for the game's pick: `bit` of +0x18 (0x80 the random pick, 0x20 the CPU plan), DLC owned
int pool_weight(uintptr_t img, uint8_t bit, bool weights, const std::set<int> &skip = {})
{
	uint16_t cnt = 0;
	uint64_t opt = 0;
	t7::rd(img + 8, cnt), t7::rd(t7::exe_base() + kGameOptions, opt);
	int w = 0;
	for (size_t r = 0; r < cnt && r < 256; ++r)
	{
		uint8_t rec[0x50];
		if (!t7::safe_copy(rec, img + 0x10 + r * 0x50, sizeof rec))
			break;
		uint16_t dlc = 0xFFFF;
		memcpy(&dlc, rec + 0x48, 2);
		if (!(rec[0x18] & bit) || skip.count(rec[0]))
			continue;
		if (dlc != 0xFFFF && opt && reinterpret_cast<int(__fastcall *)(uintptr_t, int)>(t7::exe_base() + kDlcOwned)(uintptr_t(opt) + 0x1718, dlc) == 1)
			continue;
		w += weights ? rec[0x24] : 1;
	}
	return w;
}

uint8_t __fastcall random_hook(uintptr_t table, uint8_t mode)
{
	const uint8_t r = g_rand_orig(table, mode);
	const uintptr_t ra = uintptr_t(_ReturnAddress()) - t7::exe_base();
	const char *who = ra == kRetSsRandom ? "Stage Select's Random" : ra == kRetTreasureA || ra == kRetTreasureB ? "Treasure Battle's random stage" : nullptr;
	if (!who)
		return r;
	++g_random_picks;
	route_clear(who);
	const uintptr_t live = live_table(table);
	const size_t n4 = std::min(g_row4_ids.size(), g_row4_base.size());
	if (mode != 0 || !n4 || !live || online_now())
		return r;
	const int w = pool_weight(live, 0x80, true), w4 = 100 * int(n4);
	if (w <= 0 || int(g_pick_rng() % unsigned(w + w4)) >= w4)
		return logf("csf: %s: stage %d (the game's pick; %zu row-4 slot(s) had %d of %d)", who, int(r), n4, w4, w + w4), r;
	const size_t k = g_pick_rng() % n4;
	const int base = g_row4_base[k], custom = g_row4_ids[k];
	route_add(base, custom);
	record_art(base, custom);
	if (ra == kRetSsRandom)
		if (const uintptr_t o = g_ss_obj.load())
			swap_entry(o, int(k), base); // the confirm shows the slot's own title / map
	logf("csf: %s landed on the row-4 Custom Slot id %d - set up as its base stage %d (the game's own pick was %d)", who, custom, base, int(r));
	return uint8_t(base);
}

// The CPU stage plan: 0x3E38D0(self, int *in, int *out, count) fills `count` stage ids for a run of CPU fights (static,
// 2026-12-05; callers 0x3E27C0 = Arcade Battle's set-up and 0x3E5D20, which then overwrites the plan with fixed stages).
// Per fight i: cpu_stage_tbl[i] ([0x34CE850], read by 0x322770) when it is not 0xFF (the bosses' stages: 00 and 07);
// else Howard Estate / Hammerhead / Last Day on Earth when in[i] is 0x2B / 0x2C / 0x32 (the guests' own stages); else
// one of the shuffled "extras": every record with +0x18 bit 5 (0x32BE50 - its only reader) whose DLC is owned, not
// used elsewhere in the plan. Custom Slots in a game cell have records (bit 5 set since 4.7) = in the shuffle
// already. Row-4 slots get their share here: a random fight of the plan becomes the slot's BASE stage + a route (the
// base is kept unique in the plan; a slot whose base is a boss stage of the plan, or is routed already, sits out).
constexpr uintptr_t kCpuPick = 0x3E38D0, kCpuStageTbl = 0x34CE850, kCpuTblAt = 0x322770, kRetArcade = 0x3E28CD;
using CpuPickFn = void(__fastcall *)(uintptr_t, int32_t *, int32_t *, uint32_t);
CpuPickFn g_cpupick_orig = nullptr;
void __fastcall cpupick_hook(uintptr_t self, int32_t *in, int32_t *out, uint32_t count)
{
	g_cpupick_orig(self, in, out, count);
	const uintptr_t b = t7::exe_base();
	if (uintptr_t(_ReturnAddress()) != b + kRetArcade || !out || !count || count > 16)
		return;
	route_clear("a new CPU stage plan");
	auto plan = [&] {
		std::string s;
		for (uint32_t i = 0; i < count; ++i)
			s += (i ? " " : "") + std::to_string(out[i]);
		return s;
	};
	const std::string before = plan();
	const uintptr_t live = live_table(0);
	const size_t n4 = std::min(g_row4_ids.size(), g_row4_base.size());
	uint64_t ct = 0;
	t7::rd(b + kCpuStageTbl, ct);
	if (!n4 || !live || !ct || online_now())
		return logf("csf: CPU stage plan (battle type %d): %s", t7::read_global(t7::kBattleType), before.c_str());
	std::vector<bool> rnd(count, false); // fights whose stage is a random one
	std::set<int> fixed = { 51, 52, 56 };
	for (uint32_t i = 0; i < count; ++i)
	{
		const int v = reinterpret_cast<int(__fastcall *)(uintptr_t, int)>(b + kCpuTblAt)(uintptr_t(ct), int(i)) & 0xFF;
		rnd[i] = v == 0xFF && !(in && (in[i] == 0x2B || in[i] == 0x2C || in[i] == 0x32));
		if (!rnd[i])
			fixed.insert(out[i]);
	}
	int nb = std::max(1, pool_weight(live, 0x20, false, fixed)); // the game's extras
	std::vector<size_t> left(n4);
	for (size_t k = 0; k < n4; ++k)
		left[k] = k;
	int made = 0;
	for (uint32_t i = 0; i < count && !left.empty(); ++i)
	{
		if (!rnd[i])
			continue;
		if (int(g_pick_rng() % unsigned(nb + int(left.size()))) >= int(left.size()))
		{
			nb = std::max(1, nb - 1);
			continue;
		}
		const size_t j = g_pick_rng() % left.size(), k = left[j];
		left.erase(left.begin() + std::ptrdiff_t(j));
		const int base = g_row4_base[k], custom = g_row4_ids[k];
		bool ok = routed(base) == base && !fixed.count(base);
		int other = -1;
		for (uint32_t q = 0; q < count && ok; ++q)
			if (q != i && out[q] == base)
				ok = rnd[q], other = int(q);
		if (!ok)
			continue; // its base stage is taken in this plan: the slot sits this run out
		if (other >= 0)
			out[other] = out[i]; // the base stage's own fight gets this fight's stage instead
		out[i] = base;
		route_add(base, custom);
		++made;
		logf("csf: CPU stage plan: fight %u = the row-4 Custom Slot id %d (as its base stage %d)", i + 1, custom, base);
	}
	g_route_bt = t7::read_global(t7::kBattleType), g_route_arcade = made > 0;
	logf("csf: CPU stage plan (battle type %d): %s%s%s", t7::read_global(t7::kBattleType), before.c_str(), made ? " -> " : "", made ? plan().c_str() : "");
}

int fight_code(int id) { return routed(id); }

void treasure_fixed_stage(bool fixed)
{
	if (g_route_hold.exchange(fixed) != fixed && g_nroutes.load())
		logf("csf: Treasure Battle: %s", fixed ? "this fight has its own stage - the Custom Slot route waits" : "the Custom Slot route applies again");
}

// 0x32BD20(stage table, id) -> the stage's level name: the game sets up a fight's stage (before its files load)
constexpr uintptr_t kLevelName = 0x32BD20;
// ---- The same level files, another stage (W4 4.8, author 2026-12-05: in Ghost Battle, Riverside Promenade picked
// after Laboratory loaded Laboratory again with Riverside's music; Brimstone and Fire after Brimstone and Forest
// loaded the Forest). Between two fights of one battle flow (Ghost Battle / Treasure, Arcade, Team Battle...) the
// game keeps the stage when the fight settings' stage ID is the one loaded (flow +0x9F set, flow +8 == the id;
// 0x3F7BE0 at 0x3F7D44) - two row-4 slots of one base stage are the same id. With another id it unloads every
// stage (0x422270, from 0x3F7D72) and loads the new one, with no garbage collection in between - a level package
// of the same name is then still in memory and is used again without one file being looked up (an in-cell slot
// and its base stage). The flow's end (0x3FC610) does it properly: unload, 2 frames, UWorld::ForceGarbageCollection
// (0x156FA10(world, true)), 2 frames. So: when a stage is set up whose level name is the loaded one's but which is
// another stage (Custom Slot id / game id), the flow's remembered id is spoiled (-> the game unloads) and the
// unload is followed by the same collection. Offline only (online there is one stage per level name).
constexpr uintptr_t kUnloadStages = 0x422270, kRetUnloadFight = 0x3F7D77, kGameMode = 0x34CE030, kForceGc = 0x156FA10,
	kWaitFrames = 0x5463D0, kLoaderGlobal = 0x34D5B90 /* the battle flow object (0x3FC910's, not the loader 0x34D5B88) */;
std::atomic<uintptr_t> g_flow{ 0 };
int g_loaded_ident = -1;    // what the last started fight was set up as (a Custom Slot id or a game stage id)
std::string g_loaded_level; // ... and its level name
std::string g_setup_level;  // the level name of the stage set up last
bool g_fresh = false;       // the next unload of the fight flow is followed by a collection
// W6 6c (author 2026-12-06: the boss challenge right after a Mishima Building match loaded the stage's normal lighting -
// the game kept the loaded stage): the secret boss fight's stage is the same stage ID with another lighting file
// (secret_stage.hpp), so "the same stage" also needs the same LOOK. 1 = the boss fight's look is wanted.
int look_now() { return secret::g_stage_want.load() ? 1 : 0; }
int g_loaded_look = 0;      // ... of the last started fight

void fight_flow(uintptr_t flow)
{
	g_flow = flow;
	g_loaded_ident = g_pending.load(), g_loaded_level = g_setup_level, g_fresh = false;
	g_loaded_look = look_now();
}

using UnloadFn = void(__fastcall *)(uintptr_t, uintptr_t);
UnloadFn g_unload_orig = nullptr;
void __fastcall unload_stages_hook(uintptr_t mgr, uintptr_t ctx)
{
	const uintptr_t ra = uintptr_t(_ReturnAddress()) - t7::exe_base();
	g_unload_orig(mgr, ctx); // waits (yields the flow) until the stages are unloaded
	if (ra != kRetUnloadFight || !g_fresh || online_now())
		return;
	g_fresh = false;
	const auto wait = gb::fn<void(__fastcall *)(uintptr_t, int)>(kWaitFrames);
	// ForceGarbageCollection only ASKS: the world's tick collects when it can (not while the loading thread holds the
	// lock) and then clears its "full purge" byte (+0x844). Test 14:3x with a fixed 3-frame wait: Laboratory came with
	// Riverside's lighting, a base stage after its slot was still the slot. So: wait for the byte, and collect twice
	// (a level is only purged once the streaming has handed it over, which can be a frame or two after the unload).
	int took[2] = { -1, -1 };
	bool world_ok = false;
	for (int pass = 0; pass < 2; ++pass)
	{
		wait(ctx, 2);
		uint64_t gm = 0, vt = 0, fn = 0;
		if (!t7::rd(t7::exe_base() + kGameMode, gm) || !gm || !t7::rd(uintptr_t(gm), vt) || !vt || !t7::rd(uintptr_t(vt) + 0x118, fn) || !fn)
			break;
		const uintptr_t world = reinterpret_cast<uintptr_t(__fastcall *)(uintptr_t)>(uintptr_t(fn))(uintptr_t(gm));
		if (!world)
			break;
		world_ok = true;
		gb::fn<void(__fastcall *)(uintptr_t, uint8_t)>(kForceGc)(world, 1);
		for (int f = 1; f <= 240; ++f)
		{
			wait(ctx, 1);
			uint8_t asked = 1;
			if (!t7::rd(world + 0x844, asked) || !asked)
			{
				took[pass] = f;
				break;
			}
		}
	}
	wait(ctx, 2);
	logf("csf: same level files, another stage - %s (collections ran after %d and %d frame(s); -1 = not within 4 s)",
		world_ok ? "unloaded packages collected before the load" : "NO collection (no world)", took[0], took[1]);
}

using LevelNameFn = const char *(__fastcall *)(uintptr_t, uint8_t);
LevelNameFn g_levelname_orig = nullptr;
const char *__fastcall levelname_hook(uintptr_t table, uint8_t id)
{
	uint64_t st = 0;
	t7::rd(t7::exe_base() + kStageTable, st);
	const int want = id == 0xFF ? int(id) : routed(int(id));
	// v2.0 (2026-12-24): only the GAME asking means "this stage is being set up". Another mod may ask for names as well
	// (T7 Plus lists every stage for its Random Stage pool): that gets the name (and the safety net below), nothing else.
	const bool game = coex::exe().has(uintptr_t((_ReturnAddress)()));
	if (game && id != 0xFF && t7::rd(t7::exe_base() + kStageTable, st) && table == st && !online_now())
	{
		const char *nm = g_levelname_orig(table, id);
		g_setup_level = nm && uintptr_t(nm) > 0x100000 ? nm : "";
		const bool other_look = look_now() != g_loaded_look;
		if (g_loaded_ident >= 0 && (want != g_loaded_ident || other_look) && !g_setup_level.empty() && g_setup_level == g_loaded_level)
		{
			if (!g_fresh)
				logf("csf: stage %d (set up as %d) has the loaded stage's level files (%s, loaded as %d)%s - a fresh load", want, int(id),
					g_setup_level.c_str(), g_loaded_ident, other_look ? ", another look" : "");
			g_fresh = true;
			g_maps_trace_until = GetTickCount64() + 25000;
			// the flow keeps the stage when its id is the one it remembers: not this time
			uint64_t live = 0;
			uint8_t keep = 0;
			int was = -1;
			const uintptr_t flow = g_flow.load();
			if (flow && t7::rd(t7::exe_base() + kLoaderGlobal, live) && uintptr_t(live) == flow && t7::rd(flow + 0x9F, keep) && keep &&
				t7::rd(flow + 8, was) && was == int(id))
			{
				*reinterpret_cast<volatile int *>(flow + 8) = 0xFFFF;
				logf("csf: the flow remembered stage %d as loaded - forgotten, so the game unloads it", was);
			}
		}
		else if (want == g_loaded_ident && !other_look)
			g_fresh = false;
	}
	if (game && id != 0xFF && g_pending.load(std::memory_order_relaxed) != want && t7::rd(t7::exe_base() + kStageTable, st) && table == st)
	{
		g_pending = want;
		update_active();
		if (jbx::g_active.load()) // 4.7: the Jukebox plays the Custom Slot's own assignment (by name)
		{
			const wchar_t *cur = nullptr;
			if (!online_now())
				for (const FightSlot &f : g_fight_slots)
					if (f.id == want)
						cur = f.wname.c_str();
			jb::embed_custom_current(cur);
		}
		if (want != int(id))
		{
			logf("csf: row 4: stage %d set up for Custom Slot id %d", int(id), want);
			if (g_rswap.base != int(id) || g_rswap.custom != want)
				record_art(int(id), want); // 4.7: a planned fight (Arcade) - its VS / loading screen shows the slot
		}
		if (g_r4.parked)
			unpark("the fight's stage is set up"), g_r4.on = false;
		dev_fields("fight set-up");
	}
	const char *r = g_levelname_orig(table, id);
	// safety net: a level field still holding an OFFSET from the image start (not yet a pointer) -> the string's address
	if (r && uintptr_t(r) < 0x100000 && table == st)
	{
		uint64_t img = 0;
		if (g_tables.field && t7::rd(g_tables.field, img) && img)
		{
			static int n = 0;
			if (n++ < 20)
				logf("csf: level field of stage %d held offset 0x%llX - resolved against the image", int(id), uint64_t(uintptr_t(r)));
			r = reinterpret_cast<const char *>(uintptr_t(img) + uintptr_t(r));
		}
	}
	return r;
}

// the Jukebox's host filter (its FPakFile::Find hook asks us first): true = one of our inactive stage paks
bool host_filter(void *pak, const wchar_t *file)
{
	return refuse(live_of(uintptr_t(pak)), file);
}


// ---------------------------------------------------------------- stage sound banks (W4 4.5)
// Author 2026-12-04: Riverside's own ambience (in its own AkBankstg02.bnk) was silent when the fight before used the
// same bank (Hideaway, vanilla AkBankstg02); fine as the first fight. Bank log (dev probe, 21:40): the game loads the
// stage bank for EVERY fight (AK::SoundEngine::LoadBank async) and never unloads it - Wwise only counts the extra
// loads, the file is read once per session. Fix: we note which pak answered for each loaded bank file; when a load
// would now be answered by a different pak (a stage mod switched on / off), the bank is first unloaded as often as it
// was loaded (queued before the load - Wwise runs bank requests in order), so Wwise reads the file again.
namespace banks
{
using LoadW = int(__fastcall *)(const wchar_t *, int, uint32_t *);
using LoadWCb = int(__fastcall *)(const wchar_t *, void *, void *, int, uint32_t *);
using UnloadW = int(__fastcall *)(const wchar_t *, const void *, int *);
using UnloadWCb = int(__fastcall *)(const wchar_t *, const void *, void *, void *);
using UnloadId = int(__fastcall *)(uint32_t, const void *, int *);
constexpr uintptr_t kLoadW = 0x25C7920, kLoadWCb = 0x25C7A30, kUnloadW = 0x25CD4D0, kUnloadWCb = 0x25CD400, kUnloadId = 0x25CD210;
LoadW g_load = nullptr;
LoadWCb g_load_cb = nullptr;
UnloadW g_unload = nullptr;
UnloadId g_unload_id = nullptr;
struct State { int count = 0; uintptr_t owner = 0; uint32_t id = 0; };
std::mutex g_mx;
std::map<std::wstring, State> g_state; // lower-case bank name
std::map<uint32_t, std::wstring> g_by_id;

std::wstring low(const wchar_t *n) { std::wstring s = n ? n : L""; for (wchar_t &ch : s) ch = wchar_t(towlower(ch)); return s; }
// the pak that answers for the bank file now (0 = none / not found)
uintptr_t owner_of(const wchar_t *n)
{
	const uintptr_t pf = g_platform.load();
	if (!pf || !n || !g_find_orig)
		return 0;
	const std::wstring path = L"../../../TekkenGame/Content/WwiseAudio/Windows/" + std::wstring(n) + L".bnk";
	uintptr_t pak = 0;
	return g_find_orig(pf, path.c_str(), &pak) ? pak : 0;
}
void __fastcall noop_cb(uint32_t, const void *, int, int, void *) {}

// before a load: a different pak would answer now -> unload what is loaded (queued, in order before the load)
void before_load(const wchar_t *n, uintptr_t owner)
{
	int drop = 0;
	{
		std::lock_guard lk(g_mx);
		auto it = g_state.find(low(n));
		if (it == g_state.end() || it->second.count <= 0 || !owner || !it->second.owner || it->second.owner == owner)
			return;
		drop = it->second.count;
		it->second.count = 0;
	}
	const auto unload_cb = reinterpret_cast<UnloadWCb>(t7::exe_base() + kUnloadWCb);
	int ok = 0;
	for (int k = 0; k < drop; ++k)
		ok += unload_cb(n, nullptr, reinterpret_cast<void *>(&noop_cb), nullptr) == 1;
	logf("csf: sound bank %s now comes from a different pak - unloaded (%d / %d) so it is read again", narrow(n).c_str(), ok, drop);
}
void after_load(const wchar_t *n, uintptr_t owner, int r, const uint32_t *id)
{
	if (r != 1 || !n)
		return;
	std::lock_guard lk(g_mx);
	State &s = g_state[low(n)];
	s.count++, s.owner = owner;
	if (id)
		s.id = *id, g_by_id[*id] = low(n);
}
void after_unload(const std::wstring &key, int r)
{
	if (r != 1)
		return;
	std::lock_guard lk(g_mx);
	if (auto it = g_state.find(key); it != g_state.end() && it->second.count > 0)
		it->second.count--;
}
int __fastcall load_hook(const wchar_t *n, int pool, uint32_t *id)
{
	const uintptr_t o = owner_of(n);
	before_load(n, o);
	const int r = g_load(n, pool, id);
	after_load(n, o, r, id);
#ifndef T7_PUBLIC
	logf("banks: LoadBank(%s) -> %d (pak %p)", narrow(n ? n : L"").c_str(), r, reinterpret_cast<void *>(o));
#endif
	return r;
}
int __fastcall load_cb_hook(const wchar_t *n, void *cb, void *cookie, int pool, uint32_t *id)
{
	const uintptr_t o = owner_of(n);
	before_load(n, o);
	const int r = g_load_cb(n, cb, cookie, pool, id);
	after_load(n, o, r, id);
#ifndef T7_PUBLIC
	logf("banks: LoadBank async(%s) -> %d (pak %p)", narrow(n ? n : L"").c_str(), r, reinterpret_cast<void *>(o));
#endif
	return r;
}
int __fastcall unload_hook(const wchar_t *n, const void *mem, int *pool)
{
	const int r = g_unload(n, mem, pool);
	after_unload(low(n), r);
	return r;
}
int __fastcall unload_id_hook(uint32_t id, const void *mem, int *pool)
{
	const int r = g_unload_id(id, mem, pool);
	std::wstring key;
	{
		std::lock_guard lk(g_mx);
		if (auto it = g_by_id.find(id); it != g_by_id.end())
			key = it->second;
	}
	if (!key.empty())
		after_unload(key, r);
	return r;
}
void install()
{
	const uintptr_t b = t7::exe_base();
	// all four start "mov [rsp+8], rbx" (48 89 5C 24 08); the async unload we call must be there too
	auto ok_at = [&](uintptr_t rva) { return memcmp(reinterpret_cast<const void *>(b + rva), "\x48\x89\x5C\x24\x08", 5) == 0; };
	if (!ok_at(kLoadW) || !ok_at(kLoadWCb) || !ok_at(kUnloadW) || !ok_at(kUnloadWCb) || !ok_at(kUnloadId))
		return logf("csf: sound bank functions not as expected - stage mods with their own sound bank may stay silent after another");
	int n = 0;
	auto one = [&](uintptr_t rva, void *hook, void **orig) {
		void *f = reinterpret_cast<void *>(b + rva);
		n += MH_CreateHook(f, hook, orig) == MH_OK && MH_EnableHook(f) == MH_OK;
	};
	one(kLoadW, reinterpret_cast<void *>(&load_hook), reinterpret_cast<void **>(&g_load));
	one(kLoadWCb, reinterpret_cast<void *>(&load_cb_hook), reinterpret_cast<void **>(&g_load_cb));
	one(kUnloadW, reinterpret_cast<void *>(&unload_hook), reinterpret_cast<void **>(&g_unload));
	one(kUnloadId, reinterpret_cast<void *>(&unload_id_hook), reinterpret_cast<void **>(&g_unload_id));
	logf("csf: sound bank hooks %d / 4", n);
}
} // namespace banks


bool install()
{
	static bool done = false;
	if (done)
		return true;
	const uintptr_t b = t7::exe_base();
	void *f1 = reinterpret_cast<void *>(b + kFindInPaks), *f2 = reinterpret_cast<void *>(b + kPakFind);
	static const uint8_t p1[] = { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10 };
	static const uint8_t p2[] = { 0x48, 0x89, 0x5C, 0x24, 0x18, 0x48, 0x89, 0x6C, 0x24, 0x20 };
	const uint8_t *m = reinterpret_cast<const uint8_t *>(b + kMount);
	if (coex::cmp(f1, p1, sizeof p1) != 0 || m[0] != 0x48 || m[1] != 0x8B || m[2] != 0xC4)
		return logf("csf: pak functions not as expected - Custom Stage Framework off"), false;
	// FPakFile::Find: the built-in Jukebox hooks it already (music paks) - then we filter through its hook
	// (2026-12-04: our own hook found its jump and refused); with the Jukebox off we hook it ourselves
	const bool via_jukebox = jbx::g_active.load();
	if (via_jukebox)
		jb::embed_pak_filter(&host_filter);
	else if (coex::cmp(f2, p2, sizeof p2) != 0 ||
		MH_CreateHook(f2, reinterpret_cast<void *>(&pakfind_hook), reinterpret_cast<void **>(&g_pakfind_orig)) != MH_OK ||
		MH_EnableHook(f2) != MH_OK)
		return logf("csf: could not hook FPakFile::Find - Custom Stage Framework off"), false;
	void *f3 = reinterpret_cast<void *>(b + kLevelName);
	static const uint8_t p3[] = { 0x48, 0x83, 0xEC, 0x28, 0x80, 0xFA, 0xFF }; // sub rsp, 0x28; cmp dl, 0xFF
	if (coex::cmp(f3, p3, sizeof p3) != 0 ||
		MH_CreateHook(f3, reinterpret_cast<void *>(&levelname_hook), reinterpret_cast<void **>(&g_levelname_orig)) != MH_OK ||
		MH_EnableHook(f3) != MH_OK)
	{
		if (via_jukebox)
			jb::embed_pak_filter(nullptr);
		return logf("csf: could not hook the stage set-up (0x32BD20) - Custom Stage Framework off"), false;
	}
	if (MH_CreateHook(f1, reinterpret_cast<void *>(&find_hook), reinterpret_cast<void **>(&g_find_orig)) != MH_OK ||
		MH_EnableHook(f1) != MH_OK)
	{
		if (via_jukebox)
			jb::embed_pak_filter(nullptr);
		return logf("csf: could not hook FindFileInPakFiles - Custom Stage Framework off"), false;
	}
	done = true;
	g_prev_frame_cb = gbm::g_frame_cb, gbm::g_frame_cb = &frame_cb; // game thread, every frame (chained)
	gbm::g_scene_ra_cb = &on_scene;
	void *f4 = reinterpret_cast<void *>(b + kSsRefresh);
	static const uint8_t p4[] = { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10 }; // mov [rsp+8], rbx; mov [rsp+0x10], rbp
	if (coex::cmp(f4, p4, sizeof p4) == 0 &&
		MH_CreateHook(f4, reinterpret_cast<void *>(&ss_refresh_hook), reinterpret_cast<void **>(&g_ss_refresh_orig)) == MH_OK &&
		MH_EnableHook(f4) == MH_OK)
		g_prev_sel_filter = gbm::g_sel_filter, gbm::g_sel_filter = &sel_filter;
	else
		logf("csf: Stage Select refresh not as expected - no 4th row cursor");
	void *f5 = reinterpret_cast<void *>(b + kSsLoadWait), *c5 = reinterpret_cast<void *>(b + kSsSetupWaitRet - 5);
	static const uint8_t p5[] = { 0x48, 0x8B, 0x0D }; // mov rcx, [rip + x] (the asset manager); jmp 0x532120
	if (!(coex::cmp(f5, p5, sizeof p5) == 0 && *reinterpret_cast<const uint8_t *>(c5) == 0xE8 &&
			reinterpret_cast<uintptr_t>(c5) + 5 + *reinterpret_cast<const int32_t *>(reinterpret_cast<uintptr_t>(c5) + 1) == uintptr_t(f5) &&
			MH_CreateHook(f5, reinterpret_cast<void *>(&ss_wait_hook), reinterpret_cast<void **>(&g_ss_wait_orig)) == MH_OK &&
			MH_EnableHook(f5) == MH_OK))
		logf("csf: Stage Select load wait not as expected - row-4 slots show their base stage's preview");
	void *f6 = reinterpret_cast<void *>(b + kTextLookup);
	static const uint8_t p6[] = { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x50 }; // push rbx; sub rsp, 0x50
	if (!(coex::cmp(f6, p6, sizeof p6) == 0 &&
			MH_CreateHook(f6, reinterpret_cast<void *>(&text_hook), reinterpret_cast<void **>(&g_text_orig)) == MH_OK &&
			MH_EnableHook(f6) == MH_OK))
		logf("csf: text lookup not as expected - Custom Slots show their base stage's name");
	// 4.7: the game's own random stage and its CPU stage plan (row-4 Custom Slots get their share)
	void *f7 = reinterpret_cast<void *>(b + kRandStage), *f8 = reinterpret_cast<void *>(b + kCpuPick);
	static const uint8_t p7[] = { 0x48, 0x89, 0x5C, 0x24, 0x20, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x57 }; // mov [rsp+0x20], rbx; push rbp rsi rdi r12 r15
	static const uint8_t p8[] = { 0x40, 0x55, 0x56, 0x57, 0x41, 0x54, 0x48, 0x8D, 0xAC, 0x24 }; // push rbp rsi rdi r12; lea rbp, [rsp - x]
	if (!(coex::cmp(f7, p7, sizeof p7) == 0 &&
			MH_CreateHook(f7, reinterpret_cast<void *>(&random_hook), reinterpret_cast<void **>(&g_rand_orig)) == MH_OK &&
			MH_EnableHook(f7) == MH_OK))
		logf("csf: random stage pick not as expected - row-4 Custom Slots are not in Stage Select's Random / Treasure Battle");
	if (!(coex::cmp(f8, p8, sizeof p8) == 0 &&
			MH_CreateHook(f8, reinterpret_cast<void *>(&cpupick_hook), reinterpret_cast<void **>(&g_cpupick_orig)) == MH_OK &&
			MH_EnableHook(f8) == MH_OK))
		logf("csf: CPU stage plan not as expected - row-4 Custom Slots are not in Arcade Battle");
	void *f9 = reinterpret_cast<void *>(b + kUnloadStages);
	static const uint8_t p9[] = { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57 };
	if (!(coex::cmp(f9, p9, sizeof p9) == 0 &&
			MH_CreateHook(f9, reinterpret_cast<void *>(&unload_stages_hook), reinterpret_cast<void **>(&g_unload_orig)) == MH_OK &&
			MH_EnableHook(f9) == MH_OK))
		logf("csf: stage unload not as expected - a stage with the loaded stage's level files may show the loaded stage");
	logf("csf: pak lookup hooked (FindFileInPakFiles; FPakFile::Find %s)", via_jukebox ? "through the Jukebox's hook" : "own hook");
	banks::install();
	return true;
}

#include "stages_art.hpp" // W4 4.5: Custom Slot art (inside namespace csf)

// after a scan: mount new paks, loose files, flags (on its own thread; waits for the game's first frames once)
void after_scan()
{
	static bool waited = false;
	if (!waited)
	{
		for (int t = 0; t < 600 && !(gbt::g_frames && g_platform.load()); ++t)
			Sleep(100);
		waited = true;
		if (!jbx::g_active && !g_own_cfw)
		{
			void *target = nullptr;
			g_own_cfw = MH_CreateHookApiEx(L"kernel32", "CreateFileW", reinterpret_cast<void *>(&cfw_hook),
				reinterpret_cast<void **>(&g_cfw_orig), &target) == MH_OK && MH_EnableHook(target) == MH_OK;
			logf("csf: Jukebox off - own CreateFileW hook for loose movies %s", g_own_cfw ? "on" : "FAILED");
		}
	}
	mount_new();
	update_active();
	check_layouts(); // 4.6 (the first run reads the level files: a few seconds, cached afterwards)
	update_active();
	generate_art();
	publish_loose();
	update_active();
}

void start_scan()
{
	bool idle = false;
	if (!install())
		return;
	if (g_scanning.compare_exchange_strong(idle, true))
		std::thread([] { scan(); after_scan(); g_scanning = false; }).detach();
}

// W5 5.10 C: the names the Text add-ons give stage mods / stages changed (addons.hpp: refresh_text) - the stage mods'
// titles are made from them, so the art again once no scan runs (generate_art compares its signature: no change = no
// work; a first scan still running picks the names up itself)
std::atomic<bool> g_titles_stale{ false };
void titles_changed() { g_titles_stale = true; }

void tick()
{
	static ULONGLONG next = 0;
	if (GetTickCount64() < next)
		return;
	next = GetTickCount64() + 100;
	if (g_titles_stale.load(std::memory_order_relaxed) && g_platform.load())
	{
		bool idle = false;
		if (g_scanning.compare_exchange_strong(idle, true))
		{
			g_titles_stale = false;
			std::thread([] { generate_art(); publish_loose(); update_active(); g_scanning = false; }).detach();
		}
	}
	if (g_choice_changed.exchange(false))
		publish_loose();
	if (g_nlive.load())
		update_active();
#ifndef T7_PUBLIC
	start_probe();
#endif
	// the tables + the Stage Select 4th row: game thread (frame_cb), never here
}
#endif // CSF_SCAN_ONLY

} // namespace csf
