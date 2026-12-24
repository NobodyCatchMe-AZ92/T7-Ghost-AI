// Getting along with another mod's hooks on the same game functions (v2.0, 2026-12-24; first case: T7 Plus, the research notes 21).
//
// Two mods that hook one game function normally break each other twice: the second one's "is this the code I know?"
// check sees the first one's jump, and in a chain the inner hook sees the outer mod as its caller - both T7 Plus and we
// pick call sites by return address. The rule here: the other mod goes first and stays untouched, we fit in behind it.
//  - wait_for_injected_mods(): a launcher that starts the game suspended to load its DLL (T7 Plus's does) resumes the
//    game's first thread when its mod and that mod's add-ons are in. Our game hooks wait for that, so the other mod finds
//    the game's own code and places its hooks first. A normal start waits for nothing.
//  - create() (every MH_CreateHook of this file set goes through it, see the defines at the end): when the function starts
//    with another module's jump and that jump is a MinHook one (relay "FF 25" in a 64-byte slot whose start is the
//    trampoline, ending in a jump back into the function), OUR hook is placed on that trampoline - inside the other mod's
//    hook. The other mod still gets the game's call first, with the game's return address; we get what it passes on.
//    Anything else falls back to an ordinary hook on the function (an outer chain).
//  - cmp(): the byte checks. With another mod's jump at the function start the first five bytes are taken from the exe
//    file, so the check still says whether the GAME's code is the one we know.
//  - caller() (every _ReturnAddress() goes through it): our hook's return address, unless that lies in another mod's
//    module that hooks game functions - then the nearest game frame above it on the stack (the game's call site).
//    A call that mod makes on its own (not passing one of the game's on) resolves to no call site we know, as before.
// Without another mod none of this changes anything: no foreign jump is found, no return address lies outside the exe.
#pragma once
#include <unordered_map>

namespace coex {

struct Range
{
	uintptr_t lo = 0, hi = 0;
	bool has(uintptr_t a) const { return a >= lo && a < hi; }
};

inline Range module_range(HMODULE m)
{
	if (!m)
		return {};
	const auto *b = reinterpret_cast<const uint8_t *>(m);
	const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(b);
	const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS64 *>(b + dos->e_lfanew);
	return { uintptr_t(b), uintptr_t(b) + nt->OptionalHeader.SizeOfImage };
}
inline HMODULE module_of(uintptr_t a)
{
	HMODULE m = nullptr;
	return GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		reinterpret_cast<LPCWSTR>(a), &m) ? m : nullptr;
}
inline const Range &exe()
{
	static const Range r = module_range(GetModuleHandleW(nullptr));
	return r;
}
inline const Range &self()
{
	static const Range r = module_range(module_of(uintptr_t(&module_range)));
	return r;
}
// "t7plus.dll" for an address in it ("?" outside every module); the file name only, never a path
inline std::string module_name(uintptr_t a)
{
	wchar_t p[MAX_PATH];
	const HMODULE m = module_of(a);
	if (!m || !GetModuleFileNameW(m, p, MAX_PATH))
		return "?";
	const wchar_t *n = p;
	for (const wchar_t *c = p; *c; ++c)
		if (*c == L'\\' || *c == L'/')
			n = c + 1;
	std::string s;
	for (; *n; ++n)
		s += *n < 0x80 ? char(*n) : '?';
	return s;
}

// the exe's own bytes at an RVA, read from its file (in memory another mod's jump may sit there)
inline bool disk_bytes(uintptr_t rva, uint8_t *out, size_t n)
{
	static std::mutex mx;
	static HANDLE f = INVALID_HANDLE_VALUE;
	static bool tried = false;
	std::lock_guard lk(mx);
	if (!tried)
	{
		tried = true;
		wchar_t p[MAX_PATH];
		if (GetModuleFileNameW(nullptr, p, MAX_PATH))
			f = CreateFileW(p, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	}
	if (f == INVALID_HANDLE_VALUE)
		return false;
	const auto *b = reinterpret_cast<const uint8_t *>(exe().lo);
	const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS64 *>(b + reinterpret_cast<const IMAGE_DOS_HEADER *>(b)->e_lfanew);
	const IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
	for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i)
		if (rva >= s[i].VirtualAddress && rva + n <= uintptr_t(s[i].VirtualAddress) + s[i].SizeOfRawData)
		{
			const uint64_t off = uint64_t(s[i].PointerToRawData) + (rva - s[i].VirtualAddress);
			OVERLAPPED o{};
			o.Offset = DWORD(off), o.OffsetHigh = DWORD(off >> 32);
			DWORD got = 0;
			return ReadFile(f, out, DWORD(n), &got, &o) && got == n;
		}
	return false;
}

// ---- the other mods' modules (append-only, read without a lock by caller())
inline Range g_foreign[8];
inline std::atomic<int> g_foreign_n{ 0 };
inline std::mutex g_mx;
inline std::unordered_map<void *, void *> g_inside; // game function -> the other mod's trampoline our hook sits on
inline std::atomic<int> g_inside_n{ 0 }, g_outside_n{ 0 };
inline std::string g_names;                          // "t7plus.dll" (+ ", other.dll"): for the log and F1 (guarded by g_mx)

inline bool is_foreign(uintptr_t a)
{
	const int n = g_foreign_n.load(std::memory_order_acquire);
	for (int i = 0; i < n; ++i)
		if (g_foreign[i].has(a))
			return true;
	return false;
}
inline void note_module(uintptr_t a)
{
	const Range r = module_range(module_of(a));
	std::lock_guard lk(g_mx);
	if (!r.hi || is_foreign(a) || g_foreign_n >= int(std::size(g_foreign)))
		return;
	g_foreign[g_foreign_n] = r;
	g_foreign_n.fetch_add(1, std::memory_order_release);
	g_names += (g_names.empty() ? "" : ", ") + module_name(a);
}
inline std::string names()
{
	std::lock_guard lk(g_mx);
	return g_names;
}

struct Foreign
{
	uintptr_t relay = 0, detour = 0;
	uint8_t *tramp = nullptr; // set when the jump is a MinHook one whose trampoline we can sit on
};
// Another module's hook at the start of game function f: "E9 rel32" to a relay "FF 25 00000000 <its function>" outside the
// exe. Our own hooks (the built-in Jukebox's included) are not "another module": MinHook answers those as it always did.
inline bool foreign_at(const uint8_t *f, Foreign &o)
{
	uint8_t h[5], rb[14];
	if (!exe().has(uintptr_t(f)) || !t7::safe_copy(h, uintptr_t(f), 5) || h[0] != 0xE9)
		return false;
	int32_t rel;
	std::memcpy(&rel, h + 1, 4);
	const uintptr_t r = uintptr_t(f) + 5 + rel;
	if (exe().has(r) || self().has(r) || !t7::safe_copy(rb, r, 14) || rb[0] != 0xFF || rb[1] != 0x25 || (rb[2] | rb[3] | rb[4] | rb[5]))
		return false;
	uintptr_t d;
	std::memcpy(&d, rb + 6, 8);
	if (exe().has(d) || self().has(d))
		return false;
	o.relay = r, o.detour = d, o.tramp = nullptr;
	// MinHook: the relay follows the trampoline in one 64-byte slot; the trampoline's last instruction jumps back into f
	const uintptr_t t = r & ~uintptr_t(63);
	uint8_t tb[64];
	if (r - t >= 15 && t7::safe_copy(tb, t, 64))
	{
		const uint8_t *j = tb + (r - t) - 14;
		uintptr_t back;
		std::memcpy(&back, j + 6, 8);
		if (j[0] == 0xFF && j[1] == 0x25 && !(j[2] | j[3] | j[4] | j[5]) && back >= uintptr_t(f) + 5 && back <= uintptr_t(f) + 32)
			o.tramp = reinterpret_cast<uint8_t *>(t);
	}
	return true;
}

inline MH_STATUS create(void *target, void *detour, void **orig)
{
	Foreign fo;
	if (foreign_at(static_cast<const uint8_t *>(target), fo))
	{
		note_module(fo.detour);
		const unsigned long long rva = uintptr_t(target) - exe().lo;
		const std::string who = module_name(fo.detour);
		if (fo.tramp)
		{
			const MH_STATUS st = MH_CreateHook(fo.tramp, detour, orig);
			if (st == MH_OK)
			{
				std::lock_guard lk(g_mx);
				g_inside[target] = fo.tramp;
				++g_inside_n;
				logf("coex: exe+0x%llX is hooked by %s - our hook sits inside it", rva, who.c_str());
				return st;
			}
			if (st == MH_ERROR_ALREADY_CREATED)
				return st; // one of ours is there already: the same answer as without the other mod
			logf("coex: exe+0x%llX is hooked by %s - no hook inside it (MinHook %d), chaining outside", rva, who.c_str(), int(st));
		}
		else
			logf("coex: exe+0x%llX is hooked by %s in a way we cannot sit inside - chaining outside", rva, who.c_str());
		const MH_STATUS st = MH_CreateHook(target, detour, orig);
		if (st == MH_OK)
			++g_outside_n;
		return st;
	}
	return MH_CreateHook(target, detour, orig);
}
inline MH_STATUS enable(void *target)
{
	if (target)
	{
		std::lock_guard lk(g_mx);
		if (const auto it = g_inside.find(target); it != g_inside.end())
			target = it->second;
	}
	return MH_EnableHook(target);
}

// memcmp for "is this game function the code we know?" (see the top)
inline int cmp(const void *code, const void *want, size_t n)
{
	Foreign fo;
	uint8_t buf[64];
	if (n >= 5 && n <= sizeof buf && *static_cast<const uint8_t *>(want) != 0xE9 && foreign_at(static_cast<const uint8_t *>(code), fo) &&
		t7::safe_copy(buf, uintptr_t(code), n) && disk_bytes(uintptr_t(code) - exe().lo, buf, 5))
		return std::memcmp(buf, want, n);
	return std::memcmp(code, want, n);
}

// the game's call site for a hook (see the top); ra = the hook's own _ReturnAddress()
inline void *caller(void *ra)
{
	const uintptr_t a = uintptr_t(ra);
	if (!g_foreign_n.load(std::memory_order_relaxed) || exe().has(a) || !is_foreign(a))
		return ra;
	void *fr[24];
	const USHORT n = CaptureStackBackTrace(0, USHORT(std::size(fr)), fr, nullptr);
	USHORT i = 0;
	while (i < n && fr[i] != ra)
		++i;
	for (++i; i < n; ++i)
	{
		const uintptr_t x = uintptr_t(fr[i]);
		if (exe().has(x))
			return fr[i];
		if (!is_foreign(x))
			break;
	}
	return ra;
}

// ---- a start through a launcher that loads its mod into the suspended game
inline DWORD g_attach_tid = 0;                       // the thread our DllMain ran on
inline std::atomic<int> g_injected{ -1 };            // -1 not looked yet, 0 a normal start, 1 started suspended by a launcher
inline std::atomic<int> g_waited_ms{ 0 };

// the process's first thread (the earliest created); 0 = unknown
inline DWORD first_thread()
{
	DWORD best = 0;
	ULONGLONG best_t = ~0ull;
	const HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
	if (s == INVALID_HANDLE_VALUE)
		return 0;
	THREADENTRY32 te{ sizeof te };
	for (BOOL ok = Thread32First(s, &te); ok; ok = Thread32Next(s, &te))
	{
		if (te.th32OwnerProcessID != GetCurrentProcessId())
			continue;
		const HANDLE h = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, te.th32ThreadID);
		if (!h)
			continue;
		FILETIME c, e, k, u;
		if (GetThreadTimes(h, &c, &e, &k, &u))
		{
			const ULONGLONG t = (ULONGLONG(c.dwHighDateTime) << 32) | c.dwLowDateTime;
			if (t < best_t)
				best_t = t, best = te.th32ThreadID;
		}
		CloseHandle(h);
	}
	CloseHandle(s);
	return best;
}
// how often the thread is suspended (0 = it runs); -1 = cannot tell
inline int suspend_count(HANDLE th)
{
	using Fn = LONG(NTAPI *)(HANDLE, int, void *, ULONG, ULONG *);
	static const Fn q = reinterpret_cast<Fn>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationThread"));
	ULONG c = 0;
	if (q && q(th, 35 /* ThreadSuspendCount, Windows 8.1+ */, &c, sizeof c, nullptr) >= 0)
		return int(c);
	const DWORD prev = SuspendThread(th); // older Windows: ask by a suspend / resume pair
	if (prev == DWORD(-1))
		return -1;
	ResumeThread(th);
	return int(prev);
}
// Before our first game hook, on our own threads (never under the loader lock): see the top. Safe to call more than once.
inline void wait_for_injected_mods()
{
	static std::mutex mx;
	std::lock_guard lk(mx); // the second caller waits for the first one's result
	if (g_injected.load() >= 0)
		return;
	const DWORD first = first_thread();
	if (!first || !g_attach_tid || first == g_attach_tid)
	{
		g_injected = 0;
		return;
	}
	// (our DLL loaded on another thread than the game's first one: by a launcher's loading thread while the first thread
	// is still held back - or, with nothing held back, simply loaded late by the game itself: nothing to wait for)
	const HANDLE th = OpenThread(THREAD_QUERY_INFORMATION | THREAD_SUSPEND_RESUME, FALSE, first);
	const ULONGLONG t0 = GetTickCount64();
	int c = th ? suspend_count(th) : -1;
	if (c <= 0)
	{
		if (th)
			CloseHandle(th);
		g_injected = 0;
		return;
	}
	g_injected = 1;
	while (c > 0 && GetTickCount64() - t0 < 30000)
	{
		Sleep(5);
		c = suspend_count(th);
	}
	if (th)
		CloseHandle(th);
	g_waited_ms = int(GetTickCount64() - t0);
	logf("coex: the game was started suspended by a launcher that loads its own DLL - waited %d ms for it to let the game run%s",
		g_waited_ms.load(), c > 0 ? " (gave up after 30 s, going on)" : c < 0 ? " (lost sight of the game's first thread, going on)" : "");
}

} // namespace coex

// From here on every hook this file set places, and every return address it reads, goes through the functions above.
#define MH_CreateHook coex::create
#define MH_EnableHook coex::enable
#define _ReturnAddress() coex::caller((_ReturnAddress)())
