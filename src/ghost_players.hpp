// v2.0 W2 step 2 (2026-11-22): the Ghost Players of the Ghost Tournament - t7ghost\tournament\ghost_players.txt
// (template: dist/tournament/ghost_players.txt; the author writes the names and lines). One block per character with
// Ghost data, named by the Ghost profile name (Paul, DevilJin, Jack-7): name (username), enter / win / lose (chat
// lines, a key may repeat - one is picked at random). Author 2026-11-22: lines for entering the lobby, after a won
// match and after a lost match. No game code (tested in tests/tourney_test.cpp).
#pragma once
#include <fstream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace gplayers {

struct Player
{
	std::string name;
	std::vector<std::string> enter, win, lose;
};
using Table = std::map<std::string, Player>; // by Ghost profile name

inline std::string trim(const std::string &s)
{
	const size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
	return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}

inline Table parse(std::istream &in)
{
	Table t;
	Player *cur = nullptr;
	std::string line;
	bool first = true;
	while (std::getline(in, line))
	{
		if (first && line.size() >= 3 && uint8_t(line[0]) == 0xEF && uint8_t(line[1]) == 0xBB && uint8_t(line[2]) == 0xBF)
			line.erase(0, 3); // UTF-8 BOM (Notepad)
		first = false;
		line = trim(line);
		if (line.empty() || line[0] == ';' || line[0] == '#')
			continue;
		if (line.front() == '[' && line.back() == ']')
		{
			cur = &t[trim(line.substr(1, line.size() - 2))];
			continue;
		}
		const size_t eq = line.find('=');
		if (!cur || eq == std::string::npos)
			continue;
		std::string key = trim(line.substr(0, eq)), val = trim(line.substr(eq + 1));
		for (auto &c : key)
			c = char(std::tolower(uint8_t(c)));
		if (key == "name")
			cur->name = val;
		else if (val.empty())
			continue;
		else if (key == "enter")
			cur->enter.push_back(val);
		else if (key == "win")
			cur->win.push_back(val);
		else if (key == "lose")
			cur->lose.push_back(val);
	}
	return t;
}
inline Table load(const std::wstring &path)
{
	std::ifstream f(path);
	return parse(f);
}

// a random line ("" = nothing to say)
inline const std::string &pick(const std::vector<std::string> &v, std::mt19937 &rng)
{
	static const std::string none;
	return v.empty() ? none : v[rng() % v.size()];
}
// what the Ghost Player says at one moment: author 2026-11-22 - only a 20% chance per moment (e.g. a won match), so the
// chat box does not get crowded and repetitive. "" = says nothing this time.
constexpr int kSayPercent = 20;
inline const std::string &say(const std::vector<std::string> &v, std::mt19937 &rng)
{
	static const std::string none;
	return int(rng() % 100) < kSayPercent ? pick(v, rng) : none;
}

} // namespace gplayers
