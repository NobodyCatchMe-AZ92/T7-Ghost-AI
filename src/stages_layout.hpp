// v2.0 W4 step 4.6 (2026-12-05): the online compatibility check - included inside namespace csf by stages_cs.hpp
// (part of the scan: file reads only, no game access; tests/csf_test.cpp and tools/csf_layout build it too).
//
// Each stage mod's LAYOUT (walls, floor breaks, round start markers - src/stagelayout.hpp) is compared with the
// layout of the stage it was made for, as the game's own paks hold it:
//  - the mod's side: its level files (add-ons over the stage pak, as mounted) over the game's own files of the level;
//  - the game's side: the game's own files (Content\Paks, never ~Mods), in the game's answering order: "_P" chunks
//    before plain ones, each group in reverse name order (W4 4.0 recon) - pakchunk1_P, pakchunk0_P, pakchunk2,
//    pakchunk1, pakchunk0 (stg14_reload exists in pakchunk1 AND in pakchunk2 with other walls: the newer one counts).
// Result per mod (Mod::layout): same / unique / could not be checked. Author's rule 2026-12-05: a Replace stays on
// online only when its layout is the SAME; unique or unchecked = the vanilla stage online (F1 shows a red line);
// Custom Slots never go online.
// Level files are large (up to 117 MB) and mostly hold no layout: only the header is read first; what a file holds
// is cached in t7ghost\csf_layout.cache per (pak, size, time, entry), so later scans read nothing.
//
// The route for the Ghost AI (a later task, not used yet): layout_for_stage(id) / outline_for_stage(id) - the layout
// of the stage with that id as it is played now (a Custom Slot's mod, an active Replace, else the game's own), the
// outline in walls.txt's form (stlay::build_outline / to_walls_text).

struct LevelFile
{
	std::wstring pak;
	uint64_t off = 0, size = 0;
	uint32_t comp = 0;
};

// "stg14_geom.umap" (lower case) when `name` is a level file directly in a Maps folder, else ""
inline std::string level_file_name(const std::string &name)
{
	const size_t m = name.rfind("/Maps/");
	if (m == std::string::npos)
		return {};
	std::string f = name.substr(m + 6);
	if (f.find('/') != std::string::npos || f.size() < 10 || _strnicmp(f.c_str(), "stg", 3) != 0 || _stricmp(f.c_str() + f.size() - 5, ".umap") != 0)
		return {};
	for (char &c : f)
		c = char(tolower(c));
	const size_t us = f.rfind('_');
	return us == std::string::npos || us < 4 ? std::string() : f;
}
inline std::string level_of_file(const std::string &f) { return f.substr(0, f.rfind('_')); }

// the game's own paks in its answering order
inline std::vector<std::wstring> vanilla_paks()
{
	std::vector<std::wstring> v;
	const std::wstring dir = win64_dir() + L"..\\..\\Content\\Paks\\";
	WIN32_FIND_DATAW fd;
	HANDLE h = FindFirstFileW(lp(dir + L"*.pak").c_str(), &fd);
	if (h == INVALID_HANDLE_VALUE)
		return v;
	do
		if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
			v.push_back(fd.cFileName);
	while (FindNextFileW(h, &fd));
	FindClose(h);
	auto is_p = [](const std::wstring &n) { return strip_p(n).size() + 4 < n.size(); };
	std::sort(v.begin(), v.end(), [&](const std::wstring &a, const std::wstring &b) {
		if (is_p(a) != is_p(b))
			return is_p(a);
		return _wcsicmp(a.c_str(), b.c_str()) > 0;
	});
	for (std::wstring &n : v)
		n = dir + n;
	return v;
}

std::mutex g_layout_mx; // everything below
struct LayoutState
{
	bool vanilla_read = false;
	std::map<std::string, LevelFile> vanilla;       // level file name -> the game's own copy that answers
	std::vector<std::string> vanilla_unreadable;  // the game's paks whose index could not be read
	std::map<std::string, std::string> cache;     // file identity -> stlay::to_text
	bool cache_read = false, cache_dirty = false;
	std::map<std::string, std::shared_ptr<const stlay::Layout>> of_level; // the game's own layout per level
	std::map<std::wstring, std::shared_ptr<const stlay::Layout>> of_mod;  // mod key -> its layout (as played)
	std::map<std::shared_ptr<const stlay::Layout>, std::shared_ptr<const stlay::Outline>> outlines; // the key keeps the layout alive
} g_lay;

inline std::wstring layout_cache_file() { return g_dir + L"csf_layout.cache"; }

inline void layout_cache_load()
{
	if (g_lay.cache_read)
		return;
	g_lay.cache_read = true;
	FILE *f = _wfopen(lp(layout_cache_file()).c_str(), L"rb");
	if (!f)
		return;
	std::string all;
	char buf[65536];
	for (size_t n; (n = fread(buf, 1, sizeof buf, f)) > 0;)
		all.append(buf, n);
	fclose(f);
	if (all.rfind("csf layout cache 6\n", 0) != 0)
		return;
	for (size_t p = all.find("\nfile "); p != std::string::npos;)
	{
		const size_t ke = all.find('\n', p + 1), next = all.find("\nfile ", ke);
		if (ke == std::string::npos)
			break;
		g_lay.cache[all.substr(p + 6, ke - p - 6)] = all.substr(ke + 1, (next == std::string::npos ? all.size() : next + 1) - ke - 1);
		p = next;
	}
}

inline void layout_cache_save()
{
	if (!g_lay.cache_dirty)
		return;
	g_lay.cache_dirty = false;
	const std::wstring tmp = layout_cache_file() + L".tmp";
	FILE *f = _wfopen(lp(tmp).c_str(), L"wb");
	if (!f)
		return;
	std::string all = "csf layout cache 6\n";
	for (const auto &[k, v] : g_lay.cache)
		all += "file " + k + "\n" + v;
	const bool ok = fwrite(all.data(), 1, all.size(), f) == all.size();
	fclose(f);
	if (ok)
		MoveFileExW(lp(tmp).c_str(), lp(layout_cache_file()).c_str(), MOVEFILE_REPLACE_EXISTING);
}

// the game's own level files (read once per session: the game's paks do not change while it runs)
inline void vanilla_level_files()
{
	if (g_lay.vanilla_read)
		return;
	g_lay.vanilla_read = true;
	for (const std::wstring &p : vanilla_paks())
	{
		const bool ok = pak_index(p, [&](const std::string &n, uint64_t off, uint64_t size, uint32_t comp) {
			if (const std::string f = level_file_name(n); !f.empty())
				g_lay.vanilla.insert({ f, LevelFile{ p, off, size, comp } }); // the first pak that has it answers
		});
		if (!ok)
			g_lay.vanilla_unreadable.push_back(narrow(p.substr(p.find_last_of(L"\\/") + 1)));
	}
}

// what one level file holds (from the cache, else read: the header first, the whole file only when it can hold
// layout data)
inline bool level_data(const LevelFile &f, stlay::Level &out, std::string &err)
{
	WIN32_FILE_ATTRIBUTE_DATA a{};
	if (!GetFileAttributesExW(lp(f.pak).c_str(), GetFileExInfoStandard, &a))
		return err = "the pak is gone", false;
	char id[96];
	snprintf(id, sizeof id, "|%llu|%llu|%llu|%llu", (unsigned long long)((uint64_t(a.nFileSizeHigh) << 32) | a.nFileSizeLow),
		(unsigned long long)((uint64_t(a.ftLastWriteTime.dwHighDateTime) << 32) | a.ftLastWriteTime.dwLowDateTime), (unsigned long long)f.off, (unsigned long long)f.size);
	const std::string key = narrow(f.pak) + id;
	layout_cache_load();
	if (auto it = g_lay.cache.find(key); it != g_lay.cache.end() && stlay::from_text(it->second, out))
		return true;
	out = {};
	const std::wstring path = lp(f.pak);
	std::vector<uint8_t> d;
	if (!stlay::read_entry(path, f.off, d, err, 1 << 16))
		return false;
	const size_t head = stlay::header_size(d.data(), d.size());
	if (!head)
		return err = "not a level file this check can read", false;
	if (head > d.size() && !stlay::read_entry(path, f.off, d, err, head))
		return false;
	bool any = false;
	if (d.size() < head || !stlay::mentions_layout(d.data(), head, any, err))
		return err = err.empty() ? "a cut-off level file" : err, false;
	if (any && (!stlay::read_entry(path, f.off, d, err) || !stlay::parse_level(d.data(), d.size(), out, err)))
		return false;
	g_lay.cache[key] = stlay::to_text(out), g_lay.cache_dirty = true;
	return true;
}

// the game's own layout of a level (nullptr + err when a file cannot be read)
inline std::shared_ptr<const stlay::Layout> vanilla_layout(const std::string &level, std::string &err)
{
	vanilla_level_files();
	if (auto it = g_lay.of_level.find(level); it != g_lay.of_level.end())
		return it->second;
	auto l = std::make_shared<stlay::Layout>();
	bool any = false;
	for (const auto &[name, file] : g_lay.vanilla)
		if (level_of_file(name) == level)
		{
			stlay::Level one;
			std::string e;
			if (!level_data(file, one, e))
				return err = "the game's own " + name + ": " + e, nullptr;
			l->add(one), any = true;
		}
	if (!any)
		return err = "the game's own files of " + level + " were not found", nullptr;
	return g_lay.of_level[level] = l;
}

// one mod's check (scan thread; g_layout_mx held). `log` = print the details
inline void check_layout(Mod &m, bool log)
{
	if (m.level.empty() || m.pak.empty())
		return;
	auto done = [&](int verdict, const std::string &why) {
		const bool changed = m.layout != verdict || m.layout_why != why;
		m.layout = verdict, m.layout_why = why;
		if (log || changed)
			logf("csf: layout of %s (%s): %s%s%s", narrow(m.name).c_str(), m.level.c_str(),
				verdict == stlay::kSame ? "SAME as the stage's own - a Replace stays on online" : verdict == stlay::kUnique ? "UNIQUE - offline only" : "NOT CHECKED - offline only",
				why.empty() ? "" : ": ", why.c_str());
	};
	std::string err;
	const std::shared_ptr<const stlay::Layout> van = vanilla_layout(m.level, err);
	if (!van)
		return done(stlay::kUnchecked, err);
	if (!g_lay.vanilla_unreadable.empty())
		return done(stlay::kUnchecked, "the game's own pak " + g_lay.vanilla_unreadable[0] + " could not be read");
	// the mod's files: the stage pak, then each add-on over it (as mounted: later add-ons answer first)
	std::map<std::string, LevelFile> mine;
	std::vector<std::wstring> paks{ m.pak };
	paks.insert(paks.end(), m.addons.begin(), m.addons.end());
	std::string odd_file;
	for (const std::wstring &p : paks)
	{
		const bool ok = pak_index(p, [&](const std::string &n, uint64_t off, uint64_t size, uint32_t comp) {
			if (const std::string f = level_file_name(n); !f.empty() && level_of_file(f) == m.level)
				mine[f] = LevelFile{ p, off, size, comp };
			// the game's own wall parts replaced: nothing this check reads would show it
			std::string low = n;
			for (char &c : low)
				c = char(tolower(c));
			if (odd_file.empty() && (low.find("/bp_wallbreak") != std::string::npos || low.find("/bp_floorbreak") != std::string::npos ||
					low.find("/sm_commonbox") != std::string::npos || low.find("/tekkenplayerstart") != std::string::npos))
				odd_file = n.substr(n.find_last_of('/') + 1);
		});
		if (!ok)
			return done(stlay::kUnchecked, narrow(p.substr(p.find_last_of(L"\\/") + 1)) + " could not be read");
	}
	if (!odd_file.empty())
		return done(stlay::kUnchecked, "it replaces a wall part of the game (" + odd_file + ")");
	auto l = std::make_shared<stlay::Layout>();
	std::string replaced;
	for (const auto &[name, file] : g_lay.vanilla)
		if (level_of_file(name) == m.level && !mine.count(name))
		{
			stlay::Level one;
			if (!level_data(file, one, err))
				return done(stlay::kUnchecked, "the game's own " + name + ": " + err);
			l->add(one);
		}
	for (const auto &[name, file] : mine)
	{
		stlay::Level one;
		if (!level_data(file, one, err))
			return done(stlay::kUnchecked, name + ": " + err);
		l->add(one);
		replaced += (replaced.empty() ? "" : " ") + name.substr(m.level.size() + 1, name.size() - m.level.size() - 6);
	}
	g_lay.of_mod[m.key] = l;
	const stlay::Result r = stlay::compare(*l, *van);
	done(r.verdict, r.why);
	if (log)
	{
		logf("csf:   its level files: %s; %zu wall(s), the stage's own %zu", replaced.c_str(), l->walls.size(), van->walls.size());
		for (const std::string &s : r.lines)
			logf("csf:   %s", s.c_str());
	}
}

// after a scan (scan thread): every usable mod's check; the results go into g_mods
inline void check_layouts()
{
	std::vector<Mod> mods;
	{
		std::lock_guard lk(g_mx);
		mods = g_mods;
	}
	const ULONGLONG t0 = GetTickCount64();
	{
		std::lock_guard lk(g_layout_mx);
		static std::set<std::wstring> logged; // details once per mod and session
		for (Mod &m : mods)
			check_layout(m, logged.insert(m.key + L"|" + m.pak).second);
		layout_cache_save();
	}
	int same = 0, unique = 0, unchecked = 0;
	std::lock_guard lk(g_mx);
	for (Mod &g : g_mods)
		for (const Mod &m : mods)
			if (m.key == g.key && m.pak == g.pak && !m.level.empty())
			{
				g.layout = m.layout, g.layout_why = m.layout_why;
				same += m.layout == stlay::kSame, unique += m.layout == stlay::kUnique, unchecked += m.layout == stlay::kUnchecked;
			}
	logf("csf: layout check - %d same, %d unique, %d not checked (%llu ms)", same, unique, unchecked, (unsigned long long)(GetTickCount64() - t0));
}

// ---------------------------------------------------------------- the route for the Ghost AI (not used yet)
// The layout of the stage with this id as it is played now: a Custom Slot's id -> its mod; a vanilla id -> the mod
// that replaces its level (while that Replace is on: offline, or online with the same layout), else the game's own.
// nullptr when it is not known (the scan's check has not run yet, or a file could not be read). `source` says whose
// it is. The game's own layout of a level no mod uses is read on the first call (file reads, 0.1 - 2 s): call this
// from a worker thread, never from the game thread.
inline std::shared_ptr<const stlay::Layout> layout_for_stage(int id, bool online = false, std::string *source = nullptr)
{
	std::string level;
	std::wstring key;
	{
		std::lock_guard lk(g_mx);
		for (const Mod &m : g_mods)
			if (m.choice == kCustomSlot && m.custom_id == id && id >= 0)
				key = m.key, level = m.level;
		if (key.empty())
		{
			for (const VRec &r : vanilla_records())
				if (r.id == id)
					level = r.level;
			for (const Mod &m : g_mods)
				if (m.choice == kReplace && !level.empty() && m.level == level && (!online || m.layout == stlay::kSame))
					key = m.key;
		}
	}
	if (level.empty())
		return nullptr;
	std::lock_guard lk(g_layout_mx);
	if (!key.empty())
	{
		if (source)
			*source = "stage mod " + narrow(key);
		auto it = g_lay.of_mod.find(key);
		return it == g_lay.of_mod.end() ? nullptr : it->second;
	}
	if (source)
		*source = "the game's own " + level;
	std::string err;
	auto l = vanilla_layout(level, err);
	layout_cache_save();
	return l;
}

// the same as an outline (walls.txt's shape: per floor, per break state; stlay::to_walls_text writes it out)
inline std::shared_ptr<const stlay::Outline> outline_for_stage(int id, bool online = false, std::string *source = nullptr)
{
	const std::shared_ptr<const stlay::Layout> l = layout_for_stage(id, online, source);
	if (!l)
		return nullptr;
	{
		std::lock_guard lk(g_layout_mx);
		if (auto it = g_lay.outlines.find(l); it != g_lay.outlines.end())
			return it->second;
	}
	auto o = std::make_shared<const stlay::Outline>(stlay::build_outline(*l)); // 0.1 - 1 s
	std::lock_guard lk(g_layout_mx);
	if (g_lay.outlines.size() > 64)
		g_lay.outlines.clear();
	return g_lay.outlines[l] = o;
}
