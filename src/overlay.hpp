// t7ghost in-game settings panel (Dear ImGui on the game's D3D11 swap chain).
// The menu key ([ui] menu_key, default F1) opens/closes it. Every [ai] option is a slider or toggle that applies to the running AI at
// once and is written straight back into t7ghost.ini (WritePrivateProfileString keeps the file's
// layout and comments). Profile choices per character reload the brain on the worker thread.
// Included by main.cpp inside its anonymous namespace (uses g_brain, g_dir, logf, g_ai_active).
#pragma once

using Present_t = HRESULT(WINAPI *)(IDXGISwapChain *, UINT, UINT);
using ResizeBuffers_t = HRESULT(WINAPI *)(IDXGISwapChain *, UINT, UINT, UINT, DXGI_FORMAT, UINT);
Present_t g_present_orig = nullptr;
ResizeBuffers_t g_resize_orig = nullptr;

std::atomic<bool> g_menu_open = false;
std::atomic<bool> g_reload_brain = false; // set by the panel, done by the worker
std::atomic<bool> g_choices_stale = false; // v2.0 W5 5.2: Ghost Data add-ons changed - the panel reads the profile list again
std::atomic<bool> g_forget_habits = false;

ImFont *g_bold = nullptr, *g_regular = nullptr; // Arial Bold / Arial (the WINNER! screen texts), loaded with the overlay
struct Overlay
{
	bool init = false, failed = false;
	HWND hwnd = nullptr;
	WNDPROC old_wndproc = nullptr;
	ID3D11Device *dev = nullptr;
	ID3D11DeviceContext *ctx = nullptr;
	ID3D11RenderTargetView *rtv = nullptr;
	ULONGLONG hint_until = 0;
	// profile choices per character from profiles/index.txt: char -> ["merged", "hybrid", names...]
	std::map<int, std::vector<std::string>> choices;
	std::map<int, int> chosen;
	ULONGLONG forget_armed = 0;
} g_ov;

// ---- the Ghost Tournament's WINNER! screen (v2.0 W2 step 6, 2026-11-23; author: the per-character artwork, full
// screen like the boss intro screen). The PNG is decoded with Windows' own codecs (WIC) into a D3D11 texture on the
// render thread and drawn over the whole frame with a 0.4 s fade in / out (tourney::g_winner_*).
ID3D11ShaderResourceView *g_winner_text_srv = nullptr;
std::wstring g_winner_text_loaded;
ID3D11ShaderResourceView *g_winner_srv = nullptr;
// layout.txt next to the images (author: pixel positions in the 1920 x 1080 artwork): key = value lines
// tournaments_y: the "TOURNAMENTS WON" line under WINS / LOSSES, in the stats line's font, size, colour and x (author)
struct WinLayout { float name_x = 960, name_y = 895, name_size = 72, stats_x = 960, stats_y = 960, stats_size = 48, tournaments_y = 1018; uint32_t name_col = 0xFFFFFFFF, stats_col = 0xFFFFFFFF; bool name_center = true, stats_center = true; };
WinLayout g_win_layout;
void load_win_layout(const std::wstring &dir)
{
	WinLayout l;
	std::ifstream f(dir + L"layout.txt");
	for (std::string line; std::getline(f, line);)
	{
		const size_t eq = line.find('=');
		if (line.empty() || line[0] == ';' || eq == std::string::npos)
			continue;
		std::string k = line.substr(0, eq), v = line.substr(eq + 1);
		k.erase(std::remove_if(k.begin(), k.end(), ::isspace), k.end());
		v.erase(std::remove_if(v.begin(), v.end(), ::isspace), v.end());
		const float x = float(std::atof(v.c_str()));
		auto col = [&](uint32_t &c) { const unsigned long rgb = std::strtoul(v.c_str(), nullptr, 16); c = 0xFF000000u | ((rgb & 0xFF) << 16) | (rgb & 0xFF00) | ((rgb >> 16) & 0xFF); };
		if (k == "name_x") l.name_x = x; else if (k == "name_y") l.name_y = x; else if (k == "name_size") l.name_size = x;
		else if (k == "stats_x") l.stats_x = x; else if (k == "stats_y") l.stats_y = x; else if (k == "stats_size") l.stats_size = x;
		else if (k == "tournaments_y") l.tournaments_y = x;
		else if (k == "name_colour" || k == "name_color") col(l.name_col); else if (k == "stats_colour" || k == "stats_color") col(l.stats_col);
		else if (k == "name_align") l.name_center = v != "left"; else if (k == "stats_align") l.stats_center = v != "left";
	}
	g_win_layout = l;
}
std::wstring g_winner_loaded;
bool load_png(const std::wstring &path, ID3D11ShaderResourceView *&g_winner_srv, const std::vector<uint8_t> *mem = nullptr) // mem: the file's bytes (path unused)
{
	if (g_winner_srv)
		g_winner_srv->Release(), g_winner_srv = nullptr;
	const HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	IWICImagingFactory *f = nullptr;
	IWICBitmapDecoder *dec = nullptr;
	IWICBitmapFrameDecode *frame = nullptr;
	IWICFormatConverter *conv = nullptr;
	bool ok = false;
	UINT w = 0, h = 0;
	std::vector<uint8_t> px;
	if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) &&
		SUCCEEDED(mem ? mmedia::wic_decoder(f, *mem, &dec) : f->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec)) &&
		SUCCEEDED(dec->GetFrame(0, &frame)) && SUCCEEDED(f->CreateFormatConverter(&conv)) &&
		SUCCEEDED(conv->Initialize(frame, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) &&
		SUCCEEDED(conv->GetSize(&w, &h)) && w && h)
	{
		px.resize(size_t(w) * h * 4);
		ok = SUCCEEDED(conv->CopyPixels(nullptr, w * 4, UINT(px.size()), px.data()));
	}
	if (conv) conv->Release();
	if (frame) frame->Release();
	if (dec) dec->Release();
	if (f) f->Release();
	if (SUCCEEDED(co))
		CoUninitialize();
	if (!ok)
		return logf("tourney: a WINNER! image could not be read"), false;
	D3D11_TEXTURE2D_DESC td{};
	td.Width = w, td.Height = h, td.MipLevels = 1, td.ArraySize = 1, td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	td.SampleDesc.Count = 1, td.Usage = D3D11_USAGE_DEFAULT, td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	D3D11_SUBRESOURCE_DATA sd{ px.data(), w * 4, 0 };
	ID3D11Texture2D *tex = nullptr;
	if (FAILED(g_ov.dev->CreateTexture2D(&td, &sd, &tex)))
		return false;
	g_ov.dev->CreateShaderResourceView(tex, nullptr, &g_winner_srv);
	tex->Release();
	logf("tourney: WINNER! image %ux%u loaded", w, h);
	return g_winner_srv != nullptr;
}
// Two layers (2026-11-23, author: the chests play IN FRONT of the artwork): `under` = the artwork, WINNER! text, name and
// stats over a black base, drawn under the game's UI by underlay.hpp (the chest movie then draws on top); `over` = the
// black fades that must cover the game's screens (Congratulations before the artwork, the menu at the end) and the
// (A) Continue guide, drawn at Present. Without the underlay both go on top as before.
// the game's button guide look (dark disc, coloured ring and letter, light label), right-aligned at the bottom right;
// items drawn right to left. Used by the WINNER! screen's (A) Continue and the tournament bracket.
struct GuideItem { const char *button, *label; };
void draw_guide(ImDrawList *dl, const ImVec2 &ds, std::initializer_list<GuideItem> items, float alpha)
{
	if (alpha <= 0)
		return;
	ImFont *bold = g_bold ? g_bold : ImGui::GetFont(), *reg = g_regular ? g_regular : bold;
	auto A = [](float a) { return int(std::clamp(a, 0.0f, 1.0f) * 255); };
	const float k = ds.y / 1080.0f, gs = 30 * k, gy = ds.y - 60 * k, rr = gs * 0.6f;
	float right = ds.x - 60 * k;
	std::vector<GuideItem> v(items);
	for (auto it = v.rbegin(); it != v.rend(); ++it)
	{
		const bool b = std::strcmp(it->button, "B") == 0, y = std::strcmp(it->button, "Y") == 0; // Y: the pad's yellow
		const ImU32 ring = b ? IM_COL32(200, 50, 45, A(alpha)) : y ? IM_COL32(215, 165, 35, A(alpha)) : IM_COL32(70, 175, 55, A(alpha));
		const ImU32 letter = b ? IM_COL32(235, 70, 60, A(alpha)) : y ? IM_COL32(245, 195, 60, A(alpha)) : IM_COL32(95, 200, 70, A(alpha));
		const ImVec2 csz = reg->CalcTextSizeA(gs, FLT_MAX, 0, it->label);
		const float cx = right - csz.x, bx = cx - rr - 12 * k;
		dl->AddCircleFilled(ImVec2(bx, gy), rr, IM_COL32(12, 14, 12, A(alpha)), 40);
		dl->AddCircle(ImVec2(bx, gy), rr - 1.0f * k, ring, 40, 2.2f * k);
		const ImVec2 asz = bold->CalcTextSizeA(gs * 0.82f, FLT_MAX, 0, it->button);
		dl->AddText(bold, gs * 0.82f, ImVec2(bx - asz.x * 0.5f, gy - asz.y * 0.5f), letter, it->button);
		dl->AddText(reg, gs, ImVec2(cx + 1.5f * k, gy - csz.y * 0.5f + 1.5f * k), IM_COL32(0, 0, 0, A(alpha * 0.6f)), it->label);
		dl->AddText(reg, gs, ImVec2(cx, gy - csz.y * 0.5f), IM_COL32(235, 235, 235, A(alpha)), it->label);
		right = bx - rr - 40 * k;
	}
}

// ---- v2.0 W6 step 4: the secret boss's loading screen (author 2026-12-06: mod-drawn, in the layout of Arcade's boss
// screens - reference: Heihachi boss screen.png). Files in t7ghost\machine\: machinea.png / .jpg (the
// author's artwork, 1920 x 1080; none yet -> a dark red placeholder), machineb.png (the black brush stroke the name and
// stage lines sit in - the author's cut-out, drawn slightly transparent as in the game), layout.txt (optional: positions in
// 1920 x 1080 pixels, as the WINNER! screen's). Timing: mode_secret.hpp screen_alpha.
ImFont *g_bold_italic = nullptr; // Arial Bold Italic (the boss screen's texts)
// name_size = the height of the letters' face in 1920 x 1080 pixels (the reference: HEIHACHI's face ~65 px)
struct BossLayout { float brush_x0 = 110, brush_y0 = 765, brush_x1 = 1920, brush_y1 = 1045, brush_alpha = 0.88f, name_x = 955, name_y = 878, name_size = 65,
	stage_x = 950, stage_y = 962, stage_size = 34; }; // (stage_y: 948 -> 962, author 2026-12-06: a little lower)
BossLayout g_boss_layout;
ID3D11ShaderResourceView *g_machinea_srv = nullptr, *g_boss_brush_srv = nullptr;
// the name in the game's own metal letters (author 2026-12-06: the Character Select font): the Character Select name
// picture (920 x 112, face rows 30..79) made by W5's name-picture code (nametitle.hpp, letters cut from the game's own
// pictures - csf::art_letters; letters it lacks, the digits here, are drawn to match). Made once on a thread of its own
// (it reads the game's paks); until it is ready the name is drawn in Arial Bold Italic.
ID3D11ShaderResourceView *g_boss_name_srv = nullptr;
std::atomic<int> g_boss_name_state{ 0 }; // 0 = not started, 1 = being made, 2 = pixels ready, 3 = texture made, 4 = failed
std::vector<uint8_t> g_boss_name_px;     // BGRA 920 x 112 (written by the thread before state 2)
void boss_name_kick()
{
	int want = 0;
	if (!g_boss_name_state.compare_exchange_strong(want, 1))
		return;
	std::thread([] {
		const std::string n = secret::screen_name();
		const std::u32string u(n.begin(), n.end());
		std::vector<uint8_t> sel, bl, br;
		std::string drawn;
		bool ok = false;
		{
			std::lock_guard aw(csf::g_artwork_mx);
			ok = nmpic::compose(csf::art_letters(), u, sel, bl, br, &drawn) && sel.size() == size_t(nmpic::kSelW) * nmpic::kSelH * 4;
		}
		if (ok)
			g_boss_name_px = std::move(sel);
		logf("secret: machine screen name picture %s (%zu letters drawn to match)", ok ? "made" : "FAILED - Arial instead", drawn.size());
		g_boss_name_state = ok ? 2 : 4;
	}).detach();
}
void boss_name_texture()
{
	if (g_boss_name_state != 2)
		return;
	D3D11_TEXTURE2D_DESC td{};
	td.Width = nmpic::kSelW, td.Height = nmpic::kSelH, td.MipLevels = 1, td.ArraySize = 1, td.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	td.SampleDesc.Count = 1, td.Usage = D3D11_USAGE_DEFAULT, td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	D3D11_SUBRESOURCE_DATA sd{ g_boss_name_px.data(), UINT(nmpic::kSelW * 4), 0 };
	ID3D11Texture2D *tex = nullptr;
	if (SUCCEEDED(g_ov.dev->CreateTexture2D(&td, &sd, &tex)))
		g_ov.dev->CreateShaderResourceView(tex, nullptr, &g_boss_name_srv), tex->Release();
	g_boss_name_state = g_boss_name_srv ? 3 : 4;
}
void boss_screen_load()
{
	static bool tried = false;
	if (tried)
		return;
	tried = true;
	const std::wstring dir = g_dir + L"machine\\";
	// the pictures: from machine_media.pak or a loose file (machine_media.hpp, 2026-12-23)
	for (const wchar_t *ext : { L".png", L".jpg", L".jpeg" })
		if (std::vector<uint8_t> b; !g_machinea_srv && mmedia::read(L"machinea" + std::wstring(ext), b))
			load_png(L"", g_machinea_srv, &b);
	if (std::vector<uint8_t> b; mmedia::read(L"machineb.png", b))
		load_png(L"", g_boss_brush_srv, &b);
	BossLayout l;
	std::ifstream f(dir + L"layout.txt");
	for (std::string line; std::getline(f, line);)
	{
		const size_t eq = line.find('=');
		if (line.empty() || line[0] == ';' || eq == std::string::npos)
			continue;
		std::string k = line.substr(0, eq);
		k.erase(std::remove_if(k.begin(), k.end(), ::isspace), k.end());
		const float v = float(std::atof(line.c_str() + eq + 1));
		float *const fields[] = { &l.brush_x0, &l.brush_y0, &l.brush_x1, &l.brush_y1, &l.brush_alpha, &l.name_x, &l.name_y, &l.name_size, &l.stage_x, &l.stage_y, &l.stage_size };
		const char *const names[] = { "brush_x0", "brush_y0", "brush_x1", "brush_y1", "brush_alpha", "name_x", "name_y", "name_size", "stage_x", "stage_y", "stage_size" };
		for (size_t i = 0; i < std::size(names); ++i)
			if (k == names[i])
				*fields[i] = v;
	}
	g_boss_layout = l;
	logf("secret: machine screen files - artwork %s, brush %s", g_machinea_srv ? "yes" : "none (placeholder)", g_boss_brush_srv ? "yes" : "MISSING");
}
void boss_screen_draw(ImDrawList *dl, float under, float a, float black)
{
	boss_screen_load();
	boss_name_kick();
	boss_name_texture();
	if (under > 0) // the dip to black over the game before the screen
		dl->AddRectFilled(ImVec2(0, 0), ImGui::GetIO().DisplaySize, IM_COL32(0, 0, 0, int(std::clamp(under, 0.0f, 1.0f) * 255)));
	if (a <= 0) // before the screen / past its dip: only the black
	{
		if (black > 0)
			dl->AddRectFilled(ImVec2(0, 0), ImGui::GetIO().DisplaySize, IM_COL32(0, 0, 0, int(std::clamp(black, 0.0f, 1.0f) * 255)));
		return;
	}
	const ImVec2 ds = ImGui::GetIO().DisplaySize;
	const float k = ds.y / 1080.0f, kx = ds.x / 1920.0f;
	auto A = [](float v) { return int(std::clamp(v, 0.0f, 1.0f) * 255); };
	dl->AddRectFilled(ImVec2(0, 0), ds, IM_COL32(0, 0, 0, A(a)));
	if (g_machinea_srv)
		dl->AddImage(ImTextureRef(reinterpret_cast<ImTextureID>(g_machinea_srv)), ImVec2(0, 0), ds, ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, A(a)));
	else // placeholder until the artwork exists: a dark crimson glow from the top
	{
		dl->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(ds.x, ds.y * 0.75f), IM_COL32(70, 6, 10, A(a)), IM_COL32(70, 6, 10, A(a)), IM_COL32(18, 2, 4, A(a)), IM_COL32(18, 2, 4, A(a)));
		dl->AddRectFilledMultiColor(ImVec2(0, ds.y * 0.75f), ds, IM_COL32(18, 2, 4, A(a)), IM_COL32(18, 2, 4, A(a)), IM_COL32(0, 0, 0, A(a)), IM_COL32(0, 0, 0, A(a)));
	}
	const BossLayout &L = g_boss_layout;
	if (g_boss_brush_srv) // the brush PNG's stroke spans x 30..1375, y 235..546 of its 1376 x 752 picture
	{
		const float sx = (L.brush_x1 - L.brush_x0) / (1375.0f - 30.0f), sy = (L.brush_y1 - L.brush_y0) / (546.0f - 235.0f);
		const float x0 = L.brush_x0 - 30 * sx, y0 = L.brush_y0 - 235 * sy;
		dl->AddImage(ImTextureRef(reinterpret_cast<ImTextureID>(g_boss_brush_srv)), ImVec2(x0 * kx, y0 * k), ImVec2((x0 + 1376 * sx) * kx, (y0 + 752 * sy) * k),
			ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, A(a * L.brush_alpha)));
	}
	ImFont *f = g_bold_italic ? g_bold_italic : g_bold ? g_bold : ImGui::GetFont();
	const std::string name = secret::screen_name(), stage = secret::screen_stage();
	if (g_boss_name_srv) // the game's metal letters: face rows 30..79 of the picture -> name_size px, centred on name_x / name_y
	{
		const float s = L.name_size / 50.0f * k, w = nmpic::kSelW * s, h = nmpic::kSelH * s;
		const ImVec2 p0(L.name_x * kx - w * 0.5f, L.name_y * k - 54.5f * s);
		dl->AddImage(ImTextureRef(reinterpret_cast<ImTextureID>(g_boss_name_srv)), p0, ImVec2(p0.x + w, p0.y + h), ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, A(a)));
	}
	else // (until the picture is ready) metal look - a dark outline, a light upper half and a darker lower half
	{
		const float px = L.name_size * 1.4f * k;
		const ImVec2 sz = f->CalcTextSizeA(px, FLT_MAX, 0, name.c_str());
		const ImVec2 at(std::floor(L.name_x * kx - sz.x * 0.5f), std::floor(L.name_y * k - sz.y * 0.5f));
		const float o = 3.0f * k;
		for (const ImVec2 d : { ImVec2(-o, 0), ImVec2(o, 0), ImVec2(0, -o), ImVec2(0, o), ImVec2(o, o) })
			dl->AddText(f, px, ImVec2(at.x + d.x, at.y + d.y), IM_COL32(10, 12, 14, A(a * 0.9f)), name.c_str());
		const float mid = at.y + sz.y * 0.52f;
		dl->PushClipRect(ImVec2(0, 0), ImVec2(ds.x, mid), true);
		dl->AddText(f, px, at, IM_COL32(236, 240, 240, A(a)), name.c_str());
		dl->PopClipRect();
		dl->PushClipRect(ImVec2(0, mid), ds, true);
		dl->AddText(f, px, at, IM_COL32(150, 162, 164, A(a)), name.c_str());
		dl->PopClipRect();
	}
	{
		const float px = L.stage_size * k;
		const ImVec2 sz = f->CalcTextSizeA(px, FLT_MAX, 0, stage.c_str());
		const ImVec2 at(std::floor(L.stage_x * kx - sz.x * 0.5f), std::floor(L.stage_y * k - sz.y * 0.5f));
		dl->AddText(f, px, ImVec2(at.x + 2 * k, at.y + 2 * k), IM_COL32(0, 0, 0, A(a * 0.8f)), stage.c_str());
		dl->AddText(f, px, at, IM_COL32(240, 240, 240, A(a)), stage.c_str());
	}
	if (black > 0) // the dip to black
		dl->AddRectFilled(ImVec2(0, 0), ds, IM_COL32(0, 0, 0, A(black)));
}

// ---- v2.0 W6 step 5 (2026-12-06): the boss fight's result screen (mode_secret_result.hpp has the sequence). The artwork
// (machine\machined.png / machinec.png), the message in the game's metal letters (the title letters, as the boss name;
// author: all caps), the chest rows (the game's own Rainbow chest pictures, closed _1 / open _3, read from the player's
// pakchunk0 - never shipped). `under` = all of that, under the game's UI (the chest movie and the reward notice play in
// front); `over` = the black fades and the (A) Continue guide.
ID3D11ShaderResourceView *g_res_art_srv[2] = {}; // 0 lose, 1 win
ID3D11ShaderResourceView *g_chest_srv[2] = {};   // 0 closed, 1 open
struct MetalLine { int w = 0, h = 0; std::vector<uint8_t> px; ID3D11ShaderResourceView *srv = nullptr; };
std::vector<std::vector<MetalLine>> g_res_lines; // per message (secret::kMsgCount), 1-2 lines; written by the thread
std::vector<uint8_t> g_chest_px[2];
std::atomic<int> g_res_state{ 0 }; // 0 not started, 1 being made, 2 pixels ready, 3 textures made
constexpr int kMetalScale = 2;     // the letters' 30 px face drawn at 60 px in the picture
void boss_result_kick()
{
	int want = 0;
	if (!g_res_state.compare_exchange_strong(want, 1))
		return;
	std::thread([] {
		std::vector<std::vector<MetalLine>> lines(secret::kMsgCount);
		std::vector<uint8_t> chest[2];
		int made = 0;
		{
			std::lock_guard aw(csf::g_artwork_mx);
			for (int m = 0; m < secret::kMsgCount; ++m)
				for (const std::string &t : secret::msg_lines(m))
				{
					sttitle::Img cv;
					int c0 = 0, c1 = -1;
					const std::u32string u(t.begin(), t.end());
					MetalLine L;
					if (sttitle::compose_canvas(csf::art_letters(), u, cv, c0, c1))
					{
						const int pad = 8 * kMetalScale;
						L.w = (c1 - c0 + 1) * kMetalScale + pad * 2, L.h = sttitle::kH * kMetalScale;
						nmpic::to_bgra(nmpic::place(cv, c0, c1, L.w, L.h, float(pad), float(sttitle::kFaceTop * kMetalScale), float(sttitle::kFaceTop),
							float(kMetalScale), float(kMetalScale)), L.px);
						++made;
					}
					lines[m].push_back(std::move(L));
				}
			const std::map<std::string, csf::PakFile> &ix = csf::vanilla_ui();
			for (int i = 0; i < 2; ++i)
			{
				const std::string rel = std::string("ui_common/flash/sw_ui_result_lightning/tresurebox_rainbow_") + (i ? "3" : "1") + ".uasset";
				std::vector<uint8_t> f;
				sttitle::Img im;
				if (auto it = ix.find(rel); it != ix.end() && csf::read_pak_file(it->second, f) && sttitle::decode(f, 360, 348, im))
				{
					chest[i].resize(size_t(im.w) * im.h * 4);
					for (size_t p = 0; p < size_t(im.w) * im.h; ++p)
					{
						const float *s = &im.p[p * 4];
						chest[i][p * 4 + 0] = uint8_t(s[2]), chest[i][p * 4 + 1] = uint8_t(s[1]), chest[i][p * 4 + 2] = uint8_t(s[0]), chest[i][p * 4 + 3] = uint8_t(s[3]);
					}
				}
			}
		}
		g_res_lines = std::move(lines);
		g_chest_px[0] = std::move(chest[0]), g_chest_px[1] = std::move(chest[1]);
		logf("secret: result screen pictures - %d message lines in metal letters, chests %s / %s", made, g_chest_px[0].empty() ? "MISSING" : "closed",
			g_chest_px[1].empty() ? "MISSING" : "open");
		g_res_state = 2;
	}).detach();
}
ID3D11ShaderResourceView *bgra_texture(int w, int h, const std::vector<uint8_t> &px)
{
	if (w <= 0 || h <= 0 || px.size() != size_t(w) * h * 4)
		return nullptr;
	D3D11_TEXTURE2D_DESC td{};
	td.Width = UINT(w), td.Height = UINT(h), td.MipLevels = 1, td.ArraySize = 1, td.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	td.SampleDesc.Count = 1, td.Usage = D3D11_USAGE_DEFAULT, td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	D3D11_SUBRESOURCE_DATA sd{ px.data(), UINT(w * 4), 0 };
	ID3D11Texture2D *tex = nullptr;
	ID3D11ShaderResourceView *srv = nullptr;
	if (SUCCEEDED(g_ov.dev->CreateTexture2D(&td, &sd, &tex)))
		g_ov.dev->CreateShaderResourceView(tex, nullptr, &srv), tex->Release();
	return srv;
}
void boss_result_load()
{
	static bool tried = false;
	if (!tried)
	{
		tried = true;
		for (int i = 0; i < 2; ++i) // from machine_media.pak or a loose file (machine_media.hpp, 2026-12-23)
			for (const wchar_t *ext : { L".png", L".jpg", L".jpeg" })
				if (std::vector<uint8_t> b; !g_res_art_srv[i] && mmedia::read(std::wstring(i ? L"machined" : L"machinec") + ext, b))
					load_png(L"", g_res_art_srv[i], &b);
		logf("secret: result screen artwork - lose %s, win %s", g_res_art_srv[0] ? "yes" : "MISSING", g_res_art_srv[1] ? "yes" : "MISSING");
	}
	boss_result_kick();
	if (g_res_state == 2)
	{
		for (auto &m : g_res_lines)
			for (MetalLine &L : m)
				L.srv = bgra_texture(L.w, L.h, L.px), L.px.clear();
		for (int i = 0; i < 2; ++i)
			g_chest_srv[i] = bgra_texture(360, 348, g_chest_px[i]), g_chest_px[i].clear();
		g_res_state = 3;
	}
}
// one message, centred on cy (1080 space), letters' face = face px; Arial Bold Italic until the pictures are ready
void result_message(ImDrawList *dl, int m, float cy, float face, float a, float k, float kx, const ImVec2 &ds)
{
	if (a <= 0 || m < 0 || m >= secret::kMsgCount)
		return;
	const std::vector<std::string> text = secret::msg_lines(m);
	const float gap = face * 1.45f, top = cy - gap * (float(text.size()) - 1) * 0.5f;
	const int A = int(std::clamp(a, 0.0f, 1.0f) * 255);
	for (size_t i = 0; i < text.size(); ++i)
	{
		const float y = top + gap * float(i);
		const MetalLine *L = g_res_state == 3 && size_t(m) < g_res_lines.size() && i < g_res_lines[m].size() && g_res_lines[m][i].srv ? &g_res_lines[m][i] : nullptr;
		if (L)
		{
			// face rows kFaceTop*S .. (kFaceBot+1)*S of the picture -> face px on screen; widest line kept inside 1800 px
			float s = face / float(30 * kMetalScale) * k;
			if (L->w * s > 1800 * kx)
				s = 1800 * kx / L->w;
			const float w = L->w * s, h = L->h * s, mid = (sttitle::kFaceTop + 15) * kMetalScale * s;
			const ImVec2 p0(ds.x * 0.5f - w * 0.5f, y * k - mid);
			for (const ImVec2 d : { ImVec2(0, 4 * k), ImVec2(3 * k, 4 * k) }) // a soft drop shadow for the bright artwork
				dl->AddImage(ImTextureRef(reinterpret_cast<ImTextureID>(L->srv)), ImVec2(p0.x + d.x, p0.y + d.y), ImVec2(p0.x + w + d.x, p0.y + h + d.y),
					ImVec2(0, 0), ImVec2(1, 1), IM_COL32(0, 0, 0, A / 2));
			dl->AddImage(ImTextureRef(reinterpret_cast<ImTextureID>(L->srv)), p0, ImVec2(p0.x + w, p0.y + h), ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, A));
		}
		else
		{
			ImFont *f = g_bold_italic ? g_bold_italic : g_bold ? g_bold : ImGui::GetFont();
			const float px = face * 1.4f * k;
			const ImVec2 sz = f->CalcTextSizeA(px, FLT_MAX, 0, text[i].c_str());
			const ImVec2 at(std::floor((ds.x - sz.x) * 0.5f), std::floor(y * k - sz.y * 0.5f));
			dl->AddText(f, px, ImVec2(at.x + 3 * k, at.y + 3 * k), IM_COL32(0, 0, 0, A * 3 / 4), text[i].c_str());
			dl->AddText(f, px, at, IM_COL32(236, 240, 240, A), text[i].c_str());
		}
	}
}
void boss_result_draw(ImDrawList *under, ImDrawList *over)
{
	boss_result_load();
	const ImVec2 ds = ImGui::GetIO().DisplaySize;
	const float k = ds.y / 1080.0f, kx = ds.x / 1920.0f;
	const ULONGLONG now = GetTickCount64();
	const int st = secret::g_r;
	auto ramp = [now](ULONGLONG t0, float secs) { return t0 && now >= t0 ? std::clamp(float(now - t0) / (secs * 1000.0f), 0.0f, 1.0f) : 0.0f; };
	auto A = [](float v) { return int(std::clamp(v, 0.0f, 1.0f) * 255); };
	if (st == secret::kRBlackIn) // a CUT to black the moment the win pose ends (author 2026-12-06: the fade let the game's
	{                            // result window, fight money and stats show through); the artwork then fades in from it
		over->AddRectFilled(ImVec2(0, 0), ds, IM_COL32(0, 0, 0, 255));
		return;
	}
	if (st >= secret::kRLoad) // black while the next fight loads, then it lifts
	{
		const float b = st == secret::kRLift ? 1.0f - ramp(secret::g_r_lift, 0.5f) : 1.0f;
		over->AddRectFilled(ImVec2(0, 0), ds, IM_COL32(0, 0, 0, A(b)));
		return;
	}
	// the screen
	under->AddRectFilled(ImVec2(0, 0), ds, IM_COL32(0, 0, 0, 255));
	const bool won = secret::g_r_won;
	if (ID3D11ShaderResourceView *art = g_res_art_srv[won ? 1 : 0])
		under->AddImage(ImTextureRef(reinterpret_cast<ImTextureID>(art)), ImVec2(0, 0), ds);
	// the lower part darkened a little, so the chests stand out (it comes in with them)
	under->AddRectFilledMultiColor(ImVec2(0, ds.y * 0.45f), ds, IM_COL32(0, 0, 0, 0), IM_COL32(0, 0, 0, 0),
		IM_COL32(0, 0, 0, A(0.67f * ramp(secret::g_r_chests_t, 0.6f))), IM_COL32(0, 0, 0, A(0.67f * ramp(secret::g_r_chests_t, 0.6f)))); // with the chests
	// the message: fades in after the artwork's 5 s alone; a change = the old one out, 1 s with no text, the new one in
	const int msg = secret::g_r_msg, prev = secret::g_r_prev_msg;
	const float msg_y = 230, face = 46, fade = secret::kFade / 1000.0f;
	if (const ULONGLONG mt = secret::g_r_msg_t; mt)
	{
		result_message(under, prev, msg_y, face, 1.0f - ramp(mt, fade), k, kx, ds);
		result_message(under, msg, msg_y, face, ramp(mt + secret::kMsgIn, fade), k, kx, ds);
	}
	else
		result_message(under, msg, msg_y, face, ramp(secret::g_r_text_t, fade), k, kx, ds);
	const float chests_a = ramp(secret::g_r_chests_t, fade); // win: 3 s after the message; loss: with it
	// the chest rows: 5 a row, the newest row at the bottom; a new row slides the others up and fades in
	const int rows = secret::g_r_rows, opened = secret::g_r_opened;
	const float cw = 170, chh = cw * 348.0f / 360.0f, step_x = 205, row_h = chh + 12, bottom = 1000;
	const float slide = secret::g_r_rows_t ? 1.0f - ramp(secret::g_r_rows_t, secret::kSlide / 1000.0f) : 0.0f;
	const float e = 1.0f - slide * slide; // ease out
	static int last_opened = -1;
	static ULONGLONG pop_t = 0;
	if (last_opened >= 0 && opened > last_opened)
		pop_t = now;
	last_opened = opened;
	for (int r = 0; r < rows; ++r)
	{
		const bool newest = secret::g_r_rows_t && r == rows - 1;
		const float y1 = bottom - float(rows - 1 - r) * row_h + (newest ? 0.0f : (1.0f - e) * row_h);
		const float ra = (newest ? e : 1.0f) * chests_a;
		for (int c = 0; c < 5; ++c)
		{
			const int i = r * 5 + c;
			const bool open = i < opened;
			const float cx = 960 + (c - 2) * step_x;
			float s = 1.0f;
			if (open && i == opened - 1 && pop_t && now - pop_t < 400) // the chest just won: a little pop
				s = 1.0f + 0.12f * std::sin(float(now - pop_t) / 400.0f * 3.14159f);
			const ImVec2 p0((cx - cw * 0.5f * s) * kx, (y1 - chh * s) * k), p1((cx + cw * 0.5f * s) * kx, y1 * k);
			if (ID3D11ShaderResourceView *srv = g_chest_srv[open ? 1 : 0])
				under->AddImage(ImTextureRef(reinterpret_cast<ImTextureID>(srv)), p0, p1, ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, A(ra)));
			else
				under->AddRectFilled(p0, p1, open ? IM_COL32(200, 170, 60, A(ra)) : IM_COL32(80, 60, 120, A(ra)), 8 * k);
		}
	}
	// over: the black lifting off the screen, the (A) Continue guide, the black at the end
	if (st == secret::kRShow || st == secret::kRChest || st == secret::kRNotice || st == secret::kRAfter || st == secret::kRReady)
	{
		const float b = 1.0f - ramp(secret::g_r_reveal, 0.5f);
		if (b > 0)
			over->AddRectFilled(ImVec2(0, 0), ds, IM_COL32(0, 0, 0, A(b)));
	}
	if (st == secret::kRReady || st == secret::kROut)
		draw_guide(over, ds, { { "A", "Continue" } }, st == secret::kROut ? 1.0f - ramp(secret::g_r_out, 0.3f) : 1.0f);
	if (st == secret::kROut)
		over->AddRectFilled(ImVec2(0, 0), ds, IM_COL32(0, 0, 0, A(ramp(secret::g_r_out, 0.5f))));
}

void winner_draw(ImDrawList *under, ImDrawList *over)
{
	std::wstring path, text_path;
	std::string name, stats, tourneys;
	{
		std::lock_guard lk(tourney::g_winner_mx);
		path = tourney::g_winner_path, text_path = tourney::g_winner_text_path;
		name = tourney::g_winner_name, stats = tourney::g_winner_stats, tourneys = tourney::g_winner_tourneys;
	}
	if (path != g_winner_loaded)
	{
		g_winner_loaded = path;
		load_png(path, g_winner_srv);
		load_win_layout(path.substr(0, path.find_last_of(L"\\/") + 1));
	}
	if (text_path != g_winner_text_loaded)
		g_winner_text_loaded = text_path, load_png(text_path, g_winner_text_srv);
	using tourney::ramp;
	const float out = ramp(tourney::g_w_out, tourney::kOut);                     // the WINNER! screen to black
	const float reveal = ramp(tourney::g_w_reveal, tourney::kReveal); // after the background scene settled under the black
	const float black = ramp(tourney::g_w_black, tourney::kBlackIn) * (1.0f - reveal);
	const float art = ramp(tourney::g_w_art, tourney::kArtIn) * (1.0f - out);
	const float txt = ramp(tourney::g_w_text, tourney::kTextIn) * (1.0f - out);
	const float guide = chests::busy() || notices::g_showing || tourney::g_w_after ? 0.0f : (art >= 0.999f || (tourney::g_w_text && !tourney::g_w_out)) ? 1.0f - out : 0.0f;
	// over the game: black before the artwork starts (covers Congratulations), and the final fade (covers the menu)
	const float over_black = !tourney::g_w_art ? black : tourney::g_w_out ? std::min(black, out) : 0.0f;
	const ImVec2 ds = ImGui::GetIO().DisplaySize;
	const float k = ds.y / 1080.0f; // the artwork's pixels -> the screen
	ImDrawList *dl = under;
	auto A = [](float a) { return int(std::clamp(a, 0.0f, 1.0f) * 255); };
	dl->AddRectFilled(ImVec2(0, 0), ds, IM_COL32(0, 0, 0, A(black)));
	if (over != under && over_black > 0)
		over->AddRectFilled(ImVec2(0, 0), ds, IM_COL32(0, 0, 0, A(over_black)));
	if (g_winner_srv && art > 0)
		dl->AddImage(ImTextureRef(reinterpret_cast<ImTextureID>(g_winner_srv)), ImVec2(0, 0), ds, ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, A(art)));
	if (g_winner_text_srv && txt > 0)
		dl->AddImage(ImTextureRef(reinterpret_cast<ImTextureID>(g_winner_text_srv)), ImVec2(0, 0), ds, ImVec2(0, 0), ImVec2(1, 1), IM_COL32(255, 255, 255, A(txt)));
	ImFont *bold = g_bold ? g_bold : ImGui::GetFont(), *reg = g_regular ? g_regular : bold;
	auto text = [&](ImFont *font, const std::string &s, float x, float y, float size, uint32_t col, bool center, float a) {
		if (s.empty() || a <= 0)
			return;
		const float px = size * k;
		const ImVec2 sz = font->CalcTextSizeA(px, FLT_MAX, 0, s.c_str());
		const ImVec2 at(x * ds.x / 1920.0f - (center ? sz.x * 0.5f : 0), y * k - sz.y * 0.5f);
		// a 5 px black outer stroke (1080 space; author 2026-12-24, in place of the drop shadow): the text in black on rings of offsets out to the
		// stroke's width (each ring's steps under 1 px apart), then the text. The copies overlap: each is fainter during the fade so the stroke
		// as a whole follows the text's alpha
		const float r = 5.0f * k;
		const float each = 1.0f - std::pow(1.0f - std::clamp(a, 0.0f, 1.0f), 1.0f / 6.0f);
		const ImU32 black = IM_COL32(0, 0, 0, A(each));
		for (float rr = r; rr > 0.5f; rr -= std::max(1.0f, r / 3.0f))
		{
			const int steps = std::max(8, int(std::ceil(6.2832f * rr)));
			for (int i = 0; i < steps; ++i)
			{
				const float ang = 6.2832f * float(i) / float(steps);
				dl->AddText(font, px, ImVec2(at.x + rr * std::cos(ang), at.y + rr * std::sin(ang)), black, s.c_str());
			}
		}
		dl->AddText(font, px, at, (col & 0x00FFFFFF) | (ImU32(A(a)) << 24), s.c_str());
	};
	const WinLayout &L = g_win_layout;
	text(bold, name, L.name_x, L.name_y, L.name_size, L.name_col, L.name_center, txt);
	text(bold, stats, L.stats_x, L.stats_y, L.stats_size, L.stats_col, L.stats_center, txt);
	text(bold, tourneys, L.stats_x, L.tournaments_y, L.stats_size, L.stats_col, L.stats_center, txt);
	dl = over;
	const std::string hint = ttext::get("hint_continue");
	draw_guide(dl, ds, { { "A", hint.c_str() } }, guide); // the button guide, bottom right, in the game's own style
}

// A one-time Windows message box when the mod can't start (2026-10-21: a player saw no note and no F1
// panel, and the cause only showed in t7ghost.log). Its own thread, so neither the game nor the worker waits.
void warn_user(const wchar_t *text)
{
	CloseHandle(CreateThread(nullptr, 0, [](void *t) -> DWORD {
		MessageBoxW(nullptr, static_cast<const wchar_t *>(t), L"T7 Single Player Expansion",
			MB_OK | MB_ICONWARNING | MB_TOPMOST | MB_SETFOREGROUND);
		return 0;
	}, const_cast<wchar_t *>(text), 0, nullptr));
}

// the menu key also arrives as a window message: a second path next to the key state (deduplicated). (The
// "F1 dead after the first native menu" bug of 2026-10-19 was a row-array overrun in gbmenu.hpp.)
std::atomic<bool> g_menu_key_msg{ false };
int menu_vk(); // the menu key's virtual key (defined with g_menu_key below)
bool menu_mods_match(); // Ctrl / Shift / Alt exactly as the menu key wants (author 2026-11-20: Shift+F3 also opened on F3)

LRESULT CALLBACK overlay_wndproc(HWND h, UINT m, WPARAM w, LPARAM l)
{
	if ((m == WM_KEYDOWN || m == WM_SYSKEYDOWN) && !(l & (1 << 30)) && int(w) == menu_vk() && menu_mods_match())
		g_menu_key_msg = true;
#ifndef T7_PUBLIC
	// dev (2026-12-15, the purchase crash): the game quits (scene 12) on these two messages only - say when one comes in
	if (m == WM_SYSCOMMAND && (w & 0xFFF0) == SC_CLOSE)
		logf("window: SC_CLOSE");
	if (m == WM_CLOSE || (m == WM_SYSKEYDOWN && w == VK_F4))
	{
		logf("window: %s (foreground %d, alt %d, F4 %d, from %s)", m == WM_CLOSE ? "WM_CLOSE" : "Alt+F4", GetForegroundWindow() == h,
			GetAsyncKeyState(VK_MENU) < 0, GetAsyncKeyState(VK_F4) < 0, InSendMessage() ? "another thread / program" : "the queue");
		skins::valid_bytes();
	}
#endif
	if (g_menu_open)
	{
		ImGui_ImplWin32_WndProcHandler(h, m, w, l);
		// the panel has the mouse and keyboard while it is open
		if ((m >= WM_MOUSEFIRST && m <= WM_MOUSELAST) || (m >= WM_KEYFIRST && m <= WM_KEYLAST) || m == WM_INPUT)
			return m == WM_INPUT ? DefWindowProcW(h, m, w, l) : 0;
	}
	return CallWindowProcW(g_ov.old_wndproc, h, m, w, l);
}

std::wstring ini_path() { return g_dir + L"t7ghost.ini"; }

// [ui] menu_key: a key name with optional modifiers, e.g. F1, Insert, Ctrl+F1, Shift+Home, P
struct MenuKey { int vk = VK_F1; bool ctrl = false, shift = false, alt = false; std::string name = "F1"; } g_menu_key;
int menu_vk() { return g_menu_key.vk; }
bool menu_mods_match()
{
	const auto held = [](int vk) { return (GetKeyState(vk) & 0x8000) != 0; }; // the state as of this window message
	const MenuKey &k = g_menu_key;
	return held(VK_CONTROL) == k.ctrl && held(VK_SHIFT) == k.shift && held(VK_MENU) == k.alt;
}

void load_menu_key()
{
	wchar_t buf[64];
	GetPrivateProfileStringW(L"ui", L"menu_key", L"F1", buf, 64, ini_path().c_str());
	std::string s;
	for (const wchar_t *p = buf; *p; ++p)
		if (*p != L' ')
			s += char(toupper(char(*p)));
	MenuKey k;
	k.vk = 0;
	std::string name;
	size_t from = 0;
	while (from <= s.size())
	{
		const size_t plus = s.find('+', from);
		const std::string t = s.substr(from, plus == std::string::npos ? std::string::npos : plus - from);
		from = plus == std::string::npos ? s.size() + 1 : plus + 1;
		if (t == "CTRL" || t == "CONTROL") { k.ctrl = true; name += "Ctrl+"; continue; }
		if (t == "SHIFT") { k.shift = true; name += "Shift+"; continue; }
		if (t == "ALT") { k.alt = true; name += "Alt+"; continue; }
		static const std::pair<const char *, int> named[] = { { "INSERT", VK_INSERT }, { "INS", VK_INSERT }, { "HOME", VK_HOME },
			{ "END", VK_END }, { "DELETE", VK_DELETE }, { "DEL", VK_DELETE }, { "PAGEUP", VK_PRIOR }, { "PGUP", VK_PRIOR },
			{ "PAGEDOWN", VK_NEXT }, { "PGDN", VK_NEXT }, { "PAUSE", VK_PAUSE }, { "SCROLLLOCK", VK_SCROLL }, { "TAB", VK_TAB },
			{ "BACKSPACE", VK_BACK }, { "TILDE", VK_OEM_3 }, { "`", VK_OEM_3 } };
		for (const auto &[n, vk] : named)
			if (t == n)
				k.vk = vk;
		if (!k.vk && t.size() >= 2 && t[0] == 'F' && isdigit((unsigned char)t[1]))
		{
			const int f = atoi(t.c_str() + 1);
			if (f >= 1 && f <= 24)
				k.vk = VK_F1 + f - 1;
		}
		if (!k.vk && t.size() > 6 && t.rfind("NUMPAD", 0) == 0 && isdigit((unsigned char)t[6]))
			k.vk = VK_NUMPAD0 + (t[6] - '0');
		if (!k.vk && t.size() == 1 && isalnum((unsigned char)t[0]))
			k.vk = t[0]; // 'A'-'Z', '0'-'9' are their own virtual-key codes
		name += t;
	}
	if (!k.vk)
	{
		logf("overlay: menu_key '%s' not understood, using F1", s.c_str());
		k = MenuKey{};
	}
	else
		k.name = name;
	g_menu_key = k;
}

// the menu key newly pressed (with exactly its modifiers held) while the game is in front
bool menu_key_pressed()
{
	static bool was = false;
	const auto held = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };
	const MenuKey &k = g_menu_key;
	const bool now = held(k.vk) && held(VK_CONTROL) == k.ctrl && held(VK_SHIFT) == k.shift && held(VK_MENU) == k.alt;
	const bool fired = now && !was;
	was = now;
	return fired && game_focused();
}

void ini_set(const wchar_t *sec, const wchar_t *key, const std::wstring &val)
{
	WritePrivateProfileStringW(sec, key, val.c_str(), ini_path().c_str());
}

// Menu key binding from the panel (v1.4 item 5, 2026-11-20): "Change" arms a capture; the worker thread takes the next key
// load_menu_key understands (with Ctrl / Shift / Alt as held), writes [ui] menu_key and reloads it. Esc cancels.
std::atomic<bool> g_key_capture{ false };
std::atomic<int> g_key_release_vk{ 0 }; // the key just bound: no menu toggle until it is released
std::string key_ini_name(int vk)
{
	if (vk >= VK_F1 && vk <= VK_F24)
		return "F" + std::to_string(vk - VK_F1 + 1);
	if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9'))
		return std::string(1, char(vk));
	if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9)
		return "NUMPAD" + std::to_string(vk - VK_NUMPAD0);
	static const std::pair<int, const char *> named[] = { { VK_INSERT, "INSERT" }, { VK_HOME, "HOME" }, { VK_END, "END" },
		{ VK_DELETE, "DELETE" }, { VK_PRIOR, "PAGEUP" }, { VK_NEXT, "PAGEDOWN" }, { VK_PAUSE, "PAUSE" }, { VK_SCROLL, "SCROLLLOCK" },
		{ VK_TAB, "TAB" }, { VK_BACK, "BACKSPACE" }, { VK_OEM_3, "TILDE" } };
	for (const auto &[v, n] : named)
		if (v == vk)
			return n;
	return {};
}
void key_capture_tick()
{
	if (!g_key_capture)
		return;
	static bool down[256] = {};
	static bool primed = false;
	const auto held = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };
	if (!primed) // keys already down when the capture starts (the mouse click, the old key) don't count
	{
		for (int vk = 1; vk < 256; ++vk)
			down[vk] = held(vk);
		primed = true;
		return;
	}
	for (int vk = 1; vk < 256; ++vk)
	{
		const bool now = held(vk), fresh = now && !down[vk];
		down[vk] = now;
		if (!fresh || !game_focused())
			continue;
		if (vk == VK_ESCAPE)
		{
			g_key_capture = false, primed = false;
			logf("overlay: menu key change cancelled");
			return;
		}
		const std::string n = key_ini_name(vk);
		if (n.empty())
			continue; // modifiers, mouse buttons, keys the ini cannot name
		std::string full;
		if (held(VK_CONTROL)) full += "Ctrl+";
		if (held(VK_SHIFT)) full += "Shift+";
		if (held(VK_MENU)) full += "Alt+";
		full += n;
		ini_set(L"ui", L"menu_key", std::wstring(full.begin(), full.end()));
		load_menu_key();
		g_key_release_vk = vk;
		g_key_capture = false, primed = false;
		logf("overlay: menu key set to %s", g_menu_key.name.c_str());
		return;
	}
}

void load_profile_choices()
{
	g_ov.choices.clear();
	g_ov.chosen.clear();
	// the shipped profiles, then the add-ons' (v2.0 W5 5.2; the same list load_brain builds - addons::merge_index)
	std::vector<addons::IndexRow> shipped;
	std::ifstream idx(g_dir + L"profiles/index.txt");
	int cid, frames;
	std::string name;
	while (idx >> cid >> name >> frames)
		shipped.push_back({ cid, name, frames, {} });
	for (const auto &[c, rows] : addons::merge_index(shipped, addons::ghost_files().profiles))
	{
		auto &v = g_ov.choices[c];
		v = { "merged", "hybrid" };
		for (const addons::IndexRow &r : rows)
			v.push_back(r.name);
	}
	for (auto &[cid, v] : g_ov.choices)
	{
		wchar_t cur[64];
		GetPrivateProfileStringW(L"profiles", (L"c" + std::to_wstring(cid)).c_str(), L"merged", cur, 64, ini_path().c_str());
		std::string c;
		for (const wchar_t *p = cur; *p; ++p)
			c += char(*p);
		const auto it = std::find(v.begin(), v.end(), c);
		g_ov.chosen[cid] = it == v.end() ? 0 : int(it - v.begin());
	}
}

void overlay_release_rtv()
{
	if (g_ov.rtv)
		g_ov.rtv->Release(), g_ov.rtv = nullptr;
}

bool overlay_init(IDXGISwapChain *sc)
{
	if (FAILED(sc->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void **>(&g_ov.dev))))
		return false;
	g_ov.dev->GetImmediateContext(&g_ov.ctx);
	DXGI_SWAP_CHAIN_DESC d{};
	sc->GetDesc(&d);
	g_ov.hwnd = d.OutputWindow;
	ImGui::CreateContext();
	ImGuiIO &io = ImGui::GetIO();
	io.IniFilename = nullptr; // no imgui.ini next to the game
	io.LogFilename = nullptr;
	io.Fonts->AddFontDefault(); // stays the panel's font
	{ // a bold font for the Ghost Tournament's WINNER! screen texts (Windows' own Arial Bold; none -> the default)
		wchar_t win[MAX_PATH] = {};
		GetWindowsDirectoryW(win, MAX_PATH);
		char path[MAX_PATH * 2] = {};
		WideCharToMultiByte(CP_UTF8, 0, (std::wstring(win) + L"\\Fonts\\arialbd.ttf").c_str(), -1, path, sizeof path, nullptr, nullptr);
		if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES)
			g_bold = io.Fonts->AddFontFromFileTTF(path, 32.0f);
		WideCharToMultiByte(CP_UTF8, 0, (std::wstring(win) + L"\\Fonts\\arialbi.ttf").c_str(), -1, path, sizeof path, nullptr, nullptr);
		if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) // v2.0 W6: the secret boss screen's texts
			g_bold_italic = io.Fonts->AddFontFromFileTTF(path, 64.0f);
		WideCharToMultiByte(CP_UTF8, 0, (std::wstring(win) + L"\\Fonts\\arial.ttf").c_str(), -1, path, sizeof path, nullptr, nullptr);
		if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES)
			g_regular = io.Fonts->AddFontFromFileTTF(path, 32.0f);
	}
	ImGui::StyleColorsDark();
	ImGuiStyle &st = ImGui::GetStyle();
	st.WindowRounding = 6, st.FrameRounding = 4, st.GrabRounding = 4;
	st.Colors[ImGuiCol_SliderGrab] = ImVec4(0.92f, 0.35f, 0.25f, 1.0f);
	st.Colors[ImGuiCol_SliderGrabActive] = ImVec4(1.0f, 0.45f, 0.30f, 1.0f);
	st.Colors[ImGuiCol_CheckMark] = ImVec4(0.95f, 0.40f, 0.28f, 1.0f);
	if (!ImGui_ImplWin32_Init(g_ov.hwnd) || !ImGui_ImplDX11_Init(g_ov.dev, g_ov.ctx))
		return false;
	g_ov.old_wndproc = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(g_ov.hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&overlay_wndproc)));
	load_profile_choices();
	g_ov.hint_until = GetTickCount64() + 10000;
	logf("overlay: ready (menu key %s)", g_menu_key.name.c_str());
	gbt::g_frames = true; // the Ghost Battle rename may scan now (gbtext.hpp tick)
	return true;
}

// an option's explanation: dimmed, wrapped to the panel width
void help(const char *text)
{
	ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
	ImGui::TextWrapped("%s", text);
	ImGui::PopStyleColor();
}

// one labelled setting row: slider (or checkbox) + explanation underneath; returns true if changed
bool setting_slider(const char *label, int &v, int lo, int hi, const char *fmt, const char *text)
{
	const bool changed = ImGui::SliderInt(label, &v, lo, hi, fmt, ImGuiSliderFlags_AlwaysClamp);
	help(text);
	ImGui::Spacing();
	return changed;
}

void overlay_panel()
{
	ghost::Brain *b = g_brain;
	if (!b)
		return;
	ghost::Settings &c = b->cfg;
	const float sc = std::clamp(ImGui::GetIO().DisplaySize.y / 800.0f, 1.0f, 3.0f);
	ImGui::GetStyle().FontScaleMain = sc;
#ifdef T7_TESTER
	const float top = 60 * sc; // below the testers' box (tester_build.hpp), which stays over everything at the top left
#else
	const float top = 30 * sc;
#endif
	ImGui::SetNextWindowPos(ImVec2(30 * sc, top), ImGuiCond_FirstUseEver);
	// 2026-12-21 (author: wide rows ran off the panel, it could not be resized): the player can resize it (drag an edge / the corner),
	// from a little narrower than before to almost the whole screen; it starts at the old width and the screen's height
	const float max_h = std::max(200.0f, ImGui::GetIO().DisplaySize.y - top - 30 * sc);
	const float max_w = std::max(560 * sc, ImGui::GetIO().DisplaySize.x - 60 * sc);
	ImGui::SetNextWindowSize(ImVec2(560 * sc, max_h), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSizeConstraints(ImVec2(420 * sc, 200 * sc), ImVec2(max_w, max_h));
	bool open = true;
	char title[256];
#ifdef T7_TESTER
	snprintf(title, sizeof title, "%s###t7panel", tester::title(g_menu_key.name).c_str());
#else
	snprintf(title, sizeof title, "T7 Single Player Expansion  v" T7_VERSION_STR "   (%s to close)###t7panel", g_menu_key.name.c_str());
#endif
	ImGui::Begin(title, &open, ImGuiWindowFlags_NoCollapse);
	if (!open)
		g_menu_open = false;

	// status
	const int ai_idx = g_ai_idx;
	int32_t aic = -1;
	if (ai_idx >= 0)
		t7::rd(t7::exe_base() + (ai_idx ? t7::kLiveP2 : t7::kLiveP1) + 0xDC, aic);
#ifdef T7_TESTER
	ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
	ImGui::TextWrapped("%s", tester::grey_line().c_str());
	ImGui::PopStyleColor();
#endif
	// 2026-12-25: the master switch is off for this game start - every section greyed and closed, only the Menu Key and the
	// switch itself (the last rows) work
	const bool spe_off = g_spe_off;
	auto section = [spe_off](const char *label) {
		if (!spe_off)
			return ImGui::CollapsingHeader(label);
		ImGui::BeginDisabled();
		ImGui::SetNextItemOpen(false, ImGuiCond_Always);
		ImGui::CollapsingHeader(label);
		ImGui::EndDisabled();
		return false;
	};
	if (spe_off)
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.75f, 0.3f, 1)),
		ImGui::TextWrapped("Single Player Expansion is disabled. Tick the box at the bottom and restart the game to turn it back on."),
		ImGui::PopStyleColor();
	else
		upd::draw_line(); // v2.0 task 5 (author 2026-12-24): the Update Checker's line, above the AI status
	if (spe_off)
		;
	else if (g_ai_active && b->has_profile(aic))
		ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.45f, 1), "AI ACTIVE (%s) - playing as %s", g_ai_mode, b->profile_label(aic).c_str());
	else
		ImGui::TextColored(ImVec4(0.95f, 0.75f, 0.3f, 1), "AI waiting: Practice (opponent = CPU on ULTRA HARD), Arcade or\nTreasure Battle, against a character with a profile");
	ImGui::Separator();
	ImGui::Spacing();

	auto save_int = [](const wchar_t *key, int v) { ini_set(L"ai", key, std::to_wstring(v)); };
	// three categories, each a dropdown (closed until opened; 2026-10-19, the panel had grown long)
	if (section("Ghost AI Settings"))
	{
		bool en = c.enabled;
		if (ImGui::Checkbox("AI enabled", &en))
			c.enabled = en, save_int(L"mod_enabled", en);
		ImGui::TextDisabled("replaces the CPU offline (never online): Practice at Ultra Hard, and");
		bool ar = c.arcade, tr = c.treasure;
		if (ImGui::Checkbox("Arcade Battle", &ar))
			c.arcade = ar, save_int(L"arcade", ar);
		ImGui::SameLine(200 * sc);
		if (ImGui::Checkbox("Treasure Battle", &tr))
			c.treasure = tr, save_int(L"treasure_battle", tr);
		ImGui::TextDisabled("characters without a profile keep the game's own CPU");
		ImGui::Spacing();

		// Ghost AI Preset: a ready-made configuration locks the settings below; Custom Settings = your own
		{
			// v2.0 W5 5.8: the presets of the add-ons that are switched on follow the built-in ones
			const std::vector<addons::AiPreset> extra = addons::ai_presets();
			const int nb = int(std::size(ghost::kAiPresetNames));
			std::vector<const char *> names(ghost::kAiPresetNames, ghost::kAiPresetNames + nb);
			for (const addons::AiPreset &e : extra)
				names.push_back(e.name.c_str());
			int p = c.ai_preset == ghost::kAiPresetAddon ? 3 : std::clamp(c.ai_preset, 0, nb - 1);
			if (c.ai_preset == ghost::kAiPresetAddon)
				for (int i = 0; i < int(extra.size()); ++i)
					if (_stricmp(extra[i].name.c_str(), c.ai_preset_name) == 0)
						p = nb + i;
			ImGui::SetNextItemWidth(300 * sc);
			if (ImGui::Combo("Ghost AI Preset", &p, names.data(), int(names.size())))
			{
				if (p >= nb)
				{
					save_int(L"ai_preset", 3); // what a build without the add-on falls back to: Challenging
					ini_set(L"ai", L"ai_preset_addon", addons::widen(extra[p - nb].name));
				}
				else
				{
					save_int(L"ai_preset", p);
					WritePrivateProfileStringW(L"ai", L"ai_preset_addon", nullptr, (g_dir + L"t7ghost.ini").c_str());
				}
				ai_preset_lost(true);
				read_ai_values(c); // custom values from the ini, then the preset on top
			}
			if (p >= nb)
			{
				const addons::AiPreset &e = extra[p - nb];
				help(("From the add-on \"" + e.pack + "\"." + (e.description.empty() ? "" : " " + e.description)).c_str());
			}
			else
			{
			static const char *ph[] = {
				"Your own settings below.",
				"The Ghosts play almost purely like the recorded players: human reaction time, no input reading, the players' own guarding, punishing, throw breaks and combos. Note: although Basic aims to stay true to the learned player data, a Ghost may play easier than the real player, simply because there may not be enough recorded data to truly capture their playstyle.",
				"A step up: faster reactions, some input reading, better guarding and punishing, full combos.",
				"Quick reactions, frequent input reading, strong guarding and punishing, full combos.",
				"Fast reactions, very frequent input reading, perfect guards, strong punishing and full combos.",
				"Ridiculously difficult: very fast reactions, reads every move, perfect guards, punishes and throw breaks, adapts to you fully." };
			help(ph[p]);
			}
			if (const std::string lost = ai_preset_lost(); !lost.empty())
			{
				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.6f, 0.2f, 1));
				ImGui::TextWrapped("The preset \"%s\" is no longer installed (its add-on was removed or unticked): Challenging is used.", lost.c_str());
				ImGui::PopStyleColor();
			}
		}
		ImGui::BeginDisabled(c.ai_preset != 0);

		int v = c.reaction_frames;
		if (setting_slider("Reaction time", v, 0, 30, "%d frames", "frames before it reacts to you (60 = 1 s). 13-15 = strong human"))
			c.reaction_frames = v, save_int(L"reaction_frames", v);
		v = c.input_read_chance;
		if (setting_slider("Input read (cheat)", v, 0, 100, "%d %%", "chance per move that it knows your move the instant you press it. 0 = fair"))
			c.input_read_chance = v, save_int(L"input_read_chance", v);
		v = c.guard_skill;
		if (setting_slider("Guard skill", v, 0, 100, "%d %%", "how often attacks it sees are guarded correctly"))
			c.guard_skill = v, save_int(L"guard_skill", v);
		v = c.decision_skill;
		if (setting_slider("Decision skill", v, 0, 100, "%d %%", "How much the Ghosts favour attacks that are statistically proven to land more often than ones that whiffed or got counter-hit."))
			c.decision_skill = v, save_int(L"decision_skill", v);
		v = c.adapt;
		if (setting_slider("Adapt to you", v, 0, 100, "%d %%", "how strongly it adapts to YOUR habits (remembered per character you use)"))
			c.adapt = v, save_int(L"adapt", v);
		v = c.throw_break;
		const char *tfmt = v == 0 ? "player's own rate" : v == 1 ? "never" : "%d %%";
		if (setting_slider("Throw breaks", v, 0, 100, tfmt, "0 = the real player's own break rate, 1 = never, 2-100 = chance"))
			c.throw_break = v, save_int(L"throw_break_chance", v);
		v = c.punish_skill;
		if (setting_slider("Punishment Proficiency", v, 0, 100, "%d %%", "0% = the Ghost punishes with the real player's own punishers and timing. 1-100% = the chance that a punish is perfect: the best punish for that opening (-10, -13, -15, lows, whiffs), on the first possible frame, never delayed or too slow. Moves that are -22 or worse on block are always punished perfectly (from 20%). Characters without recorded punishes keep the player's own."))
			c.punish_skill = v, save_int(L"punish_proficiency", v);
		{
			static const char *styles[] = { "Player's own combo habits", "Finish combos when appropriate", "Always finish combos" };
			int cs = std::clamp(c.combo_style, 0, 2);
			ImGui::SetNextItemWidth(300 * sc);
			if (ImGui::Combo("Combos", &cs, styles, 3))
				c.combo_style = cs, save_int(L"combo_style", cs);
			help(cs == 0 ? "After a launch the Ghost continues with the recorded player's own combos, drops and all."
				: cs == 1 ? "After a launch the Ghost plays a full combo route for that launcher. It stops early when a hit doesn't connect or a wall is close (no unwanted wall splat), and the player's own habits take over. Launchers without a route use the player's own habits."
				: "After a launch the Ghost plays a full combo route for that launcher to the end, whatever happens. Launchers without a route use the player's own habits.");
		}
		ImGui::Spacing();

		// wall awareness: switch + what the AI currently thinks about walls
		bool wa = c.wall_awareness;
		if (ImGui::Checkbox("Wall awareness", &wa))
			c.wall_awareness = wa, save_int(L"wall_awareness", wa);
		{
			const auto &w = b->wall_info;
			static const char *names[] = { "off", "no walls on this stage", "not concerned about walls",
				"back to the wall - getting out", "cornered - defensive, looking for a throw", "you're at the wall - pressing",
				"back to the wall, you're far - approaching safely" };
			static const ImVec4 cols[] = { ImVec4(0.6f, 0.6f, 0.6f, 1), ImVec4(0.6f, 0.6f, 0.6f, 1), ImVec4(0.75f, 0.85f, 0.75f, 1),
				ImVec4(0.95f, 0.75f, 0.3f, 1), ImVec4(0.95f, 0.45f, 0.3f, 1), ImVec4(0.45f, 0.75f, 1.0f, 1), ImVec4(0.85f, 0.85f, 0.45f, 1) };
			const int st = std::clamp(w.state, 0, 6);
			ImGui::SameLine(200 * sc);
			ImGui::TextColored(cols[st], "%s", names[st]);
			static const char *types[] = { "wall", "balcony", "breakable wall" };
			help("Tick to let the location of nearby walls influence the Ghost's behaviors. Ghosts will sidestep away from walls, defend near corners, pressure you against walls. With its back to the wall but you 3.25 m or more away, a Ghost approaches safely: it plays mostly as normal, dashes forward and sidesteps off the wall now and then, and rarely backdashes.");
			if (w.state >= ghost::Brain::kWsCalm)
			{
				char mine[48] = "-", yours[48] = "-";
				if (w.my_back >= 0 && w.my_back < 1e8f)
					snprintf(mine, sizeof mine, "%.1f m (%s)", w.my_back / 1000.0f, types[std::clamp(w.my_type, 0, 2)]);
				if (w.opp_back >= 0 && w.opp_back < 1e8f)
					snprintf(yours, sizeof yours, "%.1f m (%s)", w.opp_back / 1000.0f, types[std::clamp(w.opp_type, 0, 2)]);
				ImGui::TextDisabled("behind it: %s   behind you: %s   between you: %.2f m   %s", mine, yours, w.dist / 1000.0f, w.level);
			}
		}
		// timer awareness (author 2026-11-16): switch + what the AI currently thinks about the clock
		bool ta = c.timer_awareness;
		if (ImGui::Checkbox("Timer awareness", &ta))
			c.timer_awareness = ta, save_int(L"timer_awareness", ta);
		{
			const auto &t = b->time_info;
			static const char *names[] = { "off", "not concerned about the timer", "behind on life - pressing", "ahead on life - holding the lead",
				"last seconds - the wall comes first" };
			static const ImVec4 cols[] = { ImVec4(0.6f, 0.6f, 0.6f, 1), ImVec4(0.75f, 0.85f, 0.75f, 1), ImVec4(0.45f, 0.75f, 1.0f, 1),
				ImVec4(0.95f, 0.75f, 0.3f, 1), ImVec4(0.6f, 0.6f, 0.6f, 1) };
			const int st = std::clamp(t.state, 0, 4);
			ImGui::SameLine(200 * sc);
			ImGui::TextColored(cols[st], "%s", names[st]);
			help("Tick to let the round timer influence the Ghost's behaviors. In the last 9 seconds of a round, a Ghost behind on life pressures you to take the lead back (quick strikes, lows, throws, moves that are plus on block); a Ghost ahead on life holds its lead (backdashes, guards, attacks far less). Wall awareness comes first: with its back to the wall, cornered, or pressing you at a wall, the Ghost plays the wall.");
		}
		ImGui::EndDisabled();
		// v2.0 W5 5.8: Custom Settings -> a preset add-on (!ADD-ONs\<name>\presets.txt) to keep or to share
		if (c.ai_preset == 0)
		{
			static char pname[addc::kPresetNameMax + 1] = "";
			static std::string pmsg;
			static bool pok = false;
			ImGui::Spacing();
			ImGui::SetNextItemWidth(220 * sc);
			ImGui::InputTextWithHint("##presetname", "a name for the preset", pname, sizeof pname);
			ImGui::SameLine();
			if (ImGui::Button("Save as a preset add-on"))
			{
				addc::Preset e;
				e.name = pname;
				e.reaction = c.reaction_frames, e.read = c.input_read_chance, e.guard = c.guard_skill, e.decision = c.decision_skill;
				e.adapt = c.adapt, e.throw_break = c.throw_break, e.punish = c.punish_skill, e.combo = c.combo_style;
				e.walls = c.wall_awareness, e.timers = c.timer_awareness;
				pok = addons::export_preset(e, pmsg);
				if (pok)
					pname[0] = 0;
			}
			help("Saves the settings above as a Ghost AI preset of your own: an add-on in the !ADD-ONs folder with one small text file "
				"(presets.txt). It appears in the Ghost AI Preset list, and you can share the folder with other players.");
			if (!pmsg.empty())
			{
				ImGui::PushStyleColor(ImGuiCol_Text, pok ? ImGui::GetStyle().Colors[ImGuiCol_TextDisabled] : ImVec4(1.0f, 0.25f, 0.25f, 1));
				ImGui::TextWrapped("%s", pmsg.c_str());
				ImGui::PopStyleColor();
			}
		}
		// the habit files (opponent_*.txt): moved here from the bottom row (author 2026-12-25), the last row of this section
		ImGui::Spacing();
		const bool armed = GetTickCount64() < g_ov.forget_armed;
		if (ImGui::Button(armed ? "Click again to forget you" : "Forget my habits"))
		{
			if (armed)
				g_forget_habits = true, g_ov.forget_armed = 0;
			else
				g_ov.forget_armed = GetTickCount64() + 4000;
		}
		help("The Ghosts learn your habits while you fight them. Click twice to make them forget everything they learned about you.");
		ImGui::Spacing();
	}

	// Ghost Battle Mode (Treasure Battle reworked)
#ifndef T7_PUBLIC
	if (section("Combo recording (dev)"))
	{
		if (ImGui::Button(g_rec.f && g_rec.combo ? "Stop combo recording" : "Start combo recording"))
			g_combo_toggle = true;
		ImGui::SameLine();
		ImGui::TextDisabled("Practice: demonstrate combos -> t7ghost/combos (also Ctrl+F12)");
		ImGui::Spacing();
	}
#endif
	if (section("Ghost Battle Mode Settings"))
	{
		auto save_gb = [](const wchar_t *key, int v) { ini_set(L"ghost_battle", key, std::to_wstring(v)); };
		bool g = c.ghost_battle, rs = c.gb_random_stage, go = c.gb_ghost_opponents;
		bool sb = c.gb_sp_boss, st = c.gb_sp_turbo, sg = c.gb_sp_heist, s4 = c.gb_sp_double, s6 = c.gb_sp_juggle;
		bool rp = c.gb_random_player, em = c.gb_end_menu, rn = c.gb_rename, hc = c.gb_hide_chests, sk = c.gb_skip_chest_anim, su = c.gb_skip_unlock_popups, ur = c.gb_unranked;
		const auto row = [&](const char *label, bool &v, bool &field, const wchar_t *key, const char *text) {
			if (ImGui::Checkbox(label, &v))
				field = v, save_gb(key, v);
			help(text);
		};
		row("Enable Ghost Battle Mode", g, c.ghost_battle, L"enabled", "Converts Treasure Battle into Ghost Battle - round counts affected by your Game Options, Random Stages every new match, and more.");
		ImGui::BeginDisabled(!c.ghost_battle);
		row("Random stage", rs, c.gb_random_stage, L"random_stage", "A new random stage every match (the game normally keeps one stage for five fights).");
		row("Only enable Ghost AI Characters", go, c.gb_ghost_opponents, L"ghost_opponents", "Only queue characters that have Ghost data. Characters without Ghost data will never appear with this option ticked.");
		{
			static const char *cos[] = { "Default Treasure Battle CPU Costumes", "1P Costumes Only", "1P, 2P, 3P, 4P Costumes Only",
				"1P-4P and Preset Costumes", "1P-4P, Preset, and Player Customizations", "1P-4P and Player Customizations",
				"Player's Own Customizations Only", "Random" };
			int v = std::clamp(c.gb_costumes, 0, 7);
			ImGui::SetNextItemWidth(300 * sc);
			if (ImGui::Combo("Costumes", &v, cos, 8))
				c.gb_costumes = v, save_gb(L"costumes", v);
			help(v == 0 ? "Opponents wear the outfits Treasure Battle gives its CPU opponents (the ranked ghosts' customized outfits)."
				: v == 1 ? "Every opponent wears the character's default 1P costume."
				: v == 2 ? "Every opponent wears a random one of the character's 1P, 2P, 3P and 4P costumes (3P and 4P only for the characters that have them)."
				: v == 3 ? "Every opponent wears a random one of the character's 1P-4P costumes or Preset costumes."
				: v == 4 ? "Every opponent wears a random one of the character's 1P-4P costumes, Preset costumes or your own customizations (the ones you saved in Customization)."
				: v == 5 ? "Every opponent wears a random one of the character's 1P-4P costumes or your own customizations (the ones you saved in Customization)."
				: v == 6 ? "Every opponent wears one of your own customizations for that character. Characters you have none for wear a 1P-4P costume."
				: "Anything goes: Treasure Battle's CPU outfits, 1P-4P costumes, Preset costumes and your own customizations.");
			static const char *slots[] = { "Any", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10" };
			int s = std::clamp(c.gb_custom_slot, 0, 10);
			ImGui::BeginDisabled(v < 4);
			ImGui::SetNextItemWidth(300 * sc);
			if (ImGui::Combo("Customization slot to force on Ghosts", &s, slots, 11))
				c.gb_custom_slot = s, save_gb(L"custom_slot", s);
			help(s == 0 ? "Ghosts wear a random pick from any customization slot you have saved for their character."
				: "Ghosts wear your customization from this slot. Characters without one in this slot wear a 1P-4P costume instead.");
			ImGui::EndDisabled();
		}
		row("End-of-match menu", em, c.gb_end_menu, L"end_menu", "Tick to enable Ghost Battle's custom end of match menu options (choose the next opponent, rematch with same stage, rematch on new stage, etc)");
		row("Call it GHOST BATTLE", rn, c.gb_rename, L"rename", "The main menu calls the mode GHOST BATTLE instead of TREASURE BATTLE.");
		row("Hide treasure chests", hc, c.gb_hide_chests, L"hide_chests", "No treasure chest icons on the match HUD (the results screen still shows your rewards).");
		row("Skip treasure chest opening", sk, c.gb_skip_chest_anim, L"skip_chest_opening", "Skips the treasure chest opening animation on the results screen. The windows showing what you unlocked still appear.");
		row("Skip unlock popups", su, c.gb_skip_unlock_popups, L"skip_unlock_popups", "Skips the windows that show what you unlocked (customization items, money bags). You still get everything - only the windows are not shown.");
		row("Unranked battles", ur, c.gb_unranked, L"unranked", "Disables the ranking system in Ghost Battle mode matches.");
		row("Random player per ghost", rp, c.gb_random_player, L"random_player", "Tick to make it so every opponent you encounter is only based on ONE ghost profile. Ticking this option makes the opponents you encounter less intelligent overall, but more unique in playstyle (e.g. you may encounter two Paul opponents who play very differently). Recommended is unticked/disabled.");
		ImGui::TextUnformatted("Special fights (vanilla Treasure Battle encounters):");
		help("Tick a kind to allow it; unticked kinds become regular fights. All are off by default.");
		ImGui::Indent();
		row("Boss fights", sb, c.gb_sp_boss, L"special_boss", "Boss fights: Devil Kazumi and the special opponents (e.g. Akuma, Jin). Can surprise you after 'Next opponent' (the rematch options then lead to the opponent you picked), never after a rematch.");
		row("Turbo Battle", st, c.gb_sp_turbo, L"special_turbo", "Turbo Battle: a ranked ghost fight at a faster game speed.");
		row("Heist Battle", sg, c.gb_sp_heist, L"special_heist", "Heist Battle: one of Treasure Battle's special encounters, with its own opponent.");
		row("Double Damage Battle", s4, c.gb_sp_double, L"special_double_damage", "Double Damage Battle: a ranked ghost fight where every hit does double damage.");
		row("Aerial Juggle Battle", s6, c.gb_sp_juggle, L"special_aerial_juggle", "Aerial Juggle Battle: a ranked ghost fight where only juggles do damage.");
		ImGui::Unindent();
		ImGui::EndDisabled();
		if (gb::g_status[0])
			ImGui::TextDisabled("%s", gb::g_status);
		ImGui::Spacing();
	}

	if (g_choices_stale.exchange(false)) // v2.0 W5 5.2: a Ghost Data add-on came, went or was switched
		load_profile_choices();	if (!g_ov.choices.empty() && section("Ghost Imitation Settings"))
	{
		for (auto &[cid, opts] : g_ov.choices)
		{
			std::string label = opts.size() > 2 ? opts[2] : std::to_string(cid);
			label = label.substr(0, label.find('-'));
			int &sel = g_ov.chosen[cid];
			ImGui::SetNextItemWidth(260 * sc);
			if (ImGui::BeginCombo(label.c_str(), opts[sel].c_str()))
			{
				for (int i = 0; i < int(opts.size()); ++i)
					if (ImGui::Selectable(opts[i].c_str(), i == sel))
					{
						sel = i;
						const std::wstring w(opts[i].begin(), opts[i].end());
						ini_set(L"profiles", (L"c" + std::to_wstring(cid)).c_str(), w);
						g_reload_brain = true;
					}
				ImGui::EndCombo();
			}
		}
		ImGui::TextDisabled("who each character's Ghost imitates - merged = all recorded players as one;");
		ImGui::TextDisabled("hybrid = main player's style, others fill gaps; or one recorded player only");
		ImGui::Spacing();
	}

	// profiles per character
	// Game Modifiers: change the fighting itself (offline only; Health from the next round, the rest at once)
	if (section("Game Modifiers"))
	{
		auto save_mod = [](const wchar_t *key, bool v) { ini_set(L"modifiers", key, std::to_wstring(int(v))); };
		bool nr = c.mod_no_rage;
		if (ImGui::Checkbox("No Rage", &nr))
			c.mod_no_rage = nr, save_mod(L"no_rage", nr);
		help("Disable Rage damage, Rage Arts, and Rage Drives.");
		bool npc = c.mod_no_pc;
		if (ImGui::Checkbox("No Power Crush", &npc))
			c.mod_no_pc = npc, save_mod(L"no_power_crush", npc);
		help("Power Crush moves lose their armor and can be interrupted.");
		bool nsc = c.mod_no_screw;
		if (ImGui::Checkbox("No Screw", &nsc))
			c.mod_no_screw = nsc, save_mod(L"no_screw", nsc);
		help("Screw moves don't extend combos.");
		bool nwb = c.mod_no_wall_bound;
		if (ImGui::Checkbox("No Wall Bound", &nwb))
			c.mod_no_wall_bound = nwb, save_mod(L"no_wall_bound", nwb);
		help("Wall bound moves give a normal wall splat instead.");
		bool gm = wsnd::g_good_morning;
		if (ImGui::Checkbox("Good Morning", &gm))
			wsnd::g_good_morning = gm, save_mod(L"good_morning", gm);
		help("The announcer greets you at the Bandai Namco splash screen.");
		bool wu = warmup::g_on;
		if (ImGui::Checkbox("Warmup Animations", &wu))
			warmup::set_on(wu);
		help("Characters play a warmup animation at the start of certain rounds, similar to Tekken 3 and Tekken 8. Offline battles only.");
		bool wc = warmup::g_cam_on;
		if (ImGui::Checkbox("Warmup Cinematic Angles (online friendly)", &wc))
			warmup::set_cam_on(wc);
		help("New round start cameras to complement the Warmup Animations. They are similar to the round start angles in Tekken 8.");
		int hp = std::clamp(c.mod_health, 25, 500);
		ImGui::SetNextItemWidth(300 * sc);
		if (ImGui::SliderInt("Health", &hp, 25, 500, "%d%%"))
			c.mod_health = (hp + 2) / 5 * 5;
		if (ImGui::IsItemDeactivatedAfterEdit())
			ini_set(L"modifiers", L"health", std::to_wstring(c.mod_health));
		help("Both players' health bars, in percent of normal: 200% takes twice the damage to KO, 50% half. Ctrl+click to type a value.");
		int bd = std::clamp(c.mod_backdash, 1, 200);
		ImGui::SetNextItemWidth(300 * sc);
		if (ImGui::SliderInt("Backdash Distance", &bd, 1, 200, "%d%%"))
			c.mod_backdash = bd;
		if (ImGui::IsItemDeactivatedAfterEdit())
			ini_set(L"modifiers", L"backdash", std::to_wstring(c.mod_backdash));
		help("How far both players' default backdash (b,b) travels, in percent of normal. Takes effect immediately. Ctrl+click to type a value.");
		int ss = std::clamp(c.mod_sidestep, 1, 200);
		ImGui::SetNextItemWidth(300 * sc);
		if (ImGui::SliderInt("Sidestep Distance", &ss, 1, 200, "%d%%"))
			c.mod_sidestep = ss;
		if (ImGui::IsItemDeactivatedAfterEdit())
			ini_set(L"modifiers", L"sidestep", std::to_wstring(c.mod_sidestep));
		help("How far both players' sidesteps (tap up or down) and sidewalks (hold up or down) travel, in percent of normal. Takes effect immediately. Ctrl+click to type a value.");
		ImGui::TextDisabled("offline battles only; changes take effect at once (Health: from the next round)");
		ImGui::Spacing();
	}

	// HUD & Screen Modifiers (author 2026-11-16): the camera and HUD options, out of Game Modifiers
	if (section("HUD & Screen Modifiers"))
	{
		int cam = std::clamp(c.mod_camera, 1, 200);
		ImGui::SetNextItemWidth(300 * sc);
		if (ImGui::SliderInt("Camera Distance (online friendly)", &cam, 1, 200, "%d%%"))
			c.mod_camera = cam;
		if (ImGui::IsItemDeactivatedAfterEdit())
			ini_set(L"modifiers", L"camera", std::to_wstring(c.mod_camera));
		help("How far away the camera is from the characters. Ctrl+click to type a value.");
		bool camf = c.mod_camera_height_free;
		if (ImGui::Checkbox("Adjust camera height independently", &camf))
			c.mod_camera_height_free = camf, ini_set(L"modifiers", L"camera_height_free", std::to_wstring(int(camf)));
		if (c.mod_camera_height_free)
		{
			int camh = std::clamp(c.mod_camera_height, -100, 100);
			ImGui::SetNextItemWidth(300 * sc);
			if (ImGui::SliderInt("Camera Height Offset", &camh, -100, 100, "%+d cm"))
				c.mod_camera_height = camh;
			if (ImGui::IsItemDeactivatedAfterEdit())
				ini_set(L"modifiers", L"camera_height", std::to_wstring(c.mod_camera_height));
			help("Move the battle camera straight up or straight down.");
		}
		auto hud_slider = [&](const char *label, int &v, int lo, int hi, const char *fmt, const wchar_t *key, const char *tip) {
			int x = std::clamp(v, lo, hi);
			ImGui::SetNextItemWidth(300 * sc);
			if (ImGui::SliderInt(label, &x, lo, hi, fmt))
				v = x;
			if (ImGui::IsItemDeactivatedAfterEdit())
				ini_set(L"modifiers", key, std::to_wstring(v));
			help(tip);
		};
		hud_slider("Lifebar HUD X (online friendly)", c.mod_hud_x, -500, 500, "%+d", L"hud_x",
			"Move the lifebar HUD left / right. Ctrl+click to type a value.");
		hud_slider("Lifebar HUD Y (online friendly)", c.mod_hud_y, -500, 500, "%+d", L"hud_y",
			"Move the lifebar HUD up / down. Ctrl+click to type a value.");
		hud_slider("Lifebar HUD Size (online friendly)", c.mod_hud_scale, 50, 150, "%d%%", L"hud_scale",
			"Scale the size of the lifebar HUD. Ctrl+click to type a value.");
		// round messages (author 2026-11-16): the same as the lifebar sliders, for the SW_UI_GameMessage movie
		hud_slider("Round Messages X (online friendly)", c.mod_msg_x, -500, 500, "%+d", L"message_x",
			"Moves the round messages (e.g. Round 1, Ready? Fight!) left / right. Ctrl+click to type a value.");
		hud_slider("Round Messages Y (online friendly)", c.mod_msg_y, -500, 500, "%+d", L"message_y",
			"Moves the round messages (e.g. Round 1, Ready? Fight!) up / down. Ctrl+click to type a value.");
		hud_slider("Round Messages Size (online friendly)", c.mod_msg_scale, 50, 150, "%d%%", L"message_scale",
			"Scale the size of the round messages. Ctrl+click to type a value.");
		bool hm = warmup::g_hide_markers;
		if (ImGui::Checkbox("Hide P1/P2 Marker HUD (online friendly)", &hm))
			warmup::set_hide_markers(hm);
		help("Hides the \"P1/P2/You/CPU\" labels that appear next to characters at the start of a round.");
		// v2.0 (author 2026-12-13): the characters' own lifebar name pictures instead of usernames, and the Hide options
		// (hud_hide.hpp; all instant, every mode, online too)
		bool cn = hudhide::g_names;
		if (ImGui::Checkbox("Force Character Names over Usernames (Online Friendly)", &cn))
			hudhide::set_names(cn);
		help("Show the characters' names instead of your username/the opponent's username. Works offline and online.");
		const auto hide_row = [&](int g, const char *label, const char *tip) {
			bool v = hudhide::g_grp[g].on;
			if (ImGui::Checkbox(label, &v))
				hudhide::set_hide(g, v);
			help(tip);
		};
		hide_row(hudhide::kRanks, "Hide Ranks (Online Friendly)", "Hide the player ranks on the lifebar HUD.");
		hide_row(hudhide::kTitles, "Hide Title Plates (Online Friendly)", "Hide the players' title plates on the lifebar HUD.");
		hide_row(hudhide::kIcons, "Hide Account Icons (Online Friendly)", "Hide the players' account icons (e.g. Steam) on the lifebar HUD.");
		hide_row(hudhide::kWins, "Hide Win Counter (Online Friendly)", "Hide the \"Wins\" counter at the bottom left / right of the screen that shows each player's current win streak.");
		// v2.0 (author 2026-12-24): cohud.hpp
		bool co = cohud::g_on;
		if (ImGui::Checkbox("Draw characters in front of the HUD (Online Friendly)", &co)) // (author 2026-12-24: the label)
			cohud::set(co);
		help("Show characters in front of the lifebar HUD, similar to how Tekken 8 is presented.");
		ImGui::TextDisabled("every game mode, online too (only your screen changes)");
		ImGui::TextDisabled("changes take effect at once");
		ImGui::Spacing();
	}

	// Jukebox Infinity built in (v1.4 item 12, author 2026-11-22): one checkbox, applied at the next game start; an
	// orange line when the standalone is installed as well (which file can go)
	if (section(("Jukebox Infinity " + jbx::g_version + "###jukebox").c_str()))
	{
		bool je = jbx::g_setting;
		if (ImGui::Checkbox("Enable Jukebox Infinity", &je))
			jbx::g_setting = je, ini_set(L"jukebox", L"enabled", je ? L"1" : L"0");
		help("Enables the Jukebox Infinity mod, which allows you to customize music with a Jukebox mode on the main menu. "
			"Supports custom mp3, wav, and wem files dropped into the Jukebox Songs folder next to your game exe. "
			"Untick this box and restart the game to disable Jukebox Infinity, if you prefer to use an old music mod you already have installed.");
		if (jbx::g_setting != jbx::g_setting_at_start)
			ImGui::TextDisabled("takes effect the next time the game starts");
		if (!jbx::g_standalone.empty())
		{
			const std::string other = jbx::utf8(jbx::g_standalone), mine = jbx::utf8(jbx::g_self);
			const std::string msg = jbx::g_setting
				? "You have installed two versions of Jukebox Infinity. You can safely delete the standalone Jukebox Infinity " + other +
					" and use this version included in T7 Single Player Expansion's " + mine + " instead."
				: "Even though you have unticked 'Enable Jukebox Infinity', it is still active because you have two versions of Jukebox "
					"Infinity installed. You can safely delete the standalone version's " + other + " and use T7 Single Player Expansion's " + mine +
					" built-in version of Jukebox Infinity instead.";
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.6f, 0.2f, 1));
			ImGui::TextWrapped("%s", msg.c_str());
			ImGui::PopStyleColor();
		}
		ImGui::Spacing();
	}

	// Custom Stage Framework (v2.0 W4 step 4.1, author's design 2026-11-30 .. 12-03): every stage found in
	// Win64\Custom Stage Framework\ with its dropdown (Custom Slot / Replace <stage> / Disabled), its slot, the ~Mods
	// conflict warning; choices saved in t7ghost.ini [custom_stages] (csf::set_choice)
	if (section("Custom Stage Framework"))
	{
		// what it is, first (author 2026-12-24, all builds): 29 vanilla stages + the 14 Custom Slots (csf::kSlots) = 43
		ImGui::TextWrapped("%s", "Custom Stage Framework can convert any stage mod you download from the internet into a stage that gets its own "
			"custom slot on the Stage Select screen, extending the number of stages in Tekken 7 from 29 stages to 43 potential stages. "
			"Simply create a folder named after your stage with its .pak inside and a file called thumbnail.png or .jpg for the stage's "
			"thumbnail, in the directory "
			"TEKKEN 7\\TekkenGame\\Binaries\\Win64\\Custom Stage Framework. "
			"You can edit the music for custom stages in Jukebox Infinity mode.");
		ImGui::Spacing();
		std::vector<csf::Mod> mods;
		bool exists = false;
		{
			std::lock_guard lk(csf::g_mx);
			mods = csf::g_mods, exists = csf::g_root_exists;
		}
		const ImVec4 orange(1.0f, 0.6f, 0.2f, 1);
		if (csf::g_scanning)
			ImGui::TextDisabled("looking for stage mods...");
		else if (!exists)
			ImGui::TextWrapped("Put stage mods in a folder named \"Custom Stage Framework\" next to the game's exe "
				"(TEKKEN 7\\TekkenGame\\Binaries\\Win64\\Custom Stage Framework), one folder per stage, then press Rescan.");
		else if (mods.empty())
			ImGui::TextWrapped("No stage mods found in the Custom Stage Framework folder.");
		for (const csf::Mod &m : mods)
		{
			ImGui::PushID(csf::narrow(m.key).c_str());
			ImGui::Separator();
			ImGui::TextUnformatted(csf::narrow(m.name).c_str());
			if (m.level.empty())
			{
				ImGui::TextDisabled("not usable: %s", m.note.c_str());
				ImGui::PopID();
				continue;
			}
			const std::string replace = "Replace " + m.stage_name;
			const char *items[] = { "Custom Slot", replace.c_str(), "Disabled" };
			int cur = int(m.choice);
			ImGui::SetNextItemWidth(260);
			if (ImGui::Combo("##choice", &cur, items, 3))
				csf::set_choice(m.key, csf::Choice(cur));
			ImGui::SameLine();
			if (m.choice == csf::kCustomSlot && m.slot)
				ImGui::Text("Custom Slot %d", m.slot);
			else if (m.choice == csf::kCustomSlot && m.stage_id < 0) // v2.0c: said "14 in use" for this too (a player's report)
				ImGui::TextColored(orange, "no Custom Slot: the stage it replaces is unknown");
			else if (m.choice == csf::kCustomSlot)
				ImGui::TextColored(orange, "no free slot (14 in use)");
			else if (m.choice == csf::kReplace) // 4.5e (author 2026-12-05: default ticked, no explanation text)
			{
				bool show = m.show_name;
				if (ImGui::Checkbox("Show custom stage name", &show))
					csf::set_show_name(m.key, show);
			}
			ImGui::TextDisabled("made for %s (%s)", m.stage_name.c_str(), m.level.c_str());
			// 4.6 (author 2026-12-05): a Replace whose layout is not the stage's own is switched off online - red, right
			// under "made for"; nothing for Custom Slots (never online) or while the check has not run yet
			if (m.choice == csf::kReplace && (m.layout == stlay::kUnique || m.layout == stlay::kUnchecked))
			{
				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.25f, 0.25f, 1));
				ImGui::TextWrapped("%s", m.layout == stlay::kUnique ? "DISABLED ONLINE: This stage has a unique layout."
					: "DISABLED ONLINE: This stage's layout could not be checked for online compatibility.");
				ImGui::PopStyleColor();
			}

			for (const std::wstring &a : m.addons)
				ImGui::TextDisabled("+ add-on: %s", csf::narrow(a.substr(a.find_last_of(L"\\/") + 1)).c_str());
			if (!m.warning.empty())
				ImGui::TextColored(orange, "%s", m.warning.c_str());
			for (const std::wstring &c : m.mods_conflicts)
			{
				ImGui::PushStyleColor(ImGuiCol_Text, orange);
				ImGui::TextWrapped("%s in your ~Mods folder also replaces %s. While it is there, %s shows that mod instead of the "
					"vanilla stage. Remove it from ~Mods to use this stage through Custom Stage Framework.",
					csf::narrow(c).c_str(), m.stage_name.c_str(), m.stage_name.c_str());
				ImGui::PopStyleColor();
			}
			if (!m.note.empty())
				ImGui::TextDisabled("%s", m.note.c_str());
			ImGui::PopID();
		}
		ImGui::Separator();
		if (ImGui::SmallButton("Rescan"))
			csf::start_scan();
		help("Looks for stage mods in the Custom Stage Framework folder again (after adding or removing one).");

		ImGui::Spacing();
	}

	// Debug Settings (author 2026-11-16 as "Testing Hotkeys", renamed 2026-12-13): the warmup test keys and the pose tools,
	// both off by default; since 2026-12-13 also Ghost Battle's "Native look end-of-match menu" (both builds)
	if (section("Debug Settings"))
	{
		{
			// v2.0 task 5 (author 2026-12-24): the Update Checker on / off (both builds; ini [updates] check, default on)
			bool uc = upd::g_enabled.load();
			if (ImGui::Checkbox("Check for updates", &uc))
			{
				upd::g_enabled = uc, ini_set(L"updates", L"check", uc ? L"1" : L"0");
				if (uc && upd::g_state.load() == upd::kIdle) // switched on after a start with it off: check now
					std::thread([] { upd::check(); }).detach();
			}
			help("Once per game start the mod asks GitHub whether a newer release of T7 Single Player Expansion exists (one anonymous HTTPS request; "
				"nothing about you or your game is sent) and shows the answer at the top of this panel. Untick to make no request "
				"and hide the line.");
		}
		if (t7p::present() || t7p::g_menu_answer.load() >= 0)
		{
			// v2.0 (author 2026-12-24): T7 Plus side by side - its Clean Main Menu is answered "off" (both builds; shown only with
			// T7 Plus; ini [t7plus] full_main_menu, default on)
			bool fm = t7p::g_full_menu.load();
			if (ImGui::Checkbox("Full main menu with T7 Plus", &fm))
				t7p::g_full_menu = fm, ini_set(L"t7plus", L"full_main_menu", fm ? L"1" : L"0");
			help("T7 Plus is running next to T7 Single Player Expansion. Its Clean Main Menu removes the main menu's Offline entry, the home of this mod's "
				"modes. While this is ticked, the mod answers T7 Plus that its Clean Main Menu setting is off; T7 Plus's settings file is "
				"not changed. Untick to let T7 Plus's own setting count (with its clean menu the mod's Offline modes cannot be reached). "
				"Applies from the next game start.");
			ImGui::TextDisabled("T7 Plus found: side by side (%d shared game functions)", coex::g_inside_n.load() + coex::g_outside_n.load());
		}
		{
			bool nm = c.gb_native_menu;
			if (ImGui::Checkbox("Native look end-of-match menu", &nm))
				c.gb_native_menu = nm, ini_set(L"ghost_battle", L"native_menu", nm ? L"1" : L"0");
			help("Show the end-of-match menu inside the game's own result window. Untick to use the overlay menu instead.");
		}
		{
			// 2026-12-14 (author): the save guard's backups on / off (savesafe.hpp; both builds)
			bool sb = savesafe::g_backups_on.load();
			if (ImGui::Checkbox("Enable Save Backups", &sb))
				savesafe::g_backups_on = sb, ini_set(L"saves", L"backups", sb ? L"1" : L"0");
			help("Each time the game reads your save files (when you leave the title screen), the mod copies them into "
				"t7ghost\\save_backups - only when they changed: your profile (the last 10 copies) and your customizations (the "
				"last 2 of each). While you play, your profile is also copied the first time the game saves it after 20 "
				"minutes have passed since its last copy (save_backups\\...\\during_play, the last 5). Untick to stop making "
				"copies; the copies already made stay. Either way, the game is never allowed to write a save file before it "
				"has read it.");
		}
#ifndef T7_PUBLIC
		// ---- Newest test settings (newest first)
		// 2026-12-27: v2.0c Update Checker button (GitHub releases page instead of TekkenMods)
		{
			bool v = upd::g_dev_newer.load();
			if (ImGui::Checkbox("Show the update button (test)", &v))
				upd::g_dev_newer = v;
			help("Development only, not saved. On: the top line shows \"New update available\" with the \"Go to the download page\" "
				"button as if a newer release existed. Off: the real check's result.");
		}
		// 2026-12-22: Mokujin's unlock gate - off = the real unlock (progress.txt mokujin_unlocked), as the public build
		{
			bool v = moku::sel::g_dev_always.load();
			if (ImGui::Checkbox("Mokujin always unlocked (dev)", &v))
				moku::sel::g_dev_always = v;
			help("Development only, not saved. On: his cell and his Simple Select entry are there whatever the progress says. Off: only "
				"once Ghost Tournament reward 15 is won (progress.txt mokujin_unlocked = 1), as in the public build. Takes effect the next "
				"time Character Select / Simple Select opens.");
		}
		// 2026-12-22: Mokujin Yoshimitsu sword test - the chosen copy only from round 2 (a round-start switch every match)
		{
			bool v = moku::g_force_later.load();
			if (ImGui::Checkbox("Chosen copy from round 2 (test)", &v))
				moku::g_force_later = v;
			help("Development only, not saved. With \"Copy which\" set, round 1 stays random and every later round copies the chosen "
				"character - so the switch happens at a round start (the Yoshimitsu sword test, 2026-12-22).");
		}
		// 2026-12-20: W7 Mokujin research - a fighter plays another character's moveset, read from its own files, a new one every round
		{
			static const char *const kMoku[] = { "Off", "P1", "P2" };
			int v = moku::g_side.load() + 1;
			ImGui::SetNextItemWidth(260);
			if (ImGui::Combo("Mokujin moves (test)", &v, kMoku, 3))
				moku::g_side = v - 1;
			help("Development only, not saved. Offline fights: the chosen side plays a random character's moves (no bosses), read from that "
				"character's own files - a new one at every round's call. Its model, name and voice stay. The log names each pick (\"moku: P1 copies\").");
			// 2026-12-22: shown always - it also chooses what the REAL Mokujin (picked on his cell) copies (the Dragunov intro test)
			{
				// 2026-12-21: a chosen character (author: Eliza never came up by chance)
				const std::vector<int> &ids = moku::eligible_ids();
				int sel = 0;
				for (size_t i = 0; i < ids.size(); ++i)
					if (ids[i] == moku::g_force.load())
						sel = int(i) + 1;
				ImGui::SetNextItemWidth(260);
				if (ImGui::BeginCombo("Copy which (test)", sel ? moku::display_name(ids[sel - 1]) : "Random"))
				{
					if (ImGui::Selectable("Random", sel == 0))
						moku::g_force = -1;
					for (size_t i = 0; i < ids.size(); ++i)
						if (ImGui::Selectable(moku::display_name(ids[i]), sel == int(i) + 1))
							moku::g_force = ids[i], moku::g_next = true;
					ImGui::EndCombo();
				}
				help("Development only. What Mokujin (picked on his cell, or the test side above) copies: Random = a new random character at every round's call. A chosen character is copied at once and kept every round.");
				if (ImGui::Button("Another one now"))
					moku::g_next = true;
				help("Development only. Copies another random character at once (also in Practice).");
				bool fx = moku::g_fx.load();
				if (ImGui::Checkbox("Their effects too (probe)", &fx))
					moku::g_fx = fx;
				help("Development only (live probe). At every pick the side also gets the copied character's effect manager (charge / flash / aura / Rage Art effects, Kunimitsu's kunai). Flying missiles (Akuma, Eliza, Noctis, Geese) are spawned for the copied side whenever this panel's test is on.");
				{
					static const char *const kSk[] = { "Own (off)", "Copied whole (probe)", "Own + their weapon bones (probe)" };
					int sk = std::clamp(moku::skel::g_mode.load(), 0, 2);
					ImGui::SetNextItemWidth(260);
					if (ImGui::Combo("Skeleton (probe)", &sk, kSk, 3))
						moku::skel::g_mode = sk;
					help("Development only (live probe). The copied side's GAME skeleton. Copied whole = the copied character's (kunai / dagger reach; the model may follow its proportions). Own + their weapon bones = the fighter's own skeleton with only the copied character's weapon bones added (the look stays the fighter's own). Own = back to the fighter's own.");
				}
				bool wp = moku::wpn::g_on.load();
				if (ImGui::Checkbox("Their weapon pictures (probe)", &wp))
					moku::wpn::g_on = wp;
				help("Development only (live probe). Noctis: his six weapon pieces are added hidden and shown / hidden on the game's own weapon events. Kunimitsu (blades, also her mask), Yoshimitsu (sword), Negan (bat), Master Raven (sword) and Leroy (cane): their one piece is shown. Needs \"Skeleton\" = Own + their weapon bones, else the pieces stay at the body.");
				bool num = moku::idnum::g_on.load();
				if (ImGui::Checkbox("Their character number too (probe)", &num))
					moku::idnum::g_on = num;
				help("Development only (live probe). The copied side's game logic also gets the copied character's number (fighter +0xD8), for the game's own character code: Kunimitsu's kunai, Noctis's weapons ... The model, name and voice stay. Off = back to the fight's own number.");
				bool ev = moku::evlog::g_on.load();
				if (ImGui::Checkbox("Log the game's events (probe)", &ev))
					moku::evlog::g_on = ev;
				help("Development only (live probe). Writes every named event the game sends to the fighters (weapon items, thrown items, Noctis's weapons, Leroy's dog ...) into the log, for both sides.");
			}
		}
		// 2026-12-20: the machine's chests - 5 in 2.0; a future update switches on more (unlocks.hpp kMachineLive)
		{
			static const char *const kLive[] = { "5 (this version)", "10 (test: a future update)" };
			int v = std::clamp(unlk::g_dev_live.load() / 5 - 1, 0, 1);
			ImGui::SetNextItemWidth(260);
			if (ImGui::Combo("Machine chests (test)", &v, kLive, 2))
				unlk::g_dev_live = v == 0 ? 0 : (v + 1) * 5;
			help("Development only, not saved. How many of the machine's chests are switched on, as a future update would do it. 2.0 has 5 (Christie, Michelle, "
				"Miharu, Raven, Bruce). 10 = also the five planned for a later update (they open their windows, but the skins / characters are not built yet); "
				"her result screen then shows the second row at once. Back to 5: chests beyond 5 you were given stay "
				"owned but do not count.");
		}
		// 2026-12-20: W7 special skins, a skin's own idle (Bruce step 5): which of his two idles
		if (!skins::g_off)
		{
			static const char *const kIdle[] = { "stored (default)", "as seen in Tekken 6" };
			int v = skins::g_idle_other.load();
			ImGui::SetNextItemWidth(260);
			if (ImGui::Combo("Bruce's idle (test)", &v, kIdle, 2))
				skins::g_idle_other = v;
			help("Development only. Which of Bruce's two idle stances his stance plays (offline). \"Stored\" (the default, your pick) is the file as kept; "
				"Tekken 7 adds its own head turn toward the opponent. \"As seen in Tekken 6\" was recorded live there, with that game's head turn baked in. "
				"Takes effect within a frame, also mid-fight.");
		}
		// 2026-12-16: W7 special skins, semi-online
		if (!skins::g_off)
		{
			bool on = skins::g_online.load() != 0;
			if (ImGui::Checkbox("Special skins online (test)", &on))
				skins::set_online(on);
			help("Development only. Lets your own side wear a special skin in online matches. Only you see and hear it: the other player gets the "
				"normal character in the outfit saved with the slot. The game picks the intro and win pose; Michelle only speaks in the ones she has a line for. Change it "
				"in the main menu, and use it only in a Player Match with someone you know until it is tested. Off = the normal character online, as before.");
		}
		// 2026-12-16: W7 special skins, her own voice (the author's lines): only a status, there is nothing to switch
		if (!skins::g_off)
		{
			for (int k = 0; k < skins::kN; ++k)
			{
				const skins::Skin &s = skins::kSkins[k];
				const int b = skins::g_st[k].voice_bank;
				ImGui::TextDisabled("%s's voice: %s", s.name, !s.voice ? "none yet (the normal character's)" : b == 2 ? "loaded" : b == 1 ? "loading" : b == 3 ? "NOT loaded (the normal character's)" : "not loaded yet");
			}
			ImGui::TextDisabled("Special skin lines played: %d", skins::g_voice_lines.load());
		}
		// 2026-12-15: W7 special skins, step 5 (the unlock) + the main menu's unlock windows during a tournament
		if (!skins::g_off)
		{
			static const char *const kLock[] = { "by your rewards", "locked (test)", "unlocked (test)" };
			int v = skins::g_dev_lock.load();
			ImGui::SetNextItemWidth(260);
			if (ImGui::Combo("Special skins", &v, kLock, 3))
				skins::set_dev_lock(v);
			help("Development only. Locks or unlocks every special skin without changing your rewards. Takes effect on the main menu. Locked = not in "
				"the character's Full Body list, and outfits saved with it show the normal character (they are the skin again once it is unlocked).");
			for (int k = 0; k < skins::kN; ++k)
				ImGui::TextDisabled("%s (machine reward %d): %s now", skins::kSkins[k].name, skins::kSkins[k].reward, skins::g_st[k].unlocked ? "unlocked" : "locked");
		}
		if (ImGui::SmallButton("Pretend an unlock window is waiting"))
			notices::g_dev_wait = true;
		help("Development only. Press it during a Ghost Tournament: the window must not come up before the tournament is over, then it shows "
			"on the main menu. Nothing is unlocked.");
		ImGui::SameLine();
		ImGui::TextDisabled(notices::g_dev_wait ? "(waiting)" : "(none)");
		// 2026-12-15: W7 special skins, steps 3 + 4 (saving, fights): status only
		if (!skins::g_off)
		{
			for (int k = 0; k < skins::kN; ++k)
				ImGui::Text("%s outfits saved with %s: %s", skins::kSkins[k].base, skins::kSkins[k].name, skins::notes_text(k).c_str());
			ImGui::Text("Fight sides that wore a special skin this session: %d", skins::g_worn.load());
			if (skins::saves_copied())
				ImGui::Text("Copy of your save files: made and checked");
			else
				ImGui::TextColored(ImVec4(1.f, 0.6f, 0.3f, 1.f), "Copy of your save files: NOT made yet - don't save a special skin");
		}
		// 2026-12-15: the purchase / custom slot crash - the same test with and without the skins' code
		{
			bool so = skins::g_off_next;
			if (ImGui::Checkbox("Special skins: everything off (from the next start)", &so))
				skins::save_off(so);
			help("Development only. While ticked when the game starts, nothing of the special skins is active: none of their items in "
				"Player Customization and none of the code around it. For comparing a crash with and without them. Takes effect "
				"after restarting the game.");
			ImGui::SameLine();
			ImGui::TextDisabled(skins::g_off ? "(off now)" : "(on now)");
		}
		// 2026-12-14: the during-play profile copy without waiting the 20 minutes
		if (ImGui::SmallButton("Next profile save: copy it now (skip the 20 minutes)"))
			savesafe::g_play_t = savesafe::g_now() - savesafe::kPlayMs, logf("save guard: dev - the next profile save makes a during-play copy");
		help("Development only. The 20 minutes count as passed: the next time the game saves your profile (e.g. after changing an "
			"option), it is copied into save_backups\\...\\during_play - if it changed since its newest copy.");
		// 2026-12-14: the save guard's state (savesafe.hpp; both builds have the guard, this line is dev only)
		ImGui::Text("Save guard: %s - %s; reads %d, saves %d, BLOCKED %d, backups %d made / %d failed",
			savesafe::g_hooks_on.load() ? "on" : "OFF", savesafe::ready() ? "save data read" : "save data NOT read yet",
			savesafe::g_reads.load(), savesafe::g_writes.load(), savesafe::g_blocked.load(), savesafe::g_backups.load(), savesafe::g_backup_fail.load());
		help("Development only. The game's save files are never written before the game has read them (a write before that is blocked "
			"and logged), and copies of them are kept in t7ghost\\save_backups. Rewards, notices, the tournament prize and the dev "
			"previews wait until the save data was read.");
		ImGui::Separator();
		// dev (W7 Step B, author 2026-12-13): the reward counters, set to an EXACT number (e.g. 8 -> the next win gives
		// reward 9, again and again), the next reward played on the main menu, and a full reset
		{
			static int tset = -1;
			const int given = unlk::tourney_given();
			if (tset < 0)
				tset = given;
			ImGui::Text("Ghost Tournament rewards given: %d of %d%s", given, unlk::kTourneyMax,
				given < unlk::kTourneyMax ? (" - next: " + std::to_string(given + 1) + " (" + unlk::items_text(unlk::kTourney[given]) + ")").c_str() : " - all given (no chest)");
			ImGui::SetNextItemWidth(110);
			ImGui::InputInt("##tset", &tset);
			tset = std::clamp(tset, 0, unlk::kTourneyMax);
			ImGui::SameLine();
			if (ImGui::SmallButton("Set Ghost Tournament rewards given"))
				unlk::set_tourney(tset);
			help("Development only. Sets how many Ghost Tournament rewards you have, exactly (0-15): the counter, and the lifebar items of "
				"rewards 1 to that number owned (nothing else), Mokujin at 15. E.g. 8 = the next won tournament gives reward 9 - set 8 again to "
				"repeat it.");
			if (ImGui::SmallButton("Play the next Ghost Tournament reward now"))
				unlk::g_test = true;
			ImGui::SameLine();
			ImGui::TextDisabled(unlk::testing() ? "(running)" : "(on the main menu)");
			help("Development only. On the main menu: the chest and the unlock windows of the next reward, exactly as after a won Ghost "
				"Tournament - the reward is really given (the counter goes up by 1).");
			// W7 Step B4: the machine's rewards (her result screen's chests)
			static int mset = -1;
			const int mgiven = unlk::machine_given();
			if (mset < 0)
				mset = mgiven;
			const int mnext = unlk::machine_next();
			ImGui::Text("Machine rewards given: %d of %d%s", mgiven, unlk::machine_live(),
				mnext >= 0 ? (" - next: " + std::string(unlk::kMachine[mnext].key) + " (" + unlk::one_line(unlk::kMachine[mnext].text) + ")").c_str() : " - all given (no chest)");
			ImGui::TextDisabled("Owned: %s", modes::get_str("machine_owned").empty() ? "none" : modes::get_str("machine_owned").c_str());
			ImGui::SetNextItemWidth(110);
			ImGui::InputInt("##mset", &mset);
			mset = std::clamp(mset, 0, unlk::kMachineKnown);
			ImGui::SameLine();
			if (ImGui::SmallButton("Set machine rewards given"))
				unlk::set_machine(mset);
			help("Development only. You own exactly the first N of the machine's rewards in their order (Christie, Michelle, Miharu, Raven, Bruce; "
				"6-10 = a future update's: Wang, Angel, Forest Law, Jun, Alex) = the open chests on her result screen. E.g. 4 = her next defeat opens "
				"chest 5 (Bruce) - set 4 again to repeat it. \"Preview win screen\" (further down, with the machine's settings) shows the next chest "
				"and its window without saving.");
			if (ImGui::SmallButton("Reset all unlock progress"))
				unlk::set_tourney(0), unlk::set_machine(0), tset = 0, mset = 0;
			help("Development only. Ghost Tournament and machine rewards back to 0, every lifebar item locked, Mokujin locked.");
			ImGui::Separator();
		}
		// dev (W7 lifebar research 2026-12-13): load one of the unlockable lifebars / HUDs (t7ghost\lifebars) from the next fight
		{
			int sel = lbar::g_sel.load();
			const int na = lbar::g_na.load();
			auto item_name = [&](int i) -> std::string {
				return i < 0 ? "the game's own" : i < lbar::kCount ? lbar::kHuds[i].name : i - lbar::kCount < na ? std::string(lbar::g_aname[i - lbar::kCount]) + " (add-on)" : "?";
			};
			ImGui::SetNextItemWidth(260);
			if (ImGui::BeginCombo("Lifebar / HUD test", item_name(sel).c_str()))
			{
				for (int i = -1; i < lbar::kCount + na; ++i)
					if (ImGui::Selectable(item_name(i).c_str(), i == sel))
						lbar::g_sel = i, lbar::apply();
				ImGui::EndCombo();
			}
			help("Development only. Loads one of the unlockable lifebars / HUDs for both sides. It shows from the next fight load (not in the running fight). \"the game's own\" goes back to the normal HUD.");
			int res = lbar::g_res.load();
			ImGui::SetNextItemWidth(260);
			if (ImGui::Combo("Lifebar files", &res, "by the screen (1440p from 1440 lines)\0always the 1080p files\0always the 1440p files\0"))
				lbar::g_res = res, lbar::apply();
			help("Which version to load for the HUDs that have a 1080p and a 1440p version.");
			ImGui::TextDisabled("now: %s  (screen height %d)", lbar::status().c_str(), lbar::g_screen_h.load());
			{ // W7 Step A: the lifebar items of Player Customization > Lifebar
				int own = 0;
				for (int i = 0; i < lbar::kCount; ++i)
					own += lbar::g_owned.load() >> i & 1;
				if (ImGui::SmallButton("Unlock all lifebar items"))
					lbar::set_owned((1 << lbar::kCount) - 1);
				ImGui::SameLine();
				if (ImGui::SmallButton("Lock all lifebar items"))
					lbar::set_owned(0);
				ImGui::SameLine();
				ImGui::TextDisabled("%d of %d owned; pictures %s", own, lbar::kCount,
					lbar::g_items_state.load() == 2 ? "ready" : lbar::g_items_state.load() < 0 ? "FAILED (see the log)" : "being made");
				help("Development only. The lifebar items at the bottom of Player Customization > Lifebar (only the owned ones are listed). A change shows from the next visit of the page.");
			}
			if (ImGui::SmallButton("Reload round messages now"))
				gmsg::request();
			ImGui::SameLine();
			ImGui::TextDisabled("%d reload(s) this session%s", gmsg::g_count.load(), gmsg::g_req.load() ? " - one waiting for a quiet moment" : "");
		}
		// dev (author 2026-11-24): the Ghost Tournament win counter (t7ghost\progress.txt), reset during development
		ImGui::Text("Ghost Tournaments won: %d", modes::tournaments_won());
		ImGui::SameLine();
		if (ImGui::SmallButton("Reset tournament wins"))
			modes::reset_tournament_wins(), logf("dev: tournament wins reset");
		help("Sets the Ghost Tournament win count (total and per character) back to 0. Development only.");
		// v2.0 W6 6a step 2: the secret boss trigger (progress.txt secret_streak / secret_matches / secret_wins)
		ImGui::Text("Secret machine: streak %d, matches %d, wins %d%s", modes::get_int("secret_streak"), modes::get_int("secret_matches"),
			modes::get_int("secret_wins"), secret::g_force ? " - next win triggers" : "");
		if (ImGui::SmallButton("Streak to 4"))
			secret::g_req = 1;
		ImGui::SameLine();
		if (ImGui::SmallButton(secret::g_force ? "Forced (click: off)" : "Force on next win"))
			secret::g_force = !secret::g_force;
		ImGui::SameLine();
		if (ImGui::SmallButton("Show a hint now"))
			secret::g_req = 2;
		ImGui::SameLine();
		if (ImGui::SmallButton("Counters to 0"))
			secret::g_req = 3;
		// v2.0 W6 step 5: the result screen without a fight (a previewed win = the next win, not saved; no next fight)
		if (ImGui::SmallButton("Preview win screen"))
			secret::req_result = 2;
		ImGui::SameLine();
		if (ImGui::SmallButton("Preview loss screen"))
			secret::req_result = 1;
		ImGui::SameLine();
		{
			static int wins_edit = -1;
			if (wins_edit < 0)
				wins_edit = modes::get_int("secret_wins");
			ImGui::SetNextItemWidth(90);
			ImGui::InputInt("##machinewins", &wins_edit);
			wins_edit = std::clamp(wins_edit, 0, 20);
			ImGui::SameLine();
			if (ImGui::SmallButton("Set machine wins"))
				secret::req_wins = wins_edit;
		}
		help("Streak to 4: the next plain Ghost Battle win is the fifth (it must have at least 1 Perfect round and no round lost). Force: the next win triggers whatever happened. Show a hint: one of the hints for 8 seconds. Counters to 0: streak, matches and wins. Preview win / loss screen: the machine fight's result screen anywhere (a previewed win opens the next reward's chest and window, not saved). Set machine wins: the number of machine wins (chests open). Development only.");
		if (ImGui::SmallButton("K.O. her this round"))
			boss::g_ko_now = true;
		help("Her fight: she is K.O.'d at once for this round. Development only.");
		// v2.0 W0 S5 (2026-11-30): the extra-character probes (also Ctrl+Shift+1 / 2 / 3); run on the next tick
		ImGui::TextUnformatted("S5 probes:");
		ImGui::SameLine();
		if (ImGui::SmallButton("A grid dump"))
			cprobe::g_req = 1;
		ImGui::SameLine();
		if (ImGui::SmallButton("B Alex on P2"))
			cprobe::g_req = 2;
		ImGui::SameLine();
		if (ImGui::SmallButton(cprobe::g_plant.row >= 0 ? "C put cell back" : "C plant YHE"))
			cprobe::g_req = 3;
		help("A: on Character Select, logs both select grids. B: in Practice, loads t7ghost\\probe\\Alex.tkmvst onto P2. C: on Character Select, puts char 41 (YHE) into the first empty cell (press again to put it back). Development only, never online.");
		ImGui::TextUnformatted("S6 probe:");
		ImGui::SameLine();
		if (ImGui::SmallButton("Stage tables"))
			cprobe::g_req = 4;
		help("Read only: finds the game's stage list objects in memory and logs them (t7ghost.log, 'cprobe S6'). Development only.");
		ImGui::TextUnformatted("W4 probe:");
		ImGui::SameLine();
		if (ImGui::SmallButton(cprobe::g_trace ? "Pak trace OFF" : "Pak trace ON"))
			cprobe::g_req = 5;
		ImGui::SameLine();
		if (ImGui::SmallButton("Mounted paks"))
			cprobe::g_req = 6;
		help("Read only: logs which pak answers each stage-related file lookup (once per file per trace) and the list of mounted paks ('cprobe W4'). Development only.");
		ImGui::TextUnformatted("W4.4 probe:");
		ImGui::SameLine();
		if (ImGui::SmallButton("Stage Select dump"))
			cprobe::g_req = 7;
		ImGui::SameLine();
		if (ImGui::SmallButton("Add 4th row (test)"))
			cprobe::g_req = 8;
		help("On Stage Select: logs where its grid, panels and cursors are; the test copies row 3's panels one row lower (visual only, gone when Stage Select closes). Development only.");
#endif
		bool tk = warmup::g_test_keys;
		if (ImGui::Checkbox("Warmup animation test keys (F5-F8)", &tk))
			warmup::set_test_keys(tk);
		help("F5 = Round 1, F6 = Down (0-2), F7 = Up (2-0), F8 = Final Round warmup for P1; Shift + the key for P2. The fighter plays it whenever it stands in its stance, Practice included. Offline battles only.");
		bool pt = warmup::g_pose_tools;
		if (ImGui::Checkbox("Pose tools (F9-F12)", &pt))
			warmup::set_pose_tools(pt);
		help("Records every intro and win pose as it plays (t7ghost\\pose_moves.txt). In Practice: F10 / F9 next / previous recorded pose, F11 plays it again, F12 exports the lines of t7ghost\\pose_export.txt as warmup animations (Shift = P2's character). See tools/warmup/POSE_EXPORT.md. Offline battles only.");
		bool sk = wsnd::g_keys;
		if (ImGui::Checkbox("Warmup sound timing keys (Insert / Delete)", &sk))
			wsnd::set_keys(sk);
		help("Places voice lines and sound effects on warmup animations. Select a sound below (Play previews it), start a warmup with the test keys (F5-F8), and press Insert at the moment the sound should play - Shift+Insert for P2's warmup. Delete (Shift+Delete for P2) removes the last sound placed on that warmup. Saved to t7ghost\\warmup\\sounds.txt, where the frame numbers can be fine-tuned. The sounds then play whenever that warmup plays. Offline battles only.");
		if (wsnd::g_keys)
		{
			ImGui::Indent();
			std::string armed, msg, code[2];
			std::vector<std::string> lines[2];
			std::vector<std::string> sfx;
			{
				std::lock_guard lk(wsnd::g_mx);
				armed = wsnd::g_armed, msg = wsnd::g_msg;
				for (int i = 0; i < 2; ++i)
				{
					code[i] = wsnd::g_code_ui[i];
					if (auto it = wsnd::g_voices.find(code[i]); it != wsnd::g_voices.end())
						lines[i] = it->second;
				}
				sfx = wsnd::g_sfx;
			}
			ImGui::Text("Selected: %s", armed.empty() ? "(none)" : armed.c_str());
			if (!msg.empty())
				ImGui::TextDisabled("%s", msg.c_str());
			auto list = [&](const std::vector<std::string> &names, int side, const char *id) {
				int n = 0;
				for (const std::string &nm : names)
				{
					ImGui::PushID(n++);
					if (ImGui::SmallButton("Play"))
					{
						std::lock_guard lk(wsnd::g_mx);
						wsnd::g_preview[side] = nm;
					}
					ImGui::SameLine();
					if (ImGui::Selectable(nm.c_str(), nm == armed))
					{
						std::lock_guard lk(wsnd::g_mx);
						wsnd::g_armed = nm;
					}
					ImGui::PopID();
				}
				(void)id;
			};
			if (!wsnd::g_names_ready)
				ImGui::TextDisabled("reading the sound names...");
			for (int i = 0; i < 2; ++i)
			{
				char title[96];
				snprintf(title, sizeof title, "P%d voice lines (%s, %zu)###wsndv%d", i + 1, code[i].empty() ? "no fight" : code[i].c_str(), lines[i].size(), i);
				if (ImGui::TreeNode(title))
				{
					if (lines[i].empty())
						ImGui::TextDisabled(code[i].empty() ? "start a fight (Practice) first" : "no voice lines found for this character");
					list(lines[i], i, "v");
					ImGui::TreePop();
				}
			}
			char title[96];
			snprintf(title, sizeof title, "Battle sound effects (%zu)###wsndsfx", sfx.size());
			if (ImGui::TreeNode(title))
			{
				static char filter[64] = "";
				ImGui::SetNextItemWidth(220 * sc);
				ImGui::InputText("filter", filter, sizeof filter);
				std::vector<std::string> shown;
				for (const std::string &nm : sfx)
				{
					std::string a2 = nm, f2 = filter;
					for (char &c : a2) c = char(tolower(static_cast<unsigned char>(c)));
					for (char &c : f2) c = char(tolower(static_cast<unsigned char>(c)));
					if (f2.empty() || a2.find(f2) != std::string::npos)
						shown.push_back(nm);
				}
				list(shown, 0, "s");
				ImGui::TreePop();
			}
			ImGui::Unindent();
		}
		ImGui::TextDisabled("all off by default");
		ImGui::Spacing();
	}

	// Data Volunteering (optional) (author 2026-11-16; LIVE / Replay built in v1.4 item 9, 2026-11-21; renamed and
	// reordered 2026-11-22: "Data Recorders" from now on, Replay first): one recorder at a time, all off by default.
	// The Ghost Battle one is dev-build only.
	if (section("Data Volunteering (optional)"))
	{
		const int hm = harvest::g_mode;
		bool live = hm == harvest::kLive, rep = hm == harvest::kReplay;
		if (ImGui::Checkbox("Replay Data Recorder", &rep))
			set_harvest_mode(rep ? harvest::kReplay : harvest::kOff);
		help("Records the replays you watch in the Battle Log to TEKKEN 7\\TekkenGame\\Binaries\\Win64\\t7GhostReplayData. Please send recorded data to the e-mail address DreamOfCasinoSoul@proton.me to help me improve the Ghost AI. See README_Data_Recorders.txt.");
		if (rep)
		{
			ImGui::Indent();
			if (harvest::g_pilot_on)
			{
				if (ImGui::Button("Stop Replay Data Gathering"))
					harvest::stop_pilot("F1 button");
				ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.45f, 1), "gathering - Ctrl+F8 also stops it");
			}
			else
			{
				if (ImGui::Button("Start Replay Data Gathering"))
				{
					harvest::g_pilot_req = true;
					g_menu_open = false; // the game needs its keys back
				}
				help("Open Battle Log > Replays and highlight the FIRST replay you want to record (don't open it), then click this (or press Ctrl+F8 there). It plays the replays one after another by itself - the game may stay in the background meanwhile (minimised is fine too, as long as the game keeps running). Ctrl+F8 or the Stop button stops it. Turn off the replay tips (Recommended Combo / Punishment) first.");
			}
			ImGui::Unindent();
		}
		if (ImGui::Checkbox("LIVE Match Data Recorder", &live))
			set_harvest_mode(live ? harvest::kLive : harvest::kOff);
		help("Records the ONLINE matches you play or spectate (ranked, player match) to TEKKEN 7\\TekkenGame\\Binaries\\Win64\\t7GhostLIVEplayData. Offline fights - against the CPU, Practice, offline VS - are never recorded. Please send recorded data to the e-mail address DreamOfCasinoSoul@proton.me to help me improve the Ghost AI. See README_Data_Recorders.txt.");
#ifndef T7_PUBLIC
		bool gr = g_gb_record;
		if (ImGui::Checkbox("Ghost Battle Mode Data Recorder", &gr))
			set_gb_record(gr);
		help("Records every Ghost Battle fight against a Ghost (from Fight! to the K.O. of each round) to t7ghost\\ghostbattle\\gb_<time>.jsonl, labelled with which side was you and which the Ghost - the Ghost's side is never used for any profile. Untick to play Ghost Battle without recording.");
		if (g_gbr.on)
			ImGui::TextColored(ImVec4(0.95f, 0.45f, 0.3f, 1), "recording this fight");
#endif
		if (harvest::g_recording)
			ImGui::TextColored(ImVec4(0.95f, 0.45f, 0.3f, 1), "recording (%d file(s) this session)", harvest::g_files.load());
		else if (hm != harvest::kOff)
			ImGui::TextDisabled("on - %d file(s) this session", harvest::g_files.load());
		ImGui::TextDisabled("one recorder at a time, all off by default");
		// the folders the recordings go to, in Windows Explorer (created if they do not exist yet)
		auto open_dir = [](const wchar_t *dir) {
			const std::wstring p = harvest::g_win64 + dir;
			CreateDirectoryW(p.c_str(), nullptr);
			ShellExecuteW(nullptr, L"open", p.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
		};
		if (ImGui::Button("Open Replay Data folder"))
			open_dir(harvest::kVariants[harvest::kReplay].dir);
		ImGui::SameLine();
		if (ImGui::Button("Open LIVE Data folder"))
			open_dir(harvest::kVariants[harvest::kLive].dir);
		ImGui::Spacing();
	}

	// PLEASE HELP! (author's text, 2026-10-25; counts and list updated 2026-10-26, 2026-11-01, 2026-11-28 v1.4b): asks players to send play data from the Data Recorders
	if (section("PLEASE HELP!"))
	{
		static const char *help_text[] = {
			"Data for 6 characters is still totally missing!",
			"Data for a further 8 characters is VERY small (only a few minutes of data gathered).",
			"If we want to keep improving the single player experience of Tekken 7 and make the Ghost AI even more realistic, I will need YOUR help collecting play data that shows how real players use the characters in the game!",
			"The Ghosts CANNOT WORK if they aren't fed data that teaches them how to play a character.",
			"PLEASE HELP by gathering play data from real online matches you played (either from your 30 Replays in My Replay & Tips or just by playing real online matches like you normally would) and volunteering it by e-mailing the gathered data to me at DreamOfCasinoSoul@proton.me.",
			"Data Recorders for Replay and Live Match data collection are built into the mod for this purpose: see Data Volunteering (optional) above. Read README_Data_Recorders.txt (in the mod download .zip) for instructions.",
			"I CANNOT GATHER ENOUGH DATA ON MY OWN! Finding a match in this game is very hard now! Please help me gather the data needed to improve the Ghost AI further!",
			"Data for the following missing characters is ESPECIALLY valuable: Kunimitsu, Fahkumram, Lidia, Master Raven, Panda, Bob.",
		};
		ImGui::PushTextWrapPos(0.0f); // wrap at the window edge
		for (const char *t : help_text)
		{
			ImGui::TextUnformatted(t);
			ImGui::Spacing();
		}
		ImGui::PopTextWrapPos();
	}

	// Add-Ons (v2.0 W5 step 5.1, the author's design 2026-12-05): ONE header below PLEASE HELP!; inside it a
	// sub-section per TYPE of add-on installed (Ghost Data, Ghost Tournament, Costumes, HUD, Sound, Other Game Files,
	// Plugins - addc::kind_name), each add-on under its main type with its on / off checkbox ([addons] in t7ghost.ini,
	// addons::set_enabled); what cannot be used sits in "Not Loaded" with the reason. The list comes from the scan of
	// t7ghost\!ADD-ONs (addons.hpp).
	if (section("Add-Ons"))
	{
		std::vector<addons::Addon> list;
		std::wstring root;
		bool exists = false;
		{
			std::lock_guard lk(addons::g_mx);
			list = addons::g_list, root = addons::g_root, exists = addons::g_root_exists;
		}
		const ImVec4 red(1.0f, 0.25f, 0.25f, 1), orange(1.0f, 0.6f, 0.2f, 1);
		help("Drop add-ons into the \"!ADD-ONs\" folder inside the t7ghost folder (TEKKEN 7\\TekkenGame\\Binaries\\Win64\\t7ghost\\!ADD-ONs): "
			"one folder or one .zip file per add-on. Then press Rescan.");
		if (addons::g_scanning)
			ImGui::TextDisabled("looking for add-ons...");
		else if (!exists)
			ImGui::TextColored(red, "The !ADD-ONs folder could not be created.");
		else if (list.empty())
			ImGui::TextDisabled("No add-ons installed.");
		ImGui::Indent();
		for (int s = 0; s <= addc::kKinds; ++s) // the types in their order, then "Not Loaded"
		{
			const int kind = s == addc::kKinds ? addc::kNone : s;
			int n = 0;
			for (const addons::Addon &a : list)
				n += a.kind == kind;
			if (!n)
				continue;
			const std::string title = std::string(addc::kind_name(kind)) + " (" + std::to_string(n) + ")###addons_kind_" + std::to_string(s);
			if (!ImGui::CollapsingHeader(title.c_str()))
				continue;
			ImGui::Indent();
			if (kind == addc::kPlugins)
				help("Plugins are programs made by other people: only install plugins from sources you trust. T7 Single Player Expansion can stop calling a plugin, "
					"but it cannot control what a plugin does by itself - offline or online. Switching a plugin on or off applies from the next game "
					"start. While you are online a plugin's settings are hidden and it is not called, unless it is marked screen-only. "
					"Plugins can read the fight (characters, health, positions, timer) - offline and online.");
			if (kind == addc::kGhostData || kind == addc::kTournament)
				help("Switching these on or off applies from the next fight (a Ghost Tournament: from its next start).");
			if (kind == addc::kPresets)
				help("Their presets are in Ghost AI Settings > Ghost AI Preset, after the built-in ones. Switching one off while its preset "
					"is chosen puts the Ghost AI back on Challenging.");
			if (kind == addc::kWarmups)
				help("Warmup animations for the round starts (Game Modifiers > Warmup Animations must be on; offline only). \"Enable Animation\" "
					"puts an animation in the pool for its character and situation, next to the mod's standard one: one of the pool plays each time, "
					"picked at random for each fighter. \"Enable this Animation Only\" switches the standard animation off for that situation and "
					"always plays this one; the other add-on animations for the same situation are unticked. Up = one round away from winning "
					"without having lost one, Down = the other way round. Changes apply from the next round.");
			if (kind == addc::kText)
				help("Other names for characters and stages, display names for the Ghosts you fight in Ghost Battle, Survival and Team Battle, and "
					"other wording or a translation for the Ghost Tournament's own texts. Character and stage names change wherever the game shows "
					"them, offline and online (only on your screen) - the name pictures on Character Select, the lifebars and Stage Select are drawn "
					"anew; the announcer is not changed. When two add-ons change the same thing, the later one in A-Z order is used. A name changes "
					"when its screen is opened again, at the latest after a restart; a Ghost name from the next fight; a tournament text the next "
					"time it is shown.");
			if (kind == addc::kLifebars && addons::g_lifebar_items.load())
				help("Lifebar mods (paks that change the fight lifebar). Each one that is switched on is a lifebar you can choose in Player "
					"Customization > Lifebar, listed first after the default lifebar; its menu pictures are made from its own lifebar. Only the one "
					"you equip is used (with all its files, for the whole fight HUD), offline and online. If it has a 1080p and a 1440p version, "
					"the version is picked by your screen (\"1440\" in the pak's file name = the 1440p one). It shows from the next fight load.");
			if (kind == addc::kCostumes || kind == addc::kHud || (kind == addc::kLifebars && !addons::g_lifebar_items.load()) || kind == addc::kSound || kind == addc::kOtherFiles)
				help("Game files in these add-ons are used in place of the game's own and of ~Mods, offline and online. Switching one on or off applies "
					"the next time the game loads those files (a costume: the next fight); some need a game restart. Files the game loads while it "
					"starts cannot be changed from here - such mods belong in the ~Mods folder. To delete one, close the game first.");
			for (const addons::Addon &a : list)
			{
				if (a.kind != kind)
					continue;
				ImGui::PushID(csf::narrow(a.key).c_str());
				if (kind == addc::kNone)
					ImGui::TextUnformatted(a.name.c_str());
				else
				{
					bool on = a.enabled;
					if (ImGui::Checkbox("##on", &on))
						addons::set_enabled(a.key, on);
					ImGui::SameLine();
					ImGui::TextUnformatted(a.name.c_str());
					if (!a.author.empty() || !a.version.empty())
						ImGui::TextDisabled("%s%s%s%s%s", a.author.empty() ? "" : "by ", a.author.c_str(),
							!a.author.empty() && !a.version.empty() ? " - " : "", a.version.empty() ? "" : "version ", a.version.c_str());
					if (!a.description.empty())
						ImGui::TextWrapped("%s", a.description.c_str());
					ImGui::TextDisabled("%s \"%s\"%s%s", a.container == addons::kFolder ? "folder" : a.container == addons::kZip ? "zip" : "file",
						csf::narrow(a.file).c_str(), a.contents.empty() ? "" : ": ", a.contents.c_str());
					if (!a.also.empty())
					{
						std::string also;
						for (int k : a.also)
							also += std::string(also.empty() ? "" : ", ") + addc::kind_name(k);
						ImGui::TextDisabled("also contains: %s", also.c_str());
					}
				}
				if (!a.note.empty())
				{
					ImGui::PushStyleColor(ImGuiCol_Text, kind == addc::kNone ? ImGui::GetStyle().Colors[ImGuiCol_TextDisabled] : orange);
					ImGui::TextWrapped("%s", a.note.c_str());
					ImGui::PopStyleColor();
				}
				for (const std::string &g : a.ghost_lines) // 5.2: "Ghosts: Leo-P901, ..."
				{
					ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
					ImGui::TextWrapped("%s", g.c_str());
					ImGui::PopStyleColor();
				}
				for (const std::string &p : a.ghost_problems)
				{
					ImGui::PushStyleColor(ImGuiCol_Text, red);
					ImGui::TextWrapped("%s", p.c_str());
					ImGui::PopStyleColor();
				}
				for (const std::string &g : a.preset_lines) // 5.8: "Presets: Tournament Level, ..."
				{
					ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
					ImGui::TextWrapped("%s", g.c_str());
					ImGui::PopStyleColor();
				}
				for (const std::string &p : a.preset_problems)
				{
					ImGui::PushStyleColor(ImGuiCol_Text, red);
					ImGui::TextWrapped("%s", p.c_str());
					ImGui::PopStyleColor();
				}
				for (const std::string &l : a.text_lines) // 5.10: "Characters: Julia -> Michelle"
				{
					ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
					ImGui::TextWrapped("%s", l.c_str());
					ImGui::PopStyleColor();
				}
				if (a.text_pics) // 5.10 C: the name pictures (one set for all Text add-ons in use)
				{
					std::string st, pr;
					addons::name_picture_lines(st, pr);
					if (!st.empty())
					{
						ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
						ImGui::TextWrapped("%s", st.c_str());
						ImGui::PopStyleColor();
					}
					if (!pr.empty())
					{
						ImGui::PushStyleColor(ImGuiCol_Text, orange);
						ImGui::TextWrapped("%s", pr.c_str());
						ImGui::PopStyleColor();
					}
				}
				for (const std::string &l : a.text_notes)
				{
					ImGui::PushStyleColor(ImGuiCol_Text, orange);
					ImGui::TextWrapped("%s", l.c_str());
					ImGui::PopStyleColor();
				}
				for (const std::string &p : a.text_problems)
				{
					ImGui::PushStyleColor(ImGuiCol_Text, red);
					ImGui::TextWrapped("%s", p.c_str());
					ImGui::PopStyleColor();
				}
				// 5.9 (the author's design): one row per warmup animation with its two checkboxes
				if (!a.warmups.empty() && kind != addc::kNone)
				{
					const std::string title = "Animations (" + std::to_string(a.warmups.size()) + ")###wu";
					if (ImGui::TreeNodeEx(title.c_str(), a.warmups.size() <= 12 ? ImGuiTreeNodeFlags_DefaultOpen : 0))
					{
						ImGui::BeginDisabled(!a.enabled); // the add-on's own checkbox is off: none of them plays
						if (ImGui::BeginTable("##wut", 3, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg))
						{
							ImGui::TableSetupColumn("Animation", ImGuiTableColumnFlags_WidthStretch);
							ImGui::TableSetupColumn("Enable Animation");
							ImGui::TableSetupColumn("Enable this Animation Only");
							ImGui::TableHeadersRow();
							for (const addons::Addon::Warmup &w : a.warmups)
							{
								ImGui::PushID(csf::narrow(w.key).c_str());
								ImGui::TableNextRow();
								ImGui::TableNextColumn();
								ImGui::AlignTextToFramePadding();
								ImGui::TextUnformatted(w.label.c_str());
								ImGui::TableNextColumn();
								bool en = w.state != addc::kWuOff, only = w.state == addc::kWuOnly;
								if (ImGui::Checkbox("##en", &en))
									addons::set_warmup(w.key, 0, en);
								ImGui::TableNextColumn();
								if (ImGui::Checkbox("##only", &only))
									addons::set_warmup(w.key, 1, only);
								ImGui::PopID();
							}
							ImGui::EndTable();
						}
						ImGui::EndDisabled();
						ImGui::TreePop();
					}
				}
				for (const std::string &l : a.pak_lines) // 5.3: "Pak files in use: 2"
				{
					ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
					ImGui::TextWrapped("%s", l.c_str());
					ImGui::PopStyleColor();
				}
				for (const std::string &l : a.pak_notes)
				{
					ImGui::PushStyleColor(ImGuiCol_Text, orange);
					ImGui::TextWrapped("%s", l.c_str());
					ImGui::PopStyleColor();
				}
				for (const std::string &p : a.pak_problems)
				{
					ImGui::PushStyleColor(ImGuiCol_Text, red);
					ImGui::TextWrapped("%s", p.c_str());
					ImGui::PopStyleColor();
				}
				for (const std::string &l : a.plugin_lines) // 5.4: "Running: x.dll"
				{
					ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
					ImGui::TextWrapped("%s", l.c_str());
					ImGui::PopStyleColor();
				}
				for (const std::string &l : a.plugin_notes)
				{
					ImGui::PushStyleColor(ImGuiCol_Text, orange);
					ImGui::TextWrapped("%s", l.c_str());
					ImGui::PopStyleColor();
				}
				for (const std::string &p : a.plugin_problems)
				{
					ImGui::PushStyleColor(ImGuiCol_Text, red);
					ImGui::TextWrapped("%s", p.c_str());
					ImGui::PopStyleColor();
				}
				if (kind != addc::kNone)
					addons::draw_plugins(a.key, a.enabled); // the plugins' own settings (their draw callbacks)
				for (const std::string &p : a.problems)
				{
					ImGui::PushStyleColor(ImGuiCol_Text, red);
					ImGui::TextWrapped("%s", p.c_str());
					ImGui::PopStyleColor();
				}
				ImGui::Spacing();
				ImGui::PopID();
			}
			ImGui::Unindent();
		}
		ImGui::Unindent();
		ImGui::Separator();
		if (ImGui::SmallButton("Rescan##addons"))
			addons::start_scan();
		ImGui::SameLine();
		if (ImGui::SmallButton("Open the !ADD-ONs folder") && !root.empty())
			ShellExecuteW(nullptr, L"open", root.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
		ImGui::Spacing();
	}
	ImGui::Separator();
	ImGui::BeginDisabled(spe_off);
	if (ImGui::Button("Reset to defaults"))
	{
		const ghost::Settings d{};
		c.ai_preset = d.ai_preset, save_int(L"ai_preset", d.ai_preset);
		c.ai_preset_name[0] = 0, WritePrivateProfileStringW(L"ai", L"ai_preset_addon", nullptr, (g_dir + L"t7ghost.ini").c_str()), ai_preset_lost(true);
		c.enabled = d.enabled, c.reaction_frames = d.reaction_frames, c.input_read_chance = d.input_read_chance;
		c.punish_skill = d.punish_skill, c.combo_style = d.combo_style, c.guard_skill = d.guard_skill, c.decision_skill = d.decision_skill;
		c.adapt = d.adapt, c.throw_break = d.throw_break, c.wall_awareness = d.wall_awareness, c.timer_awareness = d.timer_awareness;
		save_int(L"mod_enabled", d.enabled), save_int(L"reaction_frames", d.reaction_frames);
		save_int(L"input_read_chance", d.input_read_chance), save_int(L"punish_proficiency", d.punish_skill), save_int(L"combo_style", d.combo_style);
		save_int(L"guard_skill", d.guard_skill), save_int(L"decision_skill", d.decision_skill), save_int(L"adapt", d.adapt);
		save_int(L"throw_break_chance", d.throw_break), save_int(L"wall_awareness", d.wall_awareness), save_int(L"timer_awareness", d.timer_awareness);
		// Ghost Battle Mode options too
		const auto gb = [](const wchar_t *key, bool &field, bool v) { field = v, ini_set(L"ghost_battle", key, std::to_wstring(int(v))); };
		gb(L"enabled", c.ghost_battle, d.ghost_battle), gb(L"random_stage", c.gb_random_stage, d.gb_random_stage);
		gb(L"ghost_opponents", c.gb_ghost_opponents, d.gb_ghost_opponents);
		gb(L"special_boss", c.gb_sp_boss, d.gb_sp_boss), gb(L"special_turbo", c.gb_sp_turbo, d.gb_sp_turbo);
		gb(L"special_heist", c.gb_sp_heist, d.gb_sp_heist), gb(L"special_double_damage", c.gb_sp_double, d.gb_sp_double);
		gb(L"special_aerial_juggle", c.gb_sp_juggle, d.gb_sp_juggle);
		WritePrivateProfileStringW(L"ghost_battle", L"special_fights", nullptr, ini_path().c_str()); // drop the old single key
		c.gb_costumes = d.gb_costumes, ini_set(L"ghost_battle", L"costumes", std::to_wstring(d.gb_costumes));
		c.gb_custom_slot = d.gb_custom_slot, ini_set(L"ghost_battle", L"custom_slot", std::to_wstring(d.gb_custom_slot));
		gb(L"end_menu", c.gb_end_menu, d.gb_end_menu);
		gb(L"rename", c.gb_rename, d.gb_rename), gb(L"hide_chests", c.gb_hide_chests, d.gb_hide_chests);
		gb(L"skip_chest_opening", c.gb_skip_chest_anim, d.gb_skip_chest_anim);
		gb(L"skip_unlock_popups", c.gb_skip_unlock_popups, d.gb_skip_unlock_popups), gb(L"unranked", c.gb_unranked, d.gb_unranked);
		gb(L"random_player", c.gb_random_player, d.gb_random_player), gb(L"native_menu", c.gb_native_menu, d.gb_native_menu);
		savesafe::g_backups_on = true, ini_set(L"saves", L"backups", L"1");
		c.mod_no_rage = d.mod_no_rage, ini_set(L"modifiers", L"no_rage", std::to_wstring(int(d.mod_no_rage)));
		c.mod_health = d.mod_health, ini_set(L"modifiers", L"health", std::to_wstring(d.mod_health));
		c.mod_no_pc = d.mod_no_pc, ini_set(L"modifiers", L"no_power_crush", std::to_wstring(int(d.mod_no_pc)));
		c.mod_no_screw = d.mod_no_screw, ini_set(L"modifiers", L"no_screw", std::to_wstring(int(d.mod_no_screw)));
		c.mod_no_wall_bound = d.mod_no_wall_bound, ini_set(L"modifiers", L"no_wall_bound", std::to_wstring(int(d.mod_no_wall_bound)));
		wsnd::g_good_morning = true, ini_set(L"modifiers", L"good_morning", L"1");
		c.mod_backdash = d.mod_backdash, ini_set(L"modifiers", L"backdash", std::to_wstring(d.mod_backdash));
		c.mod_sidestep = d.mod_sidestep, ini_set(L"modifiers", L"sidestep", std::to_wstring(d.mod_sidestep));
		c.mod_camera = d.mod_camera, ini_set(L"modifiers", L"camera", std::to_wstring(d.mod_camera));
		c.mod_camera_height = d.mod_camera_height, ini_set(L"modifiers", L"camera_height", std::to_wstring(d.mod_camera_height));
		c.mod_camera_height_free = d.mod_camera_height_free, ini_set(L"modifiers", L"camera_height_free", std::to_wstring(int(d.mod_camera_height_free)));
		c.mod_hud_x = d.mod_hud_x, ini_set(L"modifiers", L"hud_x", std::to_wstring(d.mod_hud_x));
		c.mod_hud_y = d.mod_hud_y, ini_set(L"modifiers", L"hud_y", std::to_wstring(d.mod_hud_y));
		c.mod_hud_scale = d.mod_hud_scale, ini_set(L"modifiers", L"hud_scale", std::to_wstring(d.mod_hud_scale));
		c.mod_msg_x = d.mod_msg_x, ini_set(L"modifiers", L"message_x", std::to_wstring(d.mod_msg_x));
		c.mod_msg_y = d.mod_msg_y, ini_set(L"modifiers", L"message_y", std::to_wstring(d.mod_msg_y));
		c.mod_msg_scale = d.mod_msg_scale, ini_set(L"modifiers", L"message_scale", std::to_wstring(d.mod_msg_scale));
		// the warmup options and the marker hiding (author 2026-11-16): their defaults too - warmups on, markers shown
		warmup::set_on(true), warmup::set_cam_on(true), warmup::set_hide_markers(false);
		hudhide::set_names(false); // 2026-12-13: all off by default
		for (int g = 0; g < hudhide::kGroups; ++g)
			hudhide::set_hide(g, false);
		warmup::set_test_keys(false), warmup::set_pose_tools(false);
	}
	ImGui::EndDisabled();
	ImGui::TextDisabled("changes apply instantly and are saved to t7ghost.ini");
	ImGui::AlignTextToFramePadding();
	if (g_key_capture)
		ImGui::TextColored(ImVec4(0.95f, 0.75f, 0.3f, 1), "Menu key: press the new key (Esc cancels)");
	else
		ImGui::Text("Menu key: %s", g_menu_key.name.c_str());
	ImGui::SameLine();
	if (ImGui::Button(g_key_capture ? "Cancel##menukey" : "Change##menukey"))
		g_key_capture = !g_key_capture;
	// 2026-12-25 (author): the master switch, the very last row (main.cpp g_spe_off; ini [expansion] enabled)
	{
		ImGui::AlignTextToFramePadding();
		ImGui::Text("Single Player Expansion Enabled:");
		ImGui::SameLine();
		bool on = g_spe_setting.load();
		if (ImGui::Checkbox("##spe_enabled", &on))
		{
			g_spe_setting = on, ini_set(L"expansion", L"enabled", on ? L"1" : L"0");
			logf("overlay: Single Player Expansion %s from the next game start", on ? "ENABLED" : "DISABLED");
		}
		help("Untick to switch off everything this mod does (Ghost AI, the game modes, custom stages, the Jukebox, add-ons ...) from "
			"the next game start: the game then runs as without the mod, and only this panel stays to switch it back on.");
		if (!on)
		{
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.25f, 0.25f, 1));
			ImGui::TextWrapped("All of Single Player Expansion's features will be disabled when you restart the game.");
			ImGui::PopStyleColor();
		}
	}
	ImGui::End();
}

ULONGLONG *g_winner_since = nullptr; // the WINNER! screen's start (reset when it ends)
void overlay_frame(IDXGISwapChain *sc)
{
	underlay::g_rtv = [] { return g_ov.rtv; };
	underlay::g_ctx = [] { return g_ov.ctx; };
	if (g_ov.failed)
		return;
	if (!g_ov.init)
	{
		if (!overlay_init(sc))
		{
			g_ov.failed = true;
			logf("overlay: could not start (not a D3D11 swap chain?)");
			warn_user(L"T7 Single Player Expansion is loaded, but its settings panel (F1) could not start.\n\n"
				L"Another overlay or graphics tool may be in the way (ReShade, RivaTuner / MSI Afterburner, "
				L"Special K, ...). Turn it off and restart the game.\n\nDetails: Win64\\t7ghost\\t7ghost.log");
			return;
		}
		g_ov.init = true;
	}
	const bool hint = GetTickCount64() < g_ov.hint_until;
	const bool off = g_spe_off; // 2026-12-25: the master switch is off - only the panel and the start note
	const bool end_menu = !off && gbm::tick(); // Ghost Battle end-of-match menu
	const bool combo_rec = g_rec.f && g_rec.combo; // always visible while combos are being recorded
	bool dev_label = false; // a dev-build label on screen
	std::string dev_text;
	dev_label = !off && warmup::pose_label(dev_text);
	const bool winner = !off && tourney::g_winner_show;
	const float curtain = off ? 0.0f : tourney::curtain(); // Ghost Tournament: black while a match is being started
	// ...and silent while fully black (author 2026-11-24: the menus driven behind it - Character Select's music, the
	// announcer, menu sounds, the result screen's prompt - were heard); the sound comes back as the black lifts
	if (!off && jbx::g_active)
		jb::embed_host_mute(tourney::silent() || secret::silent()); // W6: the boss sequence - all of the game's sound (see secret::silent)
	const bool bracket_guide = false; // the bracket's guide is the game's own now (mode_tournament.hpp guide_apply)
	const bool results_guide = !off && tourney::g_results_guide; // the results screen (author 2026-11-25): as the WINNER! screen
	const bool team_dots = !off && teamhud::want_draw(); // v2.0 W3: Team Battle dots 6-8
	const bool team_sel = !off && teamsel::want_draw(); // v2.0 W3 step 3: the team boxes on Character Select
	const bool plug_ov = !off && addons::overlay_wanted(); // v2.0 (2026-12-24): a plugin draws on the screen (interface 2, e.g. Hitspheres)
	std::string secret_text; // v2.0 W6: a hint (or the dev note) at the bottom of Ghost Battle's result screen
	float secret_alpha = 0;
	const bool secret_hint = !off && secret::hint_text(secret_text, secret_alpha);
	float boss_under = 0, boss_alpha = 0, boss_black = 0;
	const bool boss_screen = !off && secret::screen_alpha(boss_under, boss_alpha, boss_black); // v2.0 W6 step 4: the boss loading screen
	if (!off && secret::g_challenge) // its name picture is made while the question is up (it reads the game's paks)
		boss_name_kick();
	const bool boss_result = !off && secret::result_visible(); // v2.0 W6 step 5: the boss fight's result screen
	cohud::g_cover = winner || boss_result; // (2026-12-25) no characters put back over those two screens
	if (!off && secret::g_boss_fight) // its pictures are made during the fight (they read the game's paks)
		boss_result_kick();
	const bool anything = g_menu_open || hint || end_menu || combo_rec || dev_label || winner || curtain > 0 || bracket_guide || results_guide || team_dots || team_sel ||
		secret_hint || boss_screen || boss_result || plug_ov;
#ifndef T7_TESTER
	if (!anything)
		return off ? void() : underlay::on_present(false); // (off: nothing of underlay / cohud - their hooks come with on_present)
#endif // (the testers' build draws every frame: its box never goes - author 2026-12-24)
	if (!g_ov.rtv)
	{
		ID3D11Texture2D *bb = nullptr;
		if (FAILED(sc->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void **>(&bb))))
			return;
		g_ov.dev->CreateRenderTargetView(bb, nullptr, &g_ov.rtv);
		bb->Release();
		if (!g_ov.rtv)
			return;
	}
	ImGui::GetIO().MouseDrawCursor = g_menu_open;
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
	bool layer = false;
	if (winner)
	{
		// under the game's UI when the underlay works: its command ran lately, or the screen started < 0.5 s ago
		// (otherwise everything on top, as before the underlay)
		static ULONGLONG since = 0;
		if (!since)
			since = GetTickCount64(), underlay::fresh("the WINNER! screen begins");
		const bool use = underlay::g_hooked && (underlay::alive() || GetTickCount64() - since < 500);
		static bool on_top = false;
		if (underlay::g_hooked && use == on_top)
			on_top = !use, logf("underlay: %s", on_top ? "the layer did not run - WINNER! screen drawn on top for now" :
				"the layer runs again - WINNER! screen back under the game's UI");
		ImDrawList *bg = ImGui::GetBackgroundDrawList();
		// the layer stays ARMED while drawn on top (author's test 2026-11-24: one slow start left the whole screen on top -
		// chest and unlock window hidden - because a disarmed layer could never run again): an empty layer goes in, its
		// command runs, and the next frame is back under the UI
		ImDrawList *under = underlay::g_hooked ? underlay::begin(ImGui::GetIO().DisplaySize) : nullptr;
		winner_draw(use ? under : bg, bg);
		layer = under != nullptr;
		g_winner_since = &since;
	}
	// v2.0 (2026-12-24): the plugins' screen overlays (interface 2: Hitspheres) under the game's UI - the HUD and the pause menu in front -
	// else on top. Not on the WINNER! / her result screen (they own the layer there). The layer is begun ONCE and shared with the Team
	// Battle dots below (begin() empties it).
	ImDrawList *under_shared = nullptr;
	if (plug_ov && !winner && !boss_result)
	{
		under_shared = underlay::g_hooked && underlay::alive() ? underlay::begin(ImGui::GetIO().DisplaySize) : nullptr;
		if (!under_shared && underlay::g_hooked)
			underlay::begin(ImGui::GetIO().DisplaySize); // keep the layer armed (it recovers)
		addons::draw_overlays(under_shared ? under_shared : ImGui::GetBackgroundDrawList(), ImGui::GetIO().DisplaySize);
		layer = layer || underlay::g_hooked;
	}
	if (team_dots && !winner)
	{
		// v2.0 W3 step 2b: Team Battle dots 6-8 under the game's UI (the pause menu / result window cover them), else on top
		ImDrawList *under = under_shared ? under_shared : underlay::g_hooked && underlay::alive() ? underlay::begin(ImGui::GetIO().DisplaySize) : nullptr;
		if (!under && underlay::g_hooked)
			underlay::begin(ImGui::GetIO().DisplaySize); // keep the layer armed (it recovers)
		teamhud::draw(under ? under : ImGui::GetBackgroundDrawList(), ImGui::GetIO().DisplaySize, g_ov.dev);
		layer = layer || underlay::g_hooked;
	}
	else if (g_winner_since)
		*g_winner_since = 0, g_winner_since = nullptr;
	static bool boss_was = false;
	if (boss_result && !boss_was)
		underlay::fresh("her result screen begins");
	boss_was = boss_result;
	if (boss_result) // v2.0 W6 step 5: under the game's UI (the chest movie and the reward notice in front), else on top
	{
		ImDrawList *bg = ImGui::GetBackgroundDrawList();
		ImDrawList *under = underlay::g_hooked && underlay::alive() ? underlay::begin(ImGui::GetIO().DisplaySize) : nullptr;
		if (!under && underlay::g_hooked)
			underlay::begin(ImGui::GetIO().DisplaySize); // keep the layer armed (it recovers)
		boss_result_draw(under ? under : bg, bg);
		layer = layer || underlay::g_hooked;
		// 2026-12-20 diagnosis (author: flicker while the chest's lightning strikes): once a second, how the layer ran; on top = drawn over the chest
		static ULONGLONG diag_t = 0;
		static int on_top = 0;
		on_top += under ? 0 : 1;
		if (const ULONGLONG t = GetTickCount64(); t - diag_t >= 1000)
		{
			if (diag_t)
				logf("underlay: result screen state %d - last second: ran %d, missed %d, wrong thread %d, empty %d, drawn on top %d", int(secret::g_r),
					underlay::g_n_ran, underlay::g_n_missed, underlay::g_n_thread, underlay::g_n_empty, on_top);
			diag_t = t, on_top = 0, underlay::g_n_ran = underlay::g_n_missed = underlay::g_n_thread = underlay::g_n_empty = 0;
		}
	}
	if (team_sel) // v2.0 W3 step 3b: the team boxes, on top of Character Select
		teamsel::draw(ImGui::GetBackgroundDrawList(), ImGui::GetIO().DisplaySize, g_ov.dev);
	if (results_guide) // the results screen: "A Continue", as on the WINNER! screen
	{
		// (W5 5.10 B: by name - tourney_text.hpp)
		const std::string a_text = ttext::get(tourney::g_results_menu ? "hint_main_menu" : "hint_continue"); // a Ghost won: back to the menu
		const std::string y_text = ttext::get(tourney::g_results_on_bracket ? "hint_results" : "hint_bracket");
		const char *a = a_text.c_str();
		if (tourney::g_results_y) // the parked bracket is ready: Y flips results <-> bracket (author 2026-11-29)
			draw_guide(ImGui::GetBackgroundDrawList(), ImGui::GetIO().DisplaySize,
				{ { "A", a }, { "Y", y_text.c_str() } }, 1.0f);
		else
			draw_guide(ImGui::GetBackgroundDrawList(), ImGui::GetIO().DisplaySize, { { "A", a } }, 1.0f);
	}
	if (bracket_guide) // the bracket's button guide (bottom right)
	{
		const ImVec2 ds = ImGui::GetIO().DisplaySize;
		const int a = tourney::g_guide_a;
		if (a == 1)
			draw_guide(ImGui::GetBackgroundDrawList(), ds, { { "A", "Start Your Match" }, { "B", "Quit Tournament" } }, 1.0f);
		else if (a == 2)
			draw_guide(ImGui::GetBackgroundDrawList(), ds, { { "A", "Spectate Ghost Match" }, { "B", "Quit Tournament" } }, 1.0f);
		else
			draw_guide(ImGui::GetBackgroundDrawList(), ds, { { "B", "Quit Tournament" } }, 1.0f);
	}
	// centred in the result window's dark space under "Return to Main Menu", midway between that box and the window's
	// outline (author 2026-12-06; measured on the author's screenshot of the 5-row native window at 16:9: y = 693 of 1080).
	// Arial (author: start with Arial), the menu's light blue-grey with a soft shadow
	if (secret_hint)
	{
		ImDrawList *dl = ImGui::GetBackgroundDrawList();
		const ImVec2 ds = ImGui::GetIO().DisplaySize;
		ImFont *reg = g_regular ? g_regular : ImGui::GetFont();
		const float k = ds.y / 1080.0f, size = 24 * k;
		const ImVec2 sz = reg->CalcTextSizeA(size, FLT_MAX, 0, secret_text.c_str());
		const ImVec2 at(std::floor((ds.x - sz.x) * 0.5f), std::floor(ds.y * 0.5f + (693.0f - 540.0f) * k - sz.y * 0.5f));
		const int a = int(std::clamp(secret_alpha, 0.0f, 1.0f) * 255);
		dl->AddText(reg, size, ImVec2(at.x + 2 * k, at.y + 2 * k), IM_COL32(0, 0, 0, a * 3 / 4), secret_text.c_str());
		dl->AddText(reg, size, at, IM_COL32(190, 208, 222, a), secret_text.c_str());
	}
	if (curtain > 0)
		ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), ImGui::GetIO().DisplaySize, IM_COL32(0, 0, 0, int(curtain * 255)));
	if (boss_screen) // over the game's own screens (the result window fading, the load), under the F1 panel
		boss_screen_draw(ImGui::GetBackgroundDrawList(), boss_under, boss_alpha, boss_black);
	if (end_menu)
		gbm::draw();
	if (combo_rec)
	{
		const ImVec2 ds = ImGui::GetIO().DisplaySize;
		const float s = std::clamp(ds.y / 800.0f, 1.0f, 3.0f);
		ImGui::GetStyle().FontScaleMain = s;
		ImGui::SetNextWindowPos(ImVec2(ds.x - 20 * s, 20 * s), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
		ImGui::SetNextWindowBgAlpha(0.7f);
		ImGui::Begin("##comborec", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs |
			ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings);
		ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1), "%s COMBO REC", (GetTickCount64() / 500) % 2 ? "o" : "O");
		ImGui::SameLine();
		ImGui::TextDisabled("%llu frames   Ctrl+F12 = stop", (unsigned long long)g_rec.frames);
		ImGui::End();
	}
	if (dev_label)
	{
		const ImVec2 ds = ImGui::GetIO().DisplaySize;
		const float s = std::clamp(ds.y / 800.0f, 1.0f, 3.0f);
		ImGui::GetStyle().FontScaleMain = s;
		ImGui::SetNextWindowPos(ImVec2(ds.x * 0.5f, ds.y - 40 * s), ImGuiCond_Always, ImVec2(0.5f, 1.0f));
		ImGui::SetNextWindowBgAlpha(0.75f);
		ImGui::Begin("##devlabel", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs |
			ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings);
		ImGui::TextUnformatted(dev_text.c_str());
		ImGui::End();
	}
	bool hint_drawn = false;
	if (g_menu_open)
		overlay_panel();
	else if (anything && !end_menu && !dev_label && !winner && curtain <= 0 && !bracket_guide && !results_guide && !boss_result && (hint || (!team_dots && !team_sel && !secret_hint && !boss_screen && !plug_ov))) // (2026-12-24: nor because a plugin draws on the screen) (W6: nor with a secret hint, author 2026-12-06) not over the results screen either (author 2026-11-25) - nor just because Team Battle dots 6-8 or the team boxes are drawn
	{
		const float s = std::clamp(ImGui::GetIO().DisplaySize.y / 800.0f, 1.0f, 3.0f);
		ImGui::GetStyle().FontScaleMain = s;
		ImGui::SetNextWindowPos(ImVec2(20 * s, 20 * s));
		ImGui::SetNextWindowBgAlpha(0.75f);
		ImGui::Begin("##t7hint", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
			ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav);
		ImGui::Text("T7 Single Player Expansion v" T7_VERSION_STR " %s  -  %s: settings", off ? "disabled" : "loaded", g_menu_key.name.c_str());
		ImGui::End();
		hint_drawn = true;
	}
#ifdef T7_TESTER
	// the testers' box (author 2026-12-24): in the hint's place and style, all the time once the hint is gone, over
	// everything (the foreground list is drawn last: above the F1 panel, every screen of the mod and the fights)
	if (!hint_drawn)
	{
		const float s = std::clamp(ImGui::GetIO().DisplaySize.y / 800.0f, 1.0f, 3.0f);
		const ImGuiStyle &st = ImGui::GetStyle();
		ImFont *font = ImGui::GetFont();
		const std::string l1 = tester::box_line1();
		const std::string &l2 = tester::box_line2();
		// its size (author 2026-12-24: the hint's text size took it almost half-way across): the text is sized so the box
		// ends a quarter of the way across the screen (never larger than the hint's text)
		const ImVec2 pad = st.WindowPadding, p0(20 * s, 20 * s);
		const float fs0 = st.FontSizeBase * s * st.FontScaleDpi;
		const float w0 = std::max(font->CalcTextSizeA(fs0, FLT_MAX, 0, l1.c_str()).x, font->CalcTextSizeA(fs0, FLT_MAX, 0, l2.c_str()).x);
		const float room = ImGui::GetIO().DisplaySize.x * 0.25f - p0.x - 2 * pad.x;
		const float fs = w0 > 0 && room > 0 ? std::min(fs0, fs0 * room / w0) : fs0;
		const ImVec2 a = font->CalcTextSizeA(fs, FLT_MAX, 0, l1.c_str()), b2 = font->CalcTextSizeA(fs, FLT_MAX, 0, l2.c_str());
		const ImVec2 p1(p0.x + std::max(a.x, b2.x) + 2 * pad.x, p0.y + a.y + st.ItemSpacing.y + b2.y + 2 * pad.y);
		ImDrawList *fg = ImGui::GetForegroundDrawList();
		ImVec4 bg = st.Colors[ImGuiCol_WindowBg];
		bg.w = 0.75f;
		fg->AddRectFilled(p0, p1, ImGui::GetColorU32(bg), st.WindowRounding);
		if (st.WindowBorderSize > 0)
			fg->AddRect(p0, p1, ImGui::GetColorU32(ImGuiCol_Border), st.WindowRounding, 0, st.WindowBorderSize);
		const ImU32 col = ImGui::GetColorU32(ImGuiCol_Text);
		fg->AddText(font, fs, ImVec2(p0.x + pad.x, p0.y + pad.y), col, l1.c_str());
		fg->AddText(font, fs, ImVec2(p0.x + pad.x, p0.y + pad.y + a.y + st.ItemSpacing.y), col, l2.c_str());
	}
#endif
	ImGui::Render();
	// draw over the game's frame, then put its render targets back
	ID3D11RenderTargetView *old_rtv = nullptr;
	ID3D11DepthStencilView *old_dsv = nullptr;
	g_ov.ctx->OMGetRenderTargets(1, &old_rtv, &old_dsv);
	g_ov.ctx->OMSetRenderTargets(1, &g_ov.rtv, nullptr);
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
	if (!off)
		underlay::on_present(layer); // the layer is drawn under the UI in the next frame
	g_ov.ctx->OMSetRenderTargets(1, &old_rtv, old_dsv);
	if (old_rtv) old_rtv->Release();
	if (old_dsv) old_dsv->Release();
}

HRESULT WINAPI present_hook(IDXGISwapChain *sc, UINT sync, UINT flags)
{
	// W7: the back buffer's height (1440p or 1080p lifebar files), read about once a second (both builds since the end
	// of Step B - the public build picks the files by the screen)
	static unsigned tick = 0;
	if (tick++ % 60 == 0)
	{
		DXGI_SWAP_CHAIN_DESC d{};
		if (SUCCEEDED(sc->GetDesc(&d)))
			lbar::g_screen_h = int(d.BufferDesc.Height);
	}
	overlay_frame(sc);
	return g_present_orig(sc, sync, flags);
}

HRESULT WINAPI resize_hook(IDXGISwapChain *sc, UINT n, UINT w, UINT h, DXGI_FORMAT f, UINT fl)
{
	overlay_release_rtv(); // the back buffer is about to be recreated
	return g_resize_orig(sc, n, w, h, f, fl);
}

// Find IDXGISwapChain::Present / ResizeBuffers through a throwaway device + swap chain and hook them
// (the vtable functions are shared with the game's own swap chain).
bool overlay_install()
{
	load_menu_key();
	WNDCLASSEXW wc{ sizeof wc, CS_CLASSDC, DefWindowProcW, 0, 0, GetModuleHandleW(nullptr), nullptr, nullptr, nullptr, nullptr, L"t7ghost_dx" };
	RegisterClassExW(&wc);
	HWND w = CreateWindowW(wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW, 0, 0, 64, 64, nullptr, nullptr, wc.hInstance, nullptr);
	DXGI_SWAP_CHAIN_DESC sd{};
	sd.BufferCount = 1;
	sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	sd.OutputWindow = w;
	sd.SampleDesc.Count = 1;
	sd.Windowed = TRUE;
	sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
	IDXGISwapChain *sc = nullptr;
	ID3D11Device *dev = nullptr;
	ID3D11DeviceContext *ctx = nullptr;
	const HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION,
		&sd, &sc, &dev, nullptr, &ctx);
	bool ok = false;
	if (SUCCEEDED(hr) && sc)
	{
		void **vt = *reinterpret_cast<void ***>(sc);
		ok = MH_CreateHook(vt[8], reinterpret_cast<void *>(&present_hook), reinterpret_cast<void **>(&g_present_orig)) == MH_OK &&
			MH_CreateHook(vt[13], reinterpret_cast<void *>(&resize_hook), reinterpret_cast<void **>(&g_resize_orig)) == MH_OK &&
			MH_EnableHook(vt[8]) == MH_OK && MH_EnableHook(vt[13]) == MH_OK;
	}
	if (sc) sc->Release();
	if (ctx) ctx->Release();
	if (dev) dev->Release();
	DestroyWindow(w);
	UnregisterClassW(wc.lpszClassName, wc.hInstance);
	logf("overlay: %s", ok ? "hooked Present" : "could not hook Present (no settings panel)");
	if (!ok)
		warn_user(L"T7 Single Player Expansion is loaded, but its settings panel (F1) could not start.\n\n"
			L"Another overlay or graphics tool may be blocking it (ReShade, RivaTuner / MSI Afterburner, "
			L"Special K, ...). Turn it off and restart the game.\n\nDetails: Win64\\t7ghost\\t7ghost.log");
	return ok;
}

// worker thread: hotkey, profile reloads, "forget my habits"
void overlay_tick()
{
	static ULONGLONG last_toggle = 0;
	key_capture_tick();
	bool by_state = menu_key_pressed(), by_msg = g_menu_key_msg.exchange(false);
	if (g_key_capture)
		by_state = by_msg = false; // binding a key: the old one does not close the menu
	if (const int vk = g_key_release_vk)
	{
		if (GetAsyncKeyState(vk) & 0x8000)
			by_state = by_msg = false; // the key just bound is still down: it must not close the menu at once
		else
			g_key_release_vk = 0;
	}
	if ((by_state || by_msg) && GetTickCount64() - last_toggle > 300)
	{
		last_toggle = GetTickCount64();
		g_menu_open = !g_menu_open;
		logf("overlay: menu key (%s) -> panel %s (end-of-match menu state %d)", by_state ? "key state" : "window message",
			g_menu_open ? "open" : "closed", int(gbm::g_state));
	}
	if (g_spe_off)
		return; // 2026-12-25: the master switch is off - only the menu key
	if (g_forget_habits.exchange(false))
	{
		// swap in a fresh brain first: the old one saves its habit model while it learns and could
		// write the file straight back after we delete it
		g_brain = load_brain();
		Sleep(100);
		WIN32_FIND_DATAW fd;
		const HANDLE h = FindFirstFileW((g_dir + L"opponent_*.txt").c_str(), &fd);
		int n = 0;
		if (h != INVALID_HANDLE_VALUE)
		{
			do
				n += DeleteFileW((g_dir + fd.cFileName).c_str()) != 0;
			while (FindNextFileW(h, &fd));
			FindClose(h);
		}
		logf("overlay: forgot your habits (%d file(s) removed)", n);
		g_reload_brain = true; // the brain still holds the models in memory
	}
	// v2.0 W5 5.2: the Ghost files of the add-ons changed (a scan or a checkbox, addons::refresh_ghost): both Ghost
	// brains are built again (in use from the next fight) and the panel reads the profile list again
	if (addons::g_ghost_changed.exchange(false))
	{
		g_choices_stale = true, g_reload_brain = true;
		if (g_brain2.load())
		{
			ghost::Brain *b2 = load_brain();
			if (b2)
				b2->on_learn = nullptr, b2->on_model_changed = nullptr, b2->on_model_needed = nullptr;
			g_brain2 = b2; // the old one stays in memory like the first Ghost's: the game thread may still hold it
			logf("gvg: second Ghost Brain loaded again (add-ons changed)");
		}
	}
	if (g_reload_brain.exchange(false))
		g_brain = load_brain(), load_menu_key(); // old brain intentionally leaked: the game thread may still hold it
	// v2.0 W5 5.8: the add-ons' Ghost AI presets changed (a scan, a checkbox): the settings are read again - a preset
	// that was waiting for the first scan is applied now, one whose add-on is gone falls back to Challenging
	if (addons::g_presets_changed.exchange(false))
	{
		if (ghost::Brain *b = g_brain)
			read_ai_values(b->cfg);
		if (ghost::Brain *b2 = g_brain2.load())
			read_ai_values(b2->cfg);
	}
	addons::plugins_tick(); // v2.0 W5 5.5: the plugins' tick callbacks (~30 a second)
	{
		// v2.0 W5 5.10: the game's language changed in its options -> the Text add-ons' language files again (1 / s)
		static ULONGLONG lang_t = 0;
		if (const ULONGLONG now = GetTickCount64(); now - lang_t > 1000)
			lang_t = now, addons::text_lang_tick();
	}
}
