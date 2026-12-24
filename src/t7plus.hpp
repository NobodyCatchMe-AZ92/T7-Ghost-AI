// T7 Plus side by side (v2.0, 2026-12-24; research = the research notes (docs/research) section 21, T7 Plus "Core" v2.14.3). Everything here
// comes from reading T7 Plus's files: the author asked that its launcher is never started on the dev machine, so none of it
// ran against the real mod (tools/t7plus_compat/standin = a stand-in that behaves like it at the points below).
// The shared game functions are coexist.hpp's business; this file holds what is about T7 Plus itself:
//  1. Its "Clean Main Menu" (on by default) removes the main menu's Offline entry - the home of our modes. T7 Plus reads the
//     switch once, with GetPrivateProfileStringW("BootAndMenu", "CleanMainMenu", <its folder>\t7plus.ini), right after it is
//     loaded; our DLL is loaded before it (a static import of the exe). That one read is answered "0" in memory (author's
//     choice 2026-12-24: its settings file is never touched). F1 > Debug Settings > "Full main menu with T7 Plus"
//     ([t7plus] full_main_menu, default on): off = the read passes through and T7 Plus's own setting counts.
//  2. Its "Rematch - Random Stage" button in the offline VS result window is hidden in our VS modes (VS Ghost Opponent, Ghost
//     VS Ghost, VS Team Battle; author's answer 3). T7 Plus adds it when the game's last "set button text" call of that
//     window (exe+0x5289E0, return address 0x5289E5) passes its hook, and renumbers the chosen row for the call returning
//     to 0x528A00. Both calls go through a small stub: in our modes the game function is called from our code (another
//     return address: T7 Plus does nothing), otherwise the stub jumps on with the game's return address untouched.
//  3. Practice: T7 Plus takes the dummy over while it records, plays back or punishes - the dummy's fighter +0x1570 is 0
//     for that time and 1 ("the CPU's again") after. The Ghost drives the dummy only while it is 1 (main.cpp ai_side). Its
//     savestate load is the game's own snapshot load: the frame counter goes back - the Ghost's short-term memory and
//     its wall memory start fresh then (decode_hook).
// Left alone on purpose: T7 Plus's Fast Boot answers the game's unlock-window check "nothing to show" for the whole
// session, so our money-bag / chest notices do not appear with it (the rewards are still given) - for its author.
#pragma once

namespace t7p {

// ---- 1. the Clean Main Menu switch
inline std::atomic<bool> g_full_menu{ true };  // [t7plus] full_main_menu (F1; read when T7 Plus asks, applies from the next start)
inline std::atomic<int> g_menu_answer{ -1 };   // -1 T7 Plus has not asked; 0 it asked, its own setting counts; 1 answered "off"
using ProfileFn = DWORD(WINAPI *)(LPCWSTR, LPCWSTR, LPCWSTR, LPWSTR, DWORD, LPCWSTR);
inline ProfileFn g_profile_orig = nullptr;

inline bool is_t7plus_ini(const wchar_t *file)
{
	static const wchar_t name[] = L"t7plus.ini";
	const size_t n = wcslen(file), k = std::size(name) - 1;
	return n >= k && !_wcsicmp(file + n - k, name) && (n == k || file[n - k - 1] == L'\\' || file[n - k - 1] == L'/');
}
inline DWORD WINAPI profile_hook(LPCWSTR app, LPCWSTR key, LPCWSTR def, LPWSTR out, DWORD n, LPCWSTR file)
{
	if (app && key && file && out && n >= 2 && !_wcsicmp(key, L"CleanMainMenu") && !_wcsicmp(app, L"BootAndMenu") && is_t7plus_ini(file))
	{
		wchar_t v[8] = L"";
		g_profile_orig(L"t7plus", L"full_main_menu", L"1", v, 8, (g_dir + L"t7ghost.ini").c_str());
		const bool on = v[0] != L'0';
		g_full_menu = on;
		g_menu_answer = on ? 1 : 0;
		logf("t7p: T7 Plus asks for its Clean Main Menu setting - %s", on ? "answered \"off\" (the Offline menu stays; its file is not changed)"
			: "left to its own file (F1 > Debug Settings > Full main menu with T7 Plus is off)");
		if (on)
		{
			out[0] = L'0', out[1] = 0;
			return 1;
		}
	}
	return g_profile_orig(app, key, def, out, n, file);
}
// DllMain, before anything else can load: T7 Plus reads its settings as soon as its launcher has loaded it
inline void install_early()
{
	g_full_menu = GetPrivateProfileIntW(L"t7plus", L"full_main_menu", 1, (g_dir + L"t7ghost.ini").c_str()) != 0;
	const MH_STATUS init = MH_Initialize();
	LPVOID target = nullptr;
	const MH_STATUS a = init == MH_OK || init == MH_ERROR_ALREADY_INITIALIZED
		? MH_CreateHookApiEx(L"kernel32", "GetPrivateProfileStringW", reinterpret_cast<void *>(&profile_hook),
			reinterpret_cast<void **>(&g_profile_orig), &target) : init;
	const MH_STATUS b = a == MH_OK ? MH_EnableHook(target) : a;
	if (b != MH_OK)
		logf("t7p: the settings-read hook could not be placed (%d) - with T7 Plus its Clean Main Menu would hide the Offline menu", int(b));
}

// ---- is it there?
inline std::atomic<bool> g_standin{ false }; // dev: the stand-in DLL is loaded (counts as T7 Plus everywhere below)
inline std::atomic<bool> g_present{ false };
inline bool look()
{
	const bool p = g_standin.load() || GetModuleHandleW(L"t7plus.dll") != nullptr;
	if (p && !g_present.exchange(true))
		logf("t7p: T7 Plus is loaded%s - side by side (Findings 21)", g_standin.load() ? " (the dev stand-in)" : "");
	return p;
}
inline bool present() { return g_present.load(std::memory_order_relaxed); }

#ifndef T7_PUBLIC
// dev: the stand-in (tools/t7plus_compat/standin -> t7ghost\t7p_standin.dll), loaded before our first game hook - where
// T7 Plus's launcher has the real one loaded. [dev] t7plus_standin = 1 in t7ghost.ini (no F1 row since 2026-12-25; off by default).
inline bool g_standin_setting = false;
inline void load_standin()
{
	g_standin_setting = GetPrivateProfileIntW(L"dev", L"t7plus_standin", 0, (g_dir + L"t7ghost.ini").c_str()) != 0;
	if (!g_standin_setting)
		return;
	const HMODULE m = LoadLibraryW((g_dir + L"t7p_standin.dll").c_str());
	using InitFn = int (*)(const wchar_t *dir);
	const InitFn init = m ? reinterpret_cast<InitFn>(GetProcAddress(m, "Standin_Init")) : nullptr;
	const int n = init ? init(g_dir.c_str()) : -1;
	g_standin = n >= 0;
	logf("t7p: DEV stand-in %s", !m ? "not loaded (no t7ghost\\t7p_standin.dll)" : n < 0 ? "loaded but did not start" : "loaded - it hooked first, see t7ghost\\t7p_standin.log");
}
#endif
// Every thread of ours that places game hooks comes through here first (the worker, the Jukebox code's start-up thread).
inline void before_hooks()
{
#ifndef T7_PUBLIC
	static std::once_flag once;
	std::call_once(once, load_standin);
#endif
	coex::wait_for_injected_mods();
	look();
}

// ---- 2. the offline VS result window's two call sites
constexpr uintptr_t kSiteText = 0x5289E0, kSiteRow = 0x5289FB, kSetTextId = 0x2A1970, kGetRow = 0x2A1890;
inline uint8_t *g_stub = nullptr; // [0] = 1 while one of our VS modes runs
inline std::atomic<int> g_hidden{ 0 }; // result windows built without T7 Plus's button (the log / F1)

// (volatile results: these must stay real calls - as a tail jump the other mod would see the game's return address again)
__declspec(noinline) inline uintptr_t __fastcall site_text(uintptr_t dlg, const char *id, int index, uint8_t flag, int a5)
{
	using Fn = uintptr_t(__fastcall *)(uintptr_t, const char *, int, uint8_t, int);
	volatile uintptr_t r = reinterpret_cast<Fn>(t7::exe_base() + kSetTextId)(dlg, id, index, flag, a5);
	++g_hidden;
	return r;
}
__declspec(noinline) inline int __fastcall site_row(uintptr_t dlg)
{
	using Fn = int(__fastcall *)(uintptr_t);
	volatile int r = reinterpret_cast<Fn>(t7::exe_base() + kGetRow)(dlg);
	return r;
}
// a page within reach of a "call rel32" at `at`
inline uint8_t *alloc_near(uintptr_t at)
{
	SYSTEM_INFO si;
	GetSystemInfo(&si);
	const uintptr_t gran = si.dwAllocationGranularity;
	for (int dir = -1; dir <= 1; dir += 2)
		for (uintptr_t a = (at & ~(gran - 1)) + dir * intptr_t(gran), steps = 0; steps < 0x6000; a += dir * intptr_t(gran), ++steps)
		{
			MEMORY_BASIC_INFORMATION mbi;
			if (!VirtualQuery(reinterpret_cast<void *>(a), &mbi, sizeof mbi))
				break;
			if (mbi.State != MEM_FREE)
				continue;
			if (void *p = VirtualAlloc(reinterpret_cast<void *>(a), 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE))
				return static_cast<uint8_t *>(p);
		}
	return nullptr;
}
inline bool retarget_call(uintptr_t site, uintptr_t expect, const uint8_t *to)
{
	uint8_t c[5];
	int32_t rel;
	if (!t7::safe_copy(c, site, 5) || c[0] != 0xE8)
		return false;
	std::memcpy(&rel, c + 1, 4);
	if (site + 5 + rel != expect)
		return false;
	const intptr_t d = intptr_t(to) - intptr_t(site + 5);
	if (d != int32_t(d))
		return false;
	DWORD old = 0;
	if (!VirtualProtect(reinterpret_cast<void *>(site + 1), 4, PAGE_EXECUTE_READWRITE, &old))
		return false;
	const int32_t nrel = int32_t(d);
	std::memcpy(reinterpret_cast<void *>(site + 1), &nrel, 4);
	VirtualProtect(reinterpret_cast<void *>(site + 1), 4, old, &old);
	FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void *>(site), 5);
	return true;
}
// After T7 Plus is in (worker, right after the wait; the game is still starting - nothing runs the result window's code).
// Stub page: [0] flag; two stubs "cmp byte [flag],0 / jne ours / jmp [game] / ours: jmp [our function]" and their pointers.
inline void install_result_stubs()
{
	if (g_stub || !present())
		return;
	const uintptr_t base = t7::exe_base();
	uint8_t *p = alloc_near(base + kSiteText);
	if (!p)
		return void(logf("t7p: no memory near the game for the result window's stubs - T7 Plus's Rematch - Random Stage button stays in our VS modes"));
	const auto emit = [&](size_t at, size_t ptrs, uintptr_t game, void *ours) {
		uint8_t *s = p + at;
		const int32_t to_flag = int32_t(intptr_t(p) - intptr_t(s + 7));
		s[0] = 0x80, s[1] = 0x3D, std::memcpy(s + 2, &to_flag, 4), s[6] = 0x00; // cmp byte ptr [rip+flag], 0
		s[7] = 0x75, s[8] = 0x06;                                               // jne +6
		const int32_t to_game = int32_t(intptr_t(p + ptrs) - intptr_t(s + 15)), to_ours = int32_t(intptr_t(p + ptrs + 8) - intptr_t(s + 21));
		s[9] = 0xFF, s[10] = 0x25, std::memcpy(s + 11, &to_game, 4);            // jmp qword ptr [rip+game]
		s[15] = 0xFF, s[16] = 0x25, std::memcpy(s + 17, &to_ours, 4);           // jmp qword ptr [rip+ours]
		std::memcpy(p + ptrs, &game, 8), std::memcpy(p + ptrs + 8, &ours, 8);
	};
	emit(0x10, 0x60, base + kSetTextId, reinterpret_cast<void *>(&site_text));
	emit(0x30, 0x70, base + kGetRow, reinterpret_cast<void *>(&site_row));
	FlushInstructionCache(GetCurrentProcess(), p, 0x100);
	const bool a = retarget_call(base + kSiteText, base + kSetTextId, p + 0x10), b = a && retarget_call(base + kSiteRow, base + kGetRow, p + 0x30);
	if (a && b)
		g_stub = p;
	logf("t7p: offline VS result window - %s", a && b ? "T7 Plus's Rematch - Random Stage button is left out in our VS modes"
		: a ? "ONE call site redirected only (unexpected code at the second) - the button may show in our VS modes"
		: "call sites not as expected - T7 Plus's Rematch - Random Stage button stays in our VS modes");
}
// the workers' loops: ours = VS Ghost Opponent / Ghost VS Ghost / VS Team Battle is the running mode
inline void tick(bool ours)
{
	static ULONGLONG next = 0;
	if (const ULONGLONG now = GetTickCount64(); now >= next)
		next = now + 1000, look();
	if (g_stub)
		*reinterpret_cast<volatile uint8_t *>(g_stub) = ours ? 1 : 0;
}

// ---- 3. Practice
// T7 Plus uses the Practice dummy right now (it is not the game's CPU for the moment): the Ghost keeps its hands off
inline bool dummy_taken()
{
	if (!present())
		return false;
	int32_t c = 1;
	const bool taken = t7::rd(t7::exe_base() + t7::kLiveP2 + t7::kIsCpu, c) && c != 1;
	static std::atomic<bool> was{ false };
	if (taken != was.exchange(taken))
		logf("t7p: Practice - %s", taken ? "T7 Plus uses the dummy (controller type 0): the Ghost steps aside" : "the dummy is the CPU's again: the Ghost may play");
	return taken;
}
// once per game frame (decode_hook, P1): true when the fight's frame counter went back = a snapshot was loaded
inline bool rewound()
{
	static uint32_t last = 0;
	static bool armed = false;
	if (!present() || t7::read_global(t7::kGameMode) != t7::kModePractice || t7::read_global(t7::kBattleType) != t7::kBattlePractice)
		return armed = false;
	uint32_t f = 0;
	if (!t7::newest_block(&f))
		return armed = false;
	const bool back = armed && f < last;
	if (back)
		logf("t7p: Practice - the fight went back in time (frame %u -> %u: a loaded savestate / restart) - the Ghost's short-term memory starts fresh", last, f);
	last = f, armed = true;
	return back;
}

} // namespace t7p
