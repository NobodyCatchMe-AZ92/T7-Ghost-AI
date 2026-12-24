// v2.0 W5 step 5.10 Part C (2026-12-05): a character's NAME PICTURES from a name in the game's metal letters, for
// Text add-ons that rename a character. Pure functions (namespace nmpic) on top of stagetitle.hpp's letters - no game
// state, no files; tools/csf_title/test_names.cpp renders samples offline next to the game's own.
//
// The game shows a character's name as three textures (UI_common/Texture2D/ReplaceImages), measured on its own:
//  - CS_CH_NAME_<CODE>, 920x112: Character Select. The stage titles' letters at 5/3 of their size (face rows 30..79,
//    the titles' 33..62), centred on x = 460; a long name fills the width (MASTER RAVEN: 8..913) - narrowed, as the
//    game's own are.
//  - HUD_CH_NAME_L_<CODE> / HUD_CH_NAME_R_<CODE>, 380x52: the lifebar, P1 side / P2 side. The same letters at 2/3
//    (face rows 16..35), brighter, on a BLACK outline (about 4 px around the face, 5 below) in place of the titles'
//    metal depth and soft shadow; the L picture starts at x = 7, the R picture ends at x = 372; widest 359.
// All are made from stagetitle.hpp's unfitted letter canvas (compose_canvas) with ONE resampling each.
#pragma once
#include "stagetitle.hpp"

namespace nmpic
{
constexpr int kSelW = 920, kSelH = 112, kSelFaceTop = 30, kSelMaxW = 904;
constexpr int kBarW = 380, kBarH = 52, kBarFaceTop = 16, kBarLeft = 7, kBarRight = 372, kBarMaxW = 359;
constexpr float kSelScale = 50.f / 30.f, kBarScale = 20.f / 30.f;

// premultiplied RGBA, 0..1
struct Pm
{
	int w = 0, h = 0;
	std::vector<float> p;
	void make(int W, int H) { w = W, h = H, p.assign(size_t(W) * H * 4, 0.f); }
	float *at(int x, int y) { return &p[(size_t(y) * w + x) * 4]; }
	const float *at(int x, int y) const { return &p[(size_t(y) * w + x) * 4]; }
};

inline float cubic(float t) // Catmull-Rom
{
	t = std::fabs(t);
	if (t < 1)
		return 1.5f * t * t * t - 2.5f * t * t + 1;
	if (t < 2)
		return -0.5f * t * t * t + 2.5f * t * t - 4 * t + 2;
	return 0;
}
// the canvas columns c0..c1 (all kH rows) -> an image W x H: canvas (c0, src_y0) lands on (x0, y0), scaled sx / sy.
// Separable Catmull-Rom, widened when shrinking; premultiplied; clamped to 0..alpha.
inline Pm place(const sttitle::Img &cv, int c0, int c1, int W, int H, float x0, float y0, float src_y0, float sx, float sy)
{
	const int cw = c1 - c0 + 1;
	// 1: rows (vertical) -> cw x H
	Pm mid;
	mid.make(cw, H);
	{
		const float st = std::max(1.f, 1.f / sy);
		for (int Y = 0; Y < H; ++Y)
		{
			const float c = (Y + 0.5f - y0) / sy + src_y0 - 0.5f;
			const int a = int(std::floor(c - 2 * st)), b = int(std::ceil(c + 2 * st));
			float wsum = 0;
			std::vector<std::pair<int, float>> taps;
			for (int y = a; y <= b; ++y)
				if (const float k = cubic((y - c) / st); k != 0)
					taps.push_back({ y, k }), wsum += k;
			if (wsum == 0)
				continue;
			for (int x = 0; x < cw; ++x)
			{
				float acc[4] = {};
				for (const auto &[y, k] : taps)
					if (y >= 0 && y < cv.h)
					{
						const float *s = cv.at(c0 + x, y), al = s[3] / 255.f;
						acc[0] += k * s[0] / 255.f * al, acc[1] += k * s[1] / 255.f * al, acc[2] += k * s[2] / 255.f * al, acc[3] += k * al;
					}
				float *d = mid.at(x, Y);
				for (int i = 0; i < 4; ++i)
					d[i] = acc[i] / wsum;
			}
		}
	}
	// 2: columns (horizontal) -> W x H
	Pm out;
	out.make(W, H);
	const float st = std::max(1.f, 1.f / sx);
	for (int X = 0; X < W; ++X)
	{
		const float c = (X + 0.5f - x0) / sx - 0.5f;
		const int a = int(std::floor(c - 2 * st)), b = int(std::ceil(c + 2 * st));
		if (b < 0 || a >= cw)
			continue;
		float wsum = 0;
		std::vector<std::pair<int, float>> taps;
		for (int x = a; x <= b; ++x)
			if (const float k = cubic((x - c) / st); k != 0)
				taps.push_back({ x, k }), wsum += k;
		if (wsum == 0)
			continue;
		for (int Y = 0; Y < H; ++Y)
		{
			float acc[4] = {};
			for (const auto &[x, k] : taps)
				if (x >= 0 && x < cw)
				{
					const float *s = mid.at(x, Y);
					for (int i = 0; i < 4; ++i)
						acc[i] += k * s[i];
				}
			float *d = out.at(X, Y);
			d[3] = std::clamp(acc[3] / wsum, 0.f, 1.f);
			for (int i = 0; i < 3; ++i)
				d[i] = std::clamp(acc[i] / wsum, 0.f, d[3]);
		}
	}
	return out;
}
inline void to_bgra(const Pm &im, std::vector<uint8_t> &bgra)
{
	bgra.assign(size_t(im.w) * im.h * 4, 0);
	for (int y = 0; y < im.h; ++y)
		for (int x = 0; x < im.w; ++x)
		{
			const float *s = im.at(x, y);
			if (s[3] <= 0.004f)
				continue;
			uint8_t *d = &bgra[(size_t(y) * im.w + x) * 4];
			d[0] = uint8_t(std::clamp(s[2] / s[3] * 255.f + 0.5f, 0.f, 255.f));
			d[1] = uint8_t(std::clamp(s[1] / s[3] * 255.f + 0.5f, 0.f, 255.f));
			d[2] = uint8_t(std::clamp(s[0] / s[3] * 255.f + 0.5f, 0.f, 255.f));
			d[3] = uint8_t(std::clamp(s[3] * 255.f + 0.5f, 0.f, 255.f));
		}
}

// the letters' own columns on the canvas (the soft shadow around them left out): alpha above a half
inline void solid_columns(const sttitle::Img &cv, int c0, int c1, int &s0, int &s1)
{
	s0 = c1 + 1, s1 = c0 - 1;
	for (int y = 0; y < cv.h; ++y)
		for (int x = c0; x <= c1; ++x)
			if (cv.at(x, y)[3] > 128.f)
				s0 = std::min(s0, x), s1 = std::max(s1, x);
	if (s1 < s0)
		s0 = c0, s1 = c1;
}

// Character Select: 920x112, centred
inline void select_picture(const sttitle::Img &cv, int c0, int c1, std::vector<uint8_t> &bgra)
{
	int s0, s1;
	solid_columns(cv, c0, c1, s0, s1);
	const float sw = float(s1 - s0 + 1);
	const float sx = std::min(kSelScale, kSelMaxW / sw);
	const float x0 = (kSelW - sw * sx) / 2 - (s0 - c0) * sx;
	to_bgra(place(cv, c0, c1, kSelW, kSelH, x0, float(kSelFaceTop), float(sttitle::kFaceTop), sx, kSelScale), bgra);
}

// the lifebar: 380x52, the P1 picture starts at the left, the P2 picture ends at the right.
// The lifebar look, measured on the game's own (40 pictures):
//  - the face: chrome - near white above (rows 17..25), a dark band (27..30), lighter again (32..34); the titles'
//    greenish metal is brought to these row colours (each row's mean, so the letters' own detail stays);
//  - behind it BLACK: solid for about 4 px to the right and 3.5 px below the face (a hard depth), and a soft glow all
//    around (alpha 0.78 / 0.45 / 0.30 / 0.18 / 0.07 / 0.02 at 1..6 px) - no metal depth, no soft shadow.
inline constexpr float kBarRows[21][3] = { // face rows 16..36: R, G, B
	{ 110, 110, 108 }, { 225, 225, 221 }, { 228, 228, 224 }, { 229, 229, 225 }, { 220, 222, 217 }, { 188, 189, 186 }, { 226, 227, 223 },
	{ 214, 214, 211 }, { 210, 213, 209 }, { 197, 200, 197 }, { 157, 161, 158 }, { 127, 133, 129 }, { 114, 120, 115 }, { 114, 120, 115 },
	{ 118, 123, 118 }, { 131, 136, 130 }, { 149, 153, 144 }, { 145, 149, 139 }, { 145, 149, 139 }, { 121, 124, 116 }, { 73, 75, 69 } };
inline void lifebar_picture(const sttitle::Img &cv, int c0, int c1, bool right, std::vector<uint8_t> &bgra)
{
	int s0, s1;
	solid_columns(cv, c0, c1, s0, s1);
	const float sw = float(s1 - s0 + 1);
	const float sx = std::min(kBarScale, (kBarMaxW - 14.f) / sw);
	// placed with room on both sides; moved to its side at the end (by what is really visible)
	const float left = (kBarW - sw * sx) / 2;
	const Pm im = place(cv, c0, c1, kBarW, kBarH, left - (s0 - c0) * sx, float(kBarFaceTop), float(sttitle::kFaceTop), sx, kBarScale);
	// the face: bright and solid (the titles' depth below it is dark metal, their shadow is thin)
	std::vector<float> face(size_t(kBarW) * kBarH, 0.f);
	float row_sum[kBarH][3] = {}, row_n[kBarH] = {};
	for (int y = 0; y < kBarH; ++y)
		for (int x = 0; x < kBarW; ++x)
		{
			const float *s = im.at(x, y);
			if (s[3] < 0.05f || y < kBarFaceTop - 1 || y > kBarFaceTop + 20)
				continue;
			const float lum = (0.3f * s[0] + 0.59f * s[1] + 0.11f * s[2]) / s[3]; // 0..1, straight
			// (measured on the letters' canvas: the depth below / beside a face is 0.13..0.26 bright, a cut letter's face
			// 0.38 and up, the face of a DRAWN character - a digit, an accented letter - from 0.25 in its dark band: the
			// line is drawn just above the depth, or a drawn character comes out black)
			const float f = std::clamp((lum - 0.26f) / 0.05f, 0.f, 1.f) * std::clamp((s[3] - 0.5f) / 0.4f, 0.f, 1.f);
			face[size_t(y) * kBarW + x] = f;
			if (f > 0.9f)
			{
				for (int c = 0; c < 3; ++c)
					row_sum[y][c] += s[c] / s[3];
				row_n[y] += 1;
			}
		}
	auto face_at = [&](float fx, float fy) { // bilinear
		const int x0 = int(std::floor(fx)), y0 = int(std::floor(fy));
		const float ax = fx - x0, ay = fy - y0;
		float v = 0;
		for (int j = 0; j < 2; ++j)
			for (int i = 0; i < 2; ++i)
			{
				const int xx = x0 + i, yy = y0 + j;
				if (xx >= 0 && yy >= 0 && xx < kBarW && yy < kBarH)
					v += face[size_t(yy) * kBarW + xx] * (i ? ax : 1 - ax) * (j ? ay : 1 - ay);
			}
		return v;
	};
	static constexpr float kGlow[8] = { 1.f, 0.78f, 0.45f, 0.30f, 0.18f, 0.07f, 0.02f, 0.f }; // by distance in px
	Pm out;
	out.make(kBarW, kBarH);
	constexpr int kR = 7;
	for (int y = 0; y < kBarH; ++y)
		for (int x = 0; x < kBarW; ++x)
		{
			// the hard depth: the face swept 4.3 px right / 3.5 px down
			float black = 0;
			for (int t = 0; t <= 8; ++t)
				black = std::max(black, face_at(x - 4.3f * t / 8, y - 3.5f * t / 8));
			// the glow: by the distance to the nearest face pixel
			if (black < 0.99f)
			{
				float best = 99.f;
				for (int j = -kR; j <= kR; ++j)
					for (int i = -kR; i <= kR; ++i)
					{
						const int xx = x + i, yy = y + j;
						if (xx < 0 || yy < 0 || xx >= kBarW || yy >= kBarH)
							continue;
						const float f = face[size_t(yy) * kBarW + xx];
						if (f > 0.05f)
							best = std::min(best, std::sqrt(float(i * i + j * j)) + (1 - f));
					}
				if (best < 7.f)
				{
					const int d0 = int(best);
					black = std::max(black, kGlow[d0] + (kGlow[std::min(d0 + 1, 7)] - kGlow[d0]) * (best - d0));
				}
			}
			const float f = face[size_t(y) * kBarW + x];
			const float *s = im.at(x, y);
			float *d = out.at(x, y);
			float rgb[3] = { 0, 0, 0 };
			if (f > 0 && s[3] > 0)
			{
				const int r = std::clamp(y - kBarFaceTop, 0, 20);
				for (int c = 0; c < 3; ++c)
				{
					const float mean = row_n[y] > 0 ? row_sum[y][c] / row_n[y] : 0.6f;
					rgb[c] = std::clamp(s[c] / s[3] * (kBarRows[r][c] / 255.f) / std::max(mean, 0.05f), 0.f, 1.f);
				}
			}
			d[3] = std::max(black, f);
			for (int c = 0; c < 3; ++c)
				d[c] = rgb[c] * f; // over black, premultiplied
		}
	// to its side: the first / last visible column on the game's own
	int v0 = kBarW, v1 = -1;
	for (int y = 0; y < kBarH; ++y)
		for (int x = 0; x < kBarW; ++x)
			if (out.at(x, y)[3] > 0.16f)
				v0 = std::min(v0, x), v1 = std::max(v1, x);
	Pm moved;
	moved.make(kBarW, kBarH);
	if (v1 >= v0)
	{
		const int dx = right ? kBarRight - v1 : kBarLeft - v0;
		for (int y = 0; y < kBarH; ++y)
			for (int x = 0; x < kBarW; ++x)
				if (const int sxp = x - dx; sxp >= 0 && sxp < kBarW)
					memcpy(moved.at(x, y), out.at(sxp, y), 4 * sizeof(float));
	}
	to_bgra(moved, bgra);
}


// a maker's own lifebar picture (380x52 BGRA, the name anywhere in it) -> on its side: it starts at x 7 for P1,
// ends at x 372 for P2, as the game's own (a picture wider than that room is left where it is)
inline void bar_side(const std::vector<uint8_t> &bgra, bool right, std::vector<uint8_t> &out)
{
	out.assign(size_t(kBarW) * kBarH * 4, 0);
	if (bgra.size() < out.size())
		return;
	int v0 = kBarW, v1 = -1;
	for (int y = 0; y < kBarH; ++y)
		for (int x = 0; x < kBarW; ++x)
			if (bgra[(size_t(y) * kBarW + x) * 4 + 3] > 40)
				v0 = std::min(v0, x), v1 = std::max(v1, x);
	if (v1 < v0)
		return;
	const int dx = v1 - v0 > kBarRight - kBarLeft ? 0 : right ? kBarRight - v1 : kBarLeft - v0;
	for (int y = 0; y < kBarH; ++y)
		for (int x = 0; x < kBarW; ++x)
			if (const int sx = x - dx; sx >= 0 && sx < kBarW)
				memcpy(&out[(size_t(y) * kBarW + x) * 4], &bgra[(size_t(y) * kBarW + sx) * 4], 4);
}
// a name -> the three pictures (BGRA, straight alpha). Upper case first (the caller's). false = nothing to draw
inline bool compose(sttitle::Library &L, const std::u32string &text, std::vector<uint8_t> &select, std::vector<uint8_t> &bar_l,
	std::vector<uint8_t> &bar_r, std::string *drawn_chars = nullptr)
{
	sttitle::Img cv;
	int c0 = 0, c1 = -1;
	if (!sttitle::compose_canvas(L, text, cv, c0, c1, drawn_chars))
		return false;
	select_picture(cv, c0, c1, select);
	lifebar_picture(cv, c0, c1, false, bar_l);
	lifebar_picture(cv, c0, c1, true, bar_r);
	return true;
}
} // namespace nmpic
