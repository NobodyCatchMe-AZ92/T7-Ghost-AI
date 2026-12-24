// v2.0 W4 step 4.5d (2026-12-05): a Stage Select TITLE image (SS_ST_NAME, B8G8R8A8 872x104) for a stage mod without
// its own, from its folder name in the game's metal letters. Pure functions (namespace sttitle) - no game state, no
// files: the caller hands in the vanilla texture packages; tools/csf_title/test_title.cpp renders samples offline.
//
// Port of t7-riverside-stage tools/stagename.py, measured on the titles the game SHOWS: the patch pak's B8G8R8A8
// 872x104 ones (pakchunk0 has older DXT5 1088x128 ones, the same at x1.25; the DLC titles 26-32 are BC7 - not read,
// they would add only the 2) (tools/csf_title):
//  - every title letter: face 30 rows (33..62) of bright metal, ~46 px wide, leaning (constant x' = x + 0.45 (y - 52)
//    along a stem), a dark extrusion ~9 rows below it and a soft shadow;
//  - letters are found as runs of bright face pixels along x' (threshold 110); a run is one letter or two touching
//    ones (DEVIL'S PIT "L'", HELIPAD(NIGHT) "P.": skipped, see align); each letter owns the slanted band between the
//    mid-gaps to its neighbours (bevel, extrusion, shadow included);
//  - the 22 vanilla titles give A-Z except X and ' & . ( ); Character Select names are the same font, larger
//    (author 2026-12-05: X from Xiaoyu, the dash from Jack-7) -> scaled to the titles' face height (7 comes too);
//  - spacing = the titles' own (median gap inside words / at spaces); a name wider than the texture is narrowed;
//  - any other character (digits, ! ? , accents ...) is DRAWN (author: "a windows font trying to imitate the game's
//    metal letters"): Bahnschrift Bold (Arial Black / Arial if missing), stretched to the game letters' width, leaned
//    the same, coloured with the faces' measured row colours + a light top-left / dark bottom-right edge, the same
//    extrusion depth and a soft shadow.
#pragma once
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace sttitle
{
constexpr int kW = 872, kH = 104;           // the title texture (as the game shows it)
constexpr float kSlant = 0.45f, kYc = 52.f;  // x' = x + kSlant * (y - kYc)
constexpr int kFaceTop = 33, kFaceBot = 62; // a title letter's face rows
constexpr int kDepth = 9;                   // extrusion rows below a drawn letter
constexpr int kNarrowMax = 24, kWideMin = 28; // face widths: I ' . ( ) - below (the dash: 21), other letters above

struct Img
{
	int w = 0, h = 0;
	std::vector<float> p; // RGBA, straight alpha, 0..255
	void make(int W, int H) { w = W, h = H, p.assign(size_t(W) * H * 4, 0.f); }
	float *at(int x, int y) { return &p[(size_t(y) * w + x) * 4]; }
	const float *at(int x, int y) const { return &p[(size_t(y) * w + x) * 4]; }
};

// one source: a vanilla texture package and the text it shows
struct Source
{
	const char *asset; // file name without .uasset (UI_common/Texture2D/ReplaceImages/<group>/<asset>)
	const char *group;
	const char *text;
	int w, h;
	bool title; // false: a Character Select name (scaled to the title size; only its missing characters are used)
};
inline const Source kSources[] = {
	{ "SS_ST_NAME_00", "SS_ST_NAME", "MISHIMA DOJO", kW, kH, true },
	{ "SS_ST_NAME_01", "SS_ST_NAME", "FORGOTTEN REALM", kW, kH, true },
	{ "SS_ST_NAME_02", "SS_ST_NAME", "JUNGLE OUTPOST", kW, kH, true },
	{ "SS_ST_NAME_03", "SS_ST_NAME", "ARCTIC SNOWFALL", kW, kH, true },
	{ "SS_ST_NAME_04", "SS_ST_NAME", "TWILIGHT CONFLICT", kW, kH, true },
	{ "SS_ST_NAME_05", "SS_ST_NAME", "DRAGON'S NEST", kW, kH, true },
	{ "SS_ST_NAME_06", "SS_ST_NAME", "SOUQ", kW, kH, true },
	{ "SS_ST_NAME_07", "SS_ST_NAME", "DEVIL'S PIT", kW, kH, true },
	{ "SS_ST_NAME_08", "SS_ST_NAME", "MISHIMA BUILDING", kW, kH, true },
	{ "SS_ST_NAME_09", "SS_ST_NAME", "ABANDONED TEMPLE", kW, kH, true },
	{ "SS_ST_NAME_10", "SS_ST_NAME", "DUOMO DI SIRIO", kW, kH, true },
	{ "SS_ST_NAME_11", "SS_ST_NAME", "ARENA", kW, kH, true },
	{ "SS_ST_NAME_12", "SS_ST_NAME", "G CORP. HELIPAD", kW, kH, true },
	{ "SS_ST_NAME_12a", "SS_ST_NAME", "G CORP. HELIPAD(NIGHT)", kW, kH, true },
	{ "SS_ST_NAME_14", "SS_ST_NAME", "BRIMSTONE & FIRE", kW, kH, true },
	{ "SS_ST_NAME_15", "SS_ST_NAME", "PRECIPICE OF FATE", kW, kH, true },
	{ "SS_ST_NAME_16", "SS_ST_NAME", "VIOLET SYSTEMS", kW, kH, true },
	{ "SS_ST_NAME_19", "SS_ST_NAME", "KINDER GYM", kW, kH, true },
	{ "SS_ST_NAME_20", "SS_ST_NAME", "INFINITE AZURE", kW, kH, true },
	{ "SS_ST_NAME_21", "SS_ST_NAME", "GEOMETRIC PLANE", kW, kH, true },
	{ "SS_ST_NAME_23", "SS_ST_NAME", "HOWARD ESTATE", kW, kH, true },
	{ "SS_ST_NAME_24", "SS_ST_NAME", "HAMMERHEAD", kW, kH, true },
	{ "CS_CH_NAME_XIA", "CS_CH_NAME", "XIAOYU", 920, 112, false },
	{ "CS_CH_NAME_JAC", "CS_CH_NAME", "JACK-7", 920, 112, false },
};

// ---- a texture package's top mip -> RGBA (DXT5 or B8G8R8A8; the inline bulk field whose size is that mip's)
inline bool decode(const std::vector<uint8_t> &f, int w, int h, Img &out)
{
	const std::string s(f.begin(), f.end());
	const bool dxt5 = s.find("PF_DXT5") != std::string::npos, bgra = s.find("PF_B8G8R8A8") != std::string::npos;
	if (dxt5 == bgra)
		return false;
	const size_t bw = (w + 3) / 4, bh = (h + 3) / 4, need = dxt5 ? bw * bh * 16 : size_t(w) * h * 4;
	for (size_t q = 12; q + 8 <= f.size(); ++q)
	{
		int64_t v;
		memcpy(&v, &f[q], 8);
		int32_t size = 0;
		memcpy(&size, &f[q - 4], 4);
		if (v != int64_t(q + 8) || size_t(size) != need || q + 8 + need > f.size())
			continue;
		const uint8_t *src = &f[q + 8];
		out.make(w, h);
		if (bgra)
		{
			for (size_t i = 0; i < size_t(w) * h; ++i)
				out.p[i * 4] = src[i * 4 + 2], out.p[i * 4 + 1] = src[i * 4 + 1], out.p[i * 4 + 2] = src[i * 4], out.p[i * 4 + 3] = src[i * 4 + 3];
			return true;
		}
		for (size_t by = 0; by < bh; ++by)
			for (size_t bx = 0; bx < bw; ++bx, src += 16)
			{
				float a[8];
				a[0] = src[0], a[1] = src[1];
				if (src[0] > src[1])
					for (int k = 1; k < 7; ++k)
						a[k + 1] = ((7 - k) * a[0] + k * a[1]) / 7.f;
				else
				{
					for (int k = 1; k < 5; ++k)
						a[k + 1] = ((5 - k) * a[0] + k * a[1]) / 5.f;
					a[6] = 0, a[7] = 255;
				}
				uint64_t ai = 0;
				memcpy(&ai, src + 2, 6);
				uint16_t c0, c1;
				memcpy(&c0, src + 8, 2), memcpy(&c1, src + 10, 2);
				float c[4][3];
				auto rgb = [](uint16_t v, float *o) { o[0] = (v >> 11) * 255.f / 31, o[1] = ((v >> 5) & 63) * 255.f / 63, o[2] = (v & 31) * 255.f / 31; };
				rgb(c0, c[0]), rgb(c1, c[1]);
				for (int k = 0; k < 3; ++k)
					c[2][k] = (2 * c[0][k] + c[1][k]) / 3, c[3][k] = (c[0][k] + 2 * c[1][k]) / 3;
				uint32_t ci;
				memcpy(&ci, src + 12, 4);
				for (int i = 0; i < 16; ++i)
				{
					const int x = int(bx * 4 + i % 4), y = int(by * 4 + i / 4);
					if (x >= w || y >= h)
						continue;
					float *d = out.at(x, y);
					const float *cc = c[(ci >> (2 * i)) & 3];
					d[0] = cc[0], d[1] = cc[1], d[2] = cc[2], d[3] = a[(ai >> (3 * i)) & 7];
				}
			}
		return true;
	}
	return false;
}

inline float lum(const float *px) { return (0.3f * px[0] + 0.59f * px[1] + 0.11f * px[2]) * (px[3] / 255.f); }
inline int xprime(int x, int y, float yc = kYc) { return int(std::lround(x + kSlant * (y - yc))); }

// runs of bright face pixels along x' (each >= 2 wide)
inline std::vector<std::pair<int, int>> face_runs(const Img &a, float thr, float yc = kYc)
{
	int lo = INT_MAX, hi = INT_MIN;
	std::vector<uint8_t> hit;
	for (int y = 0; y < a.h; ++y)
		for (int x = 0; x < a.w; ++x)
			if (lum(a.at(x, y)) > thr)
			{
				const int xp = xprime(x, y, yc);
				lo = std::min(lo, xp), hi = std::max(hi, xp);
			}
	std::vector<std::pair<int, int>> r;
	if (lo > hi)
		return r;
	hit.assign(size_t(hi - lo + 1), 0);
	for (int y = 0; y < a.h; ++y)
		for (int x = 0; x < a.w; ++x)
			if (lum(a.at(x, y)) > thr)
				hit[size_t(xprime(x, y, yc) - lo)] = 1;
	for (int i = 0; i < int(hit.size());)
	{
		if (!hit[size_t(i)])
		{
			++i;
			continue;
		}
		int j = i;
		while (j + 1 < int(hit.size()) && hit[size_t(j + 1)])
			++j;
		if (j - i >= 2)
			r.push_back({ i + lo, j + lo });
		i = j + 1;
	}
	return r;
}

struct Glyph
{
	Img im;      // rows = title rows (kH), columns from ox
	int ox = 0;  // the image's first column in its source (title space)
	float x0 = 0, x1 = 0; // face extent along x'
	float b0 = -1e9f, b1 = 1e9f; // its band's edges along x' (a cut letter; the source neighbour's shadow ends there)
	bool drawn = false;
};

struct Library
{
	std::map<char32_t, Glyph> g;
	float gap = 5, space = 21;  // x' gaps between faces: inside a word / at a space
	float row[kH][3] = {};      // the faces' mean colour per row (drawn letters)
	float ref_w = 46;           // a face's usual width (H)
	int sources = 0, failed = 0;
	std::string log;            // what was built (one line)
};

// a Character Select name's letter (face rows top..bot of its source) -> title space (face rows kFaceTop..kFaceBot),
// bilinear, premultiplied
inline Img to_title_space(const Img &a, int top, int bot)
{
	Img o;
	if (bot < top)
		return o;
	const float k = float(kFaceBot - kFaceTop + 1) / float(bot - top + 1);
	o.make(int(a.w * k) + 1, kH);
	for (int Y = 0; Y < kH; ++Y)
		for (int X = 0; X < o.w; ++X)
		{
			const float sy = (Y + 0.5f - kFaceTop) / k + top - 0.5f, sx = (X + 0.5f) / k - 0.5f;
			const int x0 = int(std::floor(sx)), y0 = int(std::floor(sy));
			const float fx = sx - x0, fy = sy - y0;
			float acc[4] = {};
			for (int j = 0; j < 2; ++j)
				for (int i = 0; i < 2; ++i)
				{
					const int xx = x0 + i, yy = y0 + j;
					if (xx < 0 || yy < 0 || xx >= a.w || yy >= a.h)
						continue;
					const float wgt = (i ? fx : 1 - fx) * (j ? fy : 1 - fy), *s = a.at(xx, yy), al = s[3] / 255.f;
					acc[0] += wgt * s[0] * al, acc[1] += wgt * s[1] * al, acc[2] += wgt * s[2] * al, acc[3] += wgt * s[3];
				}
			float *d = o.at(X, Y);
			if (acc[3] > 0.01f)
				d[0] = acc[0] * 255.f / acc[3], d[1] = acc[1] * 255.f / acc[3], d[2] = acc[2] * 255.f / acc[3], d[3] = acc[3];
		}
	return o;
}

inline std::u32string u32(const std::string &s) { std::u32string o; for (unsigned char c : s) o += char32_t(c); return o; }

// runs -> characters. A run is ONE character (its width fits it: kNarrowMax / kWideMin) or TWO touching ones, one of
// them narrow (DEVIL'S PIT "L'", HELIPAD(NIGHT) "P.": skipped, those characters come from other titles). out[k] = run of character k, -1 = in a merged run.
// (A higher brightness threshold is no cure: it splits other letters - V27 + I38 - with the count matching.)
inline bool narrow_ch(char32_t c) { return std::u32string_view(U"I'.()-").find(c) != std::u32string_view::npos; }
inline bool align(const std::vector<std::pair<int, int>> &runs, const std::u32string &chars, std::vector<int> &out)
{
	const size_t n = runs.size(), m = chars.size();
	auto wid = [&](size_t r) { return runs[r].second - runs[r].first + 1; };
	auto one = [&](size_t r, size_t k) { return narrow_ch(chars[k]) ? wid(r) < kNarrowMax : wid(r) > kWideMin; };
	auto two = [&](size_t r, size_t k) { return k + 1 < m && (narrow_ch(chars[k]) || narrow_ch(chars[k + 1])) && wid(r) > kWideMin && wid(r) < 80; };
	std::vector<std::vector<uint8_t>> ok(n + 1, std::vector<uint8_t>(m + 2, 0)); // ok[r][k]: runs r.. match chars k..
	ok[n][m] = 1;
	for (size_t r = n; r-- > 0;)
		for (size_t k = m; k-- > 0;)
			ok[r][k] = (one(r, k) && ok[r + 1][k + 1]) || (two(r, k) && ok[r + 1][k + 2]);
	if (!ok[0][0])
		return false;
	out.assign(m, -1);
	for (size_t r = 0, k = 0; r < n; ++r) // singles first
		if (one(r, k) && ok[r + 1][k + 1])
			out[k] = int(r), k += 1;
		else
			k += 2;
	return true;
}

// cut one source's letters into the library (titles: every letter not there yet; names: only the missing ones).
// A Character Select name is cut at its OWN size and each letter scaled afterwards (scaled first, JACK-7's "-7"
// touched: 0.6 x)
inline bool add_source(Library &L, const Source &src, const Img &a, std::vector<float> &gaps_in, std::vector<float> &gaps_sp)
{
	constexpr float thr = 110.f;
	const std::u32string text = u32(src.text);
	std::u32string chars;
	std::vector<size_t> at; // a character's index in text
	for (size_t i = 0; i < text.size(); ++i)
		if (text[i] != U' ')
			chars += text[i], at.push_back(i);
	const float yc = src.title ? kYc : a.h / 2.f;
	const auto runs = face_runs(a, thr, yc);
	std::vector<int> of;
	if (!src.title) // width limits are in title pixels: compare the runs scaled
	{
		int top = a.h, bot = -1;
		for (int y = 0; y < a.h; ++y)
			for (int x = 0; x < a.w; ++x)
				if (lum(a.at(x, y)) > thr)
					top = std::min(top, y), bot = std::max(bot, y);
		if (bot < top)
			return false;
		const float k = float(kFaceBot - kFaceTop + 1) / float(bot - top + 1);
		std::vector<std::pair<int, int>> sc;
		for (const auto &r : runs)
			sc.push_back({ int(r.first * k), int(r.first * k) + int((r.second - r.first) * k) });
		if (!align(sc, chars, of))
			return false;
		std::vector<float> b{ -1e9f };
		for (size_t r = 0; r + 1 < runs.size(); ++r)
			b.push_back((runs[r].second + runs[r + 1].first) / 2.f);
		b.push_back(1e9f);
		for (size_t c = 0; c < chars.size(); ++c)
		{
			const int r = of[c];
			if (r < 0 || L.g.count(chars[c]))
				continue;
			Img band;
			band.make(a.w, a.h);
			for (int y = 0; y < a.h; ++y)
				for (int x = 0; x < a.w; ++x)
					if (const int xp = xprime(x, y, yc); xp >= b[r] && xp < b[r + 1])
						memcpy(band.at(x, y), a.at(x, y), 16);
			const Img ts = to_title_space(band, top, bot);
			int cx0 = ts.w, cx1 = -1, f0 = INT_MAX, f1 = INT_MIN, e0 = INT_MAX, e1 = INT_MIN;
			for (int y = 0; y < kH; ++y)
				for (int x = 0; x < ts.w; ++x)
					if (const float *px = ts.at(x, y); px[3] > 0)
					{
						const int xp = xprime(x, y);
						cx0 = std::min(cx0, x), cx1 = std::max(cx1, x), e0 = std::min(e0, xp), e1 = std::max(e1, xp);
						if (lum(px) > thr)
							f0 = std::min(f0, xp), f1 = std::max(f1, xp);
					}
			if (cx1 < cx0 || f1 < f0)
				continue;
			Glyph gl;
			gl.ox = cx0, gl.x0 = float(f0), gl.x1 = float(f1);
			gl.b0 = b[r] < -1e8f ? -1e9f : float(e0), gl.b1 = b[r + 1] > 1e8f ? 1e9f : float(e1 + 1);
			gl.im.make(cx1 - cx0 + 1, kH);
			for (int y = 0; y < kH; ++y)
				memcpy(gl.im.at(0, y), ts.at(cx0, y), size_t(cx1 - cx0 + 1) * 16);
			L.g[chars[c]] = std::move(gl);
		}
		return true;
	}
	if (a.h != kH || !align(runs, chars, of))
		return false;
	std::vector<float> b{ -1e9f };
	for (size_t r = 0; r + 1 < runs.size(); ++r)
		b.push_back((runs[r].second + runs[r + 1].first) / 2.f);
	b.push_back(1e9f);
	for (size_t k = 0; k < chars.size(); ++k)
	{
		const int r = of[k];
		if (r < 0 || L.g.count(chars[k]))
			continue;
		int cx0 = a.w, cx1 = -1;
		for (int y = 0; y < kH; ++y)
			for (int x = 0; x < a.w; ++x)
			{
				const int xp = xprime(x, y);
				if (a.at(x, y)[3] > 0 && xp >= b[r] && xp < b[r + 1])
					cx0 = std::min(cx0, x), cx1 = std::max(cx1, x);
			}
		if (cx1 < cx0)
			continue;
		Glyph gl;
		gl.ox = cx0, gl.x0 = float(runs[r].first), gl.x1 = float(runs[r].second), gl.b0 = b[r], gl.b1 = b[r + 1];
		gl.im.make(cx1 - cx0 + 1, kH);
		for (int y = 0; y < kH; ++y)
			for (int x = cx0; x <= cx1; ++x)
			{
				const int xp = xprime(x, y);
				if (xp >= b[r] && xp < b[r + 1])
					memcpy(gl.im.at(x - cx0, y), a.at(x, y), 16);
			}
		L.g[chars[k]] = std::move(gl);
	}
	if (src.title) // the spacing: gaps between single-letter runs, at a space or not
		for (size_t k = 1; k < chars.size(); ++k)
			if (of[k] > 0 && of[k - 1] == of[k] - 1)
				(text[at[k] - 1] == U' ' ? gaps_sp : gaps_in).push_back(float(runs[size_t(of[k])].first - runs[size_t(of[k - 1])].second));
	return true;
}

inline float median(std::vector<float> v, float dflt)
{
	if (v.empty())
		return dflt;
	std::sort(v.begin(), v.end());
	return v[v.size() / 2];
}

// the library from the sources' package files (files[i] = kSources[i]'s .uasset, empty = missing)
inline void build(Library &L, const std::vector<std::vector<uint8_t>> &files)
{
	std::vector<float> gi, gs;
	std::vector<float> rows[kH][3];
	for (size_t i = 0; i < std::size(kSources) && i < files.size(); ++i)
	{
		Img a;
		if (files[i].empty() || !decode(files[i], kSources[i].w, kSources[i].h, a) || !add_source(L, kSources[i], a, gi, gs))
		{
			++L.failed;
			continue;
		}
		++L.sources;
		if (kSources[i].title) // the face colour per row (opaque pixels of bright-faced rows)
			for (int y = kFaceTop; y <= kFaceBot; ++y)
				for (int x = 0; x < a.w; ++x)
					if (const float *px = a.at(x, y); px[3] > 200)
						for (int c = 0; c < 3; ++c)
							rows[y][c].push_back(px[c]);
	}
	L.gap = median(gi, 5), L.space = median(gs, 21);
	for (int y = 0; y < kH; ++y)
	{
		const int yy = std::clamp(y, kFaceTop, kFaceBot);
		for (int c = 0; c < 3; ++c)
			L.row[y][c] = median(rows[yy][c], 120.f);
	}
	if (auto it = L.g.find(U'H'); it != L.g.end())
		L.ref_w = it->second.x1 - it->second.x0;
	std::string have;
	for (const auto &[c, gl] : L.g)
		if (c < 128)
			have += char(c);
	L.log = std::to_string(L.sources) + " source(s), " + std::to_string(L.failed) + " unusable, letters \"" + have +
		"\", gap " + std::to_string(int(L.gap)) + " / space " + std::to_string(int(L.space));
}

// ---- a drawn letter (a Windows font, made to look like the metal ones)
inline Glyph draw_glyph(const Library &L, char32_t ch)
{
	Glyph gl;
	gl.drawn = true;
	constexpr int SS = 4, kCap = (kFaceBot - kFaceTop + 1) * SS; // supersampled cap height
	HDC dc = CreateCompatibleDC(nullptr);
	if (!dc)
		return gl;
	auto make_font = [&](int px, const wchar_t *face, int weight) {
		return CreateFontW(-px, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
			ANTIALIASED_QUALITY, DEFAULT_PITCH, face);
	};
	const wchar_t *face = L"Bahnschrift";
	int weight = FW_BOLD;
	{
		HFONT t = make_font(100, face, weight);
		HGDIOBJ o = SelectObject(dc, t);
		wchar_t got[64] = {};
		GetTextFaceW(dc, 64, got);
		SelectObject(dc, o), DeleteObject(t);
		if (_wcsicmp(got, L"Bahnschrift") != 0)
			face = L"Arial Black", weight = FW_NORMAL;
	}
	// a DIB with the text (white on black); 'H' sets the size: its ink height = kCap, its ink width -> the stretch
	const int DW = 1024, DH = 512, B = 380; // baseline row
	BITMAPINFO bi{};
	bi.bmiHeader = { sizeof(BITMAPINFOHEADER), DW, -DH, 1, 32, BI_RGB };
	void *bits = nullptr;
	HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
	if (!bm || !bits)
	{
		DeleteDC(dc);
		return gl;
	}
	HGDIOBJ obm = SelectObject(dc, bm);
	SetBkMode(dc, TRANSPARENT), SetTextColor(dc, RGB(255, 255, 255)), SetTextAlign(dc, TA_BASELINE | TA_LEFT);
	const uint32_t *px = static_cast<const uint32_t *>(bits);
	auto render = [&](HFONT f, const std::wstring &s, int &u0, int &u1, int &v0, int &v1) {
		memset(bits, 0, size_t(DW) * DH * 4);
		HGDIOBJ o = SelectObject(dc, f);
		TextOutW(dc, 64, B, s.c_str(), int(s.size()));
		GdiFlush();
		SelectObject(dc, o);
		u0 = DW, u1 = -1, v0 = DH, v1 = -1;
		for (int v = 0; v < DH; ++v)
			for (int u = 0; u < DW; ++u)
				if ((px[size_t(v) * DW + u] >> 8 & 0xFF) > 127)
					u0 = std::min(u0, u), u1 = std::max(u1, u), v0 = std::min(v0, v), v1 = std::max(v1, v);
	};
	int u0, u1, v0, v1;
	HFONT probe = make_font(200, face, weight);
	render(probe, L"H", u0, u1, v0, v1);
	DeleteObject(probe);
	const float capk = v1 > v0 ? float(kCap) / float(v1 - v0 + 1) : 1.f;
	HFONT font = make_font(int(200 * capk + 0.5f), face, weight);
	render(font, L"H", u0, u1, v0, v1);
	const float hw = float(u1 - u0 + 1) / SS;                     // the font's H width (title pixels)
	const float sx = hw > 1 ? std::clamp(L.ref_w / hw, 1.f, 2.2f) : 1.f; // stretched like the game's wide letters
	std::wstring w;
	if (ch < 0x10000)
		w += wchar_t(ch);
	else
		w += wchar_t(0xD800 + ((ch - 0x10000) >> 10)), w += wchar_t(0xDC00 + ((ch - 0x10000) & 0x3FF));
	render(font, w, u0, u1, v0, v1);
	DeleteObject(font);
	if (u1 < u0) // nothing drawn (no glyph in the font)
	{
		SelectObject(dc, obm), DeleteObject(bm), DeleteDC(dc);
		return gl;
	}
	// the mask in title space: X (unleaned) = (u - u0) / SS * sx, Y = kFaceBot + 1 + (v - B) / SS; leaned x = X - kSlant (Y - kYc)
	const float inkw = (u1 - u0 + 1) / float(SS) * sx;
	const int pad = 8, gw = int(inkw + kSlant * kH) + 2 * pad;
	const float xshift = kSlant * (kH - kYc) + pad; // keeps the bottom row's left edge at >= pad
	std::vector<float> M(size_t(gw) * kH, 0.f);
	for (int Y = 0; Y < kH; ++Y)
		for (int x = 0; x < gw; ++x)
		{
			float cov = 0;
			for (int j = 0; j < SS; ++j)
				for (int i = 0; i < SS; ++i)
				{
					const float yy = Y + (j + 0.5f) / SS, xx = x + (i + 0.5f) / SS - xshift;
					const float X = xx + kSlant * (yy - kYc);
					const int u = u0 + int(std::floor(X * SS / sx)), v = B + int(std::floor((yy - (kFaceBot + 1)) * SS));
					if (u >= 0 && u < DW && v >= 0 && v < DH && X >= 0)
						cov += (px[size_t(v) * DW + u] >> 8 & 0xFF) / 255.f;
				}
			M[size_t(Y) * gw + x] = cov / (SS * SS);
		}
	SelectObject(dc, obm), DeleteObject(bm), DeleteDC(dc);
	auto m = [&](int x, int y) { return x < 0 || y < 0 || x >= gw || y >= kH ? 0.f : M[size_t(y) * gw + x]; };
	// layers: soft shadow, extrusion (straight down, dark), face (row colours, light top-left / dark bottom-right edge)
	gl.im.make(gw, kH);
	std::vector<float> ext(size_t(gw) * kH, 0.f), extc(size_t(gw) * kH, 0.f);
	for (int y = 0; y < kH; ++y) // the letter's copies 1..kDepth rows lower, nearest first (front-to-back blend)
		for (int x = 0; x < gw; ++x)
		{
			float acc = 0, col = 0;
			for (int d = 1; d <= kDepth && acc < 0.999f; ++d)
				if (const float c = m(x, y - d); c > 0)
				{
					const float w = c * (1 - acc);
					col += w * (40.f - 28.f * (d - 1) / (kDepth - 1)), acc += w;
				}
			if (acc > 0)
				ext[size_t(y) * gw + x] = acc, extc[size_t(y) * gw + x] = col / acc;
		}
	auto over = [](float *d, float r, float g, float b, float a) {
		const float da = d[3] / 255.f, oa = a + da * (1 - a);
		if (oa <= 0)
			return;
		for (int c = 0; c < 3; ++c)
			d[c] = ((c == 0 ? r : c == 1 ? g : b) * a + d[c] * da * (1 - a)) / oa;
		d[3] = oa * 255.f;
	};
	for (int y = 0; y < kH; ++y)
		for (int x = 0; x < gw; ++x)
		{
			float sh = 0; // shadow: a 7x7 box of the letter + extrusion, offset (2, 3)
			for (int j = -3; j <= 3; ++j)
				for (int i = -3; i <= 3; ++i)
				{
					const int xx = x - 2 + i, yy = y - 3 + j;
					if (xx >= 0 && yy >= 0 && xx < gw && yy < kH)
						sh += std::max(M[size_t(yy) * gw + xx], ext[size_t(yy) * gw + xx]);
				}
			float *d = gl.im.at(x, y);
			over(d, 0, 0, 0, 0.45f * sh / 49.f);
			if (const float e = ext[size_t(y) * gw + x]; e > 0)
				over(d, extc[size_t(y) * gw + x], extc[size_t(y) * gw + x] * 1.12f, extc[size_t(y) * gw + x], e);
			if (const float c = m(x, y); c > 0)
			{
				float r = L.row[y][0], g = L.row[y][1], b = L.row[y][2];
				const float tl = std::max(0.f, c - std::min(m(x - 1, y), m(x, y - 1)));
				const float br = std::max(0.f, c - std::min(m(x + 1, y), m(x, y + 1)));
				const float hl = 0.7f * tl, dk = 0.45f * br * (1 - tl);
				r += (245 - r) * hl - r * dk, g += (248 - g) * hl - g * dk, b += (246 - b) * hl - b * dk;
				over(d, r, g, b, c);
			}
		}
	// its face extent along x' (the mask's own)
	int lo = INT_MAX, hi = INT_MIN;
	for (int y = 0; y < kH; ++y)
		for (int x = 0; x < gw; ++x)
			if (M[size_t(y) * gw + x] > 0.5f)
				lo = std::min(lo, xprime(x, y)), hi = std::max(hi, xprime(x, y));
	gl.x0 = float(lo), gl.x1 = float(hi);
	return gl;
}

// ---- a name -> its letters on a wide canvas (kH rows, title space; columns c0..c1 hold them), not yet fitted to a
// texture. Upper case first (the caller's). false = nothing drawn. (compose fits it to a title; nametitle.hpp makes
// the character name pictures from it - W5 5.10 Part C)
inline bool compose_canvas(Library &L, const std::u32string &text, Img &cv, int &c0, int &c1, std::string *drawn_chars = nullptr)
{
	// the canvas: wide enough for anything; letters placed along x' with the titles' own gaps
	float total = 0;
	std::vector<const Glyph *> gs;
	for (char32_t c : text)
	{
		if (c == U' ')
		{
			gs.push_back(nullptr);
			continue;
		}
		auto it = L.g.find(c);
		if (it == L.g.end())
		{
			Glyph d = draw_glyph(L, c);
			if (!d.im.w)
				continue;
			it = L.g.emplace(c, std::move(d)).first;
		}
		if (it->second.drawn && drawn_chars)
			*drawn_chars += c < 128 ? char(c) : '?';
		gs.push_back(&it->second);
		total += it->second.im.w + L.space;
	}
	const int CW = int(total) + 2 * kW;
	cv.make(CW, kH);
	float pos = float(kW) / 2;
	bool first = true, any = false;
	for (size_t gi = 0; gi < gs.size(); ++gi)
	{
		const Glyph *g = gs[gi];
		if (!g)
		{
			if (!first)
				pos += L.space - L.gap;
			continue;
		}
		if (!first)
			pos += L.gap;
		const int dx = int(std::lround(pos - g->x0)); // source column c -> canvas column g->ox + c + dx
		// a cut letter's band edge next to a space / a drawn letter / the end: its source neighbour's shadow sliver
		// fades out (a cut neighbour covers it, as in the game's own title)
		auto cut = [&](size_t i) { return i < gs.size() && gs[i] && !gs[i]->drawn; };
		const bool fade_l = !g->drawn && !(gi > 0 && cut(gi - 1)), fade_r = !g->drawn && !cut(gi + 1);
		constexpr float kFade = 5.f;
		for (int y = 0; y < kH; ++y)
			for (int x = 0; x < g->im.w; ++x)
			{
				const int X = g->ox + x + dx;
				const float *s = g->im.at(x, y);
				if (X < 0 || X >= CW || s[3] <= 0)
					continue;
				float f = 1.f;
				if (fade_l || fade_r)
				{
					const float xp = float(xprime(g->ox + x, y));
					if (fade_l)
						f = std::min(f, std::clamp((xp - g->b0) / kFade, 0.f, 1.f));
					if (fade_r)
						f = std::min(f, std::clamp((g->b1 - xp) / kFade, 0.f, 1.f));
				}
				float *d = cv.at(X, y);
				const float sa = s[3] / 255.f * f, da = d[3] / 255.f, oa = sa + da * (1 - sa);
				if (oa <= 0)
					continue;
				for (int c = 0; c < 3; ++c)
					d[c] = (s[c] * sa + d[c] * da * (1 - sa)) / oa;
				d[3] = oa * 255.f;
			}
		pos += g->x1 - g->x0;
		first = false, any = true;
	}
	if (!any)
		return false;
	c0 = CW, c1 = -1;
	for (int y = 0; y < kH; ++y)
		for (int x = 0; x < CW; ++x)
			if (cv.at(x, y)[3] > 0)
				c0 = std::min(c0, x), c1 = std::max(c1, x);
	return c1 >= c0;
}

// ---- a name -> the 872x104 title (BGRA bytes, straight alpha). Upper case first (the caller's). false = nothing drawn
inline bool compose(Library &L, const std::u32string &text, std::vector<uint8_t> &bgra, std::string *drawn_chars = nullptr)
{
	Img cv;
	int c0 = 0, c1 = -1;
	if (!compose_canvas(L, text, cv, c0, c1, drawn_chars))
		return false;
	// fit: centred; wider than the texture (minus margins) -> narrowed (horizontal box filter)
	const int margin = 10, avail = kW - 2 * margin, cw = c1 - c0 + 1;
	const float k = cw > avail ? float(avail) / cw : 1.f;
	const int nw = int(cw * k), ox = (kW - nw) / 2;
	bgra.assign(size_t(kW) * kH * 4, 0);
	for (int y = 0; y < kH; ++y)
		for (int X = 0; X < nw; ++X)
		{
			const float s0 = X / k, s1 = (X + 1) / k;
			float acc[4] = {}, wsum = 0;
			for (int sx = int(std::floor(s0)); sx < int(std::ceil(s1)); ++sx)
			{
				const float wgt = std::min(s1, float(sx + 1)) - std::max(s0, float(sx));
				if (wgt <= 0 || sx >= cw)
					continue;
				const float *s = cv.at(c0 + sx, y), al = s[3] / 255.f;
				acc[0] += wgt * s[0] * al, acc[1] += wgt * s[1] * al, acc[2] += wgt * s[2] * al, acc[3] += wgt * s[3];
				wsum += wgt;
			}
			if (wsum <= 0 || acc[3] <= 0.01f)
				continue;
			uint8_t *d = &bgra[(size_t(y) * kW + ox + X) * 4];
			const float a = acc[3] / wsum;
			d[0] = uint8_t(std::clamp(acc[2] * 255.f / acc[3] + 0.5f, 0.f, 255.f));
			d[1] = uint8_t(std::clamp(acc[1] * 255.f / acc[3] + 0.5f, 0.f, 255.f));
			d[2] = uint8_t(std::clamp(acc[0] * 255.f / acc[3] + 0.5f, 0.f, 255.f));
			d[3] = uint8_t(std::clamp(a + 0.5f, 0.f, 255.f));
		}
	return true;
}
} // namespace sttitle
