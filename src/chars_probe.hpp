// v2.0 W0 S5 (2026-11-30): extra-character feasibility probes - DEV BUILD ONLY (main.cpp includes this under
// #ifndef T7_PUBLIC). Approved by the author 2026-11-30 (probes A, B, C). Every probe is a hotkey; nothing runs unless
// pressed, nothing runs online (game mode 1 or a Steam lobby id = refused).
//  Ctrl+Shift+1  A: Character Select grid dump (read only): the select manager [exe+0x34CE810], its two grids
//                   (+0x40 the cell -> char id table read by 0x320060, +0x58 the one the availability check 0x31FF80
//                   scans), rows x 19 (W = exe+0x34D65B8), 0xFF = empty.
//  Ctrl+Shift+2  B: Practice only: loads t7ghost\probe\Alex.tkmvst onto P2 (the dummy) - our own reading of the
//                   TKMovesets2 file format (TKM2 header, LZ4 block, 8 blocks, relocation of every table), then P2's
//                   five moveset pointers (+0x1520..) point at it and its idle move is forced. P2 keeps its model.
//                   The next loading screen gives P2 its own moveset back. The buffer is never freed (probe).
//  Ctrl+Shift+3  C: Character Select: puts hidden char id 41 (YHE) into the first empty cell of both grids; press
//                   again to put the cell back (also when an online lobby appears; a rebuilt grid = forgotten).
// No TKMovesets2 code is copied (GPL-3): the layout facts (struct sizes, field offsets) are re-implemented here.
#pragma once

namespace cprobe {

constexpr uintptr_t kSelMgr = 0x34CE810, kGridW = 0x34D65B8, kLobbyId = 0x34CEEF8;
constexpr int kCols = 19, kProbeChar = 41;

bool online_now()
{
	const uintptr_t b = t7::exe_base();
	int mode = 0;
	uint64_t lobby = 0;
	t7::rd(b + t7::kGameMode, mode), t7::rd(b + kLobbyId, lobby);
	return mode == t7::kModeOnline || lobby != 0;
}

bool ctrl_shift(int vk)
{
	static bool was[256] = {};
	const bool down = game_focused() && (GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_SHIFT) & 0x8000) &&
		(GetAsyncKeyState(vk) & 0x8000);
	const bool fired = down && !was[vk];
	was[vk] = down;
	return fired;
}

const char *code(int ch)
{
	if (ch < 0 || ch >= 57)
		return ch == 0xFF ? "--" : (ch == 0xFE ? "RND" : "?");
	uint64_t p = 0;
	static char buf[57][8];
	if (!t7::rd(t7::exe_base() + 0x3438470 + 8 * ch, p) || !p || !t7::safe_copy(buf[ch], p, 4))
		return "?";
	buf[ch][4] = 0;
	return buf[ch];
}

// ---------------------------------------------------------------- grid access (layout of 0x320060 / 0x329170)
struct Grid
{
	uintptr_t mgr = 0;
	int rows = 0, w = 0;
	bool ok() const { return mgr && rows > 0 && rows <= 8; }
	uintptr_t row(int which, int r) const // which = 0x40 or 0x58: the row's int32[19]
	{
		uint64_t arr = 0, p = 0;
		if (!t7::rd(mgr + which, arr) || !arr || !t7::rd(arr + 0x18 * r, p))
			return 0;
		return p;
	}
};

Grid grid()
{
	Grid g;
	const uintptr_t b = t7::exe_base();
	uint64_t mgr = 0, arr = 0, e = 0, a = 0, q = 0;
	uint16_t rows = 0;
	t7::rd(b + kGridW, g.w);
	if (!t7::rd(b + kSelMgr, mgr) || !mgr || !t7::rd(mgr + 0x28, arr) || !arr || !t7::rd(arr, e) || !e || !t7::rd(e, a) || !a ||
		!t7::rd(a + 0x48, q) || !q || !t7::rd(q + 8, rows))
		return g;
	g.mgr = mgr, g.rows = rows;
	return g;
}

void dump_grid()
{
	const Grid g = grid();
	logf("cprobe A: select mgr %p, rows %d, W %d", reinterpret_cast<void *>(g.mgr), g.rows, g.w);
	if (!g.ok())
		return;
	for (int which : { 0x40, 0x58 })
	{
		uint64_t arr = 0, rs[3] = {};
		t7::rd(g.mgr + which, arr);
		t7::safe_copy(rs, arr, sizeof rs);
		logf("cprobe A: grid +0x%X at %p, row 0 struct %llx %llx %llx", which, reinterpret_cast<void *>(arr), rs[0], rs[1], rs[2]);
		for (int r = 0; r < g.rows; ++r)
		{
			int ids[kCols] = {};
			const uintptr_t p = g.row(which, r);
			if (!p || !t7::safe_copy(ids, p, sizeof ids))
			{
				logf("cprobe A:   row %d unreadable", r);
				continue;
			}
			char line[kCols * 10 + 1] = {};
			int n = 0;
			for (int c = 0; c < kCols; ++c)
				n += snprintf(line + n, sizeof line - n, " %2d:%-3s", ids[c] == 0xFF ? -1 : ids[c], code(ids[c]));
			logf("cprobe A:   row %d:%s", r, line);
		}
	}
}

// ---------------------------------------------------------------- probe C: a hidden id in an empty cell
struct Planted
{
	uintptr_t mgr = 0, p40 = 0, p58 = 0;
	int row = -1, col = -1, old40 = 0, old58 = 0;
} g_plant;

void unplant(const char *why)
{
	if (g_plant.row < 0)
		return;
	const Grid g = grid();
	int v40 = -1, v58 = -1;
	if (g.mgr == g_plant.mgr && g.row(0x40, g_plant.row) == g_plant.p40 && g.row(0x58, g_plant.row) == g_plant.p58 &&
		t7::rd(g_plant.p40 + 4 * g_plant.col, v40) && t7::rd(g_plant.p58 + 4 * g_plant.col, v58) && v40 == kProbeChar && v58 == kProbeChar)
	{
		*reinterpret_cast<volatile int *>(g_plant.p40 + 4 * g_plant.col) = g_plant.old40;
		*reinterpret_cast<volatile int *>(g_plant.p58 + 4 * g_plant.col) = g_plant.old58;
		logf("cprobe C: cell row %d col %d put back (%s)", g_plant.row, g_plant.col, why);
	}
	else
		logf("cprobe C: cell row %d col %d not put back - the grid changed (%s; now %d / %d)", g_plant.row, g_plant.col, why, v40, v58);
	g_plant = {};
}

void plant()
{
	if (g_plant.row >= 0)
		return unplant("Ctrl+Shift+3 again");
	if (online_now())
		return logf("cprobe C: refused - online");
	const Grid g = grid();
	if (!g.ok())
		return logf("cprobe C: no Character Select grid (rows %d)", g.rows);
	for (int r = 0; r < g.rows; ++r)
	{
		const uintptr_t p40 = g.row(0x40, r), p58 = g.row(0x58, r);
		int a[kCols] = {}, b[kCols] = {};
		if (!p40 || !p58 || !t7::safe_copy(a, p40, sizeof a) || !t7::safe_copy(b, p58, sizeof b))
			continue;
		for (int c = 0; c < kCols; ++c)
			if (a[c] == kProbeChar || b[c] == kProbeChar)
				return logf("cprobe C: char %d is already in the grid (row %d col %d)", kProbeChar, r, c);
		// a row the screen shows (one with characters in it): the first empty cell after its last character, else the
		// last empty cell before its first one (2026-11-30 dump: row 0 is all empty, row 1 = cols 2..16)
		int first = -1, last = -1;
		for (int c = 0; c < kCols; ++c)
			if (a[c] != 0xFF)
				last = c, first = first < 0 ? c : first;
		if (first < 0)
			continue;
		int c = last + 1 < kCols && a[last + 1] == 0xFF && b[last + 1] == 0xFF ? last + 1 : -1;
		if (c < 0 && first > 0 && a[first - 1] == 0xFF && b[first - 1] == 0xFF)
			c = first - 1;
		if (c < 0 || r * g.w + c == 0x2F || r * g.w + c == 0x42)
			continue;
		int mode = 0;
		t7::rd(t7::exe_base() + t7::kGameMode, mode);
		g_plant = { g.mgr, p40, p58, r, c, a[c], b[c] };
		*reinterpret_cast<volatile int *>(p40 + 4 * c) = kProbeChar;
		*reinterpret_cast<volatile int *>(p58 + 4 * c) = kProbeChar;
		return logf("cprobe C: char %d (%s) planted at row %d col %d (cell %d) in both grids (game mode %d)", kProbeChar, code(kProbeChar),
			r, c, r * g.w + c, mode);
	}
	logf("cprobe C: no empty cell found");
}

void plant_tick()
{
	if (g_plant.row < 0)
		return;
	// put back on the second click, or when an online lobby appears; the game mode is NOT a signal here (it is not 0 on the
	// VS Character Select - the first build put the cell back in the same frame). A rebuilt grid = forgotten.
	uint64_t lobby = 0;
	if (t7::rd(t7::exe_base() + kLobbyId, lobby) && lobby)
		return unplant("online lobby");
	static ULONGLONG next = 0;
	if (GetTickCount64() < next)
		return;
	next = GetTickCount64() + 250;
	const Grid g = grid();
	if (g.mgr != g_plant.mgr || g.row(0x40, g_plant.row) != g_plant.p40)
		logf("cprobe C: the select grid changed or is gone - planted cell forgotten (not written)"), g_plant = {};
}

// ---------------------------------------------------------------- probe B: a .tkmvst onto P2
// The reader moved to tkm_load.hpp (v2.0 W6 Build 1, shared with the secret boss fight); a fresh copy per load here.
using namespace tkm;
bool load_onto_p2(const std::wstring &path)
{
	int mode = 0;
	t7::rd(t7::exe_base() + t7::kGameMode, mode);
	// 2026-12-06: also other offline fights (VS Battle), for the boss lab's round-end test
	if (mode == t7::kModeOnline || mode == t7::kModeReplay || online_now())
		return logf("cprobe B: refused - offline fights only (game mode %d)", mode), false;
	tkm::Set *s = new tkm::Set;
	if (!tkm::parse(path, *s, "cprobe B") || !tkm::attach(*s, t7::exe_base() + t7::kLiveP2, "cprobe B"))
		return delete s, false;
	return true;
}

// ---------------------------------------------------------------- S6 (2026-11-30, approved): the stage list objects
// Read only. Finds the parsed BNBin list objects by their vtable (exe+0x27BABA8 stage_list_console, +0x27BB650
// stage_list_table_cs_s4_dlc2 = the Stage Select order, +0x27BAB40 cpu_stage_tbl; constructed in 0x33A900) in the game's RESIDENT memory
// (gbt::for_regions), logs each object's first 0x80 bytes + a peek behind every pointer in it, then the exe's own
// data that points at the objects (the globals / managers that own them). Runs on its own thread.
std::atomic<bool> g_s6_busy{ false };

void s6_peek(const char *tag, uintptr_t p)
{
	uint8_t b[0x40];
	if (!t7::safe_copy(b, p, sizeof b))
		return;
	char hex[0x40 * 3 + 1] = {}, txt[0x41] = {};
	for (int i = 0; i < 0x40; ++i)
		snprintf(hex + 3 * i, 4, "%02x ", b[i]), txt[i] = (b[i] >= 32 && b[i] < 127) ? char(b[i]) : '.';
	logf("cprobe S6:     %s -> %p: %s| %s", tag, reinterpret_cast<void *>(p), hex, txt);
}

void s6_dump()
{
	const uintptr_t base = t7::exe_base();
	struct Vt { uintptr_t rva; const char *name; } vts[] = { { 0x27BABA8, "stage_list_console" }, { 0x27BB650, "stage order (cs_s4_dlc2)" },
		{ 0x27BAB40, "cpu_stage_tbl" } };
	std::vector<std::pair<uintptr_t, int>> objs; // address, which
	const ULONGLONG t0 = GetTickCount64();
	const size_t mb = gbt::for_regions([&](uintptr_t start, const std::vector<uint8_t> &buf) {
		for (size_t i = 0; i + 8 <= buf.size(); i += 8)
		{
			uint64_t v;
			memcpy(&v, &buf[i], 8);
			for (int k = 0; k < 3; ++k)
				if (v == base + vts[k].rva && objs.size() < 32)
					objs.push_back({ start + i, k });
		}
	}) >> 20;
	int stage = -1;
	t7::rd(base + t7::kStageId, stage);
	logf("cprobe S6: scanned %zu MB resident in %llu ms - %zu list objects (current stage id %d)", mb, GetTickCount64() - t0, objs.size(), stage);
	for (auto [o, k] : objs)
	{
		uint64_t q[16] = {};
		t7::safe_copy(q, o, sizeof q);
		logf("cprobe S6: %s object at %p:", vts[k].name, reinterpret_cast<void *>(o));
		for (int i = 0; i < 16; i += 4)
			logf("cprobe S6:   +%02X %016llx %016llx %016llx %016llx", i * 8, q[i], q[i + 1], q[i + 2], q[i + 3]);
		for (int i = 1; i < 16; ++i)
			if (q[i] > 0x10000 && q[i] < 0x7FFFFFFFFFFF && (q[i] < base || q[i] >= base + 0x4000000))
			{
				char tag[16];
				snprintf(tag, sizeof tag, "+%02X", i * 8);
				s6_peek(tag, uintptr_t(q[i]));
			}
	}
	// the exe's data pointing at the objects (owners)
	auto *dos = reinterpret_cast<IMAGE_DOS_HEADER *>(base);
	auto *nt = reinterpret_cast<IMAGE_NT_HEADERS64 *>(base + dos->e_lfanew);
	const uintptr_t end = base + nt->OptionalHeader.SizeOfImage;
	int owners = 0;
	auto *sec = IMAGE_FIRST_SECTION(nt);
	for (int s = 0; s < nt->FileHeader.NumberOfSections; ++s, ++sec)
	{
		if (!(sec->Characteristics & IMAGE_SCN_MEM_WRITE))
			continue;
		const uintptr_t a = base + sec->VirtualAddress, n = sec->Misc.VirtualSize;
		for (uintptr_t p = a; p + 8 <= a + n && p + 8 <= end; p += 8)
		{
			uint64_t v = 0;
			if (!t7::rd(p, v))
				continue;
			for (auto [o, k] : objs)
				if (v >= o && v < o + 0x100 && owners < 40)
					++owners, logf("cprobe S6: exe+0x%llX holds %p (%s +0x%llX)", uint64_t(p - base), reinterpret_cast<void *>(v), vts[k].name, uint64_t(v - o));
		}
	}
	logf("cprobe S6: done (%d owner pointers in the exe's data)", owners);
}

// ---------------------------------------------------------------- W4 4.0 (2026-12-03, approved): pak lookup trace
// Read only. 0x1D7E9A0 = FPakPlatformFile::FindFileInPakFiles(this, const wchar_t *name, FPakFile **out): copies the
// mounted pak list (this +0x10 data, +0x18 count, 16-byte entries, FPakFile* at +8), asks each pak (0x1D7E600) in
// order, returns the entry of the first pak that has the file (+ *out = that pak). Hooked once, on the first press;
// while the trace is on, every stage-related name (Maps/stg, SS_ST_, StageSelect_, Binary/list/stage, .usm) is logged
// once per lookup burst (3 s of quiet = a new one) with the pak that answered (or "not in a pak") and the thread. A new press restarts the trace.
constexpr uintptr_t kFindInPaks = 0x1D7E9A0;
using FindFn = void *(__fastcall *)(uintptr_t, const wchar_t *, uintptr_t *);
FindFn g_find_orig = nullptr;
std::atomic<bool> g_trace{ false };
std::mutex g_trace_mx;
std::set<std::wstring> g_traced;
std::map<uintptr_t, std::string> g_pak_names;
uintptr_t g_pak_platform = 0; // the FPakPlatformFile seen by the hook

std::string pak_name(uintptr_t pak) // the pak's file name: an FString {wchar_t*, num, max} ending in ".pak" in its first 0x200 bytes
{
	if (!pak)
		return "-";
	if (auto it = g_pak_names.find(pak); it != g_pak_names.end())
		return it->second;
	std::string name = "?";
	for (int o = 0; o < 0x200 && name == "?"; o += 8)
	{
		uint64_t p = 0;
		int32_t n = 0;
		if (!t7::rd(pak + o, p) || !t7::rd(pak + o + 8, n) || p < 0x10000 || n < 6 || n > 520)
			continue;
		wchar_t w[520] = {};
		if (!t7::safe_copy(w, uintptr_t(p), size_t(n) * 2) || w[n - 1] != 0)
			continue;
		const std::wstring s(w);
		if (s.size() > 4 && _wcsicmp(s.c_str() + s.size() - 4, L".pak") == 0)
		{
			const size_t slash = s.find_last_of(L"/\\");
			const std::wstring f = slash == std::wstring::npos ? s : s.substr(slash + 1);
			name.assign(f.begin(), f.end());
		}
	}
	return g_pak_names[pak] = name;
}

// 2026-12-04 (W4 4.2): a TAP on Custom Stage Framework's FindFileInPakFiles hook (csf::g_find_tap) - two MinHooks on
// one function would clash
void trace_tap(uintptr_t self, const wchar_t *name, void *r, uintptr_t pak)
{
	if (!g_trace || !name)
		return;
	const wchar_t *keys[] = { L"Maps/stg", L"SS_ST_", L"StageSelect_", L"Binary/list/stage", L".usm" };
	bool hit = false;
	for (const wchar_t *k : keys)
		hit = hit || wcsstr(name, k) != nullptr;
	if (!hit)
		return;
	std::lock_guard lk(g_trace_mx);
	g_pak_platform = self;
	// once per name per LOAD: a lookup after 3 s of quiet starts a new load (the 4.0 cache question: does a second
	// load of the same stage look its level files up again?)
	static ULONGLONG last = 0;
	static int load = 0;
	const ULONGLONG now = GetTickCount64();
	if (now - last > 3000)
		g_traced.clear(), logf("cprobe W4: --- lookup burst %d ---", ++load);
	last = now;
	if (!g_traced.insert(name).second || g_traced.size() > 600)
		return;
	char nm[300];
	WideCharToMultiByte(CP_UTF8, 0, name, -1, nm, sizeof nm, nullptr, nullptr);
	logf("cprobe W4: %s -> %s (thread %lu)", nm, r ? pak_name(pak).c_str() : "not in a pak", GetCurrentThreadId());
}

void w4_trace_toggle()
{
	csf::g_find_tap = &trace_tap; // the framework's hook calls it (Custom Stage Framework off -> no trace)
	if (g_trace)
		return g_trace = false, logf("cprobe W4: pak trace OFF (%zu names logged)", g_traced.size());
	{
		std::lock_guard lk(g_trace_mx);
		g_traced.clear();
	}
	g_trace = true;
	logf("cprobe W4: pak trace ON - stage-related lookups are logged once each");
}

void w4_dump_paks()
{
	uintptr_t self;
	{
		std::lock_guard lk(g_trace_mx);
		self = g_pak_platform;
	}
	if (!self)
		return logf("cprobe W4: no pak lookup seen yet - turn the trace on and move through a menu first");
	uint64_t data = 0;
	int32_t n = 0;
	t7::rd(self + 0x10, data), t7::rd(self + 0x18, n);
	logf("cprobe W4: FPakPlatformFile %p - %d mounted paks (lookup order):", reinterpret_cast<void *>(self), n);
	for (int i = 0; i < n && i < 200; ++i)
	{
		uint64_t e[2] = {};
		t7::safe_copy(e, uintptr_t(data + 16 * i), sizeof e);
		std::lock_guard lk(g_trace_mx);
		logf("cprobe W4:   %2d order %llu  %p  %s", i, e[0], reinterpret_cast<void *>(e[1]), pak_name(uintptr_t(e[1])).c_str());
	}
}

// ---------------------------------------------------------------- W4 4.4 (2026-12-04, approved): Stage Select clips
// Dev, on the game thread (gbm::g_frame_cb, chained on first use). 1 = dump: positions of the grid container, sample
// panels, cursors and info panels of every loaded SW_UI_StageSelect* movie. 2 = test: duplicateMovieClip row 3's
// panels (Panel22..32) as Panel33..43 one row lower (row spacing = Panel11.y - Panel00.y) - visual only, no game
// data changed; the copies go when the movie unloads.
std::atomic<int> g_ss_req{ 0 };
void (*g_ss_prev_cb)() = nullptr;

void ss_frame()
{
	if (g_ss_prev_cb)
		g_ss_prev_cb();
	const int req = g_ss_req.exchange(0);
	if (!req)
		return;
	std::vector<std::pair<uintptr_t, std::wstring>> movies;
	tourney::for_each_loaded_movie([&](uintptr_t w, const std::wstring &n) {
		if (n.find(L"SW_UI_StageSelect") != std::wstring::npos)
			movies.push_back({ w, n });
	});
	if (movies.empty())
		return logf("cprobe W4.4: no Stage Select movie loaded - open Stage Select first");
	auto get = [](uintptr_t w, const std::string &path, double &x, double &y, bool log) {
		hud::DisplayInfo di;
		if (!hud::clip_info(w, path.c_str(), di, 0))
		{
			if (log)
				logf("cprobe W4.4:   %s: -", path.c_str());
			return false;
		}
		x = hud::di_d(di, 0x00), y = hud::di_d(di, 0x08);
		if (log)
			logf("cprobe W4.4:   %s: x %.1f y %.1f scale %.1f / %.1f", path.c_str(), x, y, hud::di_d(di, 0x18), hud::di_d(di, 0x20));
		return true;
	};
	const std::string ta = "_root.StageSelect_mc.ThumbArea_mc";
	for (const auto &[w, n] : movies)
	{
		logf("cprobe W4.4: movie %s (wrapper %p)", csf::narrow(n).c_str(), reinterpret_cast<void *>(w));
		double x, y;
		if (req == 1)
		{
			for (const char *p : { "_root.StageSelect_mc", "_root.StageSelect_mc.ThumbArea_mc", "_root.StageSelect_mc.StagePanel_mc",
					 "_root.StageSelect_mc.InfoPanel_mc", "_root.StageSelect_mc.ThumbArea_mc.Cursor_Red_mc",
					 "_root.StageSelect_mc.ThumbArea_mc.Cursor_Blue_mc" })
				get(w, p, x, y, true);
			for (int i : { 0, 1, 2, 10, 11, 21, 22, 30, 31, 32, 33 })
			{
				char p[96];
				snprintf(p, sizeof p, "%s.Panel%02d", ta.c_str(), i);
				get(w, p, x, y, true);
			}
		}
		else if (req == 2)
		{
			// the movie is ActionScript 3 (DoABC + SymbolClass tags; no duplicateMovieClip): a panel is a new instance
			// of its class SW_UI_StageSelect_fla.ThumbPanel_mc_33 - GFx Movie::CreateObject = slot 0x170 of
			// [[movie]+0x18]'s vtable (0x20C1810, the one Create* that names "Object"), named through the value's
			// object interface SetMember (slot 0x28; slots 0x10 release / 0xD8 / 0xE0 display info are known),
			// added with ThumbArea_mc.addChild (path Invoke 0x450EB0), placed with clip_info
			double x0, y0, x11, y11;
			if (!get(w, ta + ".Panel00", x0, y0, false) || !get(w, ta + ".Panel11", x11, y11, false))
			{
				logf("cprobe W4.4:   no panels found");
				continue;
			}
			const double dy = y11 - y0;
			uintptr_t mw = 0;
			t7::rd(w + 0x50, mw);
			const uintptr_t movie = mw ? gb::fn<uintptr_t(__fastcall *)(uintptr_t)>(hud::kGetMovie)(mw) : 0;
			uint64_t impl = 0, vt = 0, create = 0;
			if (!movie || !t7::rd(movie + 0x18, impl) || !impl || !t7::rd(uintptr_t(impl), vt) || !t7::rd(uintptr_t(vt + 0x170), create) ||
				create - t7::exe_base() != 0x20C1810)
			{
				logf("cprobe W4.4:   CreateObject not where expected (slot 0x170 -> rva %llx) - not called", create ? uint64_t(create - t7::exe_base()) : 0ull);
				continue;
			}
			using CreateFn = void(__fastcall *)(uintptr_t, hud::GfxValue *, const char *, const hud::GfxValue *, unsigned);
			int made = 0;
			for (int k = 0; k < 11; ++k)
			{
				char src[96], nm[16], path[96];
				snprintf(src, sizeof src, "%s.Panel%02d", ta.c_str(), 22 + k);
				snprintf(nm, sizeof nm, "Panel%02d", 33 + k);
				snprintf(path, sizeof path, "%s.%s", ta.c_str(), nm);
				double sx, sy;
				if (!get(w, src, sx, sy, false))
					continue;
				hud::GfxValue v;
				reinterpret_cast<CreateFn>(create)(uintptr_t(impl), &v, "SW_UI_StageSelect_fla.ThumbPanel_mc_33", nullptr, 0);
				bool named = false, added = false, placed = false;
				if (v.iface && (v.type & 0x0F) >= 8)
				{
					const uintptr_t ivt = *reinterpret_cast<uintptr_t *>(v.iface);
					hud::GfxValue s;
					s.type = 6, s.data = uintptr_t(nm);
					named = reinterpret_cast<bool(__fastcall *)(uintptr_t, uintptr_t, const char *, const hud::GfxValue *, bool)>(
						*reinterpret_cast<uintptr_t *>(ivt + 0x28))(v.iface, v.data, "name", &s, true);
					gbm::GVal arg;
					static_assert(sizeof(arg) == sizeof(v));
					std::memcpy(&arg, &v, sizeof v);
					added = uint8_t(gb::fn<uintptr_t(__fastcall *)(uintptr_t, const char *, gbm::GVal *, int)>(gbm::kInvoke)(
						w, (ta + ".addChild").c_str(), &arg, 1)) != 0;
					hud::DisplayInfo di;
					if (hud::clip_info(w, path, di, 0))
					{
						hud::di_d(di, 0x00) = sx, hud::di_d(di, 0x08) = sy + dy;
						placed = hud::clip_info(w, path, di, 1 | 2);
					}
					if ((v.type >> 6) & 1) // release our reference (the display list keeps its own)
						reinterpret_cast<void(__fastcall *)(uintptr_t, hud::GfxValue *, uintptr_t)>(*reinterpret_cast<uintptr_t *>(ivt + 0x10))(
							v.iface, &v, v.data);
				}
				made += placed;
				if (k == 0 || !placed)
					logf("cprobe W4.4:   %s: created type 0x%X, named %d, addChild %d, placed %d at x %.1f y %.1f", nm, v.type, int(named),
						int(added), int(placed), sx, sy + dy);
			}
			logf("cprobe W4.4:   4th row test: %d / 11 panels made (row spacing %.1f)", made, dy);
		}
	}
}

void ss_request(int r)
{
	static bool chained = false;
	if (!chained)
		chained = true, g_ss_prev_cb = gbm::g_frame_cb, gbm::g_frame_cb = &ss_frame;
	g_ss_req = r;
	logf("cprobe W4.4: request %d - runs on the next game frame", r);
}

// ---------------------------------------------------------------- crash logger (dev, 2026-12-04, W4 4.4 crashes)
// First-chance faults raised OUTSIDE our DLL (our guarded reads fault inside it, often) are logged once each with the
// faulting module + offset, a few registers and the unwound callers, then passed on unchanged (the game crashes or
// handles them as before). The log is flushed per line, so the entry survives the crash.
PVOID g_crash_veh = nullptr;
// the unwound callers as module+offset (the plain chain shows raw addresses outside the exe)
std::string mod_chain(const CONTEXT *ctx, int depth_max = 12)
{
	CONTEXT c = *ctx;
	std::string out;
	for (int depth = 0; depth < depth_max; ++depth)
	{
		DWORD64 image = 0;
		auto fe = RtlLookupFunctionEntry(c.Rip, &image, nullptr);
		if (!fe)
			break;
		void *hd;
		DWORD64 fr;
		RtlVirtualUnwind(UNW_FLAG_NHANDLER, image, c.Rip, fe, &c, &hd, &fr, nullptr);
		if (!c.Rip)
			break;
		HMODULE m = nullptr;
		wchar_t mn[MAX_PATH] = L"?";
		if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(c.Rip), &m) && m)
			GetModuleFileNameW(m, mn, MAX_PATH);
		const wchar_t *b = wcsrchr(mn, L'\\');
		char buf[160];
		snprintf(buf, sizeof buf, " <- %ls+0x%llX", b ? b + 1 : mn, uint64_t(c.Rip - uintptr_t(m)));
		out += buf;
	}
	return out;
}
// 2026-12-04: the Stage Select crashes raise NO exception our handler sees -> the process ends itself (an engine fatal
// error ends with TerminateProcess) or fails fast. The exits are logged with their callers.
// 2026-12-04 crash 12: the Stage Select set-up (0x52D840 -> 0x532120 -> 0x530CE0 -> ... ) ends in the engine's fatal
// "LoadPackageAsync failed to begin to load a package because the supplied package name was neither a valid long
// package name nor a filename of a map" -> LoadPackageAsync 0x8B9A90(const FString &name, ...) is logged: a name not
// starting with '/' (with the 8 requests before it and its callers)
using LpaFn = int(__fastcall *)(const void *, void *, uint64_t, uint64_t);
LpaFn g_lpa_orig = nullptr;
std::mutex g_lpa_mx;
std::wstring g_lpa_ring[8];
int g_lpa_n = 0;
int __fastcall lpa_hook(const void *name, void *a2, uint64_t a3, uint64_t a4)
{
	std::wstring s;
	struct FStr { const wchar_t *p; int32_t num, max; } fs{};
	if (name && t7::safe_copy(&fs, uintptr_t(name), sizeof fs) && fs.p && fs.num > 0 && fs.num < 1024)
	{
		s.resize(size_t(fs.num));
		if (!t7::safe_copy(s.data(), uintptr_t(fs.p), size_t(fs.num) * 2))
			s = L"<unreadable>";
		while (!s.empty() && s.back() == 0)
			s.pop_back();
	}
	{
		std::lock_guard lk(g_lpa_mx);
		static int bad = 0;
		if ((s.empty() || s[0] != L'/') && bad < 10)
		{
			++bad;
			CONTEXT c{};
			RtlCaptureContext(&c);
			logf("LOADPKG: odd package name '%ls' (FString %p: data %p, num %d) (thread %lu)%s", s.c_str(), name, fs.p, fs.num,
				GetCurrentThreadId(), mod_chain(&c).c_str());
			for (int k = 0; k < 8 && k < g_lpa_n; ++k)
				logf("LOADPKG:   before (%d): '%ls'", k + 1, g_lpa_ring[(g_lpa_n - 1 - k) % 8].c_str());
		}
		g_lpa_ring[g_lpa_n++ % 8] = s;
	}
	return g_lpa_orig(name, a2, a3, a4);
}
// the exit logger: called by the add-ons' exit watch (addons_plugins.hpp, W5 5.7 - ONE pair of hooks for both)
void exit_logged(const char *call, UINT code)
{
	CONTEXT c{};
	RtlCaptureContext(&c);
	logf("EXIT: %s%s%u) (thread %lu)%s", call, call[strlen(call) - 1] == '(' ? "" : ", ", code, GetCurrentThreadId(), mod_chain(&c).c_str());
}
// who tells the game's window to close? (dev, 2026-12-15: buying an item / a custom slot in Practice ends the game with a
// WM_CLOSE nobody in the exe's normal code sends). Every close message posted from INSIDE the process is logged with its
// caller; a WM_CLOSE in the window's log line without one of these before it came from another program. Nothing is changed
// or held back.
std::string where_is(uintptr_t a)
{
	char b[200];
	HMODULE m = nullptr;
	if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(a), &m) && m)
	{
		wchar_t mn[MAX_PATH] = L"?";
		GetModuleFileNameW(m, mn, MAX_PATH);
		const wchar_t *n = wcsrchr(mn, L'\\');
		snprintf(b, sizeof b, "%ls+0x%llX", n ? n + 1 : mn, (unsigned long long)(a - uintptr_t(m)));
		return b;
	}
	MEMORY_BASIC_INFORMATION mi{};
	VirtualQuery(reinterpret_cast<void *>(a), &mi, sizeof mi);
	snprintf(b, sizeof b, "%llX (no module; region %p size 0x%llX protect %lX)", (unsigned long long)a, mi.AllocationBase,
		(unsigned long long)mi.RegionSize, mi.Protect);
	return b;
}
void close_seen(const char *fn, HWND h, UINT m, WPARAM w, uintptr_t ret, uintptr_t sp)
{
	CONTEXT c{};
	RtlCaptureContext(&c);
	logf("CLOSE SENDER: %s(msg %X, w %llX) window %p, called from %s (thread %lu) | chain%s", fn, m, (unsigned long long)w, (void *)h,
		where_is(ret).c_str(), GetCurrentThreadId(), mod_chain(&c, 24).c_str());
	// hidden code may have no unwind data: what on the stack looks like a return address into the exe
	std::string raw;
	const uintptr_t base = t7::exe_base();
	for (int i = 0, n = 0; i < 400 && n < 24; ++i)
	{
		uint64_t v = 0;
		if (!t7::rd(sp + i * 8, v))
			break;
		uint8_t op[5] = {};
		if (v < base + 0x1000 || v > base + 0x8000000 || !t7::safe_copy(op, uintptr_t(v) - 5, 5))
			continue;
		if (op[0] != 0xE8 && op[3] != 0xFF && !(op[2] == 0xFF || op[2] == 0x41) && op[4] != 0xD0)
			continue;
		char b[32];
		snprintf(b, sizeof b, " %llX", (unsigned long long)(v - base)), raw += b, ++n;
	}
	logf("CLOSE SENDER:   exe addresses on the stack:%s", raw.c_str());
}
bool closes(UINT m, WPARAM w) { return m == WM_CLOSE || m == WM_QUIT || (m == WM_SYSCOMMAND && (w & 0xFFF0) == SC_CLOSE); }
using PostFn = BOOL(WINAPI *)(HWND, UINT, WPARAM, LPARAM);
using SendFn = LRESULT(WINAPI *)(HWND, UINT, WPARAM, LPARAM);
PostFn g_pmw = nullptr, g_pma = nullptr, g_snw = nullptr;
SendFn g_smw = nullptr, g_sma = nullptr;
BOOL WINAPI pmw(HWND h, UINT m, WPARAM w, LPARAM l) { if (closes(m, w)) close_seen("PostMessageW", h, m, w, uintptr_t(_ReturnAddress()), uintptr_t(_AddressOfReturnAddress())); return g_pmw(h, m, w, l); }
BOOL WINAPI pma(HWND h, UINT m, WPARAM w, LPARAM l) { if (closes(m, w)) close_seen("PostMessageA", h, m, w, uintptr_t(_ReturnAddress()), uintptr_t(_AddressOfReturnAddress())); return g_pma(h, m, w, l); }
BOOL WINAPI snw(HWND h, UINT m, WPARAM w, LPARAM l) { if (closes(m, w)) close_seen("SendNotifyMessageW", h, m, w, uintptr_t(_ReturnAddress()), uintptr_t(_AddressOfReturnAddress())); return g_snw(h, m, w, l); }
LRESULT WINAPI smw(HWND h, UINT m, WPARAM w, LPARAM l) { if (closes(m, w)) close_seen("SendMessageW", h, m, w, uintptr_t(_ReturnAddress()), uintptr_t(_AddressOfReturnAddress())); return g_smw(h, m, w, l); }
LRESULT WINAPI sma(HWND h, UINT m, WPARAM w, LPARAM l) { if (closes(m, w)) close_seen("SendMessageA", h, m, w, uintptr_t(_ReturnAddress()), uintptr_t(_AddressOfReturnAddress())); return g_sma(h, m, w, l); }
void close_watch()
{
	struct H { const char *fn; void *hook; void **orig; };
	const H hs[] = { { "PostMessageW", (void *)&pmw, (void **)&g_pmw }, { "PostMessageA", (void *)&pma, (void **)&g_pma },
		{ "SendNotifyMessageW", (void *)&snw, (void **)&g_snw }, { "SendMessageW", (void *)&smw, (void **)&g_smw },
		{ "SendMessageA", (void *)&sma, (void **)&g_sma } };
	int ok = 0;
	for (const H &h : hs)
	{
		void *f = reinterpret_cast<void *>(GetProcAddress(GetModuleHandleW(L"user32.dll"), h.fn));
		ok += f && MH_CreateHook(f, h.hook, h.orig) == MH_OK && MH_EnableHook(f) == MH_OK;
	}
	logf("cprobe: close message watch %d of 5", ok);
}
LONG CALLBACK crash_veh(EXCEPTION_POINTERS *ep)
{
	const DWORD code = ep->ExceptionRecord->ExceptionCode;
	static thread_local bool inside = false; // a fault while logging one: never again from here
	if (inside || code == 0xE06D7363) // C++ exceptions: GfeSDK's harmless ones only (they used the 40 entries up)
		return EXCEPTION_CONTINUE_SEARCH;
	struct In { In() { inside = true; } ~In() { inside = false; } } in;
	// every code except the harmless ones raised all the time (2026-12-04: the Stage Select crashes raised none of the
	// fault codes - an engine fatal error raises its own code, e.g. 1); EXCEPTION_SINGLE_STEP = the debug watch
	if (code == 0x406D1388 /* thread name */ || code == 0x40010006 || code == 0x4001000A /* debug output */ ||
		code == EXCEPTION_SINGLE_STEP || code == EXCEPTION_BREAKPOINT || code == 0x4000001F || code == 0x000006BA /* RPC server */)
		return EXCEPTION_CONTINUE_SEARCH;
	const uintptr_t rip = ep->ContextRecord->Rip;
	HMODULE mod = nullptr, self = nullptr;
	GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(rip), &mod);
	GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		reinterpret_cast<LPCWSTR>(&crash_veh), &self);
	// our own DLL too (2026-12-04: the Stage Select crash left no entry while our module was skipped); its guarded
	// reads fault there as well - each address is logged once, so they cannot flood the log
	static std::atomic<int> logged{ 0 };
	static std::atomic<uintptr_t> last{ 0 };
	// repeats at one address are skipped - except C++ / engine exceptions: they are all raised from RaiseException
	// (2026-12-04: a harmless GfeSDK C++ exception hid any later one)
	const bool raised = code == 0xE06D7363 || code < 0x10000;
	if ((!raised && last.exchange(rip) == rip) || logged.fetch_add(1) >= 200)
		return EXCEPTION_CONTINUE_SEARCH;
	wchar_t mn[MAX_PATH] = L"?";
	if (mod)
		GetModuleFileNameW(mod, mn, MAX_PATH);
	const wchar_t *base = wcsrchr(mn, L'\\');
	const CONTEXT *c = ep->ContextRecord;
	const ULONG_PTR *info = ep->ExceptionRecord->ExceptionInformation;
	logf("CRASH? code %08lX at %ls+0x%llX (thread %lu) %s address %p | rax=%llX rbx=%llX rcx=%llX rdx=%llX rsi=%llX rdi=%llX r8=%llX%s",
		code, base ? base + 1 : mn, uint64_t(rip - uintptr_t(mod)), GetCurrentThreadId(),
		ep->ExceptionRecord->NumberParameters >= 2 ? (info[0] == 1 ? "write" : info[0] == 8 ? "execute" : "read") : "",
		ep->ExceptionRecord->NumberParameters >= 2 ? reinterpret_cast<void *>(info[1]) : nullptr, c->Rax, c->Rbx, c->Rcx, c->Rdx, c->Rsi,
		c->Rdi, c->R8, mod_chain(c).c_str());
	if (code < 0x10000 && g_lpa_mx.try_lock()) // an engine fatal error: the last package names asked for (newest first)
	{
		for (int k = 0; k < 8 && k < g_lpa_n; ++k)
		{
			const std::wstring &s = g_lpa_ring[(g_lpa_n - 1 - k) % 8];
			std::string esc;
			for (wchar_t ch : s)
			{
				char b[12];
				if (ch >= 0x20 && ch < 0x7F)
					esc += char(ch);
				else
					snprintf(b, sizeof b, "\u%04X", unsigned(ch)), esc += b;
			}
			logf("LOADPKG: request -%d: '%s' (%zu chars)", k, esc.c_str(), s.size());
		}
		g_lpa_mx.unlock();
	}
	return EXCEPTION_CONTINUE_SEARCH;
}

std::atomic<int> g_req{ 0 }; // set by the F1 panel's probe buttons (1 / 2 / 3 S5, 4 S6, 5 / 6 W4, 7 / 8 W4.4)

void tick()
{
	static bool said = false;
	if (!said)
	{
		said = true, logf("cprobe: ready - Ctrl+Shift+1 / 2 / 3 or the F1 panel (Debug Settings, S5 probes)");
		// the crash logger and the LoadPackageAsync logger found the W4 4.4 crash (2026-12-04) and are OFF again: they ran
		// on every exception and every package load (a freeze while Riverside loaded at 03:01 - possibly them)
		constexpr bool kCrashLog = false;
		// 2026-12-05: the exception logger alone was ON for the 4.8 regression (it named the warmup lifebar fade crash at
		// Arcade's boss screen); OFF again at the end of 4.8. Set true to find a crash: "CRASH? ..." lines in the log,
		// names from tools/re/symdll.py. (One line per boot from the text scan's guarded memcpy is noise.)
		// 2026-12-15: ON for the purchase / custom slot crash of the skins work.
		constexpr bool kCrashVeh = true;
		if (kCrashVeh)
			g_crash_veh = AddVectoredExceptionHandler(0, crash_veh); // dev crash logger (after the others)
		bool t_ok = false, e_ok = false;
		addons::g_exit_log = &exit_logged;
		addons::exit_watch(&t_ok, &e_ok);
		logf("cprobe: exit logger: TerminateProcess %s, ExitProcess %s", t_ok ? "on" : "FAILED", e_ok ? "on" : "FAILED");
		void *lp = reinterpret_cast<void *>(t7::exe_base() + 0x8B9A90);
		static const uint8_t lpp[] = { 0x40, 0x53, 0x55, 0x56, 0x57, 0x48, 0x81, 0xEC, 0x88, 0x00, 0x00, 0x00 };
		const bool l_ok = kCrashLog && memcmp(lp, lpp, sizeof lpp) == 0 &&
			MH_CreateHook(lp, reinterpret_cast<void *>(&lpa_hook), reinterpret_cast<void **>(&g_lpa_orig)) == MH_OK && MH_EnableHook(lp) == MH_OK;
		logf("cprobe: LoadPackageAsync logger %s", l_ok ? "on" : "FAILED");
		logf("cprobe: crash logger %s", g_crash_veh ? "on" : "FAILED");
		close_watch();
	}
	int req = g_req.exchange(0);
	for (int k = 1; k <= 3; ++k)
		if (ctrl_shift('0' + k) || ctrl_shift(VK_NUMPAD0 + k))
			req = k, logf("cprobe: Ctrl+Shift+%d pressed", k);
	if (req == 1)
		dump_grid();
	else if (req == 2)
		load_onto_p2(g_dir + L"probe\\Alex.tkmvst");
	else if (req == 3)
		plant();
	else if (req == 4)
	{
		bool idle = false;
		if (g_s6_busy.compare_exchange_strong(idle, true))
			std::thread([] { s6_dump(); g_s6_busy = false; }).detach();
		else
			logf("cprobe S6: still running");
	}
	else if (req == 5)
		w4_trace_toggle();
	else if (req == 6)
		w4_dump_paks();
	else if (req == 7 || req == 8)
		ss_request(req - 6);
	plant_tick();
}

} // namespace cprobe
