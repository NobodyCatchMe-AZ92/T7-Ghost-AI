#pragma once
// W4 4.5 (author 2026-12-04): "a mod with its own still but no movie shows the still with no video".
// A missing .usm hangs Stage Select (the screen waits for the preview player), so the still becomes a real movie:
// a small MPEG-1 stream - ONE intra picture, then "nothing changed" pictures (every macroblock skipped) - inside a
// copy of the game's own preview container (Infinite Azure's StageSelect_20.usm: CRI USM, 1280x720, 30 fps, 360
// frames). Size: ~0.2-0.4 MB instead of 24 MB. No game code here (pure functions; tools/stillmovie_test.cpp checks
// the output with ffmpeg).
//
// USM facts (the project log 2026-12-04; t7-jukebox/tools/usm_crypt.py): chunks = 'CRID' / '@SFV', big-endian header
// {sig, u32 size, u8 ?, u8 payload offset (0x18), u16 padding, ..., u8 type @+0xF (0 data, 1 header, 2 end marker,
// 3 seek), u32 frame time @+0x10, u32 rate @+0x14}; one video packet per picture; packet payloads of >= 0x240 bytes
// are XOR-encrypted (two 32-byte chained masks), smaller ones are plain. Header tables are CRI '@UTF'.
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>

namespace stillmv
{
// ---------------------------------------------------------------- bits
struct Bits
{
	std::vector<uint8_t> out;
	uint32_t acc = 0;
	int n = 0;
	void put(uint32_t v, int bits)
	{
		for (int i = bits - 1; i >= 0; --i)
		{
			acc = (acc << 1) | ((v >> i) & 1);
			if (++n == 8)
				out.push_back(uint8_t(acc)), acc = 0, n = 0;
		}
	}
	void code(const char *s) { for (; *s; ++s) put(*s == '1', 1); }
	void align() { while (n) put(0, 1); }
	void start(uint32_t sc) { align(); put(0x000001, 24), put(sc, 8); }
};

// ---------------------------------------------------------------- MPEG-1 tables
const uint8_t kZigzag[64] = { 0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6,
	7, 14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54,
	47, 55, 62, 63 };
// the intra matrix we send in the sequence header (natural order; = the standard default)
const uint8_t kIntraQ[64] = { 8, 16, 19, 22, 26, 27, 29, 34, 16, 16, 22, 24, 27, 29, 34, 37, 19, 22, 26, 27, 29, 34, 34, 38, 22, 22,
	26, 27, 29, 34, 37, 40, 22, 26, 27, 29, 32, 35, 40, 48, 26, 27, 29, 32, 35, 40, 48, 58, 26, 27, 29, 34, 38, 46, 56, 69, 27, 29,
	35, 38, 46, 56, 69, 83 };
const char *const kDcLum[9] = { "100", "00", "01", "101", "110", "1110", "11110", "111110", "1111110" };
const char *const kDcChr[9] = { "00", "01", "10", "110", "1110", "11110", "111110", "1111110", "11111110" };
// dct_coeff_next (run, level) -> code without the sign bit; anything else is sent with the escape
struct Vlc { int run, level; const char *code; };
const Vlc kAc[] = { { 0, 1, "11" }, { 1, 1, "011" }, { 0, 2, "0100" }, { 2, 1, "0101" }, { 0, 3, "00101" }, { 3, 1, "00111" },
	{ 4, 1, "00110" }, { 1, 2, "000110" }, { 5, 1, "000111" }, { 6, 1, "000101" }, { 7, 1, "000100" }, { 0, 4, "0000110" },
	{ 2, 2, "0000100" }, { 8, 1, "0000111" }, { 9, 1, "0000101" }, { 0, 5, "00100110" }, { 0, 6, "00100001" }, { 1, 3, "00100101" },
	{ 3, 2, "00100100" }, { 10, 1, "00100111" }, { 11, 1, "00100011" }, { 12, 1, "00100010" }, { 13, 1, "00100000" } };
const char *const kMbaInc[34] = { nullptr, "1", "011", "010", "0011", "0010", "00011", "00010", "0000111", "0000110", "00001011",
	"00001010", "00001001", "00001000", "00000111", "00000110", "0000010111", "0000010110", "0000010101", "0000010100",
	"0000010011", "0000010010", "00000100011", "00000100010", "00000100001", "00000100000", "00000011111", "00000011110",
	"00000011101", "00000011100", "00000011011", "00000011010", "00000011001", "00000011000" };

inline void mba_increment(Bits &b, int inc)
{
	while (inc > 33)
		b.code("00000001000"), inc -= 33; // macroblock_escape
	b.code(kMbaInc[inc]);
}

inline void ac_coef(Bits &b, int run, int level)
{
	const int a = level < 0 ? -level : level;
	for (const Vlc &v : kAc)
		if (v.run == run && v.level == a)
			return b.code(v.code), b.put(level < 0, 1);
	b.code("000001"), b.put(uint32_t(run), 6); // escape
	if (a < 128)
		b.put(uint32_t(level & 0xFF), 8);
	else if (level > 0)
		b.put(0x00, 8), b.put(uint32_t(level), 8);
	else
		b.put(0x80, 8), b.put(uint32_t(level + 256), 8);
}

// ---------------------------------------------------------------- the pictures
struct Planes { int w = 0, h = 0; std::vector<uint8_t> y, cb, cr; }; // w, h = multiples of 16; chroma w/2 x h/2

inline Planes to_ycbcr(const std::vector<uint8_t> &bgra, int W, int H)
{
	Planes p;
	p.w = (W + 15) & ~15, p.h = (H + 15) & ~15;
	p.y.assign(size_t(p.w) * p.h, 16), p.cb.assign(size_t(p.w / 2) * (p.h / 2), 128), p.cr.assign(p.cb.size(), 128);
	std::vector<float> cbf(size_t(p.w) * p.h), crf(cbf.size());
	for (int y = 0; y < p.h; ++y)
		for (int x = 0; x < p.w; ++x)
		{
			const uint8_t *s = &bgra[(size_t(std::min(y, H - 1)) * W + std::min(x, W - 1)) * 4];
			const float r = s[2] / 255.f, g = s[1] / 255.f, bl = s[0] / 255.f; // BT.601, studio range
			p.y[size_t(y) * p.w + x] = uint8_t(std::clamp(16.f + 65.481f * r + 128.553f * g + 24.966f * bl + 0.5f, 0.f, 255.f));
			cbf[size_t(y) * p.w + x] = 128.f - 37.797f * r - 74.203f * g + 112.f * bl;
			crf[size_t(y) * p.w + x] = 128.f + 112.f * r - 93.786f * g - 18.214f * bl;
		}
	for (int y = 0; y < p.h / 2; ++y)
		for (int x = 0; x < p.w / 2; ++x)
		{
			auto avg = [&](const std::vector<float> &c) {
				const size_t i = size_t(2 * y) * p.w + 2 * x;
				return uint8_t(std::clamp((c[i] + c[i + 1] + c[i + p.w] + c[i + p.w + 1]) / 4.f + 0.5f, 0.f, 255.f));
			};
			p.cb[size_t(y) * (p.w / 2) + x] = avg(cbf), p.cr[size_t(y) * (p.w / 2) + x] = avg(crf);
		}
	return p;
}

inline void fdct8x8(const float in[64], float out[64])
{
	static float c[8][8];
	static bool init = false;
	if (!init)
	{
		for (int u = 0; u < 8; ++u)
			for (int x = 0; x < 8; ++x)
				c[u][x] = float((u ? 1.0 : std::sqrt(0.5)) * 0.5 * std::cos((2 * x + 1) * u * 3.14159265358979 / 16));
		init = true;
	}
	float t[64];
	for (int y = 0; y < 8; ++y)
		for (int u = 0; u < 8; ++u)
		{
			float s = 0;
			for (int x = 0; x < 8; ++x)
				s += c[u][x] * in[y * 8 + x];
			t[y * 8 + u] = s;
		}
	for (int u = 0; u < 8; ++u)
		for (int v = 0; v < 8; ++v)
		{
			float s = 0;
			for (int y = 0; y < 8; ++y)
				s += c[v][y] * t[y * 8 + u];
			out[v * 8 + u] = s; // = 1/4 C(u) C(v) sum f cos cos (MPEG's normalisation)
		}
}

// one intra block: dc predictor in / out (in units of 8)
inline void intra_block(Bits &b, const uint8_t *src, int stride, int q, bool chroma, int &pred)
{
	float in[64], F[64];
	for (int y = 0; y < 8; ++y)
		for (int x = 0; x < 8; ++x)
			in[y * 8 + x] = src[y * stride + x];
	fdct8x8(in, F);
	const int dc = std::clamp(int(std::lround(F[0] / 8.0f)), 1, 254);
	const int diff = dc - pred;
	pred = dc;
	int size = 0;
	for (int a = diff < 0 ? -diff : diff; a; a >>= 1)
		++size;
	b.code((chroma ? kDcChr : kDcLum)[size]);
	if (size)
		b.put(uint32_t(diff > 0 ? diff : diff + (1 << size) - 1), size);
	int run = 0;
	for (int k = 1; k < 64; ++k)
	{
		const int i = kZigzag[k];
		int level = int(std::lround(8.0f * F[i] / float(q * kIntraQ[i])));
		level = std::clamp(level, -255, 255);
		if (!level)
		{
			++run;
			continue;
		}
		ac_coef(b, run, level), run = 0;
	}
	b.code("10"); // EOB
}

struct Stream { std::vector<std::vector<uint8_t>> pictures; int q = 0; };

// frames pictures: [0] = sequence header + GOP + I picture, [1..] = skipped P pictures; the last one ends the sequence.
// q starts at q0 and rises until the I picture fits max_i bytes.
inline Stream encode(const std::vector<uint8_t> &bgra, int W, int H, int frames, int rate_code, uint32_t vbv_size,
	size_t max_i, int q0 = 3)
{
	const Planes p = to_ycbcr(bgra, W, H);
	const int mbw = p.w / 16, mbh = p.h / 16;
	Stream st;
	for (int q = q0; q <= 31; ++q)
	{
		Bits b;
		b.start(0xB3); // sequence header
		b.put(uint32_t(W), 12), b.put(uint32_t(H), 12), b.put(1, 4), b.put(uint32_t(rate_code), 4);
		b.put(0x3FFFF, 18), b.put(1, 1), b.put(vbv_size & 0x3FF, 10), b.put(0, 1);
		b.put(1, 1); // load_intra_quantiser_matrix
		for (int k = 0; k < 64; ++k)
			b.put(kIntraQ[kZigzag[k]], 8);
		b.put(0, 1); // default non-intra matrix
		b.start(0xB8); // GOP: time code 0 (marker bit), closed
		b.put(0, 1), b.put(0, 5), b.put(0, 6), b.put(1, 1), b.put(0, 6), b.put(0, 6), b.put(1, 1), b.put(0, 1);
		b.start(0x00); // I picture
		b.put(0, 10), b.put(1, 3), b.put(0xFFFF, 16), b.put(0, 1);
		for (int my = 0; my < mbh; ++my)
		{
			b.start(uint32_t(0x01 + my));
			b.put(uint32_t(q), 5), b.put(0, 1);
			int py = 128, pcb = 128, pcr = 128;
			for (int mx = 0; mx < mbw; ++mx)
			{
				b.code("1"); // address increment 1
				b.code("1"); // macroblock_type: intra
				for (int k = 0; k < 4; ++k)
					intra_block(b, &p.y[size_t(my * 16 + (k / 2) * 8) * p.w + mx * 16 + (k % 2) * 8], p.w, q, false, py);
				intra_block(b, &p.cb[size_t(my * 8) * (p.w / 2) + mx * 8], p.w / 2, q, true, pcb);
				intra_block(b, &p.cr[size_t(my * 8) * (p.w / 2) + mx * 8], p.w / 2, q, true, pcr);
			}
		}
		b.align();
		if (b.out.size() <= max_i || q == 31)
		{
			st.pictures.push_back(std::move(b.out)), st.q = q;
			break;
		}
	}
	for (int f = 1; f < frames; ++f)
	{
		Bits b;
		b.start(0x00); // P picture, every macroblock = the previous picture's
		b.put(uint32_t(f & 0x3FF), 10), b.put(2, 3), b.put(0xFFFF, 16), b.put(0, 1), b.put(1, 3), b.put(0, 1);
		for (int my = 0; my < mbh; ++my)
		{
			b.start(uint32_t(0x01 + my));
			b.put(1, 5), b.put(0, 1); // quantiser (unused), extra bit
			// first and last macroblock of a slice must be coded: "motion compensated, not coded", vector 0
			b.code("1"), b.code("001"), b.code("1"), b.code("1");
			if (mbw > 1)
				mba_increment(b, mbw - 1), b.code("001"), b.code("1"), b.code("1");
		}
		if (f == frames - 1)
			b.start(0xB7); // sequence end
		b.align();
		st.pictures.push_back(std::move(b.out));
	}
	return st;
}

// ---------------------------------------------------------------- the USM container
inline uint32_t be32(const uint8_t *p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }
inline void wbe32(uint8_t *p, uint32_t v) { p[0] = uint8_t(v >> 24), p[1] = uint8_t(v >> 16), p[2] = uint8_t(v >> 8), p[3] = uint8_t(v); }
inline void wbe16(uint8_t *p, uint32_t v) { p[0] = uint8_t(v >> 8), p[1] = uint8_t(v); }

struct Chunk { size_t off, pay, end; uint8_t type; char sig[5]; };
inline std::vector<Chunk> chunks(const std::vector<uint8_t> &d)
{
	std::vector<Chunk> r;
	for (size_t o = 0; o + 0x20 <= d.size();)
	{
		const uint32_t size = be32(&d[o + 4]);
		const uint32_t pad = uint32_t(d[o + 10]) << 8 | d[o + 11];
		Chunk c{ o, o + 8 + d[o + 9], o + 8 + size - pad, d[o + 15], {} };
		memcpy(c.sig, &d[o], 4);
		if (c.end > d.size() || c.pay > c.end)
			break;
		r.push_back(c);
		o += 8 + size;
	}
	return r;
}

inline void encrypt(uint8_t *p, size_t len)
{
	static const uint8_t k2[32] = { 0xc2, 0xba, 0x30, 0x6f, 0x3a, 0x26, 0xfd, 0x3d, 0xeb, 0x7c, 0xcf, 0x45, 0xc2, 0x7b, 0x84, 0x89,
		0x61, 0xa3, 0x76, 0x7f, 0x6c, 0x39, 0x0e, 0xf5, 0x77, 0x5e, 0x66, 0x1d, 0xb1, 0xaa, 0x17, 0x2a };
	if (len < 0x40 || len - 0x40 < 0x200)
		return;
	const size_t size = len - 0x40;
	const std::vector<uint8_t> plain(p, p + len);
	uint8_t m[32];
	for (int i = 0; i < 32; ++i)
		m[i] = uint8_t(~k2[i]);
	for (size_t i = 0; i < 0x100; ++i)
		m[i & 31] ^= plain[0x100 + 0x40 + i], p[0x40 + i] = plain[0x40 + i] ^ m[i & 31];
	memcpy(m, k2, 32);
	for (size_t i = 0x100; i < size; ++i)
		p[0x40 + i] = plain[0x40 + i] ^ m[i & 31], m[i & 31] = plain[0x40 + i] ^ k2[i & 31];
}

// CRI @UTF: the byte positions of one column's per-row values (storage "per row" only)
inline std::vector<std::pair<size_t, int>> utf_cells(const std::vector<uint8_t> &d, size_t pay, const char *col)
{
	std::vector<std::pair<size_t, int>> r;
	if (memcmp(&d[pay], "@UTF", 4) != 0)
		return r;
	const size_t t = pay + 8;
	const uint32_t rows_off = uint32_t(d[t + 2]) << 8 | d[t + 3], str_off = be32(&d[t + 4]);
	const int ncol = d[t + 16] << 8 | d[t + 17], rowlen = d[t + 18] << 8 | d[t + 19];
	const uint32_t nrow = be32(&d[t + 20]);
	static const int kSize[16] = { 1, 1, 2, 2, 4, 4, 8, 8, 4, 0, 4, 8, 0, 0, 0, 0 };
	size_t p = t + 24;
	int at = 0, want = -1, want_size = 0;
	for (int c = 0; c < ncol; ++c)
	{
		const uint8_t flag = d[p];
		const char *name = reinterpret_cast<const char *>(&d[t + str_off + be32(&d[p + 1])]);
		p += 5;
		const int sz = kSize[flag & 0xF];
		if ((flag & 0xF0) == 0x30)
			p += size_t(sz);
		else if ((flag & 0xF0) == 0x50)
		{
			if (!strcmp(name, col))
				want = at, want_size = sz;
			at += sz;
		}
	}
	if (want >= 0)
		for (uint32_t i = 0; i < nrow; ++i)
			r.push_back({ t + rows_off + size_t(i) * rowlen + size_t(want), want_size });
	(void)at;
	return r;
}

inline void set_cell(std::vector<uint8_t> &d, const std::pair<size_t, int> &c, uint64_t v)
{
	for (int i = 0; i < c.second; ++i)
		d[c.first + size_t(i)] = uint8_t(v >> (8 * (c.second - 1 - i)));
}

// the template's headers + our pictures (one per template video packet, same frame times) + its end marker.
// usm_name = the file name stored in the CRID table (same length as the template's - it is patched in place)
inline bool build_usm(const std::vector<uint8_t> &tpl, const std::vector<std::vector<uint8_t>> &pics, std::vector<uint8_t> &out,
	std::string &why)
{
	const std::vector<Chunk> cs = chunks(tpl);
	std::vector<const Chunk *> vid;
	const Chunk *crid = nullptr, *seek = nullptr, *end = nullptr;
	for (const Chunk &c : cs)
	{
		if (!memcmp(c.sig, "CRID", 4))
			crid = &c;
		else if (!memcmp(c.sig, "@SFV", 4) && c.type == 0)
			vid.push_back(&c);
		else if (!memcmp(c.sig, "@SFV", 4) && c.type == 3)
			seek = &c;
		else if (!memcmp(c.sig, "@SFV", 4) && c.type == 2 && !vid.empty())
			end = &c;
	}
	if (!crid || !seek || !end || vid.size() != pics.size())
		return why = "template layout (" + std::to_string(vid.size()) + " video packets)", false;
	out.assign(tpl.begin(), tpl.begin() + ptrdiff_t(vid[0]->off)); // CRID, header, seek info, end markers
	const size_t first = out.size();
	for (size_t i = 0; i < pics.size(); ++i)
	{
		const std::vector<uint8_t> &pic = pics[i];
		const size_t o = out.size();
		const size_t pad = (0x20 - (0x20 + pic.size()) % 0x20) % 0x20;
		out.insert(out.end(), tpl.begin() + ptrdiff_t(vid[i]->off), tpl.begin() + ptrdiff_t(vid[i]->off + 0x20)); // header (frame time)
		wbe32(&out[o + 4], uint32_t(0x18 + pic.size() + pad));
		wbe16(&out[o + 10], uint32_t(pad));
		out.insert(out.end(), pic.begin(), pic.end());
		encrypt(&out[o + 0x20], pic.size());
		out.insert(out.end(), pad, 0);
	}
	out.insert(out.end(), tpl.begin() + ptrdiff_t(end->off), tpl.begin() + ptrdiff_t(end->end + (end->off + 8 + be32(&tpl[end->off + 4]) - end->end)));
	// tables: file sizes, every seek point = the first picture (frame 0: the only intra picture)
	const uint64_t tsize = tpl.size(), nsize = out.size();
	for (auto c : utf_cells(out, crid->pay, "filesize"))
	{
		uint64_t v = 0;
		for (int i = 0; i < c.second; ++i)
			v = v << 8 | out[c.first + size_t(i)];
		set_cell(out, c, v + nsize - tsize);
	}
	for (auto c : utf_cells(out, seek->pay, "ofs_byte"))
		set_cell(out, c, first);
	for (auto c : utf_cells(out, seek->pay, "ofs_frmid"))
		set_cell(out, c, 0);
	return true;
}
} // namespace stillmv
