// v2.0 W5 step 5.10 Part C (2026-12-05): NAME PICTURES for the names a Text add-on gives the game's characters and
// stages. Included by addons.hpp inside namespace addons (not in the unit test: CSF_SCAN_ONLY).
//
// The author's test of Part A showed where the game writes a name as TEXT: a character's only in Simple Select's
// list, a stage's nowhere. Everywhere else a name is a PICTURE (UI_common/Texture2D/ReplaceImages):
//   CS_CH_NAME_<code>      920x112  Character Select           (nametitle.hpp)
//   HUD_CH_NAME_L/R_<code> 380x52   the lifebars, P1 / P2 side (nametitle.hpp)
//   SS_ST_NAME_<art code>  872x104  Stage Select's title       (stagetitle.hpp, as the stage mods' titles)
// So for every renamed game name the pictures are drawn in the game's own metal letters and put - pixels only - into a
// copy of the game's OWN package of that picture (stages_art.hpp put_picture: same name, size, format and layout, so
// the engine cannot tell the copy from its own; a package of another shape under a loaded package's name crashed
// the loader once - stages_cs.hpp refuse()). The copies go into ONE pak, t7ghost\addons_names\names_<n>.pak, mounted
// at 1300 + n: above ~Mods, the add-ons' paks (200..999) and the stage paks (1000+), below the stage mods' title paks
// (1500+, which take the add-on's names themselves - stages_art.hpp).
//
// There is no unmount, so the pak is a "live" entry of the Custom Stage Framework's pak filter (as the add-ons' game
// file paks): a set of names that is no longer wanted stops ANSWERING, and the game's own pictures are back. Every
// set of names gets its own pak (made once per session, switched on again when the same set returns); only the
// current one answers. The engine keeps a picture it has loaded while a screen uses it: a name already on screen
// changes when that screen is opened again, at the latest after a restart (the rule accepted with the 5.10 proposal).
// Online: the pictures stay (author 2026-12-05: renamed names show online too) - they are pictures, nothing a match
// compares.
//
// Work happens on a thread of its own (never the render thread, never under g_mx): refresh_text() leaves the wanted
// set in g_pic_jobs and calls kick_name_pictures().

// (g_pic_jobs, g_pic_sig, g_pic_status, g_pic_problem: addons.hpp, next to the other text globals)
std::atomic<bool> g_pic_busy{ false }, g_pic_dirty{ false };

#ifndef CSF_SCAN_ONLY
constexpr int kNamePakOrder = 1300, kNamePakMax = 150;

void make_name_pictures()
{
	std::vector<addc::NamePic> jobs;
	std::string sig;
	{
		std::lock_guard lk(g_text_mx);
		jobs = g_pic_jobs, sig = g_pic_sig;
	}
	struct Made { int live = -1; std::string status, problem; };
	static std::string live_sig;             // the set that answers now ("" = the game's own pictures)
	static int live = -1;                    // its csf::g_live index
	static std::map<std::string, Made> made; // this session's paks, by signature
	static int gen = 0;
	if (sig == live_sig)
		return;
	Made m;
	if (jobs.empty())
		;
	else if (const auto it = made.find(sig); it != made.end())
		m = it->second;
	else
	{
		{
			std::lock_guard lk(g_text_mx);
			g_pic_status = "Name pictures: being made ...", g_pic_problem.clear();
		}
		// the pak system exists once the game shows frames (as mount_paks)
		for (int t = 0; t < 600 && !(gbt::g_frames && csf::g_platform.load()); ++t)
			Sleep(100);
		const ULONGLONG t0 = GetTickCount64();
		std::vector<std::pair<std::string, std::vector<uint8_t>>> files;
		int nch = 0, nst = 0;
		std::vector<std::string> failed;
		{
			std::lock_guard aw(csf::g_artwork_mx);
			const std::map<std::string, csf::PakFile> &ix = csf::vanilla_ui();
			sttitle::Library &letters = csf::art_letters();
			auto add = [&](const char *group, const std::string &code, const std::vector<uint8_t> &px, UINT W, UINT H, std::string &why) {
				std::string rel = std::string("ui_common/texture2d/replaceimages/") + group + "/" + group + "_" + code + ".uasset";
				for (char &c : rel)
					c = char(tolower(c));
				const auto it = ix.find(rel);
				std::vector<uint8_t> f;
				if (it == ix.end())
					return why = "the game has no such picture", false;
				if (!csf::read_pak_file(it->second, f))
					return why = "the game's picture could not be read", false;
				if (!csf::put_picture(f, px, W, H, why))
					return false;
				std::string name = it->second.name; // the path as the game's own pak has it
				if (name.rfind("../../../", 0) == 0)
					name.erase(0, 9);
				files.push_back({ std::move(name), std::move(f) });
				return true;
			};
			for (const addc::NamePic &j : jobs)
			{
				const std::u32string u = csf::title_text(j.text);
				std::string why, drawn;
				int n = 0;
				// a maker's own picture (5.10 C: select_ / lifebar_ / title_<name>.png) comes before the drawn one;
				// one that cannot be read leaves the drawn one (or, with no new name, the game's own)
				auto own = [&](const std::string &path, UINT W, UINT H, std::vector<uint8_t> &px) {
					if (path.empty())
						return false;
					if (csf::load_image(widen(path), W, H, px, false))
						return true;
					const std::string file = path.substr(path.find_last_of("\\/") + 1);
					failed.push_back(file + " (could not be read as a picture)");
					logf("addons: name pictures - %s could not be read as a picture", file.c_str());
					return false;
				};
				if (j.kind == 0)
				{
					std::vector<uint8_t> sel, bl, br, px;
					const bool drawn_ok = !j.text.empty() && nmpic::compose(letters, u, sel, bl, br, &drawn);
					bool has_sel = drawn_ok, has_bar = drawn_ok;
					if (own(j.img, nmpic::kSelW, nmpic::kSelH, px))
						sel = px, has_sel = true;
					if (own(j.img_bar, nmpic::kBarW, nmpic::kBarH, px))
						nmpic::bar_side(px, false, bl), nmpic::bar_side(px, true, br), has_bar = true;
					if (!has_sel && !has_bar)
						why = j.text.empty() ? "no picture" : "nothing to draw";
					if (has_sel)
						n += add("CS_CH_NAME", j.code, sel, nmpic::kSelW, nmpic::kSelH, why);
					if (has_bar)
					{
						n += add("HUD_CH_NAME_L", j.code, bl, nmpic::kBarW, nmpic::kBarH, why);
						n += add("HUD_CH_NAME_R", j.code, br, nmpic::kBarW, nmpic::kBarH, why);
					}
					nch += n > 0;
				}
				else
				{
					std::vector<uint8_t> px;
					if (!own(j.img, sttitle::kW, sttitle::kH, px) && !(!j.text.empty() && sttitle::compose(letters, u, px, &drawn)))
						why = j.text.empty() ? "no picture" : "nothing to draw";
					else
						n += add("SS_ST_NAME", j.code, px, sttitle::kW, sttitle::kH, why);
					nst += n > 0;
				}
				const char *what = j.kind == 0 ? "character" : "stage title";
				const bool own_any = !j.img.empty() || !j.img_bar.empty();
				if (n == 0 && why != "the game has no such picture" && why != "no picture") // (no picture of the game's / only an unreadable own one: said already)
					failed.push_back("\"" + j.text + "\" (" + why + ")");
				logf("addons: name pictures - %s %s = \"%s\"%s: %d picture(s)%s%s%s%s", what, j.code.c_str(), j.text.c_str(), own_any ? " + own picture(s)" : "", n,
					why.empty() ? "" : " - ", why.c_str(), drawn.empty() ? "" : "; drawn character(s) ", drawn.c_str());
			}
		}
		if (!failed.empty())
		{
			m.problem = "No name picture could be made for ";
			for (size_t i = 0; i < failed.size() && i < 4; ++i)
				m.problem += (i ? ", " : "") + failed[i];
			if (failed.size() > 4)
				m.problem += " and " + std::to_string(failed.size() - 4) + " more";
			m.problem += " - the drawn name or the game's own picture is used there.";
		}
		if (!files.empty())
		{
			const std::wstring dir = g_dir + L"addons_names\\";
			CreateDirectoryW(csf::lp(dir).c_str(), nullptr);
			static bool cleaned = false;
			if (!cleaned) // last session's paks
			{
				cleaned = true;
				WIN32_FIND_DATAW fd;
				const HANDLE h = FindFirstFileW(csf::lp(dir + L"names_*.pak").c_str(), &fd);
				if (h != INVALID_HANDLE_VALUE)
				{
					do
						DeleteFileW(csf::lp(dir + fd.cFileName).c_str());
					while (FindNextFileW(h, &fd));
					FindClose(h);
				}
			}
			const char *err = nullptr;
			if (gen >= kNamePakMax)
				err = "too many changes of names this session - restart the game";
			else
			{
				const std::wstring path = dir + L"names_" + std::to_wstring(++gen) + L".pak";
				if (!csf::write_pak(path, files))
					err = "the pictures could not be written";
				else
				{
					std::lock_guard mk(csf::g_mount_mx);
					const uintptr_t self = csf::g_platform.load();
					const int before = csf::g_nlive.load();
					if (self && csf::mount_live(self, path, uint32_t(kNamePakOrder + gen), L"addon:names:" + std::to_wstring(gen), "Text add-ons' name pictures " + std::to_string(gen)) &&
						csf::g_nlive.load() > before)
						m.live = before;
					else
						err = "the pictures could not be loaded into the game";
				}
			}
			if (err)
			{
				logf("addons: name pictures - %s", err);
				m.problem = std::string("Name pictures: ") + err + " - the game's own pictures stay.";
			}
			else
			{
				auto count = [](int n, const char *one, const char *many) { return std::to_string(n) + " " + (n == 1 ? one : many); };
				m.status = "Name pictures made for ";
				if (nch)
					m.status += count(nch, "character", "characters");
				if (nst)
					m.status += (nch ? " and " : "") + count(nst, "stage", "stages");
				m.status += ". A name the game is showing right now changes when its screen is opened again, at the latest after a restart.";
				logf("addons: name pictures - names_%d.pak: %zu picture(s) for %d character(s) and %d stage(s), mounted at order %d (%llu ms)", gen, files.size(), nch, nst,
					kNamePakOrder + gen, GetTickCount64() - t0);
				made[sig] = m;
			}
		}
	}
	// the wanted set answers, the one before it stops (the new one first: no moment with neither on a renamed name)
	if (m.live >= 0)
		set_live(m.live, true, "name pictures (set " + std::to_string(m.live) + ")");
	if (live >= 0 && live != m.live)
		set_live(live, false, "name pictures (set " + std::to_string(live) + ")");
	live = m.live, live_sig = sig;
	std::lock_guard lk(g_text_mx);
	g_pic_status = m.status, g_pic_problem = m.problem;
}

void kick_name_pictures()
{
	g_pic_dirty = true;
	bool idle = false;
	if (!g_pic_busy.compare_exchange_strong(idle, true))
		return; // the running thread sees the flag
	std::thread([] {
		for (;;)
		{
			while (g_pic_dirty.exchange(false))
				make_name_pictures();
			g_pic_busy = false;
			bool idle = false;
			if (!g_pic_dirty.load() || !g_pic_busy.compare_exchange_strong(idle, true))
				break;
		}
	}).detach();
}
#else
void kick_name_pictures() {}
#endif
