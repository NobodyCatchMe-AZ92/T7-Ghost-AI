// v2.0 W4 step 4.6 (2026-12-05): a stage's LAYOUT read from its level files - pure functions (no game access),
// namespace stlay. Used by the Custom Stage Framework's online check (stages_layout.hpp) and kept as the route for
// the Ghost AI's wall awareness on custom stages (a later task: the project log 2026-12-05).
//
// What a level file (cooked UE 4.14 package, file version 508) holds for the fight (the project log "W4 4.6 recon"):
//  - walls: every actor of a class named *WallBreak*_C (BP_WallBreak_C) has a StaticMeshComponent on the 256 cm cube
//    SM_CommonBox; its RelativeLocation / RelativeRotation (yaw) / RelativeScale3D give a 2D box (half sizes
//    128 x scale; the game tests walls in 2D, floors apart by FloorNo). The owner's WallAttribute (0 normal,
//    5 balcony) and FloorNo; a BREAKABLE wall is one whose owner has DisableCollisionWhenBroken set (G Corp
//    Helipad, Howard Estate: attribute 0 like any wall; a filled DestructibleActors list alone is only looks -
//    Dragon's Nest has one on a wall that never opens). Walls in stgNN_geom carry the explicit collision profile
//    TKWallCollision, walls in stgNN_reload none (the blueprint's default) - both count; an explicit other profile
//    (NoCollision) does not.
//  - floor breaks: *FloorBreak*_C actors (FloorNo; breakable unless bFloorBreakable is written as false).
//  - starts: TekkenPlayerStart* actors (PosType: absent = the round's start; StageSequenceId = the floor). The game
//    takes place and facing from the actor's own capsule "CollisionCapsule"; a mod whose names were hex-edited
//    ("xollisionCapsule", Brimstone and Forest) starts at the middle facing 0 whatever its file says (measured).
// Comparing two layouts box by box is wrong (mods re-cut the wall pieces along the same wall lines): compare() draws
// the boxes on a 2 cm grid, per floor and per break state, and compares the ENCLOSED free area (not reachable from
// outside). Author's rule 2026-12-05: seams under 20 cm are ignored (every box is grown by 10 cm first - the same for
// both sides, so the faces still line up), wall faces must match within 2 cm (one cell).
#pragma once
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <tuple>
#include <vector>

namespace stlay {

// ---------------------------------------------------------------- zlib inflate (RFC 1950 / 1951), for compressed paks
struct Inflate
{
	const uint8_t *in;
	size_t inlen, inpos = 0;
	uint8_t *out;
	size_t outlen, outpos = 0;
	uint32_t bitbuf = 0;
	int bitcnt = 0;
	bool bad = false;
	static constexpr int kFast = 10;
	struct Huff
	{
		uint16_t count[16], symbol[288];
		uint16_t fast[1 << kFast]; // (symbol << 4) | length, 0 = longer than kFast
	};
	void fill(int need)
	{
		while (bitcnt < need && inpos < inlen)
			bitbuf |= uint32_t(in[inpos++]) << bitcnt, bitcnt += 8;
	}
	int bits(int need)
	{
		if (!need)
			return 0;
		fill(need);
		if (bitcnt < need)
			return bad = true, 0;
		const int v = int(bitbuf & ((1u << need) - 1));
		bitbuf >>= need, bitcnt -= need;
		return v;
	}
	static bool build(Huff &h, const uint16_t *len, int n)
	{
		memset(h.count, 0, sizeof h.count), memset(h.fast, 0, sizeof h.fast);
		for (int i = 0; i < n; ++i)
			++h.count[len[i]];
		if (h.count[0] == n)
			return true; // no codes: decoding fails later if one is needed
		int left = 1;
		for (int l = 1; l < 16; ++l)
			if (left <<= 1, left -= h.count[l]; left < 0)
				return false;
		uint16_t offs[16], next[16];
		offs[1] = 0;
		for (int l = 1; l < 15; ++l)
			offs[l + 1] = uint16_t(offs[l] + h.count[l]);
		uint16_t code = 0;
		for (int l = 1; l < 16; ++l)
			next[l] = code, code = uint16_t((code + h.count[l]) << 1);
		for (int s = 0; s < n; ++s)
			if (const int l = len[s])
			{
				h.symbol[offs[l]++] = uint16_t(s);
				const uint16_t c = next[l]++;
				if (l <= kFast)
				{
					uint32_t rev = 0;
					for (int b = 0; b < l; ++b)
						rev |= uint32_t((c >> b) & 1) << (l - 1 - b);
					for (uint32_t i = rev; i < (1u << kFast); i += 1u << l)
						h.fast[i] = uint16_t((s << 4) | l);
				}
			}
		return true;
	}
	int decode(const Huff &h)
	{
		fill(15);
		if (const uint16_t e = h.fast[bitbuf & ((1u << kFast) - 1)])
		{
			const int l = e & 15;
			if (l > bitcnt)
				return bad = true, -1;
			bitbuf >>= l, bitcnt -= l;
			return e >> 4;
		}
		int code = 0, first = 0, index = 0;
		for (int l = 1; l <= 15; ++l)
		{
			if (bitcnt < l)
				return bad = true, -1;
			code |= int((bitbuf >> (l - 1)) & 1);
			const int count = h.count[l];
			if (code - count < first)
			{
				bitbuf >>= l, bitcnt -= l;
				return h.symbol[index + (code - first)];
			}
			index += count, first += count, first <<= 1, code <<= 1;
		}
		return bad = true, -1;
	}
	bool codes(const Huff &lc, const Huff &dc)
	{
		static const uint16_t lbase[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
		static const uint16_t lext[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
		static const uint16_t dbase[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
		static const uint16_t dext[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
		for (;;)
		{
			int sym = decode(lc);
			if (bad)
				return false;
			if (sym < 256)
			{
				if (outpos >= outlen)
					return false;
				out[outpos++] = uint8_t(sym);
			}
			else if (sym == 256)
				return true;
			else
			{
				sym -= 257;
				if (sym >= 29)
					return false;
				const int len = lbase[sym] + bits(lext[sym]);
				const int ds = decode(dc);
				if (bad || ds < 0 || ds >= 30)
					return false;
				const size_t dist = size_t(dbase[ds]) + size_t(bits(dext[ds]));
				if (bad || dist > outpos || outpos + size_t(len) > outlen)
					return false;
				for (int i = 0; i < len; ++i, ++outpos)
					out[outpos] = out[outpos - dist];
			}
		}
	}
	bool run()
	{
		for (int last = 0; !last;)
		{
			last = bits(1);
			const int type = bits(2);
			if (bad)
				return false;
			if (type == 0)
			{
				inpos -= size_t(bitcnt / 8), bitbuf = 0, bitcnt = 0; // back to the byte boundary
				if (inpos + 4 > inlen)
					return false;
				const unsigned len = in[inpos] | (in[inpos + 1] << 8), nlen = in[inpos + 2] | (in[inpos + 3] << 8);
				inpos += 4;
				if (len != (~nlen & 0xFFFF) || inpos + len > inlen || outpos + len > outlen)
					return false;
				memcpy(out + outpos, in + inpos, len), inpos += len, outpos += len;
			}
			else if (type == 1)
			{
				static Huff lc, dc;
				static bool made = false;
				if (!made)
				{
					uint16_t l[288];
					for (int i = 0; i < 288; ++i)
						l[i] = uint16_t(i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8);
					build(lc, l, 288);
					for (int i = 0; i < 30; ++i)
						l[i] = 5;
					build(dc, l, 30);
					made = true;
				}
				if (!codes(lc, dc))
					return false;
			}
			else if (type == 2)
			{
				static const uint8_t order[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
				const int nlen = bits(5) + 257, ndist = bits(5) + 1, ncode = bits(4) + 4;
				if (bad || nlen > 286 || ndist > 30)
					return false;
				uint16_t l[320] = {};
				for (int i = 0; i < ncode; ++i)
					l[order[i]] = uint16_t(bits(3));
				Huff cl, lc, dc;
				if (bad || !build(cl, l, 19))
					return false;
				for (int i = 0; i < nlen + ndist;)
				{
					const int sym = decode(cl);
					if (bad || sym < 0)
						return false;
					if (sym < 16)
						l[i++] = uint16_t(sym);
					else
					{
						int rep = 0;
						uint16_t v = 0;
						if (sym == 16)
						{
							if (!i)
								return false;
							v = l[i - 1], rep = 3 + bits(2);
						}
						else
							rep = sym == 17 ? 3 + bits(3) : 11 + bits(7);
						if (bad || i + rep > nlen + ndist)
							return false;
						while (rep--)
							l[i++] = v;
					}
				}
				if (!l[256] || !build(lc, l, nlen) || !build(dc, l + nlen, ndist) || !codes(lc, dc))
					return false;
			}
			else
				return false;
		}
		return true;
	}
};

// one zlib stream -> exactly dn bytes
inline bool inflate_zlib(const uint8_t *src, size_t n, uint8_t *dst, size_t dn)
{
	if (n < 6 || (src[0] & 0x0F) != 8 || ((src[0] << 8) | src[1]) % 31 || (src[1] & 0x20))
		return false;
	Inflate z{ src + 2, n - 2, 0, dst, dn };
	return z.run() && z.outpos == dn;
}

// a file out of a UE4 pak (v3 / v4, not encrypted): `off` = its entry header (the pak index's offset). Plain or
// zlib-compressed (block offsets are absolute in these versions).
// `limit`: only the first bytes of the file (a level file's header)
inline bool read_entry(const std::wstring &long_path, uint64_t off, std::vector<uint8_t> &out, std::string &err, uint64_t limit = ~0ull)
{
	HANDLE h = CreateFileW(long_path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
	if (h == INVALID_HANDLE_VALUE)
		return err = "the pak cannot be opened", false;
	auto read_at = [&](uint64_t o, void *dst, size_t n) {
		LARGE_INTEGER li;
		li.QuadPart = LONGLONG(o);
		if (!SetFilePointerEx(h, li, nullptr, FILE_BEGIN))
			return false;
		uint8_t *p = static_cast<uint8_t *>(dst);
		while (n)
		{
			DWORD got = 0;
			const DWORD want = DWORD(std::min<size_t>(n, 64u << 20));
			if (!ReadFile(h, p, want, &got, nullptr) || got != want)
				return false;
			p += got, n -= got;
		}
		return true;
	};
	uint8_t hd[48];
	bool ok = read_at(off, hd, sizeof hd);
	uint64_t csize = 0, usize = 0;
	uint32_t comp = 0;
	if (ok)
		memcpy(&csize, hd + 8, 8), memcpy(&usize, hd + 16, 8), memcpy(&comp, hd + 24, 4);
	const uint64_t full = usize;
	usize = std::min(usize, limit);
	if (!ok)
		err = "its entry cannot be read";
	else if (full > (768ull << 20) || csize > (768ull << 20))
		ok = false, err = "the file is too large";
	else if (comp == 0)
	{
		uint8_t tail[5];
		ok = read_at(off + 48, tail, 5); // the "encrypted" byte is 1 in the game's own paks though the data is plain: the content decides
		out.resize(size_t(usize));
		ok = ok && read_at(off + 53, out.data(), out.size());
		if (!ok)
			err = "its data cannot be read";
	}
	else if (comp == 1)
	{
		uint32_t nb = 0;
		ok = read_at(off + 48, &nb, 4) && nb > 0 && nb < (1u << 20);
		std::vector<uint64_t> bl(size_t(nb) * 2);
		uint8_t tail[5] = {};
		uint32_t bsize = 0;
		ok = ok && read_at(off + 52, bl.data(), bl.size() * 8) && read_at(off + 52 + uint64_t(nb) * 16, tail, 5);
		memcpy(&bsize, tail + 1, 4);
		ok = ok && bsize > 0;
		out.resize(size_t(usize));
		std::vector<uint8_t> cb;
		size_t done = 0;
		std::vector<uint8_t> blk;
		for (uint32_t i = 0; ok && i < nb && done < out.size(); ++i)
		{
			const uint64_t a = bl[2 * i], b = bl[2 * i + 1];
			const size_t whole = size_t(std::min<uint64_t>(bsize, full - uint64_t(i) * bsize)), want = std::min(whole, out.size() - done);
			ok = b > a && b - a < (64u << 20) && whole > 0 && uint64_t(i) * bsize < full;
			if (ok)
			{
				cb.resize(size_t(b - a)), blk.resize(whole);
				ok = read_at(a, cb.data(), cb.size()) && inflate_zlib(cb.data(), cb.size(), blk.data(), whole);
				if (ok)
					memcpy(out.data() + done, blk.data(), want);
			}
			done += want;
		}
		ok = ok && done == out.size();
		if (!ok)
			err = "its compressed data cannot be read";
	}
	else
		ok = false, err = "an unknown compression method";
	CloseHandle(h);
	if (!ok)
		out.clear();
	return ok;
}

// ---------------------------------------------------------------- the layout
struct Wall
{
	float x = 0, y = 0, yaw = 0, hx = 0, hy = 0;
	int attr = 0, floor = 0;
	float z = 0;
	int brk = 0; // 1 = breakable
	int kind() const { return attr * 2 + brk; } // 0 = a plain wall
};
inline std::string kind_name(int k) { return k == 1 ? "breakable" : (k & 1 ? "breakable attribute-" : "attribute-") + std::to_string(k / 2); }
struct Start { std::string name, kind; int seq = 0; float x = 0, y = 0, z = 0, yaw = 0; bool plain = false; /* renamed capsule: place / facing = none */ bool game_start() const { return kind.empty() || kind == "GAME_START"; } };
struct FloorBreak { int floor = 0; bool breakable = true; float x = 0, y = 0, z = 0; };
struct Level
{
	std::vector<Wall> walls;
	std::vector<Start> starts;
	std::vector<FloorBreak> breaks;
	std::vector<std::string> odd; // wall-like things this reader cannot turn into a box (tilted, another mesh)
	void add(const Level &o)
	{
		walls.insert(walls.end(), o.walls.begin(), o.walls.end()), starts.insert(starts.end(), o.starts.begin(), o.starts.end());
		breaks.insert(breaks.end(), o.breaks.begin(), o.breaks.end()), odd.insert(odd.end(), o.odd.begin(), o.odd.end());
	}
};
using Layout = Level; // a stage's layout = its level files' data together

// ---------------------------------------------------------------- level file reader
struct Pkg
{
	const uint8_t *b = nullptr;
	size_t n = 0;
	std::vector<std::string> names;
	struct Imp { int32_t name_i, name_n; };
	struct Exp { int32_t cls, outer, name_i, name_n, size, off; };
	std::vector<Imp> imps;
	std::vector<Exp> exps;
	bool rd(size_t o, void *dst, size_t k) const { return o <= n && k <= n - o ? (memcpy(dst, b + o, k), true) : false; }
	int32_t i32(size_t o) const { int32_t v = 0; rd(o, &v, 4); return v; }
	std::string fname(int32_t i, int32_t num) const
	{
		if (i < 0 || size_t(i) >= names.size())
			return "?";
		return num ? names[size_t(i)] + "_" + std::to_string(num - 1) : names[size_t(i)];
	}
	std::string obj(int32_t idx) const // an object index -> its name ("" = none)
	{
		if (idx < 0 && size_t(-idx - 1) < imps.size())
			return fname(imps[size_t(-idx - 1)].name_i, imps[size_t(-idx - 1)].name_n);
		if (idx > 0 && size_t(idx - 1) < exps.size())
			return fname(exps[size_t(idx - 1)].name_i, exps[size_t(idx - 1)].name_n);
		return "";
	}
	bool fstr(size_t &p, std::string &out) const
	{
		int32_t len = 0;
		if (!rd(p, &len, 4))
			return false;
		p += 4;
		out.clear();
		if (len > 0)
		{
			if (size_t(len) > n - p)
				return false;
			out.assign(reinterpret_cast<const char *>(b + p), size_t(len - 1)), p += size_t(len);
		}
		else if (len < 0)
		{
			const size_t k = size_t(-int64_t(len));
			if (k * 2 > n - p)
				return false;
			for (size_t i = 0; i + 1 < k; ++i)
				out += char(b[p + 2 * i]); // names are ASCII
			p += 2 * k;
		}
		return true;
	}
	bool open(const uint8_t *data, size_t size, std::string &err)
	{
		b = data, n = size;
		if (n < 64 || uint32_t(i32(0)) != 0x9E2A83C1u)
			return err = "not a package", false;
		const int32_t ncustom = i32(20);
		if (i32(4) != -7 || ncustom < 0 || ncustom > 64)
			return err = "another package version", false;
		size_t p = 24 + size_t(ncustom) * 20 + 4; // ... custom versions, total header size
		std::string folder;
		if (!fstr(p, folder))
			return err = "bad summary", false;
		p += 4; // package flags
		const int32_t name_c = i32(p), name_o = i32(p + 4), exp_c = i32(p + 16), exp_o = i32(p + 20), imp_c = i32(p + 24), imp_o = i32(p + 28);
		if (name_c < 0 || name_c > (4 << 20) || exp_c < 0 || exp_c > (4 << 20) || imp_c < 0 || imp_c > (4 << 20) || name_o <= 0 || size_t(name_o) >= n ||
			size_t(exp_o) + size_t(exp_c) * 96 > n || size_t(imp_o) + size_t(imp_c) * 28 > n)
			return err = "bad tables", false;
		names.reserve(size_t(name_c));
		size_t q = size_t(name_o);
		for (int32_t i = 0; i < name_c; ++i)
		{
			std::string s;
			if (!fstr(q, s))
				return err = "bad name table", false;
			q += 4; // the two hashes
			names.push_back(std::move(s));
		}
		imps.resize(size_t(imp_c));
		for (int32_t i = 0; i < imp_c; ++i)
			imps[size_t(i)] = { i32(size_t(imp_o) + 28 * size_t(i) + 20), i32(size_t(imp_o) + 28 * size_t(i) + 24) };
		exps.resize(size_t(exp_c));
		for (int32_t i = 0; i < exp_c; ++i)
		{
			const size_t o = size_t(exp_o) + 96 * size_t(i);
			exps[size_t(i)] = { i32(o), i32(o + 12), i32(o + 16), i32(o + 20), i32(o + 28), i32(o + 32) };
		}
		return true;
	}
	// the tagged properties of [pos, end): fn(name, type, struct / enum / inner name, value, size, bool value);
	// false = malformed
	template <class F> bool props(size_t pos, size_t end, F &&fn) const
	{
		auto nm = [&](size_t &p, std::string &out) {
			if (p + 8 > end)
				return false;
			out = fname(i32(p), 0), p += 8;
			return true;
		};
		for (int guard = 0; guard < 4096; ++guard)
		{
			std::string name, type, extra;
			if (!nm(pos, name))
				return false;
			if (name == "None")
				return true;
			if (!nm(pos, type) || pos + 8 > end)
				return false;
			const int32_t size = i32(pos);
			pos += 8; // size, array index
			uint8_t bv = 0;
			if (type == "StructProperty")
			{
				if (!nm(pos, extra))
					return false;
				pos += 16;
			}
			else if (type == "BoolProperty")
			{
				if (pos + 1 > end)
					return false;
				bv = b[pos++];
			}
			else if (type == "ByteProperty" || type == "EnumProperty" || type == "ArrayProperty" || type == "SetProperty" || type == "MapProperty")
			{
				if (!nm(pos, extra))
					return false;
				if (type == "MapProperty")
					pos += 8;
			}
			if (pos + 1 > end)
				return false;
			if (b[pos++])
				pos += 16; // property guid
			if (size < 0 || pos + size_t(size) > end)
				return false;
			fn(name, type, extra, pos, size_t(size), bv);
			pos += size_t(size);
		}
		return false;
	}
};

struct Comp { bool found = false, loc = false; float x = 0, y = 0, z = 0, pitch = 0, yaw = 0, roll = 0, sx = 1, sy = 1, sz = 1; std::string profile, mesh; bool no_collision = false; };

inline Comp read_comp(const Pkg &P, int32_t idx)
{
	Comp c;
	if (idx <= 0 || size_t(idx - 1) >= P.exps.size())
		return c;
	const Pkg::Exp &e = P.exps[size_t(idx - 1)];
	if (e.off < 0 || e.size < 0 || size_t(e.off) + size_t(e.size) > P.n)
		return c;
	c.found = true;
	auto f3 = [&](size_t at, float &a, float &b, float &d) { float v[3] = {}; P.rd(at, v, 12); a = v[0], b = v[1], d = v[2]; };
	P.props(size_t(e.off), size_t(e.off) + size_t(e.size), [&](const std::string &name, const std::string &type, const std::string &extra, size_t at, size_t size, uint8_t) {
		if (type == "StructProperty" && size == 12 && name == "RelativeLocation")
			f3(at, c.x, c.y, c.z), c.loc = true;
		else if (type == "StructProperty" && size == 12 && name == "RelativeRotation")
			f3(at, c.pitch, c.yaw, c.roll);
		else if (type == "StructProperty" && size == 12 && name == "RelativeScale3D")
			f3(at, c.sx, c.sy, c.sz);
		else if (type == "ObjectProperty" && size == 4 && name == "StaticMesh")
			c.mesh = P.obj(P.i32(at));
		else if (type == "StructProperty" && extra == "BodyInstance")
			P.props(at, at + size, [&](const std::string &n2, const std::string &t2, const std::string &, size_t a2, size_t s2, uint8_t) {
				if (n2 == "CollisionProfileName" && t2 == "NameProperty" && s2 == 8)
					c.profile = P.fname(P.i32(a2), 0);
				else if (n2 == "CollisionEnabled" && t2 == "ByteProperty" && s2 == 8)
					c.no_collision = P.fname(P.i32(a2), 0).find("NoCollision") != std::string::npos;
			});
	});
	return c;
}

// a level file's first bytes: `need` = the size of its header (names + tables; 0 = not a package this reader knows)
inline size_t header_size(const uint8_t *data, size_t size)
{
	if (size < 64)
		return 0;
	int32_t tag, legacy, ncustom;
	memcpy(&tag, data, 4), memcpy(&legacy, data + 4, 4), memcpy(&ncustom, data + 20, 4);
	if (uint32_t(tag) != 0x9E2A83C1u || legacy != -7 || ncustom < 0 || ncustom > 64 || 24 + size_t(ncustom) * 20 + 4 > size)
		return 0;
	int32_t total;
	memcpy(&total, data + 24 + size_t(ncustom) * 20, 4);
	return total > 0 ? size_t(total) : 0;
}

// a level file's header (header_size bytes): can the file hold layout data at all? false + err = unreadable
inline bool mentions_layout(const uint8_t *data, size_t size, bool &any, std::string &err)
{
	Pkg P;
	any = false;
	if (!P.open(data, size, err))
		return false;
	for (const std::string &s : P.names)
		any = any || s.find("WallBreak") != std::string::npos || s.find("FloorBreak") != std::string::npos || s.rfind("TekkenPlayerStart", 0) == 0 ||
			s == "TKWallCollision";
	return true;
}

// one level file -> its layout data. false = unreadable (err says why)
inline bool parse_level(const uint8_t *data, size_t size, Level &out, std::string &err)
{
	Pkg P;
	if (!P.open(data, size, err))
		return false;
	bool any = false, wall_profile = false;
	for (const std::string &s : P.names)
	{
		any = any || s.find("WallBreak") != std::string::npos || s.find("FloorBreak") != std::string::npos || s.rfind("TekkenPlayerStart", 0) == 0;
		wall_profile = wall_profile || s == "TKWallCollision";
	}
	if (!any && !wall_profile)
		return true;
	auto cls = [&](const Pkg::Exp &e) { return P.obj(e.cls); };
	auto ends = [](const std::string &s, const char *t) { const size_t k = strlen(t); return s.size() >= k && s.compare(s.size() - k, k, t) == 0; };
	char buf[256];
	std::vector<uint8_t> wall_owner(P.exps.size(), 0);
	for (size_t k = 0; k < P.exps.size(); ++k)
	{
		const Pkg::Exp &e = P.exps[k];
		const std::string cn = cls(e);
		const bool wall = cn.find("WallBreak") != std::string::npos && ends(cn, "_C"), fbreak = cn.find("FloorBreak") != std::string::npos && ends(cn, "_C");
		const bool start = cn.rfind("TekkenPlayerStart", 0) == 0;
		if (!wall && !fbreak && !start)
			continue;
		if (e.off < 0 || e.size < 0 || size_t(e.off) + size_t(e.size) > P.n)
			return err = "an actor outside the file", false;
		int attr = 0, floor = 0, seq = 0, root = 0, brk = 0;
		bool breakable = true, destr = false, vanish = false;
		std::string kind;
		if (!P.props(size_t(e.off), size_t(e.off) + size_t(e.size), [&](const std::string &name, const std::string &type, const std::string &, size_t at, size_t sz, uint8_t bv) {
				if (type == "IntProperty" && sz == 4 && name == "WallAttribute")
					attr = P.i32(at);
				else if (type == "IntProperty" && sz == 4 && name == "FloorNo")
					floor = P.i32(at);
				else if (type == "IntProperty" && sz == 4 && name == "StageSequenceId")
					seq = P.i32(at);
				else if (type == "ObjectProperty" && sz == 4 && name == "RootComponent")
					root = P.i32(at);
				else if (type == "BoolProperty" && name == "bFloorBreakable")
					breakable = bv != 0;
				else if (type == "BoolProperty" && name == "DisableCollisionWhenBroken")
					brk = brk || bv != 0;
				else if (type == "ArrayProperty" && sz >= 4 && name == "DestructibleActors")
					destr = P.i32(at) > 0;
				else if (type == "FloatProperty" && sz == 4 && (name == "BrokenWallVanishingStartSecond" || name == "BrokenWallVanishingEndSecond"))
				{
					const int32_t bits = P.i32(at);
					float v = 0;
					memcpy(&v, &bits, 4);
					vanish = vanish || v > 0;
				}
				else if (type == "ByteProperty" && sz == 8 && name == "PosType")
				{
					kind = P.fname(P.i32(at), 0);
					if (const size_t i = kind.find("SPT_"); i != std::string::npos)
						kind = kind.substr(i + 4);
				}
			}))
			return err = "an actor's properties are unreadable (" + P.fname(e.name_i, e.name_n) + ")", false;
		// its root component: the one RootComponent names, else its first child of the expected kind
		const char *want = start ? "CapsuleComponent" : "StaticMeshComponent";
		if (root <= 0 || size_t(root - 1) >= P.exps.size() || P.exps[size_t(root - 1)].outer != int32_t(k + 1))
		{
			root = 0;
			for (size_t j = 0; j < P.exps.size() && !root; ++j)
				if (P.exps[j].outer == int32_t(k + 1) && cls(P.exps[j]) == want)
					root = int32_t(j + 1);
		}
		// v2.0 task 4 (2026-12-24): a wall also OPENS when it breaks into pieces that vanish - DestructibleActors + a written
		// BrokenWallVanishingStart / EndSecond, without DisableCollisionWhenBroken: the hidden stage stg18 (id 38, copied by the
		// Laboratory mod - author: its walls open into another area like Howard Estate's), Jungle Outpost (day) stg26's wall
		// (stg02's twin has the flag). DestructibleActors alone stays "looks only" (Dragon's Nest's wall never opens)
		if (wall && !brk && destr && vanish)
			brk = 1;
		const Comp c = read_comp(P, root);
		const std::string an = P.fname(e.name_i, e.name_n);
		if (wall)
		{
			wall_owner[k] = 1;
			if (!c.found)
			{
				out.odd.push_back("wall " + an + " without a component");
				continue;
			}
			if ((!c.profile.empty() && c.profile != "TKWallCollision") || c.no_collision)
				continue; // switched off
			if (std::fabs(c.pitch) > 0.5f || std::fabs(c.roll) > 0.5f || (!c.mesh.empty() && c.mesh != "SM_CommonBox"))
			{
				snprintf(buf, sizeof buf, "wall %.1f %.1f yaw %.1f pitch %.1f roll %.1f scale %.3f %.3f mesh %s attr %d floor %d", c.x, c.y, c.yaw, c.pitch, c.roll,
					c.sx, c.sy, c.mesh.c_str(), attr, floor);
				out.odd.push_back(buf);
				continue;
			}
			out.walls.push_back({ c.x, c.y, c.yaw, 128.f * std::fabs(c.sx), 128.f * std::fabs(c.sy), attr, floor, c.z, brk });
		}
		else if (fbreak)
			out.breaks.push_back({ floor, breakable, c.x, c.y, c.z });
		else if (root > 0 && P.fname(P.exps[size_t(root - 1)].name_i, P.exps[size_t(root - 1)].name_n) == "CollisionCapsule")
			out.starts.push_back({ an, kind, seq, c.x, c.y, c.z, c.yaw });
		else
			out.starts.push_back({ an, kind, seq, 0, 0, 0, 0, true });
	}
	// a wall profile written on anything else: a box when it is the common cube, else noted
	if (wall_profile)
		for (size_t k = 0; k < P.exps.size(); ++k)
		{
			const Pkg::Exp &e = P.exps[k];
			if (e.outer > 0 && size_t(e.outer - 1) < wall_owner.size() && wall_owner[size_t(e.outer - 1)])
				continue;
			if (!ends(cls(e), "Component"))
				continue;
			const Comp c = read_comp(P, int32_t(k + 1));
			if (!c.found || c.profile != "TKWallCollision" || c.no_collision)
				continue;
			if (c.mesh == "SM_CommonBox" && std::fabs(c.pitch) <= 0.5f && std::fabs(c.roll) <= 0.5f)
				out.walls.push_back({ c.x, c.y, c.yaw, 128.f * std::fabs(c.sx), 128.f * std::fabs(c.sy), 0, 0, c.z });
			else
			{
				snprintf(buf, sizeof buf, "wall profile on %s (%s) at %.1f %.1f yaw %.1f scale %.3f %.3f mesh %s", cls(e).c_str(),
					P.obj(e.outer).c_str(), c.x, c.y, c.yaw, c.sx, c.sy, c.mesh.c_str());
				out.odd.push_back(buf);
			}
		}
	return true;
}

// ---------------------------------------------------------------- a level's data as text (the cache)
inline std::string to_text(const Level &l)
{
	std::string s = "stlay 5\n";
	char b[512];
	for (const Wall &w : l.walls)
		snprintf(b, sizeof b, "wall %.9g %.9g %.9g %.9g %.9g %d %d %.9g %d\n", w.x, w.y, w.yaw, w.hx, w.hy, w.attr, w.floor, w.z, w.brk), s += b;
	for (const Start &t : l.starts)
		snprintf(b, sizeof b, "start %s %s %d %.9g %.9g %.9g %.9g %d\n", t.name.empty() ? "-" : t.name.c_str(), t.kind.empty() ? "-" : t.kind.c_str(), t.seq, t.x, t.y, t.z, t.yaw, int(t.plain)), s += b;
	for (const FloorBreak &f : l.breaks)
		snprintf(b, sizeof b, "fbreak %d %d %.9g %.9g %.9g\n", f.floor, int(f.breakable), f.x, f.y, f.z), s += b;
	for (const std::string &o : l.odd)
		s += "odd " + o + "\n";
	return s + "end\n";
}

inline bool from_text(const std::string &s, Level &l)
{
	size_t p = 0;
	bool head = false, end = false;
	while (p < s.size())
	{
		size_t e = s.find('\n', p);
		if (e == std::string::npos)
			e = s.size();
		const std::string line = s.substr(p, e - p);
		p = e + 1;
		char a[128] = {}, k[64] = {};
		if (line == "stlay 5")
			head = true;
		else if (line == "end")
			end = true;
		else if (line.rfind("wall ", 0) == 0)
		{
			Wall w;
			if (sscanf(line.c_str(), "wall %f %f %f %f %f %d %d %f %d", &w.x, &w.y, &w.yaw, &w.hx, &w.hy, &w.attr, &w.floor, &w.z, &w.brk) != 9)
				return false;
			l.walls.push_back(w);
		}
		else if (line.rfind("start ", 0) == 0)
		{
			Start t;
			int plain = 0;
			if (sscanf(line.c_str(), "start %127s %63s %d %f %f %f %f %d", a, k, &t.seq, &t.x, &t.y, &t.z, &t.yaw, &plain) != 8)
				return false;
			t.plain = plain != 0;
			t.name = strcmp(a, "-") ? a : "", t.kind = strcmp(k, "-") ? k : "";
			l.starts.push_back(t);
		}
		else if (line.rfind("fbreak ", 0) == 0)
		{
			FloorBreak f;
			int br = 1;
			if (sscanf(line.c_str(), "fbreak %d %d %f %f %f", &f.floor, &br, &f.x, &f.y, &f.z) != 5)
				return false;
			f.breakable = br != 0;
			l.breaks.push_back(f);
		}
		else if (line.rfind("odd ", 0) == 0)
			l.odd.push_back(line.substr(4));
	}
	return head && end;
}

// ---------------------------------------------------------------- comparison
constexpr float kCell = 2.f;    // cm
constexpr float kGrow = 10.f;   // every box is grown by this: seams under 20 cm close
constexpr float kReach = 12800.f; // boxes further than this from the origin are parked, not walls of the fight

struct Grid
{
	int w = 0, h = 0;
	float x0 = 0, y0 = 0, cell = kCell;
	std::vector<uint8_t> c;
	size_t count() const { return size_t(std::count(c.begin(), c.end(), uint8_t(1))); }
	double area_m2() const { return double(count()) * cell * cell / 1e4; }
};

template <class Pred> bool frame(const std::vector<Wall> &a, const std::vector<Wall> &b, Pred &&use, Grid &g)
{
	float lo[2] = { 1e9f, 1e9f }, hi[2] = { -1e9f, -1e9f };
	for (const std::vector<Wall> *v : { &a, &b })
		for (const Wall &w : *v)
			if (use(w) && std::fabs(w.x) < kReach && std::fabs(w.y) < kReach)
			{
				const float r = std::hypot(w.hx + kGrow, w.hy + kGrow);
				lo[0] = std::min(lo[0], w.x - r), hi[0] = std::max(hi[0], w.x + r), lo[1] = std::min(lo[1], w.y - r), hi[1] = std::max(hi[1], w.y + r);
			}
	if (lo[0] > hi[0])
		return false;
	for (int i = 0; i < 2; ++i)
		lo[i] = std::max(lo[i], -kReach - 2000.f) - 8 * kCell, hi[i] = std::min(hi[i], kReach + 2000.f) + 8 * kCell;
	g.cell = kCell;
	while (double(hi[0] - lo[0]) / g.cell * (double(hi[1] - lo[1]) / g.cell) > 16e6)
		g.cell *= 2; // walls spread over more than about 80 m: coarser cells (compare() does not call that "same")
	g.x0 = lo[0], g.y0 = lo[1], g.w = int((hi[0] - lo[0]) / g.cell) + 1, g.h = int((hi[1] - lo[1]) / g.cell) + 1;
	return true;
}

template <class Pred> void raster(const std::vector<Wall> &walls, Pred &&use, float grow, Grid &g)
{
	g.c.assign(size_t(g.w) * size_t(g.h), 0);
	for (const Wall &w : walls)
	{
		if (!use(w) || std::fabs(w.x) >= kReach || std::fabs(w.y) >= kReach)
			continue;
		const float hx = w.hx + grow, hy = w.hy + grow, r = std::hypot(hx, hy);
		const float cs = std::cos(w.yaw * 3.14159265f / 180.f), sn = std::sin(w.yaw * 3.14159265f / 180.f);
		const int i0 = std::max(0, int((w.x - r - g.x0) / g.cell) - 1), i1 = std::min(g.w, int((w.x + r - g.x0) / g.cell) + 2);
		const int j0 = std::max(0, int((w.y - r - g.y0) / g.cell) - 1), j1 = std::min(g.h, int((w.y + r - g.y0) / g.cell) + 2);
		for (int j = j0; j < j1; ++j)
		{
			const float dy = (j + 0.5f) * g.cell + g.y0 - w.y;
			uint8_t *row = &g.c[size_t(j) * size_t(g.w)];
			for (int i = i0; i < i1; ++i)
			{
				const float dx = (i + 0.5f) * g.cell + g.x0 - w.x;
				if (std::fabs(dx * cs + dy * sn) <= hx && std::fabs(-dx * sn + dy * cs) <= hy)
					row[i] = 1;
			}
		}
	}
}

// the free cells that cannot be reached from the grid's border (4-connected)
inline void enclosed(const Grid &walls, Grid &out)
{
	out = walls;
	const int W = walls.w, H = walls.h;
	std::vector<uint8_t> &c = out.c; // 1 wall, 0 free -> 2 reached from outside
	std::vector<int> st;
	auto push = [&](int i, int j) {
		uint8_t &v = c[size_t(j) * size_t(W) + size_t(i)];
		if (!v)
			v = 2, st.push_back(j * W + i);
	};
	for (int i = 0; i < W; ++i)
		push(i, 0), push(i, H - 1);
	for (int j = 0; j < H; ++j)
		push(0, j), push(W - 1, j);
	while (!st.empty())
	{
		const int k = st.back();
		st.pop_back();
		const int i = k % W, j = k / W;
		if (i > 0)
			push(i - 1, j);
		if (i + 1 < W)
			push(i + 1, j);
		if (j > 0)
			push(i, j - 1);
		if (j + 1 < H)
			push(i, j + 1);
	}
	for (uint8_t &v : c)
		v = v == 0 ? 1 : 0;
}

// cells of a with no cell of b in their 3 x 3 neighbourhood
inline size_t outside(const Grid &a, const Grid &b)
{
	size_t n = 0;
	for (int j = 0; j < a.h; ++j)
		for (int i = 0; i < a.w; ++i)
			if (a.c[size_t(j) * size_t(a.w) + size_t(i)])
			{
				bool hit = false;
				for (int dj = -1; dj <= 1 && !hit; ++dj)
					for (int di = -1; di <= 1 && !hit; ++di)
						if (const int x = i + di, y = j + dj; x >= 0 && y >= 0 && x < a.w && y < a.h)
							hit = b.c[size_t(y) * size_t(a.w) + size_t(x)] != 0;
				n += !hit;
			}
	return n;
}

enum Verdict { kPending = 0, kSame = 1, kUnique = 2, kUnchecked = 3 };

struct Result
{
	Verdict verdict = kUnchecked;
	std::string why;                 // the first difference (or why it could not be checked)
	std::vector<std::string> lines;  // per floor / state: areas (for the log)
};

inline bool same_walls(std::vector<Wall> a, std::vector<Wall> b)
{
	auto key = [](const Wall &p, const Wall &q) {
		return std::tie(p.floor, p.attr, p.brk, p.x, p.y, p.yaw, p.hx, p.hy) < std::tie(q.floor, q.attr, q.brk, q.x, q.y, q.yaw, q.hx, q.hy);
	};
	if (a.size() != b.size())
		return false;
	std::sort(a.begin(), a.end(), key), std::sort(b.begin(), b.end(), key);
	for (size_t i = 0; i < a.size(); ++i)
		if (key(a[i], b[i]) || key(b[i], a[i]))
			return false;
	return true;
}

// the mod's layout against the vanilla stage's, both in the same coordinates
inline Result compare_fixed(const Layout &m, const Layout &v)
{
	Result r;
	char buf[320];
	// things the reader cannot draw: only fine when both sides have exactly the same
	{
		std::vector<std::string> a = m.odd, b = v.odd;
		std::sort(a.begin(), a.end()), std::sort(b.begin(), b.end());
		if (a != b)
			return r.verdict = kUnchecked, r.why = "a wall of a kind this check cannot read (" + (a.empty() ? b[0] : a[0]) + ")", r;
	}
	r.verdict = kSame;
	bool coarse = false; // a grid coarser than the rule's 2 cm was needed
	auto differ = [&](const std::string &why) {
		if (r.verdict != kUnique)
			r.verdict = kUnique, r.why = why;
	};
	// walls: per floor, per break state
	std::vector<int> floors, attrs;
	for (const std::vector<Wall> *l : { &m.walls, &v.walls })
		for (const Wall &w : *l)
		{
			if (std::find(floors.begin(), floors.end(), w.floor) == floors.end())
				floors.push_back(w.floor);
			if (w.kind() && std::find(attrs.begin(), attrs.end(), w.kind()) == attrs.end())
				attrs.push_back(w.kind());
		}
	std::sort(floors.begin(), floors.end()), std::sort(attrs.begin(), attrs.end());
	if (same_walls(m.walls, v.walls))
		r.lines.push_back("walls: the same " + std::to_string(m.walls.size()) + " boxes");
	else
		for (int fl : floors)
		{
			// states: every wall; without the walls of one kind (breakable / an attribute); the plain walls only
			std::vector<int> states{ -1 };
			states.insert(states.end(), attrs.begin(), attrs.end());
			if (attrs.size() > 1)
				states.push_back(-2);
			for (int st : states)
			{
				auto use = [&](const Wall &w) { return w.floor == fl && (st == -1 || (st == -2 ? w.kind() == 0 : w.kind() != st)); };
				auto has = [&](const std::vector<Wall> &l, int attr) {
					return std::any_of(l.begin(), l.end(), [&](const Wall &w) { return w.floor == fl && (attr < 0 || w.kind() == attr); });
				};
				if (st >= 0 && !has(m.walls, st) && !has(v.walls, st))
					continue;
				const std::string what = "floor " + std::to_string(fl) + (st == -1 ? ", every wall" : st == -2 ? ", the plain walls only" : ", without the " + kind_name(st) + " walls");
				Grid g, wm, wv, em, ev;
				if (!frame(m.walls, v.walls, use, g))
					continue;
				coarse = coarse || g.cell > kCell;
				wm = g, wv = g;
				raster(m.walls, use, kGrow, wm), raster(v.walls, use, kGrow, wv);
				enclosed(wm, em), enclosed(wv, ev);
				const size_t am = em.count(), av = ev.count();
				size_t d1, d2;
				if (!am && !av) // open on both sides: the walls themselves
					d1 = outside(wm, wv), d2 = outside(wv, wm);
				else
					d1 = outside(em, ev), d2 = outside(ev, em);
				snprintf(buf, sizeof buf, "%s: enclosed area %.1f m2 (the stage's own %.1f m2), %zu + %zu cell(s) apart, %.0f cm cells", what.c_str(),
					em.area_m2(), ev.area_m2(), d1, d2, g.cell);
				r.lines.push_back(buf);
				if (d1 || d2)
				{
					snprintf(buf, sizeof buf, "%s: the fighting area differs (%.1f m2, the stage's own %.1f m2)", what.c_str(), em.area_m2(), ev.area_m2());
					differ(buf);
				}
			}
		}
	if (coarse && r.verdict == kSame)
		r.verdict = kUnchecked, r.why = "its walls are spread too far apart to compare within 2 cm";
	// floor breaks: the breakable ones, by floor and place
	{
		auto list = [](const Layout &l) {
			std::vector<FloorBreak> o;
			for (const FloorBreak &f : l.breaks)
				if (f.breakable)
					o.push_back(f);
			std::sort(o.begin(), o.end(), [](const FloorBreak &a, const FloorBreak &b) { return std::tie(a.floor, a.x, a.y, a.z) < std::tie(b.floor, b.x, b.y, b.z); });
			return o;
		};
		const std::vector<FloorBreak> a = list(m), b = list(v);
		bool eq = a.size() == b.size();
		for (size_t i = 0; eq && i < a.size(); ++i)
			eq = a[i].floor == b[i].floor && std::fabs(a[i].x - b[i].x) <= 2 && std::fabs(a[i].y - b[i].y) <= 2 && std::fabs(a[i].z - b[i].z) <= 2;
		snprintf(buf, sizeof buf, "floor breaks: %zu (the stage's own %zu)", a.size(), b.size());
		r.lines.push_back(buf);
		if (!eq)
			differ("the floor breaks differ");
	}
	// the round's start markers: every one of either side needs a partner (floor, place within 2 cm, facing)
	{
		auto list = [](const Layout &l) {
			std::vector<Start> o;
			for (const Start &s : l.starts)
				if (s.game_start())
					o.push_back(s);
			return o;
		};
		const std::vector<Start> a = list(m), b = list(v);
		auto has = [](const std::vector<Start> &l, const Start &s) {
			return std::any_of(l.begin(), l.end(), [&](const Start &t) {
				float dy = std::fabs(std::fmod(std::fabs(t.yaw - s.yaw), 360.f));
				dy = std::min(dy, 360.f - dy);
				return t.seq == s.seq && std::fabs(t.x - s.x) <= 2 && std::fabs(t.y - s.y) <= 2 && std::fabs(t.z - s.z) <= 2 && dy <= 0.5f;
			});
		};
		const Start *odd_one = nullptr;
		bool mine = true;
		for (const Start &s : a)
			if (!odd_one && !has(b, s))
				odd_one = &s, mine = true;
		for (const Start &s : b)
			if (!odd_one && !has(a, s))
				odd_one = &s, mine = false;
		snprintf(buf, sizeof buf, "round start markers: %zu (the stage's own %zu)", a.size(), b.size());
		r.lines.push_back(buf);
		if (odd_one)
		{
			snprintf(buf, sizeof buf, "the round start differs (%s marker at %.0f, %.0f, %.0f facing %.0f, floor %d)", mine ? "its" : "the stage's own", odd_one->x,
				odd_one->y, odd_one->z, odd_one->yaw, odd_one->seq);
			differ(buf);
		}
	}
	return r;
}

// The mod's layout against the vanilla stage's, AS SEEN FROM WHERE THE ROUND STARTS. Measured 2026-12-05 (dev log "csf
// dev: start positions", Practice): the fighters start around the GAME_START marker, P1 -> P2 along its facing + 90 -
// Geometric Plane (facing 0), Blossom Shrine (90: the fight starts turned by 90), Brimstone and Fire (-90). A mod whose
// marker is turned or moved plays the same online as long as the walls are the same FROM THE MARKER (the author played
// Blossom Shrine and Brimstone and Forest online without a desync: both arenas are the same shape turned by 90). So:
// when the markers differ, the mod's layout is turned / moved so that its marker lies on the stage's own, then compared.
inline Result compare(const Layout &m0, const Layout &v)
{
	auto starts = [](const Layout &l) {
		std::vector<Start> o;
		for (const Start &s : l.starts)
			if (s.game_start())
				o.push_back(s);
		return o;
	};
	auto turn = [](float a) { // into (-180, 180]
		a = std::fmod(a, 360.f);
		return a > 180.f ? a - 360.f : a <= -180.f ? a + 360.f : a;
	};
	auto alike = [&](const Start &s, const Start &t) {
		return s.seq == t.seq && std::fabs(s.x - t.x) <= 2 && std::fabs(s.y - t.y) <= 2 && std::fabs(s.z - t.z) <= 2 && std::fabs(turn(s.yaw - t.yaw)) <= 0.5f;
	};
	const std::vector<Start> a = starts(m0), b = starts(v);
	std::vector<std::string> notes;
	for (const Start &s : a)
		if (s.plain)
			notes.push_back("round start marker " + s.name + ": its capsule is not the game's own (renamed) - the game starts at the middle, facing 0");
	bool same_marks = true;
	for (const Start &s : a)
		same_marks = same_marks && std::any_of(b.begin(), b.end(), [&](const Start &t) { return alike(s, t); });
	for (const Start &s : b)
		same_marks = same_marks && std::any_of(a.begin(), a.end(), [&](const Start &t) { return alike(s, t); });
	Result r;
	if (same_marks)
		r = compare_fixed(m0, v);
	else
	{
		// one marker per floor sequence on both sides, and the same turn + move for every one of them
		bool ok = !a.empty() && !b.empty();
		const Start *ma = nullptr, *mb = nullptr;
		float d = 0;
		auto apply = [&](float x, float y, float &ox, float &oy) {
			const float c = std::cos(d * 3.14159265f / 180.f), s = std::sin(d * 3.14159265f / 180.f), ux = x - ma->x, uy = y - ma->y;
			ox = mb->x + ux * c - uy * s, oy = mb->y + ux * s + uy * c;
		};
		for (const std::vector<Start> *l : { &a, &b })
			for (const Start &s : *l)
			{
				const Start *pa = nullptr, *pb = nullptr;
				for (const Start &t : a)
					if (t.seq == s.seq)
						ok = ok && (!pa || alike(*pa, t)), pa = pa ? pa : &t;
				for (const Start &t : b)
					if (t.seq == s.seq)
						ok = ok && (!pb || alike(*pb, t)), pb = pb ? pb : &t;
				ok = ok && pa && pb;
				if (!ok)
					break;
				if (!ma)
					ma = pa, mb = pb, d = turn(pb->yaw - pa->yaw);
				float x, y;
				apply(pa->x, pa->y, x, y);
				ok = ok && std::fabs(turn(pb->yaw - pa->yaw - d)) <= 0.5f && std::fabs(x - pb->x) <= 2 && std::fabs(y - pb->y) <= 2 && std::fabs(pa->z - pb->z) <= 2;
			}
		if (!ok)
			r = compare_fixed(m0, v); // says how the markers differ
		else
		{
			Layout m = m0;
			for (Wall &w : m.walls)
				apply(w.x, w.y, w.x, w.y), w.yaw += d;
			for (FloorBreak &f : m.breaks)
				apply(f.x, f.y, f.x, f.y);
			for (Start &s : m.starts)
				apply(s.x, s.y, s.x, s.y), s.yaw = turn(s.yaw + d);
			r = compare_fixed(m, v);
			char buf[256];
			snprintf(buf, sizeof buf, "the round starts turned by %.0f deg%s (its marker at %.0f, %.0f facing %.0f; the stage's own at %.0f, %.0f facing %.0f) - compared from the start marker",
				-d, std::fabs(ma->x - mb->x) > 2 || std::fabs(ma->y - mb->y) > 2 ? " and moved" : "", ma->x, ma->y, ma->yaw, mb->x, mb->y, mb->yaw);
			r.lines.insert(r.lines.begin(), buf);
			if (r.verdict == kUnique)
				r.why = "the round starts elsewhere and from there " + r.why;
		}
	}
	r.lines.insert(r.lines.begin(), notes.begin(), notes.end());
	return r;
}

// ---------------------------------------------------------------- outlines (the route for the Ghost AI, not used yet)
// A layout as the AI's wall maps hold a stage (src/walls.hpp, walls.txt): per floor a counter-clockwise outline of
// the fighting area, each edge a wall / balcony / breakable wall, one outline per break state ("intact", one per
// group of breakable walls opened, "all_open"). Built from the same grid as the comparison: the enclosed area's
// border, straightened (3 cm) and moved back out by the 10 cm the boxes were grown. Coordinates: the level's own
// (cm, x / y); to_walls_text() writes them in walls.txt's form (root units, 10 per cm; axes: see kAxes).
struct OEdge { float ax, ay, bx, by; int attr; }; // attr: 0 wall, 5 balcony (the wall's WallAttribute), 1 breakable
struct OPhase { std::string name; std::vector<OEdge> e; double area_m2 = 0; };
struct OFloor
{
	int floor_no = 0;
	int area = 0;                // 0 = the floor's largest enclosed area, 1.. = its further ones (Jungle Outpost's lower floor has two)
	float floor_z = 0;           // the floor's height (cm): its floor-break actor's (every floor has one, breakable or not), else the
	                             // walls' middle height - 300. The game itself ignores a wall's height (floors differ by FloorNo only)
	bool breakable_floor = false;
	std::vector<OPhase> phases;  // [0] = intact
};
struct Outline
{
	std::vector<OFloor> floors;  // highest first
	std::vector<std::string> notes;
	bool open() const { return floors.empty(); } // no enclosed area: a stage without walls
};

inline bool boxes_touch(const Wall &a, const Wall &b, float grow)
{
	auto axes = [](const Wall &w, float ax[2][2]) {
		const float c = std::cos(w.yaw * 3.14159265f / 180.f), s = std::sin(w.yaw * 3.14159265f / 180.f);
		ax[0][0] = c, ax[0][1] = s, ax[1][0] = -s, ax[1][1] = c;
	};
	float A[2][2], B[2][2];
	axes(a, A), axes(b, B);
	const float dx = b.x - a.x, dy = b.y - a.y;
	const float ha[2] = { a.hx + grow, a.hy + grow }, hb[2] = { b.hx + grow, b.hy + grow };
	for (int k = 0; k < 4; ++k)
	{
		const float *n = k < 2 ? A[k] : B[k - 2];
		float ra = 0, rb = 0;
		for (int i = 0; i < 2; ++i)
			ra += ha[i] * std::fabs(A[i][0] * n[0] + A[i][1] * n[1]), rb += hb[i] * std::fabs(B[i][0] * n[0] + B[i][1] * n[1]);
		if (std::fabs(dx * n[0] + dy * n[1]) > ra + rb)
			return false;
	}
	return true;
}

// the enclosed cells' connected part holding cell `seed` (or the largest part when seed < 0 / not enclosed); returns
// a cell of the part (-1 = nothing enclosed). `part` = 1 for its cells.
inline int pick_part(const Grid &enc, int seed, std::vector<uint8_t> &part)
{
	const int W = enc.w, H = enc.h;
	part.assign(enc.c.size(), 0);
	std::vector<int> label(enc.c.size(), 0), st;
	int best = -1, best_first = -1, nlab = 0;
	size_t best_n = 0;
	auto fill = [&](int start, int lab) {
		size_t n = 0;
		st.assign(1, start), label[size_t(start)] = lab;
		while (!st.empty())
		{
			const int k = st.back();
			st.pop_back(), ++n;
			const int i = k % W, j = k / W;
			const int nb[4] = { i > 0 ? k - 1 : -1, i + 1 < W ? k + 1 : -1, j > 0 ? k - W : -1, j + 1 < H ? k + W : -1 };
			for (int q : nb)
				if (q >= 0 && enc.c[size_t(q)] && !label[size_t(q)])
					label[size_t(q)] = lab, st.push_back(q);
		}
		return n;
	};
	if (seed >= 0 && size_t(seed) < enc.c.size() && enc.c[size_t(seed)])
		fill(seed, ++nlab), best = nlab, best_first = seed;
	else
		for (int k = 0; k < W * H; ++k)
			if (enc.c[size_t(k)] && !label[size_t(k)])
				if (const size_t n = fill(k, ++nlab); n > best_n)
					best_n = n, best = nlab, best_first = k;
	if (best < 0)
		return -1;
	for (size_t k = 0; k < part.size(); ++k)
		part[k] = label[k] == best;
	return best_first;
}

// one cell of every enclosed part of at least min_m2, the largest part first
inline std::vector<int> big_parts(const Grid &enc, double min_m2)
{
	const int W = enc.w, H = enc.h;
	std::vector<uint8_t> seen(enc.c.size(), 0);
	std::vector<std::pair<size_t, int>> found;
	std::vector<int> st;
	for (int k0 = 0; k0 < W * H; ++k0)
	{
		if (!enc.c[size_t(k0)] || seen[size_t(k0)])
			continue;
		size_t n = 0;
		st.assign(1, k0), seen[size_t(k0)] = 1;
		while (!st.empty())
		{
			const int k = st.back();
			st.pop_back(), ++n;
			const int i = k % W, j = k / W;
			const int nb[4] = { i > 0 ? k - 1 : -1, i + 1 < W ? k + 1 : -1, j > 0 ? k - W : -1, j + 1 < H ? k + W : -1 };
			for (int q : nb)
				if (q >= 0 && enc.c[size_t(q)] && !seen[size_t(q)])
					seen[size_t(q)] = 1, st.push_back(q);
		}
		if (double(n) * enc.cell * enc.cell / 1e4 >= min_m2)
			found.push_back({ n, k0 });
	}
	std::sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
	std::vector<int> seeds;
	for (const auto &f : found)
		seeds.push_back(f.second);
	return seeds;
}

// the outer border of a part, counter-clockwise (inside on the left), as grid corner points
inline std::vector<std::pair<int, int>> trace(const std::vector<uint8_t> &part, int W, int H)
{
	std::vector<std::pair<int, int>> pts;
	int i0 = -1, j0 = -1;
	for (int k = 0; k < W * H && i0 < 0; ++k)
		if (part[size_t(k)])
			i0 = k % W, j0 = k / W;
	if (i0 < 0)
		return pts;
	auto in = [&](int i, int j) { return i >= 0 && j >= 0 && i < W && j < H && part[size_t(j) * size_t(W) + size_t(i)]; };
	static const int dx[4] = { 1, 0, -1, 0 }, dy[4] = { 0, 1, 0, -1 };
	int vx = i0, vy = j0, d = 0;
	pts.push_back({ vx, vy });
	for (size_t guard = 0; guard < size_t(W) * size_t(H) * 4 + 16; ++guard)
	{
		vx += dx[d], vy += dy[d];
		// the cells ahead on the left / right of the heading
		bool al, ar;
		switch (d)
		{
		case 0: al = in(vx, vy), ar = in(vx, vy - 1); break;
		case 1: al = in(vx - 1, vy), ar = in(vx, vy); break;
		case 2: al = in(vx - 1, vy - 1), ar = in(vx - 1, vy); break;
		default: al = in(vx, vy - 1), ar = in(vx - 1, vy - 1); break;
		}
		const int nd = !al ? (d + 1) & 3 : ar ? (d + 3) & 3 : d;
		if (vx == i0 && vy == j0 && nd == 0)
			break;
		if (nd != d)
			pts.push_back({ vx, vy });
		d = nd;
	}
	return pts;
}

inline void simplify_part(const std::vector<std::pair<float, float>> &p, size_t a, size_t b, float eps, std::vector<uint8_t> &keep)
{
	std::vector<std::pair<size_t, size_t>> st{ { a, b } };
	while (!st.empty())
	{
		const auto [s, e] = st.back();
		st.pop_back();
		if (e <= s + 1)
			continue;
		const float ex = p[e].first - p[s].first, ey = p[e].second - p[s].second, L = std::hypot(ex, ey);
		float furthest = -1;
		size_t at = s;
		for (size_t k = s + 1; k < e; ++k)
		{
			const float qx = p[k].first - p[s].first, qy = p[k].second - p[s].second;
			const float dist = L > 1e-6f ? std::fabs(ex * qy - ey * qx) / L : std::hypot(qx, qy);
			if (dist > furthest)
				furthest = dist, at = k;
		}
		if (furthest > eps)
			keep[at] = 1, st.push_back({ s, at }), st.push_back({ at, e });
	}
}

// a floor's outline in one state (the walls `use` accepts). seed: a cell of the wanted part (-1 = the largest; out =
// the part's cell). false = nothing enclosed.
template <class Pred> bool outline_of(const std::vector<Wall> &walls, Pred &&use, const Grid &frame_grid, int &seed, OPhase &out)
{
	Grid w = frame_grid, enc;
	raster(walls, use, kGrow, w);
	enclosed(w, enc);
	std::vector<uint8_t> part;
	seed = pick_part(enc, seed, part);
	if (seed < 0)
		return false;
	out.area_m2 = double(std::count(part.begin(), part.end(), uint8_t(1))) * w.cell * w.cell / 1e4;
	const std::vector<std::pair<int, int>> raw = trace(part, w.w, w.h);
	if (raw.size() < 4)
		return false;
	std::vector<std::pair<float, float>> p;
	for (const auto &[i, j] : raw)
		p.push_back({ w.x0 + float(i) * w.cell, w.y0 + float(j) * w.cell });
	// straighten: two anchors (the first point and the one furthest from it), each half on its own
	size_t furthest = 0;
	for (size_t k = 1; k < p.size(); ++k)
		if (std::hypot(p[k].first - p[0].first, p[k].second - p[0].second) > std::hypot(p[furthest].first - p[0].first, p[furthest].second - p[0].second))
			furthest = k;
	p.push_back(p[0]);
	std::vector<uint8_t> keep(p.size(), 0);
	keep[0] = keep[furthest] = keep[p.size() - 1] = 1;
	simplify_part(p, 0, furthest, 1.5f * w.cell, keep), simplify_part(p, furthest, p.size() - 1, 1.5f * w.cell, keep);
	std::vector<std::pair<float, float>> v;
	for (size_t k = 0; k + 1 < p.size(); ++k)
		if (keep[k])
			v.push_back(p[k]);
	const size_t n = v.size();
	if (n < 3)
		return false;
	// each edge: its wall kind (the walls just outside it), then moved out by the growth
	struct Line { float px, py, dx, dy, nx, ny; int attr; };
	std::vector<Line> ln(n);
	for (size_t k = 0; k < n; ++k)
	{
		const auto &a = v[k], &b = v[(k + 1) % n];
		float dx = b.first - a.first, dy = b.second - a.second;
		const float L = std::max(std::hypot(dx, dy), 1e-6f);
		dx /= L, dy /= L;
		Line &l = ln[k];
		l.dx = dx, l.dy = dy, l.nx = dy, l.ny = -dx; // outward of a counter-clockwise outline
		std::map<int, int> votes;
		for (int s = 1; s <= 5; ++s)
		{
			const float qx = a.first + dx * L * float(s) / 6.f + l.nx * 1.5f * w.cell, qy = a.second + dy * L * float(s) / 6.f + l.ny * 1.5f * w.cell;
			int attr = -1;
			for (const Wall &wl : walls)
			{
				if (!use(wl))
					continue;
				const float c = std::cos(wl.yaw * 3.14159265f / 180.f), sn = std::sin(wl.yaw * 3.14159265f / 180.f), ux = qx - wl.x, uy = qy - wl.y;
				if (std::fabs(ux * c + uy * sn) <= wl.hx + kGrow && std::fabs(-ux * sn + uy * c) <= wl.hy + kGrow)
					attr = attr > 0 ? attr : wl.attr == 5 ? 5 : wl.brk ? 1 : wl.attr; // a breakable / balcony wall in front of a plain one counts
			}
			if (attr >= 0)
				++votes[attr];
		}
		l.attr = 0;
		int top = 0;
		for (const auto &[attr, cnt] : votes)
			if (cnt > top)
				top = cnt, l.attr = attr;
		l.px = a.first + l.nx * kGrow, l.py = a.second + l.ny * kGrow;
	}
	std::vector<std::pair<float, float>> o(n);
	for (size_t k = 0; k < n; ++k)
	{
		const Line &a = ln[(k + n - 1) % n], &b = ln[k]; // the corner between edge k-1 and edge k
		const float den = a.dx * b.dy - a.dy * b.dx;
		if (std::fabs(den) < 0.05f)
			o[k] = { v[k].first + (a.nx + b.nx) * 0.5f * kGrow, v[k].second + (a.ny + b.ny) * 0.5f * kGrow };
		else
		{
			const float t = ((b.px - a.px) * b.dy - (b.py - a.py) * b.dx) / den;
			o[k] = { a.px + a.dx * t, a.py + a.dy * t };
		}
	}
	out.e.clear();
	for (size_t k = 0; k < n; ++k)
		out.e.push_back({ o[k].first, o[k].second, o[(k + 1) % n].first, o[(k + 1) % n].second, ln[k].attr });
	return true;
}

inline Outline build_outline(const Layout &l)
{
	Outline out;
	std::vector<int> floors;
	for (const Wall &w : l.walls)
		if (std::find(floors.begin(), floors.end(), w.floor) == floors.end())
			floors.push_back(w.floor);
	for (int fl : floors)
	{
		OFloor f;
		f.floor_no = fl;
		std::vector<float> zs;
		for (const Wall &w : l.walls)
			if (w.floor == fl && std::fabs(w.x) < kReach && std::fabs(w.y) < kReach)
				zs.push_back(w.z);
		std::sort(zs.begin(), zs.end());
		f.floor_z = zs.empty() ? 0.f : zs[zs.size() / 2] - 300.f;
		bool have_z = false;
		for (const FloorBreak &b : l.breaks)
			if (b.floor == fl)
			{
				f.breakable_floor = f.breakable_floor || b.breakable;
				if (!have_z)
					f.floor_z = b.z, have_z = true;
			}
		auto all = [&](const Wall &w) { return w.floor == fl; };
		Grid g;
		if (!frame(l.walls, l.walls, all, g))
			continue;
		std::vector<int> seeds;
		{
			Grid w = g, enc;
			raster(l.walls, all, kGrow, w), enclosed(w, enc);
			seeds = big_parts(enc, 50.0);
		}
		if (seeds.empty())
			out.notes.push_back("floor " + std::to_string(fl) + ": no enclosed area");
		const OFloor proto = f;
		for (size_t ai = 0; ai < seeds.size(); ++ai)
		{
		f = proto, f.area = int(ai);
		int seed = seeds[ai];
		OPhase intact;
		intact.name = "intact";
		if (!outline_of(l.walls, all, g, seed, intact))
			continue;
		f.phases.push_back(std::move(intact));
		// the breakable walls in groups of touching boxes
		std::vector<int> idx, grp;
		for (size_t k = 0; k < l.walls.size(); ++k)
			if (l.walls[k].floor == fl && l.walls[k].brk && l.walls[k].attr != 5)
				idx.push_back(int(k)), grp.push_back(int(grp.size()));
		for (bool again = true; again;)
		{
			again = false;
			for (size_t a = 0; a < idx.size(); ++a)
				for (size_t b = a + 1; b < idx.size(); ++b)
					if (grp[a] != grp[b] && boxes_touch(l.walls[size_t(idx[a])], l.walls[size_t(idx[b])], kGrow))
					{
						const int from = std::max(grp[a], grp[b]), to = std::min(grp[a], grp[b]);
						for (int &x : grp)
							if (x == from)
								x = to;
						again = true;
					}
		}
		std::vector<int> groups = grp;
		std::sort(groups.begin(), groups.end()), groups.erase(std::unique(groups.begin(), groups.end()), groups.end());
		auto phase = [&](const std::string &name, int only) { // only = the group opened (-1 = every group)
			std::vector<uint8_t> gone(l.walls.size(), 0);
			for (size_t a = 0; a < idx.size(); ++a)
				if (only < 0 || grp[a] == only)
					gone[size_t(idx[a])] = 1;
			auto use = [&](const Wall &w) { return w.floor == fl && !gone[size_t(&w - l.walls.data())]; };
			OPhase p;
			p.name = name;
			int s = seed;
			if (outline_of(l.walls, use, g, s, p) && s == seed)
				f.phases.push_back(std::move(p));
			else
				out.notes.push_back("floor " + std::to_string(fl) + " " + name + ": the area is not enclosed once the wall is gone");
		};
		for (size_t k = 0; k < groups.size(); ++k)
			phase("open_" + std::to_string(k + 1), groups[k]);
		if (groups.size() > 1)
			phase("all_open", -1);
		// a phase that changed nothing for this area (the opened wall belongs to another one) is not a state of it
		for (size_t k = f.phases.size(); k-- > 1;)
			if (std::fabs(f.phases[k].area_m2 - f.phases[0].area_m2) < 0.05)
				f.phases.erase(f.phases.begin() + ptrdiff_t(k));
		out.floors.push_back(std::move(f));
		}
	}
	std::stable_sort(out.floors.begin(), out.floors.end(), [](const OFloor &a, const OFloor &b) { return a.floor_z > b.floor_z; });
	return out;
}

// level coordinates (cm) -> the AI's root coordinates (walls.txt: px, pz). Checked against the surveyed maps by
// tools/csf_layout/layout_test (the project log 2026-12-05): see kAxes.
// 2026-12-05, 32 surveyed floors of 21 stages: root px = -y x 10, pz = x x 10 fits every one (summed mean distance 38038
// against 313972 for the next pairing); the surveyed outlines (root pinned against a wall) lie about 19.5 cm inside the
// wall faces = kBodyInset.
struct Axes { bool swap; float sx, sz; };
constexpr Axes kAxes{ true, -10.f, 10.f };
constexpr float kBodyInset = 19.5f; // cm

// an outline moved by d cm (d > 0 = outwards, < 0 = inwards); edges that would turn around are dropped
inline std::vector<OEdge> moved(std::vector<OEdge> e, float d)
{
	for (int pass = 0; pass < 8 && e.size() >= 3; ++pass)
	{
		const size_t n = e.size();
		struct Line { float px, py, dx, dy; };
		std::vector<Line> ln(n);
		for (size_t k = 0; k < n; ++k)
		{
			float dx = e[k].bx - e[k].ax, dy = e[k].by - e[k].ay;
			const float L = std::max(std::hypot(dx, dy), 1e-6f);
			dx /= L, dy /= L;
			ln[k] = { e[k].ax + dy * d, e[k].ay - dx * d, dx, dy };
		}
		std::vector<std::pair<float, float>> o(n);
		for (size_t k = 0; k < n; ++k)
		{
			const Line &a = ln[(k + n - 1) % n], &b = ln[k];
			const float den = a.dx * b.dy - a.dy * b.dx;
			if (std::fabs(den) < 0.05f)
				o[k] = { e[k].ax + (a.dy + b.dy) * 0.5f * d, e[k].ay - (a.dx + b.dx) * 0.5f * d };
			else
			{
				const float t = ((b.px - a.px) * b.dy - (b.py - a.py) * b.dx) / den;
				o[k] = { a.px + a.dx * t, a.py + a.dy * t };
			}
		}
		std::vector<OEdge> out;
		bool dropped = false;
		for (size_t k = 0; k < n; ++k)
		{
			const auto &p = o[k], &q = o[(k + 1) % n];
			if ((q.first - p.first) * ln[k].dx + (q.second - p.second) * ln[k].dy <= 0)
				dropped = true; // turned around: too short for this move
			else
				out.push_back(e[k]);
		}
		if (!dropped)
		{
			for (size_t k = 0; k < n; ++k)
				e[k].ax = o[k].first, e[k].ay = o[k].second, e[k].bx = o[(k + 1) % n].first, e[k].by = o[(k + 1) % n].second;
			return e;
		}
		// close the gaps the dropped edges left (their neighbours meet at the dropped edge's middle), then try again
		for (size_t k = 0; k < out.size(); ++k)
		{
			OEdge &a = out[k], &b = out[(k + 1) % out.size()];
			if (a.bx != b.ax || a.by != b.ay)
			{
				const float mx = (a.bx + b.ax) * 0.5f, my = (a.by + b.ay) * 0.5f;
				a.bx = b.ax = mx, a.by = b.ay = my;
			}
		}
		e = std::move(out);
	}
	return e;
}
inline void to_root(const Axes &ax, float x, float y, float &px, float &pz)
{
	px = (ax.swap ? y : x) * ax.sx, pz = (ax.swap ? x : y) * ax.sz;
}

// an outline in walls.txt's lines (level / phase / edge) for stage id `stage`. walls.txt's floor height is the ROOT's
// height standing on the floor: the floor's height x 10 + about 700 (the surveyed maps: 613 .. 931 above the floor).
// The outline is written moved in by `inset` cm (the surveyed maps hold where the root can stand, not the wall faces).
constexpr float kRootStand = 700.f;
inline std::string to_walls_text(const Outline &o, int stage, const Axes &ax = kAxes, float inset = kBodyInset)
{
	std::string s;
	char b[160];
	if (o.open())
		return "infinite " + std::to_string(stage) + "\n";
	// a mirrored axis pair turns the outline clockwise: walk it backwards then
	const bool flip = (ax.sx * ax.sz < 0) != ax.swap;
	for (size_t fi = 0; fi < o.floors.size(); ++fi)
	{
		const OFloor &f = o.floors[fi];
		std::string lv = "floor";
		if (o.floors.size() > 1)
		{
			int no = 0; // floors count from the top; a floor's further areas get a letter
			for (size_t k = 0; k <= fi; ++k)
				no += o.floors[k].area == 0;
			lv += std::to_string(std::max(no, 1));
			if (f.area)
				lv += char('a' + std::min(f.area, 25));
		}
		snprintf(b, sizeof b, "level %d %s %.0f %d\n", stage, lv.c_str(), f.floor_z * 10.f + kRootStand, int(f.breakable_floor));
		s += b;
		for (const OPhase &ph : f.phases)
		{
			OPhase p = ph;
			p.e = moved(ph.e, -inset);
			const size_t n = p.e.size();
			if (n < 3)
				continue;
			snprintf(b, sizeof b, "phase %d %s %s %zu", stage, lv.c_str(), p.name.c_str(), n);
			s += b;
			std::vector<int> attr(n);
			for (size_t k = 0; k < n; ++k)
			{
				// forwards: point k = edge k's start. Backwards: point k = edge (n-1-k)'s end, and the edge from
				// point k to k+1 is the original edge n-1-k
				const OEdge &e = p.e[flip ? n - 1 - k : k];
				float px, pz;
				to_root(ax, flip ? e.bx : e.ax, flip ? e.by : e.ay, px, pz);
				snprintf(b, sizeof b, " %.0f %.0f", px, pz);
				s += b;
				attr[k] = e.attr;
			}
			s += "\n";
			for (size_t k = 0; k < n; ++k)
				if (attr[k])
				{
					snprintf(b, sizeof b, "edge %d %s %s %zu %s\n", stage, lv.c_str(), p.name.c_str(), k, attr[k] == 5 ? "balcony" : "breakable");
					s += b;
				}
		}
	}
	return s;
}

} // namespace stlay
