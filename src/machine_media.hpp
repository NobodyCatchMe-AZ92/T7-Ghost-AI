// v2.0 (2026-12-23, author: keep the machine a surprise "even if they look into the files"): the machine's pictures and
// sounds (machinea-e.png, machinethunder.wav, revenge.wav, special.mp3 + "special.mp3 loops.txt") live in one file of
// the mod's own, t7ghost\machine\machine_media.pak (built by tools/machine_media.py from assets/machine_media/), read
// into memory here. Not an Unreal pak: the game never opens it (the mod mounts only paks it names). Its names and bytes
// are scrambled, so no viewer or pak tool opens it - this keeps the files from being browsed, it is no protection
// against someone taking the DLL apart. A loose file machine\<name> wins over the pack (a replacement, dev work).
// Format: "T7MM", u32 version (1), u32 count, u32 index size, then the index (count x: u16 name length, the name in
// UTF-8 lower case, u64 offset, u64 size), then the data. Everything after the 16-byte header is XORed with the key
// stream below by file position (any part reads on its own).
#pragma once

#include <wincodec.h>

namespace mmedia {

constexpr uint64_t kKey = 0x5D3A91C7E2B8460Full;
inline uint64_t mix(uint64_t x)
{
	x += 0x9E3779B97F4A7C15ull;
	x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
	x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
	return x ^ (x >> 31);
}
inline void unscramble(uint8_t *p, size_t n, uint64_t pos)
{
	for (size_t i = 0; i < n;)
	{
		const uint64_t k = mix(kKey ^ (pos >> 3));
		do
			p[i++] ^= uint8_t(k >> ((pos & 7) * 8)), ++pos;
		while (i < n && (pos & 7));
	}
}

struct Entry { uint64_t off = 0, size = 0; };
std::mutex g_mx;
bool g_loaded = false;
std::map<std::wstring, Entry> g_index; // lower-case name -> place
std::set<std::wstring> g_logged;

std::wstring lower(std::wstring s)
{
	for (auto &c : s)
		c = wchar_t(towlower(c));
	return s;
}
std::wstring pack_path() { return g_dir + L"machine\\machine_media.pak"; }

void load_index_locked()
{
	if (g_loaded)
		return;
	g_loaded = true;
	FILE *f = _wfopen(pack_path().c_str(), L"rb");
	if (!f)
		return logf("machine media: no machine_media.pak - loose files only");
	_fseeki64(f, 0, SEEK_END);
	const uint64_t total = uint64_t(_ftelli64(f));
	_fseeki64(f, 0, SEEK_SET);
	uint8_t h[16] = {};
	uint32_t ver = 0, count = 0, isize = 0;
	bool ok = fread(h, 1, 16, f) == 16 && std::memcmp(h, "T7MM", 4) == 0;
	if (ok)
		std::memcpy(&ver, h + 4, 4), std::memcpy(&count, h + 8, 4), std::memcpy(&isize, h + 12, 4);
	ok = ok && ver == 1 && count <= 4096 && isize <= (1u << 20) && 16ull + isize <= total;
	std::vector<uint8_t> ix(ok ? isize : 0);
	ok = ok && (ix.empty() || fread(ix.data(), 1, ix.size(), f) == ix.size());
	fclose(f);
	if (ok)
	{
		unscramble(ix.data(), ix.size(), 16);
		size_t p = 0;
		for (uint32_t i = 0; ok && i < count; ++i)
		{
			uint16_t nl = 0;
			Entry e;
			ok = p + 2 <= ix.size() && (std::memcpy(&nl, &ix[p], 2), p + 2 + nl + 16 <= ix.size());
			if (!ok)
				break;
			const std::string n(reinterpret_cast<const char *>(&ix[p + 2]), nl);
			std::memcpy(&e.off, &ix[p + 2 + nl], 8), std::memcpy(&e.size, &ix[p + 10 + nl], 8);
			p += 2 + nl + 16;
			ok = e.off >= 16ull + isize && e.size <= total && e.off <= total - e.size;
			const int wl = MultiByteToWideChar(CP_UTF8, 0, n.data(), int(n.size()), nullptr, 0);
			std::wstring w(size_t(wl > 0 ? wl : 0), L'\0');
			if (wl > 0)
				MultiByteToWideChar(CP_UTF8, 0, n.data(), int(n.size()), w.data(), wl);
			if (ok && !w.empty())
				g_index[lower(w)] = e;
		}
	}
	if (!ok)
		g_index.clear();
	logf("machine media: machine_media.pak %s (%zu files)", ok ? "read" : "DAMAGED - loose files only", g_index.size());
}

bool read_loose(const std::wstring &name, std::vector<uint8_t> &out)
{
	FILE *f = _wfopen((g_dir + L"machine\\" + name).c_str(), L"rb");
	if (!f)
		return false;
	_fseeki64(f, 0, SEEK_END);
	const int64_t n = _ftelli64(f);
	_fseeki64(f, 0, SEEK_SET);
	bool ok = n > 0 && n <= (int64_t(64) << 20);
	if (ok)
		out.resize(size_t(n)), ok = fread(out.data(), 1, out.size(), f) == out.size();
	fclose(f);
	return ok;
}
bool loose_exists(const std::wstring &name) { return GetFileAttributesW((g_dir + L"machine\\" + name).c_str()) != INVALID_FILE_ATTRIBUTES; }

bool read_packed_locked(const std::wstring &name, std::vector<uint8_t> &out)
{
	load_index_locked();
	const auto it = g_index.find(lower(name));
	if (it == g_index.end() || it->second.size > (uint64_t(64) << 20))
		return false;
	FILE *f = _wfopen(pack_path().c_str(), L"rb");
	if (!f)
		return false;
	out.resize(size_t(it->second.size));
	const bool ok = _fseeki64(f, int64_t(it->second.off), SEEK_SET) == 0 && fread(out.data(), 1, out.size(), f) == out.size();
	fclose(f);
	if (ok)
		unscramble(out.data(), out.size(), it->second.off);
	return ok;
}

// a file of the machine's, by its name in t7ghost\machine\ (a loose file first, then the pack)
bool read(const std::wstring &name, std::vector<uint8_t> &out)
{
	std::lock_guard lk(g_mx);
	const bool loose = read_loose(name, out);
	const bool ok = loose || read_packed_locked(name, out);
	if (ok && g_logged.insert(lower(name)).second)
		logf("machine media: %ls from %s (%zu bytes)", name.c_str(), loose ? "the loose file" : "the pack", out.size());
	return ok;
}
bool exists(const std::wstring &name)
{
	std::lock_guard lk(g_mx);
	if (loose_exists(name))
		return true;
	load_index_locked();
	return g_index.count(lower(name)) != 0;
}

// the built-in Jukebox asks for the fight song (and its "loops.txt") by path before it opens the file: answered from
// the pack when there is no loose file (the player then reads it itself)
bool jukebox_read(const wchar_t *path, std::vector<uint8_t> &out)
{
	const std::wstring dir = lower(g_dir + L"machine\\"), p = lower(path ? path : L"");
	if (p.size() <= dir.size() || p.compare(0, dir.size(), dir) != 0 || p.find(L'\\', dir.size()) != std::wstring::npos)
		return false;
	const std::wstring name = p.substr(dir.size());
	std::lock_guard lk(g_mx);
	if (loose_exists(name) || !read_packed_locked(name, out))
		return false;
	if (g_logged.insert(name).second)
		logf("machine media: %ls from the pack (%zu bytes, for the Jukebox)", name.c_str(), out.size());
	return true;
}

// a WIC decoder over bytes in memory (they must outlive the decoder's use)
HRESULT wic_decoder(IWICImagingFactory *f, const std::vector<uint8_t> &b, IWICBitmapDecoder **dec)
{
	IWICStream *s = nullptr;
	HRESULT hr = b.empty() ? E_INVALIDARG : f->CreateStream(&s);
	if (SUCCEEDED(hr))
		hr = s->InitializeFromMemory(const_cast<BYTE *>(b.data()), DWORD(b.size()));
	if (SUCCEEDED(hr))
		hr = f->CreateDecoderFromStream(s, nullptr, WICDecodeMetadataCacheOnLoad, dec);
	if (s)
		s->Release();
	return hr;
}

} // namespace mmedia
