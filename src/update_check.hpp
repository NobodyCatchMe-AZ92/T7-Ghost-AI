// v2.0 task 5 (2026-12-24, author's design): the Update Checker.
// Once per game start, ~5 s after the mod starts, a background thread makes ONE anonymous HTTPS GET (WinHTTP, 5 s timeouts) of
// GitHub's public "latest release" of the mod's repository (drafts and pre-releases are never "latest") and compares its tag with
// the mod's own version (T7_VERSION_STR): numbers first, then the letter - 2.0a < 2.0b < 2.1a; a leading "v" is optional.
// Nothing about the player or the game is sent (a generic User-Agent; no ids, no cookies, no settings). No retries, one log line.
// F1 shows the result above the "AI waiting" / "AI ACTIVE" line (grey; Hot Pink with a "Go to the download page" button when a
// newer release exists - the GitHub repository page since v2.0c, author 2026-12-27; was TekkenMods). F1 > Debug Settings > "Check for updates" (ini [updates] check, default on): off = no request at all and
// no line. Never touches the game or online play.
#pragma once
#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")
#include <atomic>
#include <mutex>
#include <string>
#include <thread>

namespace upd {

constexpr const wchar_t *kHost = L"api.github.com";
constexpr const wchar_t *kPath = L"/repos/NobodyCatchMe-AZ92/T7-Ghost-AI/releases/latest";
constexpr const wchar_t *kAgent = L"T7-Ghost-AI-update-check";
constexpr const wchar_t *kModPage = L"https://github.com/NobodyCatchMe-AZ92/T7-Ghost-AI";

enum State { kIdle, kChecking, kLatest, kNewer, kOffline, kCannot };
std::atomic<int> g_state{ kIdle };
std::atomic<bool> g_enabled{ true };
std::mutex g_mx;
std::string g_latest; // the newer release's tag as GitHub shows it (kNewer)
#ifndef T7_PUBLIC
std::atomic<bool> g_dev_newer{ false }; // dev F1 "Show the update button (test)": as if a newer release existed (2026-12-27, v2.0c button test)
#endif

// "v2.0a" / "2.10" / "2.0b-fix" -> comparable parts: numbers, then the first letter after them (none = before 'a')
struct Ver { int n[4] = {}; int letter = 0; bool ok = false; };
Ver parse(const std::string &s)
{
	Ver v;
	size_t i = 0;
	while (i < s.size() && (s[i] == 'v' || s[i] == 'V' || s[i] == ' '))
		++i;
	for (int k = 0; k < 4 && i < s.size() && isdigit(uint8_t(s[i])); ++k)
	{
		int x = 0;
		while (i < s.size() && isdigit(uint8_t(s[i])))
			x = x * 10 + (s[i++] - '0');
		v.n[k] = x, v.ok = true;
		if (i < s.size() && s[i] == '.')
			++i;
		else
			break;
	}
	if (v.ok && i < s.size() && isalpha(uint8_t(s[i])))
		v.letter = tolower(uint8_t(s[i])) - 'a' + 1;
	return v;
}
int compare(const Ver &a, const Ver &b)
{
	for (int k = 0; k < 4; ++k)
		if (a.n[k] != b.n[k])
			return a.n[k] < b.n[k] ? -1 : 1;
	return a.letter == b.letter ? 0 : a.letter < b.letter ? -1 : 1;
}

// the value of "key": "..." in a JSON text (GitHub's release object; tag names hold no escapes worth decoding)
std::string json_str(const std::string &j, const char *key)
{
	const std::string k = std::string("\"") + key + "\"";
	size_t p = j.find(k);
	if (p == std::string::npos)
		return {};
	p = j.find(':', p + k.size());
	if (p == std::string::npos)
		return {};
	p = j.find('"', p + 1);
	if (p == std::string::npos)
		return {};
	const size_t e = j.find('"', p + 1);
	return e == std::string::npos ? std::string() : j.substr(p + 1, e - p - 1);
}

// one GET; returns the HTTP status (0 = no connection), the body in `out`
int get(std::string &out, DWORD &err)
{
	err = 0;
	int status = 0;
	HINTERNET s = WinHttpOpen(kAgent, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
	if (!s)
		s = WinHttpOpen(kAgent, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0); // older Windows
	if (!s)
		return err = GetLastError(), 0;
	WinHttpSetTimeouts(s, 5000, 5000, 5000, 5000);
	HINTERNET c = WinHttpConnect(s, kHost, INTERNET_DEFAULT_HTTPS_PORT, 0);
	HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", kPath, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE) : nullptr;
	if (r)
	{
		DWORD opt = WINHTTP_DISABLE_COOKIES;
		WinHttpSetOption(r, WINHTTP_OPTION_DISABLE_FEATURE, &opt, sizeof opt);
		const wchar_t *hdr = L"Accept: application/vnd.github+json\r\n";
		if (WinHttpSendRequest(r, hdr, DWORD(-1L), WINHTTP_NO_REQUEST_DATA, 0, 0, 0) && WinHttpReceiveResponse(r, nullptr))
		{
			DWORD code = 0, sz = sizeof code;
			WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &code, &sz, WINHTTP_NO_HEADER_INDEX);
			status = int(code);
			for (DWORD avail = 0; WinHttpQueryDataAvailable(r, &avail) && avail && out.size() < (1u << 20);)
			{
				std::string chunk(avail, '\0');
				DWORD got = 0;
				if (!WinHttpReadData(r, chunk.data(), avail, &got) || !got)
					break;
				out.append(chunk.data(), got);
			}
		}
		else
			err = GetLastError();
	}
	else
		err = GetLastError();
	if (r)
		WinHttpCloseHandle(r);
	if (c)
		WinHttpCloseHandle(c);
	WinHttpCloseHandle(s);
	return status;
}

void check()
{
	g_state = kChecking;
	std::string body;
	DWORD err = 0;
	const int status = get(body, err);
	if (status == 0)
	{
		g_state = kOffline;
		logf("update check: no connection to GitHub (WinHTTP error %lu)", err);
		return;
	}
	const std::string tag = status == 200 ? json_str(body, "tag_name") : std::string();
	const Ver theirs = parse(tag), mine = parse(T7_VERSION_STR);
	if (!theirs.ok || !mine.ok)
	{
		g_state = kCannot;
		logf("update check: GitHub answered %d - no usable release tag (%s)", status, tag.empty() ? "none" : tag.c_str());
		return;
	}
	if (compare(theirs, mine) > 0)
	{
		{
			std::lock_guard lk(g_mx);
			g_latest = tag;
		}
		g_state = kNewer;
		logf("update check: a newer release is out - %s (this is v%s)", tag.c_str(), T7_VERSION_STR);
	}
	else
	{
		g_state = kLatest;
		logf("update check: up to date (latest release %s, this is v%s)", tag.c_str(), T7_VERSION_STR);
	}
}

void start() // once, from the mod's start-up
{
	g_enabled = GetPrivateProfileIntW(L"updates", L"check", 1, (g_dir + L"t7ghost.ini").c_str()) != 0;
	if (!g_enabled)
		return logf("update check: off (F1 > Debug Settings)");
	std::thread([] {
		Sleep(5000);
		if (g_enabled)
			check();
	}).detach();
}

// F1 (above the AI status line)
void draw_line()
{
	if (!g_enabled)
		return;
	int st = g_state.load();
#ifndef T7_PUBLIC
	if (g_dev_newer.load())
		st = kNewer;
#endif
	const ImVec4 grey = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
	switch (st)
	{
	case kNewer:
	{
		std::string tag;
		{
			std::lock_guard lk(g_mx);
			tag = g_latest;
		}
		if (tag.empty())
			tag = "v2.1a"; // the dev test (no newer release was found)
		ImGui::TextColored(ImVec4(1.f, 0.41f, 0.71f, 1), "New update available - %s", tag.c_str()); // Hot Pink
		ImGui::SameLine();
		if (ImGui::SmallButton("Go to the download page"))
			ShellExecuteW(nullptr, L"open", kModPage, nullptr, nullptr, SW_SHOWNORMAL);
		break;
	}
	case kLatest:
		ImGui::TextColored(grey, "No new updates available - Latest Version is installed.");
		break;
	case kOffline:
		ImGui::TextColored(grey, "No internet connection - cannot check for new updates.");
		break;
	case kCannot:
		ImGui::TextColored(grey, "Cannot check for new updates right now.");
		break;
	default: // idle (the first seconds) / checking
		ImGui::TextColored(grey, "Checking for updates...");
		break;
	}
}

} // namespace upd
