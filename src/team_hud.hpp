// v2.0 W3 step 2 (2026-11-25): Team Battle round dots = team size, filled per elimination - the game's own dots.
// Included by main.cpp after gbmenu.hpp.
//
// How the game draws them (recon + author's tests 2026-11-25, the project log): SW_UI_HUD_Gauge has 5 dots per side,
// GAU_Life_Frame_Area_L|R_mc.RNDcounter_L|R_1..5_mc (labels "off" / "turn_on", "empty" = hidden).
//  - setup 0x4C6E20(hud): every dot "off", then "empty" from index N = rounds to win (0x2C8680) - path calls through
//    0x453E70(wrapper [hud+0x20], path, label). At a fight's start the HUD load calls it directly (exe+0x2D2E2F /
//    0x4C2E69).
//  - the mark 0x4C5850(hud [exe+0x34D6660], battle side, index) queues _root.TurnWinMarkOn(screen side, index, true)
//    (index > 4 ignored; screen side = battle side, swapped when hud +0x43 != 0). Its only caller is the refresh
//    0x307190 (setup + marks for i < wins), which did not run during our fights.
//  - a round won: _root.TurnWinMarkOn(screen side, wins - 1, true) straight through the result-Invoke 0x450DE0.
// Team Battle: the setup shows min(team size, 5) dots and marks each side's knock-outs from earlier fights
// (modes::Team::elims, set at the fight's setup); the round-win mark is moved past them. Teams of 6-8: dots 6-8 are
// drawn by the overlay (W3 step 2b).
#pragma once

namespace teamhud {

constexpr uintptr_t kSetup = 0x4C6E20, kMark = 0x4C5850, kGotoAndStop = 0x453E70, kHudObj = 0x34D6660, kInvokeR = 0x450DE0;
constexpr uintptr_t kPhase = 0x34CD4E0 + 0x14; // battle phase: 4 = the fight is on, 5+ = a round ended
using SetupFn = void(__fastcall *)(uintptr_t);
SetupFn g_setup_orig = nullptr;
uintptr_t g_gauge_w = 0; // SW_UI_HUD_Gauge's wrapper (setup_hook; dots 6-8 read their places from it)

bool active()
{
	const int bt = t7::read_global(t7::kBattleType);
	return (modes::g_active == modes::kTeam && bt == t7::kBattleTreasure) || (modes::g_vs_team && bt == t7::kBattleVs);
}
int team_size() { return std::max(modes::g_team.size_of_side(0), modes::g_team.size_of_side(1)); } // the bigger team
// the battle side shown on screen side s (L = 0 / R = 1; hud +0x43 swaps them)
int battle_side_of_screen(int s)
{
	uintptr_t hud = 0;
	uint8_t flip = 0;
	if (t7::rd(t7::exe_base() + kHudObj, hud) && hud)
		t7::rd(hud + 0x43, flip);
	return (flip == 0 ? s : s ^ 1) & 1;
}

void (*g_fight_cb)() = nullptr; // a fight's HUD is being set up (team_select.hpp: the select's teams are used)
void __fastcall setup_hook(uintptr_t hud)
{
	g_setup_orig(hud);
	if (g_fight_cb)
		g_fight_cb();
	if (!active() || !hud)
		return;
	uintptr_t w = 0;
	if (!t7::rd(hud + 0x20, w) || !w)
		return;
	g_gauge_w = w; // dots 6-8 read their places from this movie (frame())
	auto goto_stop = reinterpret_cast<void(__fastcall *)(uintptr_t, const char *, const char *)>(t7::exe_base() + kGotoAndStop);
	for (int s = 0; s < 2; ++s)
		for (int i = 1, n = std::min(modes::g_team.size_of_side(battle_side_of_screen(s) ^ 1), 5); i < n; ++i) // dot 1 is shown already (1 round to win)
		{
			char path[64];
			snprintf(path, sizeof path, "GAU_Life_Frame_Area_%s_mc.RNDcounter_%s_%d_mc", s ? "R" : "L", s ? "R" : "L", i + 1);
			goto_stop(w, path, "off");
		}
	// the knock-outs from earlier fights - only while the fight loads: these marks come back through the result-Invoke
	// below, which moves marks made while the fight is on
	const int *el = modes::g_team.elims;
	const int phase = t7::read_global(kPhase);
	// (2026-11-29, VS Team Battle: a rematch sets the dots up once, while loading - phase 39 - and never again; marks made
	// outside the fight itself are not moved by the result-Invoke hook below, which only acts while 4 <= phase < 39)
	if (phase < 4 || phase >= 39)
	{
		auto mark = reinterpret_cast<void(__fastcall *)(uintptr_t, int, int)>(t7::exe_base() + kMark);
		for (int s = 0; s < 2; ++s)
			for (int i = 0; i < std::min(el[s], 5); ++i)
				mark(hud, s, i);
	}
	// every call (a few per fight; 2026-11-28 recon: the old once-per-fight line showed only the first call)
	logf("team hud: setup - round dots P1 %d / P2 %d, earlier knock-outs P1 %d / P2 %d %s (phase %d, round %d, from exe+0x%llX)",
		modes::g_team.size_of_side(1), modes::g_team.size_of_side(0), el[0], el[1],
		phase < 4 || phase >= 39 ? "lit" : "NOT lit", phase, t7::read_global(0x34CD4E0 + 0x200), (unsigned long long)(uintptr_t(_ReturnAddress()) - t7::exe_base()));
}

// The round-win mark (author's test 2026-11-25: the KO lit dot 1 again, never the next one): the index moves past that
// side's earlier knock-outs, only while the fight is on (battle phase >= 4); above dot 5 the call is dropped (the overlay
// draws those - step 2b). The hook is shared: menutrace (dev) taps it (g_inv2_tap); it used to hook this function itself.
using Invoke2Fn = bool(__fastcall *)(uintptr_t, const char *, uintptr_t, uintptr_t, int);
Invoke2Fn g_inv2_orig = nullptr;
void (*g_inv2_tap)(const char *method, uintptr_t args, int argc) = nullptr;
bool __fastcall inv2_hook(uintptr_t h, const char *method, uintptr_t result, uintptr_t args, int argc)
{
	if (argc == 3 && args && method && active() && std::strcmp(method, "_root.TurnWinMarkOn") == 0 && t7::read_global(kPhase) >= 4 &&
		t7::read_global(kPhase) < 39)
	{
		// Scaleform values 0x30 apart: +0x18 type (3 int, 4 uint, 5 number), +0x20 data
		auto get = [&](int i, int &out) {
			int32_t type = 0;
			if (!t7::rd(args + i * 0x30 + 0x18, type))
				return false;
			const uintptr_t d = args + i * 0x30 + 0x20;
			switch (type & 0x8F)
			{
			case 3: case 4: out = *reinterpret_cast<int32_t *>(d); return true;
			case 5: out = int(*reinterpret_cast<double *>(d)); return true;
			}
			return false;
		};
		int screen = 0, idx = 0;
		if (get(0, screen) && get(1, idx))
		{
			uintptr_t hud = 0;
			uint8_t flip = 0;
			if (t7::rd(t7::exe_base() + kHudObj, hud) && hud)
				t7::rd(hud + 0x43, flip);
			const int side = (flip == 0 ? screen : screen ^ 1) & 1; // the mark's mapping, the other way round
			const int want = modes::g_team.elims[side] + idx;
			logf("team hud: round-win mark screen %d (P%d) dot %d -> %d", screen, side + 1, idx + 1, want + 1);
			if (want > 4)
				return false; // dots 6-8: the overlay (step 2b)
			int32_t type = 0;
			t7::rd(args + 0x30 + 0x18, type);
			const uintptr_t d = args + 0x30 + 0x20;
			if ((type & 0x8F) == 5)
				*reinterpret_cast<double *>(d) = want;
			else
				*reinterpret_cast<int32_t *>(d) = want;
		}
	}
	if (g_inv2_tap)
		g_inv2_tap(method, args, argc);
	return g_inv2_orig(h, method, result, args, argc);
}

// ---------------------------------------------------------------- dots 6-8 (W3 step 2b, 2026-11-28; overlay allowed by the
// author): the HUD has 5 dot clips per side and no class to make more, so dots 6 .. team size are drawn by the mod, in
// line with the game's own: dot 5's place + the dot 4 -> 5 step (SW_UI_HUD_Gauge: dots 40 px apart, the 56 x 56 image
// centred on the clip's origin - placed at -28, -28 in symbol 176). Positions are read on the game thread every frame
// (_root -> GAU_Life_Frame_Area_<L|R>_mc -> RNDcounter_<L|R>_<4|5>_mc: x, y, scale, alpha, visible), so the HUD
// settings, the mod's Lifebar HUD sliders and the lifebar's own fades are followed. Drawn UNDER the game's UI
// (underlay.hpp, like the WINNER! artwork) so the pause menu and the result window cover them. Images: the game's own
// RNDCounter_off / _on (DXT5 = BC3, uploaded as they are) read from the user's pak at first use - nothing shipped.
struct DotSide { float x5 = 0, y5 = 0, dx = 0, dy = 0, size = 0, alpha = 0; int lit = 0, n = 0; bool show = false; }; // n = this side's team size
struct DotsFrame { int n = 0; DotSide s[2]; };
std::mutex g_dots_mx;
DotsFrame g_dots;

// the wrapper is still a loaded movie: the game's movie manager [exe+0x34D67D8] lists it (entries from +0x28 to +0x30,
// live wrapper at entry +0x28 - mode_tournament.hpp for_each_loaded_movie). A destroyed movie must never be touched
// (restoring one crashed in W2).
bool gauge_loaded(uintptr_t w)
{
	uint64_t mgr = 0, b = 0, e = 0;
	if (!w || !t7::rd(t7::exe_base() + 0x34D67D8, mgr) || !mgr || !t7::rd(uintptr_t(mgr) + 0x28, b) || !t7::rd(uintptr_t(mgr) + 0x30, e) ||
		e < b || e - b > 8 * 512)
		return false;
	for (uint64_t p = b; p < e; p += 8)
	{
		uint64_t ent = 0, lw = 0;
		if (t7::rd(uintptr_t(p), ent) && ent && t7::rd(uintptr_t(ent) + 0x28, lw) && lw == w)
			return true;
	}
	return false;
}

// game thread, once per frame (main.cpp decode_hook)
void frame()
{
	DotsFrame f;
	const int n = team_size();
	// 2026-12-13 (author: with the Tekken 6 lifebar, dots 6-8 vanished when dot 6 lit): why they are not drawn, logged on
	// every change (0 = drawn)
	int why = !active() ? 1 : n <= 5 ? 2 : !gauge_loaded(g_gauge_w) ? 3 : 0;
	if (why == 0)
	{
		f.n = std::min(n, 8);
		hud::DisplayInfo root, area, d4, d5;
		uintptr_t hudo = 0;
		uint8_t flip = 0;
		if (t7::rd(t7::exe_base() + kHudObj, hudo) && hudo)
			t7::rd(hudo + 0x43, flip);
		const bool root_ok = hud::clip_info(g_gauge_w, "_root", root, 0);
		for (int s = 0; root_ok && s < 2; ++s)
		{
			const char *c = s ? "R" : "L";
			char pa[64], p4[96], p5[96];
			snprintf(pa, sizeof pa, "_root.GAU_Life_Frame_Area_%s_mc", c);
			snprintf(p4, sizeof p4, "%s.RNDcounter_%s_4_mc", pa, c);
			snprintf(p5, sizeof p5, "%s.RNDcounter_%s_5_mc", pa, c);
			if (!hud::clip_info(g_gauge_w, pa, area, 0) || !hud::clip_info(g_gauge_w, p4, d4, 0) || !hud::clip_info(g_gauge_w, p5, d5, 0))
			{
				why |= 0x10 << s;
				continue;
			}
			using hud::di_d;
			const double rsx = di_d(root, 0x18) / 100, rsy = di_d(root, 0x20) / 100, asx = di_d(area, 0x18) / 100, asy = di_d(area, 0x20) / 100;
			auto gx = [&](double x) { return di_d(root, 0x00) + rsx * (di_d(area, 0x00) + asx * x); };
			auto gy = [&](double y) { return di_d(root, 0x08) + rsy * (di_d(area, 0x08) + asy * y); };
			DotSide &o = f.s[s];
			o.x5 = float(gx(di_d(d5, 0x00))), o.y5 = float(gy(di_d(d5, 0x08)));
			o.dx = o.x5 - float(gx(di_d(d4, 0x00))), o.dy = o.y5 - float(gy(di_d(d4, 0x08)));
			o.size = float(56.0 * std::abs(rsx * asx * di_d(d5, 0x18) / 100));
			o.alpha = float(std::clamp(di_d(root, 0x28) / 100 * di_d(area, 0x28) / 100 * di_d(d5, 0x28) / 100, 0.0, 1.0));
			o.show = o.alpha > 0.01f; // (DisplayInfo +0x30 "visible" reads 0 from GetDisplayInfo - author's test 2026-11-28: the alpha follows the fades)
			const int bs = (flip == 0 ? s : s ^ 1) & 1; // the battle side shown on this screen side
			const int wins = std::max(0, t7::read_global(0x34CD4E0 + (bs ? 0x110 : 0x20)));
			o.lit = std::max(0, modes::g_team.elims[bs] + wins - 5); // dots 6.. lit
			o.n = std::min(modes::g_team.size_of_side(bs ^ 1), 8); // the fights this side must win = the other team's size
			if (!o.show || o.size <= 1)
				why |= 0x100 << s;
		}
		if (!root_ok)
			why |= 4;
	}
	static int last_why = -1;
	if (why != last_why && (why != 1 || last_why > 1))
	{
		if (why == 1)
			logf("team hud: dots 6-8 off (not a team fight)");
		else
			logf("team hud: dots 6-8 state 0x%X (2 small team, 3 HUD movie gone, 4 no _root, 0x10/0x20 L/R clips missing, 0x100/0x200 L/R hidden) - L alpha %.2f size %.1f lit %d at %.0f,%.0f | R alpha %.2f size %.1f lit %d at %.0f,%.0f",
				why, f.s[0].alpha, f.s[0].size, f.s[0].lit, f.s[0].x5, f.s[0].y5, f.s[1].alpha, f.s[1].size, f.s[1].lit, f.s[1].x5, f.s[1].y5);
		last_why = why;
	}
	std::lock_guard lk(g_dots_mx);
	g_dots = f;
}

// the game's images from its own pak (render thread, first use)
ID3D11ShaderResourceView *g_dot_srv[3] = {}; // off, on, flash ring (RNDCounter_flash2, 256 x 256)
bool g_dot_tried = false;
// v2.0 W7 (2026-12-13): a lifebar / HUD that brings its own dot images (lifebars.hpp): they are used for dots 6-8 too.
// g_dot_source gives the active HUD's file (empty = it has none -> the game's); g_dot_gen changes with the HUD.
std::vector<uint8_t> (*g_dot_source)(const char *suffix) = nullptr;
std::atomic<int> g_dot_gen{ 0 };
std::vector<uint8_t> pak_file(const char *suffix, const wchar_t *only = nullptr) // only = this pak instead of the game's
{
	wchar_t exe[MAX_PATH] = {};
	GetModuleFileNameW(nullptr, exe, MAX_PATH);
	std::wstring dir(exe);
	dir = dir.substr(0, dir.find_last_of(L"\\/")); // ...\TekkenGame\Binaries\Win64
	for (int up = 0; up < 2; ++up)
		dir = dir.substr(0, dir.find_last_of(L"\\/"));
	for (const wchar_t *name : { L"pakchunk0-WindowsNoEditor_P.pak", L"pakchunk0-WindowsNoEditor.pak" })
	{
		FILE *fp = _wfopen(only ? only : (dir + L"\\Content\\Paks\\" + name).c_str(), L"rb");
		if (!fp)
			continue;
		std::vector<uint8_t> out;
		uint8_t tail[45];
		_fseeki64(fp, -45, SEEK_END);
		if (fread(tail, 1, 45, fp) == 45 && !tail[0] && *reinterpret_cast<uint32_t *>(tail + 1) == 0x5A6F12E1)
		{
			const int64_t ioff = *reinterpret_cast<int64_t *>(tail + 9), isz = *reinterpret_cast<int64_t *>(tail + 17);
			std::vector<uint8_t> ix(size_t(std::clamp<int64_t>(isz, 0, 64 << 20)));
			_fseeki64(fp, ioff, SEEK_SET);
			if (!ix.empty() && fread(ix.data(), 1, ix.size(), fp) == ix.size())
			{
				size_t p = 0;
				auto fstr = [&](std::string &s) {
					if (p + 4 > ix.size()) return false;
					const int32_t l = *reinterpret_cast<int32_t *>(&ix[p]); p += 4;
					if (l < 0) { if (p + size_t(-2 * l) > ix.size()) return false; s.clear(); for (int i = 0; i < -l; ++i) s += char(ix[p + 2 * i]); p += size_t(-2 * l); }
					else { if (p + size_t(l) > ix.size()) return false; s.assign(reinterpret_cast<char *>(&ix[p]), l); p += size_t(l); }
					while (!s.empty() && !s.back()) s.pop_back();
					return true;
				};
				std::string s;
				int32_t cnt = 0;
				if (fstr(s) && p + 4 <= ix.size())
					cnt = *reinterpret_cast<int32_t *>(&ix[p]), p += 4;
				const size_t sl = std::strlen(suffix);
				for (int32_t i = 0; i < cnt && out.empty(); ++i)
				{
					if (!fstr(s) || p + 48 > ix.size())
						break;
					const int64_t off = *reinterpret_cast<int64_t *>(&ix[p]), usz = *reinterpret_cast<int64_t *>(&ix[p + 16]);
					const int32_t comp = *reinterpret_cast<int32_t *>(&ix[p + 24]);
					p += 48;
					if (comp) { const uint32_t nb = *reinterpret_cast<uint32_t *>(&ix[p]); p += 4 + 16 * size_t(nb); }
					const bool enc = ix[p] != 0;
					p += 5;
					(void)enc; // the game's UI uassets carry the flag but are stored plain (author's test 2026-11-28: skipping them = no image)
					if (!comp && usz > 0 && usz < (4 << 20) && s.size() >= sl && s.compare(s.size() - sl, sl, suffix) == 0)
					{
						out.resize(size_t(usz));
						_fseeki64(fp, off + 53, SEEK_SET); // the entry's own copy of its header (53 bytes uncompressed)
						if (fread(out.data(), 1, out.size(), fp) != out.size() || out.size() < 4 || *reinterpret_cast<uint32_t *>(out.data()) != 0x9E2A83C1)
							out.clear(); // not a plain package (the uasset tag)
					}
				}
			}
		}
		fclose(fp);
		if (!out.empty() || only)
			return out;
	}
	return {};
}
// a texture uasset's mip 0 (DXT5, or BC7: the faces of Kunimitsu / Lidia / Fahkumram, W3 step 3b 2026-11-29); both use
// 16-byte 4 x 4 blocks and the same layout (the format's FString, then w / h 16 bytes before it)
ID3D11ShaderResourceView *dxt5_srv(ID3D11Device *dev, const std::vector<uint8_t> &d)
{
	static const char f5[] = "PF_DXT5", f7[] = "PF_BC7";
	for (size_t k = d.size() >= 64 ? d.size() - 32 : 0; k > 20; --k)
	{
		const bool bc7 = std::memcmp(&d[k], f7, sizeof f7) == 0 && *reinterpret_cast<const int32_t *>(&d[k - 4]) == int32_t(sizeof f7);
		if (!bc7 && (std::memcmp(&d[k], f5, sizeof f5) != 0 || *reinterpret_cast<const int32_t *>(&d[k - 4]) != int32_t(sizeof f5)))
			continue;
		const size_t fl = bc7 ? sizeof f7 : sizeof f5;
		const int32_t w = *reinterpret_cast<const int32_t *>(&d[k - 16]), h = *reinterpret_cast<const int32_t *>(&d[k - 12]);
		const size_t q = k + fl + 16;
		if (q + 16 > d.size() || w <= 0 || h <= 0 || w > 512 || h > 512 || w % 4 || h % 4)
			return nullptr;
		const int32_t bytes = *reinterpret_cast<const int32_t *>(&d[q + 4]);
		const size_t need = size_t(w / 4) * (h / 4) * 16;
		if (bytes < int32_t(need) || q + 16 + need > d.size())
			return nullptr;
		D3D11_TEXTURE2D_DESC td{};
		td.Width = UINT(w), td.Height = UINT(h), td.MipLevels = 1, td.ArraySize = 1, td.Format = bc7 ? DXGI_FORMAT_BC7_UNORM : DXGI_FORMAT_BC3_UNORM;
		td.SampleDesc.Count = 1, td.Usage = D3D11_USAGE_IMMUTABLE, td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
		D3D11_SUBRESOURCE_DATA sd{ &d[q + 16], UINT(w / 4 * 16), 0 };
		ID3D11Texture2D *tex = nullptr;
		ID3D11ShaderResourceView *srv = nullptr;
		if (SUCCEEDED(dev->CreateTexture2D(&td, &sd, &tex)))
			dev->CreateShaderResourceView(tex, nullptr, &srv), tex->Release();
		return srv;
	}
	return nullptr;
}

bool want_draw()
{
	std::lock_guard lk(g_dots_mx);
	return g_dots.n > 5 && (g_dots.s[0].show || g_dots.s[1].show);
}
// render thread: dots 6 .. n into `dl` (the underlay layer, else on top)
void draw(ImDrawList *dl, const ImVec2 &ds, ID3D11Device *dev)
{
	DotsFrame f;
	{
		std::lock_guard lk(g_dots_mx);
		f = g_dots;
	}
	if (f.n <= 5 || !dl)
		return;
	static int dot_gen = 0;
	if (const int gen = g_dot_gen.load(); gen != dot_gen)
	{
		dot_gen = gen;
		for (auto *&srv : g_dot_srv)
			if (srv)
				srv->Release(), srv = nullptr;
		g_dot_tried = false;
	}
	if (!g_dot_tried && dev)
	{
		g_dot_tried = true;
		bool hud = false;
		auto file = [&](const char *suffix) {
			if (g_dot_source)
				if (auto v = g_dot_source(suffix); !v.empty())
					return hud = true, v;
			return pak_file(suffix);
		};
		const auto off = file("SW_UI_HUD_Gauge/RNDCounter_off.uasset"), on = file("SW_UI_HUD_Gauge/RNDCounter_on.uasset");
		g_dot_srv[0] = dxt5_srv(dev, off), g_dot_srv[1] = dxt5_srv(dev, on);
		g_dot_srv[2] = dxt5_srv(dev, file("SW_UI_HUD_Gauge/RNDCounter_flash2.uasset"));
		logf("team hud: dot images read %zu / %zu bytes, textures %s / %s", off.size(), on.size(), g_dot_srv[0] ? "ok" : "FAILED", g_dot_srv[1] ? "ok" : "FAILED");
		logf("team hud: dots 6-8 images %s", g_dot_srv[0] && g_dot_srv[1] ? (hud ? "loaded from the lifebar / HUD" : "loaded from the game's pak") : "NOT found - drawn as plain circles");
	}
	static ULONGLONG lit_at[2][3] = {};
	static int was_lit[2] = {};
	const ULONGLONG now = GetTickCount64();
	const float kx = ds.x / 1920.0f, ky = ds.y / 1080.0f;
	for (int s = 0; s < 2; ++s)
	{
		const DotSide &o = f.s[s];
		for (int i = 0; i < 3; ++i)
			if (i < o.lit && i >= was_lit[s])
				lit_at[s][i] = now; // just lit: its light-up
		was_lit[s] = o.lit;
		if (!o.show || o.alpha <= 0.01f || o.size <= 1)
			continue;
		for (int k = 6; k <= o.n; ++k)
		{
			const int i = k - 6;
			const float cx = (o.x5 + o.dx * float(k - 5)) * kx, cy = (o.y5 + o.dy * float(k - 5)) * ky, hw = o.size * 0.5f * kx, hh = o.size * 0.5f * ky;
			const int a = int(o.alpha * 255);
			const bool lit = i < o.lit;
			if (g_dot_srv[0] && g_dot_srv[1])
				dl->AddImage(ImTextureRef(reinterpret_cast<ImTextureID>(g_dot_srv[0])), ImVec2(cx - hw, cy - hh), ImVec2(cx + hw, cy + hh),
					ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, a));
			else
				dl->AddCircleFilled(ImVec2(cx, cy), hw * 0.55f, IM_COL32(40, 42, 46, a)), dl->AddCircle(ImVec2(cx, cy), hw * 0.55f, IM_COL32(150, 150, 155, a), 0, 2.0f);
			if (!lit)
				continue;
			// light-up, like the game's "turn_on": the lit image comes in at once (0.12 s) and the flash ring (flash2 in
			// symbol 174, scaled 0.27 -> 0.40 in the game's first frames) widens and fades over 0.4 s
			const float age = float(now - lit_at[s][i]), t = std::clamp(age / 120.0f, 0.0f, 1.0f);
			const int la = int(o.alpha * t * 255);
			if (g_dot_srv[1])
				dl->AddImage(ImTextureRef(reinterpret_cast<ImTextureID>(g_dot_srv[1])), ImVec2(cx - hw, cy - hh), ImVec2(cx + hw, cy + hh),
					ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, la));
			else
				dl->AddCircleFilled(ImVec2(cx, cy), hw * 0.5f, IM_COL32(70, 200, 255, la));
			if (g_dot_srv[2] && age < 400.0f)
			{
				const float u = age / 400.0f, rk = (256.0f / 56.0f) * (0.27f + 0.18f * u); // the ring's size in dot sizes
				const int ra = int(o.alpha * (1.0f - u) * 255);
				dl->AddImage(ImTextureRef(reinterpret_cast<ImTextureID>(g_dot_srv[2])), ImVec2(cx - hw * rk, cy - hh * rk),
					ImVec2(cx + hw * rk, cy + hh * rk), ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, ra));
			}
		}
	}
}

void install()
{
	const uintptr_t base = t7::exe_base();
	static const uint8_t inv_pro[] = { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74 };
	auto *iv = reinterpret_cast<void *>(base + kInvokeR);
	const bool ok_inv = !coex::cmp(iv, inv_pro, sizeof inv_pro) && MH_CreateHook(iv, reinterpret_cast<void *>(&inv2_hook),
		reinterpret_cast<void **>(&g_inv2_orig)) == MH_OK && MH_EnableHook(iv) == MH_OK;
	static const uint8_t setup_pro[] = { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18, 0x56, 0x57 };
	static const uint8_t mark_pro[] = { 0x40, 0x53, 0x55, 0x56, 0x48, 0x81, 0xEC, 0xC0, 0x00, 0x00, 0x00 };
	auto *su = reinterpret_cast<void *>(base + kSetup);
	const bool ok = ok_inv && coex::cmp(su, setup_pro, sizeof setup_pro) == 0 &&
		coex::cmp(reinterpret_cast<void *>(base + kMark), mark_pro, sizeof mark_pro) == 0 &&
		MH_CreateHook(su, reinterpret_cast<void *>(&setup_hook), reinterpret_cast<void **>(&g_setup_orig)) == MH_OK && MH_EnableHook(su) == MH_OK;
	logf("team hud: result-Invoke hook %s, round dot hooks %s", ok_inv ? "on" : "OFF", ok ? "on" : "OFF (unexpected code)");
}

} // namespace teamhud
