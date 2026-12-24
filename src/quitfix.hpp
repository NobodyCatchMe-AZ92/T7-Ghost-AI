// Closing the window (Alt+F4, the X, a program) on an offline result screen left the process hanging (2026-12-17; both builds).
// The game's own gap (the research notes 15.13): the main loop 0x3ECDF0 ends the scene, the fight flow [0x34D5B90] gets its abort flag
// (+0x9A) and stops waiting for the player's answer. The two offline result steps (0x3FB1E0 Ghost / Treasure Battle, 0x3FA310
// VS) then check +0x97 ("leave the fight") only, not +0x9A as the other steps do: the missing answer reads as 0 = "play
// again", without a scene. So: the moment the close is asked for, with such a result window up, +0x97 is set. Doing it later,
// in the loop's wait 0x3FC380, changed nothing. Author-tested 2026-12-17: all four result screens close.
// Dev build: if the process is still there after 4 s, the log gets the main thread's call stack, four times.
// Log prefix "quit:".
#pragma once
namespace quitfix {

constexpr uintptr_t kFlow = 0x34D5B90, kGhostResult = 0x34D6C00, kVsResult = 0x34D68E0;
std::atomic<bool> g_quitting{ false };

#ifndef T7_PUBLIC
DWORD g_main_tid = 0;
uintptr_t g_stack[48];
int walk(HANDLE th) // the thread is suspended: no heap, no log, no locks of our own in here
{
	CONTEXT c{};
	c.ContextFlags = CONTEXT_FULL;
	if (!GetThreadContext(th, &c))
		return 0;
	int n = 0;
	__try
	{
		for (; n < 48 && c.Rip; ++n)
		{
			g_stack[n] = c.Rip;
			DWORD64 image = 0, frame = 0;
			PVOID handler = nullptr;
			if (PRUNTIME_FUNCTION fe = RtlLookupFunctionEntry(c.Rip, &image, nullptr))
				RtlVirtualUnwind(UNW_FLAG_NHANDLER, image, c.Rip, fe, &c, &handler, &frame, nullptr);
			else
			{
				c.Rip = *reinterpret_cast<DWORD64 *>(c.Rsp);
				c.Rsp += 8;
			}
		}
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {}
	return n;
}
void where(uintptr_t a, char *out, size_t size)
{
	HMODULE m = nullptr;
	char path[MAX_PATH] = "?";
	if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(a), &m) && m)
		GetModuleFileNameA(m, path, sizeof path);
	const char *name = std::strrchr(path, '\\');
	if (uintptr_t(m) == t7::exe_base())
		std::snprintf(out, size, "exe+0x%llX", (unsigned long long)(a - uintptr_t(m)));
	else
		std::snprintf(out, size, "%s+0x%llX", name ? name + 1 : path, (unsigned long long)(m ? a - uintptr_t(m) : a));
}
DWORD WINAPI watch(void *)
{
	static const DWORD pause[] = { 4000, 1000, 3000, 7000 };
	for (int k = 0; k < 4; ++k)
	{
		Sleep(pause[k]);
		HANDLE th = OpenThread(THREAD_GET_CONTEXT | THREAD_SUSPEND_RESUME, FALSE, g_main_tid);
		if (!th)
			return 0;
		int n = 0;
		if (SuspendThread(th) != DWORD(-1))
		{
			n = walk(th);
			ResumeThread(th);
		}
		CloseHandle(th);
		uint64_t flow = 0, ghost = 0, vs = 0;
		uint8_t b[10]{};
		t7::rd(t7::exe_base() + kFlow, flow);
		t7::rd(t7::exe_base() + kGhostResult, ghost);
		t7::rd(t7::exe_base() + kVsResult, vs);
		for (int i = 0; flow && i < 10; ++i)
			t7::rd(uintptr_t(flow) + 0x91 + i, b[i]);
		logf("quit: still here (%d), the fight's flags +91: %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X, result windows %d %d", k + 1, b[0], b[1],
			b[2], b[3], b[4], b[5], b[6], b[7], b[8], b[9], ghost != 0, vs != 0);
		for (int i = 0; i < n; i += 6)
		{
			std::string s;
			for (int j = i; j < n && j < i + 6; ++j)
			{
				char t[120];
				where(g_stack[j], t, sizeof t);
				s += " <- ";
				s += t;
			}
			logf("quit:  %s", s.c_str());
		}
	}
	return 0;
}
#endif

void on_quit() // gbmenu.hpp scene_hook, game thread: scene 12 = leave the game was asked for
{
	if (g_quitting.exchange(true))
		return;
	uint64_t flow = 0, ghost = 0, vs = 0;
	uint8_t runs = 0;
	t7::rd(t7::exe_base() + kFlow, flow);
	t7::rd(t7::exe_base() + kGhostResult, ghost);
	t7::rd(t7::exe_base() + kVsResult, vs);
	if (flow && (ghost || vs) && t7::rd(uintptr_t(flow) + 0x91, runs) && runs)
	{
		*reinterpret_cast<volatile uint8_t *>(uintptr_t(flow) + 0x97) = 1;
		logf("quit: closed on a result screen (%s): the fight is told to leave", ghost ? "Ghost Battle" : "VS");
	}
#ifndef T7_PUBLIC
	g_main_tid = GetCurrentThreadId();
	if (HANDLE h = CreateThread(nullptr, 0, watch, nullptr, 0, nullptr))
		CloseHandle(h);
#endif
}

} // namespace quitfix
