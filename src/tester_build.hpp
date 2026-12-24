// v2.0 testers' build (author 2026-12-24): T7_TESTER (tools/build_tester.py <username>) = the public build + the tester's
// name in the F1 title, a grey "testers only" line in F1, and a box that never goes (top-left, over everything): a copy
// that is passed on shows whose it was. The name and those texts are only in src/tester_id.hpp (generated per tester,
// never committed), scrambled with that build's own key; a checksum over them and the build's hidden id is checked at
// start - an altered copy stays switched off. (No protection against someone taking the DLL apart; the build's id and
// scrambled bytes also identify a leaked file: build_tester.py --identify.) Plus a slim crash logger ("CRASH?" lines,
// as the dev build's chars_probe.hpp) - the build's private .pdb (kept by build_tester.py, never shipped) names them.
#pragma once

#include "tester_id.hpp" // kId (the hidden fingerprint), kKey, kBlob[] (scrambled), kSumX

namespace tester {

inline uint64_t mix(uint64_t x)
{
	x += 0x9E3779B97F4A7C15ull;
	x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
	x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
	return x ^ (x >> 31);
}
// texts: 0 name, 1 F1 title start, 2 the grey F1 line, 3 + name + 4 = the box's first line, 5 its second line
std::vector<std::string> g_s;
bool g_ok = false;

bool check()
{
	// (the data is volatile: read at run time, so the compiler cannot work the texts out into the DLL)
	const uint64_t key = kKey, id = kId, sumx = kSumX;
	std::string plain(sizeof kBlob, '\0');
	for (size_t i = 0; i < sizeof kBlob; ++i)
		plain[i] = char(kBlob[i] ^ uint8_t(mix(key ^ (i >> 3)) >> ((i & 7) * 8)));
	uint64_t h = 0xCBF29CE484222325ull; // FNV-1a over the texts and the id
	for (unsigned char ch : plain)
		h = (h ^ ch) * 0x100000001B3ull;
	for (int i = 0; i < 8; ++i)
		h = (h ^ uint8_t(id >> (i * 8))) * 0x100000001B3ull;
	g_s.clear();
	for (size_t p = 0; p <= plain.size();)
	{
		const size_t e = std::min(plain.find('\0', p), plain.size());
		g_s.push_back(plain.substr(p, e - p));
		p = e + 1;
	}
	g_ok = h == (sumx ^ mix(key ^ 0xA5A5A5A5A5A5A5A5ull)) && g_s.size() == 6 && !g_s[0].empty();
	for (const std::string &s : g_s)
		for (unsigned char ch : s)
			g_ok = g_ok && ch >= 0x20 && ch < 0x7F;
	return g_ok;
}
const std::string &name() { return g_s[0]; }
std::string title(const std::string &key) { return g_s[1] + g_s[0] + " (" + key + " to close)"; }
const std::string &grey_line() { return g_s[2]; }
std::string box_line1() { return g_s[3] + g_s[0] + g_s[4]; }
const std::string &box_line2() { return g_s[5]; }

// ---- the slim crash logger (from chars_probe.hpp's dev one): fault codes only, each address once, at most 200 lines
std::string chain(const CONTEXT *ctx)
{
	CONTEXT c = *ctx;
	std::string out;
	for (int depth = 0; depth < 12; ++depth)
	{
		DWORD64 image = 0;
		auto fe = RtlLookupFunctionEntry(c.Rip, &image, nullptr);
		if (!fe)
			break;
		void *hd;
		DWORD64 fr;
		RtlVirtualUnwind(UNW_FLAG_NHANDLER, image, c.Rip, fe, &c, &hd, &fr, nullptr);
		if (!c.Rip)
			break;
		HMODULE m = nullptr;
		wchar_t mn[MAX_PATH] = L"?";
		if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(c.Rip), &m) && m)
			GetModuleFileNameW(m, mn, MAX_PATH);
		const wchar_t *b = wcsrchr(mn, L'\\');
		char buf[160];
		snprintf(buf, sizeof buf, " <- %ls+0x%llX", b ? b + 1 : mn, uint64_t(c.Rip - uintptr_t(m)));
		out += buf;
	}
	return out;
}
LONG CALLBACK crash_veh(EXCEPTION_POINTERS *ep)
{
	const DWORD code = ep->ExceptionRecord->ExceptionCode;
	static thread_local bool inside = false;
	// faults only (access violation, stack overflow, illegal instruction, divide by zero, ...): 0xC0000000 and up
	if (inside || code < 0xC0000000u)
		return EXCEPTION_CONTINUE_SEARCH;
	struct In { In() { inside = true; } ~In() { inside = false; } } in;
	const uintptr_t rip = ep->ContextRecord->Rip;
	static std::atomic<int> logged{ 0 };
	static std::mutex mx;
	static std::set<uintptr_t> seen; // the mod's guarded reads fault too (harmless): each address once
	{
		std::lock_guard lk(mx);
		if (!seen.insert(rip).second || logged.fetch_add(1) >= 200)
			return EXCEPTION_CONTINUE_SEARCH;
	}
	HMODULE mod = nullptr;
	GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(rip), &mod);
	wchar_t mn[MAX_PATH] = L"?";
	if (mod)
		GetModuleFileNameW(mod, mn, MAX_PATH);
	const wchar_t *base = wcsrchr(mn, L'\\');
	const CONTEXT *c = ep->ContextRecord;
	const ULONG_PTR *info = ep->ExceptionRecord->ExceptionInformation;
	logf("CRASH? code %08lX at %ls+0x%llX (thread %lu) %s address %p | rax=%llX rbx=%llX rcx=%llX rdx=%llX rsi=%llX rdi=%llX r8=%llX%s",
		code, base ? base + 1 : mn, uint64_t(rip - uintptr_t(mod)), GetCurrentThreadId(),
		ep->ExceptionRecord->NumberParameters >= 2 ? (info[0] == 1 ? "write" : info[0] == 8 ? "execute" : "read") : "",
		ep->ExceptionRecord->NumberParameters >= 2 ? reinterpret_cast<void *>(info[1]) : nullptr, c->Rax, c->Rbx, c->Rcx, c->Rdx, c->Rsi,
		c->Rdi, c->R8, chain(c).c_str());
	return EXCEPTION_CONTINUE_SEARCH;
}
void install_crash_log()
{
	AddVectoredExceptionHandler(0, crash_veh);
	logf("testers' build: crash logger on (\"CRASH?\" lines: a fault's place; most are the mod's own harmless guarded reads)");
}

} // namespace tester
