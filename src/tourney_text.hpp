// v2.0 W5 step 5.10 Part B (2026-12-05): the Ghost Tournament's OWN texts, by name - so a Text add-on can change or
// translate them: `[tournament]` in text.txt / text_<language>.txt, lines `name = new text` (docs/ADDONS.md lists
// them; the list there is this table). Pure (namespace ttext): the table, the {1} {2} ... placeholders, and the
// lookup - an add-on's text if there is one (g_override, set by addons.hpp), else the English here.
//
// Not here, on purpose: the round banners ("The Tournament Begins", "Round 1" ...) and everything else the game's
// own screens say by themselves - those are the GAME's texts and follow its language already; the Ghost Players'
// usernames and chat lines (a Ghost Tournament add-on's); the F1 menu (author 2026-12-05: never through add-ons).
// Where a text goes to one of the game's screens it is drawn in the game's fonts (every language the game ships);
// the WINNER! screen's two lines and the results screen's button hints are drawn by the mod (Arial: Latin, Greek,
// Cyrillic).
#pragma once
#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

namespace ttext
{
struct Item
{
	const char *key, *english, *about;
};
inline constexpr Item kItems[] = {
	// the Offline menu
	{ "menu_entry", "Ghost Tournament", "the Offline menu, the tournament's entry" },
	{ "menu_entry_help", "Enter a tournament against Ghost Players - single or double elimination.", "the Offline menu, the entry's help line" },
	// the bracket screen's button guide (<#decide> / <#cancel> = the game's button pictures - keep them)
	{ "guide_my_match", "<#decide> Start Your Match   <#cancel> Quit Tournament", "bracket screen, your match is next" },
	{ "guide_spectate", "<#decide> Spectate Ghost Match   <#cancel> Quit Tournament", "bracket screen, a Ghost match can be watched" },
	{ "guide_quit", "<#cancel> Quit Tournament", "bracket screen, nothing to start" },
	// the options window before a tournament
	{ "options_title", "GHOST TOURNAMENT", "options window, its heading" },
	{ "type", "Tournament Type", "options window" },
	{ "type_single", "Single Elimination", "options window" },
	{ "type_double", "Double Elimination", "options window" },
	{ "type_help", "Single elimination: one loss and you are out. Double elimination: a second chance in the losers' bracket.", "options window, help line" },
	{ "simultaneous", "Simultaneous Battles", "options window" },
	{ "off", "Off", "options window" },
	{ "on", "On", "options window" },
	{ "simultaneous_help", "On: Ghost Player matches of the same round are played at the same time as yours.", "options window, help line" },
	{ "ghosts", "Ghost Opponents", "options window" },
	{ "ghosts_help", "How many Ghost Players enter the tournament with you.", "options window, help line" },
	{ "start", "Start Tournament", "options window" },
	{ "start_help", "Start the Ghost Tournament with these settings.", "options window, help line" },
	// the quit window (B on the bracket screen)
	{ "quit_title", "LEAVE THE GHOST TOURNAMENT?", "quit window, its heading" },
	{ "quit_continue", "Continue Tournament", "quit window" },
	{ "quit_continue_help", "Back to the tournament.", "quit window, help line" },
	{ "quit_leave", "Leave Tournament", "quit window" },
	{ "quit_leave_help", "Leave the Ghost Tournament. Its progress is lost.", "quit window, help line" },
	// the start banner (its line "The Tournament Begins" is the game's own text)
	{ "banner_title", "GHOST TOURNAMENT", "the start banner, its heading" },
	// the System lines in the chat
	{ "chat_start_single", "Ghost Tournament - single elimination, {1} players.", "chat; {1} = number of players" },
	{ "chat_start_double", "Ghost Tournament - double elimination, {1} players.", "chat; {1} = number of players" },
	{ "chat_result", "{1}: {2} defeats {3} {4}-{5}.", "chat; {1} round, {2} winner, {3} loser, {4}-{5} the score" },
	{ "chat_your_match", "{1}: your match against {2}. Press A when you are ready.", "chat; {1} round, {2} opponent" },
	{ "chat_spectate", "Press A to start spectating the next match: {1} vs {2}", "chat; {1} and {2} = the two Ghost Players" },
	{ "chat_out", "You are out of the tournament. Press B to leave.", "chat" },
	{ "chat_champion", "{1} wins the Ghost Tournament!", "chat; {1} = the champion" },
	// the rounds, as the System lines name them
	{ "round_1", "Round 1", "round name in the chat" },
	{ "round_2", "Round 2", "round name in the chat" },
	{ "losers_round_1", "Loser's Round 1", "round name in the chat" },
	{ "losers_round_2", "Loser's Round 2", "round name in the chat" },
	{ "losers_round_3", "Loser's Round 3", "round name in the chat" },
	{ "semi_finals", "Semi Finals", "round name in the chat" },
	{ "losers_final", "Loser's Final", "round name in the chat" },
	{ "final", "Final", "round name in the chat" },
	{ "grand_final", "Grand Final", "round name in the chat" },
	// your name when Steam gives none
	{ "you", "You", "your name on the bracket when Steam gives none" },
	// the end of a tournament
	{ "congratulations_title", "GHOST TOURNAMENT", "the Congratulations screen, the tournament's name" },
	{ "results_title", "GHOST TOURNAMENT", "the results screen, its heading" },
	{ "winner_stats", "WINS: {1}      LOSSES: {2}", "WINNER! screen; drawn by the mod (Latin, Greek, Cyrillic letters only)" },
	{ "winner_tournaments", "TOURNAMENTS WON: {1}", "WINNER! screen; drawn by the mod (Latin, Greek, Cyrillic letters only)" },
	{ "hint_continue", "Continue", "button hint on the WINNER! and results screens; drawn by the mod" },
	{ "hint_main_menu", "Return to Main Menu", "button hint on the results screen; drawn by the mod" },
	{ "hint_bracket", "Bracket", "button hint on the results screen; drawn by the mod" },
	{ "hint_results", "Results", "button hint on the results screen; drawn by the mod" },
	// the pause menu of a tournament fight
	{ "pause_quit", "Quit Ghost Tournament", "pause menu, in place of Return to Main Menu" },
	{ "pause_quit_help", "Leave the Ghost Tournament and return to the Main Menu. The progress of the current tournament is lost.", "pause menu, help line" },
	{ "pause_quit_ask", "Quit the Ghost Tournament?", "pause menu, the question after choosing it" },
	{ "pause_skip_ask", "Skip this Ghost vs Ghost match?", "pause menu, the question while watching a Ghost match" },
};
constexpr size_t kTextMax = 240; // a new text's longest (the longest English one is 103)

inline const Item *find(const std::string &key)
{
	for (const Item &i : kItems)
		if (key == i.key)
			return &i;
	return nullptr;
}
// bit n-1 = "{n}" is in the text (n = 1..9)
inline unsigned placeholders(const std::string &s)
{
	unsigned m = 0;
	for (size_t i = 0; i + 2 < s.size(); ++i)
		if (s[i] == '{' && s[i + 1] >= '1' && s[i + 1] <= '9' && s[i + 2] == '}')
			m |= 1u << (s[i + 1] - '1');
	return m;
}
// "{1}" -> the first value, "{2}" -> the second ... (a number with no value stays as written)
inline std::string fill(const std::string &s, std::initializer_list<std::string> args)
{
	std::string out;
	for (size_t i = 0; i < s.size(); ++i)
	{
		if (i + 2 < s.size() && s[i] == '{' && s[i + 1] >= '1' && s[i + 1] <= '9' && s[i + 2] == '}' && size_t(s[i + 1] - '1') < args.size())
		{
			out += *(args.begin() + (s[i + 1] - '1'));
			i += 2;
		}
		else
			out += s[i];
	}
	return out;
}

// A System line of the chat, cut into lines the chat box has room for (it cuts a line at about 59 Latin letters -
// author's test 2026-11-23; max = 55): at a space where there is one, never inside a character (a translation may
// be in an alphabet of several bytes per character, or have no spaces at all). A wide character (Chinese, Japanese,
// Korean, full-width forms) counts as two letters - an estimate, not measured in the game.
inline size_t next_char(const std::string &s, size_t i, size_t &width)
{
	const unsigned char c = static_cast<unsigned char>(s[i]);
	size_t n = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
	char32_t cp = n == 4 ? c & 7 : n == 3 ? c & 15 : n == 2 ? c & 31 : c;
	size_t k = 1;
	for (; k < n && i + k < s.size() && (static_cast<unsigned char>(s[i + k]) & 0xC0) == 0x80; ++k)
		cp = cp << 6 | (static_cast<unsigned char>(s[i + k]) & 0x3F);
	width = (cp >= 0x1100 && cp <= 0x115F) || (cp >= 0x2E80 && cp <= 0xA4CF) || (cp >= 0xAC00 && cp <= 0xD7A3) || (cp >= 0xF900 && cp <= 0xFAFF) ||
		(cp >= 0xFE30 && cp <= 0xFE4F) || (cp >= 0xFF00 && cp <= 0xFF60) || (cp >= 0xFFE0 && cp <= 0xFFE6) || cp >= 0x20000 ? 2 : 1;
	return k; // the bytes of this character
}
inline std::vector<std::string> wrap(const std::string &text, size_t max)
{
	std::vector<std::string> out;
	std::string line;
	size_t w = 0, sp = std::string::npos, w_sp = 0; // the line's width; its last space (byte position) and the width up to it
	for (size_t i = 0; i < text.size();)
	{
		size_t cw = 1;
		const size_t n = next_char(text, i, cw);
		const bool space = text[i] == ' ';
		if (w + cw > max && !line.empty())
		{
			if (space || sp == std::string::npos) // the line ends here
				out.push_back(line), line.clear(), w = 0;
			else // ... at its last space: the word begun after it goes to the next line
				out.push_back(line.substr(0, sp)), line.erase(0, sp + 1), w -= w_sp + 1;
			sp = std::string::npos;
		}
		if (space && line.empty()) // no line starts with a space
		{
			i += n;
			continue;
		}
		if (space)
			sp = line.size(), w_sp = w;
		line.append(text, i, n), w += cw, i += n;
	}
	if (!line.empty())
		out.push_back(line);
	return out;
}
// an add-on's text for a name ("" = none); set once by addons.hpp
inline std::string (*g_override)(const char *key) = nullptr;
inline std::string get(const char *key)
{
	if (g_override)
		if (std::string t = g_override(key); !t.empty())
			return t;
	const Item *i = find(key);
	return i ? i->english : key;
}
inline std::string fmt(const char *key, std::initializer_list<std::string> args) { return fill(get(key), args); }

// a round as the bracket code names it ("Round 1", "Loser's Final" ...) -> its text
inline std::string round(const std::string &r)
{
	static constexpr const char *k[][2] = { { "Round 1", "round_1" }, { "Round 2", "round_2" }, { "Loser's Round 1", "losers_round_1" },
		{ "Loser's Round 2", "losers_round_2" }, { "Loser's Round 3", "losers_round_3" }, { "Semi Finals", "semi_finals" },
		{ "Loser's Final", "losers_final" }, { "Final", "final" }, { "Grand Final", "grand_final" } };
	for (const auto &p : k)
		if (r == p[0])
			return get(p[1]);
	return r;
}
} // namespace ttext
