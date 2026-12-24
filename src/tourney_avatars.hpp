// v2.0 Ghost Tournament: profile pictures in the bracket boxes' square account-icon slots (author 2026-11-24).
//  - the player: their Steam avatar (the game's own steam_api64.dll: SteamFriends / SteamUser / SteamUtils, large avatar)
//  - a Ghost Player: t7ghost\tournament\pictures\<name>.png / .jpg / .jpeg (the name as in ghost_players.txt, minus the
//    characters Windows does not allow in file names: \ / : * ? " < > |; case does not matter). No file: the empty slot.
// How the online lobby does it (recon 2026-11-24): the avatar manager [exe+0x34D0B80] keeps a map id -> texture at +0x50
// (32-byte elements, the texture at +0x10). 0x3799D0(mgr, std::string id BY VALUE, TArray<uint8> *png) decodes PNG bytes
// with the engine's ImageWrapper (PNG only), makes a transient BGRA texture, roots it (never collected) and files it
// under id; 0x37A770(mgr, std::string id BY VALUE) finds it. The bracket shows it with 0x4E8F70(screen, idx, texture)
// (SetExternalTexture "Rep_AccountIcon<idx>", frame "PL<idx>"; nullptr = "Off"). Both callees free their id string:
// our ids stay under 16 characters (no heap). Pictures are cropped to a square, scaled to 128 x 128 and re-encoded as
// PNG with WIC first. Game thread only (texture creation).
#pragma once

namespace tavatar {

constexpr uintptr_t kAvatarMgr = 0x34D0B80;
constexpr UINT kSize = 128;

// WIC: any source bitmap -> a centered square crop, kSize x kSize, PNG bytes
bool to_png(IWICImagingFactory *f, IWICBitmapSource *src, std::vector<uint8_t> &out)
{
	UINT w = 0, h = 0;
	if (FAILED(src->GetSize(&w, &h)) || !w || !h)
		return false;
	const UINT side = (std::min)(w, h);
	IWICBitmapClipper *clip = nullptr;
	IWICBitmapScaler *sc = nullptr;
	IWICFormatConverter *cv = nullptr;
	IStream *st = nullptr;
	IWICBitmapEncoder *enc = nullptr;
	IWICBitmapFrameEncode *fr = nullptr;
	bool ok = false;
	const WICRect r{ INT((w - side) / 2), INT((h - side) / 2), INT(side), INT(side) };
	if (SUCCEEDED(f->CreateBitmapClipper(&clip)) && SUCCEEDED(clip->Initialize(src, &r)) &&
		SUCCEEDED(f->CreateBitmapScaler(&sc)) && SUCCEEDED(sc->Initialize(clip, kSize, kSize, WICBitmapInterpolationModeFant)) &&
		SUCCEEDED(f->CreateFormatConverter(&cv)) &&
		SUCCEEDED(cv->Initialize(sc, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) &&
		SUCCEEDED(CreateStreamOnHGlobal(nullptr, TRUE, &st)) && SUCCEEDED(f->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc)) &&
		SUCCEEDED(enc->Initialize(st, WICBitmapEncoderNoCache)) && SUCCEEDED(enc->CreateNewFrame(&fr, nullptr)) &&
		SUCCEEDED(fr->Initialize(nullptr)) && SUCCEEDED(fr->SetSize(kSize, kSize)))
	{
		WICPixelFormatGUID pf = GUID_WICPixelFormat32bppBGRA;
		if (SUCCEEDED(fr->SetPixelFormat(&pf)) && SUCCEEDED(fr->WriteSource(cv, nullptr)) && SUCCEEDED(fr->Commit()) &&
			SUCCEEDED(enc->Commit()))
		{
			HGLOBAL hg = nullptr;
			if (SUCCEEDED(GetHGlobalFromStream(st, &hg)) && hg)
			{
				STATSTG ss{};
				st->Stat(&ss, STATFLAG_NONAME);
				const size_t n = size_t(ss.cbSize.QuadPart);
				if (const void *p = GlobalLock(hg))
				{
					out.assign(static_cast<const uint8_t *>(p), static_cast<const uint8_t *>(p) + n);
					GlobalUnlock(hg);
					ok = n > 8;
				}
			}
		}
	}
	for (IUnknown *u : { (IUnknown *)fr, (IUnknown *)enc, (IUnknown *)st, (IUnknown *)cv, (IUnknown *)sc, (IUnknown *)clip })
		if (u)
			u->Release();
	return ok;
}
struct Com
{
	HRESULT hr;
	IWICImagingFactory *f = nullptr;
	Com() : hr(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))
	{
		CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f));
	}
	~Com()
	{
		if (f)
			f->Release();
		if (SUCCEEDED(hr))
			CoUninitialize();
	}
};
bool file_png(const std::wstring &path, std::vector<uint8_t> &out)
{
	Com c;
	if (!c.f)
		return false;
	IWICBitmapDecoder *d = nullptr;
	IWICBitmapFrameDecode *fr = nullptr;
	bool ok = SUCCEEDED(c.f->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d)) &&
		SUCCEEDED(d->GetFrame(0, &fr)) && to_png(c.f, fr, out);
	if (fr)
		fr->Release();
	if (d)
		d->Release();
	return ok;
}
bool rgba_png(const std::vector<uint8_t> &rgba, UINT w, UINT h, std::vector<uint8_t> &out)
{
	Com c;
	if (!c.f)
		return false;
	IWICBitmap *b = nullptr;
	const bool ok = SUCCEEDED(c.f->CreateBitmapFromMemory(w, h, GUID_WICPixelFormat32bppRGBA, w * 4, UINT(rgba.size()),
		const_cast<BYTE *>(rgba.data()), &b)) && to_png(c.f, b, out);
	if (b)
		b->Release();
	return ok;
}

// ---- the game's avatar manager
struct GStr { union { char buf[16]; char *ptr; }; uint64_t size, cap; };
GStr gstr(const std::string &s) // short ids only (SSO: nothing to free)
{
	GStr g{};
	const size_t n = (std::min)(s.size(), size_t(15));
	std::memcpy(g.buf, s.data(), n);
	g.buf[n] = 0, g.size = n, g.cap = 15;
	return g;
}
struct TArr { const uint8_t *data; int32_t num, max; };
uintptr_t mgr()
{
	uint64_t m = 0;
	return t7::rd(t7::exe_base() + kAvatarMgr, m) ? uintptr_t(m) : 0;
}
uintptr_t find(const std::string &id)
{
	const uintptr_t m = mgr();
	if (!m)
		return 0;
	GStr g = gstr(id);
	return gb::fn<uintptr_t(__fastcall *)(uintptr_t, GStr *)>(0x37A770)(m, &g);
}
uintptr_t make(const std::string &id, const std::vector<uint8_t> &png)
{
	const uintptr_t m = mgr();
	if (!m || png.empty())
		return 0;
	GStr g = gstr(id);
	TArr a{ png.data(), int32_t(png.size()), int32_t(png.size()) };
	gb::fn<void(__fastcall *)(uintptr_t, GStr *, TArr *)>(0x3799D0)(m, &g, &a);
	return find(id);
}

// The textures do NOT survive a fight (author's test 2026-11-24: back on the bracket the pictures were black or another
// image - the LT button prompt): only the PNG bytes are kept; the textures are made again for every new bracket screen
// (begin), never reused from an older one.
std::map<std::string, std::vector<uint8_t>> g_png; // our id -> PNG (empty = no picture)
std::map<std::string, uintptr_t> g_tex;            // our id -> texture, for the current bracket screen only
uintptr_t g_for_screen = 0;
unsigned g_gen = 0; // per bracket screen: the textures' ids are new each time (a used id is never filed again)
int g_steam_tries = 0;
// screen = tscreen::g_screen_no (a counter: a new bracket screen can sit at the old one's address - author's test
// 2026-11-24: the old, destroyed textures were used again and a box showed another image, a Yoshimitsu portrait)
void begin(uintptr_t screen)
{
	if (screen != g_for_screen)
		g_for_screen = screen, g_tex.clear(), ++g_gen;
}
// one texture per PLAYER (the movie has 8 pictures, Rep_AccountIcon0..7, one per player - tourney_screen.hpp set_avatar), per screen; every
// texture gets a never-used id (filing a picture again under an old id made the game remove the old entry, whose texture
// the fight had already destroyed - crash): "t7g" + a running number
unsigned g_made = 0;
int g_slot = -1; // the box being filled (set by the caller through for_slot)
uintptr_t tex(const std::string &id)
{
	const std::string key = id + "#" + std::to_string(g_slot);
	if (const auto it = g_tex.find(key); it != g_tex.end())
		return it->second;
	const auto p = g_png.find(id);
	uintptr_t t = 0;
	if (p != g_png.end() && !p->second.empty())
	{
		char gid[16];
		snprintf(gid, sizeof gid, "t7g%08x", ++g_made);
		t = make(gid, p->second);
	}
	g_tex[key] = t;
	return t;
}

std::wstring safe_name(const std::string &name)
{
	std::string s;
	for (char ch : name)
		if (!std::strchr("\\/:*?\"<>|", ch) && uint8_t(ch) >= 32)
			if (!(ch == ' ' && !s.empty() && s.back() == ' '))
				s += ch;
	while (!s.empty() && (s.back() == ' ' || s.back() == '.'))
		s.pop_back();
	while (!s.empty() && s.front() == ' ')
		s.erase(s.begin());
	const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
	std::wstring w(n > 0 ? n - 1 : 0, L'\0');
	if (n > 1)
		MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), n);
	return w;
}
// a Ghost Player's picture (the file read once per name per session)
uintptr_t ghost(const std::string &name)
{
	char id[16];
	snprintf(id, sizeof id, "t7g_%08x", unsigned(std::hash<std::string>{}(name)));
	if (!g_png.count(id))
	{
		std::vector<uint8_t> png;
		// W5 5.2: an add-on's picture for this name first (<its tournament folder>\pictures\), then ours
		std::vector<std::wstring> bases;
		for (const std::wstring &d : addons::ghost_files().tournament_dirs)
			bases.push_back(d + L"pictures\\" + safe_name(name));
		bases.push_back(g_dir + L"tournament\\pictures\\" + safe_name(name));
		bool found = false;
		for (const std::wstring &base : bases)
			for (const wchar_t *ext : { L".png", L".jpg", L".jpeg" })
				if (!found && GetFileAttributesW((base + ext).c_str()) != INVALID_FILE_ATTRIBUTES)
				{
					const bool ok = file_png(base + ext, png);
					logf("tourney: picture %ls %s%s", ext, ok ? "read" : "unreadable", &base == &bases.back() ? "" : " (add-on)");
					found = true;
				}
		g_png[id] = png;
	}
	return tex(id);
}
// the player's Steam avatar (Steam may still be fetching it: asked again on later fills, up to 20 times)
uintptr_t player()
{
	const auto it = g_png.find("t7g_me");
	if (it == g_png.end() || (it->second.empty() && g_steam_tries < 20))
	{
		++g_steam_tries;
		std::vector<uint8_t> png;
		const HMODULE m = GetModuleHandleW(L"steam_api64.dll");
		auto P = [m](const char *n) { return m ? GetProcAddress(m, n) : nullptr; };
		auto friends = reinterpret_cast<void *(*)()>(P("SteamFriends"));
		auto user = reinterpret_cast<void *(*)()>(P("SteamUser"));
		auto utils = reinterpret_cast<void *(*)()>(P("SteamUtils"));
		auto my_id = reinterpret_cast<uint64_t (*)(void *)>(P("SteamAPI_ISteamUser_GetSteamID"));
		auto large = reinterpret_cast<int (*)(void *, uint64_t)>(P("SteamAPI_ISteamFriends_GetLargeFriendAvatar"));
		auto size = reinterpret_cast<bool (*)(void *, int, uint32_t *, uint32_t *)>(P("SteamAPI_ISteamUtils_GetImageSize"));
		auto rgba = reinterpret_cast<bool (*)(void *, int, uint8_t *, int)>(P("SteamAPI_ISteamUtils_GetImageRGBA"));
		void *fr = friends ? friends() : nullptr, *us = user ? user() : nullptr, *ut = utils ? utils() : nullptr;
		if (fr && us && ut && my_id && large && size && rgba)
		{
			const int h = large(fr, my_id(us)); // 0 = no avatar, -1 = still loading
			uint32_t w = 0, hh = 0;
			if (h > 0 && size(ut, h, &w, &hh) && w && hh && w <= 1024 && hh <= 1024)
			{
				std::vector<uint8_t> px(size_t(w) * hh * 4);
				if (!rgba(ut, h, px.data(), int(px.size())) || !rgba_png(px, w, hh, png))
					png.clear();
			}
			logf("tourney: Steam avatar %s (try %d)", !png.empty() ? "read" : h < 0 ? "still loading" : "not available", g_steam_tries);
		}
		g_png["t7g_me"] = png;
		for (auto it = g_tex.begin(); it != g_tex.end();)
			it = it->first.rfind("t7g_me#", 0) == 0 ? g_tex.erase(it) : std::next(it);
	}
	return tex("t7g_me");
}

} // namespace tavatar
