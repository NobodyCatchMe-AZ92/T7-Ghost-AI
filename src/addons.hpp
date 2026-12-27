// v2.0 W5 step 5.1 (2026-12-05): add-on support - the scan of Win64\t7ghost\!ADD-ONs\ and the list F1 shows
// (overlay.hpp, "Add-Ons" below PLEASE HELP!). The rules live in addons_core.hpp (pure, unit-tested); this file does
// the folders, the zips and the settings. NOTHING here changes the game yet: steps 5.2 (Ghost data), 5.3 (paks) and
// 5.4 (plugins) read this list.
//
//  - An add-on = one entry of the !ADD-ONs folder: a folder (searched recursively), a .zip, or a loose .pak / .dll /
//    .asi. A .rar / .7z is listed under "Not Loaded" ("unpack it"); other loose files (readmes) are ignored.
//  - A .zip is unpacked ONCE into t7ghost\addons_cache\<zip name>\ (a .pak cannot be mounted from inside a zip); a
//    stamp file (size + date of the zip) says the cache is current. Caches of zips that are gone are deleted. Only
//    this code ever deletes anything, and only below addons_cache\.
//  - On / off per add-on: t7ghost.ini [addons] <file name> = 1 / 0; default 1 for every kind (plugins too - the
//    author's answer 2026-12-05).
//  - Log prefix "addons:".
// Uses csf's file helpers (stages_cs.hpp): lp() long paths, narrow(), pak_names(), strip_p().
//
// Step 5.2 (2026-12-05): Ghost Data + Ghost Tournament add-ons take effect. inspect() collects each add-on's Ghost
// files; ghost_files() (addons_api.hpp) hands the switched-on ones to load_brain / Ghost Battle / the tournament;
// refresh_ghost() runs after every scan and every checkbox: it writes the name-clash lines for F1 and raises
// g_ghost_changed when the set of Ghost files differs from the last time -> the worker rebuilds the Ghost brains
// (overlay.hpp's tick), so a change applies from the next fight.
//
// Step 5.3 (2026-12-05): the game-file paks of the add-ons that are switched on are LOADED - mounted by us through
// the Custom Stage Framework's mount (csf::mount_live: a "live" pak, which answers only while its `active` flag is
// set - stages_cs.hpp refuse()). Key "addon:<pak path>" = ours: csf::update_active leaves those entries alone.
//  - active = its add-on is listed, usable and ticked - offline AND online (author 2026-12-05: like ~Mods paks);
//  - order: above ~Mods, below the stage mods; add-ons A-Z, so the later one wins (addc::assign_orders);
//  - mounted on the scan's thread once the game shows frames (as the stage paks): the mod itself only starts ~16 s
//    into the game's start-up, so files the game reads before that cannot be replaced from !ADD-ONs (-> ~Mods);
//  - no unmount exists: a pak stays mounted (its file open) until the game closes; switching off = inactive at once,
//    but what the game has in memory stays until it loads the file again;
//  - stage paks in an add-on are never mounted (5.1: the pointer to Custom Stage Framework).
#pragma once
#include "addons_core.hpp"
#include "addons_api.hpp"

namespace addons {

enum Container { kFolder, kZip, kLoose };

struct Addon
{
	std::wstring file;     // its name in !ADD-ONs (folder, zip or loose file)
	std::wstring key;      // ini key ([addons])
	std::wstring dir;      // the folder its files are in, with a trailing \ (the folder, or the zip's cache); "" = loose file
	int container = kFolder;
	std::string name, author, version, description; // UTF-8, for F1
	bool manifest = false; // it has a pack.txt
	int kind = addc::kNone; // the F1 sub-section; kNone = "Not Loaded"
	std::vector<int> also; // "also contains"
	std::string note;      // why it is not loaded / a remark
	std::string zip_note;  // 5.7: its zip changed while the game uses the unpacked files (joins `note` in inspect)
	// 5.8: its Ghost AI presets (presets.txt / presets_*.txt)
	std::vector<addc::Preset> presets;
	std::vector<std::string> preset_lines, preset_problems; // F1: grey / red (refresh_presets)
	// 5.9: its warmup animations, one per body file that passed the checks (folders A-Z)
	struct Warmup
	{
		int ch = -1, sit = -1;
		std::string label;  // "Leo - Round 1"; + " (folder)" when the add-on has several for that situation
		std::wstring key;   // ini key ([addons_warmups]): 0 = off, 1 = in the pool (default), 2 = this animation only
		int state = addc::kWuOn;
		std::shared_ptr<const WarmupAnim> anim;
	};
	std::vector<Warmup> warmups;
	// 5.10: its text files (text.txt = every language "", text_<language>.txt = the game's code), in file order
	std::vector<std::pair<std::string, addc::TextFile>> texts;
	std::vector<std::string> text_lines, text_notes, text_problems; // F1: grey / orange / red (refresh_text)
	bool text_pics = false; // 5.10 C: a name of its is in use for a character / stage / stage mod (F1: the name pictures' line)
	std::vector<addc::NameImage> text_images; // 5.10 C: its own name pictures (select_ / lifebar_ / title_<name>.png)
	std::vector<std::string> problems; // red lines
	std::string contents;  // "2 pak files, 1 plugin"
	bool enabled = true;
	std::vector<std::wstring> paks, stage_paks, plugins; // full paths
	std::map<std::string, std::string> extra; // pack.txt's other keys (5.4)
	// 5.2: its Ghost files (full paths)
	std::vector<GhostProfile> profiles;
	std::vector<std::wstring> routes, punishes, wall_enders, taunts, players, tournament_dirs;
	std::vector<std::string> ghost_lines; // F1: "Ghosts: Leo-P901, ..." (refresh_ghost)
	std::vector<std::string> ghost_problems; // F1, red: name clashes - they depend on what else is installed (refresh_ghost)
	// 5.3 (refresh_paks)
	std::vector<std::string> pak_lines;    // F1, grey: "Pak files: 2 in use"
	std::vector<std::string> pak_notes;    // F1, orange: the same files as another add-on
	std::vector<std::string> pak_problems; // F1, red: not loaded
	// 5.4 (addons_plugins.hpp): `plugins` holds only files that export t7ghost_addon_init
	std::vector<std::string> dll_skipped;  // inspect: .dll / .asi files that are not our plugins (a line each)
	std::wstring off_reason;               // [addons_off] <key>: why WE switched it off ("load" / "fault"); "" = we did not
	std::vector<std::string> plugin_lines, plugin_notes, plugin_problems; // F1: grey / orange / red (refresh_plugins)
};

std::mutex g_mx;
std::vector<Addon> g_list;   // guarded by g_mx
std::wstring g_root;         // ...\t7ghost\!ADD-ONs\ (guarded by g_mx)
bool g_root_exists = false;  // guarded by g_mx
std::atomic<bool> g_scanning{ false };
std::atomic<int> g_scan_count{ 0 };
std::atomic<bool> g_ghost_changed{ false }; // the Ghost files in use changed: the worker rebuilds the brains (overlay tick)
std::string g_ghost_sig;     // what was in use at the last refresh_ghost (guarded by g_mx)
// 5.3, all guarded by g_mx; the keys are pak paths in lower case (UTF-8)
std::map<std::string, int> g_pak_order;  // the order each pak got this session (addc::assign_orders; _P's +100 included)
std::map<std::string, int> g_pak_live;   // mounted: its csf::g_live index; -1 = the mount failed
std::map<std::string, std::vector<std::string>> g_pak_files; // the files in each pak (full names), for the clash lines
std::map<std::string, std::vector<std::string>> g_scan_pak_files; // the scan thread's own (moved into g_pak_files)
bool g_pak_wait = false;      // a pak of a ticked add-on is not mounted yet (set_enabled starts the mount)
bool g_pak_no_mount = false;  // the game's pak functions were not found: nothing can be mounted
// v2.0 W7 Lifebar Add-Ons (author 2026-12-13): with the lifebar items on (lifebars.hpp sets g_lifebar_items), a Lifebars
// add-on's paks answer only while it is the equipped lifebar (g_lifebar_on: its pak keys); without them they are always
// on like any HUD add-on. g_lifebars_changed: called (no lock held) after every scan + mount and every checkbox.
std::atomic<bool> g_lifebar_items{ false };
std::set<std::string> g_lifebar_on;        // guarded by g_mx
void (*g_lifebars_changed)() = nullptr;

std::wstring root_dir() { return g_dir + L"!ADD-ONs\\"; }
std::wstring cache_dir() { return g_dir + L"addons_cache\\"; }
std::wstring ini_file() { return g_dir + L"t7ghost.ini"; }

std::wstring widen(const std::string &s, UINT cp = CP_UTF8)
{
	if (s.empty())
		return {};
	const int n = MultiByteToWideChar(cp, 0, s.c_str(), int(s.size()), nullptr, 0);
	std::wstring w(size_t(std::max(n, 0)), L'\0');
	if (n > 0)
		MultiByteToWideChar(cp, 0, s.c_str(), int(s.size()), w.data(), n);
	return w;
}

bool has_ext(const std::wstring &n, const wchar_t *ext)
{
	const size_t e = wcslen(ext);
	return n.size() > e && _wcsicmp(n.c_str() + n.size() - e, ext) == 0;
}

bool is_dir(const std::wstring &p)
{
	const DWORD a = GetFileAttributesW(csf::lp(p).c_str());
	return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

struct File
{
	std::wstring path; // full
	std::string rel;   // relative to the add-on's folder, '/' separators, UTF-8
};

void list_files(const std::wstring &dir, const std::string &rel, std::vector<File> &out, int depth = 0)
{
	if (depth > 8 || out.size() > 20000)
		return;
	WIN32_FIND_DATAW fd;
	const HANDLE h = FindFirstFileW(csf::lp(dir + L"*").c_str(), &fd);
	if (h == INVALID_HANDLE_VALUE)
		return;
	do
	{
		const std::wstring n = fd.cFileName;
		if (n == L"." || n == L"..")
			continue;
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			list_files(dir + n + L"\\", rel + csf::narrow(n) + "/", out, depth + 1);
		else
			out.push_back({ dir + n, rel + csf::narrow(n) });
	} while (FindNextFileW(h, &fd));
	FindClose(h);
}

bool read_small(const std::wstring &path, std::string &out, size_t max = 256 * 1024)
{
	const HANDLE f = CreateFileW(csf::lp(path).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
	if (f == INVALID_HANDLE_VALUE)
		return false;
	LARGE_INTEGER sz{};
	GetFileSizeEx(f, &sz);
	out.resize(size_t(std::min<LONGLONG>(sz.QuadPart, LONGLONG(max))));
	DWORD got = 0;
	const bool ok = out.empty() || (ReadFile(f, out.data(), DWORD(out.size()), &got, nullptr) && got == out.size());
	CloseHandle(f);
	return ok;
}

// ---------------------------------------------------------------- zips
// a file mapped into memory: the zip (read), or one unpacked file (written straight into the mapping - no heap copy
// of a pak that may be hundreds of MB)
struct Mapped
{
	HANDLE f = INVALID_HANDLE_VALUE, m = nullptr;
	uint8_t *p = nullptr;
	uint64_t n = 0;
	bool open_read(const std::wstring &path)
	{
		f = CreateFileW(csf::lp(path).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
		if (f == INVALID_HANDLE_VALUE)
			return false;
		LARGE_INTEGER sz{};
		GetFileSizeEx(f, &sz);
		n = uint64_t(sz.QuadPart);
		if (!n)
			return false;
		m = CreateFileMappingW(f, nullptr, PAGE_READONLY, 0, 0, nullptr);
		p = m ? static_cast<uint8_t *>(MapViewOfFile(m, FILE_MAP_READ, 0, 0, 0)) : nullptr;
		return p != nullptr;
	}
	bool create(const std::wstring &path, uint64_t size) // size 0 = just the empty file
	{
		f = CreateFileW(csf::lp(path).c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (f == INVALID_HANDLE_VALUE)
			return false;
		n = size;
		if (!size)
			return true;
		m = CreateFileMappingW(f, nullptr, PAGE_READWRITE, DWORD(size >> 32), DWORD(size), nullptr);
		p = m ? static_cast<uint8_t *>(MapViewOfFile(m, FILE_MAP_WRITE, 0, 0, 0)) : nullptr;
		return p != nullptr;
	}
	void close()
	{
		if (p)
			UnmapViewOfFile(p);
		if (m)
			CloseHandle(m);
		if (f != INVALID_HANDLE_VALUE)
			CloseHandle(f);
		p = nullptr, m = nullptr, f = INVALID_HANDLE_VALUE;
	}
	~Mapped() { close(); }
};

// delete a folder with everything in it - ONLY below addons_cache\ (anything else is refused). A link to another
// folder (junction) is removed as a link, never followed.
void remove_tree(const std::wstring &dir)
{
	const std::wstring cache = cache_dir();
	if (dir.size() <= cache.size() || _wcsnicmp(dir.c_str(), cache.c_str(), cache.size()) != 0 || dir.find(L"\\..\\") != std::wstring::npos)
		return;
	WIN32_FIND_DATAW fd;
	const HANDLE h = FindFirstFileW(csf::lp(dir + L"*").c_str(), &fd);
	if (h != INVALID_HANDLE_VALUE)
	{
		do
		{
			const std::wstring n = fd.cFileName;
			if (n == L"." || n == L"..")
				continue;
			const std::wstring p = dir + n;
			if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			{
				if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
					RemoveDirectoryW(csf::lp(p).c_str());
				else
					remove_tree(p + L"\\");
			}
			else
			{
				if (fd.dwFileAttributes & FILE_ATTRIBUTE_READONLY)
					SetFileAttributesW(csf::lp(p).c_str(), fd.dwFileAttributes & ~FILE_ATTRIBUTE_READONLY);
				DeleteFileW(csf::lp(p).c_str());
			}
		} while (FindNextFileW(h, &fd));
		FindClose(h);
	}
	RemoveDirectoryW(csf::lp(dir).c_str());
}

void make_dirs(const std::wstring &dir) // every missing step of a path with a trailing '\'
{
	for (size_t i = dir.find(L'\\', 3); i != std::wstring::npos; i = dir.find(L'\\', i + 1))
		CreateDirectoryW(csf::lp(dir.substr(0, i)).c_str(), nullptr);
}

std::string zip_stamp(const std::wstring &zip)
{
	WIN32_FILE_ATTRIBUTE_DATA a{};
	if (!GetFileAttributesExW(csf::lp(zip).c_str(), GetFileExInfoStandard, &a))
		return {};
	char b[96];
	snprintf(b, sizeof b, "v1 %lu %lu %lu %lu", a.nFileSizeHigh, a.nFileSizeLow, a.ftLastWriteTime.dwHighDateTime, a.ftLastWriteTime.dwLowDateTime);
	return b;
}

// unpack a zip into dest (made new). false + err: nothing is left behind.
bool unpack_zip(const std::wstring &zip, const std::wstring &dest, std::string &err, int &files, int &skipped)
{
	files = skipped = 0;
	Mapped z;
	if (!z.open_read(zip))
		return err = "could not open the zip file", false;
	std::vector<addc::ZipEntry> list;
	if (!addc::zip_list(z.p, size_t(z.n), list, err))
		return false;
	uint64_t total = 0;
	for (const addc::ZipEntry &e : list)
		total += e.usize;
	ULARGE_INTEGER free_bytes{};
	make_dirs(cache_dir());
	if (GetDiskFreeSpaceExW(csf::lp(cache_dir()).c_str(), &free_bytes, nullptr, nullptr) && free_bytes.QuadPart < total + (200ull << 20))
		return err = "not enough free disk space to unpack it (" + std::to_string(total >> 20) + " MB needed)", false;
	remove_tree(dest);
	make_dirs(dest);
	for (const addc::ZipEntry &e : list)
	{
		if (e.dir)
			continue;
		const std::string low = addc::lower(e.name);
		if (addc::starts_with(low, "__macosx/") || addc::ends_with(low, ".ds_store") || addc::ends_with(low, "thumbs.db"))
			continue; // packers' own leftovers
		const std::wstring rel = addc::safe_rel(widen(e.name, e.utf8 ? CP_UTF8 : CP_OEMCP));
		if (rel.empty())
		{
			++skipped; // a path that would leave the folder, or a name Windows cannot hold
			continue;
		}
		const std::wstring out = dest + rel;
		make_dirs(out.substr(0, out.find_last_of(L'\\') + 1));
		Mapped o;
		if (!o.create(out, e.usize))
		{
			err = "could not write " + csf::narrow(rel) + " while unpacking";
			o.close();
			remove_tree(dest);
			return false;
		}
		static uint8_t nothing;
		if (!addc::zip_extract(z.p, size_t(z.n), e, e.usize ? o.p : &nothing))
		{
			err = "damaged zip (" + csf::narrow(rel) + " could not be unpacked)";
			o.close();
			remove_tree(dest);
			return false;
		}
		++files;
	}
	return true;
}

// 5.7: is a file below an unpacked zip's folder open somewhere - a pak the game has mounted, a plugin it has loaded?
// (Asking for write access without sharing fails then; nothing is written.)
bool cache_busy(const std::wstring &dir)
{
	std::vector<File> files;
	list_files(dir, "", files);
	for (const File &f : files)
	{
		const HANDLE h = CreateFileW(csf::lp(f.path).c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (h != INVALID_HANDLE_VALUE)
		{
			CloseHandle(h);
			continue;
		}
		const DWORD e = GetLastError();
		if (e == ERROR_SHARING_VIOLATION || e == ERROR_LOCK_VIOLATION || e == ERROR_USER_MAPPED_FILE)
			return true;
	}
	return false;
}

// the folder a zip's files are in (unpacked now if the cache is missing or older than the zip). "" + err = failed.
// `kept` (5.7): the zip changed, but the game is using the earlier version's files - they stay until the next start.
std::wstring zip_folder(const std::wstring &zip, const std::wstring &file, std::string &err, std::string &remark, std::string &kept)
{
	const std::wstring dest = cache_dir() + file + L"\\", stamp_file = cache_dir() + file + L".stamp";
	const std::string stamp = zip_stamp(zip);
	std::string have;
	const bool cached = read_small(stamp_file, have, 256) && is_dir(dest);
	if (!stamp.empty() && cached && have == stamp)
		return dest;
	if (cached && cache_busy(dest))
	{
		// replacing them now would fail half-way (a mounted pak, a loaded plugin cannot be deleted) and leave the
		// add-on unusable for this session: keep what is there. The stamp stays old, so the next start unpacks.
		kept = "This zip changed while the game was running: the game still uses the earlier version. Restart the game to use the new one.";
		return dest;
	}
	DeleteFileW(csf::lp(stamp_file).c_str());
	const ULONGLONG t0 = GetTickCount64();
	int files = 0, skipped = 0;
	if (!unpack_zip(zip, dest, err, files, skipped))
		return {};
	if (skipped)
		remark = std::to_string(skipped) + " file(s) of the zip were skipped (unsafe or impossible file names).";
	const HANDLE f = CreateFileW(csf::lp(stamp_file).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (f != INVALID_HANDLE_VALUE)
	{
		DWORD wr = 0;
		WriteFile(f, stamp.data(), DWORD(stamp.size()), &wr, nullptr);
		CloseHandle(f);
	}
	logf("addons: %s unpacked into addons_cache (%d file(s), %d skipped, %llu ms)", csf::narrow(file).c_str(), files, skipped, GetTickCount64() - t0);
	return dest;
}

// caches whose zip is gone (or is no longer a zip add-on)
void clean_cache(const std::vector<std::wstring> &zips_in_use)
{
	const std::wstring cache = cache_dir();
	WIN32_FIND_DATAW fd;
	const HANDLE h = FindFirstFileW(csf::lp(cache + L"*").c_str(), &fd);
	if (h == INVALID_HANDLE_VALUE)
		return;
	std::vector<std::pair<std::wstring, bool>> gone;
	do
	{
		std::wstring n = fd.cFileName;
		if (n == L"." || n == L"..")
			continue;
		const bool dir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
		const std::wstring zip = dir ? n : has_ext(n, L".stamp") ? n.substr(0, n.size() - 6) : std::wstring();
		if (zip.empty())
			continue; // not ours
		bool used = false;
		for (const std::wstring &z : zips_in_use)
			used = used || _wcsicmp(z.c_str(), zip.c_str()) == 0;
		if (!used)
			gone.push_back({ n, dir });
	} while (FindNextFileW(h, &fd));
	FindClose(h);
	for (const auto &[n, dir] : gone)
	{
		if (dir)
			remove_tree(cache + n + L"\\"), logf("addons: cache of %s removed (its zip is gone)", csf::narrow(n).c_str());
		else
			DeleteFileW(csf::lp(cache + n).c_str());
	}
}

// ---------------------------------------------------------------- one add-on from its files
std::string count_text(int n, const char *one, const char *many)
{
	return std::to_string(n) + " " + (n == 1 ? one : many);
}

std::string pak_key(const std::wstring &path) { return addc::lower(csf::narrow(path)); }
// a Ghost profile's own first lines: "T7P <version>", then "char <id>", "name <name>", "frames <n>" (brain.hpp
// load_profile reads the same tags)
bool t7p_header(const std::wstring &path, GhostProfile &p)
{
	std::string head;
	if (!read_small(path, head, 4096) || head.rfind("T7P ", 0) != 0)
		return false;
	const int ver = atoi(head.c_str() + 4);
	if (ver < 1 || ver > 4)
		return false;
	bool have_char = false;
	size_t pos = 0;
	while (pos < head.size())
	{
		size_t end = head.find('\n', pos);
		if (end == std::string::npos)
			end = head.size();
		const std::string line = addc::trim(head.substr(pos, end - pos));
		pos = end + 1;
		if (line.rfind("char ", 0) == 0)
			p.char_id = atoi(line.c_str() + 5), have_char = true;
		else if (line.rfind("name ", 0) == 0)
			p.name = addc::trim(line.substr(5)).substr(0, addc::trim(line.substr(5)).find_first_of(" \t"));
		else if (line.rfind("frames ", 0) == 0)
			p.frames = atoi(line.c_str() + 7);
	}
	return have_char && p.char_id >= 0 && !p.name.empty();
}

void add_unique(std::vector<std::wstring> &v, const std::wstring &s)
{
	for (const std::wstring &x : v)
		if (_wcsicmp(x.c_str(), s.c_str()) == 0)
			return;
	v.push_back(s);
}

// 5.9: the warmup animations in an add-on's files (see addons_core.hpp for the file rules). Every file is checked
// here, on the scan thread - the game is only ever handed a file that is whole.
std::string file_stamp(const std::wstring &p);
void inspect_warmups(Addon &a, const std::vector<File> &files, addc::Tally &t)
{
	struct Folder
	{
		const File *tuning = nullptr, *sounds = nullptr;
		std::map<std::pair<int, int>, const File *> body;
		std::map<std::tuple<int, int, int>, const File *> hand;
	};
	std::map<std::string, Folder> folders; // by folder, lower case ("" = the add-on's top folder, else "a/b/")
	std::vector<std::string> unknown;
	for (const File &f : files)
	{
		const size_t cut = f.rel.find_last_of('/');
		const std::string dir = cut == std::string::npos ? std::string() : f.rel.substr(0, cut + 1);
		const std::string fname = f.rel.substr(dir.size()), low = addc::lower(fname);
		addc::WarmupFile w;
		if (low == "tuning.txt")
			folders[addc::lower(dir)].tuning = &f;
		else if (low == "sounds.txt")
			folders[addc::lower(dir)].sounds = &f;
		else if (addc::warmup_file(fname, w))
		{
			if (w.ch < 0)
				unknown.push_back(f.rel + ": \"" + w.character + "\" is not a character name warmup files use (the guide lists them) - not used.");
			else if (w.hand < 0)
				folders[addc::lower(dir)].body[{ w.ch, w.sit }] = &f;
			else
				folders[addc::lower(dir)].hand[{ w.ch, w.sit, w.hand }] = &f;
		}
	}
	const auto bin_problem = [](const File &f, bool hand) -> std::string {
		Mapped m;
		return m.open_read(f.path) ? addc::warmup_bin_problem(m.p, size_t(m.n), hand) : std::string("could not be read");
	};
	std::map<std::pair<int, int>, int> per_sit;
	struct Made { Addon::Warmup w; std::string dir; };
	std::vector<Made> made;
	for (auto &[dir_low, fo] : folders)
	{
		if (fo.body.empty() && fo.hand.empty())
			continue; // a tuning.txt / sounds.txt of something else
		std::map<std::string, addc::WarmupTune> tune;
		std::vector<addc::WarmupCueLine> cues;
		std::vector<std::string> bad;
		std::string text;
		if (fo.tuning)
		{
			if (read_small(fo.tuning->path, text))
				addc::parse_warmup_tuning(text, tune, bad);
			else
				bad.push_back("could not be read.");
			for (const std::string &b : bad)
				a.problems.push_back(fo.tuning->rel + ": " + b);
			bad.clear();
		}
		if (fo.sounds)
		{
			if (read_small(fo.sounds->path, text))
				addc::parse_warmup_cues(text, cues, bad);
			else
				bad.push_back("could not be read.");
			for (const std::string &b : bad)
				a.problems.push_back(fo.sounds->rel + ": " + b);
		}
		for (const auto &[hk, hf] : fo.hand)
			if (!fo.body.count({ std::get<0>(hk), std::get<1>(hk) }))
				a.problems.push_back(hf->rel + ": its body animation (" + addc::warmup_name(std::get<0>(hk), std::get<1>(hk)) + ".bin) is not next to it - not used.");
		for (const auto &[bk, bf] : fo.body)
		{
			const auto [ch, sit] = bk;
			if (const std::string why = bin_problem(*bf, false); !why.empty())
			{
				a.problems.push_back(bf->rel + " " + why + " - not used.");
				continue;
			}
			auto an = std::make_shared<WarmupAnim>();
			an->ch = ch, an->sit = sit, an->name = addc::warmup_name(ch, sit), an->pack = a.name;
			an->body = csf::lp(bf->path);
			std::string stamp = file_stamp(bf->path);
			const auto hl = fo.hand.find({ ch, sit, 0 }), hr = fo.hand.find({ ch, sit, 1 });
			if ((hl == fo.hand.end()) != (hr == fo.hand.end()))
				a.problems.push_back(bf->rel + ": only one of its two hand files (_HandL / _HandR) is there - its fingers are not animated.");
			else if (hl != fo.hand.end())
			{
				const std::string wl = bin_problem(*hl->second, true), wr = bin_problem(*hr->second, true);
				if (!wl.empty() || !wr.empty())
					a.problems.push_back((wl.empty() ? hr->second->rel + " " + wr : hl->second->rel + " " + wl) + " - the animation's fingers are not animated.");
				else
				{
					an->hand[0] = csf::lp(hl->second->path), an->hand[1] = csf::lp(hr->second->path);
					stamp += file_stamp(hl->second->path) + file_stamp(hr->second->path);
				}
			}
			const addc::WarmupTune tu = addc::warmup_tune(tune, ch, sit);
			an->blend = tu.blend, an->cut = tu.cut, an->cutstart = tu.cutstart, an->pin = tu.pin, an->travel = tu.travel;
			for (const addc::WarmupCueLine &c : cues)
				if (c.ch == ch && c.sit == sit)
					an->cues.push_back({ c.frame, c.ev });
			if (a.container == kFolder) // a zip's files live in the cache: nothing is written there
				an->sounds = fo.sounds ? fo.sounds->path : bf->path.substr(0, bf->path.find_last_of(L'\\') + 1) + L"sounds.txt";
			Made m;
			if (const size_t cut = bf->rel.find_last_of('/'); cut != std::string::npos)
				m.dir = bf->rel.substr(0, cut + 1); // as written (dir_low is its lower-case form)
			m.w.ch = ch, m.w.sit = sit;
			m.w.key = addc::ini_key(a.key + L"|" + widen(dir_low + addc::lower(an->name)));
			an->id = csf::narrow(m.w.key) + "#" + stamp + std::to_string(tu.blend) + "," + std::to_string(tu.cut) + "," +
				std::to_string(tu.cutstart) + "," + std::to_string(tu.pin) + "," + std::to_string(tu.travel);
			m.w.state = std::clamp(int(GetPrivateProfileIntW(L"addons_warmups", m.w.key.c_str(), addc::kWuOn, ini_file().c_str())), int(addc::kWuOff), int(addc::kWuOnly));
			m.w.anim = an;
			++per_sit[{ ch, sit }];
			made.push_back(std::move(m));
		}
	}
	// F1's order: characters A-Z, each one's situations in their order, then the folders
	std::stable_sort(made.begin(), made.end(), [](const Made &x, const Made &y) {
		const std::string lx = addc::lower(wnames::by_id(x.w.ch)->label), ly = addc::lower(wnames::by_id(y.w.ch)->label);
		return lx != ly ? lx < ly : x.w.sit != y.w.sit ? x.w.sit < y.w.sit : addc::lower(x.dir) < addc::lower(y.dir);
	});
	for (Made &m : made)
	{
		m.w.label = addc::warmup_label(m.w.ch, m.w.sit);
		if (per_sit[{ m.w.ch, m.w.sit }] > 1) // several for one situation: the folder tells them apart
		{
			std::string folder = m.dir.empty() ? std::string() : m.dir.substr(0, m.dir.size() - 1);
			folder = folder.substr(folder.find_last_of('/') + 1);
			m.w.label += folder.empty() ? " (top folder)" : " (" + folder + ")";
		}
		a.warmups.push_back(std::move(m.w));
		++t.files[addc::kWarmups];
	}
	bool any = false;
	for (int k = 0; k < addc::kKinds; ++k)
		any = any || t.files[k] > 0;
	if (!a.warmups.empty() || !any) // a .bin with such a name in an add-on of another kind is that add-on's business
		a.problems.insert(a.problems.end(), unknown.begin(), unknown.end());
}

void inspect(Addon &a, const std::vector<File> &files)
{
	// pack.txt: the one nearest the top
	const File *pack = nullptr;
	for (const File &f : files)
	{
		const std::string low = addc::lower(f.rel);
		if (low == "pack.txt" || addc::ends_with(low, "/pack.txt"))
			if (!pack || std::count(f.rel.begin(), f.rel.end(), '/') < std::count(pack->rel.begin(), pack->rel.end(), '/'))
				pack = &f;
	}
	addc::Manifest man;
	if (pack)
	{
		std::string text;
		if (read_small(pack->path, text))
			man = addc::parse_manifest(text);
		else
			a.problems.push_back("pack.txt could not be read.");
	}
	addc::Tally t;
	int profiles = 0, ghost_files = 0, tourney_files = 0;
	for (const File &f : files)
	{
		const std::string low = addc::lower(f.rel);
		const std::string fname = f.rel.substr(f.rel.find_last_of('/') + 1);
		if (addc::ends_with(low, ".pak"))
		{
			std::vector<std::string> names;
			if (!csf::pak_names(f.path, names))
			{
				a.problems.push_back(fname + " is not a pak file the game's version can read (or it is encrypted).");
				continue;
			}
			addc::PakTally pt;
			for (const std::string &n : names)
				addc::tally_pak_entry(pt, n);
			std::vector<int> also;
			bool stage = false;
			const int k = addc::pak_kind(pt, &also, &stage);
			if (stage)
			{
				++t.stage_paks, a.stage_paks.push_back(f.path);
				continue;
			}
			++t.files[k], a.paks.push_back(f.path);
			g_scan_pak_files[pak_key(f.path)] = std::move(names);
			for (int x : also)
				t.extra[x] = true;
			continue;
		}
		if (addc::ends_with(low, ".zip") || addc::ends_with(low, ".rar") || addc::ends_with(low, ".7z"))
		{
			a.problems.push_back(fname + " inside it is an archive: it is not unpacked. Unpack it and put its contents in the add-on's folder.");
			continue;
		}
		const int k = addc::kind_of_file(f.rel);
		if (k == addc::kNone || k == addc::kWarmups) // warmup animations: inspect_warmups, after this loop
			continue;
		if (k == addc::kGhostData && addc::ends_with(low, ".t7p"))
		{
			GhostProfile p;
			p.path = f.path;
			if (!t7p_header(f.path, p))
			{
				a.problems.push_back(fname + " is not a Ghost profile this version can read.");
				continue;
			}
			a.profiles.push_back(std::move(p)), ++profiles;
		}
		else if (k == addc::kGhostData)
		{
			const int c = addc::combo_data(addc::lower(fname));
			(c == addc::kRoutes ? a.routes : c == addc::kPunishes ? a.punishes : c == addc::kWallEnders ? a.wall_enders : a.taunts).push_back(f.path);
			++ghost_files;
		}
		else if (k == addc::kTournament)
		{
			++tourney_files;
			const std::wstring folder = f.path.substr(0, f.path.find_last_of(L'\\') + 1);
			if (addc::lower(fname) == "ghost_players.txt")
				a.players.push_back(f.path), add_unique(a.tournament_dirs, folder);
			std::wstring lowp = folder;
			for (wchar_t &ch : lowp)
				if (ch >= L'A' && ch <= L'Z')
					ch = wchar_t(ch - L'A' + L'a');
			if (const size_t at = lowp.rfind(L"\\tournament\\"); at != std::wstring::npos && at + 12 >= a.dir.size())
				add_unique(a.tournament_dirs, folder.substr(0, at + 12));
		}
		else if (k == addc::kPresets)
		{
			std::string text;
			std::vector<addc::Preset> got;
			std::vector<std::string> bad;
			if (!read_small(f.path, text))
				bad.push_back("could not be read.");
			else
				addc::parse_presets(text, got, bad);
			for (const std::string &b : bad)
				a.problems.push_back(fname + ": " + b);
			if (got.empty())
			{
				if (bad.empty())
					a.problems.push_back(fname + ": no preset in it (a preset starts with a [Name] line).");
				continue;
			}
			a.presets.insert(a.presets.end(), got.begin(), got.end());
		}
		else if (k == addc::kText)
		{
			if (addc::NameImage ni; addc::name_image_file(fname, ni.what, ni.name)) // 5.10 C: a maker's own name picture
			{
				WIN32_FILE_ATTRIBUTE_DATA fa{};
				if (GetFileAttributesExW(csf::lp(f.path).c_str(), GetFileExInfoStandard, &fa))
					ni.stamp = ":" + std::to_string(fa.nFileSizeLow) + ":" + std::to_string(fa.ftLastWriteTime.dwLowDateTime);
				ni.path = csf::narrow(f.path);
				a.text_images.push_back(std::move(ni));
				continue;
			}
			std::string lang, text;
			addc::text_file(addc::lower(fname), lang);
			if (lang == "?")
			{
				a.problems.push_back(f.rel + ": the part after text_ is not one of the game's languages (us, jp, kr, tw, ar, fr, it, de, es, ru, br, ns) - not used.");
				continue;
			}
			addc::TextFile tf;
			std::vector<std::string> bad;
			if (!read_small(f.path, text))
				bad.push_back("could not be read.");
			else
				addc::parse_text(text, tf, bad);
			for (const std::string &b : bad)
				a.problems.push_back(f.rel + ": " + b);
			if (tf.empty())
			{
				if (bad.empty())
					a.problems.push_back(f.rel + ": no \"name = new name\" line in it.");
				continue;
			}
			a.texts.push_back({ lang, std::move(tf) });
		}
		else if (k == addc::kPlugins)
		{
			// 5.4: only a 64-bit DLL that exports t7ghost_addon_init is a plugin - read from the file, never loaded here
			Mapped m;
			const int pe = m.open_read(f.path) ? addc::pe_exports(m.p, size_t(m.n), "t7ghost_addon_init") : int(addc::kPeNotProgram);
			if (pe != addc::kPeOk)
			{
				a.dll_skipped.push_back(fname + (pe == addc::kPeNoExport ? " is not a T7 Single Player Expansion plugin (it has no t7ghost_addon_init) - not loaded."
					: pe == addc::kPeNot64 ? " is not a 64-bit program - not loaded." : " is not a program file Windows can load - not loaded."));
				continue;
			}
			a.plugins.push_back(f.path);
		}
		++t.files[k];
	}
	inspect_warmups(a, files, t);
	addc::check_manifest_kinds(t, man);
	const addc::Verdict v = addc::decide(t, man);
	a.kind = v.kind, a.also = v.also, a.note = v.note;
	if (!a.zip_note.empty() && a.kind != addc::kNone)
		a.note = a.note.empty() ? a.zip_note : a.note + " " + a.zip_note;
	if (a.kind == addc::kNone && !a.dll_skipped.empty() && !t.stage_paks)
		a.note = "Its .dll / .asi files are not T7 Single Player Expansion plugins - nothing to load.";
	a.manifest = pack != nullptr;
	if (!man.name.empty())
		a.name = man.name;
	a.author = man.author, a.version = man.version, a.description = man.description;
	a.extra = man.other;
	a.problems.insert(a.problems.end(), man.problems.begin(), man.problems.end());
	std::string c;
	const auto add = [&](int n, const char *one, const char *many) {
		if (n > 0)
			c += (c.empty() ? "" : ", ") + count_text(n, one, many);
	};
	add(int(a.paks.size()), "pak file", "pak files");
	add(int(a.plugins.size()), "plugin", "plugins");
	add(profiles, "Ghost profile", "Ghost profiles");
	add(ghost_files, "combo data file", "combo data files");
	add(tourney_files, "Ghost Tournament file", "Ghost Tournament files");
	add(int(a.presets.size()), "Ghost AI preset", "Ghost AI presets");
	add(int(a.warmups.size()), "warmup animation", "warmup animations");
	add(int(a.texts.size()), "text file", "text files");
	add(int(a.text_images.size()), "name picture", "name pictures");
	add(int(a.stage_paks.size()), "stage pak (not loaded)", "stage paks (not loaded)");
	a.contents = c;
}

// ---------------------------------------------------------------- 5.2: the Ghost files in use
bool in_use(const Addon &a) { return a.kind != addc::kNone && a.enabled; }

GhostFiles ghost_files_locked() // g_mx held
{
	GhostFiles g;
	for (const Addon &a : g_list)
	{
		if (!in_use(a))
			continue;
		for (GhostProfile p : a.profiles)
			p.pack = a.name, g.profiles.push_back(std::move(p));
		g.routes.insert(g.routes.end(), a.routes.begin(), a.routes.end());
		g.punishes.insert(g.punishes.end(), a.punishes.begin(), a.punishes.end());
		g.wall_enders.insert(g.wall_enders.end(), a.wall_enders.begin(), a.wall_enders.end());
		g.taunts.insert(g.taunts.end(), a.taunts.begin(), a.taunts.end());
		g.players.insert(g.players.end(), a.players.begin(), a.players.end());
		g.tournament_dirs.insert(g.tournament_dirs.end(), a.tournament_dirs.begin(), a.tournament_dirs.end());
	}
	return g;
}

GhostFiles ghost_files()
{
	std::lock_guard lk(g_mx);
	return ghost_files_locked();
}

// the shipped profile list (profiles\index.txt: "<char> <name> <frames>" per line)
std::vector<IndexRow> shipped_index()
{
	std::vector<IndexRow> rows;
	std::string text;
	if (!read_small(g_dir + L"profiles\\index.txt", text, 1 << 20))
		return rows;
	size_t pos = 0;
	while (pos < text.size())
	{
		size_t end = text.find('\n', pos);
		if (end == std::string::npos)
			end = text.size();
		IndexRow r;
		char name[128] = {};
		if (sscanf_s(text.substr(pos, end - pos).c_str(), "%d %127s %d", &r.char_id, name, unsigned(sizeof name), &r.frames) == 3)
			r.name = name, rows.push_back(std::move(r));
		pos = end + 1;
	}
	return rows;
}

std::string file_stamp(const std::wstring &p)
{
	WIN32_FILE_ATTRIBUTE_DATA a{};
	GetFileAttributesExW(csf::lp(p).c_str(), GetFileExInfoStandard, &a);
	return csf::narrow(p) + "|" + std::to_string(a.nFileSizeLow) + "|" + std::to_string(a.ftLastWriteTime.dwLowDateTime) + "\n";
}

// after a scan or a checkbox (g_mx held): the F1 lines of every Ghost Data add-on, and "did the Ghost files in use
// change?" -> g_ghost_changed
void refresh_ghost()
{
	const GhostFiles g = ghost_files_locked();
	std::vector<GhostProfile> skipped;
	merge_index(shipped_index(), g.profiles, &skipped);
	for (Addon &a : g_list)
	{
		a.ghost_lines.clear(), a.ghost_problems.clear();
		if (a.profiles.empty())
			continue;
		std::string names;
		int shown = 0;
		for (const GhostProfile &p : a.profiles)
		{
			bool skip = false;
			for (const GhostProfile &s : skipped)
				skip = skip || s.path == p.path;
			if (skip && in_use(a))
			{
				a.ghost_problems.push_back(p.name + " is not used: a Ghost with that name already exists.");
				continue;
			}
			if (++shown <= 12)
				names += (names.empty() ? "" : ", ") + p.name;
		}
		if (shown > 12)
			names += " and " + std::to_string(shown - 12) + " more";
		if (shown)
			a.ghost_lines.push_back("Ghosts: " + names);
	}
	std::string sig;
	for (const GhostProfile &p : g.profiles)
		sig += file_stamp(p.path);
	for (const auto *v : { &g.routes, &g.punishes, &g.wall_enders, &g.taunts, &g.players })
		for (const std::wstring &p : *v)
			sig += file_stamp(p);
	for (const std::wstring &d : g.tournament_dirs)
		sig += csf::narrow(d) + "\n";
	if (sig != g_ghost_sig)
	{
		g_ghost_sig = sig;
		g_ghost_changed = true;
		logf("addons: Ghost data in use: %zu profile(s) (%zu skipped, same name), %zu combo data file(s), %zu Ghost Player file(s), %zu tournament folder(s)",
			g.profiles.size() - skipped.size(), skipped.size(), g.routes.size() + g.punishes.size() + g.wall_enders.size() + g.taunts.size(),
			g.players.size(), g.tournament_dirs.size());
	}
}

// ---------------------------------------------------------------- 5.8: the Ghost AI presets in use
std::vector<AiPreset> g_presets;                // guarded by g_mx
std::string g_presets_sig;                      // guarded by g_mx
std::atomic<bool> g_presets_changed{ false };   // the worker reads the Ghost AI settings again (overlay tick)
std::atomic<bool> g_presets_ready{ false };

std::vector<AiPreset> ai_presets()
{
	std::lock_guard lk(g_mx);
	return g_presets;
}
bool ai_presets_ready() { return g_presets_ready.load(); }

// after a scan or a checkbox (g_mx held)
void refresh_presets()
{
	std::vector<AiPreset> out;
	std::vector<std::string> names;
	std::string sig;
	for (Addon &a : g_list)
	{
		a.preset_lines.clear(), a.preset_problems.clear();
		if (a.presets.empty() || a.kind == addc::kNone)
			continue;
		std::string shown;
		for (const addc::Preset &p : a.presets)
		{
			const std::string low = addc::lower(p.name);
			if (a.enabled && std::find(names.begin(), names.end(), low) != names.end())
			{
				a.preset_problems.push_back("\"" + p.name + "\" is not used: another add-on's preset already has that name.");
				continue;
			}
			shown += (shown.empty() ? "" : ", ") + p.name;
			if (!a.enabled)
				continue;
			names.push_back(low);
			AiPreset o;
			o.name = p.name, o.pack = a.name, o.description = p.description;
			o.reaction = p.reaction, o.read = p.read, o.guard = p.guard, o.decision = p.decision, o.adapt = p.adapt;
			o.throw_break = p.throw_break, o.punish = p.punish, o.combo = p.combo, o.walls = p.walls, o.timers = p.timers;
			sig += addc::preset_text(p) + "|" + a.name + "\n";
			out.push_back(std::move(o));
		}
		if (!shown.empty())
			a.preset_lines.push_back("Presets: " + shown);
	}
	const bool first = !g_presets_ready.exchange(true);
	if (sig != g_presets_sig || first)
	{
		g_presets_sig = sig, g_presets = std::move(out);
		g_presets_changed = true;
		if (!g_presets.empty() || !first)
			logf("addons: Ghost AI presets in use: %zu", g_presets.size());
	}
}

void start_scan();
// F1's "save as a preset add-on": !ADD-ONs\<name>\presets.txt, then a scan. false + msg = nothing written.
bool export_preset(addc::Preset p, std::string &msg)
{
	p.name = addc::preset_name(p.name);
	std::wstring folder;
	for (wchar_t ch : widen(p.name))
		if (!wcschr(L"\\/:*?\"<>|", ch) && ch >= 32)
			folder += ch;
	while (!folder.empty() && (folder.back() == L' ' || folder.back() == L'.'))
		folder.pop_back();
	while (!folder.empty() && folder.front() == L' ')
		folder.erase(folder.begin());
	if (p.name.empty() || folder.empty())
		return msg = "Type a name for the preset first.", false;
	if (addc::builtin_preset_name(addc::lower(p.name)))
		return msg = "That is the name of a built-in preset - pick another name.", false;
	for (const AiPreset &o : ai_presets())
		if (addc::lower(o.name) == addc::lower(p.name))
			return msg = "A preset named \"" + p.name + "\" is already installed - pick another name.", false;
	const std::wstring root = root_dir(), dir = root + folder + L"\\";
	CreateDirectoryW(csf::lp(root.substr(0, root.size() - 1)).c_str(), nullptr);
	if (GetFileAttributesW(csf::lp(root + folder).c_str()) != INVALID_FILE_ATTRIBUTES ||
		GetFileAttributesW(csf::lp(root + folder + L".zip").c_str()) != INVALID_FILE_ATTRIBUTES)
		return msg = "An add-on named \"" + csf::narrow(folder) + "\" already exists in !ADD-ONs - pick another name.", false;
	if (!CreateDirectoryW(csf::lp(root + folder).c_str(), nullptr))
		return msg = "The add-on's folder could not be created.", false;
	const std::string text = addc::preset_text(p);
	const HANDLE f = CreateFileW(csf::lp(dir + L"presets.txt").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
	DWORD wr = 0;
	const bool ok = f != INVALID_HANDLE_VALUE && WriteFile(f, text.data(), DWORD(text.size()), &wr, nullptr) && wr == text.size();
	if (f != INVALID_HANDLE_VALUE)
		CloseHandle(f);
	if (!ok)
		return msg = "presets.txt could not be written.", false;
	logf("addons: preset \"%s\" saved as the add-on \"%s\"", p.name.c_str(), csf::narrow(folder).c_str());
	msg = "Saved as the add-on \"" + csf::narrow(folder) + "\" (F1 > Add-Ons > Ghost AI Presets). It is in the Ghost AI Preset list now.";
	start_scan();
	return true;
}

// ---------------------------------------------------------------- 5.9: the warmup animations in use
// The pools the warmup module reads, per character + situation - published under a lock of their own, so the game
// thread never waits for a scan or for F1 (g_mx).
std::mutex g_wu_mx;
std::map<std::pair<int, int>, WarmupPool> g_wu_pools; // guarded by g_wu_mx; only situations with an add-on animation
std::string g_wu_sig;                                 // guarded by g_mx (the log line only when something changed)

WarmupPool warmup_pool(int ch, int sit)
{
	std::lock_guard lk(g_wu_mx);
	const auto it = g_wu_pools.find({ ch, sit });
	return it == g_wu_pools.end() ? WarmupPool{} : it->second;
}

// every add-on animation as a checkbox slot, in list order (g_mx held)
void warmup_slots(std::vector<addc::WarmupSlot> &slots, std::vector<Addon::Warmup *> &who)
{
	for (Addon &a : g_list)
		for (Addon::Warmup &w : a.warmups)
		{
			addc::WarmupSlot s;
			s.ch = w.ch, s.sit = w.sit, s.usable = in_use(a), s.state = w.state;
			slots.push_back(s), who.push_back(&w);
		}
}
// the states the rules changed -> the list and t7ghost.ini (g_mx held)
void warmup_store(const std::vector<addc::WarmupSlot> &slots, const std::vector<Addon::Warmup *> &who)
{
	for (size_t i = 0; i < slots.size(); ++i)
		if (who[i]->state != slots[i].state)
		{
			who[i]->state = slots[i].state;
			WritePrivateProfileStringW(L"addons_warmups", who[i]->key.c_str(), std::to_wstring(slots[i].state).c_str(), ini_file().c_str());
		}
}
// after a scan, an add-on's checkbox or one of the two animation checkboxes (g_mx held)
void refresh_warmups()
{
	std::vector<addc::WarmupSlot> slots;
	std::vector<Addon::Warmup *> who;
	warmup_slots(slots, who);
	if (addc::warmup_normalise(slots))
	{
		for (size_t i = 0; i < slots.size(); ++i)
			if (who[i]->state != slots[i].state)
				logf("addons: warmup animation %s unticked - another add-on animation is the only one for that situation", csf::narrow(who[i]->key).c_str());
		warmup_store(slots, who);
	}
	std::map<std::pair<int, int>, WarmupPool> pools;
	std::string sig;
	int in_pools = 0, only = 0;
	for (size_t i = 0; i < slots.size(); ++i)
	{
		const std::pair<int, int> key{ slots[i].ch, slots[i].sit };
		if (!slots[i].usable || pools.count(key))
			continue;
		WarmupPool p;
		for (size_t j : addc::warmup_pool(slots, key.first, key.second, p.standard))
			p.anims.push_back(who[j]->anim), sig += who[j]->anim->id + (p.standard ? "+" : "!") + "\n";
		if (p.anims.empty())
			continue;
		in_pools += int(p.anims.size()), only += !p.standard;
		pools[key] = std::move(p);
	}
	{
		std::lock_guard lk(g_wu_mx);
		g_wu_pools = std::move(pools);
	}
	if (sig != g_wu_sig)
	{
		g_wu_sig = sig;
		logf("addons: warmup animations in use: %d (%d as the only animation of their situation)", in_pools, only);
	}
}

// F1: one of an animation's two checkboxes. which: 0 = "Enable Animation", 1 = "Enable this Animation Only"
void set_warmup(const std::wstring &key, int which, bool on)
{
	std::lock_guard lk(g_mx);
	std::vector<addc::WarmupSlot> slots;
	std::vector<Addon::Warmup *> who;
	warmup_slots(slots, who);
	for (size_t i = 0; i < slots.size(); ++i)
		if (who[i]->key == key)
		{
			which ? addc::warmup_tick_only(slots, i, on) : addc::warmup_tick_enable(slots, i, on);
			logf("addons: warmup animation %s - \"%s\" %s", csf::narrow(key).c_str(), which ? "Enable this Animation Only" : "Enable Animation", on ? "ticked" : "unticked");
			break;
		}
	warmup_store(slots, who);
	refresh_warmups();
}

bool warmup_cue_edit(const WarmupAnim &an, bool add, int frame, const std::string &ev, std::string &msg)
{
	if (an.sounds.empty())
		return msg = "The add-on \"" + an.pack + "\" is a zip: unpack it into a folder to place sounds on its animations.", false;
	std::string text;
	read_small(an.sounds, text); // no file yet = the first sound
	text = addc::plain_text(text);
	if (add)
	{
		text = addc::warmup_cues_add(text, an.ch, an.sit, frame, ev);
		msg = "placed " + ev + " on " + an.name + " at frame " + std::to_string(frame) + " (add-on \"" + an.pack + "\")";
	}
	else
	{
		addc::WarmupCueLine gone;
		if (!addc::warmup_cues_remove_last(text, an.ch, an.sit, gone))
			return msg = an.name + " has no sounds in the add-on \"" + an.pack + "\"", false;
		msg = "removed " + gone.ev + " (frame " + std::to_string(gone.frame) + ") from " + an.name + " (add-on \"" + an.pack + "\")";
	}
	const HANDLE f = CreateFileW(csf::lp(an.sounds).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	DWORD wr = 0;
	const bool ok = f != INVALID_HANDLE_VALUE && WriteFile(f, text.data(), DWORD(text.size()), &wr, nullptr) && wr == text.size();
	if (f != INVALID_HANDLE_VALUE)
		CloseHandle(f);
	if (!ok)
		return msg = "The add-on's sounds.txt could not be written.", false;
	// the pools get the new sounds at once (the animations themselves stay as loaded: same id)
	std::vector<addc::WarmupCueLine> cues;
	std::vector<std::string> bad;
	addc::parse_warmup_cues(text, cues, bad);
	std::lock_guard lk(g_mx);
	for (Addon &a : g_list)
		for (Addon::Warmup &w : a.warmups)
			if (w.anim && w.anim->sounds == an.sounds)
			{
				auto n = std::make_shared<WarmupAnim>(*w.anim);
				n->cues.clear();
				for (const addc::WarmupCueLine &c : cues)
					if (c.ch == w.ch && c.sit == w.sit)
						n->cues.push_back({ c.frame, c.ev });
				w.anim = n;
			}
	refresh_warmups();
	return true;
}

// ---------------------------------------------------------------- 5.10: the names in use
// What the game is told, published under a lock of its own (the text lookup hook asks on the game's threads).
// Strings handed to the game are never freed (the game may keep the pointer).
std::mutex g_text_mx;
std::map<std::string, const char *, std::less<>> g_text_game;      // text key -> the new name (g_text_mx)
std::map<std::string, const char *, std::less<>> g_text_stage_mod; // norm_name(stage mod name) -> the new name (g_text_mx)
std::map<int, std::vector<std::wstring>> g_text_ghosts;            // character id -> display names (g_text_mx)
std::map<std::string, std::string> g_text_tournament;              // Part B (g_text_mx)
std::map<int, std::string> g_text_menu_ch, g_text_menu_stage;      // the mod's own menus: character id / stage id -> the name as written (g_text_mx)
std::map<std::string, std::string> g_text_menu_mod;                // ... and norm_name(stage mod name in capitals) -> the name as written
std::atomic<bool> g_text_any{ false }, g_text_mods_any{ false };
// 5.10 Part C: the name pictures the renamed game names need (addons_names.hpp makes them on its own thread), and
// the names by a stage's art code for the stage mods' titles (stages_art.hpp)
std::vector<addc::NamePic> g_pic_jobs;                 // the wanted set (g_text_mx)
std::string g_pic_sig;                                 // ... and its signature, "" = nothing renamed (g_text_mx)
std::string g_pic_status, g_pic_problem;               // F1: grey / orange (g_text_mx)
std::map<std::string, std::string> g_text_title_code;  // stage art code -> the name as written (g_text_mx)
std::map<std::string, std::string> g_text_title_code_img, g_text_title_mod_img; // ... -> a maker's own title picture
                                                       // (path); a stage mod's by norm_name(its name in capitals)
std::string g_title_sig;                               // guarded by g_mx
void kick_name_pictures();
std::string g_text_sig, g_text_lang;                               // guarded by g_mx
const char *(*g_lang_code)() = nullptr; // the game's language code ("us", "de" ...) - set by main.cpp; null = unknown

std::set<std::pair<std::string, const char *>> g_text_told; // (key, name) already in the log this session (g_text_mx)
const char *game_text(const char *key)
{
	if (!g_text_any.load(std::memory_order_relaxed))
		return nullptr;
	const char *t = nullptr;
	bool first = false;
	{
		std::lock_guard lk(g_text_mx);
		const auto it = g_text_game.find(std::string_view(key));
		if (it == g_text_game.end())
			return nullptr;
		t = it->second, first = g_text_told.insert({ it->first, t }).second;
	}
	if (first) // once per name: the proof in the log that the game asked for it
		logf("addons: text - the game asked for the name %s: \"%s\" (a Text add-on's)", key, t);
	return t;
}
const char *stage_mod_text(const char *shown_name)
{
	if (!g_text_mods_any.load(std::memory_order_relaxed) || !shown_name)
		return nullptr;
	const std::string nm = addc::norm_name(shown_name);
	const char *t = nullptr;
	bool first = false;
	{
		std::lock_guard lk(g_text_mx);
		const auto it = g_text_stage_mod.find(nm);
		if (it == g_text_stage_mod.end())
			return nullptr;
		t = it->second, first = g_text_told.insert({ "mod " + it->first, t }).second;
	}
	if (first)
		logf("addons: text - the stage mod name \"%s\" is shown as \"%s\" (a Text add-on's)", shown_name, t);
	return t;
}
std::vector<std::wstring> ghost_names(int ch)
{
	std::lock_guard lk(g_text_mx);
	const auto it = g_text_ghosts.find(ch);
	return it == g_text_ghosts.end() ? std::vector<std::wstring>() : it->second;
}
std::string menu_char_name(int ch)
{
	if (!g_text_any.load(std::memory_order_relaxed))
		return {};
	std::lock_guard lk(g_text_mx);
	const auto it = g_text_menu_ch.find(ch);
	return it == g_text_menu_ch.end() ? std::string() : it->second;
}
std::string menu_stage_name(int stage_id)
{
	if (!g_text_any.load(std::memory_order_relaxed))
		return {};
	std::lock_guard lk(g_text_mx);
	const auto it = g_text_menu_stage.find(stage_id);
	return it == g_text_menu_stage.end() ? std::string() : it->second;
}
// 5.10 Part B: a Text add-on's text for one of the Ghost Tournament's own (tourney_text.hpp asks through g_override)
std::atomic<bool> g_text_tour_any{ false };
std::string tournament_text(const char *key)
{
	if (!g_text_tour_any.load(std::memory_order_relaxed))
		return {};
	std::lock_guard lk(g_text_mx);
	const auto it = g_text_tournament.find(key);
	return it == g_text_tournament.end() ? std::string() : it->second;
}
const bool g_ttext_set = (ttext::g_override = &tournament_text, true);
std::string title_stage_code(const std::string &art_code)
{
	if (!g_text_any.load(std::memory_order_relaxed))
		return {};
	std::lock_guard lk(g_text_mx);
	const auto it = g_text_title_code.find(art_code);
	return it == g_text_title_code.end() ? std::string() : it->second;
}
void name_picture_lines(std::string &status, std::string &problem)
{
	std::lock_guard lk(g_text_mx);
	status = g_pic_status, problem = g_pic_problem;
}
std::string upper_utf8(const std::string &s);
std::string title_stage_mod(const std::string &mod_name);
std::string menu_stage_mod_name(const std::string &mod_name)
{
	if (!g_text_mods_any.load(std::memory_order_relaxed))
		return {};
	const std::string nm = addc::norm_name(upper_utf8(mod_name));
	std::lock_guard lk(g_text_mx);
	const auto it = g_text_menu_mod.find(nm);
	return it == g_text_menu_mod.end() ? std::string() : it->second;
}

std::string title_stage_mod(const std::string &mod_name) { return menu_stage_mod_name(mod_name); }
std::string title_image_stage_code(const std::string &art_code)
{
	std::lock_guard lk(g_text_mx);
	const auto it = g_text_title_code_img.find(art_code);
	return it == g_text_title_code_img.end() ? std::string() : it->second;
}
std::string title_image_stage_mod(const std::string &mod_name)
{
	const std::string nm = addc::norm_name(upper_utf8(mod_name));
	std::lock_guard lk(g_text_mx);
	const auto it = g_text_title_mod_img.find(nm);
	return it == g_text_title_mod_img.end() ? std::string() : it->second;
}

// the game's own names, read once from its tables (Binary/list - read only). v2.0c: through the game's own file manager
// (gamefile.hpp; inside tkdata.bin on a normal install - up to v2.0c the loose files were opened, which only an unpacked
// install has: "system.bin error 3" in two players' logs). Read by the add-on scan FIRST, before it takes g_mx (it waits for
// the reads: first test 2026-12-27 read them under g_mx, a game-thread hook waited for g_mx, the game thread stopped and with
// it the game's file manager - the game froze). Any other caller never waits: empty names while the scan reads them.
const addc::GameNames &game_names()
{
	static addc::GameNames g, none;
	static std::atomic<bool> done{ false };
	static std::mutex mx;
	if (done.load())
		return g;
	std::unique_lock once(mx, std::try_to_lock);
	if (!once.owns_lock() || done.load())
		return done.load() ? g : none;
	// the text tables: system.bin, txt_day1.bin, then the patches' txt_update_001.. in order up to the first that is not there
	std::vector<std::string> files = { "system.bin", "txt_day1.bin" };
	for (int i = 1; i <= 99; ++i)
	{
		char n[32];
		snprintf(n, sizeof n, "txt_update_%03d.bin", i);
		files.push_back(n);
	}
	std::vector<addc::TextRecord> texts;
	std::vector<addc::CharRecord> chars;
	std::vector<addc::StageRecord> stages;
	std::vector<uint8_t> d;
	int read = 0;
	size_t tried_files = 0;
	for (size_t i = 0; i < files.size(); ++i)
	{
		const bool patch = i >= 2;
		if (!gfile::fetch("Binary/list/" + files[i], d, 90000, patch))
		{
			if (patch)
				break; // the last patch table was the one before
			++tried_files;
			continue;
		}
		++tried_files;
		if (d.size() <= (32u << 20) && addc::parse_text_table(d.data(), d.size(), texts))
			++read;
	}
	if (!gfile::fetch("Binary/list/character_list.bin", d) || !addc::parse_char_list(d.data(), d.size(), chars))
		logf("addons: text - the game's character table could not be read");
	if (!gfile::fetch("Binary/list/stage_list_console.bin", d) || !addc::parse_stage_list(d.data(), d.size(), stages))
		logf("addons: text - the game's stage table could not be read");
	g.build(texts, chars, stages);
	int nc = 0, ns = 0;
	for (const addc::GameNames::Entry &e : g.entries)
		(e.kind == 0 ? nc : ns)++;
	logf("addons: text - the game's names read from %d of %zu text tables: %d character name(s), %d stage name(s)", read, tried_files, nc, ns);
	done = true;
	return g;
}

std::string upper_utf8(const std::string &s)
{
	const std::wstring w = widen(s);
	if (w.empty())
		return {};
	std::wstring u(w.size(), L'\0'); // capitals of any alphabet, one for one
	if (!LCMapStringW(LOCALE_INVARIANT, LCMAP_UPPERCASE, w.c_str(), int(w.size()), u.data(), int(u.size())))
		return s;
	return csf::narrow(u);
}
const char *text_keep(const std::string &s) // never freed
{
	static std::set<std::string> pool;
	return pool.insert(s).first->c_str();
}

// after a scan or an add-on's checkbox, and when the game's language changes (g_mx held)
void refresh_text()
{
	std::vector<addc::TextSource> src;
	std::vector<addc::ImageSource> isrc; // 5.10 C: the same add-ons' own name pictures
	std::vector<Addon *> who;
	for (Addon &a : g_list)
	{
		a.text_lines.clear(), a.text_notes.clear(), a.text_problems.clear(), a.text_pics = false;
		if ((a.texts.empty() && a.text_images.empty()) || !in_use(a))
			continue;
		addc::TextSource s;
		s.pack = a.name, s.files = a.texts;
		src.push_back(std::move(s)), who.push_back(&a);
		isrc.push_back({ a.name, a.text_images });
	}
	const std::string lang = g_lang_code ? g_lang_code() : "";
	g_text_lang = lang;
	addc::TextResult o;
	if (!src.empty())
		addc::resolve_text(game_names(), src, lang, o);
	for (size_t i = 0; i < who.size(); ++i)
		who[i]->text_lines = o.lines[i], who[i]->text_notes = o.notes[i], who[i]->text_problems = o.problems[i];
	std::string sig = lang + "\n";
	std::map<std::string, const char *, std::less<>> game, mods;
	std::map<int, std::vector<std::wstring>> ghosts;
	std::map<std::string, std::string> tour;
	std::map<int, std::string> menu_ch, menu_stage; // the mod's own menus: the names as written
	std::map<std::string, std::string> menu_mod;
	for (const auto &[key, r] : o.game)
	{
		if (r.src < who.size())
			who[r.src]->text_pics = true;
		game[key] = text_keep(r.caps ? upper_utf8(r.text) : r.text), sig += key + "=" + r.text + "\n";
		for (const addc::GameNames::Entry &e : game_names().entries)
			if (e.key == key)
			{
				if (e.ch >= 0)
					menu_ch[e.ch] = r.text;
				for (int id : e.stages)
					menu_stage[id] = r.text;
			}
	}
	for (const auto &[key, r] : o.stage_mods) // keyed by the mod's name in capitals (as the framework shows it)
	{
		const std::string k = addc::norm_name(upper_utf8(r.what));
		mods[k] = text_keep(upper_utf8(r.text)), menu_mod[k] = r.text, sig += "mod " + key + "=" + r.text + "\n";
		if (r.src < who.size())
			who[r.src]->text_pics = true;
	}
	// 5.10 Part C: the pictures the renamed game names need, and the names for the stage mods' titles
	std::vector<addc::NamePic> pics = addc::name_pictures(game_names(), o.game);
	addc::ImageResult io; // ... and the makers' own pictures in place of drawn ones
	addc::resolve_name_images(game_names(), isrc, pics, io);
	for (size_t i = 0; i < who.size(); ++i)
	{
		who[i]->text_lines.insert(who[i]->text_lines.end(), io.lines[i].begin(), io.lines[i].end());
		who[i]->text_notes.insert(who[i]->text_notes.end(), io.notes[i].begin(), io.notes[i].end());
		who[i]->text_problems.insert(who[i]->text_problems.end(), io.problems[i].begin(), io.problems[i].end());
		if (io.used[i])
			who[i]->text_pics = true;
	}
	std::string pic_sig, title_sig;
	std::map<std::string, std::string> title_code, title_code_img, title_mod_img;
	for (const addc::NamePic &p : pics)
	{
		pic_sig += std::to_string(p.kind) + ":" + p.code + "=" + p.text + "|" + p.img + p.img_stamp + "|" + p.img_bar + p.img_bar_stamp + "\n";
		if (p.kind != 1)
			continue;
		if (!p.text.empty())
			title_code[p.code] = p.text;
		if (!p.img.empty())
			title_code_img[p.code] = p.img;
		title_sig += p.code + "=" + p.text + "|" + p.img + p.img_stamp + "\n";
	}
	for (const auto &[k, f] : io.stage_mods)
		title_mod_img[addc::norm_name(upper_utf8(f.name))] = f.path, title_sig += "mod picture " + k + "=" + f.path + f.stamp + "\n";
	for (const auto &[k, text] : menu_mod)
		title_sig += "mod " + k + "=" + text + "\n";
	bool pics_changed = false;
	for (const auto &[ch, names] : o.ghosts)
		for (const std::string &n : names.second)
			ghosts[ch].push_back(widen(n)), sig += "ghost " + std::to_string(ch) + "=" + n + "\n";
	for (const auto &[key, r] : o.tournament)
		tour[key] = r.text, sig += "tour " + key + "=" + r.text + "\n";
	const size_t ng = game.size(), nm = mods.size(), nh = ghosts.size(), nt = tour.size();
	{
		std::lock_guard lk(g_text_mx);
		g_text_game = std::move(game), g_text_stage_mod = std::move(mods), g_text_ghosts = std::move(ghosts), g_text_tournament = std::move(tour);
		g_text_menu_ch = std::move(menu_ch), g_text_menu_stage = std::move(menu_stage), g_text_menu_mod = std::move(menu_mod);
		g_text_any = !g_text_game.empty(), g_text_mods_any = !g_text_stage_mod.empty();
		g_text_tour_any = !g_text_tournament.empty();
		g_text_title_code = std::move(title_code);
		g_text_title_code_img = std::move(title_code_img), g_text_title_mod_img = std::move(title_mod_img);
		pics_changed = pic_sig != g_pic_sig;
		g_pic_jobs = std::move(pics), g_pic_sig = pic_sig;
	}
	if (pics_changed)
		kick_name_pictures();
	if (title_sig != g_title_sig)
	{
		g_title_sig = title_sig;
#ifndef CSF_SCAN_ONLY
		csf::titles_changed(); // the stage mods' titles are made from these names (stages_art.hpp)
#endif
	}
	if (sig != g_text_sig)
	{
		const bool first_empty = g_text_sig.empty() && src.empty();
		g_text_sig = sig;
		if (!first_empty)
			logf("addons: text in use - %zu game name key(s), %zu stage mod name(s), Ghost names for %zu character(s), %zu Ghost Tournament text(s) (game language \"%s\")", ng, nm, nh, nt, lang.c_str());
	}
}
// the worker, about once a second: the game's language was changed in its options -> the language files again
void text_lang_tick()
{
	if (!g_lang_code)
		return;
	const std::string lang = g_lang_code();
	std::lock_guard lk(g_mx);
	if (lang != g_text_lang)
		refresh_text();
}

// ---------------------------------------------------------------- 5.3: the game-file paks
#ifndef CSF_SCAN_ONLY
// a mounted pak answers / stops answering
void set_live(int idx, bool on, const std::string &what)
{
	if (idx < 0 || idx >= csf::g_nlive.load())
		return;
	csf::g_live[idx].slot = false;
	if (csf::g_live[idx].active.exchange(on) != on)
		logf("addons: %s %s", what.c_str(), on ? "ACTIVE" : "inactive");
}
#else
void set_live(int, bool, const std::string &) {}
#endif

#include "addons_names.hpp" // 5.10 Part C: the renamed names' pictures (inside namespace addons)

// after a scan, a checkbox or a mount (g_mx held): every pak's order, which mounted paks answer, the F1 lines
void refresh_paks()
{
	// orders, in list order (g_list is sorted A-Z, an add-on's paks too)
	std::vector<std::string> seq;
	for (const Addon &a : g_list)
		if (a.kind != addc::kNone)
			for (const std::wstring &p : a.paks)
				seq.push_back(pak_key(p));
	const std::vector<int> orders = addc::assign_orders(seq, g_pak_order);
	// who answers: the mounted paks of the add-ons in use; everything else of ours is silent
	std::map<std::string, std::string> use; // pak -> its add-on's name
	const bool items = g_lifebar_items.load();
	for (const Addon &a : g_list)
		if (in_use(a))
			for (const std::wstring &p : a.paks)
				if (!items || a.kind != addc::kLifebars || g_lifebar_on.count(pak_key(p)))
					use[pak_key(p)] = a.name;
	for (const auto &[key, idx] : g_pak_live)
	{
		const auto u = use.find(key);
		const size_t cut = key.find_last_of("\\/");
		set_live(idx, u != use.end(), (u != use.end() ? u->second + ": " : std::string()) + key.substr(cut == std::string::npos ? 0 : cut + 1));
	}
	// the same file in two add-ons that are in use
	std::vector<addc::PakFiles> pf;
	for (size_t i = 0; i < g_list.size(); ++i)
		if (in_use(g_list[i]) && !(items && g_list[i].kind == addc::kLifebars)) // lifebar items: one at a time
			for (const std::wstring &p : g_list[i].paks)
			{
				const std::string key = pak_key(p);
				const auto f = g_pak_files.find(key);
				const auto o = g_pak_order.find(key);
				if (f != g_pak_files.end() && o != g_pak_order.end())
					pf.push_back({ int(i), o->second, &f->second });
			}
	const auto clashes = addc::pak_clashes(pf);
	g_pak_wait = false;
	for (size_t i = 0; i < g_list.size(); ++i)
	{
		Addon &a = g_list[i];
		a.pak_lines.clear(), a.pak_notes.clear(), a.pak_problems.clear();
		if (a.kind == addc::kNone || a.paks.empty())
			continue;
		int live = 0, wait = 0, failed = 0, no_room = 0;
		for (const std::wstring &p : a.paks)
		{
			const std::string key = pak_key(p);
			const auto l = g_pak_live.find(key);
			if (!g_pak_order.count(key))
				++no_room;
			else if (l == g_pak_live.end())
				++wait;
			else
				++(l->second >= 0 ? live : failed);
		}
		if (!a.enabled)
			continue;
		if (g_pak_no_mount)
			wait = 0, a.pak_problems.push_back("Its pak files are not loaded: the game's pak functions were not found (see t7ghost.log).");
		if (live)
			a.pak_lines.push_back("Pak files in use: " + std::to_string(live) + (wait ? " (" + std::to_string(wait) + " more loading...)" : ""));
		else if (wait)
			a.pak_lines.push_back("Pak files: loading...");
		g_pak_wait = g_pak_wait || wait;
		if (failed)
			a.pak_problems.push_back(count_text(failed, "pak file", "pak files") + " could not be loaded by the game (see t7ghost.log).");
		if (no_room)
			a.pak_problems.push_back(count_text(no_room, "pak file is", "pak files are") + " not loaded: too many pak files are installed as add-ons.");
		if (const auto c = clashes.find(int(i)); c != clashes.end())
			for (const auto &[other, n] : c->second)
			{
				const std::string &who = g_list[size_t(other)].name;
				if (n.lost)
					a.pak_notes.push_back("\"" + who + "\" changes " + count_text(n.lost, "file", "files") + " this add-on changes too: \"" + who + "\" is used for " + (n.lost == 1 ? "it." : "them."));
				if (n.won)
					a.pak_notes.push_back("\"" + who + "\" changes " + count_text(n.won, "file", "files") + " this add-on changes too: this add-on is used for " + (n.won == 1 ? "it." : "them."));
			}
	}
}

#ifndef CSF_SCAN_ONLY
// mount the paks of the ticked add-ons that are not mounted yet (the scan's thread; waits for the game's first
// frames once, like csf::after_scan)
void mount_paks()
{
	static bool waited = false;
	if (!waited)
	{
		for (int t = 0; t < 600 && !(gbt::g_frames && csf::g_platform.load()); ++t)
			Sleep(100);
		waited = true;
	}
	struct Todo { std::wstring path; std::string key, name; int order; };
	std::vector<Todo> todo;
	{
		std::lock_guard lk(g_mx);
		for (const Addon &a : g_list)
			if (in_use(a))
				for (const std::wstring &p : a.paks)
				{
					const std::string key = pak_key(p);
					const auto o = g_pak_order.find(key);
					if (o != g_pak_order.end() && !g_pak_live.count(key))
						todo.push_back({ p, key, a.name, o->second });
				}
	}
	if (!todo.empty())
	{
		std::lock_guard mk(csf::g_mount_mx);
		const uintptr_t self = csf::g_platform.load();
		if (!self)
		{
			logf("addons: no pak lookup seen (the game's pak functions were not found) - %zu pak file(s) not loaded", todo.size());
			std::lock_guard lk(g_mx);
			g_pak_no_mount = true;
		}
		else
			for (const Todo &t : todo)
			{
				const std::wstring fn = t.path.substr(t.path.find_last_of(L"\\/") + 1);
				const bool has_p = csf::strip_p(fn).size() + 4 < fn.size(); // UE adds 100 to a "_P" pak's order itself
				const int before = csf::g_nlive.load();
				const bool room = csf::mount_live(self, t.path, uint32_t(t.order - (has_p ? 100 : 0)), L"addon:" + widen(t.key), t.name);
				std::lock_guard lk(g_mx);
				g_pak_live[t.key] = csf::g_nlive.load() > before ? before : -1;
				if (!room)
					break;
			}
	}
	std::lock_guard lk(g_mx);
	refresh_paks();
}
#else
void mount_paks() {}
#endif

#include "addons_plugins.hpp" // 5.4: the plugin loader (inside namespace addons)

// ---------------------------------------------------------------- the scan
void scan()
{
	static bool first = true;
	if (first)
		first = false, marker_check(), running_check(); // 5.4: did the game die while a plugin was starting last time? 5.7: later?
	(void)game_names(); // v2.0c: the game's tables, read now - never under g_mx (see game_names)
	g_scan_pak_files.clear();
	const std::wstring root = root_dir();
	CreateDirectoryW(csf::lp(root.substr(0, root.size() - 1)).c_str(), nullptr); // the folder is there for the player to find
	const bool exists = is_dir(root);
	struct Entry { std::wstring name; bool dir; };
	std::vector<Entry> entries;
	if (exists)
	{
		WIN32_FIND_DATAW fd;
		const HANDLE h = FindFirstFileW(csf::lp(root + L"*").c_str(), &fd);
		if (h != INVALID_HANDLE_VALUE)
		{
			do
			{
				const std::wstring n = fd.cFileName;
				if (n != L"." && n != L"..")
					entries.push_back({ n, (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0 });
			} while (FindNextFileW(h, &fd));
			FindClose(h);
		}
	}
	std::sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) { return _wcsicmp(a.name.c_str(), b.name.c_str()) < 0; });
	std::vector<Addon> list;
	std::vector<std::wstring> zips;
	int ignored = 0;
	bool examples = false;
	for (const Entry &e : entries)
	{
		if (e.dir && addc::is_examples_folder(e.name)) // the shipped examples: never an add-on, never in F1
		{
			examples = true;
			continue;
		}
		Addon a;
		a.file = e.name, a.key = addc::ini_key(e.name);
		std::vector<File> files;
		if (e.dir)
		{
			a.container = kFolder, a.dir = root + e.name + L"\\";
			a.name = csf::narrow(e.name);
			list_files(a.dir, "", files);
		}
		else if (has_ext(e.name, L".zip"))
		{
			a.container = kZip;
			a.name = csf::narrow(e.name.substr(0, e.name.size() - 4));
			zips.push_back(e.name);
			std::string err, remark;
			a.dir = zip_folder(root + e.name, e.name, err, remark, a.zip_note);
			if (!a.zip_note.empty())
				logf("addons: %s changed while its files are in use - the earlier version stays until the next game start", csf::narrow(e.name).c_str());
			if (a.dir.empty())
			{
				a.note = "This zip could not be used: " + err + ".";
				list.push_back(std::move(a));
				continue;
			}
			if (!remark.empty())
				a.problems.push_back(remark);
			list_files(a.dir, "", files);
		}
		else if (has_ext(e.name, L".pak") || has_ext(e.name, L".dll") || has_ext(e.name, L".asi"))
		{
			a.container = kLoose;
			a.name = csf::narrow(has_ext(e.name, L".pak") ? csf::strip_p(e.name) : e.name.substr(0, e.name.size() - 4));
			files.push_back({ root + e.name, csf::narrow(e.name) });
		}
		else if (has_ext(e.name, L".rar") || has_ext(e.name, L".7z"))
		{
			a.container = kLoose;
			a.name = csf::narrow(e.name);
			a.note = "Unpack this archive first: only folders and .zip files are read.";
			list.push_back(std::move(a));
			continue;
		}
		else
		{
			++ignored; // a readme or anything else lying in the folder
			continue;
		}
		inspect(a, files);
		a.enabled = GetPrivateProfileIntW(L"addons", a.key.c_str(), 1, ini_file().c_str()) != 0;
		wchar_t why[16] = {};
		GetPrivateProfileStringW(L"addons_off", a.key.c_str(), L"", why, 16, ini_file().c_str());
		a.off_reason = why;
		list.push_back(std::move(a));
	}
	clean_cache(zips);
	const int n = ++g_scan_count;
	int loaded = 0;
	for (const Addon &a : list)
		loaded += a.kind != addc::kNone;
	logf("addons: scan %d - %s, %d add-on(s), %d not loaded, %d other file(s) ignored%s", n,
		exists ? "folder found" : "the !ADD-ONs folder could not be made", loaded, int(list.size()) - loaded, ignored,
		examples ? " (the examples folder !!EXAMPLE_ADD-ONS is skipped)" : "");
	for (const Addon &a : list)
	{
		std::string also;
		for (int k : a.also)
			also += std::string(also.empty() ? " + " : ", ") + addc::kind_name(k);
		logf("addons:   %s [%s%s] %s%s%s - %s%s%s", a.name.c_str(), addc::kind_name(a.kind), also.c_str(),
			a.container == kFolder ? "folder" : a.container == kZip ? "zip" : "file",
			a.manifest ? ", pack.txt" : "", a.kind == addc::kNone ? "" : a.enabled ? ", on" : ", off",
			a.contents.empty() ? "nothing usable" : a.contents.c_str(), a.note.empty() ? "" : " - ", a.note.c_str());
		for (const std::string &p : a.problems)
			logf("addons:     ! %s", p.c_str());
	}
	std::lock_guard lk(g_mx);
	g_list = std::move(list), g_root = root, g_root_exists = exists;
	for (auto &[key, names] : g_scan_pak_files)
		g_pak_files[key] = std::move(names);
	g_scan_pak_files.clear();
	refresh_ghost();
	refresh_presets();
	refresh_warmups();
	refresh_text();
	refresh_paks();
	refresh_plugins();
}

void start_scan()
{
	bool idle = false;
	if (g_scanning.compare_exchange_strong(idle, true))
		std::thread([] {
			scan();
			mount_paks();
			if (g_lifebars_changed)
				g_lifebars_changed();
			load_plugins();
			g_scanning = false;
		}).detach();
}

// W7: the Lifebars add-ons in use, in list order (A-Z), with their paks
struct LifebarAddon { std::wstring key; std::string name; std::vector<std::wstring> paks; };
std::vector<LifebarAddon> lifebar_addons()
{
	std::lock_guard lk(g_mx);
	std::vector<LifebarAddon> out;
	for (const Addon &a : g_list)
		if (in_use(a) && a.kind == addc::kLifebars && !a.paks.empty())
			out.push_back({ a.key, a.name, a.paks });
	return out;
}
// W7: the paks of the equipped lifebar add-on answer, every other lifebar add-on's are silent
void set_lifebar_paks(const std::vector<std::wstring> &paks)
{
	std::lock_guard lk(g_mx);
	std::set<std::string> on;
	for (const std::wstring &p : paks)
		on.insert(pak_key(p));
	if (on == g_lifebar_on)
		return;
	g_lifebar_on = std::move(on);
	refresh_paks();
}

// the F1 checkbox
void set_enabled_locked(const std::wstring &key, bool on);
void set_enabled(const std::wstring &key, bool on)
{
	WritePrivateProfileStringW(L"addons", key.c_str(), on ? L"1" : L"0", ini_file().c_str());
	{
		std::lock_guard lk(g_mx);
		set_enabled_locked(key, on);
	}
	if (g_lifebars_changed)
		g_lifebars_changed();
}
void set_enabled_locked(const std::wstring &key, bool on)
{
	for (Addon &a : g_list)
		if (a.key == key)
		{
			a.enabled = on;
			if (on && !a.off_reason.empty()) // 5.4: switched off by us after a plugin crash - ticked again = try again
				a.off_reason.clear(), WritePrivateProfileStringW(L"addons_off", key.c_str(), nullptr, ini_file().c_str());
			logf("addons: %s switched %s", a.name.c_str(), on ? "on" : "off");
		}
	refresh_ghost();
	refresh_presets();
	refresh_warmups();
	refresh_text();
	refresh_paks();
	refresh_plugins();
	// a pak of an add-on ticked for the first time this session: mounted on a thread of its own (a running scan does it)
	bool idle = false;
	if (g_pak_wait && !g_pak_no_mount && g_scanning.compare_exchange_strong(idle, true))
		std::thread([] { mount_paks(); g_scanning = false; }).detach();
}

} // namespace addons
