// v2.0 W4 step 4.5a / 4.5c (2026-12-04): a Custom Slot's own Stage Select art. Included by stages_cs.hpp INSIDE
// namespace csf (it uses the scan's Mod list and pak reader).
//
// How the game finds a stage's art (the project log "W4 4.5 art + names"): the stage record's ART CODE (+0x10) names
//   /Game/UI_common/Texture2D/ReplaceImages/SS_ST_{S,L,RND,MAP,NAME}/SS_ST_X_<code>   (grid thumbnail, big still,
//   Random image, layout map, title) and the preview movie /Game/Movies/Ui/StageSelect_<code> (a CRI ManaTexture
//   whose MovieFilePath names the loose .usm). Several loaders read it (Stage Select set-up 0x52D840, 0x310EA0,
//   0x51F4C0, 0x544420) - so instead of rewriting paths in one loader, the assets are made to EXIST:
//  - every stage mod gets its own art code for this session (100, 101, ...: numeric, no leading zero, unused by the
//    game) and the 6 assets of that code are generated into a small pak (Win64\t7ghost\csf_art\csf_art_<n>.pak,
//    mounted by us; nothing in it has a vanilla path - online play never sees a change);
//  - an asset = a renamed copy of: the mod's own file for its base stage's art code (its stage pak or add-ons, the
//    add-ons winning), else the stage folder's thumbnail image (thumbnail.png / .jpg / .jpeg, any letter case - author
//    2026-12-05; grid thumbnail always; still / Random image when the
//    mod has none), else Infinite Azure's (vanilla art code 20). Author's answers 2026-12-03 / 12-04; layout map = the
//    mod's own else Infinite Azure's.
//  - the TITLE (4.5d, author 2026-12-05): the stage folder's title image (title.png / .jpg / .jpeg, any letter case;
//    fitted inside 872x104, transparency kept), else the mod's own, else GENERATED from the folder name in the
//    game's metal letters (stagetitle.hpp: letters cut from the vanilla titles + Xiaoyu's / Jack-7's names, other
//    characters drawn), else Infinite Azure's.
//  - 4.5e: a REPLACE with "Show custom stage name" ticked: the replaced stage's own title paths get the same title
//    (title image, else the mod's own from its stage pak, else generated) from a small name pak per stage
//    (csf_name_<n>.pak, a live entry of the mod: answers only while it replaces its stage, offline).
//  - renaming (checked on the vanilla / mod files): UE splits "SS_ST_L_21" into FName ("SS_ST_L", number 22), so
//    for such a source only the main export's name NUMBER changes; a leading-zero code ("SS_ST_L_02") is a plain
//    string -> that name-table entry becomes "SS_ST_L" and every offset after it moves (summary offsets, export
//    serial offsets, the texture's inline bulk-data offset) - like t7-riverside-stage tools/pkg.py.
//  - a Custom Slot record (write_records) gets its mod's art code only once the generated pak is mounted; any failure
//    leaves the base stage's art code (the art as before 4.5).
// Loaded packages stay cached by the engine for the session: codes are per mod KEY and never reused, a regenerated
// pak (new folder contents) mounts at a higher order; changed art of an already-shown code shows after a restart.

std::mutex g_art_mx;
std::map<std::wstring, int> g_art_code;          // mod key -> art code (assigned once per session)
std::map<std::wstring, int> g_art_ready;         // mod key -> art code whose assets are mounted
std::map<std::wstring, std::string> g_art_info;  // mod key -> what its art is made of (F1)
std::atomic<int> g_art_gen{ 0 };                 // mounted generations (part of the tables' signature)
int g_art_next = 100;

// ---- package rename
uint32_t rd_u32(const std::vector<uint8_t> &f, size_t o) { uint32_t v = 0; if (o + 4 <= f.size()) memcpy(&v, &f[o], 4); return v; }
int32_t rd_i32(const std::vector<uint8_t> &f, size_t o) { return int32_t(rd_u32(f, o)); }
void wr_i32(std::vector<uint8_t> &f, size_t o, int32_t v) { if (o + 4 <= f.size()) memcpy(&f[o], &v, 4); }

// inline bulk-data payload offsets inside an export: an int64 equal to its own position + 8 (flags, count, size before)
std::vector<size_t> bulk_fields(const std::vector<uint8_t> &f, size_t from, size_t to)
{
	std::vector<size_t> out;
	for (size_t q = from + 12; q + 8 <= to && q + 8 <= f.size(); ++q)
	{
		int64_t v;
		memcpy(&v, &f[q], 8);
		if (v == int64_t(q + 8))
			out.push_back(q);
	}
	return out;
}

// a name-table entry's two stored hashes (UE 4.14 FNameEntrySerialized; the loader makes its FNames WITH them, so a
// stale pair gives a second "SS_ST_L" that is not the requested one - the load never completes; author's freezes
// 2026-12-04, Riverside's renamed "SS_ST_L_02"): FCrc::Strihash_DEPRECATED (upper case, MSB-first 0x04C11DB7 table)
// and FCrc::StrCrc32 (each char as 4 bytes, reflected 0xEDB88320), low 16 bits each. Checked on vanilla / mod files.
void name_hashes(const std::string &s, uint16_t &non_case, uint16_t &case_kept)
{
	static uint32_t t_old[256], t_new[256];
	static const bool made = [] {
		for (uint32_t i = 0; i < 256; ++i)
		{
			uint32_t a = i << 24, b = i;
			for (int k = 0; k < 8; ++k)
				a = a & 0x80000000u ? (a << 1) ^ 0x04C11DB7u : a << 1, b = b & 1 ? (b >> 1) ^ 0xEDB88320u : b >> 1;
			t_old[i] = a, t_new[i] = b;
		}
		return true;
	}();
	(void)made;
	uint32_t h = 0, crc = 0xFFFFFFFFu;
	for (unsigned char ch : s)
	{
		const uint32_t u = (ch >= 'a' && ch <= 'z') ? ch - 32u : ch;
		h = ((h >> 8) & 0x00FFFFFFu) ^ t_old[(h ^ u) & 0xFF];
		uint32_t c = ch;
		for (int k = 0; k < 4; ++k)
			crc = (crc >> 8) ^ t_new[(crc ^ c) & 0xFF], c >>= 8;
	}
	non_case = uint16_t(h), case_kept = uint16_t(~crc);
}

// the package's main object (the export with no outer whose name starts with base) -> FName (base, code + 1)
bool rename_asset(std::vector<uint8_t> &f, const std::string &base, int code, bool texture, std::string &why)
{
	if (f.size() < 256 || rd_u32(f, 0) != 0x9E2A83C1u || rd_i32(f, 4) != -7 || rd_i32(f, 20) != 0)
		return why = "not a T7 (UE 4.14) package", false;
	size_t p = 28;
	const int32_t fl = rd_i32(f, p);
	p += 4 + (fl >= 0 ? size_t(fl) : size_t(-int64_t(fl)) * 2);
	const size_t S = p; // package flags; then 12 int32
	const int32_t ncount = rd_i32(f, S + 4), noff = rd_i32(f, S + 8), ecount = rd_i32(f, S + 20), eoff = rd_i32(f, S + 24);
	const int32_t icount = rd_i32(f, S + 28), ioff = rd_i32(f, S + 32);
	p = S + 52 + 16;
	const int32_t ngen = rd_i32(f, p);
	if (ngen < 0 || ngen > 64)
		return why = "unexpected summary", false;
	p += 4 + size_t(ngen) * 8 + 28;
	const int32_t ncomp = rd_i32(f, p + 4), naddl = rd_i32(f, p + 12);
	p += 16;
	if (ncomp != 0 || naddl < 0 || naddl > 64)
		return why = "unexpected summary", false;
	for (int i = 0; i < naddl; ++i)
	{
		const int32_t l = rd_i32(f, p);
		p += 4 + (l >= 0 ? size_t(l) : size_t(-int64_t(l)) * 2);
	}
	const size_t R = p; // asset registry offset, bulk data start (int64), world tile info, chunk ids, preload count / offset
	if (R + 28 > f.size() || ncount <= 0 || ncount > 4096 || ecount <= 0 || ecount > 256 || noff <= 0 ||
		size_t(eoff) + size_t(ecount) * 96 > f.size() || icount < 0 || size_t(ioff) + size_t(icount) * 28 > f.size())
		return why = "unexpected tables", false;
	std::vector<std::string> names;
	std::vector<std::pair<size_t, size_t>> ent; // position, length (FString + 4 hash bytes)
	for (size_t q = size_t(noff); int(names.size()) < ncount;)
	{
		const int32_t l = rd_i32(f, q);
		if (l <= 0 || l > 1024 || q + 8 + size_t(l) > f.size())
			return why = "unexpected name table", false;
		names.emplace_back(reinterpret_cast<const char *>(&f[q + 4]), size_t(l) - 1);
		ent.push_back({ q, 4 + size_t(l) + 4 });
		q += 4 + size_t(l) + 4;
	}
	int me = -1;
	for (int k = 0; k < ecount; ++k)
	{
		const size_t e = size_t(eoff) + size_t(k) * 96;
		const int32_t ni = rd_i32(f, e + 16);
		if (rd_i32(f, e + 12) == 0 && ni >= 0 && ni < ncount && names[size_t(ni)].rfind(base, 0) == 0)
		{
			if (me >= 0)
				return why = "two main objects", false;
			me = k;
		}
	}
	if (me < 0)
		return why = "no " + base + " object", false;
	size_t E = size_t(eoff) + size_t(me) * 96;
	const int32_t ni = rd_i32(f, E + 16);
	// texture: its pixels must be inside the package (inline bulk data), else they live in a file we do not copy
	std::vector<size_t> bulk;
	for (int k = 0; k < ecount; ++k)
	{
		const size_t e = size_t(eoff) + size_t(k) * 96;
		const int32_t sz = rd_i32(f, e + 28), off = rd_i32(f, e + 32);
		if (sz > 0 && off > 0)
			for (size_t q : bulk_fields(f, size_t(off), size_t(off) + size_t(sz)))
				bulk.push_back(q);
	}
	if (texture && bulk.empty())
		return why = "its pixels are not inside the package", false;
	int32_t newi = -1;
	for (int i = 0; i < ncount; ++i)
		if (names[size_t(i)] == base)
			newi = i;
	if (newi < 0)
	{
		// "SS_ST_L_02" (a plain string): the entry becomes "SS_ST_L" - only if nothing else uses it
		for (int k = 0; k < ecount; ++k)
			if (k != me && rd_i32(f, size_t(eoff) + size_t(k) * 96 + 16) == ni)
				return why = "its name is shared", false;
		for (int k = 0; k < icount; ++k)
			if (rd_i32(f, size_t(ioff) + size_t(k) * 28 + 20) == ni)
				return why = "its name is shared", false;
		const size_t at = ent[size_t(ni)].first, old_len = ent[size_t(ni)].second;
		std::vector<uint8_t> ne(4 + base.size() + 1 + 4, 0);
		const int32_t l = int32_t(base.size() + 1);
		memcpy(&ne[0], &l, 4), memcpy(&ne[4], base.data(), base.size());
		uint16_t h1 = 0, h2 = 0;
		name_hashes(base, h1, h2);
		memcpy(&ne[ne.size() - 4], &h1, 2), memcpy(&ne[ne.size() - 2], &h2, 2); // the new name's own hashes
		const int32_t d = int32_t(ne.size()) - int32_t(old_len);
		// offsets that point behind the entry move by d
		auto sh = [&](size_t pos) { const int32_t v = rd_i32(f, pos); if (v > int32_t(at)) wr_i32(f, pos, v + d); };
		for (size_t pos : { size_t(24), S + 16, S + 24, S + 32, S + 36, S + 44, S + 48, R, R + 12, R + 24 })
			sh(pos);
		int64_t bo;
		memcpy(&bo, &f[R + 4], 8);
		if (bo > int64_t(at))
			bo += d, memcpy(&f[R + 4], &bo, 8);
		for (int k = 0; k < ecount; ++k)
			sh(size_t(eoff) + size_t(k) * 96 + 32); // serial offsets (the table itself is behind the names: moved later)
		for (size_t q : bulk)
		{
			int64_t v;
			memcpy(&v, &f[q], 8), v += d, memcpy(&f[q], &v, 8);
		}
		f.erase(f.begin() + std::ptrdiff_t(at), f.begin() + std::ptrdiff_t(at + old_len));
		f.insert(f.begin() + std::ptrdiff_t(at), ne.begin(), ne.end());
		if (E > at)
			E = size_t(int64_t(E) + d);
		newi = ni;
	}
	wr_i32(f, E + 16, newi);
	wr_i32(f, E + 20, code + 1);
	return true;
}

// ---- the stage folder's thumbnail image: thumbnail.png, .jpg or .jpeg, any letter case (author 2026-12-05: also
// "Thumbnail.png", "thUmbNaiL.png"); the folder is listed and compared case-insensitively, so a folder with
// per-directory case sensitivity on works too. More than one: .png, then .jpg, then .jpeg. "" = none.
std::wstring find_image(const std::wstring &dir, const std::wstring &stem) // stem.png / .jpg / .jpeg (4.5d: "title" too)
{
	if (dir.empty())
		return L"";
	const std::wstring kNames[] = { stem + L".png", stem + L".jpg", stem + L".jpeg" };
	std::wstring found[3];
	WIN32_FIND_DATAW fd;
	const HANDLE h = FindFirstFileExW(lp(dir + L"*").c_str(), FindExInfoBasic, &fd, FindExSearchNameMatch, nullptr, 0);
	if (h == INVALID_HANDLE_VALUE)
		return L"";
	do
		if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
			for (int i = 0; i < 3; ++i)
				if (found[i].empty() && _wcsicmp(fd.cFileName, kNames[i].c_str()) == 0)
					found[i] = dir + fd.cFileName;
	while (FindNextFileW(h, &fd));
	FindClose(h);
	for (const std::wstring &f : found)
		if (!f.empty())
			return f;
	return L"";
}
std::wstring find_thumbnail(const std::wstring &dir) { return find_image(dir, L"thumbnail"); }

// ---- the thumbnail image -> a texture (the template's pixels replaced; same size and format). WIC decodes PNG and JPEG.
// cover = scaled to fill W x H, the centre kept (opaque pictures); else fitted INSIDE W x H, centred, transparency
// kept (4.5d title images; straight alpha, as the textures)
bool load_image(const std::wstring &path, UINT W, UINT H, std::vector<uint8_t> &bgra, bool cover, const std::vector<uint8_t> *mem = nullptr) // mem: the file's bytes
{
	const HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	IWICImagingFactory *fac = nullptr;
	IWICBitmapDecoder *dec = nullptr;
	IWICBitmapFrameDecode *fr = nullptr;
	IWICFormatConverter *cv = nullptr;
	IWICBitmapScaler *sc = nullptr;
	bool ok = false;
	UINT w = 0, h = 0;
	if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&fac))) &&
		SUCCEEDED(mem ? mmedia::wic_decoder(fac, *mem, &dec) : fac->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec)) &&
		SUCCEEDED(dec->GetFrame(0, &fr)) && SUCCEEDED(fr->GetSize(&w, &h)) && w && h &&
		SUCCEEDED(fac->CreateFormatConverter(&cv)) &&
		SUCCEEDED(cv->Initialize(fr, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)))
	{
		if (cover) // scale so both sides fill, then the centre
		{
			const double s = std::max(double(W) / w, double(H) / h);
			const UINT sw = std::max(W, UINT(w * s + 0.999)), sh = std::max(H, UINT(h * s + 0.999));
			if (SUCCEEDED(fac->CreateBitmapScaler(&sc)) && SUCCEEDED(sc->Initialize(cv, sw, sh, WICBitmapInterpolationModeFant)))
			{
				bgra.assign(size_t(W) * H * 4, 0);
				const WICRect r{ INT((sw - W) / 2), INT((sh - H) / 2), INT(W), INT(H) };
				ok = SUCCEEDED(sc->CopyPixels(&r, W * 4, UINT(bgra.size()), bgra.data()));
			}
		}
		else // fit inside, centred, the rest transparent
		{
			const double s = std::min(double(W) / w, double(H) / h);
			const UINT sw = std::clamp(UINT(w * s + 0.5), 1u, W), sh = std::clamp(UINT(h * s + 0.5), 1u, H);
			std::vector<uint8_t> tmp(size_t(sw) * sh * 4);
			if (SUCCEEDED(fac->CreateBitmapScaler(&sc)) && SUCCEEDED(sc->Initialize(cv, sw, sh, WICBitmapInterpolationModeFant)) &&
				SUCCEEDED(sc->CopyPixels(nullptr, sw * 4, UINT(tmp.size()), tmp.data())))
			{
				bgra.assign(size_t(W) * H * 4, 0);
				const UINT ox = (W - sw) / 2, oy = (H - sh) / 2;
				for (UINT y = 0; y < sh; ++y)
					memcpy(&bgra[(size_t(oy + y) * W + ox) * 4], &tmp[size_t(y) * sw * 4], size_t(sw) * 4);
				ok = true;
			}
		}
	}
	for (IUnknown *u : { (IUnknown *)sc, (IUnknown *)cv, (IUnknown *)fr, (IUnknown *)dec, (IUnknown *)fac })
		if (u)
			u->Release();
	if (SUCCEEDED(co))
		CoUninitialize();
	return ok;
}
bool load_png_cover(const std::wstring &path, UINT W, UINT H, std::vector<uint8_t> &bgra) { return load_image(path, W, H, bgra, true); }

uint16_t to565(int r, int g, int b) { return uint16_t(((r * 31 + 127) / 255) << 11 | ((g * 63 + 127) / 255) << 5 | ((b * 31 + 127) / 255)); }
void from565(uint16_t c, int &r, int &g, int &b) { r = (c >> 11) * 255 / 31, g = ((c >> 5) & 63) * 255 / 63, b = (c & 31) * 255 / 31; }

// one 4x4 colour block (BGRA pixels) -> 8 bytes (4-colour mode)
void dxt_color(const uint8_t px[16][4], uint8_t *out)
{
	int lo[3] = { 255, 255, 255 }, hi[3] = { 0, 0, 0 };
	for (int i = 0; i < 16; ++i)
		for (int c = 0; c < 3; ++c)
			lo[c] = std::min(lo[c], int(px[i][2 - c])), hi[c] = std::max(hi[c], int(px[i][2 - c])); // r, g, b
	for (int c = 0; c < 3; ++c) // inset the box a little (less banding)
	{
		const int in = (hi[c] - lo[c]) / 16;
		lo[c] += in, hi[c] -= in;
	}
	uint16_t c0 = to565(hi[0], hi[1], hi[2]), c1 = to565(lo[0], lo[1], lo[2]);
	if (c0 < c1)
		std::swap(c0, c1);
	int pal[4][3];
	from565(c0, pal[0][0], pal[0][1], pal[0][2]), from565(c1, pal[1][0], pal[1][1], pal[1][2]);
	for (int c = 0; c < 3; ++c)
		pal[2][c] = (2 * pal[0][c] + pal[1][c]) / 3, pal[3][c] = (pal[0][c] + 2 * pal[1][c]) / 3;
	uint32_t idx = 0;
	if (c0 != c1)
		for (int i = 0; i < 16; ++i)
		{
			int best = 0, bd = INT_MAX;
			for (int k = 0; k < 4; ++k)
			{
				const int dr = px[i][2] - pal[k][0], dg = px[i][1] - pal[k][1], db = px[i][0] - pal[k][2];
				const int dd = dr * dr + dg * dg + db * db;
				if (dd < bd)
					bd = dd, best = k;
			}
			idx |= uint32_t(best) << (2 * i);
		}
	memcpy(out, &c0, 2), memcpy(out + 2, &c1, 2), memcpy(out + 4, &idx, 4);
}

void dxt_alpha(const uint8_t px[16][4], uint8_t *out)
{
	int a0 = 0, a1 = 255;
	for (int i = 0; i < 16; ++i)
		a0 = std::max(a0, int(px[i][3])), a1 = std::min(a1, int(px[i][3]));
	out[0] = uint8_t(a0), out[1] = uint8_t(a1);
	uint64_t idx = 0;
	if (a0 != a1)
	{
		int pal[8] = { a0, a1 };
		for (int k = 1; k < 7; ++k)
			pal[k + 1] = ((7 - k) * a0 + k * a1) / 7;
		for (int i = 0; i < 16; ++i)
		{
			int best = 0, bd = INT_MAX;
			for (int k = 0; k < 8; ++k)
				if (abs(px[i][3] - pal[k]) < bd)
					bd = abs(px[i][3] - pal[k]), best = k;
			idx |= uint64_t(best) << (3 * i);
		}
	}
	memcpy(out + 2, &idx, 6);
}

// the largest inline mip of a DXT1 / DXT5 / B8G8R8A8 / BC7 texture: its size and where its pixels are (after a mip's
// pixels come its width and height; checked against the byte count of the format)
bool find_mip(const std::vector<uint8_t> &f, UINT &W, UINT &H, size_t &at, char &fmt)
{
	const std::string s(f.begin(), f.end());
	const bool d1 = s.find("PF_DXT1") != std::string::npos, d5 = s.find("PF_DXT5") != std::string::npos;
	const bool raw = s.find("PF_B8G8R8A8") != std::string::npos, b7 = s.find("PF_BC7") != std::string::npos;
	if (int(d1) + int(d5) + int(raw) + int(b7) != 1)
		return false;
	fmt = d1 ? '1' : d5 ? '5' : raw ? 'r' : '7';
	W = H = 0;
	for (size_t q : bulk_fields(f, 0, f.size()))
	{
		const int32_t size = rd_i32(f, q - 4);
		if (size <= 0 || q + 8 + size_t(size) + 8 > f.size())
			continue;
		const int32_t w = rd_i32(f, q + 8 + size_t(size)), h = rd_i32(f, q + 12 + size_t(size));
		if (w <= 0 || h <= 0 || w > 8192 || h > 8192)
			continue;
		const size_t need = raw ? size_t(w) * h * 4 : size_t((w + 3) / 4) * ((h + 3) / 4) * (d1 ? 8 : 16);
		if (size_t(size) == need && size_t(w) * h > size_t(W) * H)
			W = UINT(w), H = UINT(h), at = q + 8;
	}
	return W != 0;
}

// BGRA w x h -> W x H (the whole picture, each new pixel = the average of the area it covers)
std::vector<uint8_t> resize_bgra(const std::vector<uint8_t> &in, UINT w, UINT h, UINT W, UINT H)
{
	std::vector<uint8_t> out(size_t(W) * H * 4);
	for (UINT y = 0; y < H; ++y)
		for (UINT x = 0; x < W; ++x)
		{
			const double x0 = double(x) * w / W, x1 = double(x + 1) * w / W, y0 = double(y) * h / H, y1 = double(y + 1) * h / H;
			double sum[4] = {}, area = 0;
			for (UINT sy = UINT(y0); sy < h && sy < y1; ++sy)
				for (UINT sx = UINT(x0); sx < w && sx < x1; ++sx)
				{
					const double a = (std::min(x1, sx + 1.0) - std::max(x0, double(sx))) * (std::min(y1, sy + 1.0) - std::max(y0, double(sy)));
					if (a <= 0)
						continue;
					const uint8_t *px = &in[(size_t(sy) * w + sx) * 4];
					for (int c = 0; c < 4; ++c)
						sum[c] += a * px[c];
					area += a;
				}
			for (int c = 0; c < 4; ++c)
				out[(size_t(y) * W + x) * 4 + c] = uint8_t(area > 0 ? std::min(255.0, sum[c] / area + 0.5) : 0);
		}
	return out;
}

// BC7 pixels -> BGRA, decoded by the graphics driver on a small device of our own (the game's is not touched): a compute
// shader copies the texture's texels as they are (no sRGB step). Season 4 pictures and some mods use BC7.
bool decode_bc7(const uint8_t *src, UINT w, UINT h, std::vector<uint8_t> &bgra)
{
	const UINT aw = (w + 3) & ~3u, ah = (h + 3) & ~3u;
	ID3D11Device *dev = nullptr;
	ID3D11DeviceContext *ctx = nullptr;
	const D3D_FEATURE_LEVEL want = D3D_FEATURE_LEVEL_11_0;
	for (const D3D_DRIVER_TYPE t : { D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP })
		if (SUCCEEDED(D3D11CreateDevice(nullptr, t, nullptr, 0, &want, 1, D3D11_SDK_VERSION, &dev, nullptr, &ctx)))
			break;
	if (!dev || !ctx)
		return false;
	static const char kHlsl[] = "Texture2D<float4> t : register(t0); RWTexture2D<unorm float4> u : register(u0);"
		"[numthreads(8, 8, 1)] void cs(uint3 i : SV_DispatchThreadID) { u[i.xy] = t.Load(int3(i.xy, 0)); }";
	ID3DBlob *code = nullptr;
	ID3D11ComputeShader *cs = nullptr;
	ID3D11Texture2D *in = nullptr, *out = nullptr, *read = nullptr;
	ID3D11ShaderResourceView *srv = nullptr;
	ID3D11UnorderedAccessView *uav = nullptr;
	D3D11_TEXTURE2D_DESC d{ aw, ah, 1, 1, DXGI_FORMAT_BC7_UNORM, { 1, 0 }, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE, 0, 0 };
	const D3D11_SUBRESOURCE_DATA sd{ src, aw / 4 * 16, 0 };
	D3D11_TEXTURE2D_DESC o{ aw, ah, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_UNORDERED_ACCESS, 0, 0 };
	D3D11_TEXTURE2D_DESC r = o;
	r.Usage = D3D11_USAGE_STAGING, r.BindFlags = 0, r.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
	bool ok = SUCCEEDED(D3DCompile(kHlsl, sizeof kHlsl - 1, "bc7", nullptr, nullptr, "cs", "cs_5_0", 0, 0, &code, nullptr)) &&
		SUCCEEDED(dev->CreateComputeShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &cs)) &&
		SUCCEEDED(dev->CreateTexture2D(&d, &sd, &in)) && SUCCEEDED(dev->CreateTexture2D(&o, nullptr, &out)) &&
		SUCCEEDED(dev->CreateTexture2D(&r, nullptr, &read)) && SUCCEEDED(dev->CreateShaderResourceView(in, nullptr, &srv)) &&
		SUCCEEDED(dev->CreateUnorderedAccessView(out, nullptr, &uav));
	D3D11_MAPPED_SUBRESOURCE m{};
	if (ok)
	{
		ctx->CSSetShader(cs, nullptr, 0), ctx->CSSetShaderResources(0, 1, &srv), ctx->CSSetUnorderedAccessViews(0, 1, &uav, nullptr);
		ctx->Dispatch((aw + 7) / 8, (ah + 7) / 8, 1);
		ctx->CopyResource(read, out);
		ok = SUCCEEDED(ctx->Map(read, 0, D3D11_MAP_READ, 0, &m));
	}
	if (ok)
	{
		for (UINT y = 0; y < h; ++y)
			for (UINT x = 0; x < w; ++x)
			{
				const uint8_t *px = static_cast<const uint8_t *>(m.pData) + size_t(y) * m.RowPitch + size_t(x) * 4;
				uint8_t *to = &bgra[(size_t(y) * w + x) * 4];
				to[0] = px[2], to[1] = px[1], to[2] = px[0]; // alpha stays 255
			}
		ctx->Unmap(read, 0);
	}
	for (IUnknown *u : { (IUnknown *)uav, (IUnknown *)srv, (IUnknown *)read, (IUnknown *)out, (IUnknown *)in, (IUnknown *)cs, (IUnknown *)code, (IUnknown *)ctx, (IUnknown *)dev })
		if (u)
			u->Release();
	return ok;
}

// a DXT1 / DXT5 / B8G8R8A8 / BC7 texture of any size -> an opaque W x H BGRA picture (the mod's own still for its still
// preview movie; its own grid thumbnail when that is not 140 x 76)
bool get_picture(const std::vector<uint8_t> &f, UINT W, UINT H, std::vector<uint8_t> &bgra, std::string &why)
{
	UINT w = 0, h = 0;
	size_t at = 0;
	char fmt = 0;
	if (!find_mip(f, w, h, at, fmt))
		return why = "its picture's pixels not found", false;
	bgra.assign(size_t(w) * h * 4, 255);
	const uint8_t *src = &f[at];
	if (fmt == '7')
	{
		if (!decode_bc7(src, w, h, bgra))
			return why = "its BC7 picture could not be decoded", false;
	}
	else if (fmt == 'r')
		for (size_t i = 0; i < size_t(w) * h; ++i)
			memcpy(&bgra[i * 4], src + i * 4, 3); // alpha stays 255
	else
		for (size_t by = 0; by < (h + 3) / 4; ++by)
			for (size_t bx = 0; bx < (w + 3) / 4; ++bx)
			{
				if (fmt == '5')
					src += 8; // alpha: opaque
				uint16_t c0, c1;
				memcpy(&c0, src, 2), memcpy(&c1, src + 2, 2);
				int p[4][3];
				from565(c0, p[0][0], p[0][1], p[0][2]), from565(c1, p[1][0], p[1][1], p[1][2]);
				for (int k = 0; k < 3; ++k)
					if (c0 > c1 || fmt == '5')
						p[2][k] = (2 * p[0][k] + p[1][k]) / 3, p[3][k] = (p[0][k] + 2 * p[1][k]) / 3;
					else
						p[2][k] = (p[0][k] + p[1][k]) / 2, p[3][k] = 0;
				uint32_t idx;
				memcpy(&idx, src + 4, 4);
				src += 8;
				for (int i = 0; i < 16; ++i)
				{
					const size_t x = bx * 4 + i % 4, y = by * 4 + i / 4;
					if (x >= w || y >= h)
						continue;
					const int *px = p[(idx >> (2 * i)) & 3];
					uint8_t *d = &bgra[(y * w + x) * 4];
					d[0] = uint8_t(px[2]), d[1] = uint8_t(px[1]), d[2] = uint8_t(px[0]); // from565 = r, g, b
				}
			}
	if (w != W || h != H)
		bgra = resize_bgra(bgra, w, h, W, H);
	return true;
}

// the template texture (a renamed copy, one mip, inline pixels) gets the picture; false = not a format handled here
bool put_picture(std::vector<uint8_t> &f, const std::vector<uint8_t> &bgra, UINT W, UINT H, std::string &why)
{
	bool dxt1 = false, dxt5 = false, raw = false, bc7 = false;
	{
		const std::string s(f.begin(), f.end());
		dxt1 = s.find("PF_DXT1") != std::string::npos, dxt5 = s.find("PF_DXT5") != std::string::npos;
		raw = s.find("PF_B8G8R8A8") != std::string::npos; // 4.5d: the titles (patch pak, 872x104)
		bc7 = s.find("PF_BC7") != std::string::npos;      // W5 5.10 C: season 4's names, the titles of stages 26..32
	}
	if (int(dxt1) + int(dxt5) + int(raw) + int(bc7) != 1)
		return why = "template format", false;
	if (bgra.size() < size_t(W) * H * 4)
		return why = "picture size", false;
	const size_t bw = (W + 3) / 4, bh = (H + 3) / 4, need = raw ? size_t(W) * H * 4 : bw * bh * (dxt5 || bc7 ? 16 : 8);
	if (raw && bgra.size() >= need)
		for (size_t q : bulk_fields(f, 0, f.size()))
		{
			int32_t size = 0;
			memcpy(&size, &f[q - 4], 4);
			if (size_t(size) == need && q + 8 + need <= f.size())
				return memcpy(&f[q + 8], bgra.data(), need), true;
		}
	if (raw)
		return why = "template pixels not found", false;
	// the payload: the inline bulk field whose size is this mip's
	for (size_t q : bulk_fields(f, 0, f.size()))
	{
		int32_t size = 0;
		memcpy(&size, &f[q - 4], 4);
		if (size_t(size) != need || q + 8 + need > f.size())
			continue;
		uint8_t *dst = &f[q + 8];
		if (bc7)
			return bc7w::encode(bgra.data(), W, H, dst), true;
		for (size_t by = 0; by < bh; ++by)
			for (size_t bx = 0; bx < bw; ++bx)
			{
				uint8_t px[16][4];
				for (int i = 0; i < 16; ++i)
				{
					const size_t x = std::min<size_t>(bx * 4 + i % 4, W - 1), y = std::min<size_t>(by * 4 + i / 4, H - 1);
					memcpy(px[i], &bgra[(y * W + x) * 4], 4);
				}
				if (dxt5)
					dxt_alpha(px, dst), dst += 8;
				dxt_color(px, dst), dst += 8;
			}
		return true;
	}
	return why = "template pixels not found", false;
}

// ---- reading files out of paks
struct PakFile { std::wstring pak; uint64_t off = 0, size = 0; uint32_t comp = 0; std::string name; }; // name: vanilla_ui() only

// "../../../TekkenGame/Content/UI_common/..." -> "ui_common/..." (lower case); "" if not under Content
std::string content_rel(const std::string &n)
{
	std::string l = n;
	for (char &c : l)
		c = char(tolower(c));
	const size_t i = l.find("/content/");
	return i == std::string::npos ? "" : l.substr(i + 9);
}

bool read_pak_file(const PakFile &pf, std::vector<uint8_t> &out)
{
	if (pf.size > (64u << 20))
		return false;
	if (pf.comp) // 2026-12-26: a zlib-compressed pak (many stage mods): before, its own art was left out
	{
		std::string err;
		return stlay::read_entry(lp(pf.pak), pf.off, out, err);
	}
	HANDLE h = CreateFileW(lp(pf.pak).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
	if (h == INVALID_HANDLE_VALUE)
		return false;
	uint8_t hdr[53];
	DWORD got = 0;
	LARGE_INTEGER li;
	li.QuadPart = LONGLONG(pf.off);
	bool ok = SetFilePointerEx(h, li, nullptr, FILE_BEGIN) && ReadFile(h, hdr, sizeof hdr, &got, nullptr) && got == sizeof hdr;
	uint64_t hsize = 0;
	uint32_t hcomp = 1;
	if (ok)
		memcpy(&hsize, hdr + 8, 8), memcpy(&hcomp, hdr + 24, 4);
	ok = ok && hsize == pf.size && hcomp == 0; // the entry header in front of the data matches the index
	if (ok)
	{
		out.resize(size_t(pf.size));
		ok = ReadFile(h, out.data(), DWORD(out.size()), &got, nullptr) && got == out.size();
	}
	CloseHandle(h);
	return ok;
}

// files of interest of some paks (later paks win): content-relative lower-case name -> where
void index_paks(const std::vector<std::wstring> &paks, const std::set<std::string> &want, std::map<std::string, PakFile> &out)
{
	for (const std::wstring &p : paks)
		pak_index(p, [&](const std::string &n, uint64_t off, uint64_t size, uint32_t comp) {
			const std::string r = content_rel(n);
			if (want.count(r))
				out[r] = { p, off, size, comp };
		});
}

// vanilla art code of a stage id (stage_list_console.bin, read only)
std::string vanilla_art_code(int id)
{
	const std::wstring path = win64_dir() + L"..\\..\\Content\\Binary\\list\\stage_list_console.bin";
	FILE *f = _wfopen(lp(path).c_str(), L"rb");
	if (!f)
		return "";
	std::vector<uint8_t> d;
	fseek(f, 0, SEEK_END), d.resize(size_t(ftell(f))), fseek(f, 0, SEEK_SET);
	const bool ok = fread(d.data(), 1, d.size(), f) == d.size();
	fclose(f);
	if (!ok || d.size() < 0x10)
		return "";
	uint16_t cnt = 0;
	memcpy(&cnt, &d[8], 2);
	for (size_t r = 0; r < cnt && 0x10 + (r + 1) * 0x50 <= d.size(); ++r)
	{
		const size_t o = 0x10 + r * 0x50;
		uint64_t so = 0;
		memcpy(&so, &d[o + 0x10], 8);
		if (d[o] == id && so && so < d.size() && memchr(&d[size_t(so)], 0, d.size() - size_t(so)))
			return reinterpret_cast<const char *>(&d[size_t(so)]);
	}
	return "";
}

// ---- pak writer (v3, uncompressed, mount ../../../ - as t7-riverside-stage tools/mkpak.py)
bool sha1(const uint8_t *data, size_t n, uint8_t out[20])
{
	BCRYPT_ALG_HANDLE alg = nullptr;
	BCRYPT_HASH_HANDLE h = nullptr;
	bool ok = BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA1_ALGORITHM, nullptr, 0) == 0 &&
		BCryptCreateHash(alg, &h, nullptr, 0, nullptr, 0, 0) == 0 && BCryptHashData(h, const_cast<PUCHAR>(data), ULONG(n), 0) == 0 &&
		BCryptFinishHash(h, out, 20, 0) == 0;
	if (h)
		BCryptDestroyHash(h);
	if (alg)
		BCryptCloseAlgorithmProvider(alg, 0);
	return ok;
}

bool write_pak(const std::wstring &path, const std::vector<std::pair<std::string, std::vector<uint8_t>>> &files)
{
	std::vector<uint8_t> out, ix;
	auto put = [](std::vector<uint8_t> &v, const void *p, size_t n) { v.insert(v.end(), (const uint8_t *)p, (const uint8_t *)p + n); };
	auto fstr = [&](std::vector<uint8_t> &v, const std::string &s) { const int32_t l = int32_t(s.size() + 1); put(v, &l, 4); put(v, s.c_str(), s.size() + 1); };
	auto entry = [&](std::vector<uint8_t> &v, uint64_t off, uint64_t size, const uint8_t sha[20]) {
		const uint64_t z[3] = { off, size, size };
		const uint32_t comp = 0, block = 0;
		const uint8_t enc = 0;
		put(v, z, 24), put(v, &comp, 4), put(v, sha, 20), put(v, &enc, 1), put(v, &block, 4);
	};
	fstr(ix, "../../../");
	const int32_t cnt = int32_t(files.size());
	put(ix, &cnt, 4);
	for (const auto &[rel, data] : files)
	{
		uint8_t sha[20];
		if (!sha1(data.data(), data.size(), sha))
			return false;
		const uint64_t off = out.size();
		entry(out, 0, data.size(), sha);
		put(out, data.data(), data.size());
		fstr(ix, rel);
		entry(ix, off, data.size(), sha);
	}
	const uint64_t ioff = out.size(), isize = ix.size();
	uint8_t ish[20];
	if (!sha1(ix.data(), ix.size(), ish))
		return false;
	put(out, ix.data(), ix.size());
	const uint32_t magic = 0x5A6F12E1, ver = 3;
	put(out, &magic, 4), put(out, &ver, 4), put(out, &ioff, 8), put(out, &isize, 8), put(out, ish, 20);
	FILE *f = _wfopen(lp(path).c_str(), L"wb");
	if (!f)
		return false;
	const bool ok = fwrite(out.data(), 1, out.size(), f) == out.size();
	return fclose(f) == 0 && ok;
}

// ---- the game's own UI pictures and Stage Select movies (its first paks, the patch pak winning), indexed once per
// session, and the title letters cut from them (4.5d). W5 5.10 C: shared with the Text add-ons' name pictures
// (addons_names.hpp), which run on another thread - g_artwork_mx is held by whoever uses either.
std::mutex g_artwork_mx;
const std::map<std::string, PakFile> &vanilla_ui()
{
	static std::map<std::string, PakFile> ix;
	if (ix.empty())
	{
		const std::wstring paks_dir = win64_dir() + L"..\\..\\Content\\Paks\\";
		for (const wchar_t *p : { L"pakchunk0-WindowsNoEditor.pak", L"pakchunk0-WindowsNoEditor_P.pak" })
			pak_index(paks_dir + p, [&](const std::string &n, uint64_t off, uint64_t size, uint32_t comp) {
				const std::string r = content_rel(n);
				if (r.rfind("ui_common/texture2d/replaceimages/", 0) == 0 || r.rfind("movies/ui/stageselect_", 0) == 0 ||
					r.rfind("ui_common/flash/sw_ui_result_lightning/tresurebox_rainbow_", 0) == 0) // + W6 step 5: the chest pictures
					ix[r] = { paks_dir + p, off, size, comp, n };
			});
	}
	return ix;
}
sttitle::Library &art_letters()
{
	static sttitle::Library letters; // built once per session
	static bool built = false;
	if (!built)
	{
		built = true;
		const std::map<std::string, PakFile> &ix = vanilla_ui();
		std::vector<std::vector<uint8_t>> src;
		for (const sttitle::Source &s : sttitle::kSources)
		{
			std::string rel = std::string("ui_common/texture2d/replaceimages/") + s.group + "/" + s.asset + ".uasset";
			for (char &c : rel)
				c = char(tolower(c));
			src.emplace_back();
			if (auto it = ix.find(rel); it != ix.end())
				read_pak_file(it->second, src.back());
		}
		sttitle::build(letters, src);
		logf("csf: art: title letters: %s", letters.log.c_str());
	}
	return letters;
}

std::wstring wide_utf8(const std::string &s)
{
	std::wstring w(s.size(), L'\0');
	w.resize(size_t(MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), int(w.size()))));
	return w;
}
// a Text add-on's own title picture, for the art signature: its path, size and time ("" = none)
std::string title_image_sig(const std::string &path)
{
	WIN32_FILE_ATTRIBUTE_DATA a{};
	if (path.empty() || !GetFileAttributesExW(lp(wide_utf8(path)).c_str(), GetFileExInfoStandard, &a))
		return path;
	return path + ":" + std::to_string(a.nFileSizeLow) + ":" + std::to_string(a.ftLastWriteTime.dwLowDateTime);
}

// a name (UTF-8) -> a title's letters: capitals, as every title
std::u32string title_text(const std::string &name)
{
	std::wstring up(name.size(), L'\0');
	up.resize(size_t(MultiByteToWideChar(CP_UTF8, 0, name.data(), int(name.size()), up.data(), int(up.size()))));
	if (!up.empty())
		CharUpperBuffW(up.data(), DWORD(up.size()));
	std::u32string u;
	for (size_t i = 0; i < up.size(); ++i) // UTF-16 -> code points
	{
		char32_t c = up[i];
		if (c >= 0xD800 && c < 0xDC00 && i + 1 < up.size())
			c = 0x10000 + ((c - 0xD800) << 10) + (up[++i] - 0xDC00);
		u += c;
	}
	return u;
}

// the .usm files a movie package names ("Custom/Helipad.usm"), as written (relative to Content\\Movies)
std::vector<std::string> usm_names(const std::vector<uint8_t> &f)
{
	std::vector<std::string> out;
	for (size_t i = 4; i + 4 <= f.size(); ++i)
		if (f[i] == '.' && _strnicmp(reinterpret_cast<const char *>(&f[i]), ".usm", 4) == 0)
		{
			size_t a = i;
			while (a > 0 && f[a - 1] >= 0x20 && f[a - 1] < 0x7F)
				--a;
			if (std::string n(f.begin() + std::ptrdiff_t(a), f.begin() + std::ptrdiff_t(i + 4)); a < i && std::find(out.begin(), out.end(), n) == out.end())
				out.push_back(std::move(n));
		}
	return out;
}

// ---- the generation (scan thread, after the stage paks are mounted; W5 5.10 C: again when the names the Text add-ons
// give stage mods / stages change - see regen_art)
std::string g_art_sig; // what the mounted pak was built from (scan thread only)
std::map<std::wstring, std::string> g_name_sig; // 4.5e: mod key -> what its name pak was built from (scan thread only)

// a still preview movie for one Custom Slot: the still (the thumbnail image, or the mod's own SS_ST_L texture) -> csf_art\
// StageSelect_<xy>.usm (xy: 2 characters, so the package's path keeps its length). Returns the file name ("" = failed).
constexpr const char *kFromThumb = "thumbnail image"; // an art piece made from the stage folder's thumbnail image

template <class JobT>
std::string still_preview(const JobT &j, int code, const std::string &still_from, const std::map<std::string, PakFile> &own,
	const std::wstring &png, std::vector<uint8_t> &tpl, const std::wstring &dir, std::map<std::wstring, std::wstring> &previews,
	std::string &err)
{
	if (!jbx::g_active && !g_own_cfw) // nothing would serve it: a missing .usm hangs Stage Select
		return err = "no loose-movie hook", "";
	const int n = code - 100;
	if (n < 0 || n >= 10 * 36)
		return err = "art code out of range", "";
	static const char kB36[] = "0123456789abcdefghijklmnopqrstuvwxyz";
	const std::string name = std::string("StageSelect_") + char('q' + n / 36) + kB36[n % 36] + ".usm";
	std::vector<uint8_t> bgra;
	if (still_from == kFromThumb)
	{
		if (!load_png_cover(png, 1280, 720, bgra))
			return err = "the thumbnail image unreadable", "";
	}
	else
	{
		const std::string base = vanilla_art_code(j.stage_id);
		std::string lowbase = base;
		for (char &ch : lowbase)
			ch = char(tolower(ch));
		auto it = own.find("ui_common/texture2d/replaceimages/ss_st_l/ss_st_l_" + lowbase + ".uasset");
		std::vector<uint8_t> f;
		if (it == own.end() || !read_pak_file(it->second, f))
			return err = "own still unreadable", "";
		if (!get_picture(f, 1280, 720, bgra, err))
			return "";
	}
	if (tpl.empty())
	{
		const std::wstring p = win64_dir() + L"..\\..\\Content\\Movies\\Ui\\StageSelect_20.usm";
		if (FILE *fp = _wfopen(lp(p).c_str(), L"rb"))
		{
			fseek(fp, 0, SEEK_END);
			const long sz = ftell(fp);
			fseek(fp, 0, SEEK_SET);
			if (sz > 0 && sz < 64 << 20)
			{
				tpl.resize(size_t(sz));
				if (fread(tpl.data(), 1, tpl.size(), fp) != tpl.size())
					tpl.clear();
			}
			fclose(fp);
		}
		if (tpl.empty())
			return err = "Infinite Azure's StageSelect_20.usm unreadable", "";
	}
	// the game's preview: 1280x720, 30 fps (rate code 5), 360 pictures; VBV 304 (its sequence header); the picture
	// stays under its largest (289292 bytes, the container's buffer sizes)
	const stillmv::Stream st = stillmv::encode(bgra, 1280, 720, 360, 5, 304, 280000);
	if (st.pictures.empty() || st.pictures[0].size() > 280000)
		return err = "still too detailed for the preview's buffer", "";
	std::vector<uint8_t> usm;
	if (!stillmv::build_usm(tpl, st.pictures, usm, err))
		return "";
	const std::wstring path = dir + std::wstring(name.begin(), name.end());
	FILE *fp = _wfopen(lp(path).c_str(), L"wb");
	const bool ok = fp && fwrite(usm.data(), 1, usm.size(), fp) == usm.size();
	if (fp)
		fclose(fp);
	if (!ok)
		return err = "could not write " + narrow(path), "";
	std::wstring key(name.begin(), name.end());
	for (wchar_t &ch : key)
		ch = towlower(ch);
	previews[key] = path;
	logf("csf: art: %s - still preview %s (%zu KB, picture q%d)", narrow(j.name).c_str(), name.c_str(), usm.size() / 1024, st.q);
	return name;
}

void generate_art()
{
	struct Job { std::wstring key, name, dir; std::vector<std::wstring> paks; int stage_id; std::string level; std::set<std::wstring> usm; }; // usm: its loose movies' file names (lower case)
	auto file_key = [](const std::wstring &p) {
		std::wstring k = p.substr(p.find_last_of(L"\\/") + 1);
		for (wchar_t &c : k)
			c = towlower(c);
		return k;
	};
	std::vector<Job> jobs;
	{
		std::lock_guard lk(g_mx);
		for (const Mod &m : g_mods)
			if (!m.level.empty() && m.stage_id >= 0 && !m.pak.empty())
			{
				Job j{ m.key, m.name, m.dir, { m.pak }, m.stage_id, m.level, {} };
				for (const std::wstring &f : m.other_files)
					if (const std::wstring k = file_key(f); k.size() > 4 && k.compare(k.size() - 4, 4, L".usm") == 0)
						j.usm.insert(k);
				j.paks.insert(j.paks.end(), m.addons.begin(), m.addons.end()); // later = higher priority
				jobs.push_back(std::move(j));
			}
	}
	if (jobs.empty())
		return;
	std::lock_guard aw(g_artwork_mx);
	static const char *kKinds[] = { "S", "L", "RND", "MAP", "NAME" };
	auto tex_rel = [](const char *k, const std::string &code) {
		return std::string("ui_common/texture2d/replaceimages/ss_st_") + k + "/ss_st_" + k + "_" + code + ".uasset";
	};
	auto lower = [](std::string s) { for (char &c : s) c = char(tolower(c)); return s; };
	auto movie_rel = [](const std::string &code) { return "movies/ui/stageselect_" + code + ".uasset"; };
	// signature: the paks (path, size) and the thumbnail image (name, size, time) of every stage
	std::string sig;
	std::map<std::wstring, std::string> job_sig; // 4.5e: per stage (its name pak is remade only when this changes)
	for (const Job &j : jobs)
	{
		std::string s = narrow(j.key) + "|";
		for (const std::wstring &p : j.paks)
			s += narrow(p) + ":" + std::to_string(file_size(p)) + ";";
		for (const wchar_t *stem : { L"thumbnail", L"title" }) // + 4.5d: the title image
		{
			WIN32_FILE_ATTRIBUTE_DATA a{};
			if (const std::wstring th = find_image(j.dir, stem); !th.empty() && GetFileAttributesExW(lp(th).c_str(), GetFileExInfoStandard, &a))
				s += narrow(th) + ":" + std::to_string(a.nFileSizeLow) + ":" + std::to_string(a.ftLastWriteTime.dwLowDateTime) + ";";
		}
		for (const std::wstring &u : j.usm) // a preview movie added / taken away
			s += narrow(u) + ";";
		// 5.10 C: the names a Text add-on gives this mod / the stages of its level (they become its titles)
		s += "t:" + addons::title_stage_mod(narrow(j.name)) + ";" + title_image_sig(addons::title_image_stage_mod(narrow(j.name))) + ";";
		for (const std::string &c : level_codes(j.level))
			s += addons::title_stage_code(c) + ";" + title_image_sig(addons::title_image_stage_code(c)) + ";";
		sig += s, job_sig[j.key] = s;
	}
	if (sig == g_art_sig)
		return;
	const ULONGLONG t0 = GetTickCount64();
	// the game's own art: Infinite Azure's (vanilla art code 20), every stage's own title (4.5e: a Replace's name pak
	// is made from it), and the letters for generated titles (4.5d)
	const std::map<std::string, PakFile> &ia = vanilla_ui();
	sttitle::Library &letters = art_letters();
	// our folder (last session's files removed once)
	const std::wstring dir = g_dir + L"csf_art\\";
	CreateDirectoryW(lp(dir).c_str(), nullptr);
	static bool cleaned = false;
	if (!cleaned) // last session's paks
	{
		cleaned = true;
		WIN32_FIND_DATAW fd;
		for (const wchar_t *pat : { L"csf_art_*.pak", L"csf_name_*.pak", L"StageSelect_*.usm" })
		{
			HANDLE h = FindFirstFileW(lp(dir + pat).c_str(), &fd);
			if (h != INVALID_HANDLE_VALUE)
			{
				do
					DeleteFileW(lp(dir + fd.cFileName).c_str());
				while (FindNextFileW(h, &fd));
				FindClose(h);
			}
		}
	}
	std::vector<std::pair<std::string, std::vector<uint8_t>>> files;
	std::map<std::wstring, std::pair<int, std::string>> made; // key -> code, info
	std::map<std::wstring, std::wstring> previews; // generated still previews: name -> path
	std::vector<uint8_t> usm_tpl; // Infinite Azure's StageSelect_20.usm (read once, when needed)
	struct NameJob { std::wstring key; std::string name; std::vector<std::pair<std::string, std::vector<uint8_t>>> files; };
	std::vector<NameJob> name_jobs; // 4.5e
	for (const Job &j : jobs)
	{
		int code;
		{
			std::lock_guard lk(g_art_mx);
			auto it = g_art_code.find(j.key);
			code = it != g_art_code.end() ? it->second : (g_art_code[j.key] = g_art_next++);
		}
		const std::string base = lower(vanilla_art_code(j.stage_id)), cs = std::to_string(code);
		std::set<std::string> want;
		for (const char *k : kKinds)
			want.insert(lower(tex_rel(k, base)));
		want.insert(movie_rel(base));
		const std::vector<std::string> lcodes = level_codes(j.level); // 4.5e: every record of the level
		for (const std::string &c : lcodes)
			want.insert(lower(tex_rel("NAME", c)));
		std::map<std::string, PakFile> own;
		if (!base.empty())
			index_paks(j.paks, want, own);
		std::vector<uint8_t> png_s, png_l;
		const std::wstring png = find_thumbnail(j.dir); // .png / .jpg / .jpeg, any case ("" = none)
		const bool has_png = !png.empty();
		const std::wstring title_img = find_image(j.dir, L"title"); // 4.5d
		// W5 5.10 C (author 2026-12-05: "The add-on should overrule the stage mod's own shipped name."): the name a
		// Text add-on gives this mod becomes its title, before its title image / its own title / its folder name
		const std::string addon_title = addons::title_stage_mod(narrow(j.name));
		const std::string addon_img = addons::title_image_stage_mod(narrow(j.name)); // ... its own picture before the drawn name
		// 2026-12-26 (author: Helipad Conflict without its Helipad.usm froze Stage Select): the preview movies the mod's
		// packages name that are neither in its folder nor in the game's Movies. The game waits for such a movie forever, as
		// a Custom Slot and as a Replace (the pak's own package answers there), so a movie is served under that name: the
		// stage's still picture, else Infinite Azure's preview.
		std::vector<std::string> usm_missing;
		for (const std::wstring &pk : j.paks)
			pak_index(pk, [&](const std::string &n, uint64_t off, uint64_t size, uint32_t comp) {
				const std::string r = content_rel(n);
				std::vector<uint8_t> f;
				if (r.rfind("movies/ui/stageselect_", 0) != 0 || r.size() < 7 || r.compare(r.size() - 7, 7, ".uasset") != 0 ||
					!read_pak_file({ pk, off, size, comp }, f))
					return;
				for (const std::string &u : usm_names(f))
					if (!j.usm.count(file_key(std::wstring(u.begin(), u.end()))) &&
						GetFileAttributesW(lp(win64_dir() + L"..\\..\\Content\\Movies\\" + std::wstring(u.begin(), u.end())).c_str()) == INVALID_FILE_ATTRIBUTES &&
						std::find(usm_missing.begin(), usm_missing.end(), u) == usm_missing.end())
						usm_missing.push_back(u);
			});
		const bool can_serve = jbx::g_active || g_own_cfw;
		std::string info, still_from;
		bool all = true;
		auto one = [&](const std::string &label, const std::string &own_rel, const std::string &ia_rel, const char *obj, bool texture,
			const std::string &out_rel, UINT pw, UINT ph, bool png_first, bool png_second) {
			std::vector<uint8_t> f;
			std::string why, from;
			auto try_rename = [&](const std::map<std::string, PakFile> &src, const std::string &rel) {
				auto it = src.find(rel);
				return it != src.end() && read_pak_file(it->second, f) && rename_asset(f, obj, code, texture, why);
			};
			// 2026-12-26 (author: Helipad Conflict's thumbnail filled half the screen): the 4th row draws a grid thumbnail at
			// its own size, so one that is not 140 x 76 (Helipad's: 1280 x 720) is resized into the game's format
			std::string resized;
			auto try_own = [&] {
				if (label == "movie" && !usm_missing.empty() && !can_serve)
					return why = "its movie " + usm_missing[0] + " is missing", false;
				if (!try_rename(own, own_rel))
					return false;
				UINT w = 0, h = 0;
				size_t at = 0;
				char fmt = 0;
				if (label != "thumbnail" || !find_mip(f, w, h, at, fmt) || (w == pw && h == ph))
					return true;
				std::vector<uint8_t> bgra;
				if (!get_picture(f, pw, ph, bgra, why) || !try_rename(ia, ia_rel) || !put_picture(f, bgra, pw, ph, why))
					return false;
				resized = " (" + std::to_string(w) + "x" + std::to_string(h) + " made " + std::to_string(pw) + "x" + std::to_string(ph) + ")";
				return true;
			};
			auto try_png = [&] {
				std::vector<uint8_t> bgra;
				return has_png && load_png_cover(png, pw, ph, bgra) && try_rename(ia, ia_rel) && put_picture(f, bgra, pw, ph, why);
			};
			// 4.5d: the title - the folder's title image first, a generated one after the mod's own
			auto try_title_image = [&] {
				std::vector<uint8_t> bgra;
				return label == "title" && !title_img.empty() && load_image(title_img, sttitle::kW, sttitle::kH, bgra, false) &&
					try_rename(ia, ia_rel) && put_picture(f, bgra, sttitle::kW, sttitle::kH, why);
			};
			auto try_generated = [&] {
				if (label != "title")
					return false;
				std::wstring up = j.name;
				if (!up.empty())
					CharUpperBuffW(up.data(), DWORD(up.size()));
				std::u32string u;
				for (size_t i = 0; i < up.size(); ++i) // UTF-16 -> code points
				{
					char32_t c = up[i];
					if (c >= 0xD800 && c < 0xDC00 && i + 1 < up.size())
						c = 0x10000 + ((c - 0xD800) << 10) + (up[++i] - 0xDC00);
					u += c;
				}
				std::vector<uint8_t> bgra;
				std::string drawn;
				if (!sttitle::compose(letters, u, bgra, &drawn) || !try_rename(ia, ia_rel) || !put_picture(f, bgra, sttitle::kW, sttitle::kH, why))
					return false;
				if (!drawn.empty())
					logf("csf: art: %s - title: drawn character(s) %s", narrow(j.name).c_str(), drawn.c_str());
				return true;
			};
			auto try_addon_name = [&] {
				std::vector<uint8_t> bgra;
				return label == "title" && !addon_title.empty() && sttitle::compose(letters, title_text(addon_title), bgra) &&
					try_rename(ia, ia_rel) && put_picture(f, bgra, sttitle::kW, sttitle::kH, why);
			};
			auto try_addon_image = [&] {
				std::vector<uint8_t> bgra;
				return label == "title" && !addon_img.empty() && load_image(wide_utf8(addon_img), sttitle::kW, sttitle::kH, bgra, false) &&
					try_rename(ia, ia_rel) && put_picture(f, bgra, sttitle::kW, sttitle::kH, why);
			};
			if (try_addon_image())
				from = "a Text add-on's picture";
			else if (try_addon_name())
				from = "a Text add-on's name";
			else if (try_title_image())
				from = "title image";
			else if (png_first && try_png())
				from = kFromThumb;
			else if (try_own())
				from = "own" + resized;
			else if (png_second && try_png())
				from = kFromThumb;
			else if (try_generated())
				from = "generated";
			else if (try_rename(ia, ia_rel))
				from = "Infinite Azure";
			else
			{
				all = false;
				logf("csf: art: %s - no %s (%s)", narrow(j.name).c_str(), label.c_str(), why.empty() ? "no source" : why.c_str());
				return;
			}
			if (!why.empty() && from.rfind("own", 0) != 0)
				logf("csf: art: %s - %s: the mod's own not usable (%s)", narrow(j.name).c_str(), label.c_str(), why.c_str());
			if (label == "still")
				still_from = from;
			// author 2026-12-04: a mod with its own still but no movie shows the still with no video. A missing .usm
			// HANGS Stage Select (21:16: the screen waits for the preview player), so the still becomes a small movie
			// (stillmovie.hpp: one picture + "unchanged" pictures, ~0.3 MB) in csf_art\, served like the stage folders'
			// loose movies; the copied package's "Ui/StageSelect_20.usm" -> "Ui/StageSelect_<q0..>.usm" (same length).
			// Any failure: Infinite Azure's video stays.
			if (label == "movie" && from == "Infinite Azure" && (still_from == "own" || still_from == kFromThumb))
			{
				std::string err;
				if (const std::string name = still_preview(j, code, still_from, own, png, usm_tpl, dir, previews, err); !name.empty())
				{
					static const char kUsm[] = "Ui/StageSelect_20.usm";
					const std::string to = "Ui/" + name;
					auto it = std::search(f.begin(), f.end(), kUsm, kUsm + sizeof kUsm - 1);
					if (it != f.end() && to.size() == sizeof kUsm - 1)
						std::copy(to.begin(), to.end(), it), from = "still (" + still_from + ")";
					else
						err = "Infinite Azure's .usm path not found";
				}
				if (from == "Infinite Azure")
					logf("csf: art: %s - still preview: %s; Infinite Azure's video stays", narrow(j.name).c_str(), err.c_str());
			}
			if (label == "movie" && !usm_missing.empty() && can_serve)
			{
				std::string err, name;
				if (still_from == "own" || still_from == kFromThumb)
					name = still_preview(j, code, still_from, own, png, usm_tpl, dir, previews, err);
				const std::wstring to = name.empty() ? win64_dir() + L"..\\..\\Content\\Movies\\Ui\\StageSelect_20.usm" : dir + std::wstring(name.begin(), name.end());
				for (const std::string &u : usm_missing)
				{
					previews[file_key(std::wstring(u.begin(), u.end()))] = to;
					logf("csf: art: %s - its preview movie %s is not there: %s plays instead%s%s", narrow(j.name).c_str(), u.c_str(),
						name.empty() ? "Infinite Azure's preview" : "its still picture", err.empty() ? "" : " - ", err.c_str());
				}
				if (from == "own")
					from = name.empty() ? "own (file missing: Infinite Azure's)" : "own (file missing: still)";
			}
			files.push_back({ out_rel, std::move(f) });
			info += (info.empty() ? "" : ", ") + label + " " + from;
		};
		auto tex_out = [&](const char *k) {
			return std::string("TekkenGame/Content/UI_common/Texture2D/ReplaceImages/SS_ST_") + k + "/SS_ST_" + k + "_" + cs + ".uasset";
		};
		one("thumbnail", lower(tex_rel("S", base)), lower(tex_rel("S", "20")), "SS_ST_S", true, tex_out("S"), 140, 76, true, false);
		one("still", lower(tex_rel("L", base)), lower(tex_rel("L", "20")), "SS_ST_L", true, tex_out("L"), 1280, 720, false, true);
		one("random image", lower(tex_rel("RND", base)), lower(tex_rel("RND", "20")), "SS_ST_RND", true, tex_out("RND"), 1280, 720, false, true);
		one("map", lower(tex_rel("MAP", base)), lower(tex_rel("MAP", "20")), "SS_ST_MAP", true, tex_out("MAP"), 0, 0, false, false);
		one("title", lower(tex_rel("NAME", base)), lower(tex_rel("NAME", "20")), "SS_ST_NAME", true, tex_out("NAME"), 0, 0, false, false);
		one("movie", movie_rel(base), movie_rel("20"), "StageSelect", false, "TekkenGame/Content/Movies/Ui/StageSelect_" + cs + ".uasset", 0, 0, false, false);
		// 4.5e (author 2026-12-05): as a Replace with "Show custom stage name" ticked, the replaced stage's own title
		// paths show the title image, else the mod's own title (its stage pak serves it - nothing made here), else a
		// generated one. Made for every stage whatever its choice (the checkbox / dropdown change at run time); the
		// game's own title is the template (same name, size and format - the patch pak's B8G8R8A8 872x104).
		[&] {
			if (auto ns = g_name_sig.find(j.key); ns != g_name_sig.end() && ns->second == job_sig[j.key])
				return; // its name pak is current
			NameJob nj{ j.key, narrow(j.name), {} };
			std::vector<uint8_t> title_px;
			std::string title_from;
			for (const std::string &c : lcodes)
			{
				const std::string rel = lower(tex_rel("NAME", c));
				std::string why;
				// W5 5.10 C: a Text add-on's name - for this mod, else for the game stage this title belongs to -
				// comes before everything of the mod's own (the same order as the text names: stages_cs.hpp text_hook)
				// (a picture before a drawn name, what is meant for the mod before what is meant for the stage)
				std::vector<uint8_t> addon_px;
				const char *by = nullptr;
				auto by_img = [&](const std::string &p) { return !p.empty() && load_image(wide_utf8(p), sttitle::kW, sttitle::kH, addon_px, false); };
				auto by_txt = [&](const std::string &n) { return !n.empty() && sttitle::compose(letters, title_text(n), addon_px); };
				if (by_img(addon_img))
					by = "a Text add-on's picture";
				else if (by_txt(addon_title))
					by = "a Text add-on's name";
				else if (by_img(addons::title_image_stage_code(c)))
					by = "a Text add-on's picture";
				else if (by_txt(addons::title_stage_code(c)))
					by = "a Text add-on's name";
				const bool by_addon = by != nullptr;
				if (!by_addon && title_from.empty() && !title_img.empty() && load_image(title_img, sttitle::kW, sttitle::kH, title_px, false))
					title_from = "title image";
				if (!by_addon && title_from.empty() && own.count(rel))
					continue; // the mod's own
				if (!by_addon && title_from.empty())
				{
					std::wstring up = j.name;
					if (!up.empty())
						CharUpperBuffW(up.data(), DWORD(up.size()));
					std::u32string u;
					for (size_t i = 0; i < up.size(); ++i)
					{
						char32_t ch = up[i];
						if (ch >= 0xD800 && ch < 0xDC00 && i + 1 < up.size())
							ch = 0x10000 + ((ch - 0xD800) << 10) + (up[++i] - 0xDC00);
						u += ch;
					}
					if (!sttitle::compose(letters, u, title_px))
					{
						logf("csf: art: %s - no Replace title (nothing to compose)", narrow(j.name).c_str());
						break;
					}
					title_from = "generated";
				}
				std::vector<uint8_t> f;
				auto it = ia.find(rel);
				if (it == ia.end() || !read_pak_file(it->second, f) || !put_picture(f, by_addon ? addon_px : title_px, sttitle::kW, sttitle::kH, why))
				{
					logf("csf: art: %s - no Replace title for SS_ST_NAME_%s (%s)", narrow(j.name).c_str(), c.c_str(),
						why.empty() ? "the game's title unreadable" : why.c_str());
					continue;
				}
				nj.files.push_back({ "TekkenGame/Content/UI_common/Texture2D/ReplaceImages/SS_ST_NAME/SS_ST_NAME_" + c + ".uasset", std::move(f) });
				logf("csf: art: %s - Replace title SS_ST_NAME_%s (%s)", narrow(j.name).c_str(), c.c_str(), by_addon ? by : title_from.c_str());
			}
			name_jobs.push_back(std::move(nj));
		}();
		if (all)
			made[j.key] = { code, info };
		else // a code with missing assets is never used: the slot keeps its base stage's art
		{
			const std::string tail = "_" + cs + ".uasset";
			files.erase(std::remove_if(files.begin(), files.end(), [&](const auto &fl) {
				return fl.first.size() > tail.size() && fl.first.compare(fl.first.size() - tail.size(), tail.size(), tail) == 0;
			}), files.end());
		}
	}
	// 4.5e: the name paks - one per stage that needs one (own pak, so it is switched like the stage's own paks: see
	// update_active); order 1500 + n: above every stage pak and add-on
	for (NameJob &nj : name_jobs)
	{
		static int name_gen = 0;
		std::wstring path;
		if (!nj.files.empty())
		{
			path = dir + L"csf_name_" + std::to_wstring(++name_gen) + L".pak";
			const uintptr_t self = g_platform.load();
			bool ok = write_pak(path, nj.files);
			if (ok)
			{
				std::lock_guard mk(g_mount_mx);
				const int before = g_nlive.load();
				ok = self && mount_live(self, path, 1500 + uint32_t(name_gen), nj.key, nj.name + " (title)") && g_nlive.load() > before;
			}
			if (!ok)
			{
				logf("csf: art: %s - its Replace title could not be written or mounted - the stage's own title stays", nj.name.c_str());
				path.clear();
			}
		}
		{
			std::lock_guard lk(g_mx);
			if (path.empty())
				g_name_pak.erase(nj.key);
			else
				g_name_pak[nj.key] = path;
		}
		g_name_sig[nj.key] = job_sig[nj.key];
	}
	if (files.empty())
		return logf("csf: art: nothing to generate");
	// write + mount
	const int gen = g_art_gen.load() + 1;
	const std::wstring path = dir + L"csf_art_" + std::to_wstring(gen) + L".pak";
	if (!write_pak(path, files))
		return logf("csf: art: could not write %s - Custom Slots keep their base stage's art", narrow(path).c_str());
	const uintptr_t self = g_platform.load();
	const std::wstring full = lp(path).substr(4);
	bool ok = false;
	{
		std::lock_guard mk(g_mount_mx);
		ok = self && reinterpret_cast<MountFn>(t7::exe_base() + kMount)(self, full.c_str(), 2000 + uint32_t(gen), nullptr);
	}
	if (!ok)
		return logf("csf: art: could not mount %s - Custom Slots keep their base stage's art", narrow(path).c_str());
	{
		std::lock_guard lk(g_usm_mx);
		for (const auto &p : previews)
			g_art_usm[p.first] = p.second;
	}
	publish_loose(); // served before any record can name the new codes
	{
		std::lock_guard lk(g_art_mx);
		for (const auto &[key, ci] : made)
			g_art_ready[key] = ci.first, g_art_info[key] = ci.second;
	}
	g_art_sig = sig;
	g_art_gen = gen; // the tables pick the codes up (their signature changes)
	logf("csf: art: csf_art_%d.pak - %zu files for %zu stage(s), mounted (%llu ms)", gen, files.size(), made.size(), GetTickCount64() - t0);
	for (const auto &[key, ci] : made)
		logf("csf: art:   %s = art code %d (%s)", narrow(key).c_str(), ci.first, ci.second.c_str());
}

// the art code a Custom Slot record should carry ("" = its base stage's); game thread
std::string art_code_for(int custom_id)
{
	std::wstring key;
	{
		std::lock_guard lk(g_mx);
		for (const Mod &m : g_mods)
			if (m.custom_id == custom_id && m.choice == kCustomSlot)
				key = m.key;
	}
	std::lock_guard lk(g_art_mx);
	auto it = g_art_ready.find(key);
	return key.empty() || it == g_art_ready.end() ? "" : std::to_string(it->second);
}
