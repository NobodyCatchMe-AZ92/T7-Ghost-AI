// v2.0 W5 step 5.10 Part C (2026-12-05): BC7 blocks, for the few name pictures the game stores as PF_BC7 (the season 4
// characters' names, the titles of stages 26..32) - a generated picture goes into the game's OWN package, pixels only,
// so the package stays what the engine knows it as (see stages_art.hpp: put_picture). Pure functions, namespace bc7w.
//
// Two of the eight block types are written, whichever fits the block better:
//  - mode 6: one line through RGBA (7-bit ends + a shared low bit each), 16 steps - glows, flat areas, soft edges;
//  - mode 5: a line through RGB (7-bit ends, 4 steps) + alpha apart (8-bit ends, 4 steps) - what DXT5 does, for
//    blocks where colour and alpha go their own ways (a letter's edge over its black depth).
// Layouts checked against the game's own BC7 pictures (a decoder of these two modes reads them right).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace bc7w
{
inline constexpr int kW4[16] = { 0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64 };
inline constexpr int kW2[4] = { 0, 21, 43, 64 };
inline int mix(int a, int b, int w) { return ((64 - w) * a + w * b + 32) >> 6; }

struct Bits
{
	uint8_t *out;
	int pos = 0;
	void put(uint32_t v, int n)
	{
		for (int i = 0; i < n; ++i, ++pos)
			if ((v >> i) & 1)
				out[pos >> 3] |= uint8_t(1 << (pos & 7));
	}
};

// how far a decoded pixel is from the wanted one: alpha, and colour as far as it shows (premultiplied)
inline float miss(const int d[4], const uint8_t s[4])
{
	float e = float(d[3] - s[3]) * float(d[3] - s[3]);
	for (int c = 0; c < 3; ++c)
	{
		const float x = (float(d[c]) * d[3] - float(s[c]) * s[3]) / 255.f;
		e += x * x;
	}
	return e;
}

// the main direction of 16 points of N numbers (power iteration on their covariance); false = all the same
template <int N> inline bool main_axis(const float p[16][N], const float w[16], float mean[N], float dir[N])
{
	float ws = 0, lo[N], hi[N];
	for (int c = 0; c < N; ++c)
		mean[c] = 0, lo[c] = 1e9f, hi[c] = -1e9f;
	for (int i = 0; i < 16; ++i)
	{
		ws += w[i];
		for (int c = 0; c < N; ++c)
			mean[c] += p[i][c] * w[i], lo[c] = std::min(lo[c], p[i][c]), hi[c] = std::max(hi[c], p[i][c]);
	}
	for (int c = 0; c < N; ++c)
		mean[c] /= ws;
	float cov[N][N] = {};
	for (int i = 0; i < 16; ++i)
		for (int a = 0; a < N; ++a)
			for (int b = 0; b < N; ++b)
				cov[a][b] += w[i] * (p[i][a] - mean[a]) * (p[i][b] - mean[b]);
	float len = 0;
	for (int c = 0; c < N; ++c)
		dir[c] = hi[c] - lo[c], len += dir[c] * dir[c];
	if (len < 0.5f)
		return false;
	for (int it = 0; it < 12; ++it)
	{
		float n[N], l = 0;
		for (int a = 0; a < N; ++a)
		{
			n[a] = 0;
			for (int b = 0; b < N; ++b)
				n[a] += cov[a][b] * dir[b];
			l += n[a] * n[a];
		}
		if (l < 1e-6f)
			break;
		l = std::sqrt(l);
		for (int a = 0; a < N; ++a)
			dir[a] = n[a] / l;
	}
	float l = 0;
	for (int c = 0; c < N; ++c)
		l += dir[c] * dir[c];
	l = std::sqrt(l);
	for (int c = 0; c < N; ++c)
		dir[c] /= l;
	return true;
}
// the two ends of the points along their main direction
template <int N> inline void ends(const float p[16][N], const float w[16], float e0[N], float e1[N])
{
	float mean[N], dir[N];
	if (!main_axis<N>(p, w, mean, dir))
	{
		for (int c = 0; c < N; ++c)
			e0[c] = e1[c] = mean[c];
		return;
	}
	float lo = 1e9f, hi = -1e9f;
	for (int i = 0; i < 16; ++i)
	{
		float t = 0;
		for (int c = 0; c < N; ++c)
			t += (p[i][c] - mean[c]) * dir[c];
		lo = std::min(lo, t), hi = std::max(hi, t);
	}
	for (int c = 0; c < N; ++c)
		e0[c] = std::clamp(mean[c] + dir[c] * lo, 0.f, 255.f), e1[c] = std::clamp(mean[c] + dir[c] * hi, 0.f, 255.f);
}

// mode 6. px: 16 pixels RGBA (pt: the same as numbers, see block()). Returns how far off the block is.
inline float mode6(const uint8_t px[16][4], const float pt[16][4], uint8_t out[16])
{
	float w[16], e0[4], e1[4];
	for (int i = 0; i < 16; ++i)
		w[i] = 1;
	ends<4>(pt, w, e0, e1);
	float best = 1e30f;
	int bq[2][4] = {}, bidx[16] = {};
	for (int pb = 0; pb < 4; ++pb)
	{
		const int p0 = pb & 1, p1 = pb >> 1;
		int q[2][4];
		for (int c = 0; c < 4; ++c)
		{
			q[0][c] = std::clamp(int(std::lround((e0[c] - p0) / 2)), 0, 127) << 1 | p0;
			q[1][c] = std::clamp(int(std::lround((e1[c] - p1) / 2)), 0, 127) << 1 | p1;
		}
		float total = 0;
		int idx[16];
		for (int i = 0; i < 16; ++i)
		{
			float be = 1e30f;
			for (int k = 0; k < 16; ++k)
			{
				const int d[4] = { mix(q[0][0], q[1][0], kW4[k]), mix(q[0][1], q[1][1], kW4[k]), mix(q[0][2], q[1][2], kW4[k]), mix(q[0][3], q[1][3], kW4[k]) };
				if (const float e = miss(d, px[i]); e < be)
					be = e, idx[i] = k;
			}
			total += be;
		}
		if (total < best)
		{
			best = total;
			memcpy(bq, q, sizeof q), memcpy(bidx, idx, sizeof idx);
		}
	}
	if (bidx[0] >= 8) // the first index is stored without its top bit: turn the line around
	{
		for (int c = 0; c < 4; ++c)
			std::swap(bq[0][c], bq[1][c]);
		for (int &k : bidx)
			k = 15 - k;
	}
	memset(out, 0, 16);
	Bits b{ out };
	b.put(1u << 6, 7);
	for (int c = 0; c < 4; ++c)
		b.put(bq[0][c] >> 1, 7), b.put(bq[1][c] >> 1, 7);
	b.put(bq[0][0] & 1, 1), b.put(bq[1][0] & 1, 1);
	b.put(bidx[0], 3);
	for (int i = 1; i < 16; ++i)
		b.put(bidx[i], 4);
	return best;
}

// mode 5 (no channel rotation)
inline float mode5(const uint8_t px[16][4], const float pt[16][4], uint8_t out[16])
{
	float p3[16][3], w[16], e0[3], e1[3];
	int amin = 255, amax = 0;
	for (int i = 0; i < 16; ++i)
	{
		for (int c = 0; c < 3; ++c)
			p3[i][c] = pt[i][c];
		w[i] = px[i][3] / 255.f + 0.02f;
		amin = std::min<int>(amin, px[i][3]), amax = std::max<int>(amax, px[i][3]);
	}
	ends<3>(p3, w, e0, e1);
	int q[2][3], ci[16], ai[16], a[2] = { amin, amax };
	for (int c = 0; c < 3; ++c)
	{
		const int q0 = std::clamp(int(std::lround(e0[c] * 127.f / 255.f)), 0, 127), q1 = std::clamp(int(std::lround(e1[c] * 127.f / 255.f)), 0, 127);
		q[0][c] = q0 << 1 | q0 >> 6, q[1][c] = q1 << 1 | q1 >> 6;
	}
	float total = 0;
	for (int i = 0; i < 16; ++i)
	{
		int ba = 1 << 30;
		for (int k = 0; k < 4; ++k)
			if (const int d = std::abs(mix(a[0], a[1], kW2[k]) - px[i][3]); d < ba)
				ba = d, ai[i] = k;
		const int da = mix(a[0], a[1], kW2[ai[i]]);
		float be = 1e30f;
		for (int k = 0; k < 4; ++k)
		{
			const int d[4] = { mix(q[0][0], q[1][0], kW2[k]), mix(q[0][1], q[1][1], kW2[k]), mix(q[0][2], q[1][2], kW2[k]), da };
			if (const float e = miss(d, px[i]); e < be)
				be = e, ci[i] = k;
		}
		total += be;
	}
	if (ci[0] >= 2)
	{
		for (int c = 0; c < 3; ++c)
			std::swap(q[0][c], q[1][c]);
		for (int &k : ci)
			k = 3 - k;
	}
	if (ai[0] >= 2)
	{
		std::swap(a[0], a[1]);
		for (int &k : ai)
			k = 3 - k;
	}
	memset(out, 0, 16);
	Bits b{ out };
	b.put(1u << 5, 6);
	b.put(0, 2);
	for (int c = 0; c < 3; ++c)
		b.put(q[0][c] >> 1, 7), b.put(q[1][c] >> 1, 7);
	b.put(a[0], 8), b.put(a[1], 8);
	b.put(ci[0], 1);
	for (int i = 1; i < 16; ++i)
		b.put(ci[i], 2);
	b.put(ai[0], 1);
	for (int i = 1; i < 16; ++i)
		b.put(ai[i], 2);
	return total;
}

// one block: 16 pixels RGBA -> 16 bytes
inline void block(const uint8_t px[16][4], uint8_t out[16])
{
	// a transparent pixel's colour is not seen: for the fit it takes the block's own (visible) colour, so a soft edge
	// keeps its colour while it fades
	float pt[16][4], sum[3] = {}, ws = 0;
	for (int i = 0; i < 16; ++i)
	{
		const float a = px[i][3] / 255.f;
		ws += a;
		for (int c = 0; c < 3; ++c)
			sum[c] += px[i][c] * a;
	}
	for (int i = 0; i < 16; ++i)
	{
		for (int c = 0; c < 3; ++c)
			pt[i][c] = px[i][3] == 0 ? (ws > 0 ? sum[c] / ws : 0.f) : float(px[i][c]);
		pt[i][3] = px[i][3];
	}
	uint8_t alt[16];
	if (mode5(px, pt, alt) < mode6(px, pt, out))
		memcpy(out, alt, 16);
}

// a whole picture: BGRA, W x H -> BC7 (blocks of 4x4, edge pixels repeated)
inline void encode(const uint8_t *bgra, size_t W, size_t H, uint8_t *dst)
{
	for (size_t by = 0; by < (H + 3) / 4; ++by)
		for (size_t bx = 0; bx < (W + 3) / 4; ++bx, dst += 16)
		{
			uint8_t px[16][4];
			for (int i = 0; i < 16; ++i)
			{
				const size_t x = std::min<size_t>(bx * 4 + i % 4, W - 1), y = std::min<size_t>(by * 4 + i / 4, H - 1);
				const uint8_t *s = &bgra[(y * W + x) * 4];
				px[i][0] = s[2], px[i][1] = s[1], px[i][2] = s[0], px[i][3] = s[3];
			}
			block(px, dst);
		}
}
} // namespace bc7w
