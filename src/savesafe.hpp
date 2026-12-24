// v2.0 (2026-12-14, after the save overwrite incident of 2026-12-13 - author: build safeguards 1-4, backups in both
// builds): the save guard. BOTH builds.
//
// The game reads and writes every save file through one routine each (the research notes 9.5):
//   read  0x3D8500(handle, ctx, buffer, size, name, flag) - profile (global1, 0x3E0A0), customize1/2 (0x2653BD0), replays
//   write 0x3D8650(same)                                   - returns 0 = done, 1-3 = error
// The files are read when the title screen is left. A save request before that (the game's own 0x2B0000 has no
// "was it read" check) writes the never-loaded default over the player's file - what happened on 2026-12-13.
//  1. The write hook refuses (returns "done", writes nothing, logs) a write of a file whose read has not finished in
//     this session. A read that finds no file (a new account) counts as finished, so new saves still work.
//  2. ready() = the profile was read (or, when the hooks could not be placed, the main menu was seen): the mod's
//     rewards / notices / prize payment / dev previews wait for it (notices.hpp, norewards.hpp, mode_secret_result.hpp,
//     unlocks.hpp).
//  3. Backups: right after the game has read a file, a copy goes to t7ghost\save_backups\<account>\ on a worker
//     thread (only when it changed since the newest copy; global1: the last 10, customize1 / customize2: the last 2;
//     replays: none). A write of that file waits for its backup (at most 15 s). Nothing in the game's save folder is
//     ever changed by the mod; the copies are named <file>_<when the copy was made>_<hash>.sav (sorted = made order,
//     so a save put back from an old copy is not rotated out first) and keep the file's own "Date modified".
//     During play (author 2026-12-14): the first profile save the game finishes once 20 minutes (fixed) have passed
//     since the profile's last copy of any kind (the session's read counts as the start copy) is copied too, into
//     <account>\during_play\ (the last 5, apart from the 10 start copies; only when changed, only at the full size,
//     the copy checked against the file). Customizations and replays: no copies during play.
// Log prefix "save guard:". The account folder's name is never logged.
#pragma once

namespace savesafe {

constexpr uintptr_t kRead = 0x3D8500, kWrite = 0x3D8650;
constexpr uint32_t kProfileSize = 0x3E0A0;
using IoFn = uint8_t(__fastcall *)(uintptr_t handle, uintptr_t ctx, uintptr_t buf, uint64_t size, const char *name, uint8_t flag);
IoFn g_read_orig = nullptr, g_write_orig = nullptr;
void (*g_before_write)(uintptr_t buf, uint64_t size) = nullptr; // a last look at the data (skins.hpp); only when it is really written

std::atomic<bool> g_hooks_on{ false };     // both hooks placed
std::atomic<bool> g_profile_read{ false }; // the profile's read finished this session
std::atomic<bool> g_menu_seen{ false };    // the main menu ran (fallback for ready() without the hooks)
std::atomic<int> g_reads{ 0 }, g_writes{ 0 }, g_blocked{ 0 }, g_backups{ 0 }, g_backup_fail{ 0 };
// F1 > Debug Settings > "Enable Save Backups" (author 2026-12-14; [saves] backups, default 1, both builds). Off = no
// copies are made; the write block (1) stays on either way.
std::atomic<bool> g_backups_on{ true };
constexpr ULONGLONG kPlayMs = 20ull * 60 * 1000; // during play: 20 minutes since the profile's last copy (fixed)
constexpr int kKeepStart = 10, kKeepPlay = 5, kKeepCustomize = 2;
ULONGLONG(WINAPI *g_now)() = GetTickCount64;    // (the offline test sets its own clock)

// 2. the game's save data is loaded: the mod may grant / notify / ask for a save
bool ready() { return g_hooks_on.load() ? g_profile_read.load() : g_menu_seen.load(); }

// per file (by the name the game passes): 1 = read, backup pending; 2 = read, backup done / skipped / failed
std::mutex g_mx;
std::map<std::string, int> g_state;
std::map<std::wstring, uint64_t> g_last_hash; // per file (its own name): the content of its newest copy, either kind
std::atomic<ULONGLONG> g_play_t{ 0 };         // the profile's last copy (or the session's read); 0 = not started

// a readable, printable name (at most 63 characters) or the size as a stand-in
std::string key_of(const char *name, uint64_t size)
{
	char buf[64] = {};
	if (name && t7::safe_copy(buf, uintptr_t(name), sizeof buf - 1))
	{
		size_t n = 0;
		while (n < sizeof buf - 1 && buf[n] >= 0x20 && buf[n] < 0x7F)
			++n;
		if (n > 0 && (n == sizeof buf - 1 || buf[n] == 0))
			return std::string(buf, n);
	}
	char s[32];
	sprintf_s(s, "size_%llX", (unsigned long long)(size & 0xFFFFFFFF));
	return s;
}

// ---- 3. backups
std::wstring g_save_dir, g_backup_dir; // the game's account folder / ours (both with a trailing backslash); "" = none
bool g_dirs_tried = false;

std::wstring account_folder_name()
{
	// the game builds the folder as SaveGames\TEKKEN7\<account id> ("/%d", 0x3D8E00); the account id = the low 32 bits
	// of the Steam ID (the game's own steam_api64.dll, as tourney_avatars.hpp)
	if (const HMODULE m = GetModuleHandleW(L"steam_api64.dll"))
	{
		auto user = reinterpret_cast<void *(*)()>(GetProcAddress(m, "SteamUser"));
		auto id = reinterpret_cast<uint64_t (*)(void *)>(GetProcAddress(m, "SteamAPI_ISteamUser_GetSteamID"));
		if (void *u = user ? user() : nullptr; u && id)
			if (const uint64_t sid = id(u))
				return std::to_wstring(int32_t(uint32_t(sid & 0xFFFFFFFF)));
	}
	return {};
}
// game thread, at the first finished read: find the folders (no log line names the account)
void find_dirs()
{
	if (g_dirs_tried)
		return;
	g_dirs_tried = true;
	wchar_t la[MAX_PATH] = {};
	if (!GetEnvironmentVariableW(L"LOCALAPPDATA", la, MAX_PATH))
		return logf("save guard: no LOCALAPPDATA - no backups this session");
	const std::wstring root = std::wstring(la) + L"\\TekkenGame\\Saved\\SaveGames\\TEKKEN7\\";
	std::wstring acc = account_folder_name();
	if (acc.empty() || GetFileAttributesW((root + acc).c_str()) == INVALID_FILE_ATTRIBUTES)
	{
		// no Steam answer: only when there is exactly one account folder can it be told apart
		std::vector<std::wstring> dirs;
		WIN32_FIND_DATAW fd;
		const HANDLE h = FindFirstFileW((root + L"*").c_str(), &fd);
		if (h != INVALID_HANDLE_VALUE)
		{
			do
				if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && fd.cFileName[0] != L'.')
					dirs.push_back(fd.cFileName);
			while (FindNextFileW(h, &fd));
			FindClose(h);
		}
		if (dirs.size() != 1)
			return logf("save guard: the account's save folder could not be told apart (%zu folder(s)) - no backups this session", dirs.size());
		acc = dirs[0];
	}
	g_save_dir = root + acc + L"\\";
	CreateDirectoryW((g_dir + L"save_backups").c_str(), nullptr);
	g_backup_dir = g_dir + L"save_backups\\" + acc + L"\\";
	CreateDirectoryW(g_backup_dir.c_str(), nullptr);
	CreateDirectoryW((g_backup_dir + L"during_play").c_str(), nullptr);
	static const char kReadme[] =
		"T7 Single Player Expansion - copies of your Tekken 7 save files\r\n"
		"=================================================\r\n"
		"Every time you start the game, the mod copies your save files here, right after the game has read them\r\n"
		"and before anything can write them: one folder per Steam account (the folder name is the same as the\r\n"
		"game's own save folder). A new copy is made only when the file changed.\r\n"
		"  global1_<date>_<time>_<code>.sav      your profile (unlocks, fight money, rank, options) - the last 10\r\n"
		"  customize1_... / customize2_...       your character customizations - the last 2 of each\r\n"
		"  during_play\\global1_...              your profile while you play: once 20 minutes have passed since its\r\n"
		"                                        last copy, the next time the game saves it - the last 5\r\n"
		"The name's date and time = when the copy was made; the file's \"Date modified\" = when the game wrote it.\r\n"
		"F1 > Debug Settings > Enable Save Backups turns the copies off and on.\r\n\r\n"
		"To put a copy back:\r\n"
		"  1. Close Tekken 7. In Steam, turn Steam Cloud off for Tekken 7 (Properties > General) so the cloud copy\r\n"
		"     does not replace yours.\r\n"
		"  2. Open %LOCALAPPDATA%\\TekkenGame\\Saved\\SaveGames\\TEKKEN7\\<the same folder name>\\ and keep a copy of\r\n"
		"     the file you are replacing.\r\n"
		"  3. Copy the backup there and rename it to global1.sav (or customize1.sav / customize2.sav).\r\n"
		"  4. Start the game. When everything is right, turn Steam Cloud back on.\r\n";
	const std::wstring readme = g_dir + L"save_backups\\README.txt";
	std::string have;
	if (FILE *f = _wfopen(readme.c_str(), L"rb"))
	{
		char b[4096];
		for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;)
			have.append(b, n);
		fclose(f);
	}
	if (have != kReadme) // written once, and again when this text changes
		if (FILE *f = _wfopen(readme.c_str(), L"wb"))
			fputs(kReadme, f), fclose(f);
	logf("save guard: backups go to t7ghost\\save_backups (one folder per account)");
}

uint64_t file_hash(const std::wstring &path, bool &ok)
{
	ok = false;
	FILE *f = _wfopen(path.c_str(), L"rb");
	if (!f)
		return 0;
	std::vector<uint8_t> buf(1 << 20);
	uint64_t h = 0xCBF29CE484222325ull;
	size_t n;
	while ((n = fread(buf.data(), 1, buf.size(), f)) > 0)
	{
		size_t i = 0;
		for (; i + 8 <= n; i += 8)
		{
			uint64_t w;
			memcpy(&w, buf.data() + i, 8);
			h = (h ^ w) * 0x100000001B3ull, h ^= h >> 29;
		}
		for (; i < n; ++i)
			h = (h ^ buf[i]) * 0x100000001B3ull;
	}
	ok = !ferror(f);
	fclose(f);
	return h;
}

// worker thread: copy the file the game read when it differs from the newest copy, then keep the newest `keep`.
// The game asks for "global" / "customize" / "customize2" and the files are global1.sav / customize1.sav /
// customize2.sav (seen live 2026-12-14): <name>.sav first, then <name>1.sav; the copies use the file's own name.
// sub = "" (the start copies) or "during_play\\" (also skipped when equal to the newest copy of either kind; only at
// the full file size `want_size`). Returns 1 = copied, 0 = no copy needed / possible, -1 = failed.
int backup_one(const std::wstring &name_read, int keep, const std::wstring &sub = L"", uint64_t want_size = 0)
{
	const bool play = !sub.empty();
	const wchar_t *kind = play ? L" (during play)" : L"";
	std::wstring stem = name_read;
	WIN32_FILE_ATTRIBUTE_DATA a;
	if (!GetFileAttributesExW((g_save_dir + stem + L".sav").c_str(), GetFileExInfoStandard, &a))
	{
		stem = name_read + L"1";
		if (!GetFileAttributesExW((g_save_dir + stem + L".sav").c_str(), GetFileExInfoStandard, &a))
			return logf("save guard: %ls.sav / %ls1.sav not in the save folder (a new account?) - no copy%ls", name_read.c_str(),
				       name_read.c_str(), kind),
			       0;
	}
	const std::wstring src = g_save_dir + stem + L".sav", dir = g_backup_dir + sub;
	const uint64_t fsize = (uint64_t(a.nFileSizeHigh) << 32) | a.nFileSizeLow;
	if (want_size && fsize != want_size)
		return logf("save guard: %ls.sav is %llu bytes, not the full %llu - no copy%ls", stem.c_str(), fsize, want_size, kind), 0;
	bool ok = false;
	const uint64_t h = file_hash(src, ok);
	if (!ok)
		return logf("save guard: %ls.sav could not be read for its copy%ls", stem.c_str(), kind), -1;
	wchar_t hs[20];
	swprintf_s(hs, L"%016llX", (unsigned long long)h);
	if (play)
	{
		std::lock_guard lk(g_mx);
		if (auto it = g_last_hash.find(stem); it != g_last_hash.end() && it->second == h)
			return logf("save guard: %ls.sav unchanged since its newest copy - no new copy%ls", stem.c_str(), kind), 0;
	}
	// our copies of this file (of this kind), oldest first (the names sort by when they were made)
	std::vector<std::wstring> have;
	WIN32_FIND_DATAW fd;
	const HANDLE fh = FindFirstFileW((dir + stem + L"_*.sav").c_str(), &fd);
	if (fh != INVALID_HANDLE_VALUE)
	{
		do
			if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
				have.push_back(fd.cFileName);
		while (FindNextFileW(fh, &fd));
		FindClose(fh);
	}
	std::sort(have.begin(), have.end());
	if (!have.empty() && have.back().find(hs) != std::wstring::npos)
	{
		std::lock_guard lk(g_mx);
		g_last_hash[stem] = h;
		return logf("save guard: %ls.sav unchanged since its newest copy - no new copy%ls", stem.c_str(), kind), 0;
	}
	SYSTEMTIME st;
	GetLocalTime(&st);
	wchar_t name[112];
	swprintf_s(name, L"%ls_%04u-%02u-%02u_%02u%02u%02u%03u_%ls.sav", stem.c_str(), st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute,
		st.wSecond, st.wMilliseconds, hs);
	const std::wstring dst = dir + name, tmp = dst + L".part";
	if (!CopyFileW(src.c_str(), tmp.c_str(), FALSE))
	{
		const DWORD e = GetLastError();
		DeleteFileW(tmp.c_str());
		return logf("save guard: %ls.sav could NOT be copied (error %lu)%ls", stem.c_str(), e, kind), -1;
	}
	// the copy must be what was checked (a file changed in between = no copy)
	bool cok = false;
	if (file_hash(tmp, cok) != h || !cok)
	{
		DeleteFileW(tmp.c_str());
		return logf("save guard: %ls.sav changed while it was copied - copy dropped%ls", stem.c_str(), kind), -1;
	}
	if (!MoveFileExW(tmp.c_str(), dst.c_str(), MOVEFILE_REPLACE_EXISTING))
	{
		const DWORD e = GetLastError();
		DeleteFileW(tmp.c_str());
		return logf("save guard: %ls.sav could NOT be copied (error %lu)%ls", stem.c_str(), e, kind), -1;
	}
	{
		std::lock_guard lk(g_mx);
		g_last_hash[stem] = h;
	}
	have.push_back(name);
	std::sort(have.begin(), have.end());
	int removed = 0;
	while (int(have.size()) > keep)
		DeleteFileW((dir + have.front()).c_str()), have.erase(have.begin()), ++removed;
	logf("save guard: %ls.sav copied%ls (%ls%ls; %d kept, %d old one(s) removed)", stem.c_str(), kind, sub.c_str(), name,
		int(have.size()), removed);
	return 1;
}

// the profile? (by the game's name or the size)
bool is_profile(const std::string &key, uint64_t size)
{
	return (size & 0xFFFFFFFF) == kProfileSize || _strnicmp(key.c_str(), "global", 6) == 0;
}

// game thread, after a finished read: the copy (worker) - or none for files we do not keep
void after_read(const std::string &key, uint64_t size)
{
	std::wstring stem;
	int keep = 0;
	std::string low = key;
	for (char &c : low)
		c = char(tolower(uint8_t(c)));
	const bool profile = is_profile(key, size);
	if (profile)
		keep = kKeepStart, stem = low.rfind("global", 0) == 0 ? std::wstring(key.begin(), key.end()) : L"global1";
	else if (low.rfind("customize", 0) == 0)
		keep = kKeepCustomize, stem = std::wstring(key.begin(), key.end());
	if (profile)
		g_play_t = g_now(); // the during-play clock starts at the session's read (= its start copy)
	if (keep && !g_backups_on.load())
	{
		static std::atomic<bool> told{ false };
		if (!told.exchange(true))
			logf("save guard: save backups are off (F1 > Debug Settings > Enable Save Backups) - no copies made");
		keep = 0;
	}
	if (keep)
		find_dirs();
	if (!keep || g_backup_dir.empty() || stem.find_first_of(L"\\/:*?\"<>|") != std::wstring::npos)
	{
		std::lock_guard lk(g_mx);
		g_state[key] = 2;
		return;
	}
	{
		std::lock_guard lk(g_mx);
		g_state[key] = 1;
	}
	std::thread([key, stem, keep] {
		const int r = backup_one(stem, keep);
		if (r != 0)
			(r > 0 ? g_backups : g_backup_fail)++;
		std::lock_guard lk(g_mx);
		g_state[key] = 2;
	}).detach();
}

// game thread, after the game finished saving the profile: the during-play copy once 20 minutes have passed since the
// profile's last copy (the next save of it waits for this copy, as after the read)
void after_profile_save(const std::string &key)
{
	if (!g_backups_on.load() || g_backup_dir.empty())
		return;
	const ULONGLONG now = g_now();
	if (!g_play_t.load())
		g_play_t = now; // backups were off at the read: count from now
	if (now - g_play_t.load() < kPlayMs)
		return;
	std::wstring stem(key.begin(), key.end());
	if (_strnicmp(key.c_str(), "global", 6) != 0 || stem.find_first_of(L"\\/:*?\"<>|") != std::wstring::npos)
		stem = L"global1";
	{
		std::lock_guard lk(g_mx);
		if (g_state[key] != 2)
			return;
		g_state[key] = 1;
	}
	std::thread([key, stem, now] {
		const int r = backup_one(stem, kKeepPlay, L"during_play\\", uint64_t(kProfileSize) + 0x20);
		if (r != 0)
			(r > 0 ? g_backups : g_backup_fail)++;
		if (r > 0)
			g_play_t = now; // unchanged / not copied: the next save tries again
		std::lock_guard lk(g_mx);
		g_state[key] = 2;
	}).detach();
}

// ---- 1. the hooks (the game's save coroutine; it waits inside the original)
uint8_t __fastcall read_hook(uintptr_t handle, uintptr_t ctx, uintptr_t buf, uint64_t size, const char *name, uint8_t flag)
{
	const uint8_t r = g_read_orig(handle, ctx, buf, size, name, flag);
	const std::string key = key_of(name, size);
	++g_reads;
	const bool profile = (size & 0xFFFFFFFF) == kProfileSize;
	logf("save guard: the game read %s (status %u)%s", key.c_str(), unsigned(r), profile ? " - the profile: saving allowed from now" : "");
	after_read(key, size);
	if (profile)
		g_profile_read = true;
	return r;
}
uint8_t __fastcall write_hook(uintptr_t handle, uintptr_t ctx, uintptr_t buf, uint64_t size, const char *name, uint8_t flag)
{
	const std::string key = key_of(name, size);
	int st = 0;
	{
		std::lock_guard lk(g_mx);
		if (auto it = g_state.find(key); it != g_state.end())
			st = it->second;
	}
	if (st == 0)
	{
		++g_blocked;
		logf("save guard: BLOCKED a write of %s - the game has not read that file in this session, so it would replace your "
			"saved data with empty data", key.c_str());
		return 0; // "done": the caller goes on as after a save; the file on disk stays as it is
	}
	if (st == 1) // its backup is still being made: wait for it (the save coroutine waits for the write anyway)
	{
		const ULONGLONG t0 = GetTickCount64();
		while (GetTickCount64() - t0 < 15000)
		{
			{
				std::lock_guard lk(g_mx);
				if (g_state[key] == 2)
					break;
			}
			Sleep(5);
		}
		logf("save guard: a write of %s waited %llu ms for its backup", key.c_str(), GetTickCount64() - t0);
	}
	if (g_before_write)
		g_before_write(buf, size);
	++g_writes;
	const uint8_t r = g_write_orig(handle, ctx, buf, size, name, flag);
	logf("save guard: the game saved %s (status %u)", key.c_str(), unsigned(r));
	if (r == 0 && is_profile(key, size))
		after_profile_save(key);
	return r;
}

void install()
{
	g_backups_on = GetPrivateProfileIntW(L"saves", L"backups", 1, (g_dir + L"t7ghost.ini").c_str()) != 0;
	const uintptr_t base = t7::exe_base();
	// both start "mov [rsp+8],rbx; mov [rsp+10h],rsi; push rdi; sub rsp,30h; movzx eax, byte [rsp+68h]"
	static const uint8_t pro[] = { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x30,
		0x0F, 0xB6, 0x44, 0x24, 0x68 };
	void *rd = reinterpret_cast<void *>(base + kRead), *wr = reinterpret_cast<void *>(base + kWrite);
	if (coex::cmp(rd, pro, sizeof pro) != 0 || coex::cmp(wr, pro, sizeof pro) != 0)
		return logf("save guard: OFF - the game's save routines are not where this mod expects them (another game version?); "
			"rewards wait for the main menu instead");
	if (MH_CreateHook(rd, reinterpret_cast<void *>(&read_hook), reinterpret_cast<void **>(&g_read_orig)) != MH_OK ||
		MH_CreateHook(wr, reinterpret_cast<void *>(&write_hook), reinterpret_cast<void **>(&g_write_orig)) != MH_OK ||
		MH_EnableHook(rd) != MH_OK || MH_EnableHook(wr) != MH_OK)
		return logf("save guard: OFF - the hooks could not be placed; rewards wait for the main menu instead");
	g_hooks_on = true;
	logf("save guard: on - no save file is written before the game has read it");
}

} // namespace savesafe
