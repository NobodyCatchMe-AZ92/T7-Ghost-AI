// v2.0 W6 Build 1 (2026-12-06): our reading of a TKMovesets2 .tkmvst file (TKM2 header, LZ4 block, 8 blocks, every table
// relocated), shared by the dev probe (chars_probe.hpp, P2) and the secret boss fight (secret_boss.hpp, either side) -
// moved here from chars_probe.hpp (W0 S5). Offline fights only. No TKMovesets2 code is copied (GPL-3): the layout facts
// (struct sizes, field offsets) are re-implemented.
//  parse(): read + unpack + relocate into memory of our own (never freed: a fighter may still be playing from it)
//  attach(): a fighter plays it - "is character X" requirements fixed for that fighter's character, the MOTAs the file
//            lacks taken from the fighter's own moveset, its five moveset pointers + static camera MOTAs set, idle forced.
//            The game gives the fighter its own moveset back at the next match; attach() again uses the same copy.
#pragma once

namespace tkm {

// table entries of MovesetInfo +0x150 (offset, count) and their element sizes
enum { kReact, kReq, kHit, kProj, kPush, kPushX, kCancel, kGroup, kCancelX, kExtra, kBegin, kEnd, kMove, kVoice, kInSeq, kInput,
	kParry, kCamData, kThrowCam, kTables };
constexpr size_t kSize[kTables] = { 0x70, 8, 24, 0xA8, 16, 2, 40, 40, 4, 12, 16, 16, 0xB0, 4, 16, 8, 4, 12, 16 };
constexpr uint64_t kMissing = ~0ull;
constexpr uint32_t kCondCharId = 217;

size_t lz4_block(const uint8_t *s, size_t n, uint8_t *d, size_t cap)
{
	size_t i = 0, o = 0;
	while (i < n)
	{
		const uint8_t tok = s[i++];
		size_t lit = tok >> 4;
		if (lit == 15)
			for (uint8_t x = 255; x == 255 && i < n;)
				lit += (x = s[i++]);
		if (i + lit > n || o + lit > cap)
			return 0;
		memcpy(d + o, s + i, lit), i += lit, o += lit;
		if (i >= n)
			break;
		if (i + 2 > n)
			return 0;
		const size_t off = s[i] | (s[i + 1] << 8);
		i += 2;
		size_t ml = tok & 15;
		if (ml == 15)
			for (uint8_t x = 255; x == 255 && i < n;)
				ml += (x = s[i++]);
		ml += 4;
		if (!off || off > o || o + ml > cap)
			return 0;
		for (size_t k = 0; k < ml; ++k, ++o)
			d[o] = d[o - off];
	}
	return o;
}

struct Set
{
	uint8_t *m = nullptr;
	size_t size = 0;
	uint64_t G = 0, at[kTables] = {}, cnt[kTables] = {};
	uint64_t mota_at = 0;     // MovesetInfo's MOTA list (13 pointers)
	uint64_t mota[13] = {};   // absolute address of the file's own MOTA, 0 = the fighter's own is used
	uint64_t aliases[56] = {}; // the file's original aliases (u16 each), put back at every attach
	uint32_t char_id = 0;
	std::vector<std::pair<uint32_t *, bool>> char_reqs; // "is character X" requirements: (entry, X was the file's own)
	int reqs_for = -1; // the character number they are pointed at now
};

// condition 217 "is character X" compares the fighter's +0xD8 (requirement helper 0x6F46A0, callers 0x6F6757 / 0x6F676E): the file's own
// ones are pointed at the number the fighter carries while it plays the set, every other one at a number nobody has
void point_reqs(Set &s, int ch)
{
	for (auto &[r, own] : s.char_reqs)
		r[1] = own ? uint32_t(ch) : uint32_t(ch + 10);
	s.reqs_for = ch;
}

bool parse(const std::wstring &path, Set &s, const char *tag)
{
	FILE *f = _wfopen(path.c_str(), L"rb");
	if (!f)
		return logf("%s: cannot open the moveset file", tag), false;
	std::vector<uint8_t> file;
	fseek(f, 0, SEEK_END), file.resize(size_t(ftell(f))), fseek(f, 0, SEEK_SET);
	const bool read_ok = fread(file.data(), 1, file.size(), f) == file.size();
	fclose(f);
	if (!read_ok || file.size() < 256 || memcmp(file.data(), "TKM2", 4) != 0)
		return logf("%s: not a moveset file", tag), false;
	auto u16 = [&](size_t o) { uint16_t v; memcpy(&v, file.data() + o, 2); return v; };
	auto u32 = [&](size_t o) { uint32_t v; memcpy(&v, file.data() + o, 4); return v; };
	auto u64 = [&](size_t o) { uint64_t v; memcpy(&v, file.data() + o, 8); return v; };
	const uint16_t game = u16(64);
	const uint32_t blist = u32(72), bcount = u32(76), dstart = u32(80);
	const uint64_t dsize = u64(88);
	const uint8_t comp = file[96];
	s.char_id = u32(128);
	if (game != 0 || bcount != 8 || blist + 64 > file.size() || dstart >= file.size() || (comp != 0 && comp != 1))
		return logf("%s: unsupported moveset file (game %u, blocks %u, compression %u)", tag, game, bcount, comp), false;
	uint64_t blk[8];
	memcpy(blk, file.data() + blist, sizeof blk);
	const size_t size = comp ? size_t(dsize) : file.size() - dstart;
	uint8_t *m = static_cast<uint8_t *>(VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
	if (!m)
		return logf("%s: out of memory (%zu)", tag, size), false;
	if (comp)
	{
		if (lz4_block(file.data() + dstart, file.size() - dstart, m, size) != size)
			return VirtualFree(m, 0, MEM_RELEASE), logf("%s: moveset data broken", tag), false;
	}
	else
		memcpy(m, file.data() + dstart, size);
	for (int i = 0; i < 8; ++i)
		if (blk[i] > size)
			return VirtualFree(m, 0, MEM_RELEASE), logf("%s: block %d outside the data", tag, i), false;
	const uint64_t G = uint64_t(m), mv = G + blk[4];
	auto q = [&](uint64_t a) -> uint64_t & { return *reinterpret_cast<uint64_t *>(a); };
	// MovesetInfo: 4 string pointers (offsets from the data start), aliases: current = original
	for (int i = 0; i < 4; ++i)
		q(G + 8 + 8 * i) += G;
	memcpy(m + 0x98, m + 0x28, 56 * 2);
	for (int i = 0; i < 56; ++i)
		s.aliases[i] = reinterpret_cast<uint16_t *>(m + 0x28)[i];
	// the 19 tables: offsets from the moveset block -> addresses; keep the counts for the index fixes
	for (int k = 0; k < kTables; ++k)
	{
		uint64_t &off = q(G + 0x150 + 16 * k);
		s.cnt[k] = q(G + 0x158 + 16 * k);
		if (blk[4] + off + s.cnt[k] * kSize[k] > blk[5])
			return VirtualFree(m, 0, MEM_RELEASE), logf("%s: table %d outside the moveset block", tag, k), false;
		s.at[k] = (off += mv);
	}
	const uint64_t *at = s.at, *cnt = s.cnt;
	auto idx = [&](uint64_t field_addr, int table) {
		uint64_t &v = q(field_addr);
		v = v == kMissing ? 0 : at[table] + v * kSize[table];
	};
	for (uint64_t i = 0; i < cnt[kMove]; ++i)
	{
		const uint64_t e = at[kMove] + i * kSize[kMove];
		q(e + 0x00) += G + blk[3], q(e + 0x08) += G + blk[3], q(e + 0x10) += G + blk[5];
		for (uint64_t o : { 0x20, 0x28, 0x38, 0x48 })
			idx(e + o, kCancel);
		idx(e + 0x60, kHit), idx(e + 0x78, kVoice), idx(e + 0x80, kExtra), idx(e + 0x88, kBegin), idx(e + 0x90, kEnd);
	}
	for (uint64_t i = 0; i < cnt[kProj]; ++i)
		idx(at[kProj] + i * kSize[kProj] + 0x60, kHit), idx(at[kProj] + i * kSize[kProj] + 0x68, kCancel);
	for (int t : { kCancel, kGroup })
		for (uint64_t i = 0; i < cnt[t]; ++i)
			idx(at[t] + i * kSize[t] + 8, kReq), idx(at[t] + i * kSize[t] + 0x10, kCancelX);
	for (uint64_t i = 0; i < cnt[kReact]; ++i)
		for (int p = 0; p < 7; ++p)
			idx(at[kReact] + i * kSize[kReact] + 8 * p, kPush);
	for (uint64_t i = 0; i < cnt[kInSeq]; ++i)
		idx(at[kInSeq] + i * kSize[kInSeq] + 8, kInput);
	for (uint64_t i = 0; i < cnt[kThrowCam]; ++i)
		idx(at[kThrowCam] + i * kSize[kThrowCam] + 8, kCamData);
	for (uint64_t i = 0; i < cnt[kHit]; ++i)
		idx(at[kHit] + i * kSize[kHit], kReq), idx(at[kHit] + i * kSize[kHit] + 0x10, kReact);
	for (uint64_t i = 0; i < cnt[kPush]; ++i)
		idx(at[kPush] + i * kSize[kPush] + 8, kPushX);
	for (int t : { kBegin, kEnd })
		for (uint64_t i = 0; i < cnt[t]; ++i)
			idx(at[t] + i * kSize[t], kReq);
	s.char_reqs.clear();
	for (uint64_t i = 0; i < cnt[kReq]; ++i)
	{
		uint32_t *r = reinterpret_cast<uint32_t *>(at[kReq] + i * 8);
		if (r[0] == kCondCharId)
			s.char_reqs.push_back({ r, r[1] == s.char_id });
	}
	for (int i = 0; i < 13; ++i)
	{
		uint64_t &mo = q(G + blk[2] + 8 * i);
		if (mo != kMissing && blk[6] + mo + 4 <= size && memcmp(m + blk[6] + mo, "MOTA", 4) == 0)
			mo += G + blk[6], s.mota[i] = mo;
		else
			mo = 0, s.mota[i] = 0;
	}
	reinterpret_cast<uint8_t *>(G)[2] = 1; // isInitialized
	s.m = m, s.size = size, s.G = G;
	s.mota_at = G + blk[2]; // attach fills the gaps from the fighter's own
	logf("%s: moveset file read (%zu bytes, %llu moves, %llu cancels, %llu requirements, %llu hit conditions)", tag, size, cnt[kMove], cnt[kCancel],
		cnt[kReq], cnt[kHit]);
	return true;
}

// the fighter p plays the set from now (its idle next). as_char: the +0xD8 the fighter will carry while it plays the set (-1 = what it holds now;
// Mokujin 2026-12-22: his copy writes the copied character's number there - pointing at the old one broke every "am I X" move, Dragunov's intro hung)
bool attach(Set &s, uintptr_t p, const char *tag, int as_char = -1)
{
	uint64_t cur = 0;
	int ch = -1;
	if (!s.G || !t7::rd(p + 0x1520, cur) || !cur || !t7::rd(p + 0xD8, ch))
		return logf("%s: the fighter has no moveset", tag), false;
	if (as_char >= 0)
		ch = as_char;
	point_reqs(s, ch);
	memcpy(s.m + 0x98, s.m + 0x28, 56 * 2); // the aliases as the file has them
	uint64_t *list = reinterpret_cast<uint64_t *>(s.mota_at);
	int own = 0;
	for (int i = 0; i < 13; ++i)
		if (s.mota[i])
			list[i] = s.mota[i], ++own;
		else if (cur != s.G && !t7::rd(cur + 0x280 + 8 * i, list[i]))
			list[i] = 0;
	const uint16_t idle = *reinterpret_cast<uint16_t *>(s.G + 0x98 + 2);
	if (idle >= s.cnt[kMove])
		return logf("%s: idle move %u outside %llu moves - not applied", tag, idle, s.cnt[kMove]), false;
	for (int i = 0; i < 5; ++i)
		*reinterpret_cast<volatile uint64_t *>(p + 0x1520 + 8 * i) = s.G;
	*reinterpret_cast<volatile uint64_t *>(p + 0x14A0) = list[8];
	*reinterpret_cast<volatile uint64_t *>(p + 0x14A8) = list[9];
	*reinterpret_cast<volatile int *>(p + 0x1D4) = 99999;
	*reinterpret_cast<volatile uint64_t *>(p + 0xDA0) = s.at[kMove] + idle * kSize[kMove];
	*reinterpret_cast<volatile uint64_t *>(p + 0x350) = idle;
	logf("%s: the moveset is on the fighter (char %d, %zu char-id fixes, %d own MOTAs, its moveset was %p); idle move %u", tag, ch,
		s.char_reqs.size(), own, reinterpret_cast<void *>(cur), idle);
	return true;
}

} // namespace tkm
