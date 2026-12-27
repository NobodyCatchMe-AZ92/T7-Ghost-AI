// v2.0c (2026-12-27): the game's own files under TekkenGame\Content\Binary, read THROUGH THE GAME (read only).
//
// A normal install keeps every Binary file (list tables, text tables, movesets ...) inside ONE archive,
// Content\Binary\tkdata.bin; only an install unpacked by a tool (TKDataPatcher) has them as loose files. Up to v2.0c the
// mod opened the loose files itself, so on normal installs the stage table, the text tables and the movesets could not be
// read (two players' logs: "system.bin error 3"; no Custom Slots, no game names for Text add-ons, Mokujin and the skins'
// own Rage Arts without their files). We never open or decode the archive ourselves: the game's binary file manager
// does it, as for its own reads (the research notes (docs/research) section 1 + 9.8).
//
// The manager [exe+0x34CDFA0] (made at boot, 0x2AB8D0): 0x2AC4B0(mgr, "Binary/...") makes a request of 0x60 bytes -
// +0x00 CRITICAL_SECTION, +0x28 the path (std::string), +0x48 data, +0x50 size, +0x58 state (0 waiting, 1 failed,
// 2 read), +0x5C "done with it" - and queues it for the manager's worker thread, which reads the archive's entry
// (0x2AD2E0 find, 0x2ADA00 read) or else the loose file. The manager's task (0x2AC600, game thread, every frame) starts
// the worker and frees every request marked done (data, path, lock, request). So:
//   - a request only progresses while the game thread runs its frames: NEVER wait for one on the game thread (or inside
//     the game's render work) - `fetch` (waits) is for our own threads only; the game thread uses `status` / `take` and
//     looks again next frame;
//   - we copy the data out and mark the request done; the game frees it.
//   - the game runs that task only while it loads (boot, loading screens): in menus a request waits forever (first test
//     2026-12-27: two read at boot, then txt_day1.bin waited 90 s; the finished thread and the released requests stayed).
//     So while requests of ours are open (and 2 s after one is handed back) tick() runs the manager's task function
//     itself, from the game thread's frame (gbmenu.hpp native_tick) - the call the game's task makes; it takes the
//     manager's lock, so it never overlaps the game's own run. Second test 2026-12-27: that frame tick does not come in
//     every phase either (the boot's title screen, a window without focus: 6 tables read, then txt_update_006 waited) - so
//     a thread of ours that waits (fetch) runs the task itself while no frame tick came for 100 ms. The task function
//     works under the manager's lock from start to end (0x2AC600 .. 0x2AC7F5) and starts its worker through the engine's
//     thread functions, so any thread may run it.
#pragma once

namespace gfile {

constexpr uintptr_t kMgr = 0x34CDFA0, kRequest = 0x2AC4B0, kTask = 0x2AC600;
enum State { kNone, kLoading, kReady, kFailed };

struct Entry
{
	int state = kNone;
	uintptr_t req = 0;
	std::vector<uint8_t> data;
	ULONGLONG t0 = 0;
	bool quiet = false; // a file that may not exist: no log line when it is not there
};
std::mutex g_mx;
std::map<std::string, Entry> g_files; // "Binary/..." -> its read (guarded by g_mx)
std::atomic<int> g_reads{ 0 }, g_fails{ 0 };
std::atomic<int> g_open{ 0 };            // requests of ours the game has not finished (g_mx)
std::atomic<ULONGLONG> g_tick_until{ 0 }; // tick() runs the manager's task until then (a request handed back: the game frees it)
std::atomic<ULONGLONG> g_last_frame{ 0 }; // the last tick() from the game thread's frame
void task_guarded(uintptr_t m);           // below

uintptr_t mgr()
{
	uintptr_t m = 0;
	return t7::rd(t7::exe_base() + kMgr, m) ? m : 0;
}

// no C++ objects in here (SEH)
uintptr_t request_guarded(uintptr_t m, const char *rel)
{
	__try
	{
		return reinterpret_cast<uintptr_t(__fastcall *)(uintptr_t, const char *)>(t7::exe_base() + kRequest)(m, rel);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return 0;
	}
}
// the request's state, data and size, under its own lock
int collect_guarded(uintptr_t r, uint8_t **data, uint64_t *size)
{
	__try
	{
		CRITICAL_SECTION *cs = reinterpret_cast<CRITICAL_SECTION *>(r);
		EnterCriticalSection(cs);
		const int st = *reinterpret_cast<volatile int *>(r + 0x58);
		*data = *reinterpret_cast<uint8_t **>(r + 0x48), *size = *reinterpret_cast<uint64_t *>(r + 0x50);
		LeaveCriticalSection(cs);
		return st;
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return -1;
	}
}
bool copy_guarded(uint8_t *dst, const uint8_t *src, size_t n)
{
	__try
	{
		memcpy(dst, src, n);
		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return false;
	}
}
void release_guarded(uintptr_t r)
{
	__try
	{
		CRITICAL_SECTION *cs = reinterpret_cast<CRITICAL_SECTION *>(r);
		EnterCriticalSection(cs);
		*reinterpret_cast<volatile uint8_t *>(r + 0x5C) = 1;
		LeaveCriticalSection(cs);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
	}
}

// g_mx held: start the read, or look whether it finished
void advance(const std::string &rel, Entry &e)
{
	if (e.state == kNone)
	{
		const uintptr_t m = mgr();
		if (!m)
			return; // the game has not made its file manager yet (boot)
		e.req = request_guarded(m, rel.c_str());
		e.state = e.req ? kLoading : kFailed;
		g_open += e.req ? 1 : 0;
		e.t0 = GetTickCount64();
		if (!e.req)
			++g_fails, logf("gfile: %s - the game's file manager did not take the request", rel.c_str());
		return;
	}
	if (e.state != kLoading)
		return;
	uint8_t *p = nullptr;
	uint64_t n = 0;
	const int st = collect_guarded(e.req, &p, &n);
	if (st == 0)
		return;
	bool ok = st == 2 && p && n && n < (1ull << 31);
	if (ok)
	{
		e.data.resize(size_t(n));
		ok = copy_guarded(e.data.data(), p, size_t(n));
	}
	if (st == 1 || st == 2)
		release_guarded(e.req); // the game frees it with the manager's next task run
	e.req = 0;
	--g_open;
	g_tick_until = GetTickCount64() + 2000;
	e.state = ok ? kReady : kFailed;
	if (ok)
	{
		if (g_reads++ == 0)
			logf("gfile: game files read through the game's own file manager (first: %s, %zu bytes, %llu ms)", rel.c_str(), e.data.size(),
				GetTickCount64() - e.t0);
	}
	else if (++g_fails, e.data.clear(), !e.quiet)
		logf("gfile: %s could not be read by the game's file manager (state %d)", rel.c_str(), st);
}

// any thread, never waits: kNone (the game is not ready yet), kLoading, kReady or kFailed; starts the read on first use
int status(const std::string &rel, bool quiet = false)
{
	std::lock_guard lk(g_mx);
	Entry &e = g_files[rel];
	e.quiet = e.quiet || quiet;
	advance(rel, e);
	return e.state;
}
// any thread, never waits: the file's bytes MOVED into `out` once read (the entry is forgotten: the next call reads again)
bool take(const std::string &rel, std::vector<uint8_t> &out)
{
	std::lock_guard lk(g_mx);
	Entry &e = g_files[rel];
	advance(rel, e);
	if (e.state != kReady)
		return false;
	out = std::move(e.data);
	g_files.erase(rel);
	return true;
}
// a failed read may be tried again (the next status / take starts over)
void forget(const std::string &rel)
{
	std::lock_guard lk(g_mx);
	auto it = g_files.find(rel);
	if (it != g_files.end() && it->second.state != kLoading)
		g_files.erase(it);
}

// OUR OWN THREADS ONLY (scans): waits for the game's file manager (boot) and the read. At boot a read may fail while the
// game is still opening its archive - tried again a few times then.
bool fetch(const std::string &rel, std::vector<uint8_t> &out, DWORD wait_ms = 90000, bool quiet = false)
{
	const ULONGLONG t0 = GetTickCount64();
	int tries = 0;
	for (;;)
	{
		const int st = status(rel, quiet);
		if (st == kReady)
		{
			const bool ok = take(rel, out);
			if (GetTickCount64() - g_last_frame.load() > 100)
				if (const uintptr_t m = mgr())
					task_guarded(m); // the request just handed back is freed
			return ok;
		}
		const ULONGLONG gone = GetTickCount64() - t0;
		if (st == kFailed)
		{
			// tried again only while no read has worked yet (the archive may still be opening); after that a failure is real
			// (e.g. a txt_update_NNN.bin the game does not have)
			if (g_reads.load() || ++tries >= 4 || gone > wait_ms)
				return false;
			Sleep(2000);
			forget(rel);
			continue;
		}
		if (gone > wait_ms)
			return logf("gfile: %s - no answer from the game's file manager after %lu s", rel.c_str(), wait_ms / 1000), false;
		if (st == kLoading && GetTickCount64() - g_last_frame.load() > 100)
			if (const uintptr_t m = mgr())
				task_guarded(m); // no frame tick now: this thread runs the manager's task (see the top)
		Sleep(st == kNone ? 250 : 5);
	}
}

void task_guarded(uintptr_t m)
{
	__try
	{
		reinterpret_cast<void(__fastcall *)(uintptr_t)>(t7::exe_base() + kTask)(m);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
	}
}
// game thread, once a frame (gbmenu.hpp native_tick): the manager's task while requests of ours are open, then their
// results collected (never waits for our lock)
void tick()
{
	g_last_frame = GetTickCount64();
	if (!g_open.load() && GetTickCount64() > g_tick_until.load())
		return;
	const uintptr_t m = mgr();
	if (!m)
		return;
	task_guarded(m);
	std::unique_lock lk(g_mx, std::try_to_lock);
	if (lk.owns_lock())
		for (auto &[rel, e] : g_files)
			if (e.state == kLoading)
				advance(rel, e);
}

} // namespace gfile
