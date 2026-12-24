// v2.0 W5 step 5.4 (2026-12-05): the plugin loader. Included by addons.hpp INSIDE namespace addons (after the Addon
// list, before the scan). The interface a plugin sees is addons/t7ghost_addon.h (plain C, shipped with the mod).
//
// The author's rules (2026-12-05): a plugin is a .dll / .asi that EXPORTS t7ghost_addon_init - nothing else is ever
// loaded (inspect() checks the file's export table without loading it); plugins are ON by default like every add-on;
// switching one on or off applies from the next game start; its callbacks are not called online unless its pack.txt
// says screen_only = yes; T7 Ghost AI can stop CALLING a plugin but cannot control what a plugin does by itself.
//
//  - load_plugins(): once per game start, on the scan's thread, after the paks are mounted (the game shows frames):
//    LoadLibrary + t7ghost_addon_init for every plugin of the add-ons that are ticked.
//  - crash-on-load guard, two layers: (1) a fault inside t7ghost_addon_init is caught (SEH) -> the add-on is switched
//    off ([addons] <key> = 0, [addons_off] <key> = fault) and the game goes on; (2) t7ghost\addons_loading.txt names
//    the plugin being loaded and is deleted when its init returned - found at the next start (marker_check, before
//    the first scan) it means the game died meanwhile -> switched off ([addons_off] <key> = load). Ticking the add-on
//    again clears the reason and retries at the next game start.
//    NOT covered: a plugin that brings the game down later, from a thread of its own. For that there is only a NOTE
//    (5.7, running_check): t7ghost\addons_running.txt lists the add-ons whose plugins were started; it is deleted
//    when the game ends ITSELF (exit_watch below). Still there at the next start = the game crashed or was closed by
//    force while they were loaded -> an orange line on each. Nothing is switched off: the mod cannot know who was at
//    fault.
//    How the game ends (log, every normal quit of 2026-12-05): its main thread calls TerminateProcess(self, 3) -
//    DllMain never hears of it. A crash on a plugin's own thread (Crash Test 3) ends the process with no call at
//    all. So: hooks on TerminateProcess (kernelbase) and ExitProcess (kernel32), installed once a plugin runs; a
//    call for our own process = "ended itself". Limit: a crash the game's own crash handler catches most likely
//    ends through the same call and leaves no note.
//  - settings: t7ghost\addons_settings.ini, one section per plugin (the add-on's [addons] key; + "/<file>" when the
//    add-on has several plugins). Not t7ghost.ini: tools/write_ini.py rewrites that file.
//  - F1: draw_plugins() (the render thread, from overlay.hpp) calls a plugin's draw callback inside its add-on's entry;
//    the ui_* host functions work only during that call. A fault in draw = never called again this session.
//
// Step 5.5 (2026-12-05): fight information + two more callbacks.
//  - game_frame(): the game thread, from main.cpp's decode hook for player 1 = once per fight frame. It first builds
//    the read-only snapshot (T7GhostFight: mode, battle type, stage, frame, round, both players) from what the mod
//    reads anyway (t7.hpp fields, warmup.hpp's battle block), then calls the plugins' game_frame callbacks.
//  - get_fight: a copy of that snapshot for any thread; "no fight" when it is older than 0.3 s (menus, loading).
//    It works ONLINE too (author 2026-12-05, changing the first answer of the same day: reading live numbers takes
//    the eyes off the fight, which outweighs what a readout could give). Plugins that are not screen-only are
//    still not CALLED online - they could only read it from a thread of their own.
//    The round timer = the battle block +0x8, frames left (what the Ghost's Timer Awareness reads, brain.hpp).
//  - plugins_tick(): the worker thread (overlay_tick), ~30 times a second -> the tick callbacks.
//  - every callback: only for a ticked add-on; online only for screen-only plugins; a fault = never called again this
//    game start (red line in F1); a game_frame call over 2 ms is counted and logged now and then.
//
// v2.0 (2026-12-24, task "Hitspheres add-on"): interface 2 = drawing on the game screen.
//  - body_update(): the game thread, in game_frame (player 1's decode = the start of a fight frame, so everything it
//    reads is as the LAST frame left it): the final camera view exe+0x34DE4F0 (the research notes 6.2) + both live fighters' 14
//    hurt cylinders (+0xF10, the research notes 18.3) + the attack segments the game's attack test saw in that frame
//    (attack_seen, called from the attack-test hook secret_boss.hpp pts::test_hook: attacker +0xE50 records, +0x788 =
//    how many) -> a ring of 32 snapshots. OFFLINE only (nothing is read online), only while a plugin has an overlay.
//  - draw_overlays(): the render thread (overlay.hpp, every Present): the overlay callbacks, with a draw list under the
//    game's UI (underlay.hpp) or on top; inside them get_bodies / world_to_screen use the snapshot `delay` frames older
//    than the newest (dev setting, to match the picture).
//  - world_to_screen: eye / look-at / up / fov of that view; fov = horizontal degrees (the research notes 18.5, an assumption).
#define T7GHOST_ADDON_HOST // the header's export declaration is the plugin's, not ours
#include "../addons/t7ghost_addon.h"

constexpr const char *kPluginInit = "t7ghost_addon_init";
enum PluginState { kPlNone = 0, kPlRunning, kPlRefused, kPlNewer, kPlFault, kPlNoLoad, kPlDrawFault, kPlTooMany, kPlCallFault };
void sync_plugins(); // the loaded plugins learn whether their add-on is ticked (below; g_mx held)

std::map<std::string, int> g_plugin_state; // by file (pak_key of its path); guarded by g_mx
std::map<std::string, DWORD> g_plugin_err; // kPlNoLoad: Windows' error; kPlFault: the exception code (g_mx)
bool g_plugins_pass = false;               // this game start's load pass is over (g_mx)

std::wstring settings_file() { return g_dir + L"addons_settings.ini"; }
std::wstring marker_file() { return g_dir + L"addons_loading.txt"; }

// ---------------------------------------------------------------- the "being loaded" marker
void marker_write(const std::wstring &key, const std::string &file)
{
	const HANDLE f = CreateFileW(csf::lp(marker_file()).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (f == INVALID_HANDLE_VALUE)
		return;
	const std::string text = csf::narrow(key) + "\n" + file + "\n";
	DWORD wr = 0;
	WriteFile(f, text.data(), DWORD(text.size()), &wr, nullptr);
	FlushFileBuffers(f); // on the disk before the plugin's code runs
	CloseHandle(f);
}
void marker_clear() { DeleteFileW(csf::lp(marker_file()).c_str()); }

// the add-on is switched off by US, with the reason for F1 ("load" / "fault")
void switch_off_ini(const std::wstring &key, const wchar_t *why)
{
	WritePrivateProfileStringW(L"addons", key.c_str(), L"0", ini_file().c_str());
	WritePrivateProfileStringW(L"addons_off", key.c_str(), why, ini_file().c_str());
}

// before the first scan of a game start: a marker left behind = the game died while that plugin was being loaded
void marker_check()
{
	std::string text;
	if (!read_small(marker_file(), text, 4096))
		return;
	marker_clear();
	const std::string key = addc::trim(text.substr(0, text.find('\n')));
	const std::string file = text.find('\n') == std::string::npos ? std::string() : addc::trim(text.substr(text.find('\n') + 1));
	if (key.empty())
		return;
	switch_off_ini(widen(key), L"load");
	logf("addons: the game closed last time while the plugin %s was starting - its add-on \"%s\" is switched off", file.c_str(), key.c_str());
}

// ---------------------------------------------------------------- 5.7: "the game did not close normally last time"
std::wstring running_file() { return g_dir + L"addons_running.txt"; }
std::set<std::wstring> g_unclean; // the add-ons (ini keys) whose plugins were loaded when the game last ended badly (g_mx)

// before the first scan of a game start
void running_check()
{
	std::string text;
	if (!read_small(running_file(), text, 64 * 1024))
		return;
	DeleteFileW(csf::lp(running_file()).c_str());
	std::set<std::wstring> keys;
	std::string names;
	size_t pos = 0;
	while (pos < text.size())
	{
		size_t end = text.find('\n', pos);
		if (end == std::string::npos)
			end = text.size();
		const std::string key = addc::trim(text.substr(pos, end - pos));
		pos = end + 1;
		if (!key.empty() && keys.insert(widen(key)).second)
			names += (names.empty() ? "" : ", ") + key;
	}
	if (keys.empty())
		return;
	logf("addons: the game did not close normally last time; add-ons whose plugins were running: %s", names.c_str());
	std::lock_guard lk(g_mx);
	g_unclean = std::move(keys);
}

// after this game start's plugins are loaded: who is running (nobody = no file)
void running_write(const std::vector<std::wstring> &keys)
{
	if (keys.empty())
	{
		DeleteFileW(csf::lp(running_file()).c_str());
		return;
	}
	const HANDLE f = CreateFileW(csf::lp(running_file()).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (f == INVALID_HANDLE_VALUE)
		return;
	std::string text;
	for (const std::wstring &k : keys)
		text += csf::narrow(k) + "\n";
	DWORD wr = 0;
	WriteFile(f, text.data(), DWORD(text.size()), &wr, nullptr);
	FlushFileBuffers(f);
	CloseHandle(f);
}

// the process is ending itself: nothing to report at the next start
void running_clear() { DeleteFileW(running_file().c_str()); }

#ifndef CSF_SCAN_ONLY
using ExitTermFn = BOOL(WINAPI *)(HANDLE, UINT);
using ExitProcFn = void(WINAPI *)(UINT);
ExitTermFn g_exit_term_orig = nullptr;
ExitProcFn g_exit_proc_orig = nullptr;
void (*g_exit_log)(const char *call, UINT code) = nullptr; // the dev build's exit logger (chars_probe.hpp)
BOOL WINAPI exit_term_hook(HANDLE h, UINT code)
{
	if (h == GetCurrentProcess() || GetProcessId(h) == GetCurrentProcessId())
	{
		if (g_exit_log)
			g_exit_log("TerminateProcess(self", code);
		running_clear();
	}
	return g_exit_term_orig(h, code);
}
void WINAPI exit_proc_hook(UINT code)
{
	if (g_exit_log)
		g_exit_log("ExitProcess(", code);
	running_clear();
	g_exit_proc_orig(code);
}
// once per game start (the first caller installs); *term / *exit = which hook is in
bool exit_watch(bool *term = nullptr, bool *exit = nullptr)
{
	static std::mutex mx;
	static bool done = false, t_ok = false, e_ok = false;
	std::lock_guard lk(mx);
	if (!done)
	{
		done = true;
		void *tp = reinterpret_cast<void *>(GetProcAddress(GetModuleHandleW(L"kernelbase.dll"), "TerminateProcess"));
		void *ep = reinterpret_cast<void *>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "ExitProcess"));
		t_ok = tp && MH_CreateHook(tp, reinterpret_cast<void *>(&exit_term_hook), reinterpret_cast<void **>(&g_exit_term_orig)) == MH_OK && MH_EnableHook(tp) == MH_OK;
		e_ok = ep && MH_CreateHook(ep, reinterpret_cast<void *>(&exit_proc_hook), reinterpret_cast<void **>(&g_exit_proc_orig)) == MH_OK && MH_EnableHook(ep) == MH_OK;
		logf("addons: exit watch: TerminateProcess %s, ExitProcess %s", t_ok ? "on" : "FAILED", e_ok ? "on" : "FAILED");
	}
	if (term)
		*term = t_ok;
	if (exit)
		*exit = e_ok;
	return t_ok && e_ok;
}
#endif

// ---------------------------------------------------------------- F1 lines (g_mx held)
void refresh_plugins()
{
	for (Addon &a : g_list)
	{
		a.plugin_lines.clear(), a.plugin_notes.clear(), a.plugin_problems.clear();
		if (a.enabled && a.kind != addc::kNone && !a.plugins.empty() && g_unclean.count(a.key))
			a.plugin_notes.push_back("The game did not close normally last time while this plugin was running. If the game keeps crashing, untick it.");
		if (!a.enabled && a.off_reason == L"load")
			a.plugin_problems.push_back("Switched off by T7 Single Player Expansion: the game closed while this plugin was starting. Tick it to try again at the next game start.");
		else if (!a.enabled && a.off_reason == L"fault")
			a.plugin_problems.push_back("Switched off by T7 Single Player Expansion: this plugin crashed while it was starting. Tick it to try again at the next game start.");
		if (a.kind != addc::kNone)
			for (const std::wstring &p : a.plugins)
			{
				const std::string key = pak_key(p);
				const std::string fn = csf::narrow(p.substr(p.find_last_of(L"\\/") + 1));
				const auto s = g_plugin_state.find(key);
				const int st = s == g_plugin_state.end() ? kPlNone : s->second;
				const auto e = g_plugin_err.find(key);
				const DWORD err = e == g_plugin_err.end() ? 0 : e->second;
				if (st == kPlRunning && a.enabled)
					a.plugin_lines.push_back("Running: " + fn);
				else if (st == kPlRunning)
					a.plugin_notes.push_back("Switched off: " + fn + " is no longer called, but it stays in memory until the game closes.");
				else if (st == kPlRefused)
					a.plugin_problems.push_back(fn + " said it cannot run here - it is not used.");
				else if (st == kPlNewer)
					a.plugin_problems.push_back(fn + " was made for a newer version of T7 Single Player Expansion - it is not used.");
				else if (st == kPlNoLoad)
					a.plugin_problems.push_back(fn + " could not be loaded by Windows (error " + std::to_string(err) + ").");
				else if (st == kPlTooMany)
					a.plugin_problems.push_back(fn + " is not loaded: too many plugins are installed.");
				else if (st == kPlDrawFault)
					a.plugin_problems.push_back(fn + " crashed while showing its settings - it is not called again until the next game start.");
				else if (st == kPlCallFault)
					a.plugin_problems.push_back(fn + " crashed while running - it is not called again until the next game start.");
				else if (!a.enabled)
					continue; // off and not loaded: nothing to say
				else if (st == kPlFault || g_plugins_pass)
					a.plugin_notes.push_back(fn + " starts with the next game start.");
				else
					a.plugin_lines.push_back(fn + ": starting...");
			}
		for (const std::string &s : a.dll_skipped)
			a.plugin_lines.push_back(s);
	}
	sync_plugins();
}

#ifndef CSF_SCAN_ONLY
// ---------------------------------------------------------------- the loaded plugins
struct Plugin
{
	T7GhostHost host{};   // what the plugin gets; it hands this pointer back with every call (plugin_of)
	T7GhostAddon addon{}; // what the plugin filled in
	std::wstring key;     // its add-on ([addons] key)
	std::string name;     // for the log: the add-on's name (+ "/<file>" when it has several plugins)
	std::wstring section; // its section of addons_settings.ini
	std::string file;     // pak_key of its path
	bool screen_only = false;
	std::atomic<bool> ready{ false }; // init returned 1: its callbacks may be called
	std::atomic<bool> dead{ false };  // refused / crashed: never called (again)
	std::atomic<bool> ticked{ true }; // its add-on is listed and ticked (sync_plugins); off = no longer called
	std::atomic<int> log_lines{ 0 };
	int slow = 0;                     // game_frame calls over 2 ms (game thread only)
};
constexpr int kMaxPlugins = 64;
Plugin *g_plugins[kMaxPlugins]; // append-only, never freed (a plugin may keep its host pointer for ever)
std::atomic<int> g_nplugins{ 0 };
thread_local bool t_drawing = false; // inside a draw callback: the ui_* functions work

Plugin *plugin_of(const T7GhostHost *h)
{
	const int n = g_nplugins.load(std::memory_order_acquire);
	for (int i = 0; i < n; ++i)
		if (&g_plugins[i]->host == h)
			return g_plugins[i];
	return nullptr;
}

void sync_plugins() // g_mx held
{
	const int n = g_nplugins.load(std::memory_order_acquire);
	for (int i = 0; i < n; ++i)
	{
		bool on = false;
		for (const Addon &a : g_list)
			on = on || (a.key == g_plugins[i]->key && in_use(a));
		g_plugins[i]->ticked = on;
	}
}

// ---------------------------------------------------------------- 5.5: the fight snapshot
std::mutex g_fight_mx;
T7GhostFight g_fight{};               // as of the last fight frame (g_fight_mx)
std::atomic<ULONGLONG> g_fight_at{ 0 }; // GetTickCount64 of that frame; 0 = none

void copy_name(char *dst, size_t cap, const std::string &s)
{
	const size_t n = (std::min)(s.size(), cap - 1);
	memcpy(dst, s.data(), n);
	dst[n] = 0;
}

// the game thread, once per fight frame (player 1's input decode): read the fight
void fight_update()
{
	T7GhostFight f{};
	f.size = sizeof f;
	uint32_t frame = 0;
	const uintptr_t blk = t7::newest_block(&frame);
	if (blk)
	{
		const uintptr_t base = t7::exe_base();
		f.in_fight = 1;
		f.game_mode = t7::read_global(t7::kGameMode), f.battle_type = t7::read_global(t7::kBattleType);
		const int ph = t7::read_global(warmup::kPhase);
		f.fighting = ph == warmup::kPhaseFight || ph == 21; // 21 = Practice (the research notes 18.1) - 2026-12-24: Practice is "being fought" too
		f.round = t7::read_global(warmup::kRound);
		f.time_left = t7::read_global(warmup::kBattle + 0x8);
		f.frame = frame;
		f.stage = t7::read_global(t7::kStageId);
		const int code = csf::fight_code(f.stage); // a Custom Slot's fight is set up as its base stage
		for (const gbm::StageEntry &s : gbm::kStageMenu)
			if (s.id == f.stage && s.id >= 0)
				copy_name(f.stage_name, sizeof f.stage_name, s.name);
		for (const csf::FightSlot &s : csf::fight_slots())
			if (s.id == code && code != f.stage)
				copy_name(f.stage_name, sizeof f.stage_name, s.name);
		for (int i = 0; i < 2; ++i)
		{
			const uintptr_t p = blk + (i ? t7::kP2 : 0);
			T7GhostPlayer &o = f.p[i];
			int32_t cpu = 0;
			o.character = -1;
			t7::rd(p + 0xDC, o.character), t7::rd(p + 0x1508, o.health), t7::rd(p + 0x350, o.move_id), t7::rd(p + 0x14CC, o.facing);
			t7::rd(p + 0x1610, o.x), t7::rd(p + 0x1614, o.y), t7::rd(p + 0x1618, o.z), t7::rd(p + 0x1450, o.distance);
			t7::rd(base + (i ? t7::kLiveP2 : t7::kLiveP1) + t7::kIsCpu, cpu);
			o.is_cpu = cpu != 0;
			o.rounds_won = t7::read_global(i ? warmup::kWins2 : warmup::kWins1);
			for (float *v : { &o.x, &o.y, &o.z, &o.distance })
				if (!std::isfinite(*v))
					*v = 0;
			// "DevilJin" -> "Devil Jin" (the mod's own table of the game's characters)
			const std::string n = csf::narrow(warmup::char_file_name(o.character));
			std::string nice;
			for (size_t c = 0; c < n.size(); ++c)
				nice += (c && std::isupper(uint8_t(n[c])) && std::islower(uint8_t(n[c - 1])) ? " " : "") + std::string(1, n[c]);
			copy_name(o.name, sizeof o.name, nice);
		}
	}
	std::lock_guard lk(g_fight_mx);
	g_fight = f;
	g_fight_at = GetTickCount64();
}

int h_get_fight(const T7GhostHost *h, T7GhostFight *out)
{
	if (!out || out->size < 8 || !plugin_of(h))
		return 0;
	const uint32_t size = (std::min)(out->size, uint32_t(sizeof(T7GhostFight)));
	T7GhostFight f{};
	const ULONGLONG at = g_fight_at.load();
	if (at && GetTickCount64() - at < 300)
	{
		std::lock_guard lk(g_fight_mx);
		f = g_fight;
	}
	const uint32_t theirs = out->size;
	memset(out, 0, theirs);
	memcpy(out, &f, size);
	out->size = theirs;
	return f.in_fight;
}

// ---- host functions: log
void h_log(const T7GhostHost *h, const char *text)
{
	Plugin *p = plugin_of(h);
	if (!p || !text)
		return;
	const int n = p->log_lines.fetch_add(1);
	if (n > 3000)
		return;
	if (n == 3000)
		return logf("plugin %s: (3000 lines written - no more until the next game start)", p->name.c_str());
	char buf[500];
	size_t i = 0;
	for (; i + 1 < sizeof buf && text[i]; ++i)
		buf[i] = uint8_t(text[i]) < 0x20 ? ' ' : text[i];
	buf[i] = 0;
	logf("plugin %s: %s", p->name.c_str(), buf);
}

// ---- host functions: settings
bool setting_key(const char *key, std::wstring &w)
{
	if (!key || !*key || strlen(key) > 64)
		return false;
	for (const char *c = key; *c; ++c)
		if (uint8_t(*c) < 0x20 || *c == '=' || *c == '[' || *c == ']' || *c == ';')
			return false;
	w = widen(key);
	return !w.empty();
}
bool setting_read(const T7GhostHost *h, const char *key, std::wstring &out)
{
	Plugin *p = plugin_of(h);
	std::wstring k;
	if (!p || !setting_key(key, k))
		return false;
	wchar_t buf[1024];
	GetPrivateProfileStringW(p->section.c_str(), k.c_str(), L"\x01", buf, 1024, settings_file().c_str());
	if (buf[0] == L'\x01')
		return false; // not there
	out = buf;
	return true;
}
void setting_write(const T7GhostHost *h, const char *key, const std::wstring &value)
{
	Plugin *p = plugin_of(h);
	std::wstring k;
	if (p && setting_key(key, k))
		WritePrivateProfileStringW(p->section.c_str(), k.c_str(), value.c_str(), settings_file().c_str());
}
int h_get_int(const T7GhostHost *h, const char *key, int fallback)
{
	std::wstring v;
	return setting_read(h, key, v) && !v.empty() ? int(wcstol(v.c_str(), nullptr, 10)) : fallback;
}
void h_set_int(const T7GhostHost *h, const char *key, int value) { setting_write(h, key, std::to_wstring(value)); }
float h_get_float(const T7GhostHost *h, const char *key, float fallback)
{
	std::wstring v;
	if (!setting_read(h, key, v) || v.empty())
		return fallback;
	const double d = _wtof(v.c_str());
	return std::isfinite(d) ? float(d) : fallback;
}
void h_set_float(const T7GhostHost *h, const char *key, float value)
{
	wchar_t buf[48];
	swprintf(buf, 48, L"%g", std::isfinite(value) ? double(value) : 0.0);
	setting_write(h, key, buf);
}
int h_get_text(const T7GhostHost *h, const char *key, const char *fallback, char *out, int out_size)
{
	if (!out || out_size <= 0)
		return 0;
	std::wstring v;
	std::string s = setting_read(h, key, v) ? csf::narrow(v) : std::string(fallback ? fallback : "");
	size_t n = (std::min)(s.size(), size_t(out_size - 1));
	while (n > 0 && n < s.size() && (uint8_t(s[n]) & 0xC0) == 0x80)
		--n; // not in the middle of a UTF-8 character
	memcpy(out, s.data(), n);
	out[n] = 0;
	return int(n);
}
void h_set_text(const T7GhostHost *h, const char *key, const char *value)
{
	std::string s(value ? value : "");
	if (s.size() > 900)
		s.resize(900);
	for (char &c : s)
		if (uint8_t(c) < 0x20)
			c = ' ';
	setting_write(h, key, widen(s));
}

// ---- host functions: F1 widgets (only inside draw)
bool ui_ok(const T7GhostHost *h, const char *label) { return t_drawing && label && plugin_of(h); }
float ui_width() { return ImGui::GetFontSize() * 14; }
void h_ui_text(const T7GhostHost *h, const char *text)
{
	if (ui_ok(h, text))
		ImGui::TextWrapped("%s", text);
}
int h_ui_checkbox(const T7GhostHost *h, const char *label, int *value)
{
	if (!ui_ok(h, label) || !value)
		return 0;
	bool b = *value != 0;
	if (!ImGui::Checkbox(label, &b))
		return 0;
	*value = b ? 1 : 0;
	return 1;
}
int h_ui_slider_int(const T7GhostHost *h, const char *label, int *value, int lo, int hi)
{
	if (!ui_ok(h, label) || !value)
		return 0;
	if (lo > hi)
		std::swap(lo, hi);
	ImGui::SetNextItemWidth(ui_width());
	if (!ImGui::SliderInt(label, value, lo, hi))
		return 0;
	*value = std::clamp(*value, lo, hi);
	return 1;
}
int h_ui_slider_float(const T7GhostHost *h, const char *label, float *value, float lo, float hi)
{
	if (!ui_ok(h, label) || !value || !std::isfinite(lo) || !std::isfinite(hi))
		return 0;
	if (lo > hi)
		std::swap(lo, hi);
	ImGui::SetNextItemWidth(ui_width());
	if (!ImGui::SliderFloat(label, value, lo, hi))
		return 0;
	*value = std::clamp(*value, lo, hi);
	return 1;
}
int h_ui_button(const T7GhostHost *h, const char *label) { return ui_ok(h, label) && ImGui::Button(label) ? 1 : 0; }
int h_ui_combo(const T7GhostHost *h, const char *label, int *index, const char *const *items, int count)
{
	if (!ui_ok(h, label) || !index || !items || count <= 0 || count > 1000)
		return 0;
	for (int i = 0; i < count; ++i)
		if (!items[i])
			return 0;
	const int cur = std::clamp(*index, 0, count - 1);
	int changed = 0;
	ImGui::SetNextItemWidth(ui_width());
	if (ImGui::BeginCombo(label, items[cur]))
	{
		for (int i = 0; i < count; ++i)
		{
			ImGui::PushID(i);
			if (ImGui::Selectable(items[i], i == cur) && i != *index)
				*index = i, changed = 1;
			ImGui::PopID();
		}
		ImGui::EndCombo();
	}
	return changed;
}

// ---- interface 2: the bodies, the camera, drawing (see the top)
namespace body {
struct Side { T7GhostHurt hurt[T7GHOST_HURT_COUNT]; int nseg; float seg[2][6]; bool touch[2]; };
struct Snap { uint32_t frame; ULONGLONG at; bool cam; float view[13]; Side s[2]; };
constexpr int kRing = 32;
std::mutex mx;
Snap ring[kRing];            // (mx)
int head = -1;               // the newest (mx)
std::atomic<bool> g_want{ false };   // a plugin with an overlay callback is running
std::atomic<int> g_delay{ 0 };       // dev: the overlay's snapshot is this many frames older than the newest
std::atomic<bool> g_mirror{ false }; // dev: screen x the other way round (the axes' handedness is not measured)
std::atomic<float> g_w{ 0 }, g_h{ 0 }; // the screen, as of the last Present with an overlay
float pend[2][2][6];          // attack_seen -> body_update (game thread only)
int pend_n[2];
thread_local ImDrawList *t_dl = nullptr; // inside an overlay callback
thread_local uint32_t t_frame = 0;      // inside an overlay callback: the snapshot the picture shows (0 = newest)
int g_n_hook = 0, g_n_788 = 0, g_n_frames = 0; // dev statistics (game thread)

// a segment through an upright cylinder? (sampled + the closest point across; close to the game's test 0x6DB050)
bool seg_touches(const float *s, const T7GhostHurt &h)
{
	auto inside = [&](float t) {
		const float x = s[0] + (s[3] - s[0]) * t, y = s[1] + (s[4] - s[1]) * t, z = s[2] + (s[5] - s[2]) * t;
		const float dx = x - h.x, dz = z - h.z;
		return dx * dx + dz * dz <= h.radius * h.radius && std::fabs(y - h.y) <= h.half_height;
	};
	for (int i = 0; i <= 16; ++i)
		if (inside(i / 16.0f))
			return true;
	const float ex = s[3] - s[0], ez = s[5] - s[2], l2 = ex * ex + ez * ez;
	return l2 > 1.0f && inside(std::clamp(((h.x - s[0]) * ex + (h.z - s[2]) * ez) / l2, 0.0f, 1.0f));
}

// the snapshot for this call (mx held): inside an overlay the one the picture shows, else the newest; nullptr = none
const Snap *pick()
{
	if (head < 0)
		return nullptr;
	if (t_frame)
		for (const Snap &s : ring)
			if (s.at && s.frame == t_frame)
				return &s;
	return &ring[head];
}
bool fresh(const Snap *s) { return s && s->at && GetTickCount64() - s->at < 300; }

bool project(const float *v, const float *p, float *out)
{
	const float W = g_w.load(), H = g_h.load();
	if (W < 16 || H < 16)
		return false;
	auto sub = [](const float *a, const float *b, float *o) { o[0] = a[0] - b[0], o[1] = a[1] - b[1], o[2] = a[2] - b[2]; };
	auto dot = [](const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
	auto cross = [](const float *a, const float *b, float *o) { o[0] = a[1] * b[2] - a[2] * b[1], o[1] = a[2] * b[0] - a[0] * b[2], o[2] = a[0] * b[1] - a[1] * b[0]; };
	auto norm = [&](float *a) { const float l = std::sqrt(dot(a, a)); if (l < 1e-6f) return false; a[0] /= l, a[1] /= l, a[2] /= l; return true; };
	float f[3], r[3], u[3], d[3];
	sub(v + 4, v, f); // eye +0, look-at +0x10, up +0x20, fov +0x30
	if (!norm(f))
		return false;
	cross(f, v + 8, r);
	if (!norm(r))
		return false;
	cross(r, f, u);
	if (g_mirror.load())
		r[0] = -r[0], r[1] = -r[1], r[2] = -r[2];
	sub(p, v, d);
	const float z = dot(d, f), fov = v[12];
	if (z < 10.0f || !(fov > 1.0f && fov < 170.0f))
		return false;
	const float focal = W * 0.5f / std::tan(fov * 3.14159265f / 360.0f);
	out[0] = W * 0.5f + dot(d, r) / z * focal;
	out[1] = H * 0.5f - dot(d, u) / z * focal;
	out[2] = focal / z;
	return std::isfinite(out[0]) && std::isfinite(out[1]);
}
} // namespace body

int h_get_bodies(const T7GhostHost *h, T7GhostBodies *out)
{
	if (!out || out->size < 12 || !plugin_of(h))
		return 0;
	const uint32_t theirs = out->size, size = (std::min)(theirs, uint32_t(sizeof(T7GhostBodies)));
	T7GhostBodies b{};
	if (!csf::online_now())
	{
		std::lock_guard lk(body::mx);
		const body::Snap *s = body::pick();
		if (body::fresh(s))
		{
			b.valid = 1, b.frame = s->frame;
			for (int i = 0; i < 2; ++i)
			{
				b.p[i].hurt_count = T7GHOST_HURT_COUNT;
				memcpy(b.p[i].hurt, s->s[i].hurt, sizeof s->s[i].hurt);
			}
			for (int age = 0; age < 16; ++age) // newest first
				for (const body::Snap &o : body::ring)
					if (o.at && o.frame == s->frame - uint32_t(age) && o.at + 1000 > s->at && o.at < s->at + 1000) // (not an older fight's)
						for (int i = 0; i < 2; ++i)
							for (int k = 0; k < o.s[i].nseg && b.p[i].attack_count < 8; ++k)
							{
								T7GhostAttack &a = b.p[i].attack[b.p[i].attack_count++];
								memcpy(a.a, o.s[i].seg[k], 12), memcpy(a.b, o.s[i].seg[k] + 3, 12);
								a.age = age, a.touching = o.s[i].touch[k];
							}
		}
	}
	memset(out, 0, theirs);
	memcpy(out, &b, size);
	out->size = theirs;
	return b.valid;
}
int h_world_to_screen(const T7GhostHost *h, const float xyz[3], float out[3])
{
	if (!xyz || !out || !plugin_of(h))
		return 0;
	float v[13];
	{
		std::lock_guard lk(body::mx);
		const body::Snap *s = body::pick();
		if (!body::fresh(s) || !s->cam)
			return 0;
		memcpy(v, s->view, sizeof v);
	}
	float o[3];
	if (!body::project(v, xyz, o))
		return 0;
	out[0] = o[0], out[1] = o[1], out[2] = o[2];
	return 1;
}
void h_screen_size(const T7GhostHost *h, float *w, float *hh)
{
	(void)h;
	if (w)
		*w = body::g_w.load();
	if (hh)
		*hh = body::g_h.load();
}
bool draw_ok(const T7GhostHost *h) { return body::t_dl && plugin_of(h); }
bool fin(std::initializer_list<float> l)
{
	for (float f : l)
		if (!std::isfinite(f) || std::fabs(f) > 1e6f)
			return false;
	return true;
}
void h_draw_line(const T7GhostHost *h, float x1, float y1, float x2, float y2, uint32_t rgba, float th)
{
	if (draw_ok(h) && fin({ x1, y1, x2, y2, th }))
		body::t_dl->AddLine(ImVec2(x1, y1), ImVec2(x2, y2), rgba, std::clamp(th, 0.5f, 100.0f));
}
void h_draw_circle(const T7GhostHost *h, float x, float y, float r, uint32_t rgba, float th)
{
	if (!draw_ok(h) || !fin({ x, y, r, th }) || r <= 0)
		return;
	r = (std::min)(r, 5000.0f);
	if (th > 0)
		body::t_dl->AddCircle(ImVec2(x, y), r, rgba, 0, (std::min)(th, 100.0f));
	else
		body::t_dl->AddCircleFilled(ImVec2(x, y), r, rgba, 0);
}
void h_draw_text(const T7GhostHost *h, float x, float y, const char *text, uint32_t rgba, float px)
{
	if (draw_ok(h) && text && fin({ x, y, px }))
		body::t_dl->AddText(ImGui::GetFont(), std::clamp(px, 6.0f, 200.0f), ImVec2(x, y), rgba, text);
}

// ---- calls into a plugin, with a fault caught (no C++ objects in these two: SEH)
using PluginInitFn = int (*)(const T7GhostHost *, T7GhostAddon *);
int seh_init(PluginInitFn f, const T7GhostHost *h, T7GhostAddon *a, DWORD *code)
{
	__try
	{
		return f(h, a) ? 1 : 0;
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		*code = GetExceptionCode();
		return -1;
	}
}
bool seh_call(void (*f)(void *), void *user)
{
	__try
	{
		f(user);
		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return false;
	}
}

// ---------------------------------------------------------------- 5.5: the callbacks outside F1
// may this plugin be called now? (`online`: -1 = not asked yet)
bool callable(Plugin *p, int &online)
{
	if (!p->ready.load() || p->dead.load() || !p->ticked.load())
		return false;
	if (online < 0)
		online = csf::online_now() ? 1 : 0;
	return !online || p->screen_only;
}
void call_fault(Plugin *p, const char *where)
{
	p->dead = true;
	logf("addons: the plugin of \"%s\" CRASHED in its %s callback - not called again this game start", p->name.c_str(), where);
	std::lock_guard lk(g_mx);
	g_plugin_state[p->file] = kPlCallFault;
	refresh_plugins();
}

// the game's attack test (secret_boss.hpp pts::test_hook, the game thread): the segments it tests for this attacker
void attack_seen(uintptr_t f)
{
	if (!body::g_want.load(std::memory_order_relaxed))
		return;
	const uintptr_t base = t7::exe_base();
	const int side = f == base + t7::kLiveP1 ? 0 : f == base + t7::kLiveP2 ? 1 : -1;
	uint8_t ns = 0;
	if (side < 0 || !t7::rd(f + 0x788, ns) || !ns)
		return;
	int n = 0;
	for (int s = 0; s < ns && s < 2; ++s)
	{
		float r[8]; // +0x00 point B, +0x10 point A
		if (!t7::safe_copy(r, f + 0xE50 + 0x30 * s, sizeof r))
			continue;
		float *o = body::pend[side][n];
		o[0] = r[4], o[1] = r[5], o[2] = r[6], o[3] = r[0], o[4] = r[1], o[5] = r[2];
		bool ok = true;
		for (int k = 0; k < 6; ++k)
			ok = ok && std::isfinite(o[k]) && std::fabs(o[k]) < 1e6f;
		n += ok;
	}
	body::pend_n[side] = n;
}

// the game thread, at the start of a fight frame: the last frame's camera, hurt areas and attacks -> the ring
void body_update(uint32_t frame)
{
	const uintptr_t base = t7::exe_base();
	body::Snap s{};
	s.frame = frame, s.at = GetTickCount64();
	s.cam = t7::safe_copy(s.view, base + 0x34DE4F0, sizeof s.view);
	for (float &x : s.view)
		s.cam = s.cam && std::isfinite(x);
	for (int i = 0; i < 2; ++i)
	{
		const uintptr_t p = base + (i ? t7::kLiveP2 : t7::kLiveP1);
		for (int k = 0; k < T7GHOST_HURT_COUNT; ++k)
		{
			float r[8]; // centre x y z w, half-height, radius^2, radius
			T7GhostHurt &hu = s.s[i].hurt[k];
			if (t7::safe_copy(r, p + 0xF10 + 0x20 * k, sizeof r) && fin({ r[0], r[1], r[2], r[4], r[6] }))
				hu = { r[0], r[1], r[2], (std::max)(r[6], 0.0f), (std::max)(r[4], 0.0f) };
		}
		s.s[i].nseg = body::pend_n[i];
		memcpy(s.s[i].seg, body::pend[i], sizeof s.s[i].seg);
		uint8_t b788 = 0;
		t7::rd(p + 0x788, b788);
		body::g_n_hook += s.s[i].nseg > 0, body::g_n_788 += b788 != 0 && s.s[i].nseg == 0;
		body::pend_n[i] = 0;
	}
	for (int i = 0; i < 2; ++i)
		for (int k = 0; k < s.s[i].nseg; ++k)
			for (const T7GhostHurt &hu : s.s[1 - i].hurt)
				s.s[i].touch[k] = s.s[i].touch[k] || body::seg_touches(s.s[i].seg[k], hu);
	++body::g_n_frames;
#ifndef T7_PUBLIC
	if (body::g_n_frames % 3600 == 1) // dev: once a minute of fight
		logf("addons: bodies frame %u: attack frames from the test hook %d, +0x788 set without them %d (of %d); cam %s eye %.0f %.0f %.0f fov %.1f",
			frame, body::g_n_hook, body::g_n_788, body::g_n_frames, s.cam ? "ok" : "MISSING", s.view[0], s.view[1], s.view[2], s.view[12]);
#endif
	std::lock_guard lk(body::mx);
	if (body::head < 0 || body::ring[body::head].frame != frame) // the same frame twice: replaced
		body::head = (body::head + 1) % body::kRing;
	body::ring[body::head] = s;
}

// the game thread, once per fight frame (main.cpp decode hook, player 1)
void game_frame()
{
	const int n = g_nplugins.load(std::memory_order_acquire);
	if (!n)
		return; // no plugin loaded: nothing is read
	fight_update();
	if (body::g_want.load(std::memory_order_relaxed) && !csf::online_now())
	{
		uint32_t frame = 0;
		int in = 0;
		{
			std::lock_guard lk(g_fight_mx);
			frame = g_fight.frame, in = g_fight.in_fight;
		}
		if (in)
			body_update(frame);
	}
	static LARGE_INTEGER freq{};
	if (!freq.QuadPart)
		QueryPerformanceFrequency(&freq);
	int online = -1;
	for (int i = 0; i < n; ++i)
	{
		Plugin *p = g_plugins[i];
		if (!p->addon.game_frame || !callable(p, online))
			continue;
		LARGE_INTEGER t0, t1;
		QueryPerformanceCounter(&t0);
		const bool ok = seh_call(p->addon.game_frame, p->addon.user);
		QueryPerformanceCounter(&t1);
		if (!ok)
		{
			call_fault(p, "game-frame");
			continue;
		}
		const double ms = double(t1.QuadPart - t0.QuadPart) * 1000.0 / double(freq.QuadPart);
		if (ms > 2.0 && (++p->slow == 1 || p->slow % 600 == 0))
			logf("addons: the plugin of \"%s\" took %.1f ms in its game-frame callback (%d slow frame(s) so far) - it slows the game", p->name.c_str(), ms, p->slow);
	}
}

// the worker thread (overlay_tick): the tick callbacks, ~30 times a second
void plugins_tick()
{
	static ULONGLONG next = 0;
	const ULONGLONG now = GetTickCount64();
	if (now < next)
		return;
	next = now + 33;
	const int n = g_nplugins.load(std::memory_order_acquire);
	int online = -1;
	for (int i = 0; i < n; ++i)
	{
		Plugin *p = g_plugins[i];
		if (p->addon.tick && callable(p, online) && !seh_call(p->addon.tick, p->addon.user))
			call_fault(p, "tick");
	}
}

// the render thread (overlay.hpp, every Present): does a plugin want to draw on the screen now?
bool overlay_wanted()
{
	if (!body::g_want.load(std::memory_order_relaxed))
		return false;
	const int n = g_nplugins.load(std::memory_order_acquire);
	int online = -1;
	for (int i = 0; i < n; ++i)
		if (g_plugins[i]->addon.overlay && callable(g_plugins[i], online))
			return true;
	return false;
}
// the render thread, inside the overlay's ImGui frame: the overlay callbacks draw into dl
void draw_overlays(ImDrawList *dl, ImVec2 ds)
{
	body::g_w = ds.x, body::g_h = ds.y;
	uint32_t frame = 0;
	{
		std::lock_guard lk(body::mx);
		if (body::head >= 0)
		{
			const int d = std::clamp(body::g_delay.load(), 0, 8);
			const body::Snap &s = body::ring[(body::head - d + body::kRing) % body::kRing];
			frame = s.at ? s.frame : body::ring[body::head].frame;
		}
	}
	const int n = g_nplugins.load(std::memory_order_acquire);
	int online = -1;
	body::t_dl = dl, body::t_frame = frame;
	for (int i = 0; i < n; ++i)
	{
		Plugin *p = g_plugins[i];
		if (p->addon.overlay && callable(p, online) && !seh_call(p->addon.overlay, p->addon.user))
			call_fault(p, "overlay");
	}
	body::t_dl = nullptr, body::t_frame = 0;
#ifndef T7_PUBLIC
	// dev (2026-12-24): where both waists land on the screen, every 10 s - for the left / right check without the author
	static ULONGLONG diag = 0;
	if (frame && GetTickCount64() - diag > 10000)
	{
		float v[13], w[2][3] = {}, o[2][3] = {};
		bool ok[2] = {}, cam = false;
		{
			std::lock_guard lk(body::mx);
			const body::Snap *s = nullptr;
			for (const body::Snap &x : body::ring)
				if (x.at && x.frame == frame)
					s = &x;
			if (s && body::fresh(s) && s->cam)
			{
				cam = true;
				memcpy(v, s->view, sizeof v);
				for (int i = 0; i < 2; ++i)
					w[i][0] = s->s[i].hurt[T7GHOST_HURT_WAIST].x, w[i][1] = s->s[i].hurt[T7GHOST_HURT_WAIST].y, w[i][2] = s->s[i].hurt[T7GHOST_HURT_WAIST].z;
			}
		}
		if (cam)
		{
			diag = GetTickCount64();
			for (int i = 0; i < 2; ++i)
				ok[i] = body::project(v, w[i], o[i]);
			logf("addons: overlay frame %u screen %.0fx%.0f, eye %.0f %.0f %.0f look %.0f %.0f %.0f fov %.1f | P1 waist %.0f %.0f %.0f -> %s %.0f %.0f (%.3f px/mm) | "
				 "P2 waist %.0f %.0f %.0f -> %s %.0f %.0f (%.3f px/mm)", frame, ds.x, ds.y, v[0], v[1], v[2], v[4], v[5], v[6], v[12],
				w[0][0], w[0][1], w[0][2], ok[0] ? "ok" : "OFF", o[0][0], o[0][1], o[0][2], w[1][0], w[1][1], w[1][2], ok[1] ? "ok" : "OFF", o[1][0], o[1][1], o[1][2]);
		}
	}
#endif
}

// ---------------------------------------------------------------- loading (the scan's thread, once per game start)
void load_plugins()
{
	static bool done = false;
	if (done)
		return;
	done = true;
	struct Todo { std::wstring path, key, section; std::string name, file; bool screen_only; };
	std::vector<Todo> todo;
	{
		std::lock_guard lk(g_mx);
		for (const Addon &a : g_list)
		{
			if (!in_use(a))
				continue;
			const auto so = a.extra.find("screen_only");
			const std::string sv = so == a.extra.end() ? std::string() : addc::lower(so->second);
			const bool screen_only = sv == "yes" || sv == "1" || sv == "true" || sv == "on";
			for (const std::wstring &p : a.plugins)
			{
				const std::wstring fn = p.substr(p.find_last_of(L"\\/") + 1);
				const bool several = a.plugins.size() > 1;
				todo.push_back({ p, a.key, several ? a.key + L"/" + addc::ini_key(fn) : a.key, several ? a.name + "/" + csf::narrow(fn) : a.name,
					pak_key(p), screen_only });
			}
		}
	}
	for (const Todo &t : todo)
	{
		int state = kPlNone;
		DWORD err = 0;
		const int n = g_nplugins.load();
		const std::string fn = csf::narrow(t.path.substr(t.path.find_last_of(L"\\/") + 1));
		if (n >= kMaxPlugins)
			state = kPlTooMany, logf("addons: more than %d plugins - %s is not loaded", kMaxPlugins, fn.c_str());
		else
		{
			logf("addons: loading the plugin %s of \"%s\"%s", fn.c_str(), t.name.c_str(), t.screen_only ? " (screen-only)" : "");
			marker_write(t.key, fn);
			const HMODULE mod = LoadLibraryExW(t.path.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH); // its own folder first, for its helper DLLs
			const PluginInitFn init = mod ? reinterpret_cast<PluginInitFn>(GetProcAddress(mod, kPluginInit)) : nullptr;
			if (!init)
			{
				err = GetLastError(), state = kPlNoLoad;
				marker_clear();
				logf("addons: %s could not be loaded (Windows error %lu)", fn.c_str(), err);
			}
			else
			{
				auto *p = new Plugin();
				p->key = t.key, p->name = t.name, p->section = t.section, p->file = t.file, p->screen_only = t.screen_only;
				p->host.api = T7GHOST_ADDON_API, p->host.size = sizeof(T7GhostHost), p->host.mod_version = "2.0";
				p->host.log = &h_log;
				p->host.get_int = &h_get_int, p->host.set_int = &h_set_int, p->host.get_float = &h_get_float, p->host.set_float = &h_set_float;
				p->host.get_text = &h_get_text, p->host.set_text = &h_set_text;
				p->host.ui_text = &h_ui_text, p->host.ui_checkbox = &h_ui_checkbox, p->host.ui_slider_int = &h_ui_slider_int;
				p->host.ui_slider_float = &h_ui_slider_float, p->host.ui_button = &h_ui_button, p->host.ui_combo = &h_ui_combo;
				p->host.get_fight = &h_get_fight;
				p->host.get_bodies = &h_get_bodies, p->host.world_to_screen = &h_world_to_screen, p->host.screen_size = &h_screen_size; // interface 2
				p->host.draw_line = &h_draw_line, p->host.draw_circle = &h_draw_circle, p->host.draw_text = &h_draw_text;
				p->addon.api = T7GHOST_ADDON_API, p->addon.size = sizeof(T7GhostAddon);
				g_plugins[n] = p;
				g_nplugins.store(n + 1, std::memory_order_release); // known before its init runs: it may log and read settings there
				const int r = seh_init(init, &p->host, &p->addon, &err);
				marker_clear();
				if (r < 0)
				{
					p->dead = true, state = kPlFault;
					switch_off_ini(t.key, L"fault");
					logf("addons: the plugin %s CRASHED while starting (exception %08lX) - its add-on is switched off; it stays in memory, never called", fn.c_str(), err);
				}
				else if (r == 0)
					p->dead = true, state = kPlRefused, logf("addons: the plugin %s said it cannot run - not used", fn.c_str());
				else if (p->addon.api > T7GHOST_ADDON_API)
					p->dead = true, state = kPlNewer, logf("addons: the plugin %s wants interface %u, ours is %u - not used", fn.c_str(), p->addon.api, unsigned(T7GHOST_ADDON_API));
				else
				{
					state = kPlRunning;
					if (p->addon.api < 2)
						p->addon.overlay = nullptr; // an interface-1 plugin cannot have set it (the field was zeroed); kept safe anyway
					p->ready = true;
					if (p->addon.overlay)
						body::g_want = true;
					logf("addons: the plugin %s is running (interface %u%s%s%s%s)", fn.c_str(), p->addon.api, p->addon.draw ? ", F1 section" : "",
						p->addon.game_frame ? ", game-frame callback" : "", p->addon.tick ? ", tick callback" : "", p->addon.overlay ? ", screen overlay" : "");
				}
			}
		}
		std::lock_guard lk(g_mx);
		g_plugin_state[t.file] = state, g_plugin_err[t.file] = err;
		if (state == kPlFault)
			for (Addon &a : g_list)
				if (a.key == t.key)
					a.enabled = false, a.off_reason = L"fault";
	}
	std::vector<std::wstring> running; // 5.7: for the "did not close normally" note of the next start
	for (int i = 0; i < g_nplugins.load(); ++i)
		if (g_plugins[i]->ready.load() && std::find(running.begin(), running.end(), g_plugins[i]->key) == running.end())
			running.push_back(g_plugins[i]->key);
	// without the watch a normal quit would look like a crash at the next start: then no file at all
	running_write(!running.empty() && exit_watch() ? running : std::vector<std::wstring>());
	std::lock_guard lk(g_mx);
	g_plugins_pass = true;
	refresh_plugins();
}

// ---------------------------------------------------------------- F1 (the render thread; g_mx NOT held)
// the settings of an add-on's plugins, inside its entry of F1 > Add-Ons > Plugins
void draw_plugins(const std::wstring &key, bool enabled)
{
	if (!enabled)
		return; // switched off: no longer called
	const int n = g_nplugins.load(std::memory_order_acquire);
	int online = -1;
	for (int i = 0; i < n; ++i)
	{
		Plugin *p = g_plugins[i];
		if (p->key != key || !p->ready.load() || p->dead.load() || !p->addon.draw)
			continue;
		if (online < 0)
			online = csf::online_now() ? 1 : 0;
		if (online && !p->screen_only)
		{
			ImGui::TextDisabled("Its settings are hidden while you are online (the plugin is not marked screen-only).");
			continue;
		}
		ImGui::PushID(i);
		ImGui::Indent();
		t_drawing = true;
		const bool ok = seh_call(p->addon.draw, p->addon.user);
		t_drawing = false;
		ImGui::Unindent();
		ImGui::PopID();
		if (!ok)
		{
			p->dead = true;
			logf("addons: the plugin of \"%s\" CRASHED while showing its settings - not called again this game start", p->name.c_str());
			std::lock_guard lk(g_mx);
			g_plugin_state[p->file] = kPlDrawFault;
			refresh_plugins();
		}
	}
}
#else
void load_plugins() {}
void sync_plugins() {}
void attack_seen(uintptr_t) {}
#endif
